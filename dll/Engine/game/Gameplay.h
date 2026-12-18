#pragma once
// Runs Tekken's gameplay in fixed 1/60 s steps whatever the frame rate, and reports steps, frames and fight starts.

#include <atomic>
#include <cstdint>
#include <memory>

#include "Engine/core/Signal.h"

namespace t8e {

class Gameplay {
public:
    // A loading hitch must not run hundreds of steps at once (the original catches up on up to 10 s).
    static constexpr int MaxStepsPerFrame = 4;
    static constexpr double GameplayStepSeconds = static_cast<double>(1.0f / 60.0f); // 0x1801208f0

    // Player 1 is *(*playersBase + 0x30), player 2 *(*playersBase + 0x38).
    Gameplay(void* tekkenTick, void* fightStart, void* playersBase);
    bool PlayersValid() const;
    // The result as of the latest gameplay step, cheap enough for every frame and mesh.
    bool PlayersValidCached() const { return m_playersValidCached.load(std::memory_order_relaxed); }
    ~Gameplay();

    // Tick counts gameplay steps (0 = none yet); Alpha is the position between ticks Tick-1 and Tick.
    struct VisualFrame {
        uint32_t Tick = 0;
        float Alpha = 1.0f;
    };
    VisualFrame Visual() const;

    // The fixed 1/60 s stepping is only needed while the FPS unlocker or the interpolation is on. Until then the game's own tick
    // runs untouched (the events below are still sent).
    void SetEngaged(bool engaged) { m_engaged.store(engaged, std::memory_order_relaxed); }
    bool Engaged() const { return m_engaged.load(std::memory_order_relaxed); }
    Signal<> FightStart;
    Signal<> GameplayStep;
    Signal<double> Frame;

private:
    double m_accumulator = 0.0;
    std::atomic<bool> m_engaged { false };
    bool m_wasEngaged = false;
    void* m_playersBase;
    std::atomic<bool> m_playersValidCached { false };
    float m_speed = 1.0f;  // +0x58
    bool m_active = true;  // +0x38
    void Publish(float alpha);
    uint32_t m_tick = 0;
    std::atomic<uint64_t> m_visual { 0 }; // Tick in the high half, Alpha's bits in the low half
    const void* m_world = nullptr;
    std::shared_ptr<void> m_tickHook;
    std::shared_ptr<void> m_fightStartHook;
};

} // namespace t8e
