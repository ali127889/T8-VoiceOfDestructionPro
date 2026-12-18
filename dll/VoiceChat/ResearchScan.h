#pragma once
// TEST-build research tool. Off by default. It never feeds the UI or the network code.
//
// Purpose: find out whether the opponent's Steam ID is already somewhere in the game's memory while the blue
// "Opponent found!" screen is up (before the match is accepted). While that screen is up it scans the game's
// private heap (at low priority, on its own thread) for Steam-ID-shaped values and remembers them. Nothing about
// them is written to the log before the match is accepted except COUNTS. Once the match is accepted and the real
// opponent ID is known, it checks whether that ID was seen earlier and logs where (address, region, nearby bytes)
// so the location can be understood. Pre-accept data is never displayed and never used for voice.
#include <Windows.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>
#include "VoicePresentation.h" // researchScanEnabled

namespace VoiceChat {

class ResearchScan {
    struct Hit { uintptr_t addr = 0; int kind = 0; uintptr_t base = 0; size_t size = 0; int pass = 0; uint64_t tick = 0; std::array<uint8_t, 96> ctx{}; size_t ctxLen = 0; };
    std::mutex m;
    std::unordered_map<uint64_t, std::vector<Hit>> hits;      // ID -> first few places it was seen
    std::vector<std::string> pending;                         // log lines produced by the scanner thread
    std::vector<Hit> postHits;                                // places the real opponent ID lives after accept
    std::thread worker;
    std::atomic<bool> stop{false}, want{false};
    std::atomic<uint64_t> postTarget{0}, localId{0};
    std::atomic<int> passCount{0};
    std::atomic<uint64_t> earlyId{0}, earlyAt{0}, earlyDeadline{0};
    std::atomic<bool> earlyWindow{false};
    std::vector<uint8_t> scanBuf;                              // scanner thread only
    bool active = false, resolved = false, haveClosed = false, gaveUp = false;
    uint64_t closedAt = 0;
    uint64_t windowStart = 0;
    uint64_t scannedBytes = 0, regionsDone = 0;
    std::unordered_map<uint64_t, int> looseIds;               // any Steam-ID-shaped value in a 64 KB block that is NOT the record layout
    std::unordered_map<uint64_t, int> passIds;                // distinct structure-matching IDs in the current pass (scanner thread only)

    static const char* KindName(int k) { return k == 0 ? "binary64" : k == 1 ? "ascii" : k == 2 ? "utf16" : k == 3 ? "record" : "loose64" ; }
    static std::string Hex(const std::array<uint8_t, 96>& c, size_t n) {
        std::string out; char b[4];
        for (size_t i = 0; i < n; ++i) { snprintf(b, sizeof(b), "%02x", c[i]); out += b; }
        return out;
    }
    static std::string Printable(const std::array<uint8_t, 96>& c, size_t n) {
        std::string out;
        for (size_t i = 0; i < n; ++i) out += (c[i] >= 32 && c[i] < 127) ? static_cast<char>(c[i]) : '.';
        return out;
    }
    static bool ValidId(uint64_t v) { return (v >> 32) == 0x01100001ull && static_cast<uint32_t>(v) != 0; }

    void Record(uint64_t id, uintptr_t addr, int kind, uintptr_t base, size_t size, const uint8_t* buf, size_t index, size_t read, int pass, uint64_t target) {
        if (id == localId.load()) return;
        if (target && id != target) return;
        Hit h; h.addr = addr; h.kind = kind; h.base = base; h.size = size; h.pass = pass; h.tick = GetTickCount64();
        const size_t from = index > 32 ? index - 32 : 0;
        h.ctxLen = std::min<size_t>(96, read - from);
        memcpy(h.ctx.data(), buf + from, h.ctxLen);
        std::lock_guard lock(m);
        if (target) { if (postHits.size() < 8 || (size == 0x10000 && postHits.size() < 40)) postHits.push_back(h); return; }
        if (hits.size() >= 20000 && !hits.count(id)) return;
        auto& v = hits[id];
        if (v.size() < 3) v.push_back(h);
    }

