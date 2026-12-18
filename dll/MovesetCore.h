#pragma once
// MOVESET SELECTOR chapter, shared part (no ImGui, no Direct3D in here).
// The chapter is a front-end for the player's OWN copy of the engine (a separate free program): this file finds it, runs its "--headless" commands in the background
// (one at a time, hidden window, output read through a pipe), reads the answers (small JSON), keeps the list of moveset files and writes the optional log.
//  * Nothing here touches the game. MovesetEngine.exe attaches to Tekken 8 itself when a command needs it (import, export, state, queue).
//  * Only one job runs at a time. A job can be cancelled (the the engine process is ended).
//  * Everything the program says is kept (Ctx::Run -> details) so the page can show it and the log can record it.
#include <random>
#include <filesystem>
#include <fstream>
#include <Windows.h>
#include <algorithm>
#include <atomic>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <cwctype>
#include <filesystem>
#include <fstream>
#include <thread>
#include <cctype>
#include <algorithm>
#include <sstream>
#include <functional>
#include <iterator>
#include <map>
#include <set>
#include <ctime>
#include <mutex>
#include <string>
#include <system_error>
#include <thread>
#include <vector>
#include "GfxCore.h"

namespace mvs {

inline gfx::LogCh logMvs{L"t8moveset.log", "MOVESET SELECTOR", "Moveset selector log"};

// ------------------------------------------------------------------ text helpers
inline std::string U8(const std::wstring& w) {
    if (w.empty()) return {};
    const int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    if (n <= 0) return {};
    std::string r(static_cast<size_t>(n), '\0'); WideCharToMultiByte(CP_UTF8, 0, w.c_str(), static_cast<int>(w.size()), r.data(), n, nullptr, nullptr); return r;
}
inline std::wstring W(const std::string& s) {
    if (s.empty()) return {};
    const int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), nullptr, 0);
    if (n <= 0) return {};
    std::wstring r(static_cast<size_t>(n), L'\0'); MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), r.data(), n); return r;
}
inline std::string Lower(std::string s) { for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); return s; }
inline std::string Flat(const std::string& s, size_t max) {   // one line, cut: for the log and short messages
    std::string r; r.reserve((std::min)(s.size(), max));
    for (char c : s) { if (r.size() >= max) { r += "..."; break; } r.push_back((c == '\n' || c == '\r' || c == '\t') ? ' ' : c); }
    return r;
}
inline std::string FileOf(const std::string& path) { const size_t p = path.find_last_of("\\/"); return p == std::string::npos ? path : path.substr(p + 1); }

