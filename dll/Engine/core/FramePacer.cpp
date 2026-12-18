#include "Engine/core/FramePacer.h"
#pragma comment(lib, "winmm.lib")   // timeBeginPeriod

#include <windows.h>

#include <algorithm>
#include <cmath>

#include "Engine/core/Diagnostics.h"
#include "Engine/core/Log.h"

namespace t8e {

static int64_t Now()
{
    LARGE_INTEGER counter;
    QueryPerformanceCounter(&counter);
    return counter.QuadPart;
}

FramePacer::FramePacer()
{
    LARGE_INTEGER frequency;
    QueryPerformanceFrequency(&frequency);
    m_frequency = static_cast<double>(frequency.QuadPart);
    m_sleepOvershoot = 0.5e-3 * m_frequency; // first guess until measured
}

// Ask for 1 ms timer resolution so Sleep(1) means ~1 ms on Windows. Only done once the limiter is really used, so a mod that is
// switched off changes nothing on the PC.
static void RaiseTimerResolution()
{
    using TimeBeginPeriodFn = UINT(WINAPI*)(UINT);
    if (HMODULE winmm = LoadLibraryW(L"winmm.dll"))
        if (auto timeBeginPeriod = reinterpret_cast<TimeBeginPeriodFn>(GetProcAddress(winmm, "timeBeginPeriod")))
            timeBeginPeriod(1);
}

void FramePacer::Wait()
{
    const double fps = m_targetFps.load(std::memory_order_relaxed);
    if (fps > 0.0) {
        if (!m_timerRaised) {
            m_timerRaised = true;
            RaiseTimerResolution();
        }
        const double interval = m_frequency / fps;
        const double now = static_cast<double>(Now());
        if (fps != m_activeFps || now - m_next > interval) {
            // New target, first frame, or more than a frame late: restart the grid from now.
            m_activeFps = fps;
            m_next = now + interval;
        } else {
            if (now < m_next)
                SleepUntil(static_cast<int64_t>(m_next));
            m_next += interval;
        }
    } else {
        m_activeFps = 0.0;
    }
    if (Diagnostics::IsEnabled())
        RecordInterval(Now());
}

void FramePacer::SleepUntil(int64_t target)
{
    const double oneMs = 1e-3 * m_frequency;
    for (;;) {
        const int64_t before = Now();
        // Sleep only while a whole Sleep(1), including its measured overshoot, fits with margin.
        if (static_cast<double>(target - before) <= oneMs + m_sleepOvershoot + 0.2e-3 * m_frequency)
            break;
        Sleep(1);
        const double overshoot = static_cast<double>(Now() - before) - oneMs;
        // Track the worst recent overshoot: jump up at once, decay slowly.
        m_sleepOvershoot = (std::max)(overshoot, m_sleepOvershoot * 0.995);
    }
    while (Now() < target)
        YieldProcessor();
}

void FramePacer::RecordInterval(int64_t now)
{
    if (m_lastPresent != 0) {
        const double ms = static_cast<double>(now - m_lastPresent) * 1000.0 / m_frequency;
        ++m_samples;
        m_sum += ms;
        m_sumSquares += ms * ms;
        m_max = (std::max)(m_max, ms);
        ++m_histogram[(std::min<size_t>)(static_cast<size_t>(ms * 10.0), std::size(m_histogram) - 1)];
    }
    m_lastPresent = now;
    if (m_windowStart == 0)
        m_windowStart = now;
    if (static_cast<double>(now - m_windowStart) < 5.0 * m_frequency || m_samples == 0)
        return;

    const double mean = m_sum / static_cast<double>(m_samples);
    const double deviation = std::sqrt((std::max)(0.0, m_sumSquares / static_cast<double>(m_samples) - mean * mean));
    // Frame time that the slowest 1 % of frames reach or exceed.
    uint64_t seen = 0, slowestOnePercent = (std::max<uint64_t>)(1, m_samples / 100);
    size_t bucket = std::size(m_histogram);
    while (bucket > 0 && seen < slowestOnePercent)
        seen += m_histogram[--bucket];
    LOG_F(INFO,
          "[fps-diag] frame pacing: target %.0f fps, %.1f fps | frame time avg %.2f ms, stddev %.2f ms, 1%% high "
          "%.1f ms, max %.2f ms | sleep overshoot %.2f ms",
          m_activeFps, 1000.0 / mean, mean, deviation, static_cast<double>(bucket) / 10.0, m_max,
          m_sleepOvershoot * 1000.0 / m_frequency);
    m_windowStart = now;
    m_samples = 0;
    m_sum = m_sumSquares = m_max = 0.0;
    std::fill(std::begin(m_histogram), std::end(m_histogram), 0u);
}

} // namespace t8e
