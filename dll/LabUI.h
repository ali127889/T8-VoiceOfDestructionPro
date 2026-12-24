// RESEARCH LAB: a read-only tool to find and understand addresses in the running game (included inside namespace menu, after DiagUI.h).
// Nothing here ever WRITES to the game. Nothing runs until the player ticks "Allow the lab" and presses a button, and nothing runs in the
// background otherwise. All results can be copied, saved as text files (t8lab_*.txt / t8lab_watch.log) and sent along with the diagnostics zip.
#pragma once
#include <ctime>
#include <iterator>
#include <filesystem>
#include <sstream>
#include <fstream>
#include <map>
#ifndef MEM_COMMIT
#define MEM_COMMIT 0x1000
#endif

static const int kLabSz[6] = {4, 8, 4, 8, 1, 2};
static const char* kLabTypeNames[6] = {"4 bytes (whole number)", "8 bytes (whole number)", "Float (decimal, 4 bytes)", "Double (decimal, 8 bytes)", "1 byte", "2 bytes (whole number)"};
struct LabVal { bool f = false; long long i = 0; double d = 0; };

// ---------- reading the game's own memory (read only) ----------
static bool LabRead(uintptr_t a, void* buf, size_t n) { SIZE_T got = 0; return a && ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<LPCVOID>(a), buf, n, &got) && got == n; }
static uintptr_t LabBase() { return reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)); }
struct LabSection { std::string name; uint32_t rva = 0, size = 0, flags = 0; };
struct LabModule { uintptr_t base = 0; uint32_t size = 0, stamp = 0; std::vector<LabSection> sec; bool ok = false; };
static LabModule LabModuleInfo() {   // read from the PE header in memory, by byte offsets
    LabModule m; m.base = LabBase(); uint8_t h[1024]{}; if (!m.base || !LabRead(m.base, h, sizeof h)) return m;
    uint32_t pe = 0; std::memcpy(&pe, h + 0x3C, 4); if (pe + 0x108 > sizeof h || h[pe] != 'P' || h[pe + 1] != 'E') return m;
    uint16_t ns = 0, opt = 0; std::memcpy(&ns, h + pe + 6, 2); std::memcpy(&opt, h + pe + 20, 2); std::memcpy(&m.stamp, h + pe + 8, 4); std::memcpy(&m.size, h + pe + 24 + 56, 4);
    const uint32_t st = pe + 24 + opt; if (ns > 40) ns = 40;
    for (uint16_t i = 0; i < ns; ++i) {
        uint8_t s[40]{}; if (!LabRead(m.base + st + i * 40, s, 40)) break; LabSection x; x.name.assign(reinterpret_cast<char*>(s), strnlen(reinterpret_cast<char*>(s), 8));
        std::memcpy(&x.size, s + 8, 4); std::memcpy(&x.rva, s + 12, 4); std::memcpy(&x.flags, s + 36, 4); m.sec.push_back(x);
    }
    m.ok = !m.sec.empty(); return m;
}
static LabVal LabDecode(int t, const uint8_t* p) {
    LabVal v;
    switch (t) {
        case 0: { int32_t x; std::memcpy(&x, p, 4); v.i = x; v.d = x; break; }
        case 1: { int64_t x; std::memcpy(&x, p, 8); v.i = x; v.d = static_cast<double>(x); break; }
        case 2: { float x; std::memcpy(&x, p, 4); v.f = true; v.d = x; v.i = static_cast<long long>(x); break; }
        case 3: { double x; std::memcpy(&x, p, 8); v.f = true; v.d = x; v.i = static_cast<long long>(x); break; }
        case 4: { v.i = *p; v.d = *p; break; }
        default: { int16_t x; std::memcpy(&x, p, 2); v.i = x; v.d = x; break; }
    }
    return v;
}
static std::string LabFmt(int t, const uint8_t* p) {
    const LabVal v = LabDecode(t, p); char b[96];
    if (v.f) std::snprintf(b, sizeof b, "%.4f", v.d); else std::snprintf(b, sizeof b, "%lld (0x%llX)", v.i, static_cast<unsigned long long>(v.i));
    return b;
}
static bool LabParseVal(int t, const char* s, LabVal& v) {
    if (!s || !*s) return false; char* e = nullptr; v = LabVal{};
    if (t == 2 || t == 3) { v.f = true; v.d = std::strtod(s, &e); v.i = static_cast<long long>(v.d); } else { v.i = std::strtoll(s, &e, 0); v.d = static_cast<double>(v.i); }
    return e && e != s;
}
static bool LabEq(const LabVal& a, const LabVal& b) { return a.f ? std::fabs(a.d - b.d) <= 0.0005 + 1e-6 * std::fabs(b.d) : a.i == b.i; }
static std::string LabHex(uint64_t v) { char b[32]; std::snprintf(b, sizeof b, "0x%llX", static_cast<unsigned long long>(v)); return b; }
static std::string LabModText(uintptr_t a, const LabModule& m) {   // "T8+0x959A320" when the address is inside the game's program, else the plain address
    if (m.ok && a >= m.base && a < m.base + m.size) return "T8+" + LabHex(a - m.base); return LabHex(a);
}
static std::filesystem::path LabDir() { return MhDir(); }
static std::mutex labFileMutex;
static void LabLog(const std::string& line) {   // t8lab.log: what the lab did (so a zip tells what was pressed)
    gfx::AppendAsync((LabDir() / "t8lab.log").wstring(), gfx::LogStamp(true) + "  " + line + "\n");
}
static void LabWriteText(const char* name, const std::string& text) { std::lock_guard lk(labFileMutex); std::ofstream f(LabDir() / name, std::ios::trunc); if (f) f << text; }

// ---------- value search ----------
struct LabScanState {
    std::mutex m; std::vector<uint64_t> addr, prev; std::atomic<bool> busy{false}, cancel{false}; std::atomic<int> pct{0};
    std::string status = "No search yet."; int type = 0; bool have = false;
};
static LabScanState labScan;
struct LabRegion { uintptr_t a; size_t n; };
// The big search (everything writable in the game): millions of matches are kept compactly (4 bytes each, as spot numbers) until fewer than 4 million are left, then the normal list takes over and every button works.
struct LabBigSet { std::vector<LabRegion> reg; std::vector<uint64_t> base; std::vector<std::vector<uint32_t>> ch; uint64_t n = 0; int al = 4; };
static LabBigSet labBig; static std::atomic<bool> labBigOn{false}; static std::atomic<uint64_t> labBigN{0}; static bool labBigStep4 = true;
static const uint64_t kLabBigCap = 64000000ull;
static void LabBigClear() { labBigOn = false; labBigN = 0; LabBigSet e; labBig = std::move(e); }
static std::vector<LabRegion> LabRegions(int scope, const LabModule& mod) {   // 0 the program's data (writable sections), 1 the whole program image, 2 everything writable in the game's memory
    std::vector<LabRegion> r;
    if (scope <= 1) { for (const auto& s : mod.sec) { if (scope == 0 && !(s.flags & 0x80000000u)) continue; if (s.size) r.push_back({mod.base + s.rva, s.size}); } return r; }
    uintptr_t a = 0x10000; MEMORY_BASIC_INFORMATION mbi{};
    while (a < 0x7FFFFFFE0000ull && VirtualQuery(reinterpret_cast<LPCVOID>(a), &mbi, sizeof mbi)) {
        const uintptr_t b = reinterpret_cast<uintptr_t>(mbi.BaseAddress); const bool w = (mbi.Protect & (PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)) != 0;
        if (mbi.State == MEM_COMMIT && w && !(mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS | 0x400)) && mbi.RegionSize <= (1ull << 30)) r.push_back({b, mbi.RegionSize});
        const uintptr_t nx = b + mbi.RegionSize; if (nx <= a) break; a = nx;
    }
    return r;
}
static bool LabCmp(int mode, const LabVal& v, const LabVal& pv, const LabVal& lo, const LabVal& hi) {   // modes: 0 exact, 1 changed, 2 unchanged, 3 increased, 4 decreased, 5 between, 6 unknown (first scan only)
    switch (mode) {
        case 0: return LabEq(v, lo);
        case 1: return !LabEq(v, pv);
        case 2: return LabEq(v, pv);
        case 3: return v.f || pv.f ? v.d > pv.d : v.i > pv.i;
        case 4: return v.f || pv.f ? v.d < pv.d : v.i < pv.i;
        case 5: return v.d >= lo.d && v.d <= hi.d;
        default: return true;
    }
}
static bool LabFreshBlocks(uintptr_t& b1, uintptr_t& b2, uint32_t& blk, int& frame);   // the newest rollback copy of both fighters' data (defined below)
static uintptr_t LabAddrNow(uint64_t enc, uintptr_t b1, uintptr_t b2) { if (!(enc >> 63)) return static_cast<uintptr_t>(enc); const uint64_t off = enc & 0xFFFFFFFFFFFFull; const int pl = static_cast<int>((enc >> 56) & 1); const uintptr_t b = pl ? b2 : b1; return b ? b + static_cast<uintptr_t>(off) : 0; }
static uint64_t LabEnc(int player, uint64_t off) { return (1ull << 63) | (static_cast<uint64_t>(player & 1) << 56) | off; }
static void LabFirstScanBlockBody(int type, int scope, int mode, LabVal lo, LabVal hi) {   // scope 3: both fighters' data, stored as "P1 +offset" so it survives the game's rollback copies moving
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
    uintptr_t b[2]{}; uint32_t blk = 0; int fr = 0; const int sz = kLabSz[type], al = sz >= 2 ? sz : 1;
    if (!LabFreshBlocks(b[0], b[1], blk, fr)) { std::lock_guard lk(labScan.m); labScan.status = "Fighter data not found. Be in a fight (training mode is best) and try again."; labScan.pct = 100; labScan.busy = false; return; }
    std::vector<uint64_t> A, P; std::vector<uint8_t> buf(blk + 16);
    for (int pl = 0; pl < 2; ++pl) { if (!LabRead(b[pl], buf.data(), blk)) continue;
        for (uint32_t i = 0; i + sz <= blk; i += al) { const LabVal v = LabDecode(type, buf.data() + i); if (!LabCmp(mode, v, v, lo, hi)) continue; uint64_t raw = 0; std::memcpy(&raw, buf.data() + i, sz); A.push_back(LabEnc(pl, i)); P.push_back(raw); } }
    { std::lock_guard lk(labScan.m); LabBigClear(); labScan.addr.swap(A); labScan.prev.swap(P); labScan.type = type; labScan.have = true; labScan.status = std::to_string(labScan.addr.size()) + " match(es) in the fighters' data (frame " + std::to_string(fr) + ")."; }
    LabLog("first scan (fighter data) done: " + labScan.status); labScan.pct = 100; labScan.busy = false;
}
static void LabFirstScanBlock(int type, int scope, int mode, LabVal lo, LabVal hi) { try { LabFirstScanBlockBody(type, scope, mode, lo, hi); } catch (...) { labScan.busy = false; { std::lock_guard lk(labScan.m); labScan.status = "Stopped by an error."; } } }
static void LabFirstScanBigBody(int type, int mode, LabVal lo, LabVal hi);
static void LabFirstScanBody(int type, int scope, int mode, LabVal lo, LabVal hi) {
    if (scope == 2 && (mode == 0 || mode == 5)) { LabFirstScanBigBody(type, mode, lo, hi); return; }   // everything writable + a value: the big search (no 4 million limit)
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
    const uint64_t t0 = GetTickCount64(); const LabModule mod = LabModuleInfo(); const auto regs = LabRegions(scope, mod); const int sz = kLabSz[type], al = sz >= 2 ? sz : 1;
    uint64_t total = 0; for (auto& r : regs) total += r.n; if (!total) total = 1;
    std::vector<uint64_t> A, P; const size_t cap = 4000000; bool capped = false; uint64_t done = 0; std::vector<uint8_t> buf(1 << 20 | 16);
    for (const auto& r : regs) {
        for (size_t off = 0; off < r.n && !labScan.cancel.load() && !capped; off += (1 << 20)) {
            const size_t n = (std::min)(static_cast<size_t>(1 << 20), r.n - off); done += n;
            if (!LabRead(r.a + off, buf.data(), n)) continue;
            for (size_t i = 0; i + sz <= n; i += al) {
                const LabVal v = LabDecode(type, buf.data() + i); if (!LabCmp(mode, v, v, lo, hi)) continue;
                if (A.size() >= cap) { capped = true; break; }
                uint64_t raw = 0; std::memcpy(&raw, buf.data() + i, sz); A.push_back(r.a + off + i); P.push_back(raw);
            }
            labScan.pct = static_cast<int>(done * 100 / total); Sleep(0);
        }
        if (labScan.cancel.load() || capped) break; Sleep(1);
    }
    { std::lock_guard lk(labScan.m);
      if (labScan.cancel.load()) { labScan.status = "Cancelled."; }
      else if (capped) { labScan.status = "Too many matches (over 4 million). Use a real value, 'between', or a smaller area, then scan again."; labScan.addr.clear(); labScan.prev.clear(); labScan.have = false; }
      else { LabBigClear(); labScan.addr.swap(A); labScan.prev.swap(P); labScan.type = type; labScan.have = true; labScan.status = std::to_string(labScan.addr.size()) + " match(es) in " + std::to_string((GetTickCount64() - t0) / 1000.0).substr(0, 4) + " s."; } }
    LabLog("first scan done: " + labScan.status); labScan.pct = 100; labScan.busy = false;
}
static void LabFirstScan(int type, int scope, int mode, LabVal lo, LabVal hi) { try { LabFirstScanBody(type, scope, mode, lo, hi); } catch (...) { labScan.busy = false; { std::lock_guard lk(labScan.m); labScan.status = "Stopped by an error."; } } }
// ---------- the big search: first scan and narrowing over the whole writable game memory ----------
template <class T, class F> static inline void LabFastLoop(const uint8_t* b, size_t n, size_t al, T t, F&& emit) { for (size_t i = 0; i + sizeof(T) <= n; i += al) { T x; std::memcpy(&x, b + i, sizeof(T)); if (x == t) emit(i); } }
static void LabBigNarrow(LabBigSet& in, int type, int mode, LabVal lo, LabVal hi, LabBigSet& out, std::vector<uint64_t>& LA, std::vector<uint64_t>& LP, bool& listOk, const std::atomic<bool>& cancel, std::atomic<int>* pct) {   // mode 7 keeps everything (used to turn a short compact list into the normal list)
    const int sz = kLabSz[type], al = in.al; out.reg = in.reg; out.base = in.base; out.al = al; out.n = 0; listOk = true;
    std::vector<uint8_t> win(65536); uintptr_t winA = 0; size_t winN = 0; size_t ri = 0; uint64_t k = 0;
    auto keep = [&](uint32_t slot, uintptr_t a, const uint8_t* p) {
        const LabVal v = LabDecode(type, p); if (!LabCmp(mode, v, v, lo, hi)) return;
        if (out.ch.empty() || out.ch.back().size() >= (1u << 20)) { out.ch.emplace_back(); out.ch.back().reserve(1u << 20); }
        out.ch.back().push_back(slot); ++out.n;
        if (listOk) { if (LA.size() >= 4000000) { listOk = false; std::vector<uint64_t>().swap(LA); std::vector<uint64_t>().swap(LP); } else { uint64_t raw = 0; std::memcpy(&raw, p, sz); LA.push_back(a); LP.push_back(raw); } }
    };
    for (const auto& c : in.ch) for (const uint32_t slot : c) {
        if (cancel.load()) return;
        while (ri + 1 < in.reg.size() && slot >= in.base[ri + 1]) ++ri;
        const uintptr_t a = in.reg[ri].a + static_cast<uintptr_t>(slot - in.base[ri]) * al; const uintptr_t regEnd = in.reg[ri].a + in.reg[ri].n;
        if (!(winN && a >= winA && a + sz <= winA + winN)) {
            winA = a & ~static_cast<uintptr_t>(4095); const size_t want = (std::min)(win.size(), static_cast<size_t>(regEnd - winA)); winN = want && LabRead(winA, win.data(), want) ? want : 0;
            if (!winN || a + sz > winA + winN) { winN = 0; uint8_t one[8]{}; if (LabRead(a, one, sz)) keep(slot, a, one); ++k; continue; }
        }
        keep(slot, a, win.data() + (a - winA));
        if ((++k & 0xFFFF) == 0) { if (pct) *pct = static_cast<int>(k * 100 / (in.n + 1)); Sleep(0); }
    }
}
static void LabFirstScanBigBody(int type, int mode, LabVal lo, LabVal hi) {
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
    const uint64_t t0 = GetTickCount64(); const LabModule mod = LabModuleInfo(); const int sz = kLabSz[type], al = (sz >= 4 || !labBigStep4) ? sz : 4;
    LabBigSet nb; nb.al = al; nb.reg = LabRegions(2, mod); nb.base.resize(nb.reg.size());
    uint64_t cum = 0, total = 0; for (size_t r = 0; r < nb.reg.size(); ++r) { nb.base[r] = cum; cum += nb.reg[r].n / al; total += nb.reg[r].n; } if (!total) total = 1;
    if (cum > 0xFFFFFFFFull) { { std::lock_guard lk(labScan.m); labScan.status = "The game's memory is too big to search every single byte. Tick 'only look every 4th spot' (1 and 2 byte numbers), or use the 4 bytes type."; } LabLog("first scan (big): too many spots"); labScan.pct = 100; labScan.busy = false; return; }
    const bool fast = mode == 0 && type != 2 && type != 3 && lo.i >= 0 && (sz == 8 || lo.i < (1ll << (8 * sz - 1)));
    std::vector<uint8_t> buf((1 << 20) + 16); uint64_t done = 0; bool capped = false;
    auto emit = [&](size_t r, size_t off, size_t i) { if (nb.n >= kLabBigCap) { capped = true; return; } auto& c = nb.ch; if (c.empty() || c.back().size() >= (1u << 20)) { c.emplace_back(); c.back().reserve(1u << 20); } c.back().push_back(static_cast<uint32_t>(nb.base[r] + (off + i) / al)); ++nb.n; };
    for (size_t r = 0; r < nb.reg.size() && !labScan.cancel.load() && !capped; ++r) {
        const LabRegion g = nb.reg[r];
        for (size_t off = 0; off < g.n && !labScan.cancel.load() && !capped; off += (1 << 20)) {
            const size_t n = (std::min)(static_cast<size_t>(1 << 20), g.n - off); done += n;
            if (!LabRead(g.a + off, buf.data(), n)) continue;
            if (fast) { auto em = [&](size_t i) { emit(r, off, i); }; switch (sz) { case 1: LabFastLoop<uint8_t>(buf.data(), n, al, static_cast<uint8_t>(lo.i), em); break; case 2: LabFastLoop<uint16_t>(buf.data(), n, al, static_cast<uint16_t>(lo.i), em); break; case 4: LabFastLoop<uint32_t>(buf.data(), n, al, static_cast<uint32_t>(lo.i), em); break; default: LabFastLoop<uint64_t>(buf.data(), n, al, static_cast<uint64_t>(lo.i), em); break; } }
            else for (size_t i = 0; i + sz <= n; i += al) { const LabVal v = LabDecode(type, buf.data() + i); if (LabCmp(mode, v, v, lo, hi)) emit(r, off, i); }
            labScan.pct = static_cast<int>(done * 100 / total); Sleep(0);
        }
    }
    if (labScan.cancel.load()) { std::lock_guard lk(labScan.m); labScan.status = "Cancelled."; }
    else if (capped) { std::lock_guard lk(labScan.m); labScan.status = "Too many matches (over 64 million), even kept compactly. Start when the number is rarer: for example at a 1-0 score type 1 (not 0), or use the 4 bytes type."; labScan.addr.clear(); labScan.prev.clear(); labScan.have = false; LabBigClear(); }
    else if (nb.n <= 4000000) {
        LabBigSet out; std::vector<uint64_t> LA, LP; bool ok = true; LabBigNarrow(nb, type, 7, lo, hi, out, LA, LP, ok, labScan.cancel, &labScan.pct);
        std::lock_guard lk(labScan.m); labBigOn = false; labBigN = 0; labBig = LabBigSet{};
        if (labScan.cancel.load()) labScan.status = "Cancelled."; else { labScan.addr.swap(LA); labScan.prev.swap(LP); labScan.type = type; labScan.have = true; labScan.status = std::to_string(labScan.addr.size()) + " match(es) in " + std::to_string((GetTickCount64() - t0) / 1000.0).substr(0, 4) + " s."; }
    } else {
        std::lock_guard lk(labScan.m); labScan.addr.clear(); labScan.prev.clear(); labBig = std::move(nb); labBigN = labBig.n; labBigOn = true; labScan.type = type; labScan.have = true;
        labScan.status = std::to_string(labBigN.load()) + " matches, kept in a compact list (" + std::to_string((GetTickCount64() - t0) / 1000.0).substr(0, 4) + " s). Narrow with 'It is exactly' (the number now on screen). When under 4 million are left, every button works.";
    }
    LabLog("first scan (big) done: " + labScan.status); labScan.pct = 100; labScan.busy = false;
}
static void LabNextScanBig(int mode, LabVal lo, LabVal hi) {
    if (mode != 0 && mode != 5) { { std::lock_guard lk(labScan.m); labScan.status = "While millions are left only 'It is exactly' (or 'between') works: the game's memory is too big to compare step by step. Use it with the number now on screen; when under 4 million are left, every button works."; } LabLog("narrow refused (big list): mode " + std::to_string(mode)); labScan.busy = false; return; }
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
    int type; { std::lock_guard lk(labScan.m); type = labScan.type; }
    LabBigSet out; std::vector<uint64_t> LA, LP; bool ok = true; LabBigNarrow(labBig, type, mode, lo, hi, out, LA, LP, ok, labScan.cancel, &labScan.pct);
    { std::lock_guard lk(labScan.m);
      if (labScan.cancel.load()) labScan.status = "Cancelled (the list is unchanged).";
      else if (ok && out.n <= 4000000) { labScan.addr.swap(LA); labScan.prev.swap(LP); labBigOn = false; labBigN = 0; labBig = LabBigSet{}; labScan.status = std::to_string(labScan.addr.size()) + " match(es) left. Every button works now."; }
      else { labBig = std::move(out); labBigN = labBig.n; labScan.status = std::to_string(labBigN.load()) + " matches left (compact list). Keep using 'It is exactly'."; } }
    LabLog("next scan (big) done: " + labScan.status); labScan.pct = 100; labScan.busy = false;
}
static void LabNextScanBody(int mode, LabVal lo, LabVal hi) {
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
    std::vector<uint64_t> A, P; int type; { std::lock_guard lk(labScan.m); A = labScan.addr; P = labScan.prev; type = labScan.type; }
    const int sz = kLabSz[type]; std::vector<uint64_t> NA, NP; NA.reserve(A.size() / 4 + 8); NP.reserve(A.size() / 4 + 8);
    std::vector<uint8_t> win(65536); uintptr_t winA = 0; size_t winN = 0;
    uintptr_t fb1 = 0, fb2 = 0; { uint32_t bk = 0; int fr = 0; LabFreshBlocks(fb1, fb2, bk, fr); }
    for (size_t k = 0; k < A.size() && !labScan.cancel.load(); ++k) {
        if (A[k] >> 63) { const uintptr_t ba = LabAddrNow(A[k], fb1, fb2); uint8_t one[8]{}, pb[8]{}; if (!ba || !LabRead(ba, one, sz)) continue; std::memcpy(pb, &P[k], 8); const LabVal v = LabDecode(type, one), pv = LabDecode(type, pb);
            if (LabCmp(mode, v, pv, lo, hi)) { uint64_t raw = 0; std::memcpy(&raw, one, sz); NA.push_back(A[k]); NP.push_back(raw); } continue; }
        const uintptr_t a = static_cast<uintptr_t>(A[k]);
        if (!(winN && a >= winA && a + sz <= winA + winN)) { winA = a & ~static_cast<uintptr_t>(4095); winN = LabRead(winA, win.data(), win.size()) ? win.size() : 0; if (!(winN && a + sz <= winA + winN)) { winN = 0; uint8_t one[8]{}; if (!LabRead(a, one, sz)) continue; uint64_t raw = 0; std::memcpy(&raw, one, sz); uint8_t pb[8]{}; std::memcpy(pb, &P[k], 8);
            const LabVal v = LabDecode(type, one), pv = LabDecode(type, pb); if (LabCmp(mode, v, pv, lo, hi)) { NA.push_back(A[k]); NP.push_back(raw); } continue; } }
        uint8_t pb[8]{}; std::memcpy(pb, &P[k], 8); const uint8_t* cur = win.data() + (a - winA); const LabVal v = LabDecode(type, cur), pv = LabDecode(type, pb);
        if (LabCmp(mode, v, pv, lo, hi)) { uint64_t raw = 0; std::memcpy(&raw, cur, sz); NA.push_back(A[k]); NP.push_back(raw); }
        if ((k & 0xFFFF) == 0) { labScan.pct = static_cast<int>(k * 100 / (A.size() + 1)); Sleep(0); }
    }
    { std::lock_guard lk(labScan.m);
      if (labScan.cancel.load()) labScan.status = "Cancelled (the list is unchanged).";
      else { labScan.addr.swap(NA); labScan.prev.swap(NP); labScan.status = std::to_string(labScan.addr.size()) + " match(es) left."; } }
    LabLog("next scan done: " + labScan.status); labScan.pct = 100; labScan.busy = false;
}
static void LabNextScan(int mode, LabVal lo, LabVal hi) { try { if (labBigOn.load()) LabNextScanBig(mode, lo, hi); else LabNextScanBody(mode, lo, hi); } catch (...) { labScan.busy = false; { std::lock_guard lk(labScan.m); labScan.status = "Stopped by an error."; } } }

