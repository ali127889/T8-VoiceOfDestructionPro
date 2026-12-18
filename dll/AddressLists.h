#pragma once
// ADDRESS LISTS, built into the mod.
//   The addresses the game readers use live in memory_address.ini (that file is what every reader opens). The mod carries several versions of it INSIDE
//   itself (BuiltinLists.h): list 1 = the original, list 2 = the updated one for the game build after the December 2026 update, ... Your own files
//   memory_address_3.ini ... memory_address_9.ini (lists 3-9) are found too: importing a new file keeps the old one there as the next free list.
//   At game start, before anything reads the file, the mod looks at the running game's build and puts the list made for it into memory_address.ini
//   (the file starts with a marker line saying which list it is). If no list is made for this build it tries the lists one after the other
//   (a list that does not work is remembered as failed for this build). Everything can be switched by hand: RESEARCH LAB, banner, diagnostics, movesets.
//   Nothing of yours is overwritten: a file that is not a clean copy of a built-in list (your own or edited) is first kept as the next free list.
// Only Win32 file calls here (it runs in DllMain); no game memory is touched.
#include <windows.h>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include <set>
#include <filesystem>
#include "BuiltinLists.h"
#include "helper.h"

namespace AddressLists {

struct Entry {
    int number = 0;                  // 1.. built-in, 3..9 your files, 0 = the file in use is your own / edited (not a clean copy of a list)
    bool builtin = false, current = false, fits = false, hasStamp = false, failed = false, yours = false;
    std::string id, name, note;
    std::filesystem::path path;      // your files only
    uint32_t stamp = 0, size = 0;
    int rev = 0;
};
struct ActiveInfo { bool present = false, marked = false, edited = false; std::string id; int rev = 0; };

inline std::string startupNote;      // one sentence: what happened at game start (also the toast text)
inline std::string startupLoaded;    // name of the list in use after the start
inline int startupKind = 0;          // 0 nothing, 1 kept, 2 switched, 3 no list is made for this build, 4 could not switch, 5 file was missing and was created
inline constexpr int kFirstOwn = 3, kLastOwn = 9;

inline std::filesystem::path ActivePath() {
    static const std::filesystem::path p = [] { const std::string d = helper::GetCurrentDllDirectory(); return d.empty() ? std::filesystem::path() : std::filesystem::path(d) / "T8FrameOfDestruction" / "config" / "memory_address.ini"; }();
    return p;
}
inline std::filesystem::path OwnPath(const std::filesystem::path& active, int n) { return active.parent_path() / ("memory_address_" + std::to_string(n) + ".ini"); }
inline std::filesystem::path FlagPath(const std::filesystem::path& active, const char* name) { return active.parent_path() / name; }
inline bool Exists(const std::filesystem::path& p) { const DWORD a = GetFileAttributesW(p.c_str()); return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY); }

inline std::string ReadAll(const std::filesystem::path& p) {
    std::string s; FILE* f = nullptr; if (_wfopen_s(&f, p.c_str(), L"rb") || !f) return s;
    char b[4096]; size_t n; while ((n = fread(b, 1, sizeof b, f)) > 0) s.append(b, n); fclose(f); return s;
}
inline bool WriteAtomic(const std::filesystem::path& p, const std::string& text) {   // temp file + replace: a crash never leaves half a file
    const std::filesystem::path tmp = p.wstring() + L".tmp"; FILE* f = nullptr; if (_wfopen_s(&f, tmp.c_str(), L"wb") || !f) return false;
    const bool ok = fwrite(text.data(), 1, text.size(), f) == text.size(); fclose(f);
    if (!ok || !MoveFileExW(tmp.c_str(), p.c_str(), MOVEFILE_REPLACE_EXISTING)) { DeleteFileW(tmp.c_str()); return false; }
    return true;
}