    void ScanRegion(uintptr_t base, size_t size, int pass, uint64_t target) {
        constexpr size_t kChunk = 1 << 20, kTail = 64;
        if (scanBuf.size() < kChunk + kTail) scanBuf.resize(kChunk + kTail);   // one buffer for the whole life of the thread (a new 1 MB buffer for each of ~15,000 regions cost about 15 GB of memory clearing per pass and made the game hitch)
        std::vector<uint8_t>& buf = scanBuf;
        for (size_t off = 0; off < size && !stop.load(); off += kChunk) {
            const size_t want_ = std::min(kChunk + kTail, size - off);
            SIZE_T read = 0;
            if (!ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(base + off), buf.data(), want_, &read) || read < 8) continue;
            const size_t limit = std::min<size_t>(kChunk, read);
            scannedBytes += limit;
            const uint8_t* p = buf.data();
            if (target == 0) {   // fast structural mode: ID, 0, x, 7, 4|16, "XX"  (the matchmaking record seen in the research logs)
                for (size_t i = 0; i + 27 <= read && i < limit; i += 8) {
                    uint64_t v; memcpy(&v, p + i, 8);
                    if (!ValidId(v)) continue;
                    uint32_t z, seven, four; memcpy(&z, p + i + 8, 4); memcpy(&seven, p + i + 16, 4); memcpy(&four, p + i + 20, 4);
                    if (v == localId.load()) continue;
                    const bool strict = z == 0 && seven == 7 && (four == 4 || four == 16) &&
                        p[i + 24] >= 'A' && p[i + 24] <= 'Z' && p[i + 25] >= 'A' && p[i + 25] <= 'Z' && p[i + 26] == 0;
                    if (strict) passIds[v]++; else looseIds[v]++;
                    Record(v, base + off + i, strict ? 3 : 4, base, size, p, i, read, pass, target);
                }
                continue;
            }
            for (size_t i = 0; i + 8 <= read && i < limit; i += 8) {      // binary 64-bit value
                uint64_t v; memcpy(&v, p + i, 8);
                if (ValidId(v)) Record(v, base + off + i, 0, base, size, p, i, read, pass, target);
            }
            for (size_t i = 0; i < limit; ++i) {                          // "7656119xxxxxxxxxx" as ASCII
                if (p[i] != '7' || i + 17 > read || memcmp(p + i, "7656119", 7) != 0) continue;
                uint64_t v = 0; bool ok = true;
                for (int k = 0; k < 17; ++k) { const uint8_t c = p[i + k]; if (c < '0' || c > '9') { ok = false; break; } v = v * 10 + (c - '0'); }
                if (ok && ValidId(v)) Record(v, base + off + i, 1, base, size, p, i, read, pass, target);
            }
            for (size_t i = 0; i < limit; i += 2) {                       // same as UTF-16
                if (p[i] != '7' || p[i + 1] != 0 || i + 34 > read) continue;
                uint64_t v = 0; bool ok = true;
                for (int k = 0; k < 17; ++k) { const uint8_t c = p[i + 2 * k], hi = p[i + 2 * k + 1]; if (hi != 0 || c < '0' || c > '9') { ok = false; break; } v = v * 10 + (c - '0'); }
                if (ok && ValidId(v)) Record(v, base + off + i, 2, base, size, p, i, read, pass, target);
            }
            if (((off / kChunk) & 31) == 31) Sleep(1);                      // yield every 32 MB so the game is never starved
        }
    }

    // One walk over the private, writable heap. Own thread, below-normal priority, yields regularly.
    void Pass(int pass, uint64_t target) {
        SYSTEM_INFO si; GetSystemInfo(&si);
        uintptr_t addr = reinterpret_cast<uintptr_t>(si.lpMinimumApplicationAddress);
        const uintptr_t end = reinterpret_cast<uintptr_t>(si.lpMaximumApplicationAddress);
        const uint64_t t0 = GetTickCount64();
        scannedBytes = 0; passIds.clear(); looseIds.clear();
        regionsDone = 0;
        while (addr < end && !stop.load() && (target || want.load())) {
            MEMORY_BASIC_INFORMATION mbi{};
            if (!VirtualQuery(reinterpret_cast<void*>(addr), &mbi, sizeof(mbi))) break;
            const uintptr_t base = reinterpret_cast<uintptr_t>(mbi.BaseAddress);
            if (mbi.State == MEM_COMMIT && mbi.Type == MEM_PRIVATE && mbi.Protect == PAGE_READWRITE && mbi.RegionSize >= 4096 &&
                (target || mbi.RegionSize == 0x10000)) {   // pre-accept passes only look at isolated 64 KB blocks (every logged match had one copy of the record in such a block)
                ScanRegion(base, mbi.RegionSize, pass, target);
                ++regionsDone; if (!target && (regionsDone & 63) == 0) Sleep(1);
            }
            addr = base + mbi.RegionSize;
        }
        if (!target) {
            size_t ids; { std::lock_guard lock(m); ids = hits.size(); }
            char line[200];
            snprintf(line, sizeof(line), "research pass=%d regions=%llu scanned=%llu MB candidate-ids=%zu structure-ids-this-pass=%zu other-ids-in-64k=%zu took=%llu ms", pass,
                static_cast<unsigned long long>(regionsDone), static_cast<unsigned long long>(scannedBytes >> 20), ids, passIds.size(), looseIds.size(), static_cast<unsigned long long>(GetTickCount64() - t0));
            std::lock_guard lock(m); pending.push_back(line);
            const auto now = GetTickCount64();
            if (passIds.size() == 1) { earlyId = passIds.begin()->first; earlyAt = now; }
            else if (passIds.size() > 1) earlyId = 0;   // ambiguous: never guess
        }
    }