// ---------- the exact round score ----------
// The game keeps its own "rounds won" number for each side. The mod finds those numbers by itself, in an OFFLINE fight: when the damage method counts a round, the number must now be that many, so a
// search of the game's memory for that value, narrowed round after round, ends with the real counters (and a few copies of them). Only reading, never writing. Online the mod only reads the few found spots.
struct RcHunt { int stage = 0; LabBigSet big; std::vector<uint64_t> addr; std::vector<uint32_t> prev; int lastE = 0, maxE = 0; bool dirty = false, rebase = false; int vote = -1; uint64_t lastUnch = 0; };   // rebase: a new match started, the numbers were reset by the game, so the next "did not change" step only re-reads the values   // stage 0 nothing yet, 1 millions of spots kept compactly, 2 a normal list (a short one is the answer)
static RcHunt rcH[2]; static std::mutex rcM; static std::atomic<bool> rcBusy{false}, rcStop{false}; static std::atomic<int> rcJobKind{-1}, rcJobSlot{-1};
static int rcPrevExact[2] = {0, 0}; static bool rcPrevKnown[2] = {false, false}, rcMatchOk = true; static uint64_t rcRetryAt = 0;
static bool RcTrusted(const RcHunt& h) { return h.stage == 2 && !h.addr.empty() && h.addr.size() <= 64 && (h.maxE >= 3 || (h.addr.size() <= 12 && h.maxE >= 2)); }   // a short list that has followed at least 3 won rounds (or a very short one, 2)
static int RcReadVote(const std::vector<uintptr_t>& a) {   // the number most of the found spots agree on (0 to 9), or -1
    int cnt[10] = {0}, n = 0; for (const uintptr_t x : a) { uint32_t v = 0; if (LabRead(x, &v, 4) && v <= 9) { ++cnt[v]; ++n; } }
    if (!n) return -1; int best = 0; for (int i = 1; i < 10; ++i) if (cnt[i] > cnt[best]) best = i;
    if (a.size() >= 2 && cnt[best] < 2) return -1; if (cnt[best] * 2 <= n) return -1; return best;
}
static bool RcFilterList(std::vector<uint64_t>& A, std::vector<uint32_t>& P, int mode, uint32_t E) {   // mode 0: keep the spots that read E, 2: keep the ones that did not change, 3: keep all and only re-read them. false = stopped
    std::vector<uint64_t> NA; std::vector<uint32_t> NP; NA.reserve(A.size() / 4 + 8); NP.reserve(A.size() / 4 + 8);
    std::vector<uint8_t> win(65536); uintptr_t winA = 0; size_t winN = 0;
    for (size_t k = 0; k < A.size(); ++k) {
        if ((k & 0xFFFF) == 0) { if (rcStop.load()) return false; Sleep(0); }
        const uintptr_t a = static_cast<uintptr_t>(A[k]); uint32_t x = 0; bool ok = false;
        if (winN && a >= winA && a + 4 <= winA + winN) { std::memcpy(&x, win.data() + (a - winA), 4); ok = true; }
        else { winA = a & ~static_cast<uintptr_t>(4095); winN = LabRead(winA, win.data(), win.size()) ? win.size() : (LabRead(winA, win.data(), 4096) ? 4096 : 0);
               if (winN && a + 4 <= winA + winN) { std::memcpy(&x, win.data() + (a - winA), 4); ok = true; } else { winN = 0; ok = LabRead(a, &x, 4); } }
        if (!ok) continue; if (mode == 3 || (mode == 0 ? x == E : x == P[k])) { NA.push_back(a); NP.push_back(x); }
    }
    A.swap(NA); P.swap(NP); return true;
}
static bool RcScanAll(uint32_t E, LabBigSet& nb) {   // every 4-byte spot in the game's writable memory that reads E, kept as spot numbers. false = stopped or too many
    const LabModule mod = LabModuleInfo(); nb.al = 4; nb.reg = LabRegions(2, mod); nb.base.resize(nb.reg.size());
    uint64_t cum = 0; for (size_t r = 0; r < nb.reg.size(); ++r) { nb.base[r] = cum; cum += nb.reg[r].n / 4; } if (cum > 0xFFFFFFFFull) return false;
    std::vector<uint8_t> buf((1 << 20) + 16); bool capped = false;
    for (size_t r = 0; r < nb.reg.size(); ++r) {
        const LabRegion g = nb.reg[r];
        for (size_t off = 0; off < g.n; off += (1 << 20)) {
            if (rcStop.load() || capped) return false; const size_t n = (std::min)(static_cast<size_t>(1 << 20), g.n - off); if (!LabRead(g.a + off, buf.data(), n)) continue;
            LabFastLoop<uint32_t>(buf.data(), n, 4, E, [&](size_t i) { if (nb.n >= kLabBigCap) { capped = true; return; } auto& c = nb.ch; if (c.empty() || c.back().size() >= (1u << 20)) { c.emplace_back(); c.back().reserve(1u << 20); } c.back().push_back(static_cast<uint32_t>(nb.base[r] + (off + i) / 4)); ++nb.n; });
            Sleep(0);
        }
    }
    return !capped;
}
static void RcSetList(RcHunt& h, std::vector<uint64_t>& A, std::vector<uint32_t>& P) { h.addr.swap(A); h.prev.swap(P); h.big = LabBigSet{}; h.stage = 2; }   // (the vectors are filled before the lock is taken)
static std::vector<uint32_t> RcTo32(const std::vector<uint64_t>& P) { std::vector<uint32_t> r(P.size()); for (size_t i = 0; i < P.size(); ++i) r[i] = static_cast<uint32_t>(P[i]); return r; }
static void RcJob(int kind, int s, int E) {   // kind 0: first search, 1: keep the spots that read E now, 2: keep the spots that did not change
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
    try {
        RcHunt& h = rcH[s]; const uint64_t t0 = GetTickCount64(); std::string msg; bool lost = false;
        if (kind == 0) {
            LabBigSet nb; const bool ok = RcScanAll(static_cast<uint32_t>(E), nb);
            if (!ok) { rcRetryAt = GetTickCount64() + (rcStop.load() ? 2000 : 30000); msg = rcStop.load() ? "first search stopped" : "first search found too many spots"; }
            else { std::vector<uint64_t> A; std::vector<uint32_t> P; const bool smallList = nb.n <= 4000000;
                if (smallList) { A.reserve(nb.n); P.assign(nb.n, static_cast<uint32_t>(E)); size_t ri = 0; for (const auto& c : nb.ch) for (const uint32_t slot : c) { while (ri + 1 < nb.reg.size() && slot >= nb.base[ri + 1]) ++ri; A.push_back(nb.reg[ri].a + static_cast<uintptr_t>(slot - nb.base[ri]) * 4); } }
                std::lock_guard lk(rcM); h = RcHunt{};
                if (smallList) RcSetList(h, A, P); else { h.big = std::move(nb); h.stage = 1; }
                h.lastE = h.maxE = E; msg = "first search for the value " + std::to_string(E) + ": " + std::to_string(h.stage == 1 ? h.big.n : h.addr.size()) + " spots"; }
        } else {
            int stage; { std::lock_guard lk(rcM); stage = h.stage; }
            if (stage == 1 && kind == 1) {
                LabBigSet in; { std::lock_guard lk(rcM); in = std::move(h.big); } LabBigSet out; std::vector<uint64_t> LA, LP; bool ok = true; LabVal lo; lo.i = E; lo.d = E;
                LabBigNarrow(in, 0, 0, lo, lo, out, LA, LP, ok, rcStop, nullptr);
                std::vector<uint32_t> P32 = RcTo32(LP);
                std::lock_guard lk(rcM);
                if (rcStop.load()) { h.big = std::move(in); msg = "narrowing stopped"; }
                else if (ok && out.n <= 4000000) { RcSetList(h, LA, P32); h.lastE = E; h.maxE = (std::max)(h.maxE, E); msg = "narrowed to " + std::to_string(h.addr.size()) + " spots"; }
                else { h.big = std::move(out); h.lastE = E; h.maxE = (std::max)(h.maxE, E); msg = "narrowed to " + std::to_string(h.big.n) + " spots (compact)"; }
            } else if (stage == 2) {
                std::vector<uint64_t> A; std::vector<uint32_t> P; { std::lock_guard lk(rcM); A = h.addr; P = h.prev; }
                bool rb; { std::lock_guard lk(rcM); rb = h.rebase; }
                const bool ok = RcFilterList(A, P, kind == 1 ? 0 : (rb ? 3 : 2), static_cast<uint32_t>(E));
                std::lock_guard lk(rcM); if (ok && kind == 2 && rb) h.rebase = false;
                if (!ok) msg = "narrowing stopped";
                else { h.addr.swap(A); h.prev.swap(P); if (kind == 1) { h.lastE = E; h.maxE = (std::max)(h.maxE, E); h.rebase = false; } else h.lastUnch = GetTickCount64(); msg = std::string(kind == 1 ? "kept the spots that read " + std::to_string(E) : std::string("kept the spots that did not change")) + ": " + std::to_string(h.addr.size()) + " left"; if (h.addr.empty()) lost = true; }
            }
        }
        { std::lock_guard lk(rcM); if (kind != 2) h.dirty = false; if (lost) { h = RcHunt{}; rcRetryAt = GetTickCount64() + 6000; msg += " - lost track, will look again"; } }
        if (!msg.empty() && (kind != 2 || msg.find(" 0 left") != std::string::npos || msg.size() < 400)) { bool quietLog = false; if (kind == 2) { std::lock_guard lk(rcM); quietLog = h.addr.size() > 2000; } if (!quietLog) LabLog(std::string("exact round score, player ") + std::to_string(s + 1) + " side: " + msg + " (" + std::to_string((GetTickCount64() - t0) / 1000.0).substr(0, 4) + " s)"); }
    } catch (...) { }
    rcBusy = false;
}
static bool RcUseNow(bool online) { return online ? (Ex.rcMode == 2 || Ex.rcMode == 3) : (Ex.rcMode == 1 || Ex.rcMode == 3); }
static void RcMatchReset() { { std::lock_guard lk(rcM); rcH[0].rebase = rcH[1].rebase = true; } rcPrevExact[0] = rcPrevExact[1] = 0; rcPrevKnown[0] = rcPrevKnown[1] = false; rcMatchOk = true; rcH[0].vote = rcH[1].vote = -1; }
static void RcTick(uint64_t now) {   // called with every new fighter reading while a match is followed; cheap unless a search starts
    if (Ex.rcMode == 0) { if (rcBusy.load()) rcStop = true; return; }
    static uint64_t nextPoll = 0, nextSched = 0; static bool online = false;
    if (now >= nextPoll) { nextPoll = now + 100; online = MvsOnlineNow();   // the found spots are read about 10 times a second (a handful of 4-byte reads)
        for (int s = 0; s < 2; ++s) { std::vector<uintptr_t> a; { std::lock_guard lk(rcM); if (rcH[s].stage == 2 && rcH[s].addr.size() <= 64) for (const auto x : rcH[s].addr) a.push_back(static_cast<uintptr_t>(x)); } rcH[s].vote = a.empty() ? -1 : RcReadVote(a); } }
    if (online) { if (rcBusy.load()) rcStop = true; return; }   // never a search during an online match
    if (rcBusy.load() || now < nextSched || now < rcRetryAt) return; nextSched = now + 250;
    const int ms = resbus::memSlot.load(); if (ms < 0 || ms > 1) return;
    const bool quiet = resbus::valid.load() && (std::max)(resbus::dmg[0].load(), resbus::dmg[1].load()) < 70 && rsAu.lastBoundary != 0 && now - rsAu.lastBoundary >= 1200;   // mid-round, no K.O. near: the numbers are not about to change
    for (int s = 0; s < 2; ++s) {
        const int E = rsAu.wins[s == ms ? 0 : 1]; int stage, kind = -1; bool dirty; size_t n; uint64_t lu;
        { std::lock_guard lk(rcM); stage = rcH[s].stage; dirty = rcH[s].dirty; n = rcH[s].addr.size(); lu = rcH[s].lastUnch; }
        if (stage == 0) { if (E >= 1 && quiet) kind = 0; }
        else if (dirty && E >= 1) kind = 1;
        else if (stage == 2 && n > 64 && quiet && now - lu >= (n > 100000 ? 4000 : 1500)) kind = 2;   // a big list is checked less often (it costs some processor time)
        if (kind < 0) continue;
        rcBusy = true; rcStop = false; rcJobKind = kind; rcJobSlot = s; std::thread(RcJob, kind, s, E).detach(); return;
    }
}
static void RcRefine(uint64_t now) {   // a round was just counted from the damage: mark the searches for narrowing, and check the round against the exact score
    (void)now; if (Ex.rcMode == 0 || rsAu.hist.empty()) return;
    const int ms = resbus::memSlot.load();
    if (ms == 0 || ms == 1) { std::lock_guard lk(rcM); for (int s = 0; s < 2; ++s) if (rcH[s].stage == 2 || rcH[s].lastE != rsAu.wins[s == ms ? 0 : 1]) rcH[s].dirty = true; }   // narrow the search with the new number (a big list only when the number changed)
    const bool online = MvsOnlineNow(); if (!RcUseNow(online) || ms < 0 || ms > 1 || !rcMatchOk) return;
    int ex[2] = {-1, -1};   // the exact rounds won by each fighter (0 = the first one in the counted rounds, the same order as everything else here)
    for (int s = 0; s < 2; ++s) { std::vector<uintptr_t> a; { std::lock_guard lk(rcM); if (RcTrusted(rcH[s])) for (const auto x : rcH[s].addr) a.push_back(static_cast<uintptr_t>(x)); } if (a.empty()) continue; int v = RcReadVote(a); if (v < 0) v = rcH[s].vote; ex[s == ms ? 0 : 1] = v; }
    for (int i = 0; i < 2; ++i) if (ex[i] >= 0 && !rcPrevKnown[i]) {   // the first time this match the exact number is there: after the FIRST round it started at 0; later it is only noted (this round cannot be checked)
        rcPrevKnown[i] = true; if (rsAu.hist.size() == 1) rcPrevExact[i] = 0; else { rcPrevExact[i] = ex[i]; LabLog("exact round score: available from now on (" + std::to_string(ex[i]) + " rounds for fighter " + std::to_string(i + 1) + ")"); ex[i] = -1; } }
    if (ex[0] < 0 && ex[1] < 0) return;
    int gained[2] = {-1, -1}; for (int i = 0; i < 2; ++i) if (ex[i] >= 0) { const int d = ex[i] - rcPrevExact[i]; if (d == 0 || d == 1) gained[i] = d; else { LabLog("exact round score: the number jumped by " + std::to_string(d) + " (" + std::to_string(rcPrevExact[i]) + " -> " + std::to_string(ex[i]) + "), not used for this match"); gfx::LogLine(logRs, "exact score: jumped %d -> %d, not used for this match", rcPrevExact[i], ex[i]); rcMatchOk = false; return; } }
    RsRound& r = rsAu.hist.back(); const int oldW = r.w; int w = oldW;
    if (gained[0] >= 0 && gained[1] >= 0) { if (gained[0] == 1 && gained[1] == 1) w = -1; else if (gained[0] == 1) w = 0; else if (gained[1] == 1) w = 1; else { rcMatchOk = false; LabLog("exact round score: nobody gained a round, not used for this match"); return; } }
    else if (gained[0] >= 0) w = gained[0] == 1 ? (oldW == -1 ? -1 : 0) : 1;
    else w = gained[1] == 1 ? (oldW == -1 ? -1 : 1) : 0;
    if (oldW >= 0 && w >= 0 && oldW != w && std::abs(r.a - r.b) >= 50) { rcMatchOk = false; LabLog("exact round score: disagrees with a clear damage result (" + std::to_string(r.a) + " vs " + std::to_string(r.b) + "), not used for this match"); gfx::LogLine(logRs, "exact score disagrees with a clear damage result, not used for this match"); return; }
    for (int i = 0; i < 2; ++i) if (ex[i] >= 0) rcPrevExact[i] = ex[i];
    if (w != oldW) {
        r.w = w; rsAu.wins[0] = rsAu.wins[1] = rsAu.draws = 0; for (const auto& q : rsAu.hist) { if (q.w == -1) { ++rsAu.wins[0]; ++rsAu.wins[1]; ++rsAu.draws; } else ++rsAu.wins[q.w]; } rsAu.lastWinner = w;
        gfx::LogLine(logRs, "exact score: this round was won by %s (the damage said %s) | rounds so far %d - %d", w == -1 ? "both (a draw)" : w == 0 ? "the first fighter" : "the second fighter", oldW == -1 ? "a draw" : oldW == 0 ? "the first fighter" : "the second fighter", rsAu.wins[0], rsAu.wins[1]);
        LabLog(std::string("exact round score: round corrected, now ") + std::to_string(rsAu.wins[0]) + " - " + std::to_string(rsAu.wins[1]));
    } else gfx::LogLine(logRs, "exact score confirms the round: %d - %d", rsAu.wins[0], rsAu.wins[1]);
}
static std::string RcStatusText() {   // one line for the setting
    if (Ex.rcMode == 0) return "";
    std::string o = "Game's own score: "; for (int s = 0; s < 2; ++s) { std::lock_guard lk(rcM); const RcHunt& h = rcH[s]; o += std::string(s ? "  |  player 2 side: " : "player 1 side: ");
        if (RcTrusted(h)) o += "found (" + std::to_string(h.addr.size()) + " copies), in use"; else if (h.stage == 0) o += "not found yet (win rounds in an offline fight)"; else o += "narrowing, " + std::to_string(h.stage == 1 ? h.big.n : h.addr.size()) + " spots left"; }
    if (rcBusy.load()) o += "  |  searching now"; return o;
}