inline void GameBuild(uint32_t& stamp, uint32_t& size) {   // the running game, from its own file header (read only)
    stamp = size = 0; const auto base = reinterpret_cast<const uint8_t*>(GetModuleHandleW(nullptr)); if (!base) return;
    __try {
        const auto dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base); if (dos->e_magic != IMAGE_DOS_SIGNATURE) return;
        const auto nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + dos->e_lfanew); if (nt->Signature != IMAGE_NT_SIGNATURE) return;
        stamp = nt->FileHeader.TimeDateStamp; size = nt->OptionalHeader.SizeOfImage;
    } __except (EXCEPTION_EXECUTE_HANDLER) { stamp = size = 0; }
}
inline std::string BuildText(uint32_t stamp, uint32_t size) { char b[40]; std::snprintf(b, sizeof b, "ts%08X-sz%08X", stamp, size); return b; }
inline std::string GameBuildText() { uint32_t s, z; GameBuild(s, z); return BuildText(s, z); }

// The build a list says it is for: pe_timestamp / image_size under [VoiceLounge] (else [VoiceCustomLobby]).
inline bool ParseStamp(const std::string& text, uint32_t& stamp, uint32_t& size) {
    uint32_t a[2] = {0, 0}, b[2] = {0, 0}; std::string sec; size_t pos = 0;
    while (pos < text.size()) {
        size_t e = text.find('\n', pos); if (e == std::string::npos) e = text.size(); std::string ln = text.substr(pos, e - pos); pos = e + 1;
        const size_t st = ln.find_first_not_of(" \t\r"); if (st == std::string::npos || ln[st] == ';' || ln[st] == '#') continue; ln = ln.substr(st);
        if (ln[0] == '[') { const size_t q = ln.find(']'); sec = q == std::string::npos ? "" : ln.substr(1, q - 1); continue; }
        const size_t eq = ln.find('='); if (eq == std::string::npos) continue;
        std::string k = ln.substr(0, eq), v = ln.substr(eq + 1); while (!k.empty() && (k.back() == ' ' || k.back() == '\t')) k.pop_back();
        const size_t vs = v.find_first_not_of(" \t"); v = vs == std::string::npos ? "" : v.substr(vs); const size_t cm = v.find(';'); if (cm != std::string::npos) v = v.substr(0, cm);
        char* end = nullptr; const unsigned long long x = std::strtoull(v.c_str(), &end, 0); if (end == v.c_str() || !x) continue;
        uint32_t* t = nullptr; if (sec == "VoiceLounge") t = a; else if (sec == "VoiceCustomLobby") t = b; if (!t) continue;
        if (k == "pe_timestamp") t[0] = static_cast<uint32_t>(x); else if (k == "image_size") t[1] = static_cast<uint32_t>(x);
    }
    if (a[0] && a[1]) { stamp = a[0]; size = a[1]; return true; }
    if (b[0] && b[1]) { stamp = b[0]; size = b[1]; return true; }
    return false;
}

// The first line of memory_address.ini says which list it is: "; [T8VoD address list: <id> rev <n>]" (+ " edited" once the file was changed by hand).
inline std::string Marker(const std::string& id, int rev, bool edited = false) { return "; [T8VoD address list: " + id + " rev " + std::to_string(rev) + (edited ? " edited" : "") + "]"; }
inline ActiveInfo ParseMarker(const std::string& text) {
    ActiveInfo ai; ai.present = !text.empty(); const std::string key = "; [T8VoD address list: "; if (text.compare(0, key.size(), key) != 0) return ai;
    const size_t e = text.find(']'); if (e == std::string::npos) return ai; std::string in = text.substr(key.size(), e - key.size());
    const size_t sp = in.find(" rev "); if (sp == std::string::npos) return ai; ai.id = in.substr(0, sp); ai.rev = std::atoi(in.c_str() + sp + 5); ai.edited = in.find(" edited") != std::string::npos; ai.marked = true; return ai;
}
inline std::string StripMarker(const std::string& text) { if (text.compare(0, 22, "; [T8VoD address list:") != 0) return text; const size_t e = text.find('\n'); return e == std::string::npos ? std::string() : text.substr(e + 1); }
inline void MarkEdited(const std::filesystem::path& active) {   // the user changed the file by hand (Research Lab): it is no longer a clean copy of a built-in list
    std::string t = ReadAll(active); const ActiveInfo ai = ParseMarker(t); if (!ai.marked || ai.edited) return;
    const size_t e = t.find('\n'); WriteAtomic(active, Marker(ai.id, ai.rev, true) + (e == std::string::npos ? std::string() : t.substr(e)));
}