// ------------------------------------------------------------------ tiny JSON reader (the engine prints one JSON object or array per command)
struct Json {
    enum class K { Null, Bool, Num, Str, Arr, Obj };
    K k = K::Null; bool b = false; double n = 0; std::string s; std::vector<Json> a; std::vector<std::pair<std::string, Json>> o;
    const Json* Get(const char* key) const { if (k == K::Obj) for (const auto& kv : o) if (kv.first == key) return &kv.second; return nullptr; }
    std::string Text(const char* key, const std::string& def = std::string()) const {   // a string, number or true/false as text
        const Json* j = Get(key); if (!j) return def;
        switch (j->k) {
            case K::Str: return j->s;
            case K::Bool: return j->b ? "true" : "false";
            case K::Num: { char buf[40]; if (j->n == std::floor(j->n) && std::fabs(j->n) < 9e15) snprintf(buf, sizeof buf, "%lld", static_cast<long long>(j->n)); else snprintf(buf, sizeof buf, "%g", j->n); return buf; }
            default: return def;
        }
    }
    bool Flag(const char* key, bool def = false) const { const Json* j = Get(key); return j && j->k == K::Bool ? j->b : def; }
    long long Int(const char* key, long long def = -1) const { const Json* j = Get(key); return j && j->k == K::Num ? static_cast<long long>(j->n) : def; }
    size_t Count(const char* key) const {   // how many entries: an array's / object's size, or a plain number
        const Json* j = Get(key); if (!j) return 0;
        if (j->k == K::Arr) return j->a.size();
        if (j->k == K::Obj) return j->o.size();
        if (j->k == K::Num) return j->n > 0 ? static_cast<size_t>(j->n) : 0;
        return 0;
    }
};
struct JsonReader {
    const char* p; const char* e; int depth = 0; size_t count = 0;
    JsonReader(const char* b, const char* end) : p(b), e(end) {}
    void Ws() { while (p < e && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')) ++p; }
    unsigned Hex4() { if (e - p < 4) return ~0u; unsigned v = 0; for (int i = 0; i < 4; ++i) { const char c = *p++; v <<= 4; if (c >= '0' && c <= '9') v |= static_cast<unsigned>(c - '0'); else if (c >= 'a' && c <= 'f') v |= static_cast<unsigned>(c - 'a' + 10); else if (c >= 'A' && c <= 'F') v |= static_cast<unsigned>(c - 'A' + 10); else return ~0u; } return v; }
    static void Put(std::string& out, unsigned cp) {
        if (cp < 0x80) out.push_back(static_cast<char>(cp));
        else if (cp < 0x800) { out.push_back(static_cast<char>(0xC0 | (cp >> 6))); out.push_back(static_cast<char>(0x80 | (cp & 0x3F))); }
        else if (cp < 0x10000) { out.push_back(static_cast<char>(0xE0 | (cp >> 12))); out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F))); out.push_back(static_cast<char>(0x80 | (cp & 0x3F))); }
        else { out.push_back(static_cast<char>(0xF0 | (cp >> 18))); out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F))); out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F))); out.push_back(static_cast<char>(0x80 | (cp & 0x3F))); }
    }
    bool Str(std::string& out) {   // p is at the opening quote
        ++p;
        while (p < e && *p != '"') {
            const char c = *p++;
            if (c != '\\') { out.push_back(c); continue; }
            if (p >= e) return false;
            const char x = *p++;
            switch (x) {
                case 'n': out.push_back('\n'); break; case 't': out.push_back('\t'); break; case 'r': out.push_back('\r'); break;
                case 'b': out.push_back('\b'); break; case 'f': out.push_back('\f'); break;
                case '/': case '\\': case '"': out.push_back(x); break;
                case 'u': {
                    unsigned cp = Hex4(); if (cp == ~0u) return false;
                    if (cp >= 0xD800 && cp < 0xDC00 && e - p >= 6 && p[0] == '\\' && p[1] == 'u') { p += 2; const unsigned lo = Hex4(); if (lo == ~0u) return false; if (lo >= 0xDC00 && lo < 0xE000) cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00); }
                    Put(out, cp); break;
                }
                default: return false;
            }
        }
        if (p >= e) return false;
        ++p; return true;
    }
    bool Value(Json& v) {
        Ws(); if (p >= e || ++count > 400000 || depth > 40) return false;
        const char c = *p;
        if (c == '{') {
            ++depth; ++p; v.k = Json::K::Obj; Ws();
            if (p < e && *p == '}') { ++p; --depth; return true; }
            for (;;) {
                Ws(); if (p >= e || *p != '"') return false;
                std::string key; if (!Str(key)) return false;
                Ws(); if (p >= e || *p != ':') return false; ++p;
                v.o.emplace_back(std::move(key), Json{});
                if (!Value(v.o.back().second)) return false;
                Ws(); if (p < e && *p == ',') { ++p; continue; }
                if (p < e && *p == '}') { ++p; break; }
                return false;
            }
            --depth; return true;
        }
        if (c == '[') {
            ++depth; ++p; v.k = Json::K::Arr; Ws();
            if (p < e && *p == ']') { ++p; --depth; return true; }
            for (;;) {
                v.a.emplace_back();
                if (!Value(v.a.back())) return false;
                Ws(); if (p < e && *p == ',') { ++p; continue; }
                if (p < e && *p == ']') { ++p; break; }
                return false;
            }
            --depth; return true;
        }
        if (c == '"') { v.k = Json::K::Str; return Str(v.s); }
        if (e - p >= 4 && !strncmp(p, "true", 4)) { p += 4; v.k = Json::K::Bool; v.b = true; return true; }
        if (e - p >= 5 && !strncmp(p, "false", 5)) { p += 5; v.k = Json::K::Bool; v.b = false; return true; }
        if (e - p >= 4 && !strncmp(p, "null", 4)) { p += 4; v.k = Json::K::Null; return true; }
        if (c == '-' || (c >= '0' && c <= '9')) {
            char buf[48]; size_t i = 0;
            while (p < e && i < sizeof buf - 1 && (*p == '-' || *p == '+' || *p == '.' || *p == 'e' || *p == 'E' || (*p >= '0' && *p <= '9'))) buf[i++] = *p++;
            buf[i] = 0; v.k = Json::K::Num; v.n = std::strtod(buf, nullptr); return true;
        }
        return false;
    }
};
inline bool ParseText(const std::string& text, Json& out) {   // from the first { or [ (the program may print a line before it)
    const size_t at = text.find_first_of("{[");
    if (at == std::string::npos) return false;
    JsonReader r(text.data() + at, text.data() + text.size()); Json v; if (!r.Value(v)) return false; out = std::move(v); return true;
}
inline bool ParseAtKey(const std::string& text, const char* key, Json& out) {   // the value of one top-level-looking key, without reading the rest (the names file is 1.6 MB)
    const std::string pat = std::string("\"") + key + "\"";
    size_t at = text.find(pat); if (at == std::string::npos) return false;
    at += pat.size(); while (at < text.size() && (text[at] == ' ' || text[at] == '\t' || text[at] == '\r' || text[at] == '\n')) ++at;
    if (at >= text.size() || text[at] != ':') return false;
    ++at; JsonReader r(text.data() + at, text.data() + text.size()); Json v; if (!r.Value(v)) return false; out = std::move(v); return true;
}