static std::string LabEsc(std::string s);
// ---------- my notes (write what an address is; saved to t8lab_notes.tsv, logged, and put in the report) ----------
static std::map<std::string, std::string> labNotes; static bool labNotesLoaded = false;
static void LabSaveNotes() { std::string o; for (auto& n : labNotes) if (!n.second.empty()) o += LabEsc(n.first) + "\t" + LabEsc(n.second) + "\n"; LabWriteText("t8lab_notes.tsv", o); }
static void LabLoadNotes() { labNotesLoaded = true; std::ifstream f(LabDir() / "t8lab_notes.tsv"); std::string ln; while (std::getline(f, ln)) { const size_t t = ln.find('\t'); if (t != std::string::npos) labNotes[ln.substr(0, t)] = ln.substr(t + 1); } }
static bool LabNoteBox(const char* id, const std::string& key) {   // an inline text box for one address; true when the player finished typing
    if (!labNotesLoaded) LabLoadNotes(); char b[200]; std::snprintf(b, sizeof b, "%s", labNotes[key].c_str()); ImGui::SetNextItemWidth(-1);
    if (ImGui::InputTextWithHint(id, "write what this is...", b, sizeof b)) labNotes[key] = b;
    if (ImGui::IsItemDeactivatedAfterEdit()) { LabSaveNotes(); LabLog("note on " + key + ": " + labNotes[key]); return true; } return false;
}
// ---------- watch list ----------
struct LabWatch { std::string name, spec, note, stamp; int type = 0; std::string newVal, undoVal; bool hold = false, use = false, on = false; int key = 0; bool show = false; };   // show = this row's live value is drawn on the game screen with the action lines; newVal = the value to write, undoVal = the value to restore, hold = keep writing, use = part of the set the keys write / restore (all saved; the "after a game restart" choice says what comes back); stamp = the game build this address was found / last confirmed on
static std::vector<LabWatch> labWatch; static bool labWatchLoaded = false; static bool labRecord = false; static int labRate = 1; static uint64_t labLinesUntil = 0, labLinesPreview = 0; static std::string labBuildNow;   // labBuildNow: this game's build stamp (set by the offset check)
static std::string LabEsc(std::string s) { for (auto& c : s) if (c == '\t' || c == '\n' || c == '\r') c = ' '; return s; }
static std::string LabRowsText(const std::vector<LabWatch>& v, bool withHold) { std::string o; for (auto& w : v) o += LabEsc(w.name) + "\t" + std::to_string(w.type) + "\t" + LabEsc(w.spec) + "\t" + LabEsc(w.note) + "\t" + LabEsc(w.stamp.empty() ? labBuildNow : w.stamp) + "\t" + LabEsc(w.newVal) + "\t" + LabEsc(w.undoVal) + "\t" + (withHold && w.hold ? "1" : "0") + "\t" + (w.use ? "1" : "0") + "\t" + std::to_string(w.key) + "\t" + (w.show ? "1" : "0") + "\n"; return o; }
static void LabSaveWatch();
static int LabAddKnown() {   // the game values the project already knows (checked on game version 3.03.02): read-only rows; the status dot says whether they still work on this game build
    struct K { const char* name; int type; const char* spec; const char* note; };
    static const K ks[] = {
        {"Frame counter (P1)", 0, "P1:0x1824", "Counts up while a fight is running. In menus / loading it stands still or the row says 'not in a fight': a candidate 'fight is running' signal."},
        {"Facing (P1)", 0, "P1:0x3ab4", "0 or 1: which way player 1 faces (changes when the players cross over)."},
        {"Opponent side", 0, "T8+0x9bdc7d8 > 0x4", "Which side the opponent is on (0 = right in the practice check)."},
        {"Character ID (P1)", 0, "P1:0x168", "The character number of player 1."},
        {"Character ID (P2)", 0, "P2:0x168", "The character number of player 2."},
        {"Move ID (P1)", 0, "P1:0x550", "The move player 1 is doing now."},
        {"Move ID (P2)", 0, "P2:0x550", "The move player 2 is doing now."},
        {"Frame advantage (P1)", 0, "P1:0x23d4", "The frame advantage the game published for player 1."},
        {"Damage taken (P1)", 0, "P1:0x1608", "Damage player 1 has taken in this round."},
        {"Damage taken (P2)", 0, "P2:0x1608", "Damage player 2 has taken in this round."},
    };
    int added = 0; for (const K& k : ks) { bool have = false; for (const auto& w : labWatch) if (w.spec == k.spec) { have = true; break; } if (have || labWatch.size() >= 2000) continue;
        LabWatch w; w.name = k.name; w.type = k.type; w.spec = k.spec; w.note = std::string(k.note) + " (known from game version 3.03.02)"; w.stamp = "ts6AF749A0-sz0A79B000"; labWatch.push_back(w); ++added; }
    if (added) LabSaveWatch(); return added;
}
static void LabSaveWatch() { for (auto& w : labWatch) if (w.stamp.empty() && !labBuildNow.empty()) w.stamp = labBuildNow; LabWriteText("t8lab_watch.tsv", LabRowsText(labWatch, true)); }
static void LabParseRows(std::istream& f, std::vector<LabWatch>& out) {
    std::string ln;
    while (std::getline(f, ln)) { std::vector<std::string> c; size_t p = 0; for (;;) { const size_t q = ln.find('\t', p); if (q == std::string::npos) { c.push_back(ln.substr(p)); break; } c.push_back(ln.substr(p, q - p)); p = q + 1; }
        if (c.size() >= 3 && out.size() < 2000) { LabWatch w; w.name = c[0]; w.type = std::clamp(std::atoi(c[1].c_str()), 0, 5); w.spec = c[2]; if (c.size() > 3) w.note = c[3]; if (c.size() > 4) w.stamp = c[4]; if (c.size() > 5) w.newVal = c[5].substr(0, 40); if (c.size() > 6) w.undoVal = c[6].substr(0, 40); if (c.size() > 7) w.hold = c[7] == "1"; if (c.size() > 8) w.use = c[8] == "1"; if (c.size() > 9) w.key = std::clamp(std::atoi(c[9].c_str()), 0, hk::kMax); if (w.key && !hk::Valid(w.key)) w.key = 0; if (c.size() > 10) w.show = c[10] == "1"; out.push_back(w); } }
}
static void LabLoadWatch() {   // what comes back after a restart: Ex.labKeep 0 = values, restore values, ticks and Hold (default), 1 = everything except Hold, 2 = only the rows
    labWatchLoaded = true; std::ifstream f(LabDir() / "t8lab_watch.tsv"); LabParseRows(f, labWatch);
    for (auto& w : labWatch) { if (Ex.labKeep >= 1) w.hold = false; if (Ex.labKeep >= 2) { w.newVal.clear(); w.undoVal.clear(); w.use = false; } }
}
// ---- saved rows and game updates: a row found on another game build is "older" (amber) until you confirm it; its Write / Hold stay off until then
static bool LabIsChain(const std::string& spec) { size_t i = 0; while (i < spec.size() && spec[i] == ' ') ++i; return i < spec.size() && spec[i] != '@'; }
static bool LabRowOlder(const LabWatch& w) { return !labBuildNow.empty() && !w.stamp.empty() && w.stamp != labBuildNow && LabIsChain(w.spec); }
static int LabOlderCount() { int n = 0; for (const auto& w : labWatch) if (LabRowOlder(w)) ++n; return n; }
// named lists: one small file per list in the "lists" folder next to the settings
static std::filesystem::path LabListDir() { return LabDir() / "lists"; }
static std::string LabListName(const std::string& s) { std::string o; for (unsigned char c : s) if (isalnum(c) || c == ' ' || c == '_' || c == '-') o += static_cast<char>(c); while (!o.empty() && o.back() == ' ') o.pop_back(); size_t i = 0; while (i < o.size() && o[i] == ' ') ++i; o.erase(0, i); return o.substr(0, 40); }
static std::vector<std::string> labLists; static bool labListsRead = false; static std::string labListMsg;
static void LabListsRefresh() { labLists.clear(); labListsRead = true; std::error_code ec; for (const auto& e : std::filesystem::directory_iterator(LabListDir(), ec)) { if (ec) break; if (e.path().extension() == ".tsv" && labLists.size() < 200) labLists.push_back(e.path().stem().string()); } std::sort(labLists.begin(), labLists.end()); }
static bool LabListSave(const std::string& raw) {
    const std::string nm = LabListName(raw); if (nm.empty()) { labListMsg = "Type a name for the list first (letters, numbers, space, - and _)."; return false; }
    std::error_code ec; std::filesystem::create_directories(LabListDir(), ec); for (auto& w : labWatch) if (w.stamp.empty() && !labBuildNow.empty()) w.stamp = labBuildNow;
    { std::lock_guard lk(labFileMutex); std::ofstream f(LabListDir() / (nm + ".tsv"), std::ios::trunc); if (!f) { labListMsg = "The list could not be saved (is the settings folder writable?)."; return false; } f << LabRowsText(labWatch, false); if (!f) { labListMsg = "The list could not be written."; return false; } }
    labListMsg = "Saved the list '" + nm + "' (" + std::to_string(labWatch.size()) + " rows)."; LabListsRefresh(); return true;
}
static bool LabListLoad(const std::string& nm, bool replace) {
    std::vector<LabWatch> rows; { std::ifstream f(LabListDir() / (LabListName(nm) + ".tsv")); if (!f) { labListMsg = "That list could not be opened."; return false; } LabParseRows(f, rows); }
    for (auto& r : rows) { r.hold = false; if (!replace) r.key = 0; }   // nothing starts writing just because a list was loaded; rows ADDED to the table do not bring their key (it could clash)
    if (replace) labWatch.clear(); for (auto& r : rows) if (labWatch.size() < 2000) labWatch.push_back(r); LabSaveWatch();
    labListMsg = std::string(replace ? "Loaded" : "Added") + " the list '" + nm + "' (" + std::to_string(rows.size()) + " rows)."; return true;
}
static void LabListDelete(const std::string& nm) { std::error_code ec; std::filesystem::remove(LabListDir() / (LabListName(nm) + ".tsv"), ec); labListMsg = ec ? "The list could not be deleted." : "Deleted the list '" + nm + "'."; LabListsRefresh(); }
// Rows saved on an older game build: move the ones that can be moved by themselves to the new build and re-stamp them.
// - "P1:0x168" style rows are offsets inside a fighter (the code that uses them was compared in both game files: unchanged), so they only get the new stamp.
// - "T8+0x...." rows start at a global of the game file; those globals moved by a known amount in this update, so the first number is replaced by the new one.
// Rows with an unknown global are left amber (they need a person to look at them). Returns the number of rows moved; `left` = rows still amber.
static int LabUpdateOlderRows(int* left = nullptr) {
    static const struct { uint64_t o, n; } mv[] = { {0x9bdc7d8, 0x9bf0068}, {0x959a320, 0x95ad320}, {0x959a088, 0x95ad088}, {0x9bba200, 0x9bcda80}, {0x9bddb18, 0x9bf13d8},
        {0x98d0c40, 0x98e4340}, {0x9bd9de8, 0x9bed670}, {0x959abd0, 0x95adbd0} };
    int moved = 0; if (left) *left = 0;
    for (auto& w : labWatch) {
        if (!LabRowOlder(w)) continue;
        bool ok = true; std::string sp = w.spec;
        if (sp.rfind("T8+", 0) == 0 || sp.rfind("t8+", 0) == 0) {
            const char* b = sp.c_str() + 3; char* e = nullptr; const uint64_t v = strtoull(b, &e, 16); ok = false;
            for (const auto& m : mv) if (m.o == v) { char nb[40]; std::snprintf(nb, sizeof nb, "T8+0x%llx", static_cast<unsigned long long>(m.n)); sp = std::string(nb) + std::string(e); ok = true; break; }
        } else if (!(sp.rfind("P1:", 0) == 0 || sp.rfind("P2:", 0) == 0)) ok = false;
        if (ok) { w.spec = sp; w.stamp = labBuildNow; ++moved; } else if (left) ++*left;
    }
    if (moved) LabSaveWatch(); return moved;
}
static void LabWatchNotice() {   // once per game build, and only when saved rows were found on another build
    if (labBuildNow.empty()) return; if (!labWatchLoaded) LabLoadWatch();
    bool fix = false; for (auto& w : labWatch) if (w.stamp.empty()) { w.stamp = labBuildNow; fix = true; } if (fix) LabSaveWatch();   // rows saved before this feature: taken as made for the build they are first seen on
    const int n = LabOlderCount(); if (n <= 0 || !Ex.labWatchNote || Ex.watchWarned == labBuildNow) return;
    Ex.watchWarned = labBuildNow; SaveAllSettings(); Notify("GAME UPDATED", (std::to_string(n) + " saved watch-list address" + (n == 1 ? " was" : "es were") + " found on an older game version. See Research Lab > Watch list (amber rows).").c_str(), 9.0);
}
// "T8+0x959A320 > 0x10 > 0x68": the game's base + the first number holds a pointer; each following step reads that pointer and adds the number (the last one is the value).
// "@0x1F2A3B4C0": a plain address (only good until the game is closed).
static uintptr_t LabResolve(const std::string& spec, std::string& err) {
    err.clear(); { const std::string& q = spec; size_t i = 0; while (i < q.size() && q[i] == ' ') ++i;
      if (q.size() > i + 3 && (q[i] == 'P' || q[i] == 'p') && (q[i + 1] == '1' || q[i + 1] == '2') && q[i + 2] == ':') { uintptr_t b1 = 0, b2 = 0; uint32_t bk = 0; int fr = 0; if (!LabFreshBlocks(b1, b2, bk, fr)) { err = "not in a fight"; return 0; } const uintptr_t b = q[i + 1] == '2' ? b2 : b1; return b + static_cast<uintptr_t>(std::strtoull(q.c_str() + i + 3, nullptr, 16)); } }
    std::string s = spec; bool absolute = false; if (!s.empty() && s[0] == '@') { absolute = true; s.erase(0, 1); }
    std::vector<uint64_t> n; std::string tok; auto flush = [&]() { if (tok.empty()) return; if (tok.size() > 3 && (tok.rfind("T8+", 0) == 0)) tok.erase(0, 3); else if (tok.size() > 5 && tok.rfind("base+", 0) == 0) tok.erase(0, 5); n.push_back(std::strtoull(tok.c_str(), nullptr, 16)); tok.clear(); };
    for (char c : s) { if (c == '>' || c == ' ' || c == ',' || c == ';' || c == '\t') flush(); else tok += c; } flush();
    if (n.empty()) { err = "empty"; return 0; }
    uintptr_t a = absolute ? static_cast<uintptr_t>(n[0]) : LabBase() + static_cast<uintptr_t>(n[0]); if (!a) { err = "no base"; return 0; }
    for (size_t i = 1; i < n.size(); ++i) { uint64_t p = 0; if (!LabRead(a, &p, 8) || !p) { err = "step " + std::to_string(i) + " is empty or unreadable"; return 0; } a = static_cast<uintptr_t>(p + n[i]); }
    return a;
}
static bool LabWriteVal(uintptr_t a, int type, const LabVal& v) {   // the value as the right number of bytes into the game's memory
    if (globals::LabLockedOnline() && MvsOnlineNow()) return false;   // offline-only packages: no lab write during an online match, by any route
    uint8_t b[8]{};
    switch (type) { case 0: { const int32_t x = static_cast<int32_t>(v.i); memcpy(b, &x, 4); break; } case 1: memcpy(b, &v.i, 8); break; case 2: { const float f = static_cast<float>(v.d); memcpy(b, &f, 4); break; } case 3: memcpy(b, &v.d, 8); break; case 4: b[0] = static_cast<uint8_t>(v.i); break; default: { const int16_t x = static_cast<int16_t>(v.i); memcpy(b, &x, 2); break; } }
    SIZE_T put = 0; return a && WriteProcessMemory(GetCurrentProcess(), reinterpret_cast<LPVOID>(a), b, kLabSz[type], &put) && put == static_cast<SIZE_T>(kLabSz[type]);
}
static std::string LabWatchValue(const LabWatch& w, uintptr_t* outAddr = nullptr) {
    std::string e; const uintptr_t a = LabResolve(w.spec, e); if (outAddr) *outAddr = a; if (!a) return "(" + e + ")";
    uint8_t b[8]{}; if (!LabRead(a, b, kLabSz[w.type])) return "(unreadable)"; return LabFmt(w.type, b);
}
static std::string labRecBuf; static uint64_t labRecLast = 0, labRecFlush = 0, labRecT0 = 0;
static int LabOnlineChoice() { return globals::LabLockedOnline() ? 0 : Ex.labOnline; }   // 0 = paused online, always in the offline-only packages
static bool LabAllowedNow(bool bigArea = false) {   // offline: everything. Online: depends on the choice (0 off, 1 light = watching, recording and searches of the program's data, 2 full)
    if (!MvsOnlineNow()) return true; if (LabOnlineChoice() == 0) return false; return LabOnlineChoice() == 2 || !bigArea;
}
static bool LabNeedsBus() { return labRecord && Ex.labOn && LabAllowedNow(); }
static void LabRecordHeader() {   // the first lines of a recording: what every watched name means
    labRecBuf += std::string("# RECORDING STARTED ") + gfx::LogStamp(true) + "\n"; for (auto& w : labWatch) labRecBuf += "# WATCH " + LabEsc(w.name) + " = " + LabEsc(w.spec) + " (" + kLabTypeNames[w.type] + ") " + LabEsc(w.note) + "\n";
}
static void LabToggleRecord() { if (!Ex.labOn) { Notify("RESEARCH LAB", "Tick 'Allow the lab' first.", 3); return; } if (!LabAllowedNow()) { Notify("RESEARCH LAB", "Switched off during online matches (see the online choice at the top of the lab).", 3); return; } labRecord = !labRecord; labRecT0 = 0; if (labRecord) { LabRecordHeader(); LabLog("recording started"); } else { labRecBuf += std::string("# RECORDING STOPPED ") + gfx::LogStamp(true) + "\n"; LabLog("recording stopped"); } Notify(labRecord ? "LAB RECORDING ON" : "LAB RECORDING OFF", "", 2); }
static void LabRecordFrame() {   // while 'record' is on: one line per sample with the game's frame counter and both damage counters next to every watched value
    if (!labRecord || !Ex.labOn || !LabAllowedNow()) { if (!labRecBuf.empty()) { gfx::AppendAsync((LabDir() / "t8lab_watch.log").wstring(), labRecBuf); labRecBuf.clear(); } return; }
    const uint64_t now = GetTickCount64(); const uint64_t gaps[] = {0, 33, 100, 500}; if (now - labRecLast < gaps[std::clamp(labRate, 0, 3)]) return; labRecLast = now; if (!labRecT0) labRecT0 = now;
    char h[160]; std::snprintf(h, sizeof h, "%llu\tframe=%d\tdmg=%d/%d\tfight=%d", static_cast<unsigned long long>(now - labRecT0), resbus::frame.load(), resbus::dmg[0].load(), resbus::dmg[1].load(), resbus::valid.load() ? 1 : 0);
    labRecBuf += h; for (auto& w : labWatch) labRecBuf += "\t" + LabEsc(w.name) + "=" + LabWatchValue(w); labRecBuf += "\n";
    if (now - labRecFlush > 1500 || labRecBuf.size() > 60000) { labRecFlush = now; gfx::AppendAsync((LabDir() / "t8lab_watch.log").wstring(), labRecBuf); labRecBuf.clear(); }
}
static void LabMark(const std::string& text) { labRecBuf += std::string("# MARK ") + gfx::LogStamp(true) + "  frame=" + std::to_string(resbus::frame.load()) + "  " + LabEsc(text) + "\n"; LabLog("mark: " + text); }
static void LabMarkKey() { if (!Ex.labOn || !LabAllowedNow()) return; LabMark("(hotkey)"); Notify("LAB MARKER", "", 1.5); }

// ---------- known addresses (the engine's own memory_address.ini) ----------
struct LabIniRow { std::string section, key, text, comment; std::vector<uint64_t> n; };
static std::vector<LabIniRow> labIni; static bool labIniLoaded = false; static std::string labIniPath, labIniErr;
static void LabLoadIni() {
    labIniLoaded = true; labIni.clear(); labIniErr.clear();
    const std::string dir = helper::GetCurrentDllDirectory(); const std::string cand[] = {dir + "\\T8FrameOfDestruction\\config\\memory_address.ini", dir + "\\config\\memory_address.ini"};
    std::ifstream f; for (const auto& c : cand) { f.open(c); if (f) { labIniPath = c; break; } f.clear(); }
    if (!f) { labIniErr = "memory_address.ini was not found next to the mod."; return; }
    std::string ln, sec, cm; while (std::getline(f, ln)) { while (!ln.empty() && (ln.back() == '\r' || ln.back() == ' ')) ln.pop_back(); if (ln.empty()) { cm.clear(); continue; }
        if (ln[0] == ';' || ln[0] == '#') { cm += (cm.empty() ? "" : " ") + ln.substr(ln.find_first_not_of(";# ") == std::string::npos ? 0 : ln.find_first_not_of(";# ")); continue; }
        if (ln[0] == '[') { sec = ln.substr(1, ln.find(']') - 1); continue; }
        const size_t eq = ln.find('='); if (eq == std::string::npos) continue; LabIniRow r; r.section = sec; r.key = ln.substr(0, eq); while (!r.key.empty() && r.key.back() == ' ') r.key.pop_back();
        r.text = ln.substr(eq + 1); r.text.erase(0, r.text.find_first_not_of(' ')); r.comment = cm; std::istringstream is(r.text); std::string t; while (is >> t) r.n.push_back(std::strtoull(t.c_str(), nullptr, 16)); labIni.push_back(r); }
}
static uintptr_t LabIniChain(const std::vector<uint64_t>& n) {   // the same walk the game reader does
    if (n.empty()) return 0; uintptr_t a = LabBase() + static_cast<uintptr_t>(n[0]);
    for (size_t i = 1; i < n.size(); ++i) { uint64_t p = 0; if (!LabRead(a, &p, 8) || !p) return 0; a = static_cast<uintptr_t>(p + n[i]); } return a;
}

static uint64_t LabIniNum(const char* section, const char* key, uint64_t def) { if (!labIniLoaded) LabLoadIni(); for (const auto& r : labIni) if (r.key == key && (!section || r.section == section) && !r.n.empty()) return r.n[0]; return def; }
static bool LabFreshBlocks(uintptr_t& b1, uintptr_t& b2, uint32_t& blk, int& frame);
static bool LabFreshBlocksRaw(uintptr_t& b1, uintptr_t& b2, uint32_t& blk, int& frame) {   // same idea as the mod's game reader: 32 rollback copies, the newest has the biggest frame counter
    if (!labIniLoaded) LabLoadIni(); std::vector<uint64_t> chain = {0x959a320, 0x10, 0x68, 0x8, 0x88}; for (const auto& r : labIni) if (r.key == "player_data_pointer_offset" && !r.n.empty()) chain = r.n;
    const uint64_t p2 = LabIniNum("MemoryAddressOffsets", "p2_data_offset", 0xe220), rb = LabIniNum("MemoryAddressOffsets", "rollback_frame_offset", 0x1c440), fco = LabIniNum("GameDataAddress", "frame_count", 0x1824);
    const uintptr_t holder = LabIniChain(chain); uint64_t base = 0; if (!holder || !LabRead(holder, &base, 8) || !base) return false;
    int best = -1; uintptr_t bestA = 0; for (int i = 0; i < 32; ++i) { int fc = 0; const uintptr_t fa = static_cast<uintptr_t>(base + i * rb); if (!LabRead(fa + fco, &fc, 4)) continue; if (fc > best) { best = fc; bestA = fa; } }
    if (best < 0 || !bestA) return false; b1 = bestA; b2 = bestA + static_cast<uintptr_t>(p2); blk = static_cast<uint32_t>(p2); frame = best; return true;
}
static bool LabFreshBlocks(uintptr_t& b1, uintptr_t& b2, uint32_t& blk, int& frame) {   // the lookup reads 32 rollback copies: many watch lines and table rows ask in the same frame, so the answer is reused for 4 ms
    static std::mutex m; static uint64_t at = 0; static bool ok = false; static uintptr_t c1 = 0, c2 = 0; static uint32_t cb = 0; static int cf = 0; std::lock_guard lk(m); const uint64_t now = GetTickCount64();
    if (!at || now - at >= 4) { ok = LabFreshBlocksRaw(c1, c2, cb, cf); at = now ? now : 1; } b1 = c1; b2 = c2; blk = cb; frame = cf; return ok;
}

// ---------- pattern / text search ----------
struct LabPat { std::vector<int> b; };   // -1 = any byte
static bool LabParsePat(const std::string& s, LabPat& p) {
    p.b.clear(); std::istringstream is(s); std::string t; while (is >> t) { if (t == "?" || t == "??") p.b.push_back(-1); else { char* e = nullptr; const long v = std::strtol(t.c_str(), &e, 16); if (e == t.c_str() || v < 0 || v > 255) return false; p.b.push_back(static_cast<int>(v)); } }
    return !p.b.empty();
}
struct LabPatState { std::mutex m; std::vector<uint64_t> hits; std::string status = "No search yet."; std::atomic<bool> busy{false}, cancel{false}; std::atomic<int> pct{0}; };
static LabPatState labPat;
static void LabPatternScanBody(LabPat pat, int scope, int ripOff, std::vector<LabRegion> regs) {
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL); (void)scope; (void)ripOff;
    std::vector<uint64_t> hits; uint64_t total = 0, done = 0; for (auto& r : regs) total += r.n; if (!total) total = 1; const size_t pn = pat.b.size(), chunk = 1 << 20; std::vector<uint8_t> buf(chunk + pn + 16);
    for (const auto& r : regs) { for (size_t off = 0; off < r.n && !labPat.cancel.load() && hits.size() < 500; off += chunk) {
        const size_t n = (std::min)(chunk + pn, r.n - off); done += (std::min)(chunk, r.n - off); if (!LabRead(r.a + off, buf.data(), n)) continue;
        for (size_t i = 0; i + pn <= n && i < chunk; ++i) { size_t k = 0; while (k < pn && (pat.b[k] < 0 || buf[i + k] == pat.b[k])) ++k; if (k == pn) { hits.push_back(r.a + off + i); if (hits.size() >= 500) break; } }
        labPat.pct = static_cast<int>(done * 100 / total); Sleep(0); } if (labPat.cancel.load()) break; }
    { std::lock_guard lk(labPat.m); labPat.hits.swap(hits); labPat.status = labPat.cancel.load() ? "Cancelled." : std::to_string(labPat.hits.size()) + " match(es)" + (labPat.hits.size() >= 500 ? " (stopped at 500)." : "."); }
    LabLog("pattern search done: " + labPat.status); labPat.pct = 100; labPat.busy = false;
}
static void LabPatternScan(LabPat pat, int scope, int ripOff, std::vector<LabRegion> regs) { try { LabPatternScanBody(std::move(pat), scope, ripOff, std::move(regs)); } catch (...) { labPat.busy = false; { std::lock_guard lk(labPat.m); labPat.status = "Stopped by an error."; } } }
static std::string LabTextPattern(const std::string& s, bool wide) { std::string o; char b[8]; for (unsigned char c : s) { std::snprintf(b, sizeof b, "%02X ", c); o += b; if (wide) o += "00 "; } return o; }

// ---------- files & report ----------
static std::string labFileReport; static std::mutex labFrMx; static std::atomic<bool> labFileBusy{false};
static void LabFolderReportBody(std::filesystem::path root) {
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
    std::map<std::string, std::pair<uint64_t, uint64_t>> ext; std::map<std::string, uint64_t> top; std::vector<std::pair<uint64_t, std::string>> big; uint64_t files = 0, bytes = 0; std::error_code ec;
    for (std::filesystem::recursive_directory_iterator it(root, std::filesystem::directory_options::skip_permission_denied, ec), end; it != end && files < 400000; it.increment(ec)) {
        if (ec) break; std::error_code e2; if (!it->is_regular_file(e2)) continue; const uint64_t sz = it->file_size(e2); ++files; bytes += sz; std::string x = it->path().extension().string(); for (auto& c : x) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        auto& e = ext[x.empty() ? "(none)" : x]; ++e.first; e.second += sz; const auto rel = std::filesystem::relative(it->path(), root, e2).string(); const size_t sl = rel.find_first_of("\\/"); top[sl == std::string::npos ? "(files in the main folder)" : rel.substr(0, sl)] += sz;
        if (big.size() < 40 || sz > big.back().first) { big.push_back({sz, rel}); std::sort(big.rbegin(), big.rend()); if (big.size() > 40) big.pop_back(); } }
    char b[256]; std::string o = "GAME FOLDER REPORT\n" + root.string() + "\n"; std::snprintf(b, sizeof b, "%llu files, %.2f GB\n\nFOLDERS (size)\n", static_cast<unsigned long long>(files), bytes / 1073741824.0); o += b;
    for (auto& t : top) { std::snprintf(b, sizeof b, "  %-40s %10.1f MB\n", t.first.c_str(), t.second / 1048576.0); o += b; }
    o += "\nFILE TYPES (count, size)\n"; for (auto& e : ext) { std::snprintf(b, sizeof b, "  %-12s %8llu  %10.1f MB\n", e.first.c_str(), static_cast<unsigned long long>(e.second.first), e.second.second / 1048576.0); o += b; }
    o += "\nBIGGEST FILES\n"; for (auto& f : big) { std::snprintf(b, sizeof b, "  %10.1f MB  ", f.first / 1048576.0); o += b + f.second + "\n"; }
    o += "\nNote: .pak / .utoc / .ucas files are the game's packed assets (often encrypted); the lab lists them but cannot open them.\n";
    { std::lock_guard lkf(labFrMx); labFileReport = o; } LabWriteText("t8lab_files_report.txt", o); LabLog("folder report written"); labFileBusy = false;
}
static void LabFolderReport(std::filesystem::path root) { try { LabFolderReportBody(std::move(root)); } catch (...) { labFileBusy = false; } }
static std::string LabBuildReport(const LabModule& mod) {
    std::string o = "T8 RESEARCH LAB REPORT  " + gfx::LogStamp(true) + "\n"; char b[256];
    std::snprintf(b, sizeof b, "program base %s, image size %s, build stamp %08X\n\nSECTIONS\n", LabHex(mod.base).c_str(), LabHex(mod.size).c_str(), mod.stamp); o += b;
    for (auto& s : mod.sec) { std::snprintf(b, sizeof b, "  %-8s rva %s size %s flags %08X%s\n", s.name.c_str(), LabHex(s.rva).c_str(), LabHex(s.size).c_str(), s.flags, (s.flags & 0x80000000u) ? " (writable)" : ""); o += b; }
    o += "\nWATCH LIST (name | type | address spec | now | note)\n"; for (auto& w : labWatch) { uintptr_t a = 0; const std::string v = LabWatchValue(w, &a); o += "  " + w.name + " | " + kLabTypeNames[w.type] + " | " + w.spec + " | " + v + (a ? " @ " + LabModText(a, mod) : "") + " | " + w.note + "\n"; }
    o += "\nKNOWN ADDRESSES (memory_address.ini)\n"; for (auto& r : labIni) { const uintptr_t a = r.n.size() >= 2 ? LabIniChain(r.n) : 0; o += "  [" + r.section + "] " + r.key + " = " + r.text + (a ? "  -> " + LabModText(a, mod) : "") + (r.comment.empty() ? "" : "   ; " + r.comment) + "\n"; }
    if (!labNotesLoaded) LabLoadNotes(); o += "\nMY NOTES\n"; for (auto& n : labNotes) if (!n.second.empty()) o += "  " + n.first + " = " + n.second + "\n";
    { std::lock_guard lk(labScan.m); o += "\nVALUE SEARCH: " + labScan.status + "\n"; const size_t n = (std::min)(labScan.addr.size(), static_cast<size_t>(300)); for (size_t i = 0; i < n; ++i) { uint8_t cur[8]{}, pv[8]{}; std::memcpy(pv, &labScan.prev[i], 8); const bool ok = LabRead(static_cast<uintptr_t>(labScan.addr[i]), cur, kLabSz[labScan.type]); o += "  " + LabModText(static_cast<uintptr_t>(labScan.addr[i]), mod) + "  was " + LabFmt(labScan.type, pv) + "  now " + (ok ? LabFmt(labScan.type, cur) : "?") + "\n"; } }
    { std::lock_guard lk(labPat.m); o += "\nPATTERN / TEXT SEARCH: " + labPat.status + "\n"; for (size_t i = 0; i < labPat.hits.size() && i < 300; ++i) o += "  " + LabModText(static_cast<uintptr_t>(labPat.hits[i]), mod) + "\n"; }
    return o;
}

