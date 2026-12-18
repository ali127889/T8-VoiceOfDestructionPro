#pragma once
#include "../namespaces.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>
#include <atomic>
#include <mutex>
#include <unordered_set>

namespace VoiceChat {
using VoiceBlock = std::array<int16_t, 320>;
// Lobby distance options (overlay settings; they only change how loud players in range are for ME, nothing is sent differently).
inline std::atomic<int> loungeFadeInner{25};      // percent of the distance inside which a voice is still at full volume (default 25 = the original behaviour)
inline std::atomic<int> loungeEdgeVol{0};         // percent: the lowest volume at the far edge instead of silence (default 0 = the original behaviour)
inline std::atomic<bool> loungeFriendsAudible{false};   // friends are always in range
inline std::mutex loungeFriendMutex; inline std::unordered_set<uint64_t> loungeFriendIds;
inline bool LoungeIsFriendAudible(uint64_t id) { if (!loungeFriendsAudible.load()) return false; std::lock_guard lock(loungeFriendMutex); return loungeFriendIds.count(id) != 0; }
inline float ProximityGain(double distance, double radius, double inner = .25) {
    if (!std::isfinite(distance) || !std::isfinite(radius) || distance < 0 || radius <= 0 || distance >= radius) return 0;
    if (inner < .05) inner = .05; else if (inner > .9) inner = .9;
    if (distance <= radius * inner) return 1;
    const double t = (distance - radius * inner) / (radius * (1 - inner));
    return static_cast<float>(1 - t * t * (3 - 2 * t));
}
inline bool NewSequence(uint32_t value, uint32_t previous) {
    return value != previous && uint32_t(value - previous) < 0x80000000u;
}
// Duplicate/replay window, allowing bounded reordering and uint32 wrap.
class VoiceSequenceWindow {
    uint32_t highest = 0, bits = 0;
public:
    bool Accept(uint32_t sequence) {
        if (!bits) { highest = sequence; bits = 1; return true; }
        if (NewSequence(sequence, highest)) {
            const auto delta = sequence - highest;
            bits = delta >= 32 ? 1 : (bits << delta) | 1;
            highest = sequence; return true;
        }
        const auto age = highest - sequence;
        if (age >= 32 || (bits & (uint32_t{1} << age))) return false;
        bits |= uint32_t{1} << age;
        return true;
    }
};
class VoiceJitterBuffer {
    struct Packet { uint32_t sequence; uint64_t at; VoiceBlock pcm; };
    std::vector<Packet> packets;
    uint32_t expected = 0;
    uint64_t startAt = 0, lastAt = 0;
    bool started = false, playing = false;

    static uint64_t StartDelayMs() {
        const int v = globals::jitterStartDelayMs;
        return static_cast<uint64_t>(v > 0 ? v : 40);
    }
    static uint64_t StaleTimeoutMs() {
        const int v = globals::jitterStaleTimeoutMs;
        return static_cast<uint64_t>(v >= 40 ? v : 200);
    }
public:
    VoiceJitterBuffer() { packets.reserve(6); }
    void Clear() { packets.clear(); started = playing = false; startAt = lastAt = 0; }
    void Push(uint32_t sequence, const VoiceBlock& pcm, uint64_t now) {
        const uint64_t staleMs = StaleTimeoutMs();
        if (started && now - lastAt > staleMs) Clear();
        if (!started) { expected = sequence; startAt = now; started = true; }
        if (sequence != expected && !NewSequence(sequence, expected)) {
            if (playing || expected - sequence >= 6) return;
            expected = sequence; // A slightly older packet may arrive during initial buffering.
        }
        if (sequence - expected >= 6) {
            Clear(); expected = sequence; startAt = now; started = true;
        }
        if (std::any_of(packets.begin(), packets.end(), [&](const auto& p) { return p.sequence == sequence; })) return;
        if (packets.size() >= 6) return;
        packets.push_back({sequence, now, pcm}); lastAt = now;
    }
    VoiceBlock Pop(uint64_t now) {
        VoiceBlock result{};
        const uint64_t startMs = StartDelayMs();
        const uint64_t staleMs = StaleTimeoutMs();
        if (!started || now - startAt < startMs) return result;
        if (now - lastAt > staleMs) { Clear(); return result; }
        playing = true;
        for (const auto& packet : packets)
            if (packet.sequence == expected && now - packet.at <= staleMs) { result = packet.pcm; break; }
        ++expected;
        std::erase_if(packets, [&](const auto& p) {
            return now - p.at > staleMs || (p.sequence != expected && !NewSequence(p.sequence, expected));
        });
        return result;
    }
};
class VoiceMix {
    std::array<float, 320> sum{};
public:
    void Add(const VoiceBlock& pcm, float gain) {
        if (!std::isfinite(gain) || gain <= 0) return;
        gain = std::clamp(gain, 0.0f, 2.0f); // proximity (<=1) x listener volume (<=2.0)
        for (size_t i = 0; i < sum.size(); ++i) sum[i] += static_cast<float>(pcm[i]) * gain;
    }
    VoiceBlock Finish() const {
        VoiceBlock result;
        for (size_t i = 0; i < sum.size(); ++i)
            result[i] = static_cast<int16_t>(std::clamp(sum[i], -32768.0f, 32767.0f));
        return result;
    }
};
}