#pragma once
// Counters written to the ENGINE log every 5 s while the "frame-rate counters" tickbox is on (default OFF).

#include <atomic>
#include <chrono>
#include <cstdint>

namespace t8e::Diagnostics {

struct FpsCounters {
    std::atomic<uint64_t> Presents { 0 };      // swap-chain Present calls (= rendered frames)
    std::atomic<uint64_t> TekkenTicks { 0 };   // calls of the hooked Tekken tick
    std::atomic<uint64_t> GameplaySteps { 0 }; // 1/60 s steps run from those ticks
    std::atomic<uint64_t> FpsApplies { 0 };    // FpsUnlocker::Apply calls
    std::atomic<uint64_t> FpsWritten { 0 };    // ...that reached the cvar write
    std::atomic<uint64_t> EngineWritten { 0 }; // ...that reached the UEngine write
    // Values seen right before our write (what the game left there).
    std::atomic<float> MaxFpsGameThread { -1 }, MaxFpsRenderThread { -1 }, EngineFloat { -1 };
    std::atomic<uint32_t> EngineFlags { 0xFFFFFFFF };
    std::atomic<uint64_t> CameraInterpolations { 0 }; // camera POV blends
    std::atomic<uint64_t> ActorInterpolations { 0 };  // P1/P2 actor transform blends
    std::atomic<uint64_t> BoneHookCalls { 0 };        // PerformAnimationProcessing calls (all meshes)
    std::atomic<uint64_t> BoneBlends { 0 };           // ...that were P1/P2 and got a bone blend
    std::atomic<int> BoneCount { 0 };
    std::atomic<bool> Enabled { false };
    std::atomic<int> TargetFps { 0 };
    // Time spent in the overlay's own code per hot path, summed across threads.
    std::atomic<uint64_t> CostNs[5] {};
};

enum class Cost { Camera, Actors, Bones, FpsApply, Hud };

bool IsEnabled();
void SetEnabled(bool on);
FpsCounters& Fps();

// Times its scope into Fps().CostNs[cost] when diagnostics are enabled.
class ScopedCost {
public:
    explicit ScopedCost(Cost cost) : m_cost(cost), m_enabled(IsEnabled())
    {
        if (m_enabled)
            m_start = std::chrono::steady_clock::now();
    }
    ~ScopedCost()
    {
        if (m_enabled)
            Fps().CostNs[static_cast<int>(m_cost)] += static_cast<uint64_t>(
                std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - m_start).count());
    }
    ScopedCost(const ScopedCost&) = delete;
    ScopedCost& operator=(const ScopedCost&) = delete;

private:
    Cost m_cost;
    bool m_enabled;
    std::chrono::steady_clock::time_point m_start;
};
void LogIfDue(); // call once per rendered frame
void LogHookBytes(const char* name, const void* function);

} // namespace t8e::Diagnostics