// ---------- the page ----------
static void LabCopy(const std::string& s) { ImGui::SetClipboardText(s.c_str()); }
// ---------- guide ----------
static int labType = 0, labScope = 3, labFirst = 2, labNext = 1; static char labV1[48] = "", labV2[48] = "", labN1[48] = "", labN2[48] = "";
static bool labGoSearch = false; static std::string labGuideNote;
static void LabEndGuideSearch() {   // clears the found addresses and the guide text; the Watch list and notes stay
    labScan.cancel = true; { std::lock_guard lk(labScan.m); labScan.addr.clear(); labScan.prev.clear(); LabBigClear(); labScan.have = false; labScan.status = "No search yet."; } labGuideNote.clear(); LabLog("guide search ended");
}
static void LabNarrowHot(int mode) {   // hotkeys 80-83: narrow the current search without leaving the game (1 changed, 2 unchanged, 3 went up, 4 went down)
    if (!Ex.labOn || !LabAllowedNow() || labScan.busy.load() || !labScan.have) return;
    labScan.busy = true; labScan.cancel = false; labScan.pct = 0; LabLog("narrow (hotkey): mode " + std::to_string(mode)); std::thread(LabNextScan, mode, LabVal{}, LabVal{}).detach();
    static const char* nm[] = {"", "changed", "did not change", "went up", "went down"}; Notify("LAB SEARCH", nm[mode], 1.5);
}
static const char* LabStateName(long long v) {
    switch (v) { case 0: return "uninitialised"; case 1: return "standing, walking forward"; case 2: return "standing, walking back"; case 3: return "standing"; case 4: return "(special)"; case 5: return "crouching, moving forward"; case 6: return "crouching, moving back"; case 7: return "crouching"; case 8: return "getting up off-axis"; case 12: return "on the ground, face up"; case 13: return "on the ground, face down";
        case 14: return "juggled"; case 15: return "knocked down"; case 18: case 19: return "wall splat"; case 20: return "tech roll / floor break"; case 24: case 25: case 26: return "airborne"; case 27: return "flying"; default: return ""; }
}
static const char* LabDirName(long long v) { switch (v) { case 0: return "none"; case 0x20: return "neutral"; case 0x100: return "up"; case 0x80: return "up-back"; case 0x200: return "up-forward"; case 0x40: return "forward"; case 0x10: return "back"; case 4: return "down"; case 8: return "down-forward"; case 2: return "down-back"; default: return ""; } }
struct LabRecipe { const char* title; const char* what; const char* steps; int type, scope, first; const char* val; };
static const LabRecipe kLabRecipes[] = {
    {"Crouching / standing (already known)", "Crouching is already read by the mod: the move state at +0x688 is 7 (crouch), 5 (crouch + forward), 6 (crouch + back). See the live view above.", "Use this recipe only to test the method: stand still > first search; hold down > 'changed'; stand > 'changed'; hold down > 'changed'. The move state should be left on top.", 0, 3, 2, ""},
    {"Walking forward / back / sidestep", "Forward and back are in the move state (1 and 2, 5 and 6 when crouching) and in the input direction. Sidesteps are usually a move number (+0x550), not a state.", "Stand > first search. Sidestep once > 'changed'. Stand still > 'did not change'. Sidestep the other way > 'changed'. Compare the survivors with the move number.", 0, 3, 2, ""},
    {"Heat (on / off)", "Whether the fighter is in Heat right now.", "Not in Heat > first search. Activate Heat > 'changed'. Heat runs out > 'changed'. Not in Heat, wait a bit > 'did not change'. Repeat once.", 0, 3, 2, ""},
    {"Heat timer / gauge (counts down)", "The number that drops while Heat is active.", "In Heat > first search. Wait a second > 'went down'. Wait > 'went down'. Heat ends > 'changed'. Often a float: switch the type to 'Float' and search again if nothing is left.", 0, 3, 2, ""},
    {"Rage (on / off)", "Whether the fighter is in Rage (low health).", "Not in Rage > first search. Get to Rage (low health, training mode helps) > 'changed'. Rage off (new round) > 'changed'.", 0, 3, 2, ""},
    {"Health / damage taken", "Damage taken is already known (+0x1608). Use this to find a health bar value instead.", "Fresh round > first search 'I do not know'. Take a hit > 'went down' (health) or 'went up' (damage). No hit > 'did not change'. Repeat.", 0, 3, 2, ""},
    {"Round number / rounds won", "A small whole number that goes 0 > 1 > 2.", "At round 1 with 0 wins type 0 > first search 'a known value'. After a win type 1 > 'is exactly' 1. Next round type the new value. Search 'The program's data' first, then 'All writable game memory'.", 0, 0, 0, "0"},
    {"Round timer (99 counting down)", "The on-screen round clock.", "Right when the round starts type 99 > first search. A few seconds later type what the clock shows > 'is exactly'. Or use 'went down'.", 0, 0, 0, "99"},
    {"Round over / KO flag", "A value that changes the moment a round ends.", "During the fight > first search. After the KO > 'changed'. Next round start > 'changed'. Fight again > 'did not change' while fighting.", 0, 0, 2, ""},
    {"Game speed (1.0)", "The game's speed factor (read only here).", "First search 'a known value' 1 with type 'Float', 'All writable game memory'. Pause or slow the game if you can > 'changed'. Back to normal > 'is exactly' 1.", 2, 2, 0, "1"},
    {"Position / distance (a float that changes)", "Fighter position, in floats.", "Stand still > first search 'I do not know' type Float. Walk forward > 'changed'. Stand still > 'did not change'. Walk back > 'changed'.", 2, 3, 2, ""},
};
// ---------- offset self-check: does the game still look the way memory_address.ini says? (reads only, a few dozen bytes every few seconds) ----------
struct OffItem { std::string name; int state = 0; std::string why; };   // state: 0 not tested yet, 1 fine, 2 does not match
static std::vector<OffItem> offItems; static bool offUpdated = false, offProblem = false, offToasted = false, offAllPassed = false; static std::map<std::string, bool> offPassed; static std::string offStampNow;   // offPassed: checks that already came out fine in this game run (they are not repeated)
static uint64_t offAt = 0; static int offFrameSeen = -1; static bool offFrameMoved = false;
static void OffsetCheck() {
    const LabModule m = LabModuleInfo(); if (!m.ok) return;
    char sb[40]; std::snprintf(sb, sizeof sb, "ts%08X-sz%08X", m.stamp, m.size); offStampNow = sb; labBuildNow = offStampNow; LabWatchNotice();
    if (Ex.gameStamp.empty()) { Ex.gameStamp = offStampNow; SaveAllSettings(); }   // first run: this game build is taken as the one the offsets were made for
    offUpdated = Ex.gameStamp != offStampNow;
    if (!labIniLoaded) LabLoadIni();
    std::vector<OffItem> items; bool problem = false;
    const auto inWritableData = [&](uint64_t rva) { for (const auto& x : m.sec) if ((x.flags & 0x80000000u) && rva >= x.rva && rva < static_cast<uint64_t>(x.rva) + x.size) return true; return false; };
    for (const auto& r : labIni) {
        const bool isChain = r.key == "player_data_pointer_offset" || r.key == "opponent_side" || r.key == "view_state_pointer"; if (!isChain || r.n.empty()) continue;
        OffItem it; it.name = r.key;
        if (offPassed[it.name]) { it.state = 1; it.why = "was fine earlier in this game run"; items.push_back(it); continue; }
        if (!inWritableData(r.n[0])) { it.state = 2; it.why = "the starting address is not inside the game's data area"; }
        else { uintptr_t a = m.base + static_cast<uintptr_t>(r.n[0]); it.state = 1; it.why = "the chain can be followed";
            if (r.n.size() < 4) { it.why = "inside the game's data area (short entry: only the starting address is checked)"; items.push_back(it); continue; }   // a short entry may be a plain value, not a pointer chain
            for (size_t i = 1; i < r.n.size(); ++i) { uint64_t pv = 0; if (!LabRead(a, &pv, 8)) { it.state = 2; it.why = "step " + std::to_string(i) + " cannot be read"; break; }
                if (!pv) { it.state = 0; it.why = "step " + std::to_string(i) + " is empty (normal in menus: needs a fight or the right scene)"; break; }
                if (pv < 0x10000 || pv > 0x7FFFFFFFFFFFull) { it.state = 2; it.why = "step " + std::to_string(i) + " is not a pointer"; break; }
                a = static_cast<uintptr_t>(pv + r.n[i]); }
            if (it.state == 1 && r.n.size() == 1) it.why = "inside the game's data area"; }
        if (it.state == 2) problem = true; items.push_back(it);
    }
    { OffItem it; it.name = "rollback frames / frame counter"; uintptr_t b1 = 0, b2 = 0; uint32_t blk = 0; int fr = 0;
      if (offPassed[it.name]) { it.state = 1; it.why = "was fine earlier in this game run"; }
      else if (LabFreshBlocksRaw(b1, b2, blk, fr)) { if (fr < 0 || fr > 20000000) { it.state = 2; it.why = "the frame counter has an impossible value"; problem = true; }
          else { if (offFrameSeen >= 0 && fr != offFrameSeen) offFrameMoved = true; offFrameSeen = fr; it.state = offFrameMoved ? 1 : 0; it.why = offFrameMoved ? "found, and it counts" : "found (waiting to see it count)"; } }
      else { it.state = 0; it.why = "not found: needs a fight or training (normal in menus)"; } items.push_back(it); }
    for (const auto& it : items) if (it.state == 1) offPassed[it.name] = true;
    offAllPassed = !items.empty(); for (const auto& it : items) if (it.state != 1) offAllPassed = false;
    offItems.swap(items); offProblem = problem;
    if (offUpdated && offAllPassed) { Ex.gameStamp = offStampNow; offUpdated = false; SaveAllSettings(); LabLog("game build changed and every offset check passed: build " + offStampNow + " accepted automatically"); }   // nothing wrong: done, no more warnings
    if (offUpdated && Ex.offWarned != offStampNow) { Ex.offWarned = offStampNow; SaveAllSettings(); if (offProblem && !UpdIgnored("off:" + offStampNow)) Notify("GAME UPDATED", "The game build changed and some offsets do not match: look for the ! on the RESEARCH LAB button (it lists them).", 9.0); }   // once per new build, and only when something is wrong
    if (offProblem && !offToasted) { offToasted = true; const std::string tk = "toast:off:" + offStampNow; if (!UpdIgnored(tk) && !UpdIgnored("off:" + offStampNow) && Ex.offWarned != offStampNow) { UpdIgnore(tk); SaveAllSettings(); Notify("GAME OFFSETS", "Some game offsets do not match this game: look for the ! on the RESEARCH LAB button (it lists them).", 9.0); } }   // once per game build, not at every start
}

// ---------- editing the address file safely: every change keeps a backup first, nothing is ever lost ----------
static std::string labIniMsg;   // the last result, shown under the table
static std::string LabIniTrim(std::string t) { while (!t.empty() && (t.back() == '\r' || t.back() == ' ' || t.back() == '\t')) t.pop_back(); const size_t p = t.find_first_not_of(" \t"); return p == std::string::npos ? std::string() : t.substr(p); }
static bool LabIniReadAll(std::vector<std::string>& lines) { lines.clear(); std::ifstream f(labIniPath); if (!f) return false; std::string ln; while (std::getline(f, ln)) { if (!ln.empty() && ln.back() == '\r') ln.pop_back(); lines.push_back(ln); } return true; }
static bool LabIniWriteAll(const std::vector<std::string>& lines) { { std::ofstream f(labIniPath, std::ios::trunc); if (!f) return false; for (const auto& l : lines) f << l << "\r\n"; if (!f.good()) return false; } AddressLists::MarkEdited(std::filesystem::path(labIniPath)); return true; }   // a hand-changed file is no longer a clean copy of a built-in list
static bool LabIniBackup() {   // memory_address.ini.original (kept once, the very first version) + memory_address.ini.backup-<time> before each change
    if (labIniPath.empty()) return false; std::error_code ec; const std::filesystem::path p(labIniPath);
    const std::filesystem::path orig = p.string() + ".original"; if (!std::filesystem::exists(orig, ec)) std::filesystem::copy_file(p, orig, std::filesystem::copy_options::skip_existing, ec);
    char t[32]; const std::time_t now = std::time(nullptr); std::tm tmv{}; localtime_s(&tmv, &now); std::strftime(t, sizeof t, "%Y%m%d-%H%M%S", &tmv);
    std::filesystem::copy_file(p, p.string() + ".backup-" + t, std::filesystem::copy_options::overwrite_existing, ec); return !ec;
}
static bool LabIniNumbersOk(const std::string& text, std::string& clean) {   // only hex numbers separated by spaces, e.g. 0x959a320 0x10 0x68
    std::istringstream is(text); std::string tk; clean.clear(); int n = 0; while (is >> tk) { char* e = nullptr; if (tk.size() > 18) return false; const unsigned long long v = std::strtoull(tk.c_str(), &e, 16); (void)v; if (e == tk.c_str() || *e) return false; const std::string h = tk.rfind("0x", 0) == 0 || tk.rfind("0X", 0) == 0 ? tk : "0x" + tk; clean += (n ? " " : "") + h; ++n; }
    return n > 0 && n < 16;
}
static void LabIniReloadAfterEdit() { LabLoadIni(); offPassed.clear(); offAllPassed = false; offAt = 0; }   // the checks run again at once
static bool LabIniEditRow(const std::string& section, const std::string& key, const std::string& newText, bool turnOff) {
    std::vector<std::string> L; if (!LabIniReadAll(L)) { labIniMsg = "Could not read the address file."; return false; }
    std::string cur; bool done = false; for (auto& ln : L) { const std::string t = LabIniTrim(ln); if (!t.empty() && t[0] == '[') { cur = t.substr(1, t.find(']') - 1); continue; } if (t.empty() || t[0] == ';' || t[0] == '#') continue;
        const size_t eq = t.find('='); if (eq == std::string::npos || cur != section) continue; if (LabIniTrim(t.substr(0, eq)) != key) continue;
        ln = turnOff ? "; (turned off by you) " + t : key + " = " + newText; done = true; break; }
    if (!done) { labIniMsg = "That row was not found in the file (was the file changed?)."; return false; }
    if (!LabIniBackup() || !LabIniWriteAll(L)) { labIniMsg = "Could not write the address file (is it read-only?). Nothing was changed."; return false; }
    LabIniReloadAfterEdit(); labIniMsg = (turnOff ? "Turned off: " : "Saved: ") + key + ". A backup was kept. Restart the game so every part re-reads the file."; LabLog("address file: " + labIniMsg); return true;
}
static bool LabIniImportText(const std::string& text) {   // a whole new file: must look like the real thing
    if (text.find("player_data_pointer_offset") == std::string::npos || text.find('[') == std::string::npos || text.find('=') == std::string::npos) { labIniMsg = "That does not look like a memory_address.ini (no [sections] / player_data_pointer_offset). Nothing was changed."; return false; }
    if (!labIniLoaded) LabLoadIni(); if (labIniPath.empty()) { labIniMsg = "The current address file was not found, so there is nowhere to put the new one."; return false; }
    std::vector<std::string> L; std::istringstream is(text); std::string ln; while (std::getline(is, ln)) { if (!ln.empty() && ln.back() == '\r') ln.pop_back(); L.push_back(ln); }
    std::string kept, keptWhy; if (!AddressLists::KeepCurrentAsOwn(std::filesystem::path(labIniPath), keptWhy, &kept)) { labIniMsg = "Not imported: " + keptWhy; return false; }   // the old file becomes one of your lists (3-9), so it can be cycled back
    if (!LabIniBackup() || !LabIniWriteAll(L)) { labIniMsg = "Could not write the address file. Nothing was changed."; return false; }
    LabIniReloadAfterEdit(); labIniMsg = "New address file imported (" + std::to_string(L.size()) + " lines). The old one is kept as a backup" + (kept.empty() ? std::string() : " and: " + kept) + ". Restart the game."; LabLog("address file: " + labIniMsg); return true;
}
static bool LabIniRestore(bool original) {   // original = the very first copy; otherwise the newest backup
    if (labIniPath.empty()) { labIniMsg = "The address file was not found."; return false; } std::error_code ec; const std::filesystem::path p(labIniPath); std::filesystem::path from;
    if (original) from = p.string() + ".original"; else { std::string best; for (const auto& e : std::filesystem::directory_iterator(p.parent_path(), ec)) { const std::string n = e.path().filename().string(); if (n.rfind(p.filename().string() + ".backup-", 0) == 0 && n > best) best = n; } if (!best.empty()) from = p.parent_path() / best; }
    if (from.empty() || !std::filesystem::exists(from, ec)) { labIniMsg = original ? "There is no saved original yet (it is made the first time you change something here)." : "There is no backup yet."; return false; }
    std::filesystem::copy_file(from, p, std::filesystem::copy_options::overwrite_existing, ec); if (ec) { labIniMsg = "Could not restore: " + ec.message(); return false; }
    LabIniReloadAfterEdit(); labIniMsg = std::string(original ? "Back to the original file" : "Back to the last backup") + " (" + from.filename().string() + "). Restart the game."; LabLog("address file: " + labIniMsg); return true;
}

