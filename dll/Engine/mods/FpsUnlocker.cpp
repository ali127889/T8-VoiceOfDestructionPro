#include "Engine/mods/FpsUnlocker.h"

#include <algorithm>

#include "Engine/core/Diagnostics.h"
#include "Engine/core/Log.h"
#include "Engine/core/Memory.h"
#include "Engine/core/Yaml.h"
#include "Engine/game/Unreal.h"

namespace t8e {

namespace Offsets = unreal::Offsets;

FpsUnlocker::FpsUnlocker(Gameplay& gameplay, float** fpsVariable) : m_fpsVariable(fpsVariable)
{
    gameplay.Frame.Connect([this](double) { Apply(); });
}

void FpsUnlocker::Load(const YAML::Node& section)
{
    m_enabled = Get(section, "IsEnabled", false);
    m_fps = (std::max)(Get(section, "FPS", 144), 1);
    m_precise = Get(section, "UsePreciseFrameLimiter", true); // rebuild-only key
}

void FpsUnlocker::Save(YAML::Node section) const
{
    section["IsEnabled"] = m_enabled;
    section["FPS"] = m_fps;
    section["UsePreciseFrameLimiter"] = m_precise.load();
}

// With the precise limiter, Unreal's own cap is only moved out of the way.
constexpr float PreciseEngineCap = 1000.0f;

FpsUnlocker::~FpsUnlocker()
{
    Restore();
}

void FpsUnlocker::Apply()
{
    namespace Diag = Diagnostics;
    Diag::ScopedCost cost(Diag::Cost::FpsApply);
    const bool diagnostics = Diag::IsEnabled();
    const bool active = Active();
    const int target = ActiveFps();
    if (diagnostics) {
        Diag::Fps().FpsApplies++;
        Diag::Fps().Enabled = active;
        Diag::Fps().TargetFps = target;
    }
    const bool precise = m_precise.load(std::memory_order_relaxed);
    m_pacer.SetTargetFps(active && precise ? static_cast<double>(target) : 0.0);
    if (!active) {
        if (m_native.Applied)
            Restore();
        return;
    }
    const float fps = precise ? PreciseEngineCap : static_cast<float>(target);
    void* engine = unreal::GetEngine();
    if (engine && IsReadable(engine, Offsets::EngineFrameRate + 4)) {
        auto& flags = unreal::Field<uint8_t>(engine, Offsets::EngineFrameRateFlags);
        auto& frameRate = unreal::Field<float>(engine, Offsets::EngineFrameRate);
        if (diagnostics) {
            Diag::Fps().EngineFlags = flags;
            Diag::Fps().EngineFloat = frameRate;
            Diag::Fps().EngineWritten++;
        }
        if (!m_native.Applied || (flags & 0x40)) // a set bit can only be the game's
            m_native.FixedFrameRateFlag = (flags & 0x40) != 0;
        if (!m_native.Applied || frameRate != m_native.Written)
            m_native.EngineFrameRate = frameRate;
        flags &= ~0x40;
        frameRate = fps;
    }
    if (m_fpsVariable && IsReadable(m_fpsVariable, 8) && IsReadable(*m_fpsVariable, 8)) {
        if (diagnostics) {
            Diag::Fps().MaxFpsGameThread = (*m_fpsVariable)[0];
            Diag::Fps().MaxFpsRenderThread = (*m_fpsVariable)[1];
            Diag::Fps().FpsWritten++;
        }
        if (!m_native.Applied || **m_fpsVariable != m_native.Written)
            m_native.MaxFps = **m_fpsVariable;
        **m_fpsVariable = fps;
    }
    m_native.Written = fps;
    m_native.Applied = true;
}

void FpsUnlocker::Restore()
{
    if (!m_native.Applied)
        return;
    m_native.Applied = false;
    void* engine = unreal::GetEngine();
    if (engine && IsReadable(engine, Offsets::EngineFrameRate + 4)) {
        if (m_native.FixedFrameRateFlag)
            unreal::Field<uint8_t>(engine, Offsets::EngineFrameRateFlags) |= 0x40;
        if (unreal::Field<float>(engine, Offsets::EngineFrameRate) == m_native.Written)
            unreal::Field<float>(engine, Offsets::EngineFrameRate) = m_native.EngineFrameRate;
    }
    if (m_fpsVariable && IsReadable(m_fpsVariable, 8) && IsReadable(*m_fpsVariable, 8) && **m_fpsVariable == m_native.Written)
        **m_fpsVariable = m_native.MaxFps;
    LOG_F(INFO, "FPS unlocker off: restored the game's frame-rate cap (t.MaxFPS %.1f)", m_native.MaxFps);
}

} // namespace t8e
