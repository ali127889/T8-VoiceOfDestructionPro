#include "Engine/core/Diagnostics.h"

#include <windows.h>

#include <atomic>
#include <chrono>

#include "Engine/core/Log.h"
#include "Engine/core/Paths.h"

namespace t8e::Diagnostics {

static std::atomic<bool> g_enabled { false };

bool IsEnabled()
{
    return g_enabled.load(std::memory_order_relaxed);
}

void SetEnabled(bool on)   // the "Frame-rate counters in the log" tickbox (default OFF)
{
    g_enabled = on;
}

FpsCounters& Fps()
{
    static FpsCounters counters;
    return counters;
}

void LogIfDue()
{
    using Clock = std::chrono::steady_clock;
    static Clock::time_point last = Clock::now();
    static FpsCounters previous;
    if (!IsEnabled())
        return;
    const auto now = Clock::now();
    const double seconds = std::chrono::duration<double>(now - last).count();
    if (seconds < 5.0)
        return;
    last = now;

    FpsCounters& c = Fps();
    auto rate = [seconds](std::atomic<uint64_t>& value, std::atomic<uint64_t>& old) {
        const uint64_t current = value.load();
        const double perSecond = (current - old.load()) / seconds;
        old = current;
        return perSecond;
    };
    const double presents = rate(c.Presents, previous.Presents);
    const double ticks = rate(c.TekkenTicks, previous.TekkenTicks);
    const double steps = rate(c.GameplaySteps, previous.GameplaySteps);
    const double applies = rate(c.FpsApplies, previous.FpsApplies);
    const double cvarWrites = rate(c.FpsWritten, previous.FpsWritten);
    const double engineWrites = rate(c.EngineWritten, previous.EngineWritten);
    const double camera = rate(c.CameraInterpolations, previous.CameraInterpolations);
    const double actors = rate(c.ActorInterpolations, previous.ActorInterpolations);
    const double boneCalls = rate(c.BoneHookCalls, previous.BoneHookCalls);
    const double boneBlends = rate(c.BoneBlends, previous.BoneBlends);

    LOG_F(INFO,
          "[fps-diag] rendered %.1f fps | tekken tick %.1f/s, steps %.1f/s | unlocker enabled=%d target=%d "
          "apply %.1f/s cvar-write %.1f/s engine-write %.1f/s | before write: t.MaxFPS[gt]=%.2f [rt]=%.2f "
          "engine+0x9E0=%.2f engine+0x9DC=0x%02X",
          presents, ticks, steps, int(c.Enabled.load()), c.TargetFps.load(), applies, cvarWrites, engineWrites,
          c.MaxFpsGameThread.load(), c.MaxFpsRenderThread.load(), c.EngineFloat.load(), c.EngineFlags.load());
    LOG_F(INFO,
          "[fps-diag] interpolation/s: camera %.1f | actors %.1f | anim hook %.1f, bone blends %.1f (%d bones)",
          camera, actors, boneCalls, boneBlends, c.BoneCount.load());
    // Overlay CPU cost per rendered frame, in microseconds.
    static uint64_t previousCost[5] {};
    const uint64_t framesInWindow = static_cast<uint64_t>(presents * seconds + 0.5);
    double costUs[5];
    double total = 0;
    for (int i = 0; i < 5; ++i) {
        const uint64_t now = c.CostNs[i].load();
        costUs[i] = framesInWindow ? (now - previousCost[i]) / 1000.0 / framesInWindow : 0.0;
        previousCost[i] = now;
        total += costUs[i];
    }
    LOG_F(INFO,
          "[fps-diag] overlay CPU cost per rendered frame: camera %.2f us | actors %.2f us | bones %.2f us | "
          "fps-apply %.2f us | hud %.2f us | total %.2f us",
          costUs[0], costUs[1], costUs[2], costUs[3], costUs[4], total);
}

void LogHookBytes(const char* name, const void* function)
{
    if (!IsEnabled() || !function)
        return;
    const auto* bytes = static_cast<const uint8_t*>(function);
    LOG_F(INFO, "[fps-diag] %s @ %p first bytes: %02X %02X %02X %02X %02X %02X %02X %02X", name, function, bytes[0],
          bytes[1], bytes[2], bytes[3], bytes[4], bytes[5], bytes[6], bytes[7]);
}

} // namespace t8e::Diagnostics