// ------------------------------------------------------------------ the characters (names, archive codes, in-game numbers)
struct Fighter { std::string code; int id = -1, runtime = -1; std::string name; };   // runtime = the number the game uses for the player (-1: same as id)
inline const std::vector<Fighter>& BuiltInRoster() {
    static const std::vector<Fighter> r = {
    {"mnt", 18, -1, "Alisa Bosconovitch"},
    {"kgr", 42, 37, "Anna Williams"},
    {"knk", 44, 39, "Armor King"},
    {"der", 11, -1, "Asuka Kazama"},
    {"cat", 34, 29, "Azucena"},
    {"usi", 47, 42, "Bob"},
    {"cht", 7, -1, "Bryan Fury"},
    {"ctr", 19, -1, "Claudio Serafino"},
    {"okm", 41, 36, "Clive Rosfield"},
    {"swl", 12, -1, "Devil Jin"},
    {"dog", 38, 33, "Eddy Gordo"},
    {"tgr", 43, 38, "Fahkumram"},
    {"klw", 13, -1, "Feng Wei"},
    {"bee", 40, 35, "Heihachi Mishima"},
    {"snk", 4, -1, "Hwoarang"},
    {"ccn", 10, -1, "Jack-8"},
    {"ant", 6, -1, "Jin Kazama"},
    {"aml", 32, 27, "Jun Kazama"},
    {"grl", 8, -1, "Kazuya Mishima"},
    {"pgn", 2, -1, "King"},
    {"rbt", 23, -1, "Kuma"},
    {"ker", 46, 41, "Kunimitsu"},
    {"lzd", 17, -1, "Lars Alexandersson"},
    {"wlf", 22, -1, "Lee Chaolan"},
    {"ghp", 16, -1, "Leo"},
    {"jly", 29, 26, "Leroy Smith"},
    {"cbr", 39, 34, "Lidia Sobieska"},
    {"hms", 14, -1, "Lili"},
    {"rat", 5, -1, "Ling Xiaoyu"},
    {"pig", 1, -1, "Marshall Law"},
    {"wkz", 45, 40, "Miary Zo"},
    {"kal", 21, -1, "Nina Williams"},
    {"ttr", 24, -1, "Panda"},
    {"grf", 0, -1, "Paul Phoenix"},
    {"bbn", 36, 31, "Raven"},
    {"zbr", 33, 28, "Reina"},
    {"inu", 48, 43, "Roger Jr."},
    {"kmd", 15, -1, "Sergei Dragunov"},
    {"hrs", 20, -1, "Shaheen"},
    {"bsn", 9, -1, "Steve Fox"},
    {"lon", 35, 30, "Victor Chevalier"},
    {"cml", 3, -1, "Yoshimitsu"},
    {"crw", 28, 25, "Zafina"},
    };
    return r;
}
inline std::vector<Fighter> roster; inline bool rosterFromFile = false; inline std::wstring rosterFor; inline bool rosterInit = false;
inline void LoadRoster(const std::wstring& exeDir) {   // the names file next to MovesetEngine.exe knows newer characters; otherwise the built-in list
    if (rosterInit && rosterFor == exeDir) return;
    rosterInit = true; rosterFor = exeDir; roster = BuiltInRoster(); rosterFromFile = false;
    if (exeDir.empty()) return;
    std::error_code ec; const auto p = std::filesystem::path(exeDir) / L"TKMInterface" / L"t8-retail_names.json";
    const auto sz = std::filesystem::file_size(p, ec); if (ec || sz == 0 || sz > 32u * 1024u * 1024u) return;
    std::ifstream f(p, std::ios::binary); if (!f) return;
    const std::string text((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    Json chars; if (!ParseAtKey(text, "characters", chars) || chars.k != Json::K::Arr) return;
    std::vector<Fighter> r;
    for (const Json& c : chars.a) {
        if (!c.Flag("playable")) continue;
        Fighter f2; f2.code = c.Text("code"); f2.name = c.Text("name"); f2.id = static_cast<int>(c.Int("id")); f2.runtime = static_cast<int>(c.Int("runtime_id"));
        if (f2.code.empty() || f2.name.empty() || f2.code.size() > 8) continue;
        r.push_back(f2);
    }
    if (r.size() < 20) return;
    std::sort(r.begin(), r.end(), [](const Fighter& a, const Fighter& b) { return Lower(a.name) < Lower(b.name); });
    for (auto& f : r) if (f.runtime < 0) { if (f.code == "cat") f.runtime = 29; else if (f.code == "lon") f.runtime = 30; }   // Azucena and Victor: the game numbers them 29 and 30 (their roster ids 34 and 35 collide with Lidia 34 and Heihachi 35)
    roster = std::move(r); rosterFromFile = true;
}
inline std::string NameOfPlayerId(long long rid) {   // the character number read from the running game
    for (const auto& f : roster) if (f.runtime >= 0 && f.runtime == rid) return f.name;   // an explicit game number wins
    for (const auto& f : roster) if (f.runtime < 0 && f.id == rid) return f.name;         // otherwise the number equals the roster id
    return {};
}

// ------------------------------------------------------------------ running MovesetEngine.exe
struct Outcome { bool started = false, ok = false, timedOut = false, cancelled = false; DWORD code = 0; unsigned ms = 0; std::string text; };
inline std::wstring QuoteArg(const std::wstring& a) {   // the Windows command-line rules (backslashes before a quote are doubled)
    if (!a.empty() && a.find_first_of(L" \t\n\v\"") == std::wstring::npos) return a;
    std::wstring r = L"\"";
    for (size_t i = 0;; ++i) {
        size_t bs = 0; while (i < a.size() && a[i] == L'\\') { ++bs; ++i; }
        if (i == a.size()) { r.append(bs * 2, L'\\'); break; }
        if (a[i] == L'"') { r.append(bs * 2 + 1, L'\\'); r.push_back(L'"'); } else { r.append(bs, L'\\'); r.push_back(a[i]); }
    }
    r.push_back(L'"'); return r;
}
inline thread_local bool lowPrioHere = false;   // a single quiet job asks for low priority for itself
inline std::atomic<bool> lowPrio{false};   // set while a big build runs so the game keeps its speed
inline Outcome RunProcess(const std::wstring& exe, const std::vector<std::wstring>& args, DWORD timeoutMs, const std::wstring& cwd, std::atomic<bool>& cancel) {
    Outcome o; constexpr size_t kMaxOut = 1u << 20;
    if (!cwd.empty()) {   // the engine reads "game_addresses.ini" from its own working folder (and falls back to OLD built-in values when it is not there); ours lives in Resources\: keep a copy next to it
        std::error_code ec; const std::filesystem::path res = std::filesystem::path(cwd) / L"Resources" / L"game_addresses.ini", here = std::filesystem::path(cwd) / L"game_addresses.ini";
        if (std::filesystem::is_regular_file(res, ec)) {
            auto rf = [](const std::filesystem::path& f) { std::ifstream i(f, std::ios::binary); return std::string((std::istreambuf_iterator<char>(i)), std::istreambuf_iterator<char>()); };
            if (!std::filesystem::is_regular_file(here, ec) || rf(res) != rf(here)) std::filesystem::copy_file(res, here, std::filesystem::copy_options::overwrite_existing, ec);
        }
    }
    SECURITY_ATTRIBUTES sa{}; sa.nLength = sizeof sa; sa.bInheritHandle = TRUE; sa.lpSecurityDescriptor = nullptr;
    HANDLE rd = nullptr, wr = nullptr;
    if (!CreatePipe(&rd, &wr, &sa, 0)) { o.text = "Windows could not create a pipe (error " + std::to_string(GetLastError()) + ")."; return o; }
    SetHandleInformation(rd, HANDLE_FLAG_INHERIT, 0);
    HANDLE nul = CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, OPEN_EXISTING, 0, nullptr);
    STARTUPINFOW si{}; si.cb = sizeof si; si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW; si.wShowWindow = SW_HIDE;
    si.hStdInput = nul == INVALID_HANDLE_VALUE ? nullptr : nul; si.hStdOutput = wr; si.hStdError = wr;
    std::wstring cmd = QuoteArg(exe) + L" --headless"; for (const auto& a : args) { cmd.push_back(L' '); cmd += QuoteArg(a); }
    PROCESS_INFORMATION pi{};
    const ULONGLONG t0 = GetTickCount64();
    const BOOL made = CreateProcessW(exe.c_str(), cmd.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW | ((lowPrio.load() || lowPrioHere) ? BELOW_NORMAL_PRIORITY_CLASS : 0), nullptr, cwd.empty() ? nullptr : cwd.c_str(), &si, &pi);
    const DWORD err = made ? 0 : GetLastError();
    CloseHandle(wr); if (nul != INVALID_HANDLE_VALUE) CloseHandle(nul);
    if (!made) { CloseHandle(rd); o.text = "Windows could not start MovesetEngine.exe (error " + std::to_string(err) + "). Check the path on the Setup tab, and that an antivirus program did not block it."; return o; }
    o.started = true;
    char buf[4096];
    const auto drain = [&] {
        for (;;) {
            DWORD avail = 0; if (!PeekNamedPipe(rd, nullptr, 0, nullptr, &avail, nullptr) || avail == 0) break;
            DWORD got = 0; if (!ReadFile(rd, buf, (std::min<DWORD>)(avail, static_cast<DWORD>(sizeof buf)), &got, nullptr) || got == 0) break;
            if (o.text.size() < kMaxOut) o.text.append(buf, got);
        }
    };
    for (;;) {
        const DWORD w = WaitForSingleObject(pi.hProcess, 40);
        drain();
        if (w == WAIT_OBJECT_0) break;
        if (cancel.load()) { TerminateProcess(pi.hProcess, 1); o.cancelled = true; WaitForSingleObject(pi.hProcess, 2000); break; }
        if (GetTickCount64() - t0 > timeoutMs) { TerminateProcess(pi.hProcess, 1); o.timedOut = true; WaitForSingleObject(pi.hProcess, 2000); break; }
    }
    drain();
    DWORD code = 0; GetExitCodeProcess(pi.hProcess, &code); o.code = code;
    CloseHandle(pi.hProcess); CloseHandle(pi.hThread); CloseHandle(rd);
    o.ms = static_cast<unsigned>(GetTickCount64() - t0);
    return o;
}

// ------------------------------------------------------------------ what went wrong, in plain words
inline std::string HintFor(const std::string& errText) {
    const std::string e = Lower(errText);
    const auto has = [&](const char* w) { return e.find(w) != std::string::npos; };
    if (has("already exist") || has("must be new")) return "That file is already there. Tick 'make again if they already exist' next to the build button to replace it.";
    if (has("could not start movesetengine")) return "Check the MovesetEngine.exe path on the Setup & help tab.";
    if (has("timed out")) return "It took too long and was stopped. Try again; if the game was loading, wait until the fight screen is shown.";
    if (has("attach") || (has("polaris") && !has("polaris\\content")) || has("game is not running") || has("not running") || has("no game") || has("open process")) return "Tekken 8 does not seem to be reachable. Start the game and wait until the characters are on screen (practice or a versus screen), then try again.";
    if (has("target player") || has("no longer available")) return "the engine could not find the fighter in the game. Get into a practice or versus fight so both fighters are on screen, then press 'Test: can the engine find the fighters?' at the top of the MOVESETS page: it names the step that fails (that text is also saved in the diagnostics).";
    if (has("no player") || has("player not") || has("slot") || has("players") || has("character is not loaded") || has("not loaded")) return "The characters are not loaded yet. Get into practice or a versus fight so both fighters are on screen, then try again.";
    if (has("unsupported") || has("build") || has("version") || has("address")) return "the engine may not know this game version. Press 'Check for a game update' at the top of the MOVESETS page; if it offers 'Update for this game version', press it.";
    if (has("exist")) return "A file with that name already exists, so it was left alone. Delete or rename the old file to make a new one.";
    if (has("denied") || has("access")) return "Windows refused access. Try running Tekken 8 and the engine the same way (both normal, or both as administrator).";
    if (has("names") || has("t8-retail_names")) return "the engine could not find its TKMInterface folder. Keep MovesetEngine.exe together with the folders it came with.";
    return std::string();
}

// ------------------------------------------------------------------ one job at a time
struct Shared {
    std::mutex m; std::atomic<bool> busy{false}, cancel{false}; std::atomic<unsigned> serial{0};
    std::string title, status, result, details; bool resultOk = true; uint64_t startedAt = 0, endedAt = 0;
};
inline Shared sh;
struct Ctx {
    std::wstring exe, cwd; bool failed = false; std::string failMsg, lines;
    void Status(const std::string& s) { std::lock_guard lock(sh.m); sh.status = s; }
    bool Cancelled() const { return sh.cancel.load(); }
    void Fail(const std::string& m) { failed = true; if (failMsg.empty()) failMsg = m; }
    void Say(const std::string& l) { if (!lines.empty()) lines += "\n"; lines += l; }
    Outcome Run(const char* label, const std::vector<std::wstring>& args, DWORD timeoutMs, Json* parsed = nullptr, bool critical = true) {
        Status(label);
        std::string shown; for (const auto& a : args) { std::string u = U8(a); if (u.find_first_of("\\/") != std::string::npos) u = FileOf(u); if (!shown.empty()) shown += ' '; shown += u; }
        Outcome o = RunProcess(exe, args, timeoutMs, cwd, sh.cancel);
        Json j; const bool haveJson = ParseText(o.text, j);
        if (parsed) *parsed = j;
        bool logicalOk = true; if (haveJson && j.k == Json::K::Obj && j.Get("ok") != nullptr) logicalOk = j.Flag("ok");
        o.ok = o.started && !o.timedOut && !o.cancelled && o.code == 0 && logicalOk;
        std::string err;
        if (!o.ok) {
            if (o.cancelled) err = "Cancelled.";
            else if (o.timedOut) err = std::string("the engine timed out (") + label + ").";
            else if (haveJson && j.k == Json::K::Obj && !j.Text("error").empty()) err = j.Text("error");
            else if (!o.text.empty()) err = Flat(o.text, 300);
            else err = std::string("the engine stopped with code ") + std::to_string(o.code) + " and said nothing (" + label + ").";
        }
        {   // the raw answer, for the Details box and for the log
            std::lock_guard lock(sh.m);
            sh.details += std::string("== ") + label + " ==\n" + shown + "\n" + (o.text.size() > 20000 ? o.text.substr(0, 20000) + "\n... (cut)" : o.text) + "\n";
            if (sh.details.size() > 90000) sh.details.erase(0, sh.details.size() - 90000);
        }
        gfx::LogLine(logMvs, "run: %s | args: %s | %s | exit %lu | %u ms | said: %s", label, Flat(shown, 300).c_str(), !o.started ? "NOT STARTED" : o.ok ? "ok" : o.cancelled ? "cancelled" : o.timedOut ? "TIMED OUT" : "FAILED", static_cast<unsigned long>(o.code), o.ms, Flat(o.text.empty() ? err : o.text, 600).c_str());
        if (!o.ok && critical) Fail(err);
        if (!o.ok && !critical && !err.empty()) { std::lock_guard lock(sh.m); sh.details += "(not fatal) " + err + "\n"; }
        return o;
    }
};
inline bool Start(const std::string& title, const std::wstring& exe, std::function<void(Ctx&)> body) {
    bool expected = false; if (!sh.busy.compare_exchange_strong(expected, true)) return false;
    { std::lock_guard lock(sh.m); sh.title = title; sh.status = "starting"; sh.result.clear(); sh.details.clear(); sh.startedAt = GetTickCount64(); sh.endedAt = 0; }
    sh.cancel = false;
    std::thread([title, exe, body = std::move(body)] {
        Ctx c; c.exe = exe; { std::error_code ec; c.cwd = std::filesystem::path(exe).parent_path().wstring(); }
        gfx::LogLine(logMvs, "job started: %s", title.c_str());
        try { body(c); } catch (const std::exception& e) { c.Fail(std::string("Internal error: ") + e.what()); } catch (...) { c.Fail("Internal error."); }
        std::string res;
        { std::lock_guard lock(sh.m);
            sh.resultOk = !c.failed;
            res = c.failed ? c.failMsg : (c.lines.empty() ? std::string("Done.") : c.lines);
            if (c.failed && !c.lines.empty()) res += "\n" + c.lines;
            sh.result = res; sh.status.clear(); sh.endedAt = GetTickCount64(); }
        gfx::LogLine(logMvs, "job finished: %s | %s | %s", title.c_str(), c.failed ? "FAILED" : "ok", Flat(res, 400).c_str());
        ++sh.serial; sh.busy = false;
    }).detach();
    return true;
}

// ------------------------------------------------------------------ what the last "read the players" saw
struct PlayerInfo { bool known = false, ok = false; long long chara = -1, moves = 0; std::string error; uint64_t at = 0; };
inline std::mutex playersMutex; inline PlayerInfo players[2];
inline void ReadPlayers(Ctx& c) {   // quiet: a failure here only means "not in a fight yet"
    for (int s = 0; s < 2; ++s) {
        Json j; const Outcome o = c.Run(s == 0 ? "read player 1" : "read player 2", {L"state-t8", std::to_wstring(s)}, 30000, &j, false);
        PlayerInfo pi; pi.known = true; pi.at = GetTickCount64();
        if (o.ok) { pi.ok = true; pi.chara = j.Int("character", -1); pi.moves = j.Int("moves", 0); } else pi.error = j.k == Json::K::Obj && !j.Text("error").empty() ? j.Text("error") : Flat(o.text, 200);
        std::lock_guard lock(playersMutex); players[s] = pi;
    }
}

// ------------------------------------------------------------------ the library of moveset files
struct Entry { std::wstring path; std::string file, label, game; long long size = 0, mtime = 0; bool t7 = false; int valid = -1; std::string info; };   // valid: -1 not checked, 0 bad, 1 ok
inline std::mutex checkedMutex; inline std::map<std::string, std::pair<int, std::string>> checked;   // lower-case file name -> (valid, "game, character")
inline std::string GameKeyOfFile(const std::string& file);
inline std::string LabelOf(const std::string& file) {   // "T8_Jin Kazama (saved 1432).tkmvst" -> "Jin Kazama (saved 1432)"
    std::string s = file; const std::string low = Lower(s);
    if (low.size() > 7 && low.compare(low.size() - 7, 7, ".tkmvst") == 0) s.resize(s.size() - 7);
    if (GameKeyOfFile(s) != "OTHER") s.erase(0, s.find('_') + 1);
    return s;
}
inline std::vector<Entry> ScanLibrary(const std::wstring& dir) {
    std::vector<Entry> r; std::error_code ec; if (dir.empty()) return r;
    for (const auto& e : std::filesystem::directory_iterator(std::filesystem::path(dir), std::filesystem::directory_options::skip_permission_denied, ec)) {
        if (r.size() >= 3000) break;
        std::error_code e2; if (!e.is_regular_file(e2)) continue;
        std::wstring ext = e.path().extension().wstring(); for (auto& ch : ext) ch = static_cast<wchar_t>(towlower(ch));
        if (ext != L".tkmvst") continue;
        Entry en; en.path = e.path().wstring(); en.file = U8(e.path().filename().wstring()); en.label = LabelOf(en.file);
        const auto sz = e.file_size(e2); en.size = e2 ? 0 : static_cast<long long>(sz); { std::error_code e3; const auto lt = e.last_write_time(e3); en.mtime = e3 ? 0 : static_cast<long long>(lt.time_since_epoch().count()); }
        const std::string low = Lower(en.file); en.t7 = low.compare(0, 3, "t7_") == 0; en.game = GameKeyOfFile(en.file);
        { std::lock_guard lock(checkedMutex); const auto it = checked.find(low); if (it != checked.end()) { en.valid = it->second.first; en.info = it->second.second; } }
        r.push_back(std::move(en));
    }
    return r;
}
inline std::filesystem::path UniquePath(const std::filesystem::path& dir, const std::wstring& stem, const std::wstring& ext) {
    std::error_code ec; std::filesystem::path p = dir / (stem + ext);
    for (int i = 2; std::filesystem::exists(p, ec) && i < 1000; ++i) p = dir / (stem + L" (" + std::to_wstring(i) + L")" + ext);
    return p;
}
inline std::wstring SafeName(std::wstring s) { for (auto& c : s) if (c == L'\\' || c == L'/' || c == L':' || c == L'*' || c == L'?' || c == L'"' || c == L'<' || c == L'>' || c == L'|' || c < 32) c = L'_'; return s; }
inline std::filesystem::path FirstTkmvst(const std::filesystem::path& dir) {   // the one file a fresh export folder holds
    std::error_code ec;
    for (const auto& e : std::filesystem::directory_iterator(dir, ec)) { std::wstring x = e.path().extension().wstring(); for (auto& ch : x) ch = static_cast<wchar_t>(towlower(ch)); if (x == L".tkmvst") return e.path(); }
    return {};
}
inline std::wstring TimeStamp4() { std::time_t t = std::time(nullptr); std::tm tmv{}; localtime_s(&tmv, &t); wchar_t b[24]; wcsftime(b, 24, L"%H%M%S", &tmv); return b; }

// ------------------------------------------------------------------ the game's data file (tkdata.bin), found from the running game's own folder
// Steam layout: TEKKEN 8\Polaris\Binaries\Win64\<game>.exe and TEKKEN 8\Polaris\Content\Binary\pak\tkdata.bin
inline std::wstring tkdataOverride;   // a folder (or the file) the player chose; empty = automatic. Kept in step with the setting by the page.
inline std::vector<std::wstring> TkdataCandidates() {
    std::vector<std::wstring> r; wchar_t b[2 * MAX_PATH] = {}; if (!GetModuleFileNameW(nullptr, b, 2 * MAX_PATH)) return r;
    std::filesystem::path p = std::filesystem::path(b).parent_path();
    const auto add = [&](const std::filesystem::path& x) { const std::wstring w = (x / L"Content" / L"Binary" / L"pak" / L"tkdata.bin").lexically_normal().wstring(); if (std::find(r.begin(), r.end(), w) == r.end()) r.push_back(w); };
    for (int up = 0; up < 6 && !p.empty(); ++up, p = p.parent_path()) { add(p); add(p / L"Polaris"); if (p == p.root_path()) break; }
    return r;
}
inline std::wstring TkdataPath() {
    std::error_code ec;
    if (!tkdataOverride.empty()) {
        std::filesystem::path o(tkdataOverride); if (std::filesystem::is_regular_file(o, ec)) return o.wstring();
        const auto f = o / L"tkdata.bin"; if (std::filesystem::is_regular_file(f, ec)) return f.wstring();
        const auto g = o / L"pak" / L"tkdata.bin"; if (std::filesystem::is_regular_file(g, ec)) return g.wstring();
        return f.wstring();   // chosen but not there: show what was chosen
    }
    const auto c = TkdataCandidates();
    for (const auto& w : c) if (std::filesystem::is_regular_file(std::filesystem::path(w), ec)) return w;
    return c.empty() ? std::wstring() : c.front();
}
// Looks for the file when the automatic way fails: Steam's own library list, then the usual places on every drive.
inline std::wstring TkdataScan() {
    std::error_code ec; std::vector<std::filesystem::path> roots;
    const auto addRoot = [&](const std::filesystem::path& r) { if (!r.empty() && std::find(roots.begin(), roots.end(), r) == roots.end()) roots.push_back(r); };
    wchar_t b[2 * MAX_PATH] = {}; if (GetModuleFileNameW(nullptr, b, 2 * MAX_PATH)) { for (std::filesystem::path p = std::filesystem::path(b).parent_path(); !p.empty() && p != p.root_path(); p = p.parent_path()) if (_wcsicmp(p.filename().wstring().c_str(), L"steamapps") == 0) { addRoot(p.parent_path()); break; } }
    for (wchar_t d = L'C'; d <= L'Z'; ++d) { const std::wstring dr = std::wstring(1, d) + L":\\"; if (GetDriveTypeW(dr.c_str()) != DRIVE_FIXED) continue; addRoot(std::filesystem::path(dr) / L"Program Files (x86)" / L"Steam"); addRoot(std::filesystem::path(dr) / L"Program Files" / L"Steam"); addRoot(std::filesystem::path(dr) / L"SteamLibrary"); addRoot(std::filesystem::path(dr) / L"Steam"); addRoot(std::filesystem::path(dr) / L"Games" / L"Steam"); }
    const size_t first = roots.size();
    for (size_t i = 0; i < first; ++i) {   // libraries that Steam lists
        std::ifstream f(roots[i] / L"steamapps" / L"libraryfolders.vdf"); std::string ln;
        while (std::getline(f, ln)) { const size_t k = ln.find("\"path\""); if (k == std::string::npos) continue; const size_t q1 = ln.find('"', k + 6), q2 = q1 == std::string::npos ? q1 : ln.find('"', q1 + 1); if (q2 == std::string::npos) continue; std::string v = ln.substr(q1 + 1, q2 - q1 - 1); std::string u; for (size_t j = 0; j < v.size(); ++j) { if (v[j] == '\\' && j + 1 < v.size() && v[j + 1] == '\\') ++j; u.push_back(v[j]); } addRoot(std::filesystem::path(W(u))); }
    }
    for (const auto& r : roots) {
        const auto g = r / L"steamapps" / L"common" / L"TEKKEN 8";
        for (const auto& f : {g / L"Polaris" / L"Content" / L"Binary" / L"pak" / L"tkdata.bin", g / L"Content" / L"Binary" / L"pak" / L"tkdata.bin"}) if (std::filesystem::is_regular_file(f, ec)) return f.lexically_normal().wstring();
    }
    return {};
}
// A stamp of the game's data file: when the game is patched this changes, so built movesets are out of date.
inline std::string TkdataStamp(const std::wstring& path) {
    std::error_code ec; const auto sz = std::filesystem::file_size(path, ec); if (ec) return {};
    const auto t = std::filesystem::last_write_time(path, ec); if (ec) return {};
    return std::to_string(static_cast<unsigned long long>(sz)) + "-" + std::to_string(static_cast<long long>(t.time_since_epoch().count()));
}
// A fingerprint of a whole file (two 64-bit hashes in one pass) to tell exact copies apart. false = could not read it or cancelled.
inline bool HashFile(const std::wstring& path, std::atomic<bool>& cancel, uint64_t& h1, uint64_t& h2) {
    std::ifstream f(std::filesystem::path(path), std::ios::binary); if (!f) return false;
    std::vector<char> buf(4u << 20); h1 = 0x9E3779B97F4A7C15ULL; h2 = 0xC2B2AE3D27D4EB4FULL;
    while (f) {
        if (cancel.load()) return false;
        f.read(buf.data(), static_cast<std::streamsize>(buf.size())); const size_t n = static_cast<size_t>(f.gcount()); if (!n) break;
        size_t i = 0;
        for (; i + 8 <= n; i += 8) { uint64_t w; memcpy(&w, &buf[i], 8); h1 = (h1 ^ w) * 0x100000001B3ULL; h1 ^= h1 >> 29; h2 = (h2 + w) * 0x9E3779B97F4A7C15ULL; h2 ^= h2 >> 31; }
        for (; i < n; ++i) { const unsigned char b = static_cast<unsigned char>(buf[i]); h1 = (h1 ^ b) * 0x100000001B3ULL; h2 = (h2 + b) * 0x9E3779B97F4A7C15ULL; }
    }
    return !f.bad();   // a read error part-way is not a hash
}
// ------------------------------------------------------------------ what was built from the game's files, and from which version of them
struct Manifest { bool ok = false, complete = false; std::string stamp, date; std::vector<std::string> files; };
inline std::filesystem::path ManifestPath(const std::wstring& lib) { return std::filesystem::path(lib) / L".build_manifest.txt"; }
inline Manifest ReadManifest(const std::wstring& lib) {
    Manifest m; std::ifstream f(ManifestPath(lib)); std::string ln; if (!f) return m;
    while (std::getline(f, ln)) {
        while (!ln.empty() && (ln.back() == '\r' || ln.back() == '\n')) ln.pop_back();
        if (ln.compare(0, 6, "stamp=") == 0) m.stamp = ln.substr(6); else if (ln.compare(0, 5, "date=") == 0) m.date = ln.substr(5);
        else if (ln.compare(0, 9, "complete=") == 0) m.complete = ln.substr(9) == "1"; else if (ln.compare(0, 5, "file=") == 0) m.files.push_back(ln.substr(5));
    }
    m.ok = !m.stamp.empty(); return m;
}
inline void WriteManifest(const std::wstring& lib, const Manifest& m) {
    std::ofstream f(ManifestPath(lib), std::ios::trunc); if (!f) return;
    f << "stamp=" << m.stamp << "\ndate=" << m.date << "\ncomplete=" << (m.complete ? 1 : 0) << "\n"; for (const auto& n : m.files) f << "file=" << n << "\n";
}
inline std::string DateNow() { std::time_t t = std::time(nullptr); std::tm tmv{}; localtime_s(&tmv, &t); char b[32]; strftime(b, sizeof b, "%Y-%m-%d %H:%M", &tmv); return b; }
inline std::set<std::string> ListTkmvst(const std::wstring& lib) {   // lower-case names of the moveset files in the library
    std::set<std::string> r; std::error_code ec;
    for (const auto& e : std::filesystem::directory_iterator(std::filesystem::path(lib), std::filesystem::directory_options::skip_permission_denied, ec)) { std::error_code e2; if (!e.is_regular_file(e2)) continue; std::wstring x = e.path().extension().wstring(); for (auto& c : x) c = static_cast<wchar_t>(towlower(c)); if (x == L".tkmvst") r.insert(U8(e.path().filename().wstring())); }
    return r;
}
inline bool MoveAside(const std::filesystem::path& from, const std::filesystem::path& toDir) {   // never deletes and never overwrites: the file goes into a folder of its own (a name that is already there gets a number)
    std::error_code ec; std::filesystem::create_directories(toDir, ec); auto dst = toDir / from.filename();
    for (int n = 1; n < 1000 && std::filesystem::exists(dst, ec); ++n) { ec.clear(); dst = toDir / (from.stem().wstring() + L" (" + std::to_wstring(n) + L")" + from.extension().wstring()); }
    ec.clear(); if (std::filesystem::exists(dst, ec)) return false;
    ec.clear(); std::filesystem::rename(from, dst, ec); if (!ec) return true;
    ec.clear(); std::filesystem::copy_file(from, dst, std::filesystem::copy_options::none, ec); if (ec) return false;
    std::error_code e2; if (std::filesystem::file_size(dst, e2) != std::filesystem::file_size(from, ec) || e2 || ec) return false;   // the copy is not complete: the original stays where it is
    std::filesystem::remove(from, ec); return !ec;
}

// ------------------------------------------------------------------ which game a moveset file is for (from the start of its name, as the engine names them)
struct GameKind { const char* key; const char* name; bool apply; };
inline const GameKind kGames[] = {{"T8", "Tekken 8", true}, {"T7", "Tekken 7", true}, {"TTT2", "Tekken Tag Tournament 2", false}, {"TREV", "Tekken Revolution", false}, {"T6", "Tekken 6", false}, {"T5", "Tekken 5", false}, {"T4", "Tekken 4", false},
    {"TTT", "Tekken Tag Tournament", false}, {"T3", "Tekken 3", false}, {"T2", "Tekken 2", false}, {"T1", "Tekken", false}};
inline std::string GameKeyOfFile(const std::string& file) {
    const size_t u = file.find('_'); if (u == std::string::npos || u > 6) return "OTHER";
    std::string k = file.substr(0, u); for (auto& c : k) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    for (const auto& g : kGames) if (k == g.key) return g.key;
    return "OTHER";
}
inline const char* GameNameOfKey(const std::string& k) { for (const auto& g : kGames) if (k == g.key) return g.name; return "Other game"; }
inline bool GameCanApply(const std::string& k) { for (const auto& g : kGames) if (k == g.key) return g.apply; return false; }

}  // namespace mvs