// ---- remembered state (small files next to memory_address.ini) -----------------------------------------------------------------------------------------
inline bool AutoEnabled(const std::filesystem::path& active) { return !Exists(FlagPath(active, "address_list_auto_off.txt")); }
inline void SetAutoEnabled(const std::filesystem::path& active, bool on) {
    const auto p = FlagPath(active, "address_list_auto_off.txt"); if (on) DeleteFileW(p.c_str()); else WriteAtomic(p, "The mod does not pick the address list by itself at game start while this file exists.\n");
}
inline bool ManualPickForThisBuild(const std::filesystem::path& active) {   // you picked a list by hand while this very game build was running
    const std::string t = ReadAll(FlagPath(active, "address_list_manual.txt")); return !t.empty() && t.compare(0, GameBuildText().size(), GameBuildText()) == 0;
}
inline void SetManualPick(const std::filesystem::path& active, bool on) { const auto p = FlagPath(active, "address_list_manual.txt"); if (on) WriteAtomic(p, GameBuildText()); else DeleteFileW(p.c_str()); }
inline std::set<std::string> FailedIds(const std::filesystem::path& active) {   // lists that did not work with THIS game build
    std::set<std::string> r; const std::string t = ReadAll(FlagPath(active, "address_list_state.txt")); size_t pos = 0; bool ok = false;
    while (pos < t.size()) { size_t e = t.find('\n', pos); if (e == std::string::npos) e = t.size(); std::string ln = t.substr(pos, e - pos); pos = e + 1; while (!ln.empty() && ln.back() == '\r') ln.pop_back();
        if (ln.compare(0, 6, "build=") == 0) ok = ln.substr(6) == GameBuildText(); else if (ok && ln.compare(0, 7, "failed=") == 0) r.insert(ln.substr(7)); }
    return r;
}
inline void SaveFailed(const std::filesystem::path& active, const std::set<std::string>& ids) {
    std::string t = "build=" + GameBuildText() + "\n"; for (const auto& i : ids) t += "failed=" + i + "\n"; WriteAtomic(FlagPath(active, "address_list_state.txt"), t);
}
inline void ForgetFailed(const std::filesystem::path& active) { DeleteFileW(FlagPath(active, "address_list_state.txt").c_str()); }
inline void MarkActiveFailed(const std::filesystem::path& active) {   // "this list does not work with this game build": the next game start goes on to the next list
    const ActiveInfo ai = ParseMarker(ReadAll(active)); auto s = FailedIds(active); s.insert(ai.marked ? ai.id : std::string("current-file")); SaveFailed(active, s);
}