    void Run() {
        SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
        uint64_t lastEnd = 0;
        while (!stop.load()) {
            if (const auto target = postTarget.exchange(0)) { Pass(-1, target); std::lock_guard lock(m); pending.push_back("research post-pass finished"); }
            else if (want.load() && GetTickCount64() - lastEnd >= 1000 && passCount.load() < 2000) {
                Pass(passCount.fetch_add(1) + 1, 0);
                lastEnd = GetTickCount64();
            } else Sleep(100);
        }
    }

public:
    ~ResearchScan() { Stop(); }
    // The single opponent Steam ID that the game's matchmaking record shows while "Opponent found!" is up (0 if unknown).
    uint64_t EarlyCandidate() const {
        const auto id = earlyId.load(); const auto now = GetTickCount64();
        if (!id || now - earlyAt.load() > 9000) return 0;
        return (earlyWindow.load() || now < earlyDeadline.load()) ? id : 0;
    }
    void Stop() {
        stop = true; want = false;
        if (worker.joinable()) worker.join();
        stop = false;
    }

    // Call regularly from the diagnostics thread.
    //   windowOpen: the game currently shows the not-yet-accepted opponent placeholder
    //   remoteId  : the verified opponent Steam ID once the match was accepted (0 before)
    template<class Log> void Tick(bool windowOpen, uint64_t local, uint64_t remoteId, Log log) {
        if (!researchScanEnabled.load()) { earlyId = 0; earlyWindow = false; if (worker.joinable()) { Stop(); active = false; } return; }
        if (!worker.joinable()) worker = std::thread([this] { Run(); });
        localId = local;
        {   // deliver lines produced by the scanner thread
            std::vector<std::string> lines; { std::lock_guard lock(m); lines.swap(pending); }
            for (const auto& l : lines) log("%s", l.c_str());
        }
        FlushPost(log);
        if (remoteId == 0) {
            resolved = false;
            if (!windowOpen) gaveUp = false;
            if (windowOpen && active && !gaveUp && GetTickCount64() - windowStart > 30000) {   // the real "Opponent found!" screen is short; a practice or offline fight has an empty second player all the time, and must not be scanned forever
                want = false; gaveUp = true;
                log("research window: still no opponent after 30 s (practice or an offline fight), the scan was stopped until the next window");
            }
            if (windowOpen && !active && !gaveUp) {
                { std::lock_guard lock(m); hits.clear(); postHits.clear(); }
                earlyId = 0; earlyWindow = true; passCount = 0; windowStart = GetTickCount64(); active = true; want = true; haveClosed = false;
                log("research window opened (pre-accept scan running; only counts are logged until the match is accepted)");
            } else if (!windowOpen && active) {
                want = false; active = false; haveClosed = true; closedAt = GetTickCount64(); earlyWindow = false; earlyDeadline = closedAt + 6000;
                size_t ids; { std::lock_guard lock(m); ids = hits.size(); }
                log("research window closed without a verified opponent: passes=%d candidate-ids=%zu", passCount.load(), ids);
            }
            return;
        }
        earlyId = 0; earlyWindow = false; earlyDeadline = 0;   // verified: the normal handshake takes over
        if (resolved) return;
        resolved = true; want = false;
        const uint64_t now = GetTickCount64();
        std::lock_guard lock(m);
        const auto it = hits.find(remoteId);
        const bool haveWindow = active || (haveClosed && now - closedAt < 30000); // the placeholder vanishes just before the opponent appears
        if (!haveWindow) log("research-result: no pre-accept window was observed (nothing to compare)");
        else if (it == hits.end())
            log("research-result opponent-id-before-accept=NO passes=%d candidate-ids=%zu window=%llu ms", passCount.load(), hits.size(),
                static_cast<unsigned long long>(now - windowStart));
        else {
            log("research-result opponent-id-before-accept=YES id=%llu places=%zu passes=%d window=%llu ms", static_cast<unsigned long long>(remoteId),
                it->second.size(), passCount.load(), static_cast<unsigned long long>(now - windowStart));
            for (const auto& h : it->second)
                log("research-hit kind=%s addr=%llx region=%llx+%llx offset=%llx pass=%d seen=%llu ms before accept ctx-hex=%s ctx-text=%s",
                    KindName(h.kind), static_cast<unsigned long long>(h.addr), static_cast<unsigned long long>(h.base),
                    static_cast<unsigned long long>(h.size), static_cast<unsigned long long>(h.addr - h.base), h.pass,
                    static_cast<unsigned long long>(now - h.tick), Hex(h.ctx, h.ctxLen).c_str(), Printable(h.ctx, h.ctxLen).c_str());
        }
        active = false; haveClosed = false;
        if (voiceDebugLog.load()) postTarget = remoteId;   // where does the ID live now that the match is accepted? A whole-heap scan: only while the voice debug log is on (it only writes to that log)
    }
    template<class Log> void FlushPost(Log log) {
        std::vector<Hit> list; { std::lock_guard lock(m); list.swap(postHits); }
        const auto now = GetTickCount64();
        for (const auto& h : list)
            log("research-post kind=%s addr=%llx region=%llx+%llx offset=%llx ctx-hex=%s ctx-text=%s", KindName(h.kind),
                static_cast<unsigned long long>(h.addr), static_cast<unsigned long long>(h.base), static_cast<unsigned long long>(h.size),
                static_cast<unsigned long long>(h.addr - h.base), Hex(h.ctx, h.ctxLen).c_str(), Printable(h.ctx, h.ctxLen).c_str());
        (void)now;
    }
};
}
