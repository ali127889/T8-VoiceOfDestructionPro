#pragma once
// RTSS-style frame limiter: a fixed schedule, waited out right before Present (docs/runtime-behaviour.md 2.3).

#include <atomic>
#include <cstdint>

namespace t8e {

class FramePacer {
public:
    FramePacer();
    // 0 or less turns limiting off (Wait() then only measures). Any thread.
    void SetTargetFps(double fps) { m_targetFps.store(fps, std::memory_order_relaxed); }
    // Presenting thread, once per frame, right before Present.
    void Wait();

private:
    void SleepUntil(int64_t target);
    void RecordInterval(int64_t now);

    std::atomic<double> m_targetFps { 0.0 };
    double m_frequency;           // performance-counter ticks per second
    double m_activeFps = 0.0;     // target the grid was built for
    double m_next = 0.0;          // next present time on the grid, in ticks (fractional)
    bool m_timerRaised = false;   // timeBeginPeriod(1) was asked for
    double m_sleepOvershoot;      // how much longer than 1 ms a Sleep(1) takes, in ticks (worst recent)

    // Statistics (diagnostics only).
    int64_t m_lastPresent = 0;
    int64_t m_windowStart = 0;
    uint64_t m_samples = 0;
    double m_sum = 0.0, m_sumSquares = 0.0, m_max = 0.0;
    uint32_t m_histogram[512] {}; // frame times in 0.1 ms buckets (last bucket = 51.1 ms and above)
};

} // namespace t8e