inline std::string Norm(const std::string& t) { std::string r; r.reserve(t.size()); for (char c : t) if (c != '\r') r += c; while (!r.empty() && r.back() == '\n') r.pop_back(); return r; }
inline std::string MatchesBuiltin(const std::string& text) {   // a file without the marker that is exactly one of the built-in lists (for example the one that came with the mod)
    const std::string n = Norm(text); for (int i = 0; i < kBuiltinCount; ++i) if (Norm(kBuiltin[i].text) == n) return kBuiltin[i].id; return "";
}
// ---- the lists ------------------------------------------------------------------------------------------------------------------------------------
inline std::vector<Entry> Entries(const std::filesystem::path& active) {
    std::vector<Entry> v; uint32_t gs = 0, gz = 0; GameBuild(gs, gz); const auto failed = FailedIds(active);
    const std::string cur = ReadAll(active); ActiveInfo ai = ParseMarker(cur); bool curFound = false;
    if (!ai.marked && ai.present) { const std::string m = MatchesBuiltin(cur); if (!m.empty()) { ai.marked = true; ai.id = m; } }
    for (int i = 0; i < kBuiltinCount; ++i) {
        const Builtin& b = kBuiltin[i]; Entry e; e.number = b.number; e.builtin = true; e.id = b.id; e.name = b.name; e.note = b.note; e.rev = b.rev;
        e.hasStamp = ParseStamp(b.text, e.stamp, e.size); e.current = ai.marked && !ai.edited && ai.id == e.id; curFound |= e.current; v.push_back(e);
    }
    for (int n = kFirstOwn; n <= kLastOwn; ++n) {
        const auto p = OwnPath(active, n); if (!Exists(p)) continue;
        Entry e; e.number = n; e.id = "own-" + std::to_string(n); e.name = "Your list " + std::to_string(n); e.note = "Your own file: " + p.filename().string(); e.path = p; e.yours = true;
        e.hasStamp = ParseStamp(ReadAll(p), e.stamp, e.size); e.current = ai.marked && !ai.edited && ai.id == e.id; curFound |= e.current; v.push_back(e);
    }
    if (ai.present && !curFound) {   // the file in use is not a clean copy of any list: your own or changed by hand
        Entry e; e.number = 0; e.id = "current-file"; e.name = ai.marked ? "Current file (changed by you)" : "Current file (your own)"; e.note = "memory_address.ini as it is now; it is kept as its own list when another one is switched in.";
        e.yours = true; e.current = true; e.hasStamp = ParseStamp(cur, e.stamp, e.size); v.push_back(e);
    }
    for (auto& e : v) { e.fits = e.hasStamp && gs && e.stamp == gs && e.size == gz; e.failed = failed.count(e.id) > 0; }
    return v;
}
inline const Entry* Current(const std::vector<Entry>& v) { for (const auto& e : v) if (e.current) return &e; return nullptr; }

// A memory_address.ini that is not a clean copy of a built-in list (your own, or changed by hand) is kept as the next free list before it is replaced.
inline bool KeepCurrentAsOwn(const std::filesystem::path& active, std::string& why, std::string* kept = nullptr) {
    const std::string cur = ReadAll(active); const ActiveInfo ai = ParseMarker(cur);
    if (cur.empty() || ((ai.marked && !ai.edited) || !MatchesBuiltin(cur).empty())) return true;
    for (int n = kFirstOwn; n <= kLastOwn; ++n) if (Exists(OwnPath(active, n)) && ReadAll(OwnPath(active, n)) == cur) return true;   // already kept
    int n = kFirstOwn; while (n <= kLastOwn && Exists(OwnPath(active, n))) ++n;
    if (n > kLastOwn) { why = "no free place to keep your current file (delete one of memory_address_3.ini ... _9.ini first)"; return false; }
    if (!WriteAtomic(OwnPath(active, n), cur)) { why = "could not keep your current file as memory_address_" + std::to_string(n) + ".ini"; return false; }
    if (kept) *kept = "the old file was kept as list " + std::to_string(n) + " (memory_address_" + std::to_string(n) + ".ini)"; return true;
}
// Puts the list into memory_address.ini. A file of yours (not a clean copy) is kept as the next free list first. Restart the game afterwards.
inline bool Install(const std::filesystem::path& active, const Entry& e, std::string& why) {
    if (active.empty()) { why = "the address file folder was not found"; return false; }
    if (e.current) return true;
    if (!KeepCurrentAsOwn(active, why)) return false;
    std::string body; if (e.builtin) { for (int i = 0; i < kBuiltinCount; ++i) if (e.id == kBuiltin[i].id) body = kBuiltin[i].text; } else body = StripMarker(ReadAll(e.path));
    if (body.empty()) { why = "that list is empty"; return false; }
    if (!WriteAtomic(active, Marker(e.id, e.rev) + "\n" + body)) { why = "could not write memory_address.ini (read-only?)"; return false; }
    return true;
}
inline const Entry* NextForCycle(const std::vector<Entry>& v) {   // the list after the one in use (your changed current file is skipped: it was kept as a list when you left it)
    if (v.size() < 2) return nullptr; int cur = -1; for (size_t i = 0; i < v.size(); ++i) if (v[i].current) cur = static_cast<int>(i);
    for (size_t k = 1; k <= v.size(); ++k) { const Entry& c = v[(static_cast<size_t>(cur < 0 ? -1 : cur) + k) % v.size()]; if (!c.current && c.number != 0) return &c; }
    return nullptr;
}