// ---------- what the game readers see right now: one line each, plain words ----------
static std::vector<AddressLists::Entry> alItems; static double alAt = -100; static bool alManual = false, alAutoOn = true; static std::string alMsg; static bool alToastGone = false; static ULONGLONG alToastFrom = 0;
static void AlRefresh() { const auto p = AddressLists::ActivePath(); alItems = AddressLists::Entries(p); alManual = AddressLists::ManualPickForThisBuild(p); alAutoOn = AddressLists::AutoEnabled(p); alAt = ImGui::GetTime(); }   // file reads: every 3 s at most, never per frame
static void AlUse(const AddressLists::Entry& e, bool manual) {   // put that list into memory_address.ini; the game reads it at its next start
    std::string why; const auto p = AddressLists::ActivePath(); const std::string nm = e.name;
    if (AddressLists::Install(p, e, why)) {
        AddressLists::SetManualPick(p, manual); if (!manual) AddressLists::ForgetFailed(p); LabIniReloadAfterEdit();
        alMsg = "\"" + nm + "\" is now in use (memory_address.ini). Nothing was lost: a file of yours was kept as a list. RESTART THE GAME so every part reads it."; LabLog("address lists: " + alMsg);
    } else alMsg = "Could not switch: " + why;
    AlRefresh();
}
static const char* AlColorTip() { return "Green = this list is made for the game build you are running. Amber = it is made for another build (the mod then tries its old addresses carefully, and looks for the live ones itself). All lists and the switches: RESEARCH LAB > Known addresses."; }
// The address lists, one shared piece for every chapter that needs it. full = the whole list (Research Lab); otherwise one tidy line.
static void AlDrawBar(const char* id, bool full) {
    if (AddressLists::ActivePath().empty()) return; if (ImGui::GetTime() - alAt > 3.0) AlRefresh();
    const AddressLists::Entry* cur = AddressLists::Current(alItems); const AddressLists::Entry* next = AddressLists::NextForCycle(alItems);
    const bool fits = cur && cur->fits; const ImVec4 col = fits ? ImVec4(0.55f, 0.95f, 0.55f, 1) : ImVec4(1, 0.8f, 0.3f, 1);
    ImGui::PushID(id);
    if (!full) {
        ImGui::TextColored(col, "Address list: %s%s", cur ? cur->name.c_str() : "not found", fits ? " (fits this game)" : cur ? " (made for another build)" : "");
        if (ImGui::IsItemHovered()) TipShow("The addresses the mod uses to read the game (voice, camera, matches, tournament, frame data). %s\nThe mod carries several lists inside itself and picks the one made for your game build at game start.", AlColorTip());
        if (next) { ImGui::SameLine(); if (ImGui::SmallButton("Try the next list")) AlUse(*next, true); Tip("Puts the next address list into memory_address.ini (the lists go round in a circle: original, updated, your own ones). Use it when voice, camera or tournament show nothing after a game update. Restart the game afterwards. Nothing is lost."); }
        if (!alMsg.empty()) ImGui::TextColored(ImVec4(0.6f, 0.9f, 0.6f, 1), "%s", alMsg.c_str());
        ImGui::PopID(); return;
    }
    ImGui::Text("Address lists (built into the mod)");
    Tip("The mod carries several versions of the address file inside itself, each made for another game build, so nothing has to be copied by hand. At game start it puts the one made for your game build into memory_address.ini (the file every part reads). If none is made for it, it tries them one after the other. You can switch by hand here; restart the game afterwards.");
    if (!AddressLists::startupNote.empty()) ImGui::TextDisabled("At game start: %s", AddressLists::startupNote.c_str());
    ImGui::TextDisabled("Your game build: %s", AddressLists::GameBuildText().c_str());
    for (size_t i = 0; i < alItems.size(); ++i) {
        const auto& it = alItems[i]; const ImVec4 c = it.fits ? ImVec4(0.55f, 0.95f, 0.55f, 1) : ImVec4(0.75f, 0.75f, 0.75f, 1);
        const std::string made = it.hasStamp ? "made for " + AddressLists::BuildText(it.stamp, it.size) : "does not say which build it is for";
        ImGui::TextColored(c, "%s%s  -  %s%s%s", it.current ? "> " : "  ", it.name.c_str(), made.c_str(), it.fits ? "  -  FITS THIS GAME" : "", it.failed ? "  -  did not work here" : "");
        if (ImGui::IsItemHovered()) TipShow("%s\n%s", it.note.c_str(), it.current ? "This is the list in use now." : "Not in use.");
        if (!it.current && it.number != 0) { ImGui::SameLine(); if (ImGui::SmallButton(("Use this one##alu" + std::to_string(i)).c_str())) AlUse(it, true); Tip("Puts this list into memory_address.ini. The mod remembers your pick for this game build, so the automatic pick does not undo it. Restart the game afterwards."); }
        if (it.failed) { ImGui::SameLine(); if (ImGui::SmallButton(("Forget##alf" + std::to_string(i)).c_str())) { AddressLists::ForgetFailed(AddressLists::ActivePath()); AlRefresh(); } Tip("The mod marked this list as not working with this game build and skips it. This clears that mark (for all lists) so they are all tried again."); }
    }
    if (next) { if (ImGui::Button("Use the next list")) AlUse(*next, true); Tip("Goes round the lists: the next one is put into memory_address.ini. Restart the game afterwards."); ImGui::SameLine(); }
    if (ImGui::Checkbox("Pick the list by itself at game start", &alAutoOn)) AddressLists::SetAutoEnabled(AddressLists::ActivePath(), alAutoOn);
    Tip("ON by default. At game start the mod puts the list made for your game build into memory_address.ini, and if none is made for it, tries the lists one after the other (a list that does not work is skipped from then on). Turn it off to keep exactly the file you have.");
    ImGui::SameLine(); ImGui::Checkbox("Show a short message at game start##altoast", &Ex.alToast); Tip("A small message at the top of the screen for a few seconds after the game starts, saying which list was loaded and whether it fits your game.");
    if (alManual) { ImGui::SameLine(); if (ImGui::SmallButton("Choose by itself again")) { AddressLists::SetManualPick(AddressLists::ActivePath(), false); AlRefresh(); alMsg = "Automatic again: at the next game start the list that fits the game is used."; } Tip("You picked a list by hand for this game build, so the mod keeps it. This lets the mod pick by itself again."); }
    if (!alMsg.empty()) ImGui::TextColored(ImVec4(0.6f, 0.9f, 0.6f, 1), "%s", alMsg.c_str());
    ImGui::Separator(); ImGui::PopID();
}
static void AlDrawFind() {   // the online player list (who is in the room / match): state and the button; shown in the voice banner and in the Research Lab
    const int fs = VoiceChat::identityFindState.load();
    if (fs == 1) { ImGui::TextDisabled("Searching for it in the game: %d%%  (low priority; it waits while a match is running)", VoiceChat::identityFindPct.load()); return; }
    if (ImGui::SmallButton("Find the online player list now##idfindb")) VoiceChat::requestIdentityFind = true;
    Tip("The mod looks in the game's memory for the list of players, starting from your own Steam id, then remembers what it found. It only reads, in a low-priority background thread, and waits during a match. Online voice and the profile in the main menu need it.");
    if (fs == 3) { ImGui::SameLine(); ImGui::TextColored(ImVec4(1, 0.8f, 0.3f, 1), "Last search: not found (see steam_diagnostics.log, lines 'identity-finder')"); }
    if (fs == 2) { ImGui::SameLine(); ImGui::TextColored(ImVec4(0.55f, 0.95f, 0.55f, 1), "Found and saved."); }
}
static void AlDrawToast(const ImGuiIO& io) {   // a short, quiet message at game start: which list was loaded
    if (!Ex.alToast || alToastGone || AddressLists::startupNote.empty() || AddressLists::startupKind == 0) return;
    if (!alToastFrom) alToastFrom = GetTickCount64(); if (GetTickCount64() - alToastFrom > 14000) { alToastGone = true; return; }
    const bool bad = AddressLists::startupKind >= 3 && AddressLists::startupKind != 5;
    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, 14.0f), ImGuiCond_Always, ImVec2(0.5f, 0.0f)); ImGui::SetNextWindowBgAlpha(0.88f); ImGui::SetNextWindowSizeConstraints(ImVec2(0, 0), ImVec2(io.DisplaySize.x * 0.6f, 200));
    if (ImGui::Begin("##addresslisttoast", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoMove)) {
        ImGui::TextColored(bad ? ImVec4(1, 0.8f, 0.3f, 1) : ImVec4(0.55f, 0.95f, 0.55f, 1), "%s", AddressLists::startupNote.c_str());
        if (bad) { if (alItems.empty()) AlRefresh(); const auto* nx = AddressLists::NextForCycle(alItems); if (nx) { if (ImGui::SmallButton("Try the next list (needs a restart)##toastnext")) AlUse(*nx, true); ImGui::SameLine(); } }
        if (ImGui::SmallButton("OK##toastok")) alToastGone = true; if (ImGui::IsItemHovered()) TipShow("Closes this message. It can be switched off in RESEARCH LAB > Known addresses.");
    }
    ImGui::End();
}
static void DrawReaderStatus() {
    const auto line = [](const char* name, bool ok, bool waiting, const std::string& txt) { ImGui::TextColored(ok ? ImVec4(0.4f, 0.9f, 0.4f, 1) : waiting ? ImVec4(0.8f, 0.8f, 0.8f, 1) : ImVec4(1, 0.45f, 0.35f, 1), "%-34s %s", name, txt.c_str()); };
    const int ls = VoiceChat::loungeStatusNow.load(), is = VoiceChat::identityStatusNow.load(), cs = VoiceChat::customStatusNow.load();
    const auto ln = [](int v) { return v < 0 ? std::string("not read yet") : std::string(VoiceChat::LoungeStatusName(static_cast<VoiceChat::LoungeReadStatus>(v))); };
    ImGui::TextDisabled("What the game readers see right now (green = working, grey = waiting for the right moment, red = does not work on this game build):");
    line("Game name table", VoiceChat::liveNamePool.load() != 0, false, VoiceChat::liveNamePool.load() ? "found by the engine part in this game" : "not found: voice lounge can not work");
    line("World pointer", VoiceChat::liveWorld.load() != 0, true, VoiceChat::liveWorld.load() ? "found by the engine part in this game" : "none yet (loading screen?)");
    line("Voice lounge / game mode", ls == 0, ls == 1 || ls == 2 || ls < 0, ln(ls) + (ls == 1 ? " (not in a lounge: normal)" : ""));
    line("Lobby subsystem", VoiceChat::liveSubsystem.load() != 0, true, VoiceChat::liveSubsystem.load() ? "found" : "looked for only while you are in a lounge");
    { const int fs = VoiceChat::identityFindState.load(); std::string t = is < 0 ? "not read yet" : VoiceChat::IdentityStatusName(static_cast<VoiceChat::IdentityReadStatus>(is));
      if (is != 0) t += fs == 1 ? " | searching for it in the game: " + std::to_string(VoiceChat::identityFindPct.load()) + "%" : fs == 2 ? " | found by the mod (saved)" : fs == 3 ? " | search finished: not found (needs an ONLINE match running)" : "";
      line("Online player identities", is == 0, is == 1 || is < 0 || fs == 1, t); }
    if (VoiceChat::identityStatusNow.load() != 0) {
        if (ImGui::SmallButton("Find the online player list now##idfind")) VoiceChat::requestIdentityFind = true;
        Tip("Use this while an ONLINE match is running (loading screen or fight). The mod looks in the game's memory for the list of players, starting from your own Steam id, then remembers the result. It only reads, in a low-priority background thread, and takes under a minute. After a game update this brings back voice in online matches.");
        ImGui::SameLine(); ImGui::Checkbox("Do it by itself in the menus##idauto", &Ex.idAuto); Tip("ON by default. When the player list cannot be read, the mod looks for it by itself about 45 seconds after the game started, while you are in the menus (up to 6 tries per game start, one every 2 minutes). It never starts during a match and waits if a match opens. Turn it off if you want it only with the button.");
    }
    line("Custom room (Player Match)", cs == 0, cs == 1 || cs < 0, cs < 0 ? "not read yet / not needed" : ln(cs));
    for (const auto& it : offItems) line(("Fight data: " + it.name).c_str(), it.state == 1, it.state == 0, it.why);
    ImGui::Separator();
}
static const int kOffSecs[7] = {0, 5, 10, 15, 20, 25, 30};   // Ex.offEvery: 0 = never
static void OffsetTick() {
    const int every = std::clamp(Ex.offEvery, 0, 6); if (!every) return;
    const uint64_t now = GetTickCount64(); if (offStampNow.empty()) offAt = 0;   // the first look happens at once
    if (offAllPassed) return;   // everything came out fine in this game run: nothing more to do until the game is started again
    uint64_t gap = static_cast<uint64_t>(kOffSecs[every]) * 1000; bool anyBad = false, anyWait = false; for (const auto& it : offItems) { if (it.state == 2) anyBad = true; else if (it.state == 0) anyWait = true; }
    if (anyBad && !anyWait) gap = (std::max)(gap, static_cast<uint64_t>(30000));   // something does not match and nothing is waiting for a fight: look slowly
    if (offAt && now - offAt < gap) return; offAt = now ? now : 1; OffsetCheck();
}
static void DrawOffsetChecks(bool full) {   // full: the table of every check; otherwise only the amber line
    if (!full) return;   // the amber warning with the list and the "Go there" buttons is the banner at the top of the chapter (UpdWarnUI.h)

    if (ImGui::SmallButton("Check now##offnow")) { offFrameSeen = -1; offFrameMoved = false; offPassed.clear(); offAllPassed = false; OffsetCheck(); }
    Tip("Runs the checks now. Some of them only work in a fight or training.");
    ImGui::SameLine(); ImGui::BeginDisabled(!offUpdated); if (ImGui::SmallButton("These offsets are fine for this game version##offack")) { Ex.gameStamp = offStampNow; offUpdated = false; offToasted = false; SaveAllSettings(); } ImGui::EndDisabled();
    Tip("Use this after you checked that the mod still works on the new game version (for example frame data shows in a fight). It stops the 'game was updated' warning until the next update.");
    ImGui::SameLine(); if (ImGui::SmallButton("Hide the warning for this game version##offhide")) { UpdIgnore("off:" + offStampNow); SaveAllSettings(); }
    Tip("The ! on the RESEARCH LAB button and its banner go away for this game build. They come back by themselves after the next game update. Use this when you do not use the features that read the game (frame data, results, side detection).");
    ImGui::SameLine(); ImGui::BeginDisabled(!UpdIgnored("off:" + offStampNow)); if (ImGui::SmallButton("Show the warning again##offshow")) { UpdUnignore("off:" + offStampNow); SaveAllSettings(); } ImGui::EndDisabled();
    ImGui::TextDisabled("Game build: %s   (accepted build: %s)", offStampNow.c_str(), Ex.gameStamp.c_str());
    for (const auto& it : offItems) { ImGui::TextColored(it.state == 1 ? ImVec4(0.4f, 0.9f, 0.4f, 1) : it.state == 2 ? ImVec4(1, 0.45f, 0.35f, 1) : ImVec4(0.7f, 0.7f, 0.7f, 1), "%s", it.state == 1 ? "OK       " : it.state == 2 ? "DOES NOT MATCH" : "not tested"); ImGui::SameLine(); ImGui::Text("%s: %s", it.name.c_str(), it.why.c_str()); }
}
// ---------- pointer finder: a lasting path ("T8+0x... > 0x10 > 0x68") to an address that moves ----------
struct LabPtrState { std::mutex m; std::vector<std::string> results; std::string status = "No search yet."; std::atomic<bool> busy{false}, cancel{false}; std::atomic<int> pct{0}; };
static LabPtrState labPtr;
static char labPtrTarget[96] = ""; static int labPtrDepth = 3, labPtrOffSel = 1, labGoTab = 0;   // labGoTab: 1 = jump to the Pointer finder tab, 2 = to the Structure view tab
static const uint32_t kLabPtrOffs[4] = {0x400, 0x800, 0x1000, 0x2000};
struct LabPtrNode { uintptr_t loc; uint32_t off; int parent; };
static void LabPtrStatus(const std::string& t) { std::lock_guard lk(labPtr.m); labPtr.status = t; }
static void LabPointerScanBody(uintptr_t target, int depth, uint32_t maxOff) {
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
    const uint64_t t0 = GetTickCount64(); const LabModule mod = LabModuleInfo(); const HANDLE proc = GetCurrentProcess();
    struct Tgt { uintptr_t addr; int node; };   // node -1 = the address we look for itself
    std::vector<LabPtrNode> nodes; std::vector<Tgt> cur{{target, -1}}; std::vector<std::string> out; std::set<std::string> seen;
    const auto isStatic = [&](uintptr_t a) { if (!mod.ok) return false; for (const auto& sc : mod.sec) if ((sc.flags & 0x80000000u) && a >= mod.base + sc.rva && a < mod.base + sc.rva + sc.size) return true; return false; };
    const auto specOf = [&](int node) { std::string t = "T8+" + LabHex(nodes[node].loc - mod.base); for (int n = node; n >= 0; n = nodes[n].parent) t += " > " + LabHex(nodes[n].off); return t; };
    const auto regs = LabRegions(2, mod); double total = 0; for (const auto& r : regs) total += static_cast<double>(r.n); if (total < 1) total = 1;
    std::vector<uint8_t> buf(1u << 20); uint64_t chunks = 0; bool stopOnline = false;
    for (int lv = 1; lv <= depth && !labPtr.cancel.load() && !stopOnline && !cur.empty(); ++lv) {
        std::sort(cur.begin(), cur.end(), [](const Tgt& a, const Tgt& b) { return a.addr < b.addr; });
        std::vector<LabPtrNode> found; double done = 0;
        for (const auto& rg : regs) {
            if (labPtr.cancel.load() || stopOnline || found.size() > 150000) break;
            for (size_t off = 0; off < rg.n; off += buf.size()) {
                if (labPtr.cancel.load()) break;
                if ((++chunks & 63) == 0) { if (MvsOnlineNow()) { stopOnline = true; break; } Sleep(1); }   // low priority, and never while an online match starts
                const size_t n = (std::min)(buf.size(), rg.n - off); SIZE_T got = 0;
                if (ReadProcessMemory(proc, reinterpret_cast<LPCVOID>(rg.a + off), buf.data(), n, &got) && got >= 8) {
                    for (size_t i = 0; i + 8 <= got; i += 8) {
                        uint64_t v; std::memcpy(&v, &buf[i], 8); if (v < 0x10000 || v > 0x7FFFFFFFFFFFull) continue;
                        auto it = std::lower_bound(cur.begin(), cur.end(), v, [](const Tgt& t, uint64_t x) { return t.addr < x; });
                        for (int k = 0; k < 4 && it != cur.end() && it->addr - v <= maxOff; ++k, ++it) found.push_back({rg.a + off + i, static_cast<uint32_t>(it->addr - v), it->node});
                    }
                }
                done += static_cast<double>(n); labPtr.pct = static_cast<int>(((lv - 1) + done / total) * 100.0 / depth);
                LabPtrStatus("Level " + std::to_string(lv) + " of " + std::to_string(depth) + ": " + std::to_string(found.size()) + " pointer(s) so far, " + std::to_string(out.size()) + " path(s) found");
            }
        }
        if (labPtr.cancel.load() || stopOnline) break;
        std::sort(found.begin(), found.end(), [](const LabPtrNode& a, const LabPtrNode& b) { return a.off < b.off; });   // the closest pointers first
        std::vector<Tgt> next; std::set<uintptr_t> used;
        for (const auto& f : found) {
            if (!used.insert(f.loc).second) continue;
            const int idx = static_cast<int>(nodes.size()); nodes.push_back(f);
            if (isStatic(f.loc)) { const std::string sp = specOf(idx); std::string e; if (LabResolve(sp, e) == target && seen.insert(sp).second) out.push_back(sp); }   // checked now: the path really leads to the address
            else if (next.size() < 4000) next.push_back({f.loc, idx});
            if (out.size() >= 300) break;
        }
        cur.swap(next); if (out.size() >= 300) break;
    }
    std::sort(out.begin(), out.end(), [](const std::string& a, const std::string& b) { const auto c = [](const std::string& x) { return std::count(x.begin(), x.end(), '>'); }; return c(a) != c(b) ? c(a) < c(b) : a < b; });
    const double secs = static_cast<double>(GetTickCount64() - t0) / 1000.0; char tb[160];
    const bool cancelled = labPtr.cancel.load();
    std::snprintf(tb, sizeof tb, "%s: %zu path(s) in %.0f s%s.", stopOnline ? "Stopped (an online match began)" : cancelled ? "Cancelled" : "Done", out.size(), secs, out.empty() ? " (try more levels or a bigger offset range)" : "");
    { std::lock_guard lk(labPtr.m); labPtr.results.swap(out); labPtr.status = tb; } labPtr.pct = 100; LabLog(std::string("pointer finder: ") + tb); labPtr.busy = false;
}
static void LabPointerScan(uintptr_t target, int depth, uint32_t maxOff) { try { LabPointerScanBody(target, depth, maxOff); } catch (...) { LabPtrStatus("Stopped by an error."); labPtr.busy = false; } }
static uintptr_t LabParseTarget(const char* txt, std::string& err) {   // "0x1F2A3B4C0", "@0x...", "T8+0x...", "P1:0x..."
    std::string t = txt; while (!t.empty() && t.front() == ' ') t.erase(0, 1); if (t.empty()) { err = "Type an address first."; return 0; }
    if (std::isxdigit(static_cast<unsigned char>(t[0])) && t.rfind("T8", 0) != 0) t = "@" + t;
    return LabResolve(t, err);
}
static void DrawPointerFinder() {
    ImGui::TextWrapped("POINTER FINDER: an address you found (for example by a value search) usually moves when the game restarts. This looks through the game's memory for a lasting path to it, like 'T8+0x959A320 > 0x10 > 0x68', that starts inside the game's own data and so works again next time. It reads a lot of memory, takes minutes, and runs only when you are NOT in an online match.");
    Tip("How it works: level 1 finds every place in memory that holds a pointer to (or just before) your address. If such a place is inside the game's program data, that is a path. If not, level 2 looks for pointers to THOSE places, and so on, up to the number of levels you choose. Each level is a full read of the game's memory, so more levels take longer. Every path shown was followed once to check that it really leads to your address. After a game restart, check the path again in the watch list: if the value is right, it works.");
    ImGui::SetNextItemWidth(ImGui::GetFontSize() * 18); ImGui::InputTextWithHint("##ptrt", "address, like 0x1F2A3B4C0 or P1:0x2934", labPtrTarget, sizeof labPtrTarget);
    Tip("The address to find a path to. A real address (hex), or 'P1:0x…' / 'P2:0x…' for a fighter-data field. Right-click a value in the Watch list and choose 'Find a path to this address' to fill it in.");
    ImGui::SameLine(); { const char* dl[] = {"1 level (fast)", "2 levels", "3 levels (default)", "4 levels (slow)"}; int di = labPtrDepth - 1; ImGui::SetNextItemWidth(ImGui::GetFontSize() * 10); if (ImGui::Combo("##ptrd", &di, dl, 4)) labPtrDepth = di + 1; }
    Tip("How many pointer hops to follow. Most game values are 2 to 4 hops from the program's data.");
    ImGui::SameLine(); { const char* ol[] = {"offsets up to 0x400", "up to 0x800 (default)", "up to 0x1000", "up to 0x2000"}; ImGui::SetNextItemWidth(ImGui::GetFontSize() * 12); ImGui::Combo("##ptro", &labPtrOffSel, ol, 4); }
    Tip("How far in front of your address a pointer may point. A bigger range finds more paths (an object's field is usually inside the object) but takes longer and gives more noise.");
    const bool busy = labPtr.busy.load(), online = MvsOnlineNow();
    ImGui::BeginDisabled(busy || online || !Ex.labOn);
    if (ImGui::Button("Find a path##ptrgo")) { std::string e; const uintptr_t t = LabParseTarget(labPtrTarget, e);
        if (!t) LabPtrStatus(e.empty() ? "That address could not be used." : "That address could not be used: " + e);
        else { uint8_t probe[4]; if (!LabRead(t, probe, 4)) LabPtrStatus("That address cannot be read right now."); else { bool exp = false; if (labPtr.busy.compare_exchange_strong(exp, true)) { labPtr.cancel = false; labPtr.pct = 0; { std::lock_guard lk(labPtr.m); labPtr.results.clear(); labPtr.status = "Starting..."; } LabLog("pointer finder: " + LabHex(t) + ", " + std::to_string(labPtrDepth) + " level(s)"); std::thread(LabPointerScan, t, labPtrDepth, kLabPtrOffs[std::clamp(labPtrOffSel, 0, 3)]).detach(); } } } }
    ImGui::EndDisabled(); Tip("Starts the search. It runs in the background at low priority; the game keeps running. Not available online.");
    ImGui::SameLine(); ImGui::BeginDisabled(!busy); if (ImGui::Button("Stop the search##ptrstop")) labPtr.cancel = true; ImGui::EndDisabled();
    Tip("Stops the pointer search. Paths found so far are kept.");
    if (online) ImGui::TextColored(ImVec4(1, 0.8f, 0.3f, 1), "An online match is on: the pointer finder is off (it reads too much memory).");
    if (busy) ImGui::ProgressBar(labPtr.pct.load() / 100.0f, ImVec2(ImGui::GetFontSize() * 20, 0));
    std::string st; std::vector<std::string> res; { std::lock_guard lk(labPtr.m); st = labPtr.status; res = labPtr.results; }
    ImGui::TextDisabled("%s", st.c_str());
    if (!res.empty()) { ImGui::BeginChild("ptrres", ImVec2(0, ImGui::GetTextLineHeightWithSpacing() * 12), true, ImGuiWindowFlags_HorizontalScrollbar);
        for (size_t i = 0; i < res.size(); ++i) { ImGui::PushID(static_cast<int>(i)); ImGui::TextUnformatted(res[i].c_str()); ImGui::SameLine();
            if (ImGui::SmallButton("Add to the watch list")) { LabWatch w; w.name = "path " + std::to_string(labWatch.size() + 1); w.spec = res[i]; w.type = 0; w.note = "pointer finder, for " + std::string(labPtrTarget); labWatch.push_back(w); LabSaveWatch(); LabLog("watch line added from the pointer finder: " + res[i]); }
            ImGui::SameLine(); if (ImGui::SmallButton("Copy")) LabCopy(res[i]); ImGui::PopID(); }
        ImGui::EndChild(); }
}
// ---------- hold a value: keeps writing it (only while the Write choice allows it) ----------
static bool LabWriteRow(LabWatch& w, bool undo, std::string& why) {   // one write of the row's value (undo: its restore value)
    const std::string& txt = undo ? w.undoVal : w.newVal; if (txt.empty()) { why = undo ? "no restore value" : "no value to write"; return false; }
    LabVal lv; if (!LabParseVal(w.type, txt.c_str(), lv)) { why = "the value does not fit the type"; return false; }
    std::string e; const uintptr_t a = LabResolve(w.spec, e); if (!a) { why = "the address does not resolve now"; return false; }
    if (!LabWriteVal(a, w.type, lv)) { why = "the game did not accept the write"; return false; } return true;
}
static void LabApplySet(bool undo) {   // the keys / buttons: write (or restore) every ticked row once
    if (!Ex.labOn) { Notify("RESEARCH LAB", "Tick the Research Lab box first.", 3.0); return; }
    std::string whyNo; if (!WriteAllowedNow(&whyNo)) { Notify("RESEARCH LAB", whyNo.c_str(), 6.0); return; }
    int ok = 0, bad = 0, skipped = 0; for (auto& w : labWatch) { if (!w.use) continue; if (LabRowOlder(w)) { ++skipped; continue; } std::string why; if (LabWriteRow(w, undo, why)) { ++ok; w.on = !undo; if (undo) w.hold = false; } else { ++bad; LabLog(std::string(undo ? "RESTORE" : "WRITE") + " " + w.name + " failed: " + why); }}
    if (!ok && !bad && !skipped) { Notify("RESEARCH LAB", "No row is ticked 'Use' in the Watch list.", 4.0); return; }
    labLinesUntil = GetTickCount64() + 4000; LabLog(std::string(undo ? "RESTORE set: " : "WRITE set: ") + std::to_string(ok) + " written, " + std::to_string(bad) + " failed, " + std::to_string(skipped) + " skipped (older game version)");
    Notify("RESEARCH LAB", ((undo ? "Restored " : "Written ") + std::to_string(ok) + " row(s)" + (bad ? ", " + std::to_string(bad) + " failed" : "") + (skipped ? ", " + std::to_string(skipped) + " skipped (older game version)" : "") + ".").c_str(), 3.0);
}
static int* LabRowKeyPtr(int idx) { return idx >= 0 && idx < static_cast<int>(labWatch.size()) ? &labWatch[static_cast<size_t>(idx)].key : nullptr; }
static void LabRowToggle(size_t i) {   // a row's own key: write its value (ON); with a restore value typed, the next press restores it (OFF)
    if (i >= labWatch.size()) return; LabWatch& w = labWatch[i];
    if (!Ex.labOn) { Notify("RESEARCH LAB", "Tick the Research Lab box first.", 3.0); return; }
    std::string whyNo; if (!WriteAllowedNow(&whyNo)) { Notify("RESEARCH LAB", whyNo.c_str(), 6.0); return; }
    if (LabRowOlder(w)) { Notify("RESEARCH LAB", (w.name + ": found on an older game version - confirm the row first.").c_str(), 5.0); return; }
    const bool off = w.on && !w.undoVal.empty(); std::string why;
    if (LabWriteRow(w, off, why)) { w.on = !off; if (off && w.hold) { w.hold = false; LabSaveWatch(); } labLinesUntil = GetTickCount64() + 4000; LabLog(std::string(off ? "KEY restore " : "KEY write ") + w.name); Notify("RESEARCH LAB", (w.name + (off ? ": OFF" : ": ON")).c_str(), 2.0); }
    else { LabLog("KEY on " + w.name + " failed: " + why); Notify("RESEARCH LAB", (w.name + ": not done (" + why + ").").c_str(), 4.0); }
}
static void LabRowKeyPoll(const std::function<bool(int)>& edge) { for (size_t i = 0; i < labWatch.size(); ++i) if (labWatch[i].key > 0 && edge(labWatch[i].key)) LabRowToggle(i); }
static void LabLinesFrame() {   // the action lines on the game screen: every row that has a key or a Use tick, with ON / OFF
    const bool pv = GetTickCount64() < labLinesPreview; if (!Ex.labOn && !pv) return; if (!Ex.labBox.on && !pv) return;
    const uint64_t now = GetTickCount64(); const int mode = std::clamp(Ex.labLines, 0, 2); if (!pv && mode == 1 && now >= labLinesUntil) return;
    std::vector<OvLine> L;
    for (const auto& w : labWatch) { if (w.show) { static std::map<std::string, std::pair<uint64_t, std::string>> vc; auto& ce = vc[w.spec]; if (now - ce.first > 100 || ce.second.empty()) { ce.second = LabWatchValue(w); ce.first = now; }   // read about 10 times a second, not every frame
            const std::string& v = ce.second; L.push_back({(w.name.size() > 24 ? w.name.substr(0, 24) : w.name) + ": " + v, 0x9FB4C8, 1.0f}); continue; }   // a live value line
        if (w.key <= 0 && !w.use) continue; const bool on = w.on || w.hold; if (!pv && mode == 2 && !on) continue;
        L.push_back({(w.name.size() > 24 ? w.name.substr(0, 24) : w.name) + ": " + (on ? "ON" : "OFF") + (w.key > 0 ? "   [" + HotkeyName(w.key) + "]" : ""), on ? 0x7FE59B : -1, 1.0f}); }
    if (L.empty() && pv) { L.push_back({"Heat: ON   [F5]", 0x7FE59B, 1.0f}); L.push_back({"Game speed: OFF   [F6]", -1, 1.0f}); }
    if (!L.empty()) OvDraw(Ex.labBox, L, pv);
}
static void LabHoldTick() {   // Hold rows keep writing their value; remembered Hold resumes by itself once the Research Lab is on and writing is allowed
    static uint64_t next = 0; static bool paused = false; const uint64_t now = GetTickCount64(); if (now < next) return; next = now + 30;
    bool any = false; for (const auto& w : labWatch) if (w.hold) { any = true; break; } if (!any) { paused = false; return; }
    if (!Ex.labOn) return;   // paused while the lab is off; the ticks stay
    std::string why; if (!WriteAllowedNow(&why)) { if (!paused) { paused = true; Notify("RESEARCH LAB", ("Hold is paused: " + why).c_str(), 6.0); LabLog("hold paused: " + why); } return; }
    if (paused) { paused = false; LabLog("hold resumes"); }
    for (auto& w : labWatch) if (w.hold) {
        if (LabRowOlder(w)) continue;   // found on an older game version: nothing is written until it is confirmed
        LabVal lv; if (!LabParseVal(w.type, w.newVal.c_str(), lv)) { w.hold = false; continue; }
        std::string e; const uintptr_t a = LabResolve(w.spec, e); if (!a) continue;
        uint8_t cur[8]{}; if (!LabRead(a, cur, kLabSz[w.type])) continue; if (LabEq(LabDecode(w.type, cur), lv)) continue;
        LabWriteVal(a, w.type, lv);
    }
}
// ---------- structure view: the bytes around an address, read as numbers, floats and pointers ----------
static char labStAddr[96] = ""; static int labStSize = 1; static std::vector<uint8_t> labStPrev; static std::vector<uint64_t> labStChg; static uintptr_t labStPrevAt = 0;
static bool labDelOlderArmed = false;
static int LabDeleteOlderRows(std::string* msg) {   // removes the rows still on an older game version; they are first saved as a list so nothing is lost
    std::vector<LabWatch> gone; for (const auto& w : labWatch) if (LabRowOlder(w)) gone.push_back(w);
    if (gone.empty()) return 0;
    std::error_code ec; std::filesystem::create_directories(LabListDir(), ec);
    const std::string nm = "removed-old-rows-" + LabListName(labBuildNow.empty() ? std::string("old") : labBuildNow);
    { std::lock_guard lk(labFileMutex); std::ofstream f(LabListDir() / (nm + ".tsv"), std::ios::trunc); if (f) f << LabRowsText(gone, false); if (!f) { if (msg) *msg = "The backup list could not be saved, so nothing was deleted."; return -1; } }
    for (auto it = labWatch.begin(); it != labWatch.end();) { if (LabRowOlder(*it)) it = labWatch.erase(it); else ++it; }
    LabSaveWatch(); labListsRead = false;
    if (msg) *msg = "Deleted " + std::to_string(gone.size()) + " row(s). They were saved first as the list '" + nm + "' (Watch list > Saved lists).";
    return static_cast<int>(gone.size());
}
static void LabDrawDeleteOlder(const char* id) {   // a two-step button: used in the Watch list and in the update banner (Diagnostics)
    ImGui::PushID(id);
    const int n = LabOlderCount();
    if (n <= 0) { labDelOlderArmed = false; ImGui::PopID(); return; }
    if (!labDelOlderArmed) {
        if (ImGui::SmallButton("Delete the rows that were not updated")) labDelOlderArmed = true;
        Tip("For the rows 'Update the rows' could not move. It does not delete anything yet: it asks you first, and saves the rows as a list before they go.");
    } else {
        ImGui::PushTextWrapPos(ImGui::GetFontSize() * 44.0f);
        ImGui::TextColored(ImVec4(1.0f, 0.78f, 0.2f, 1.0f), "Are you sure? %d amber row%s will be deleted from the watch list. They are saved first as a list called 'removed-old-rows-...' (Watch list > Saved lists > Load) so you can get them back. After that, the lab does not know where those values are on this game version. To find a value again: RESEARCH LAB > Value search tab (search for the value in a fight, change it, search again), then add the address with 'Add to the watch list'. The mod cannot find these addresses by itself.", n, n == 1 ? "" : "s");
        ImGui::PopTextWrapPos();
        if (ImGui::SmallButton("Yes, delete them")) { std::string m; LabDeleteOlderRows(&m); labListMsg = m; labDelOlderArmed = false; }
        ImGui::SameLine(); if (ImGui::SmallButton("No, keep them")) labDelOlderArmed = false;
    }
    ImGui::PopID();
}
static void DrawStructureView(const LabModule& mod) {
    ImGui::TextWrapped("STRUCTURE VIEW: the bytes around an address, each 4 bytes shown as a whole number and as a decimal, and each 8 bytes checked for being a pointer. Values that changed in the last second are yellow. Useful to find the fields next to one you already know.");
    Tip("Games keep one object's fields together. If you know where 'heat' is, the values around it (rage, timers, flags) are often right next to it. Watch the yellow values change while you play to tell which field is which. Right-click a row to add it to the watch list or to follow a pointer.");
    ImGui::SetNextItemWidth(ImGui::GetFontSize() * 18); ImGui::InputTextWithHint("##sta", "address, like 0x1F2A3B4C0 or P1:0x2934", labStAddr, sizeof labStAddr);
    Tip("A real address (hex), 'T8+0x…', or 'P1:0x…' / 'P2:0x…' for a fighter-data field. Right-click a value in the Watch list and choose 'Show in the structure view' to fill it in.");
    ImGui::SameLine(); { const char* sl[] = {"128 bytes", "256 bytes (default)", "512 bytes", "1024 bytes"}; ImGui::SetNextItemWidth(ImGui::GetFontSize() * 10); ImGui::Combo("##sts", &labStSize, sl, 4); }
    Tip("How many bytes to show from the address.");
    const size_t size = static_cast<size_t>(128) << std::clamp(labStSize, 0, 3); std::string e; const uintptr_t a = LabParseTarget(labStAddr, e);
    if (!a) { ImGui::TextDisabled("%s", labStAddr[0] ? ("(" + e + ")").c_str() : "Type an address to look at."); return; }
    std::vector<uint8_t> now(size); if (!LabRead(a, now.data(), size)) { ImGui::TextColored(ImVec4(1, 0.8f, 0.3f, 1), "That memory cannot be read right now."); return; }
    const uint64_t t = GetTickCount64(); if (labStPrevAt != a || labStPrev.size() != size) { labStPrev = now; labStChg.assign(size / 4, 0); labStPrevAt = a; }
    for (size_t i = 0; i < size / 4; ++i) if (std::memcmp(&now[i * 4], &labStPrev[i * 4], 4)) labStChg[i] = t; labStPrev = now;
    ImGui::TextDisabled("Showing %s (%s)", LabHex(a).c_str(), LabModText(a, mod).c_str());
    if (ImGui::BeginTable("labst", 5, ImGuiTableFlags_RowBg | ImGuiTableFlags_Borders | ImGuiTableFlags_ScrollY | ImGuiTableFlags_ScrollX | ImGuiTableFlags_Resizable, ImVec2(0, ImGui::GetTextLineHeightWithSpacing() * 16))) {
        ImGui::TableSetupScrollFreeze(0, 1); ImGui::TableSetupColumn("Offset", ImGuiTableColumnFlags_WidthFixed, 70); ImGui::TableSetupColumn("Bytes", ImGuiTableColumnFlags_WidthFixed, 110); ImGui::TableSetupColumn("Whole number", ImGuiTableColumnFlags_WidthFixed, 130); ImGui::TableSetupColumn("Decimal (float)", ImGuiTableColumnFlags_WidthFixed, 130); ImGui::TableSetupColumn("Pointer to", ImGuiTableColumnFlags_WidthFixed, 260); ImGui::TableHeadersRow();
        for (size_t i = 0; i < size / 4; ++i) {
            ImGui::TableNextRow(); ImGui::PushID(static_cast<int>(i)); const bool hot = labStChg[i] && t - labStChg[i] < 1000; const ImVec4 col = hot ? ImVec4(1, 0.9f, 0.3f, 1) : ImGui::GetStyle().Colors[ImGuiCol_Text]; const uint8_t* p = &now[i * 4];
            ImGui::TableSetColumnIndex(0); ImGui::Selectable(("+0x" + [&] { char b[16]; std::snprintf(b, sizeof b, "%X", static_cast<unsigned>(i * 4)); return std::string(b); }()).c_str(), false, ImGuiSelectableFlags_SpanAllColumns);
            if (ImGui::BeginPopupContextItem("stctx")) {
                const std::string base = labStAddr; const bool fighter = base.size() > 3 && (base[0] == 'P' || base[0] == 'p') && base[2] == ':'; uint64_t o = fighter ? std::strtoull(base.c_str() + 3, nullptr, 16) : 0;
                const auto spec = [&]() { char b[64]; if (fighter) { std::snprintf(b, sizeof b, "P%c:0x%llX", base[1], static_cast<unsigned long long>(o + i * 4)); return std::string(b); } const uintptr_t ra = a + i * 4; return (ra >= mod.base && ra < mod.base + mod.size) ? "T8+" + LabHex(ra - mod.base) : "@" + LabHex(ra); };
                if (ImGui::MenuItem("Add to the watch list (whole number)")) { LabWatch w; w.name = "field +0x" + std::to_string(i * 4); w.spec = spec(); w.type = 0; labWatch.push_back(w); LabSaveWatch(); }
                if (ImGui::MenuItem("Add to the watch list (decimal)")) { LabWatch w; w.name = "field +0x" + std::to_string(i * 4); w.spec = spec(); w.type = 2; labWatch.push_back(w); LabSaveWatch(); }
                if ((i & 1) == 0 && i * 4 + 8 <= size) { uint64_t pv; std::memcpy(&pv, p, 8); if (pv > 0x10000 && pv < 0x7FFFFFFFFFFFull && ImGui::MenuItem("Follow this pointer")) { std::snprintf(labStAddr, sizeof labStAddr, "0x%llX", static_cast<unsigned long long>(pv)); } }
                ImGui::EndPopup(); }
            ImGui::TableSetColumnIndex(1); ImGui::TextColored(col, "%02X %02X %02X %02X", p[0], p[1], p[2], p[3]);
            ImGui::TableSetColumnIndex(2); { int32_t x; std::memcpy(&x, p, 4); ImGui::TextColored(col, "%d", x); }
            ImGui::TableSetColumnIndex(3); { float f; std::memcpy(&f, p, 4); if (std::isfinite(f) && std::fabs(f) > 1e-6f && std::fabs(f) < 1e8f) ImGui::TextColored(col, "%.4f", f); else ImGui::TextDisabled("-"); }
            ImGui::TableSetColumnIndex(4); if ((i & 1) == 0 && i * 4 + 8 <= size) { uint64_t pv; std::memcpy(&pv, p, 8); uint8_t probe[4]; if (pv > 0x10000 && pv < 0x7FFFFFFFFFFFull && LabRead(static_cast<uintptr_t>(pv), probe, 4)) ImGui::Text("%s", LabModText(static_cast<uintptr_t>(pv), mod).c_str()); }
            ImGui::PopID(); }
        ImGui::EndTable(); }
}
static void DrawLabGuide(const LabModule& mod, bool online) {
    ImGui::TextWrapped("GUIDE: three ways to find an address. 1) The live fighter view shows what the mod already reads. 2) Recipes set up a ready-made search. 3) 'Find anything' walks you through your own thing, for example crouching, a special stance, or a bar.");
    ImGui::SeparatorText("1. Live fighter view");
    static const struct { const char* key; uint64_t def; const char* name; const char* tip; } F[] = {{"char_id", 0x168, "Character", "The character number."}, {"move_id", 0x550, "Move number", "Which move is playing."}, {"simple_move_state", 0x688, "Move state", "Standing, crouching, walking, airborne, on the ground..."}, {"input_direction", 0x2934, "Held direction", "What the stick is holding."}, {"input_attack", 0x3fec, "Held buttons", "Attack buttons as a number."}, {"damage_taken", 0x1608, "Damage taken", "Counts up as the fighter is hit."}, {"hit_outcome", 0x634, "Hit outcome", "Block, hit, counter hit, whiff..."}, {"recovery", 0x5e4, "Recovery frames", ""}, {"actionable_frame", 0x5e8, "Actionable frame", ""}};
    uintptr_t b[2]{}; uint32_t blk = 0; int fr = 0; const bool have = LabFreshBlocks(b[0], b[1], blk, fr);
    if (!have) ImGui::TextDisabled("No fight found. Start a fight (training mode is best) and this fills in by itself.");
    else {
        ImGui::TextDisabled("Frame %d. Values are read from the newest of the game's 32 rollback copies. 'Watch' adds a line to the Watch list that follows the fighter.", fr);
        if (ImGui::BeginTable("labfv", 4, ImGuiTableFlags_RowBg | ImGuiTableFlags_Borders | ImGuiTableFlags_Resizable | ImGuiTableFlags_ScrollX, ImVec2(0, 0))) {
            ImGui::TableSetupColumn("What", ImGuiTableColumnFlags_WidthFixed, 150); ImGui::TableSetupColumn("P1", ImGuiTableColumnFlags_WidthFixed, 230); ImGui::TableSetupColumn("P2", ImGuiTableColumnFlags_WidthFixed, 230); ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, 215); ImGui::TableHeadersRow();
            for (int i = 0; i < 9; ++i) { const uint64_t off = LabIniNum("PlayerDataAddress", F[i].key, F[i].def); ImGui::TableNextRow(); ImGui::PushID(i); ImGui::TableSetColumnIndex(0); ImGui::TextUnformatted(F[i].name); if (F[i].tip[0] && ImGui::IsItemHovered()) { ImGui::BeginTooltip(); ImGui::Text("%s (at +%s inside the fighter's data)", F[i].tip, LabHex(off).c_str()); ImGui::EndTooltip(); }
                for (int p = 0; p < 2; ++p) { ImGui::TableSetColumnIndex(1 + p); int32_t v = 0; if (!LabRead(b[p] + static_cast<uintptr_t>(off), &v, 4)) { ImGui::TextDisabled("?"); continue; }
                    const char* nmv = i == 2 ? LabStateName(v) : i == 3 ? LabDirName(v) : ""; if (nmv[0]) ImGui::Text("%d  (%s)", v, nmv); else ImGui::Text("%d", v); }
                ImGui::TableSetColumnIndex(3); if (ImGui::SmallButton("Watch P1+P2")) { for (int p = 0; p < 2; ++p) { LabWatch w; w.name = std::string("P") + (p ? "2 " : "1 ") + F[i].name; w.type = 0; w.spec = std::string(p ? "P2:" : "P1:") + LabHex(off); w.note = "fighter data"; labWatch.push_back(w); } LabSaveWatch(); LabLog(std::string("watch added from the guide: ") + F[i].name); }
                ImGui::PopID(); }
            ImGui::EndTable(); }
        int32_t s1 = 0, s2 = 0; const uint64_t so = LabIniNum("PlayerDataAddress", "simple_move_state", 0x688); LabRead(b[0] + so, &s1, 4); LabRead(b[1] + so, &s2, 4);
        ImGui::Text("Crouching now:  P1 %s   P2 %s", (s1 >= 5 && s1 <= 7) ? "YES" : "no", (s2 >= 5 && s2 <= 7) ? "YES" : "no"); Tip("Move state 5, 6 or 7 means crouching. This is the proof that your own 'custom thing' can be read from the fighter data.");
    }
    ImGui::SeparatorText("2. Recipes");
    ImGui::TextWrapped("Pick what you want to find. 'Set up this search' fills in the Value search tab and shows the steps there; then do the steps in the game and press the narrow buttons (or the in-game keys below).");
    for (int i = 0; i < static_cast<int>(sizeof kLabRecipes / sizeof kLabRecipes[0]); ++i) { const auto& r = kLabRecipes[i]; ImGui::PushID(1000 + i);
        if (ImGui::TreeNode(r.title)) { ImGui::TextWrapped("%s", r.what); ImGui::TextWrapped("Steps: %s", r.steps);
            if (ImGui::Button("Set up this search")) { labType = r.type; labScope = r.scope; labFirst = r.first; labNext = 1; std::snprintf(labV1, sizeof labV1, "%s", r.val); labGuideNote = std::string(r.title) + " - " + r.steps; labGoSearch = true; LabLog(std::string("guide recipe: ") + r.title); }
            Tip("Fills in the type, where to look and the first search for you, then takes you to the Value search tab. Nothing is searched until you press 'First search' there.");
            ImGui::TreePop(); }
        ImGui::PopID(); }
    ImGui::SeparatorText("3. Find anything (your own)");
    static char wname[48] = ""; static int wkind = 0, wscope = 3, wtype = 0; static char wval[48] = "";
    ImGui::SetNextItemWidth(220); ImGui::InputTextWithHint("##wname", "name it, e.g. my stance", wname, sizeof wname); Tip("The name the found addresses get in the Watch list.");
    const char* kinds[] = {"On / off (a state: crouching, a stance, heat active...)", "A counter that goes up or down (a timer, a meter...)", "A number I can read on the screen (rounds, health...)"}; ImGui::SetNextItemWidth(420); ImGui::Combo("What is it like?##wk", &wkind, kinds, 3);
    const char* ws[] = {"The fighters' data (best for anything about a fighter)", "The program's data (round, timer, menus)", "All writable game memory (slow)"}; const int wsv[] = {3, 0, 2}; static int wsi = 0; ImGui::SetNextItemWidth(420); if (ImGui::Combo("Where to look##ws", &wsi, ws, 3)) wscope = wsv[wsi];
    if (wscope == 2) { ImGui::TextWrapped("Big search (the whole game memory, slow, offline): start it when the number is NOT 0, because zeros are everywhere. Example: at a 1-0 score type 1 and press Start. Then narrow with 'It is exactly' only, until fewer than 4 million are left; after that every button works."); ImGui::Checkbox("1 and 2 byte numbers: only look every 4th spot (faster, covers most)##wbig", &labBigStep4); Tip("Smaller and much faster. Most counters sit on a 4-byte boundary. Untick it only if the search finds nothing; the memory needed is then 4 times bigger and a 1 byte search can be too big."); }
    ImGui::SetNextItemWidth(260); ImGui::Combo("Value type##wt", &wtype, kLabTypeNames, 6); Tip("Flags and states are usually '4 bytes' or '1 byte'. Bars and timers are often 'Float'. If the search ends with nothing, try another type.");
    const bool busy = labScan.busy.load(); const bool blockedOnline = online || (MvsOnlineNow() && LabOnlineChoice() == 1 && wscope == 2);
    static const char* hint[] = {"1) Make sure it is OFF, then press 'Start'. 2) Turn it ON in the game, press 'It changed'. 3) Turn it OFF again, press 'It changed'. 4) Stay the same for a moment, press 'Did not change'. Repeat 2-4 until about 40 are left.", "1) Press 'Start' while it holds a value. 2) Wait until it goes up (or down), press the matching button. 3) Repeat; use 'Did not change' while it holds still.", "1) Type the number shown on screen and press 'Start'. 2) Let it change, type the new number, press 'It is exactly'. Repeat until a few are left."};
    ImGui::TextWrapped("%s", hint[wkind]);
    if (wkind == 2) { ImGui::SetNextItemWidth(120); ImGui::InputText("number now##wv", wval, sizeof wval); }
    ImGui::BeginDisabled(busy || blockedOnline);
    if (ImGui::Button("Start (first search)##wz")) { LabVal lo, hi; if (wkind == 2 && !LabParseVal(wtype, wval, lo)) { std::lock_guard lk(labScan.m); labScan.status = "Type the number first."; } else { labScan.busy = true; labScan.cancel = false; labScan.pct = 0; { std::lock_guard lk(labScan.m); labScan.status = "Searching..."; } LabLog(std::string("guide wizard start: ") + wname + " kind " + std::to_string(wkind) + " scope " + std::to_string(wscope)); std::thread(wscope == 3 ? LabFirstScanBlock : LabFirstScan, wtype, wscope, wkind == 2 ? 0 : 6, lo, hi).detach(); } }
    ImGui::EndDisabled(); ImGui::SameLine();
    ImGui::BeginDisabled(busy || blockedOnline || !labScan.have);
    auto nb = [&](const char* l, int mode) { const bool offBig = labBigOn.load() && mode != 0; if (offBig) ImGui::BeginDisabled(); const bool pressed = ImGui::Button(l); if (offBig) { ImGui::EndDisabled(); if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) { ImGui::BeginTooltip(); ImGui::TextUnformatted("Not yet: while millions are left use 'It is exactly' with the number now on screen."); ImGui::EndTooltip(); } } if (pressed) { LabVal lo, hi; bool ok = true; if (mode == 0) ok = LabParseVal(labScan.type, wval, lo); if (!ok) { std::lock_guard lk(labScan.m); labScan.status = "Type the number first."; } else { labScan.busy = true; labScan.cancel = false; labScan.pct = 0; LabLog("guide wizard narrow: mode " + std::to_string(mode)); std::thread(LabNextScan, mode, lo, hi).detach(); } ImGui::SameLine(); } };
    if (wkind == 0) { nb("It changed", 1); nb("Did not change", 2); } else if (wkind == 1) { nb("Went up", 3); nb("Went down", 4); nb("Did not change", 2); } else { nb("It is exactly", 0); nb("Did not change", 2); }
    ImGui::EndDisabled(); ImGui::NewLine();
    if (busy) { ImGui::ProgressBar(labScan.pct.load() / 100.0f, ImVec2(-1, 0)); ImGui::SameLine(); if (ImGui::SmallButton("Stop the search##wz")) labScan.cancel = true; }
    size_t cnt = 0; std::string st; { std::lock_guard lk(labScan.m); st = labScan.status; cnt = labBigOn.load() ? static_cast<size_t>(labBigN.load()) : labScan.addr.size(); } ImGui::TextWrapped("%s", st.c_str());
    ImGui::BeginDisabled(!labScan.have && labGuideNote.empty()); if (ImGui::SmallButton("End this guide search##wz2")) LabEndGuideSearch(); ImGui::EndDisabled(); Tip("Stops the search and clears the list of found addresses, so you can start clean. Your Watch list and notes are kept.");
    if (labScan.have && cnt > 0 && cnt <= 40) {
        ImGui::BeginDisabled(busy); if (ImGui::Button("Add these to the Watch list")) { int ty; std::vector<uint64_t> A; { std::lock_guard lk(labScan.m); A = labScan.addr; ty = labScan.type; }
            for (size_t k = 0; k < A.size(); ++k) { LabWatch w; w.type = ty; w.name = std::string(wname[0] ? wname : "found") + " #" + std::to_string(k + 1); const bool isB = (A[k] >> 63) != 0; const uintptr_t a = static_cast<uintptr_t>(A[k]);
                w.spec = isB ? std::string(((A[k] >> 56) & 1) ? "P2:" : "P1:") + LabHex(A[k] & 0xFFFFFFFFFFFFull) : (mod.ok && a >= mod.base && a < mod.base + mod.size) ? "T8+" + LabHex(a - mod.base) : "@" + LabHex(a);
                w.note = std::string("guide: ") + wname + " (" + (wkind == 0 ? "on/off" : wkind == 1 ? "counter" : "number") + ")"; labWatch.push_back(w); } LabSaveWatch(); LabLog(std::string("guide wizard: ") + std::to_string(A.size()) + " added as " + wname); Notify("RESEARCH LAB", "Added to the Watch list. Start a recording there and press Mark.", 3); }
        ImGui::EndDisabled(); Tip("Adds the survivors with your name. Then in the Watch list start recording, do the thing, press Mark, and the log shows which one moves with it.");
    } else if (cnt > 40) ImGui::TextDisabled("Keep narrowing: it can be added when 40 or fewer are left.");
    ImGui::SeparatorText("In-game narrow keys");
    ImGui::TextWrapped("So you do not have to leave the game: do the action, press the key, and the current search is narrowed. A small message shows what happened. All unassigned by default.");
    HotkeyRow("Key: narrow - it changed", 80, &Ex.labKeyN1, "Unassigned by default. Keeps only the addresses whose value changed since the last step."); HotkeyRow("Key: narrow - did not change", 81, &Ex.labKeyN2, "Unassigned by default. Keeps only the addresses whose value stayed the same.");
    HotkeyRow("Key: narrow - went up", 82, &Ex.labKeyN3, "Unassigned by default. Keeps only the addresses whose value went up."); HotkeyRow("Key: narrow - went down", 83, &Ex.labKeyN4, "Unassigned by default. Keeps only the addresses whose value went down.");
}
static void DrawLabPage() {
    DrawGuideButton("labguide");   // the Guide text file: step by step for the whole mod, this chapter and the logs
    if (!labWatchLoaded) LabLoadWatch();
    static LabModule mod; static uint64_t modAt = 0; if (GetTickCount64() - modAt > 3000) { mod = LabModuleInfo(); modAt = GetTickCount64(); }
    { static const char* const oi[] = {"Never", "Every 5 seconds", "Every 10 seconds (default)", "Every 15 seconds", "Every 20 seconds", "Every 25 seconds", "Every 30 seconds"};
      ImGui::SetNextItemWidth(ImGui::GetFontSize() * 15); if (ImGui::Combo("Check that the game's offsets still fit##offevery", &Ex.offEvery, oi, 7)) { Ex.offEvery = std::clamp(Ex.offEvery, 0, 6); offAt = 0; offAllPassed = false; offPassed.clear(); SaveAllSettings(); } }
    ImGui::TextDisabled("The mod reads the game with fixed addresses. After a game update they can move. This checks them and warns you.");
    Tip("What this is: the mod finds fighters, frames and the camera with fixed addresses from memory_address.ini. When the game is updated, those addresses can move and features that read the game may show nothing or wrong numbers.\nThe check reads a few bytes (it never writes). Each test runs until it has passed once in this game run, then it stops; tests that need a fight (menus have no data) keep trying at this speed until you are in one. When everything passed, nothing runs any more.\nA notice pops up once for each new game build, and once per game run if an address does not fit. Voice chat is never affected.\n'Never' switches the check off. 10 seconds is a good balance: it is quick enough to notice a fight starting and costs almost nothing.");
    DrawOffsetChecks(false);
    ImGui::TextWrapped("RESEARCH LAB: find and understand addresses in the running game. It only READS the game's memory, never writes. It does nothing until you tick the box below and press a button, and it never runs in the background. Results can be copied or saved as text files and sent with the diagnostics zip.");
    if (ImGui::Checkbox("Allow the lab to read the game's memory", &Ex.labOn)) { SaveAllSettings(); LabLog(Ex.labOn ? "lab allowed" : "lab switched off"); }
    Tip("Default OFF. Needed for every button in this chapter. Searches run on a low-priority thread and are blocked during online matches unless you tick the box below.");
    if (!Ex.labOn) { ImGui::TextDisabled("Tick the box to use the lab."); return; }
    if (!mod.ok) ImGui::TextColored(ImVec4(1, 0.8f, 0.3f, 1), "Could not read the game's program header."); else ImGui::TextDisabled("Game program at %s, size %s, build stamp %08X. 'T8+0x...' means: this much after the start of the program (stays the same each time the game starts).", LabHex(mod.base).c_str(), LabHex(mod.size).c_str(), mod.stamp);
    if (globals::LabLockedOnline()) {
        ImGui::PushTextWrapPos(ImGui::GetFontSize() * 44.0f);
        ImGui::TextColored(ImVec4(1.0f, 0.82f, 0.25f, 1.0f), "This version only allows the Research Lab offline. In an online match the lab is paused: nothing is read, recorded or written. Online use could cause desyncs and other problems.");
        ImGui::PopTextWrapPos();
        Tip("Fixed in this version: there is no online choice. The lab works in training mode and other offline modes and pauses by itself when an online match is on, then continues offline. Nothing in the menu or the settings file changes this.");
    } else
    { const char* om[] = {"Off during online matches (default)", "Light: watch, record, notes, search the program's data", "Full: everything, as offline"}; ImGui::SetNextItemWidth(ImGui::GetFontSize() * 26);
      if (ImGui::Combo("In online matches the lab is##labonl", &Ex.labOnline, om, 3)) { SaveAllSettings(); LabLog(std::string("online choice: ") + om[Ex.labOnline]); } }
    Tip("Offline everything works. Online: 'Off' pauses the whole lab (nothing is read, nothing recorded). 'Light' lets the watch list, recording, markers, notes and searches of the program's data work, but not the big searches of all game memory. 'Full' allows everything online as well, for research in practice or friendly matches; a big search can cost some speed, so use it between rounds. The lab only ever READS the game, in every setting.");
    { const char* am[] = {"When the game is closed (default: it is off again next start)", "When the fight ends", "After 10 minutes", "Never (stays on until I untick it)"}; ImGui::SetNextItemWidth(ImGui::GetFontSize() * 38);
      if (ImGui::Combo("Switch the lab off by itself##labauto", &Ex.labAuto, am, 4)) { SaveAllSettings(); LabLog(std::string("auto-off choice: ") + am[Ex.labAuto]); } }
    Tip("Keeps the lab from staying on by accident. 'When the game is closed' (default): it is off again every time the game starts. 'When the fight ends': once a fight has been seen, it switches itself off when the fighters' data stops moving for 10 seconds (the result screen or the menu); a recording is stopped first, so the log is saved. 'After 10 minutes': a timer from when you ticked the box. 'Never': it stays on, even after a restart, until you untick it. Searches and watch lists are kept either way.");
    const bool online = MvsOnlineNow() && LabOnlineChoice() == 0;
    if (MvsOnlineNow() && LabOnlineChoice() == 0) { ImGui::TextColored(ImVec4(1, 0.8f, 0.3f, 1), globals::LabLockedOnline() ? "An online match is on: the lab is paused. This version only allows the lab offline." : "An online match is on: the lab is paused (see the choice above)."); return; }    if (ImGui::BeginTabBar("labtabs")) {
        if (ImGui::BeginTabItem("Guide")) { DrawLabGuide(mod, online); ImGui::EndTabItem(); }
        if (ImGui::BeginTabItem("Value search", nullptr, labGoSearch ? ImGuiTabItemFlags_SetSelected : 0)) { labGoSearch = false;
            if (!labGuideNote.empty()) { ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.55f, 0.85f, 1, 1)); ImGui::TextWrapped("From the Guide: %s", labGuideNote.c_str()); ImGui::PopStyleColor(); if (ImGui::SmallButton("Hide the guide steps##labgn")) labGuideNote.clear(); Tip("Hides this blue text only. The search and the found addresses are not affected.");
              ImGui::SameLine(); if (ImGui::SmallButton("End this guide search##labge")) LabEndGuideSearch(); Tip("Stops the search and clears the list of found addresses and this text, so you can start clean. Your Watch list and notes are kept."); }
            int& type = labType; int& scope = labScope; int& first = labFirst; int& nextMode = labNext; char (&v1)[48] = labV1; char (&v2)[48] = labV2; char (&n1)[48] = labN1; char (&n2)[48] = labN2;
            ImGui::TextWrapped("Like a cheat-engine search: find a number (health, a counter), do something in the game, then narrow the list with 'changed', 'unchanged', 'went up' or 'went down' until a few addresses remain. Add those to the Watch list.");
            ImGui::SetNextItemWidth(220); ImGui::Combo("Value type##lab", &type, kLabTypeNames, 6); Tip("Health and damage are often 4-byte whole numbers or floats. If a search finds nothing, try the other type.");
            const char* sc[] = {"The program's data (fast, best first try)", "The whole program image", "All writable game memory (slow, large)", "The fighters' data (P1 and P2, small and fast)"}; ImGui::SetNextItemWidth(360); ImGui::Combo("Where to look##lab", &scope, sc, 4);
            Tip("Fixed addresses (the same every time the game starts) live in the program's data. Things created while playing live in the wider game memory and move around between runs. 'The fighters\' data' searches the block that holds each fighter\'s moves, state, inputs and damage (the newest of the game\'s rollback copies, followed automatically) - best for things like crouching, moving, heat and rage.");
            const char* fm[] = {"A value I know", "Between two values", "I do not know the value (program's data only)"}; ImGui::SetNextItemWidth(320); ImGui::Combo("First search##lab", &first, fm, 3);
            if (first != 2) { ImGui::SetNextItemWidth(120); ImGui::InputText(first == 1 ? "from##v1" : "value##v1", v1, sizeof v1); if (first == 1) { ImGui::SameLine(); ImGui::SetNextItemWidth(120); ImGui::InputText("to##v2", v2, sizeof v2); } }
            const bool busy = labScan.busy.load();
            const bool bigBlocked = MvsOnlineNow() && LabOnlineChoice() == 1 && scope == 2;
            ImGui::BeginDisabled(busy || online || bigBlocked);
            if (ImGui::Button("First search")) { LabVal lo, hi; const bool ok = first == 2 || (LabParseVal(type, v1, lo) && (first == 0 || LabParseVal(type, v2, hi))); if (!ok) { std::lock_guard lk(labScan.m); labScan.status = "Type a number first."; } else if (first == 2 && (scope == 2 || scope == 1)) { std::lock_guard lk(labScan.m); labScan.status = "'I do not know' only works with the program's data or the fighters' data."; } else { labScan.busy = true; labScan.cancel = false; labScan.pct = 0; { std::lock_guard lk(labScan.m); labScan.status = "Searching..."; } LabLog("first scan: type " + std::to_string(type) + " scope " + std::to_string(scope) + " mode " + std::to_string(first)); std::thread(scope == 3 ? LabFirstScanBlock : LabFirstScan, type, scope, first == 2 ? 6 : first == 1 ? 5 : 0, lo, hi).detach(); } }
            ImGui::EndDisabled(); if ((online || bigBlocked) && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) { ImGui::BeginTooltip(); ImGui::TextUnformatted("Not allowed during an online match with the current online choice (top of the lab). 'Light' allows the program's data only."); ImGui::EndTooltip(); }
            ImGui::SameLine(); ImGui::BeginDisabled(!busy); if (ImGui::Button("Stop the search##labscan")) labScan.cancel = true; ImGui::EndDisabled(); Tip("Stops the search that is running now. The list stays as it was.");
            ImGui::SameLine(); ImGui::BeginDisabled(busy); if (ImGui::Button("Clear the found addresses##lab")) { std::lock_guard lk(labScan.m); labScan.addr.clear(); labScan.prev.clear(); LabBigClear(); labScan.have = false; labScan.status = "No search yet."; } ImGui::EndDisabled(); Tip("Empties the list of found addresses so you can start a new search. Your Watch list and notes are kept.");
            const char* nm[] = {"is exactly", "changed", "did not change", "went up", "went down", "is between"}; ImGui::SetNextItemWidth(160); ImGui::Combo("Narrow: the value##lab", &nextMode, nm, 6);
            if (nextMode == 0 || nextMode == 5) { ImGui::SameLine(); ImGui::SetNextItemWidth(100); ImGui::InputText("##n1", n1, sizeof n1); } if (nextMode == 5) { ImGui::SameLine(); ImGui::SetNextItemWidth(100); ImGui::InputText("and##n2", n2, sizeof n2); }
            ImGui::SameLine(); ImGui::BeginDisabled(busy || online || !labScan.have);
            if (ImGui::Button("Narrow the list")) { LabVal lo, hi; bool ok = true; if (nextMode == 0 || nextMode == 5) ok = LabParseVal(labScan.type, n1, lo); if (nextMode == 5) ok = ok && LabParseVal(labScan.type, n2, hi); if (!ok) { std::lock_guard lk(labScan.m); labScan.status = "Type a number first."; } else { labScan.busy = true; labScan.cancel = false; labScan.pct = 0; LabLog("narrow: mode " + std::to_string(nextMode)); std::thread(LabNextScan, nextMode, lo, hi).detach(); } }
            ImGui::EndDisabled();
            Tip("Tip: do the action in the game (take damage, start a round), come back, press 'changed' or 'went down'. Repeat until only a few are left. Use 'did not change' while standing still.");
            if (busy) ImGui::ProgressBar(labScan.pct.load() / 100.0f, ImVec2(-1, 0)); std::string st; size_t cnt; int ty; { std::lock_guard lk(labScan.m); st = labScan.status; cnt = labScan.addr.size(); ty = labScan.type; } ImGui::TextUnformatted(st.c_str());
            if (cnt && ImGui::BeginTable("labres", 5, ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable | ImGuiTableFlags_ScrollX | ImGuiTableFlags_ScrollY | ImGuiTableFlags_Borders, ImVec2(0, ImGui::GetTextLineHeightWithSpacing() * 12))) {
                ImGui::TableSetupScrollFreeze(1, 1); ImGui::TableSetupColumn("Address (from the program start)", ImGuiTableColumnFlags_WidthFixed, 230); ImGui::TableSetupColumn("Real address", ImGuiTableColumnFlags_WidthFixed, 150); ImGui::TableSetupColumn("Before", ImGuiTableColumnFlags_WidthFixed, 150); ImGui::TableSetupColumn("Now", ImGuiTableColumnFlags_WidthFixed, 180); ImGui::TableSetupColumn("My note", ImGuiTableColumnFlags_WidthFixed, 300); ImGui::TableHeadersRow();
                uintptr_t rb1 = 0, rb2 = 0; { uint32_t bk = 0; int fr = 0; LabFreshBlocks(rb1, rb2, bk, fr); }
                std::vector<uint64_t> A, P; { std::lock_guard lk(labScan.m); const size_t n = (std::min)({ cnt, static_cast<size_t>(300), labScan.addr.size(), labScan.prev.size() }); A.assign(labScan.addr.begin(), labScan.addr.begin() + n); P.assign(labScan.prev.begin(), labScan.prev.begin() + n); }
                for (size_t i = 0; i < A.size(); ++i) { ImGui::TableNextRow(); ImGui::PushID(static_cast<int>(i)); const bool isBlk = (A[i] >> 63) != 0; const uintptr_t a = LabAddrNow(A[i], rb1, rb2); const std::string lbl = isBlk ? std::string("P") + (((A[i] >> 56) & 1) ? "2" : "1") + " +" + LabHex(A[i] & 0xFFFFFFFFFFFFull) : LabModText(a, mod); uint8_t cur[8]{}, pv[8]{}; std::memcpy(pv, &P[i], 8); const bool ok = LabRead(a, cur, kLabSz[ty]);
                    ImGui::TableSetColumnIndex(0); ImGui::Selectable(lbl.c_str(), false, ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowOverlap);
                    if (ImGui::BeginPopupContextItem("labrow")) {
                        if (ImGui::MenuItem("Add to the watch list")) { LabWatch w; w.name = "found " + std::to_string(labWatch.size() + 1); w.type = ty; w.spec = isBlk ? std::string(((A[i] >> 56) & 1) ? "P2:" : "P1:") + LabHex(A[i] & 0xFFFFFFFFFFFFull) : (mod.ok && a >= mod.base && a < mod.base + mod.size) ? "T8+" + LabHex(a - mod.base) : "@" + LabHex(a); w.note = isBlk ? "fighter data (follows the newest rollback copy)" : (mod.ok && a >= mod.base && a < mod.base + mod.size) ? "" : "temporary: this place moves when the game restarts"; labWatch.push_back(w); LabSaveWatch(); LabLog("watch added: " + w.spec); }
                        if (ImGui::MenuItem("Copy the address (from the program start)")) LabCopy(lbl); if (ImGui::MenuItem("Copy the real address")) LabCopy(LabHex(a)); ImGui::EndPopup(); }
                    ImGui::TableSetColumnIndex(1); ImGui::TextUnformatted(LabHex(a).c_str()); ImGui::TableSetColumnIndex(2); ImGui::TextUnformatted(LabFmt(ty, pv).c_str()); ImGui::TableSetColumnIndex(3); ImGui::TextUnformatted(ok ? LabFmt(ty, cur).c_str() : "?"); ImGui::TableSetColumnIndex(4); LabNoteBox("##note", lbl); ImGui::PopID(); }
                ImGui::EndTable(); ImGui::TextDisabled("Shows the first 300. Right-click a row to add it to the watch list or copy it. Narrow the list to see fewer.");
            }
            ImGui::EndTabItem();
        }
        if (LwTabItem("Watch list")) {
            ImGui::TextWrapped("Addresses you follow. The value updates live. 'T8+0x...' stays right after a game restart; '@...' addresses are only for this run. A chain such as T8+0x959A320 > 0x10 > 0x68 follows pointers the same way the mod's own reader does.");
            if (ImGui::Button("Add a line")) { LabWatch w; w.name = "new " + std::to_string(labWatch.size() + 1); labWatch.push_back(w); LabSaveWatch(); }
            ImGui::SameLine(); if (ImGui::Button("Save##labw")) { LabSaveWatch(); LabLog("watch list saved"); } Tip("Saved automatically when you add, delete or finish typing; this just does it again.");
            ImGui::SameLine(); if (ImGui::Button("Copy all (text)##labw")) { std::string o; for (auto& w : labWatch) { uintptr_t a = 0; const std::string v = LabWatchValue(w, &a); o += w.name + " | " + w.spec + " | " + kLabTypeNames[w.type] + " | " + v + " | " + w.note + "\n"; } LabCopy(o); }
            if (!labRecord) { if (ImGui::Button("Start recording")) LabToggleRecord(); } else { ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.7f, 0.15f, 0.15f, 1)); if (ImGui::Button("Stop recording")) LabToggleRecord(); ImGui::PopStyleColor(); ImGui::SameLine(); ImGui::TextColored(ImVec4(1, 0.4f, 0.4f, 1), "RECORDING to t8lab_watch.log"); } LwHere(15, labRecord);
            ImGui::SameLine(); { const char* rt[] = {"every frame", "every 33 ms", "every 100 ms", "every 500 ms"}; ImGui::SetNextItemWidth(130); ImGui::Combo("##labrate", &labRate, rt, 4); }
            Tip("Default OFF. While recording, a line is added to t8lab_watch.log with the game's frame counter, both damage counters and every watched value. Press 'Mark' when something happens (a round starts, you get hit) and look for what changed at that moment. Remember to stop it: the file grows.");
            HotkeyRow("Key: start / stop recording", 78, &Ex.labKeyRec, "Unassigned by default. Starts or stops the recording from inside the game.");
            HotkeyRow("Key: add a marker", 79, &Ex.labKeyMark, "Unassigned by default. Writes a marker line (with the frame counter) into the recording.");
            static char mk[64] = ""; ImGui::SetNextItemWidth(220); ImGui::InputTextWithHint("##labmk", "what just happened (optional)", mk, sizeof mk); ImGui::SameLine(); if (ImGui::Button("Mark now")) { LabMark(mk); mk[0] = 0; } Tip("Writes a marker line (with the frame counter) into the recording so you can find the moment later.");
            DrawWriteModeCombo("labwm");
            { if (ImGui::TreeNodeEx("After a game restart: what is remembered##labkeep", ImGuiTreeNodeFlags_None)) {
                const char* kp[] = {"Remember everything, Hold comes back by itself (default)", "Remember the values, but Hold stays off", "Forget values, restore values, Use ticks and Hold"};
                ImGui::SetNextItemWidth(ImGui::GetFontSize() * 30); if (ImGui::Combo("After a game restart##labkp", &Ex.labKeep, kp, 3)) SaveAllSettings();
                Tip("What the Watch list brings back the next time the game starts. Default: the rows, their 'Value to write' / 'Value to restore', the 'Use' ticks AND the Hold ticks all come back, and Hold starts writing again by itself as soon as the Research Lab box is ticked, writing is allowed, the address resolves and the row is not amber. Second choice: everything comes back except Hold (you tick Hold again). Third choice: only the rows come back.");
                ImGui::TextDisabled("Hold only works while the Research Lab box is ticked, so nothing is written before you switch the lab on.");
                ImGui::TextDisabled("Nothing is written just because a list was loaded: a loaded list never has Hold on.");
                ImGui::TreePop(); }
              ImGui::BeginDisabled(!Ex.labOn); if (ImGui::Button("Write all ticked rows (Use)")) LabApplySet(false); ImGui::SameLine(); if (ImGui::Button("Restore all ticked rows (Use)")) LabApplySet(true); ImGui::EndDisabled();
              Tip("Writes (or restores) every row that has Use ticked, once. The same as the two keys below. Rows found on an older game version are skipped.");
              HotkeyRow("Key: write all ticked rows", 87, &Ex.labKeyApply, "Unassigned by default. Writes the 'Value to write' of every row with Use ticked, once, from inside the game.");
              HotkeyRow("Key: restore all ticked rows", 88, &Ex.labKeyUndo, "Unassigned by default. Writes the 'Value to restore' of every row with Use ticked, once.");
              if (ImGui::TreeNodeEx("Action lines on the game screen##lablines", ImGuiTreeNodeFlags_None)) {
                const char* lm[] = {"Always (default)", "Only for a few seconds after a change", "Only the actions that are ON"};
                ImGui::SetNextItemWidth(ImGui::GetFontSize() * 18); if (ImGui::Combo("Show the lines##lablm", &Ex.labLines, lm, 3)) SaveAllSettings();
                Tip("The lines list every row that has a hotkey or a Use tick, like 'Heat: ON   [F5]'. Always: they stay on screen while the Research Lab box is ticked. A few seconds: they appear after a key press or a button and fade after 4 seconds. Only ON: just the actions that are switched on. 'Show it on the game screen' below turns them off completely. The lines are only shown, they cannot be clicked in the game; in this menu use the buttons of each row.");
                DrawOvEditor("lablines", Ex.labBox, OvCfg(88, 30, 90), "", "Show the action lines on the game screen", "Default ON (while the Research Lab box is ticked). Draws a line for every row that has a hotkey or a Use tick.", &labLinesPreview, &Ex.labKeyLines, 89);
                ImGui::TreePop(); }
              if (ImGui::SmallButton("Add the known game values##labknown")) { const int n = LabAddKnown(); labListMsg = n ? "Added " + std::to_string(n) + " known game values (read-only rows)." : "The known game values are already in the table."; }
              Tip("Adds rows the project already knows from game version 3.03.02: the frame counter, facing, opponent side, both characters, both moves, frame advantage and damage. They are only read, nothing is written. 'P1:' / 'P2:' rows show a value while a fight is running. Tick 'Show' on a row to see its value live on the game screen. If the game was updated, check them: some may need new addresses.");
              const int older = LabOlderCount(); if (older > 0) { ImGui::TextColored(ImVec4(0.95f, 0.7f, 0.2f, 1), "%d row%s found on an older game version (amber).", older, older == 1 ? "" : "s"); ImGui::SameLine(); if (ImGui::SmallButton("Update the rows for this game version")) { int l = 0; const int m = LabUpdateOlderRows(&l); labListMsg = std::to_string(m) + " row(s) moved to this game version" + (l ? ", " + std::to_string(l) + " could not be moved by themselves (still amber)." : "."); } Tip("Moves every amber row to this game version by itself where that is safe: fighter offsets stay as they are, and game addresses that moved in this update get their new address. Rows it cannot work out stay amber. Then check the dots.");
              if (!labListMsg.empty()) { ImGui::SameLine(); ImGui::TextDisabled("%s", labListMsg.c_str()); }
              ImGui::SameLine(); if (ImGui::SmallButton("Confirm all for this game version")) { for (auto& w : labWatch) if (LabRowOlder(w)) w.stamp = labBuildNow; LabSaveWatch(); } Tip("Only press this after you looked at the amber rows and they still show the right values."); ImGui::SameLine(); LabDrawDeleteOlder("labdelolder"); }
              ImGui::Checkbox("Tell me once when the game was updated and saved rows need checking##labwn", &Ex.labWatchNote); Tip("Default ON. One notice per game version, and only when some saved rows were found on another version. Never on the game screen's overlay. The row marks stay either way.");
              if (!labListsRead) LabListsRefresh(); static char ln[48] = ""; static int sel = 0; if (sel >= static_cast<int>(labLists.size())) sel = 0;
              if (ImGui::TreeNodeEx("Saved lists##labsl", ImGuiTreeNodeFlags_None)) {
              ImGui::TextDisabled("A list keeps the rows with their values (not Hold). Load one to work with it, for example a Heat list or a Game speed list.");
 ImGui::SetNextItemWidth(180); ImGui::InputTextWithHint("##lln", "list name", ln, sizeof ln); ImGui::SameLine(); if (ImGui::SmallButton("Save the table as a list")) { LabListSave(ln); } Tip("Saves the rows below (with their values to write / restore and Use ticks) as one small file (for example 'Game state' or 'Heat') in the 'lists' folder next to the settings. Rows keep the game version they were found on.");
              ImGui::BeginDisabled(labLists.empty()); ImGui::SetNextItemWidth(220); if (ImGui::BeginCombo("##llsel", labLists.empty() ? "(no saved lists)" : labLists[static_cast<size_t>(sel)].c_str())) { for (size_t k = 0; k < labLists.size(); ++k) if (ImGui::Selectable(labLists[k].c_str(), static_cast<int>(k) == sel)) sel = static_cast<int>(k); ImGui::EndCombo(); }
              ImGui::SameLine(); if (ImGui::SmallButton("Load (replace the table)")) LabListLoad(labLists[static_cast<size_t>(sel)], true); ImGui::SameLine(); if (ImGui::SmallButton("Add to the table")) LabListLoad(labLists[static_cast<size_t>(sel)], false);
              ImGui::SameLine(); if (ImGui::SmallButton("Delete the list file")) LabListDelete(labLists[static_cast<size_t>(sel)]); ImGui::EndDisabled(); ImGui::SameLine(); if (ImGui::SmallButton("Refresh##lls")) LabListsRefresh();
              if (!labListMsg.empty()) ImGui::TextDisabled("%s", labListMsg.c_str()); ImGui::TreePop(); } }
            if (ImGui::BeginTable("labw", 8, ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable | ImGuiTableFlags_ScrollX | ImGuiTableFlags_ScrollY | ImGuiTableFlags_Borders, ImVec2(0, ImGui::GetTextLineHeightWithSpacing() * 12))) {
                ImGui::TableSetupScrollFreeze(1, 1); ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthFixed, 160); ImGui::TableSetupColumn("Address", ImGuiTableColumnFlags_WidthFixed, 260); ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_WidthFixed, 170); ImGui::TableSetupColumn("Value now", ImGuiTableColumnFlags_WidthFixed, 190); ImGui::TableSetupColumn("Note", ImGuiTableColumnFlags_WidthFixed, 260); ImGui::TableSetupColumn("Value to write", ImGuiTableColumnFlags_WidthFixed, 110); ImGui::TableSetupColumn("Value to restore", ImGuiTableColumnFlags_WidthFixed, 110); ImGui::TableSetupColumn("Actions", ImGuiTableColumnFlags_WidthFixed, 440); ImGui::TableHeadersRow();
                int del = -1; for (size_t i = 0; i < labWatch.size(); ++i) { auto& w = labWatch[i]; ImGui::TableNextRow(); ImGui::PushID(static_cast<int>(i)); uintptr_t a0 = 0; const std::string v0 = LabWatchValue(w, &a0); const bool older = LabRowOlder(w); const int st = older ? 2 : (LabIsChain(w.spec) ? (a0 ? 1 : 3) : 0); /* st: 1 resolves, 2 older game version, 3 does not resolve now, 0 this-run address */ char nb[64], sb[160], tb[160]; std::snprintf(nb, sizeof nb, "%s", w.name.c_str()); std::snprintf(sb, sizeof sb, "%s", w.spec.c_str()); std::snprintf(tb, sizeof tb, "%s", w.note.c_str());
                    ImGui::TableSetColumnIndex(0);
                    if (st) { const ImVec2 p = ImGui::GetCursorScreenPos(); const float r = ImGui::GetTextLineHeight() * 0.28f; const ImU32 col = st == 1 ? IM_COL32(90, 210, 120, 255) : st == 2 ? IM_COL32(240, 180, 50, 255) : IM_COL32(150, 150, 150, 255); ImGui::GetWindowDrawList()->AddCircleFilled(ImVec2(p.x + r + 1, p.y + ImGui::GetTextLineHeight() * 0.5f + 2), r, col);
                      if (ImGui::IsMouseHoveringRect(p, ImVec2(p.x + r * 2 + 4, p.y + ImGui::GetTextLineHeight() + 4))) TipShow(st == 1 ? "The address resolves now." : st == 2 ? "Found on an older game version: check it, then press 'OK for this version'. Write and Hold are off until then." : "The address does not resolve right now (not in a match, or the path no longer fits this game)."); ImGui::SetCursorPosX(ImGui::GetCursorPosX() + r * 2 + 6); }
                    ImGui::SetNextItemWidth(-1); if (ImGui::InputText("##n", nb, sizeof nb)) w.name = nb; if (ImGui::IsItemDeactivatedAfterEdit()) LabSaveWatch();
                    ImGui::TableSetColumnIndex(1); ImGui::SetNextItemWidth(-1); if (ImGui::InputText("##s", sb, sizeof sb)) w.spec = sb; if (ImGui::IsItemDeactivatedAfterEdit()) { w.stamp = labBuildNow; LabSaveWatch(); }   // a new address typed in is made for this game build
                    ImGui::TableSetColumnIndex(2); ImGui::SetNextItemWidth(-1); if (ImGui::Combo("##t", &w.type, kLabTypeNames, 6)) LabSaveWatch();
                    ImGui::TableSetColumnIndex(3); const uintptr_t a = a0; const std::string& v = v0; ImGui::TextUnformatted(v.c_str()); if (ImGui::BeginPopupContextItem("labwv")) { if (a && ImGui::MenuItem("Copy the real address")) LabCopy(LabHex(a)); if (ImGui::MenuItem("Copy the value")) LabCopy(v); if (a && ImGui::MenuItem("Find a path to this address (pointer finder)")) { std::snprintf(labPtrTarget, sizeof labPtrTarget, "%s", LabHex(a).c_str()); labGoTab = 1; } if (a && ImGui::MenuItem("Show in the structure view")) { std::snprintf(labStAddr, sizeof labStAddr, "%s", LabHex(a).c_str()); labGoTab = 2; } ImGui::EndPopup(); }
                    if (a && ImGui::IsItemHovered()) { ImGui::BeginTooltip(); ImGui::Text("Real address now: %s", LabHex(a).c_str()); ImGui::EndTooltip(); }
                    ImGui::TableSetColumnIndex(4); ImGui::SetNextItemWidth(-1); if (ImGui::InputText("##o", tb, sizeof tb)) w.note = tb; if (ImGui::IsItemDeactivatedAfterEdit()) { LabSaveWatch(); LabLog("note on " + w.name + " (" + w.spec + "): " + w.note); }
                    ImGui::TableSetColumnIndex(5); std::string& nv = w.newVal; { char eb[48]; std::snprintf(eb, sizeof eb, "%s", nv.c_str()); ImGui::SetNextItemWidth(-1); if (ImGui::InputText("##nv", eb, sizeof eb)) nv = eb; if (ImGui::IsItemDeactivatedAfterEdit()) LabSaveWatch(); Tip("The number to write into this address (a decimal number for Float / Double types). Saved with the row."); }
                    ImGui::TableSetColumnIndex(6); { char ub[48]; std::snprintf(ub, sizeof ub, "%s", w.undoVal.c_str()); ImGui::SetNextItemWidth(-1); if (ImGui::InputText("##uv", ub, sizeof ub)) w.undoVal = ub; if (ImGui::IsItemDeactivatedAfterEdit()) LabSaveWatch(); Tip("Optional. The number 'Restore' writes back (for example the normal game speed). Saved with the row."); }
                    ImGui::TableSetColumnIndex(7); ImGui::BeginDisabled(!a || older);
                    ImGui::BeginDisabled(nv.empty());
                    if (ImGui::SmallButton("Write")) { std::string whyNo; LabVal lv; if (!WriteAllowedNow(&whyNo)) Notify("RESEARCH LAB", whyNo.c_str(), 6.0); else if (!LabParseVal(w.type, nv.c_str(), lv)) Notify("RESEARCH LAB", "Type a number first (it must fit the Type chosen).", 4.0); else if (LabWriteVal(a, w.type, lv)) { LabLog("WRITE " + w.name + " (" + w.spec + ") = " + nv + " at " + LabHex(a)); w.on = true; labLinesUntil = GetTickCount64() + 4000; Notify("RESEARCH LAB", "Written.", 2.0); } else Notify("RESEARCH LAB", "The game did not accept the write (read-only memory or the wrong address).", 5.0); }
                    ImGui::EndDisabled(); Tip("Writes the 'Value to write' into the game now, once. Needs the row to show a real address (in a fight for P1:/P2: rows). Whether it is allowed while you are online is the choice 'Write in online sessions' above the list. A wrong address can crash the game.");
                    ImGui::SameLine(); ImGui::BeginDisabled(w.undoVal.empty());
                    if (ImGui::SmallButton("Restore")) { std::string whyNo, why; if (!WriteAllowedNow(&whyNo)) Notify("RESEARCH LAB", whyNo.c_str(), 6.0); else if (LabWriteRow(w, true, why)) { LabLog("RESTORE " + w.name + " (" + w.spec + ") = " + w.undoVal); w.on = false; w.hold = false; LabSaveWatch(); labLinesUntil = GetTickCount64() + 4000; Notify("RESEARCH LAB", "Restored.", 2.0); } else Notify("RESEARCH LAB", ("Not restored: " + why + ".").c_str(), 4.0); }
                    ImGui::EndDisabled(); Tip("Writes the 'Value to restore' back, once (for example the normal game speed or heat off). Needs that value to be typed.");
                    ImGui::SameLine(); if (ImGui::Checkbox("Hold##hold", &w.hold)) { LabVal hv; if (w.hold && !LabParseVal(w.type, nv.c_str(), hv)) { w.hold = false; Notify("RESEARCH LAB", "Type a number in 'Value to write' first.", 4.0); } else { LabLog(std::string(w.hold ? "HOLD on: " : "hold off: ") + w.name + " = " + nv); LabSaveWatch(); } }
                    Tip("Keeps writing the 'Value to write' into this address (about 30 times a second) so the game cannot change it. It is remembered: what happens after a game restart is the choice 'After a game restart' above the table (default: it comes back by itself once the Research Lab box is ticked). It pauses while the lab is off or while 'Write in online sessions' does not allow writing, and it does nothing on an amber row.");
                    ImGui::EndDisabled();
                    ImGui::SameLine(); if (ImGui::Checkbox("Show##shw", &w.show)) LabSaveWatch(); Tip("Default OFF. Draws this row's value live on the game screen (in the action lines box), like 'Frame counter (P1): 1234'. Needs the Research Lab box ticked and the action lines box on.");
                    ImGui::SameLine(); if (ImGui::Checkbox("Use##use", &w.use)) LabSaveWatch(); Tip("Puts this row in the set that the two keys (and the buttons above the table) write or restore together. Nothing is written just because a row is ticked.");
                    ImGui::SameLine(); if (ImGui::SmallButton((bindingExtra == 200 + static_cast<int>(i) ? std::string("press a key...##rk") : "Key: " + HotkeyName(w.key) + "##rk").c_str())) { bindingExtra = 200 + static_cast<int>(i); bindingMicrophoneKey = false; bindingMenuKey = false; }
                    Tip("This row's own hotkey (unassigned by default). Pressing it in the game writes the 'Value to write' (ON); if a 'Value to restore' is typed, the next press restores it (OFF). A short notice and the action lines on the game screen show the state. Esc cancels, Backspace clears.");
                    if (w.key > 0) { ImGui::SameLine(); if (ImGui::SmallButton("x##rkc")) { w.key = 0; if (bindingExtra == 200 + static_cast<int>(i)) bindingExtra = 0; LabSaveWatch(); } Tip("Removes this row's hotkey."); }
                    ImGui::SameLine(); if (ImGui::SmallButton("Delete")) del = static_cast<int>(i);
                    if (older) { ImGui::SameLine(); if (ImGui::SmallButton("OK for this version")) { w.stamp = labBuildNow; LabSaveWatch(); LabLog("confirmed for this game version: " + w.name); } Tip("You checked that this row still shows the right thing on this game version. Turns Write, Restore and Hold back on."); } ImGui::PopID(); }
                
