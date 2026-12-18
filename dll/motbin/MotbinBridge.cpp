// MotbinBridge.cpp: puts a moveset.motbin on a fighter of the running game (offline Practice). Reads and writes this process's own memory.
// The method (read the fighter's own moveset first, keep its animation handles, build a copy in game form, swap one pointer, keep the original so it can be put back) follows the public Polaris TKData Mod Editor.
#include "motbin/MotbinBridge.h"
#include "motbin/MotbinData.h"
#include "motbin/MotbinRuntime.h"
#include "motbin/MotbinSerialize.h"
#include <cstdio>
#include <filesystem>
#include <windows.h>
#include <algorithm>
#include <cstring>
#include <mutex>
#include <thread>
#include <vector>

namespace {
struct SlotState { uintptr_t injected = 0, original = 0; bool active = false; };
SlotState g_s[2]; std::mutex g_m;
bool Rd(uintptr_t a, void* out, size_t n) { SIZE_T got = 0; return a && ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<LPCVOID>(a), out, n, &got) && got == n; }
bool Wr(uintptr_t a, const void* in, size_t n) { SIZE_T got = 0; return a && WriteProcessMemory(GetCurrentProcess(), reinterpret_cast<LPVOID>(a), in, n, &got) && got == n; }
bool LiveOk(uintptr_t mot, bool* written = nullptr) { char sig[3] = {}; uint8_t w = 0; if (!mot || !Rd(mot + 8, sig, 3) || !Rd(mot + 2, &w, 1)) return false; if (written) *written = w != 0; return sig[0] == 'T' && sig[1] == 'E' && sig[2] == 'K'; }
void FreeLater(uintptr_t a) { if (!a) return; std::thread([a]() { Sleep(5000); VirtualFree(reinterpret_cast<LPVOID>(a), 0, MEM_RELEASE); }).detach(); }   // the game may still hold pointers for a moment
}