// ---- at game start, before any reader opens the file ------------------------------------------------------------------------------------------------
inline void AutoPick(const std::filesystem::path& active) {
    try {
        if (active.empty()) { startupNote = "address file folder not found"; return; }
        std::error_code ec; std::filesystem::create_directories(active.parent_path(), ec);
        const std::string gb = GameBuildText();
        if (!Exists(active)) {   // the file is missing: the mod writes the list made for this game (or the newest one)
            const auto v = Entries(active); const Entry* pick = nullptr; for (const auto& e : v) if (e.fits) pick = &e; if (!pick && !v.empty()) pick = &v[kBuiltinCount - 1];
            std::string why; if (pick && Install(active, *pick, why)) { startupKind = 5; startupLoaded = pick->name; startupNote = std::string("memory_address.ini was missing: the built-in \"") + pick->name + "\" was written" + (pick->fits ? " (made for this game build)" : " (no list is made for this game build, " + gb + ")"); }
            else startupNote = "memory_address.ini is missing and could not be written: " + why;
            return;
        }
        auto v = Entries(active); const Entry* cur = Current(v);
        // an unedited copy of a built-in list that the mod has since improved: refreshed
        if (cur && cur->builtin) { const ActiveInfo ai = ParseMarker(ReadAll(active)); if (ai.rev < cur->rev) { std::string why; Entry copy = *cur; copy.current = false; if (Install(active, copy, why)) { v = Entries(active); cur = Current(v); } } }
        const std::string curName = cur ? cur->name : "memory_address.ini";
        startupLoaded = curName;
        if (!AutoEnabled(active)) { startupKind = 1; startupNote = "address list in use: " + curName + " (automatic picking is switched off)"; return; }
        if (ManualPickForThisBuild(active)) { startupKind = 1; startupNote = "address list in use: " + curName + " (picked by you for this game build)"; return; }
        if (cur && cur->fits) { startupKind = 1; startupNote = "address list loaded: " + curName + ", made for this game build"; return; }
        const Entry* pick = nullptr;
        for (const auto& e : v) if (e.fits && !e.failed && !e.current) { pick = &e; break; }                       // 1. a list made for this build
        if (!pick) {                                                                                                   // 2. none is: try the others one after the other
            const bool curFailed = !cur || cur->failed;
            if (curFailed) for (const auto& e : v) if (!e.failed && !e.current && e.number != 0) { pick = &e; break; }
        }
        if (!pick) { startupKind = 3; startupNote = std::string("no address list is made for this game build (") + gb + "): " + curName + " stays in use; the mod tries its old addresses carefully and looks for the live ones itself"; return; }
        std::string why; const std::string pn = pick->name; const bool pf = pick->fits;
        if (Install(active, *pick, why)) { startupKind = 2; startupLoaded = pn; startupNote = "address list loaded: " + pn + (pf ? ", made for this game build (it replaced " + curName + ")" : " (no list is made for this game build, so the lists are tried one after the other; " + curName + " did not work)"); }
        else { startupKind = 4; startupNote = "could not switch to " + pn + ": " + why; }
    } catch (...) { startupNote = "address list check failed (ignored)"; }
}

} // namespace AddressLists
