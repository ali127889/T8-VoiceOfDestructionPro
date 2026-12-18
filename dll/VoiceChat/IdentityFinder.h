#pragma once
// Finds the "online player identity" list in the RUNNING game, so it keeps working after a game update (no fixed address needed).
// What is known about those objects (from PlayerIdentityReader): a C++ object with a vtable at +0 and std::string ids at +0x60, +0x80, +0xA0, +0xC0;
// one of the ids is the player's Steam id as 17 digits. All of them sit in a std::vector of pointers that a game global points to.
// The search: (1) find the local Steam id as text in memory, (2) find std::strings that point at that text, (3) the object around such a string has a vtable
// inside the game image, (4) find the global that points to a vector holding that object. Everything is READ-ONLY, in a low-priority background thread.
#include "PlayerIdentityReader.h"
#include <Windows.h>
#include <algorithm>
#include <atomic>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace VoiceChat {
struct IdentityFound { bool ok = false; IdentityLayout layout; std::string note; };

class IdentityFinder {
    struct Region { uintptr_t a; size_t n; };
    std::thread worker;
    std::atomic<bool> busy{false}, done{false}, cancel{false}, paused{false};
    std::mutex mx;
    IdentityFound result;
    std::atomic<int> pct{0};

    static bool Rd(uintptr_t a, void* o, size_t n) {
        SIZE_T c = 0; return a >= 0x10000 && ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<void*>(a), o, n, &c) && c == n;
    }
    static std::vector<Region> Regions(bool privateOnly) {   // committed, writable memory (the game's heap and data)
        std::vector<Region> r; uintptr_t a = 0x10000; MEMORY_BASIC_INFORMATION mi{};
        while (a < 0x00007FFFFFFE0000ULL && VirtualQuery(reinterpret_cast<void*>(a), &mi, sizeof mi)) {
            const uintptr_t b = reinterpret_cast<uintptr_t>(mi.BaseAddress);
            const bool rw = (mi.Protect & (PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READWRITE)) && !(mi.Protect & (PAGE_GUARD | PAGE_NOACCESS));
            if (mi.State == MEM_COMMIT && rw && (!privateOnly || mi.Type == MEM_PRIVATE) && mi.RegionSize >= 64) r.push_back({b, mi.RegionSize});
            const uintptr_t next = b + mi.RegionSize; if (next <= a) break; a = next;
        }
        return r;
    }
    // Calls visit(address, buffer, size) for every chunk of every region; a small overlap keeps matches that cross a chunk border.
    template<class F> bool Walk(const std::vector<Region>& regs, size_t overlap, int from, int to, F visit) {
        constexpr size_t kChunk = 1 << 20; std::vector<unsigned char> buf(kChunk + overlap); uint64_t total = 0, done_ = 0;
        for (const auto& r : regs) total += r.n; if (!total) total = 1; int chunks = 0;
        for (const auto& r : regs) {
            for (size_t off = 0; off < r.n; off += kChunk) {
                if (cancel.load()) return false;
                while (paused.load() && !cancel.load()) Sleep(50);   // a match is running: wait, the search goes on afterwards
                const size_t n = (std::min)(kChunk + overlap, r.n - off);
                if (Rd(r.a + off, buf.data(), n)) visit(r.a + off, buf.data(), n, (std::min)(kChunk, r.n - off));
                done_ += (std::min)(kChunk, r.n - off); pct = from + static_cast<int>((to - from) * done_ / total);
                if ((++chunks & 1) == 0) Sleep(2);   // gentle: a fight must not feel this
            }
        }
        return true;
    }
    void Finish(bool ok, IdentityLayout l, std::string note) { { std::lock_guard lk(mx); result.ok = ok; result.layout = l; result.note = std::move(note); } busy = false; done = true; pct = 100; }

    void Search(uintptr_t base, uint64_t steamId) {
        SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_IDLE);
        const std::string text = std::to_string(steamId);
        if (text.size() != 17) { Finish(false, {}, "the local Steam id is not 17 digits"); return; }
        // the game image: size and the read-only / writable parts
        uint32_t imageSize = 0; uintptr_t rdataLo = 0, rdataHi = 0, dataLo = 0, dataHi = 0, textHi = 0;
        {
            unsigned char h[1024]{}; if (!Rd(base, h, sizeof h)) { Finish(false, {}, "cannot read the game image"); return; }
            uint32_t pe = 0; std::memcpy(&pe, h + 0x3C, 4); if (pe + 0x108 > sizeof h) { Finish(false, {}, "unexpected game image"); return; }
            uint16_t ns = 0, opt = 0; std::memcpy(&ns, h + pe + 6, 2); std::memcpy(&opt, h + pe + 20, 2); std::memcpy(&imageSize, h + pe + 24 + 56, 4);
            const uint32_t st = pe + 24 + opt;
            for (uint16_t i = 0; i < ns && i < 40; ++i) {
                unsigned char s[40]{}; if (!Rd(base + st + i * 40, s, 40)) break; uint32_t vs = 0, va = 0, fl = 0; std::memcpy(&vs, s + 8, 4); std::memcpy(&va, s + 12, 4); std::memcpy(&fl, s + 36, 4);
                const std::string nm(reinterpret_cast<char*>(s), strnlen(reinterpret_cast<char*>(s), 8));
                if (nm == ".rdata") { rdataLo = base + va; rdataHi = base + va + vs; }
                else if (nm == ".data") { dataLo = base + va; dataHi = base + va + vs; }
                else if (nm == ".text") textHi = base + va + vs;
            }
        }
        if (!rdataHi || !dataHi || !textHi) { Finish(false, {}, "could not read the game's sections"); return; }
        // 1) the text of the local Steam id
        std::vector<uintptr_t> texts;
        if (!Walk(Regions(true), 32, 0, 35, [&](uintptr_t a, const unsigned char* b, size_t n, size_t own) {
                for (size_t i = 0; i < own && i + 17 <= n && texts.size() < 4000; ++i) if (b[i] == static_cast<unsigned char>(text[0]) && std::memcmp(b + i, text.data(), 17) == 0) texts.push_back(a + i); }))
            { Finish(false, {}, "cancelled"); return; }
        if (texts.empty()) { Finish(false, {}, "your Steam id was not found as text in the game's memory (not in an online match yet?)"); return; }
        // 2) std::strings (MSVC layout: pointer, size at +0x10, capacity at +0x18) that point at one of those texts
        const std::unordered_set<uintptr_t> textSet(texts.begin(), texts.end()); std::vector<uintptr_t> strs;
        if (!Walk(Regions(true), 32, 35, 70, [&](uintptr_t a, const unsigned char* b, size_t n, size_t own) {
                const size_t start = static_cast<size_t>((8 - (a & 7)) & 7);
                for (size_t i = start; i < own && i + 8 <= n && strs.size() < 3000; i += 8) {
                    uintptr_t v; std::memcpy(&v, b + i, 8); if (!textSet.count(v)) continue;
                    unsigned char t[32]; if (!Rd(a + i, t, 32)) continue; uint64_t len, cap; std::memcpy(&len, t + 16, 8); std::memcpy(&cap, t + 24, 8);
                    if (len == 17 && cap >= 17 && cap < 4096) strs.push_back(a + i); } }))
            { Finish(false, {}, "cancelled"); return; }
        if (strs.empty()) { Finish(false, {}, "no text strings point at your Steam id"); return; }
        // 3) the object around such a string: a vtable inside the game's read-only data at +0
        std::unordered_map<uintptr_t, std::vector<uintptr_t>> byVtable;
        for (const auto s : strs) for (int k = 0; k < 4; ++k) {
            const uintptr_t obj = s - 0x60 - 0x20 * k; uintptr_t vt = 0; if (!Rd(obj, &vt, 8)) continue;
            if (vt >= rdataLo && vt < rdataHi && !(obj >= base && obj < base + imageSize)) byVtable[vt].push_back(obj);
        }
        if (byVtable.empty()) { Finish(false, {}, "found your Steam id in strings, but no object with a game vtable around them"); return; }
        for (auto& kv : byVtable) { uintptr_t first = 0; if (Rd(kv.first, &first, 8) && first > base && first < textHi) { /* a real vtable: its first slot is code */ } else kv.second.clear(); }
        // 4) a game global pointing at a std::vector of pointers that holds one of those objects
        std::unordered_set<uintptr_t> objs; std::unordered_map<uintptr_t, uintptr_t> objVt;
        for (const auto& kv : byVtable) for (const auto o : kv.second) { objs.insert(o); objVt[o] = kv.first; }
        if (objs.empty()) { Finish(false, {}, "the vtable found does not start with code"); return; }
        std::vector<unsigned char> dataImg(dataHi - dataLo); if (!Rd(dataLo, dataImg.data(), dataImg.size())) { Finish(false, {}, "cannot read the game's data section"); return; }
        for (size_t i = 0; i + 8 <= dataImg.size(); i += 8) {
            if (cancel.load()) { Finish(false, {}, "cancelled"); return; }
            if ((i & 0xFFFF) == 0) { pct = 70 + static_cast<int>(28 * i / dataImg.size()); Sleep(1); }
            uintptr_t x; std::memcpy(&x, dataImg.data() + i, 8); if (x < 0x10000 || x > 0x00007FFFFFFEFFFFULL || (x & 7) || (x >= base && x < base + imageSize)) continue;
            uintptr_t hdr[3]; if (!Rd(x, hdr, sizeof hdr)) continue; if (hdr[0] < 0x10000 || hdr[1] < hdr[0] || hdr[2] < hdr[1] || (hdr[1] - hdr[0]) % 8 || (hdr[1] - hdr[0]) / 8 == 0 || (hdr[1] - hdr[0]) / 8 > 16) continue;
            uintptr_t el[16]{}; const size_t cnt = (hdr[1] - hdr[0]) / 8; if (!Rd(hdr[0], el, cnt * 8)) continue;
            for (size_t e = 0; e < cnt; ++e) if (objs.count(el[e])) {
                IdentityLayout l; const uintptr_t vt = objVt[el[e]]; uintptr_t slot0 = 0; if (!Rd(vt, &slot0, 8)) continue;
                l.rootRva = dataLo - base + i; l.vtableRva = vt - base; l.destructorRva = slot0 - base;
                // proof: the real reader accepts this layout and sees at least one player
                const auto snap = PlayerIdentityReader(base, l).Read();
                if (snap.status == IdentityReadStatus::Ok && !snap.players.empty()) { Finish(true, l, "found and confirmed by the identity reader (" + std::to_string(snap.players.size()) + " player(s))"); return; }
            }
        }
        Finish(false, {}, "found the objects but no game global that points to a list holding them");
    }
public:
    ~IdentityFinder() { cancel = true; if (worker.joinable()) worker.join(); }
    bool Busy() const { return busy.load(); }
    void Pause(bool p) { paused = p; }   // the search waits (no memory reads at all) while paused
    int Percent() const { return pct.load(); }
    bool Start(uintptr_t base, uint64_t steamId) {   // false if a search is already running
        if (busy.exchange(true)) return false;
        if (worker.joinable()) worker.join();
        cancel = false; done = false; pct = 0;
        worker = std::thread([this, base, steamId] { try { Search(base, steamId); } catch (...) { Finish(false, {}, "stopped by an error"); } });
        return true;
    }
    bool Take(IdentityFound& out) { if (!done.exchange(false)) return false; std::lock_guard lk(mx); out = result; return true; }
};
}