namespace motbridge {
bool CheckFolder(const std::string& folder, uint64_t& moves, bool& exact, std::string& msg) {
    moves = 0; exact = false; MotbinData d = LoadMotbin(folder);
    if (!d.loaded || d.moves.empty()) { msg = "could not be read" + (d.errorMsg.empty() ? std::string() : ": " + d.errorMsg); return false; }
    moves = d.moves.size(); const std::vector<uint8_t> re = RebuildMotbinBytes(d);
    std::string p = folder; if (!p.empty() && p.back() != '\\' && p.back() != '/') p += '\\'; p += "moveset.motbin";
    FILE* f = nullptr; if (fopen_s(&f, p.c_str(), "rb") != 0 || !f) { msg = "read, but the file could not be opened again"; return true; }
    std::vector<uint8_t> orig; { fseek(f, 0, SEEK_END); const long n = ftell(f); fseek(f, 0, SEEK_SET); if (n > 0) { orig.resize(static_cast<size_t>(n)); if (fread(orig.data(), 1, orig.size(), f) != orig.size()) orig.clear(); } fclose(f); }
    exact = !re.empty() && re == orig; msg = exact ? "reads and rebuilds exactly" : "read, but a rebuilt copy is not identical to the file"; return true;
}
bool Extract(uintptr_t playerAddr, uintptr_t motOff, const std::string& dest, const std::string& code, const std::string& charName, const std::string& version, uint64_t& moves, std::string& msg) {
    moves = 0; if (!playerAddr || !motOff || dest.empty()) { msg = "No fighter."; return false; }
    uintptr_t mot = 0; if (!Rd(playerAddr + motOff, &mot, 8) || !LiveOk(mot)) { msg = "The fighter's moveset does not look right (no TEK mark), so nothing was saved."; return false; }
    constexpr size_t kHdr = 0x318, kMax = 64u * 1024u * 1024u;
    static const struct { size_t p, c, s; } kBlocks[] = {{0x168, 0x178, 0x70}, {0x180, 0x188, 0x14}, {0x190, 0x198, 0x18}, {0x1A0, 0x1A8, 0xE0}, {0x1B0, 0x1B8, 0x10}, {0x1C0, 0x1C8, 0x02}, {0x1D0, 0x1D8, 0x28}, {0x1E0, 0x1E8, 0x28}, {0x1F0, 0x1F8, 0x04}, {0x200, 0x208, 0x28}, {0x210, 0x218, 0x20}, {0x220, 0x228, 0x20}, {0x230, 0x238, 0x448}, {0x240, 0x248, 0x0C}, {0x250, 0x258, 0x10}, {0x260, 0x268, 0x08}, {0x270, 0x278, 0x04}, {0x280, 0x288, 0x0C}, {0x290, 0x298, 0x10}, {0x2A0, 0x2A8, 0x18}};
    std::vector<uint8_t> hdr(kHdr); if (!Rd(mot, hdr.data(), kHdr)) { msg = "Could not read the fighter's moveset header."; return false; }
    uintptr_t maxEnd = mot + kHdr;
    for (const auto& b : kBlocks) { uint64_t ptr = 0, cnt = 0; memcpy(&ptr, &hdr[b.p], 8); memcpy(&cnt, &hdr[b.c], 8); if (!ptr || !cnt || ptr < mot + kHdr || ptr > mot + kMax || cnt > 100000) continue; const uintptr_t end = static_cast<uintptr_t>(ptr) + static_cast<uintptr_t>(cnt) * b.s; if (end > mot + kMax) continue; if (end > maxEnd) maxEnd = end; }
    const size_t total = maxEnd - mot; if (total < kHdr || total > kMax) { msg = "The moveset size looks wrong (" + std::to_string(total) + " bytes), so nothing was saved."; return false; }
    std::vector<uint8_t> raw(total); if (!Rd(mot, raw.data(), total)) { msg = "Could not read the fighter's moveset from the game."; return false; }
    uint64_t mc = 0, mp = 0; memcpy(&mp, &raw[0x230], 8); memcpy(&mc, &raw[0x238], 8); if (!mc || mc > 20000) { msg = "The moveset has no usable move list."; return false; }
    uint32_t compileDate = 0; memcpy(&compileDate, &raw[0x04], 4); char d1[32], d2[48]; snprintf(d1, sizeof d1, "%08u.000000", compileDate); snprintf(d2, sizeof d2, "%08u.000000 00:00:00.000", compileDate);
    MotbinNameData names; names.charName = charName + "_n"; names.charCreator = "Polaris8"; names.date = d1; names.fullDate = d2; names.moves.assign(static_cast<size_t>(mc), MotbinNameData::MoveNameEntry{});   // names are not kept in the game: the moves are saved without readable names
    const std::vector<uint8_t> out = ExportLoaderBin(raw, static_cast<uint64_t>(mot), &names);
    if (out.empty()) { msg = "The moveset could not be converted to the file format."; return false; }
    std::error_code ec; std::filesystem::create_directories(std::filesystem::path(dest), ec); if (ec) { msg = "Could not create the folder: " + ec.message(); return false; }
    std::string p = dest; if (p.back() != '\\' && p.back() != '/') p += '\\';
    { FILE* f = nullptr; if (fopen_s(&f, (p + "moveset.motbin").c_str(), "wb") != 0 || !f) { msg = "Could not create moveset.motbin in the folder."; return false; } const bool ok = fwrite(out.data(), 1, out.size(), f) == out.size(); fclose(f); if (!ok) { msg = "Could not write moveset.motbin."; return false; } }
    { FILE* f = nullptr; if (fopen_s(&f, (p + "moveset.ini").c_str(), "wb") == 0 && f) { fprintf(f, "[Info]\r\nOriginalCharacter=%s\r\nVersion=%s\r\nDefaultTarget=%s\r\n", code.c_str(), version.c_str(), code.c_str()); fclose(f); } }
    MotbinData chk = LoadMotbin(dest); if (!chk.loaded || chk.moves.size() != static_cast<size_t>(mc)) { msg = "Saved, but the file did not read back correctly (" + std::to_string(chk.moves.size()) + " of " + std::to_string(mc) + " moves). Do not rely on it."; moves = chk.moves.size(); return false; }
    moves = mc; msg = "Saved " + std::to_string(mc) + " moves (" + std::to_string(out.size() / 1024) + " KB) to " + dest + "."; return true;
}

bool CanRestore(int slot) { if (slot < 0 || slot > 1) return false; std::lock_guard<std::mutex> lk(g_m); return g_s[slot].active && g_s[slot].original; }

bool Inject(const std::string& folder, int slot, uintptr_t playerAddr, uintptr_t motOff, std::string& msg) {
    if (slot < 0 || slot > 1 || !playerAddr || !motOff) { msg = "No fighter to put the moveset on."; return false; }
    std::lock_guard<std::mutex> lk(g_m);
    MotbinData d = LoadMotbin(folder);
    if (!d.loaded || d.moves.empty()) { msg = "Could not read moveset.motbin" + (d.errorMsg.empty() ? std::string(".") : ": " + d.errorMsg); return false; }
    uintptr_t liveMot = 0; uint32_t chara = 0;
    if (!Rd(playerAddr + motOff, &liveMot, 8) || !LiveOk(liveMot)) { msg = "The fighter's own moveset does not look right, so nothing was changed."; return false; }
    Rd(playerAddr + 0x168, &chara, 4);
    SlotState& st = g_s[slot];
    if (st.active && st.injected && st.injected != liveMot) {   // the game loaded a new fight since our last injection: our old block is orphaned
        bool w = false; if (LiveOk(st.injected, &w) && w) VirtualFree(reinterpret_cast<LPVOID>(st.injected), 0, MEM_RELEASE); st = SlotState{};
    }
    // keep the fighter's animation handles: they belong to the fighter that is loaded, not to the file
    { uint64_t movesAbs = 0, cnt = 0;
      if (Rd(liveMot + 0x230, &movesAbs, 8) && Rd(liveMot + 0x238, &cnt, 8) && movesAbs && cnt && cnt < 20000) {
          const size_t n = (std::min)(d.moves.size(), static_cast<size_t>(cnt)); std::vector<uint8_t> blk(static_cast<size_t>(cnt) * 0x448);
          if (Rd(static_cast<uintptr_t>(movesAbs), blk.data(), blk.size())) for (size_t i = 0; i < n; ++i) { uint32_t lo = 0, hi = 0; memcpy(&lo, &blk[i * 0x448 + 0x50], 4); memcpy(&hi, &blk[i * 0x448 + 0x54], 4); if (lo) d.moves[i].anim_handle_lo = lo; if (hi) d.moves[i].anim_handle_hi = hi; } } }
    const std::vector<uint8_t> state1 = RebuildMotbinBytes(d);
    if (state1.empty()) { msg = "Could not prepare the moveset (rebuild failed). Nothing was changed."; return false; }
    std::vector<uint8_t> live(state1.size()); if (!Rd(liveMot, live.data(), live.size())) live.clear();
    const size_t allocSize = state1.size() + 2;
    LPVOID mem = VirtualAlloc(nullptr, allocSize, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!mem) { msg = "Not enough memory to prepare the moveset. Nothing was changed."; return false; }
    const uintptr_t target = reinterpret_cast<uintptr_t>(mem); std::string err;
    std::vector<uint8_t> blob = BuildRuntimeBlob(state1, d, static_cast<uint64_t>(target), chara, err, live.empty() ? nullptr : live.data(), live.size(), live.empty() ? 0 : static_cast<uint64_t>(liveMot));
    if (blob.empty() || blob.size() > allocSize) { VirtualFree(mem, 0, MEM_RELEASE); msg = err.empty() ? "Could not convert the moveset. Nothing was changed." : "Could not convert the moveset: " + err; return false; }
    if (!Wr(target, blob.data(), blob.size())) { VirtualFree(mem, 0, MEM_RELEASE); msg = "Could not write the moveset. Nothing was changed."; return false; }
    bool w = false; if (!LiveOk(target, &w) || !w) { VirtualFree(mem, 0, MEM_RELEASE); msg = "The prepared moveset failed its own check. Nothing was changed."; return false; }
    if (!Wr(playerAddr + motOff, &target, 8)) { VirtualFree(mem, 0, MEM_RELEASE); msg = "Could not hand the moveset to the fighter. Nothing was changed."; return false; }
    uintptr_t prev = 0; if (st.active && st.injected && st.injected == liveMot && st.injected != st.original) prev = st.injected;   // injecting again on top of our own copy
    if (!st.original) st.original = liveMot;
    st.injected = target; st.active = true; if (prev) FreeLater(prev);
    msg = "Done: " + std::to_string(d.moves.size()) + " moves are now on player " + std::to_string(slot + 1) + " (" + std::to_string(blob.size() / 1024) + " KB). The fighter's own animations are still used.";
    return true;
}

bool Restore(int slot, uintptr_t playerAddr, uintptr_t motOff, std::string& msg) {
    if (slot < 0 || slot > 1 || !playerAddr || !motOff) { msg = "No fighter."; return false; }
    std::lock_guard<std::mutex> lk(g_m); SlotState& st = g_s[slot];
    if (!st.active || !st.original) { msg = "Nothing to put back for this player."; return false; }
    bool w = false; if (!LiveOk(st.original, &w) || !w) { uintptr_t cur = 0; Rd(playerAddr + motOff, &cur, 8); if (cur != st.injected) { if (st.injected) FreeLater(st.injected); st = SlotState{}; msg = "The game has loaded a new fight, so the normal moveset is already back."; return true; } msg = "The normal moveset is no longer in memory, so it cannot be put back. Restart the fight."; return false; }
    if (!Wr(playerAddr + motOff, &st.original, 8)) { msg = "Could not put the normal moveset back."; return false; }
    FreeLater(st.injected); st = SlotState{}; msg = "The normal moveset is back on player " + std::to_string(slot + 1) + "."; return true;
}
}