if (del >= 0) { labWatch.erase(labWatch.begin() + del); LabSaveWatch(); } ImGui::EndTable(); }
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Pointer finder", nullptr, labGoTab == 1 ? ImGuiTabItemFlags_SetSelected : 0)) { labGoTab = labGoTab == 1 ? 0 : labGoTab; DrawPointerFinder(); ImGui::EndTabItem(); }
        if (ImGui::BeginTabItem("Structure view", nullptr, labGoTab == 2 ? ImGuiTabItemFlags_SetSelected : 0)) { labGoTab = labGoTab == 2 ? 0 : labGoTab; DrawStructureView(mod); ImGui::EndTabItem(); }
        if (LwTabItem("Known addresses")) {
            if (!labIniLoaded) LabLoadIni(); if (ImGui::SmallButton("Reload##labini")) LabLoadIni();
            AlDrawBar("alfull", true); DrawReaderStatus(); DrawOffsetChecks(true); ImGui::Separator();
            ImGui::TextWrapped("The addresses the mod's own game reader uses (memory_address.ini), with the notes written next to them and what they point to right now. After a game patch these are the ones that break first.");
            if (!labIniErr.empty()) ImGui::TextColored(ImVec4(1, 0.8f, 0.3f, 1), "%s", labIniErr.c_str()); else ImGui::TextDisabled("%s", labIniPath.c_str());
            ImGui::TextDisabled("Right-click a name in the table: edit its numbers, turn it off, check it again, copy it. Every change keeps a backup first, nothing is lost.");
            if (ImGui::Button("Import a new file from the clipboard##labiniimp")) { const char* c = ImGui::GetClipboardText(); LabIniImportText(c ? c : ""); }
            Tip("Copy the whole text of a newer memory_address.ini (for example from the mod author's next release), then press this. The text is checked first; if it does not look like the real file nothing changes. The old file is saved as a backup. Restart the game afterwards.");
            ImGui::SameLine(); if (ImGui::Button("Import memory_address.new.ini from the same folder##labininew")) { std::string t; std::ifstream nf(std::filesystem::path(labIniPath).parent_path() / "memory_address.new.ini"); if (nf) { t.assign((std::istreambuf_iterator<char>(nf)), std::istreambuf_iterator<char>()); LabIniImportText(t); } else labIniMsg = "No file named memory_address.new.ini was found next to the address file."; }
            Tip("Put a newer file next to the current one and name it memory_address.new.ini, then press this. The old file is kept as a backup.");
            ImGui::SameLine(); if (ImGui::Button("Undo the last change##labiniundo")) LabIniRestore(false); Tip("Puts back the newest backup of the address file.");
            ImGui::SameLine(); if (ImGui::Button("Back to the original file##labinior")) LabIniRestore(true); Tip("Puts back the very first copy of the address file that was saved before you changed anything here.");
            if (!labIniMsg.empty()) ImGui::TextColored(ImVec4(0.6f, 0.9f, 0.6f, 1), "%s", labIniMsg.c_str());
            static uintptr_t playerBase = 0; playerBase = 0; for (auto& r : labIni) if (r.key == "player_data_pointer_offset") playerBase = LabIniChain(r.n);
            if (!labIni.empty() && ImGui::BeginTable("labini", 6, ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable | ImGuiTableFlags_ScrollX | ImGuiTableFlags_ScrollY | ImGuiTableFlags_Borders, ImVec2(0, ImGui::GetTextLineHeightWithSpacing() * 14))) {
                ImGui::TableSetupScrollFreeze(1, 1); ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthFixed, 230); ImGui::TableSetupColumn("Offsets", ImGuiTableColumnFlags_WidthFixed, 220); ImGui::TableSetupColumn("Points to now", ImGuiTableColumnFlags_WidthFixed, 230); ImGui::TableSetupColumn("Value now (4 bytes / float)", ImGuiTableColumnFlags_WidthFixed, 230); ImGui::TableSetupColumn("What the file says", ImGuiTableColumnFlags_WidthFixed, 520); ImGui::TableSetupColumn("My note", ImGuiTableColumnFlags_WidthFixed, 300); ImGui::TableHeadersRow();
                static std::string editSec, editKey; static char editBuf[256]; static bool editOpen = false;
                int idx = 0; for (auto& r : labIni) { ImGui::TableNextRow(); ImGui::PushID(idx++); const bool chain = r.n.size() >= 2 || r.key == "player_data_pointer_offset"; const bool rel = !chain && r.section != "MemoryAddressOffsets" && r.section != "NonPlayerDataAddresses" && playerBase;
                    uintptr_t a = chain ? LabIniChain(r.n) : (rel && !r.n.empty() ? playerBase + static_cast<uintptr_t>(r.n[0]) : 0);
                    ImGui::TableSetColumnIndex(0); ImGui::Selectable(r.key.c_str(), false, ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowOverlap);
                    if (ImGui::BeginPopupContextItem("labinir")) { if (chain && ImGui::MenuItem("Add to the watch list")) { LabWatch w; w.name = r.key; w.spec = "T8+" + [&] { std::string t; for (size_t i = 0; i < r.n.size(); ++i) t += (i ? " > " : "") + LabHex(r.n[i]); return t; }(); w.note = r.comment; labWatch.push_back(w); LabSaveWatch(); } if (a && ImGui::MenuItem("Copy the real address")) LabCopy(LabHex(a));
                        if (ImGui::MenuItem("Copy the name")) LabCopy(r.key); if (ImGui::MenuItem("Copy the whole line")) LabCopy(r.key + " = " + r.text);
                        ImGui::Separator(); if (ImGui::MenuItem("Check this again now")) { offPassed.erase(r.key); offAllPassed = false; offAt = 0; }
                        if (ImGui::MenuItem("Edit the numbers...")) { editSec = r.section; editKey = r.key; std::snprintf(editBuf, sizeof editBuf, "%s", r.text.c_str()); editOpen = true; }
                        if (ImGui::MenuItem("Turn this row off (backup kept)")) { LabIniEditRow(r.section, r.key, std::string(), true); ImGui::EndPopup(); ImGui::PopID(); break; }
                        ImGui::EndPopup(); }
                    ImGui::TableSetColumnIndex(1); ImGui::TextUnformatted(r.text.c_str()); ImGui::TableSetColumnIndex(2); if (a) ImGui::TextUnformatted((LabModText(a, mod) + (rel ? "  (from the player block)" : "")).c_str()); else ImGui::TextDisabled(chain ? "(not readable right now)" : "(a size / plain number)");
                    ImGui::TableSetColumnIndex(3); if (a) { uint8_t b[8]{}; if (LabRead(a, b, 4)) { const LabVal i = LabDecode(0, b), f = LabDecode(2, b); ImGui::Text("%lld / %.3f", i.i, f.d); } else ImGui::TextDisabled("?"); }
                    ImGui::TableSetColumnIndex(4); ImGui::TextUnformatted(r.comment.c_str()); ImGui::TableSetColumnIndex(5); LabNoteBox("##note", "ini:" + r.key); ImGui::PopID(); }
                if (editOpen) { ImGui::OpenPopup("Edit the numbers##labiniedit"); editOpen = false; }
                if (ImGui::BeginPopupModal("Edit the numbers##labiniedit", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
                    ImGui::Text("%s", editKey.c_str()); ImGui::TextWrapped("Hex numbers separated by spaces. The first number is added to the game's start; each next one is followed as a pointer. Example: 0x959a320 0x10 0x68");
                    ImGui::SetNextItemWidth(520); ImGui::InputText("##labiniedtxt", editBuf, sizeof editBuf); std::string clean; const bool ok = LabIniNumbersOk(editBuf, clean);
                    if (!ok) ImGui::TextColored(ImVec4(1, 0.5f, 0.4f, 1), "Not valid: only hex numbers (like 0x10 or 68) separated by spaces.");
                    ImGui::BeginDisabled(!ok); if (ImGui::Button("Save (backup is kept)")) { LabIniEditRow(editSec, editKey, clean, false); ImGui::CloseCurrentPopup(); } ImGui::EndDisabled();
                    ImGui::SameLine(); if (ImGui::Button("Cancel")) ImGui::CloseCurrentPopup(); ImGui::EndPopup(); }
                ImGui::EndTable(); }
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Game program")) {
            ImGui::TextWrapped("The sections of the game's program in memory. 'Writable' ones hold the data the game changes while running; the others hold the code and fixed tables.");
            if (ImGui::BeginTable("labsec", 5, ImGuiTableFlags_RowBg | ImGuiTableFlags_Borders | ImGuiTableFlags_ScrollX)) {
                ImGui::TableSetupColumn("Section"); ImGui::TableSetupColumn("From (T8+)"); ImGui::TableSetupColumn("Size"); ImGui::TableSetupColumn("Flags"); ImGui::TableSetupColumn("What it usually is"); ImGui::TableHeadersRow();
                for (auto& s : mod.sec) { ImGui::TableNextRow(); ImGui::TableSetColumnIndex(0); ImGui::TextUnformatted(s.name.c_str()); ImGui::TableSetColumnIndex(1); ImGui::TextUnformatted(LabHex(s.rva).c_str()); ImGui::TableSetColumnIndex(2); ImGui::Text("%.1f MB", s.size / 1048576.0); ImGui::TableSetColumnIndex(3); ImGui::Text("%08X%s%s", s.flags, (s.flags & 0x80000000u) ? " writable" : "", (s.flags & 0x20000000u) ? " code" : "");
                    ImGui::TableSetColumnIndex(4); ImGui::TextUnformatted(s.name == ".text" ? "the game's code" : s.name == ".data" ? "changing game data (best place to search)" : s.name == ".rdata" ? "fixed tables, text, class information" : s.name == ".pdata" ? "function table" : s.name == ".reloc" ? "relocation information" : ""); }
                ImGui::EndTable(); }
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Pattern & text search")) {
            static char pat[200] = "48 8B 05 ?? ?? ?? ??"; static int scope = 1, rip = -1, mode = 0; static char txt[120] = "";
            ImGui::TextWrapped("Finds a run of bytes in the game (? or ?? means any byte). Use it to find the same code again after a patch. For a text search type the text below.");
            ImGui::SetNextItemWidth(320); ImGui::InputText("Bytes##labpat", pat, sizeof pat); ImGui::SameLine(); ImGui::SetNextItemWidth(160); ImGui::InputTextWithHint("##labtxt", "or a text", txt, sizeof txt);
            const char* sc[] = {"The program's data", "The whole program image", "All writable game memory"}; ImGui::SetNextItemWidth(260); ImGui::Combo("Where##labpat", &scope, sc, 3); ImGui::SameLine(); const char* tm[] = {"plain text", "wide text (UTF-16)"}; ImGui::SetNextItemWidth(160); ImGui::Combo("Text is##labpat", &mode, tm, 2);
            ImGui::SetNextItemWidth(120); ImGui::InputInt("Read an address at byte (-1 = no)##labrip", &rip); Tip("For code such as '48 8B 05 xx xx xx xx' the four bytes after the instruction tell where the game's data lives. Type where those four bytes start (3 for this example) and the table shows the address they point to.");
            const bool busy = labPat.busy.load(); ImGui::BeginDisabled(busy || online || (MvsOnlineNow() && LabOnlineChoice() == 1 && scope == 2));
            if (ImGui::Button("Search##labpat")) { LabPat p; std::string src = txt[0] ? LabTextPattern(txt, mode == 1) : pat; if (!LabParsePat(src, p)) { std::lock_guard lk(labPat.m); labPat.status = "That pattern could not be read. Use pairs of hex digits like 48 8B ?? 05."; } else { labPat.busy = true; labPat.cancel = false; labPat.pct = 0; { std::lock_guard lk(labPat.m); labPat.status = "Searching..."; labPat.hits.clear(); } LabLog("pattern search: " + src); std::thread(LabPatternScan, p, scope, rip, LabRegions(scope, mod)).detach(); } }
            ImGui::EndDisabled(); ImGui::SameLine(); ImGui::BeginDisabled(!busy); if (ImGui::Button("Stop the search##labpat")) labPat.cancel = true; ImGui::EndDisabled();
            if (busy) ImGui::ProgressBar(labPat.pct.load() / 100.0f, ImVec2(-1, 0)); std::vector<uint64_t> H; std::string st; { std::lock_guard lk(labPat.m); H = labPat.hits; st = labPat.status; } ImGui::TextUnformatted(st.c_str());
            if (!H.empty() && ImGui::BeginTable("labph", 3, ImGuiTableFlags_RowBg | ImGuiTableFlags_Borders | ImGuiTableFlags_ScrollY | ImGuiTableFlags_ScrollX, ImVec2(0, ImGui::GetTextLineHeightWithSpacing() * 12))) {
                ImGui::TableSetupScrollFreeze(1, 1); ImGui::TableSetupColumn("Found at", ImGuiTableColumnFlags_WidthFixed, 230); ImGui::TableSetupColumn("Bytes there", ImGuiTableColumnFlags_WidthFixed, 330); ImGui::TableSetupColumn("Points to (if 'read an address' is set)", ImGuiTableColumnFlags_WidthFixed, 280); ImGui::TableHeadersRow();
                for (size_t i = 0; i < H.size() && i < 300; ++i) { ImGui::TableNextRow(); ImGui::PushID(static_cast<int>(i)); const uintptr_t a = static_cast<uintptr_t>(H[i]); uint8_t b[16]{}; const bool ok = LabRead(a, b, 16); char hx[64] = ""; if (ok) for (int k = 0; k < 12; ++k) std::snprintf(hx + k * 3, 4, "%02X ", b[k]);
                    ImGui::TableSetColumnIndex(0); ImGui::Selectable(LabModText(a, mod).c_str(), false, ImGuiSelectableFlags_SpanAllColumns); if (ImGui::BeginPopupContextItem("labphr")) { if (ImGui::MenuItem("Copy the address")) LabCopy(LabModText(a, mod)); ImGui::EndPopup(); }
                    ImGui::TableSetColumnIndex(1); ImGui::TextUnformatted(hx); ImGui::TableSetColumnIndex(2); if (rip >= 0 && rip < 12 && ok) { int32_t d; uint8_t q[8]; if (LabRead(a + rip, q, 4)) { std::memcpy(&d, q, 4); ImGui::TextUnformatted(LabModText(a + rip + 4 + d, mod).c_str()); } } ImGui::PopID(); }
                ImGui::EndTable(); }
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Files & report")) {
            ImGui::TextWrapped("Everything the lab found can be saved as plain text files in your settings folder (the same one as the match list) and included in the diagnostics zip.");
            if (ImGui::Button("Write the full report (t8lab_report.txt)")) { if (!labIniLoaded) LabLoadIni(); LabWriteText("t8lab_report.txt", LabBuildReport(mod)); LabLog("report written"); Notify("RESEARCH LAB", "t8lab_report.txt written.", 3.0); }
            Tip("One text file with the program's sections, your watch list with the current values, the known addresses, and the first 300 results of the last searches. Send it to me with the diagnostics zip.");
            ImGui::SameLine(); if (ImGui::Button("Copy the report")) { if (!labIniLoaded) LabLoadIni(); LabCopy(LabBuildReport(mod)); Notify("RESEARCH LAB", "Report copied.", 2.0); }
            if (ImGui::Button("Scan the game folder (files & folders)") && !labFileBusy.load()) { wchar_t p[MAX_PATH]{}; GetModuleFileNameW(nullptr, p, MAX_PATH); labFileBusy = true; { std::lock_guard lkf(labFrMx); labFileReport = "Scanning..."; } LabLog("folder scan started"); std::thread(LabFolderReport, std::filesystem::path(p).parent_path()).detach(); }
            Tip("Lists the game's folders, file types and biggest files into t8lab_files_report.txt. It only reads file names and sizes. The packed asset files cannot be opened by this tool.");
            std::string frCopy; { std::lock_guard lkf(labFrMx); frCopy = labFileReport; }
            if (!frCopy.empty()) { ImGui::BeginChild("labfr", ImVec2(0, ImGui::GetTextLineHeightWithSpacing() * 14), true, ImGuiWindowFlags_HorizontalScrollbar); ImGui::TextUnformatted(frCopy.c_str()); ImGui::EndChild(); }
            ImGui::TextDisabled("Files: t8lab.log (what you pressed and every note you wrote), t8lab_watch.tsv (your watch list), t8lab_notes.tsv (your notes), t8lab_watch.log (recordings), t8lab_report.txt, t8lab_files_report.txt.");
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
}
static void LabAutoOff() {   // the "switch the lab off by itself" choice
    static uint64_t onSince = 0, chk = 0, lastMove = 0; static int lastFrame = -1; static bool seen = false;
    if (!Ex.labOn) { onSince = 0; lastFrame = -1; seen = false; return; }
    const uint64_t now = GetTickCount64(); if (!onSince) { onSince = now; lastMove = now; } if (now - chk < 500) return; chk = now;
    const char* why = nullptr;
    if (Ex.labAuto == 2 && now - onSince > 600000) why = "10 minutes are up";
    else if (Ex.labAuto == 1) { uintptr_t b1 = 0, b2 = 0; uint32_t bk = 0; int fr = 0; const bool ok = LabFreshBlocks(b1, b2, bk, fr);
        if (ok && fr != lastFrame) { lastFrame = fr; lastMove = now; seen = true; } else if (!ok && !seen) lastMove = now;
        if (seen && now - lastMove > 10000) why = "the fight ended"; }
    if (!why) return;
    if (labRecord) LabToggleRecord();
    Ex.labOn = false; SaveAllSettings(); LabLog(std::string("lab switched off by itself: ") + why); Notify("RESEARCH LAB", "Switched off (the fight ended or the timer ran out). Tick it again to continue.", 4);
}

static void LabFrame() {
    if (!labWatchLoaded) LabLoadWatch();   // at the start (not when the page is first opened), so remembered Hold and the row keys work at once
    { static uint64_t sig = 0; static bool init = false; uint64_t h = 1469598103934665603ull; for (const auto& w : labWatch) h = (h ^ static_cast<uint64_t>(w.key + 1)) * 1099511628211ull; if (!init) { init = true; sig = h; } else if (h != sig) { sig = h; LabSaveWatch(); } }   // a key assigned or cleared by the key system is saved with the rows
    LabRecordFrame(); LabAutoOff(); OffsetTick(); LabHoldTick(); LabLinesFrame();
}
