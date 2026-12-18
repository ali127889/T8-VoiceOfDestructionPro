#pragma once
// Per-player listening settings (Pro): how ONE player sounds to YOU. Local only, session only, off by default.
// The audio thread pays nothing unless at least one player has custom settings switched on (single atomic read).
#include <atomic>
#include <cstdint>
#include <map>
#include <mutex>
#include "VoiceFx.h"

namespace VoiceChat {
struct PeerFxSettings {
    bool on = false;
    int pitch = 0, eqLow = 0, eqMid = 0, eqHigh = 0, noise = 0, preset = 0, effect = 0, mix = 100;
    fx::Params ToParams() const {
        fx::Params p;
        p.pitch = pitch; p.eqLow = eqLow; p.eqMid = eqMid; p.eqHigh = eqHigh; p.noise = noise; p.effect = effect; p.mix = mix;
        return p;
    }
};
class PeerFxStore {
    std::mutex mutex;
    std::map<uint64_t, PeerFxSettings> settings;
    std::atomic<int> activeCount{0};
    void Recount() { int n = 0; for (const auto& [id, s] : settings) if (s.on) ++n; activeCount = n; }
public:
    bool Any() const { return activeCount.load(std::memory_order_relaxed) != 0; }
    PeerFxSettings Get(uint64_t id) {
        std::lock_guard lock(mutex);
        const auto found = settings.find(id);
        return found == settings.end() ? PeerFxSettings{} : found->second;
    }
    void Set(uint64_t id, const PeerFxSettings& value) {
        if (!id) return;
        std::lock_guard lock(mutex);
        settings[id] = value; Recount();
    }
    void Clear(uint64_t id) { std::lock_guard lock(mutex); settings.erase(id); Recount(); }
    void ClearAll() { std::lock_guard lock(mutex); settings.clear(); Recount(); }
};
inline PeerFxStore peerFx;
}
