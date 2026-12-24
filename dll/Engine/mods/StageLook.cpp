#include <chrono>
#include <cmath>
#include <algorithm>
#include "Engine/mods/StageLook.h"

#include <algorithm>

#include "Engine/core/Log.h"
#include "Engine/core/Memory.h"

namespace t8e {

using unreal::Field;
using unreal::FLinearColor;

namespace {

constexpr const char* ControllerClass = "BP_CharacterLightController_C";
constexpr uint32_t FirstPassSlice = 4096, LaterSlice = 768;
constexpr size_t MaxLights = 300, MaxFogs = 16;
constexpr uint32_t ApplyEvery = 3; // frames between two applications (the Blueprint may set its own values in between)

void CallFloat(unreal::UObject* object, unreal::FunctionRef& ref, float value)
{
    struct {
        float Value;
    } params { value };
    unreal::CallFunction(object, ref, &params);
}

void SetIntensity(unreal::UObject* object, bool sky, float value)
{
    static unreal::FunctionRef lightRef { "LightComponent", "SetIntensity" };
    static unreal::FunctionRef skyRef { "SkyLightComponent", "SetIntensity" };
    CallFloat(object, sky ? skyRef : lightRef, value);
}

void SetSkyColor(unreal::UObject* object, const FLinearColor& color)
{
    struct {
        FLinearColor NewLightColor;
    } params { color };
    static unreal::FunctionRef ref { "SkyLightComponent", "SetLightColor" };
    unreal::CallFunction(object, ref, &params);
}

void SetFogDensity(unreal::UObject* object, float value)
{
    static unreal::FunctionRef ref { "ExponentialHeightFogComponent", "SetFogDensity" };
    CallFloat(object, ref, value);
}

void SetFogColor(unreal::UObject* object, const FLinearColor& color)
{
    struct {
        FLinearColor Value;
    } params { color };
    static unreal::FunctionRef ref { "ExponentialHeightFogComponent", "SetFogInscatteringColor" };
    unreal::CallFunction(object, ref, &params);
}

int OffsetOf(const char* className, const char* stopClass, const char* property)
{
    const unreal::UClass* cls = unreal::FindClass(className, false);
    const unreal::UClass* stop = unreal::FindClass(stopClass, false);
    if (!cls)
        return -1;
    for (const unreal::PropertyInfo& p : unreal::PropertiesOf(cls, stop))
        if (p.Name == property && p.Type == "FloatProperty")
            return p.Offset;
    return -1;
}

} // namespace

StageLook::StageLook(Gameplay& gameplay) : m_gameplay(gameplay), m_scanner({ "LightComponent", "SkyLightComponent", "ExponentialHeightFogComponent" })
{
    gameplay.Frame.Connect([this](double) { Update(); });
}

void StageLook::Set(const Params& params)
{
    {
        std::lock_guard lock(m_mutex);
        m_params = params;
    }
    m_wanted = params.active;
    ++m_version;
}

std::string StageLook::Status() const
{
    char buffer[96];
    snprintf(buffer, sizeof buffer, "stage look %s, %d lights, %d fog", m_wanted.load() ? "on" : "off", m_lightCount.load(), m_fogCount.load());
    return buffer;
}

void StageLook::Visit(unreal::UObject* object, uint32_t index, size_t which)
{
    if (which == 2) {
        if (m_fogs.size() >= MaxFogs)
            return;
        for (const Fog& f : m_fogs)
            if (f.Object == object)
                return;
        float density = 0.02f;
        if (m_densityOffset >= 0 && IsReadable(reinterpret_cast<const char*>(object) + m_densityOffset, 4))
            density = Field<float>(object, static_cast<uintptr_t>(m_densityOffset));
        m_fogs.push_back({ object, index, density });
        return;
    }
    if (m_lights.size() >= MaxLights)
        return;
    for (const Light& l : m_lights)
        if (l.Object == object)
            return;
    auto* owner = Field<unreal::UObject*>(object, unreal::Offsets::OuterPrivate);
    if (owner && IsReadable(owner, 0x28) && unreal::GetName(Field<unreal::UClass*>(owner, unreal::Offsets::ClassPrivate)) == ControllerClass)
        return; // the fighters' own lights are the Lights mod's
    const bool sky = which == 1;
    const int off = sky ? m_skyIntensityOffset : m_intensityOffset;
    float intensity = 1.0f;
    if (off >= 0 && IsReadable(reinterpret_cast<const char*>(object) + off, 4))
        intensity = Field<float>(object, static_cast<uintptr_t>(off));
    FLinearColor color = unreal::GetLightColor(object);
    m_lights.push_back({ object, index, sky, color, intensity });
}

void StageLook::Apply(const Params& p)
{
    for (const Light& l : m_lights) {
        FLinearColor c = l.Color;
        c.R *= p.tint[0];
        c.G *= p.tint[1];
        c.B *= p.tint[2];
        if (l.Sky)
            SetSkyColor(l.Object, c);
        else
            unreal::SetLightColor(l.Object, c);
        SetIntensity(l.Object, l.Sky, l.Intensity * p.bright);
    }
    for (const Fog& f : m_fogs) {
        SetFogDensity(f.Object, f.Density * p.fog);
        if (p.fogColorOn)
            SetFogColor(f.Object, FLinearColor { p.fogColor[0], p.fogColor[1], p.fogColor[2], 1.0f });
    }
}

void StageLook::Restore()
{
    for (const Light& l : m_lights) {
        if (l.Sky)
            SetSkyColor(l.Object, l.Color);
        else
            unreal::SetLightColor(l.Object, l.Color);
        SetIntensity(l.Object, l.Sky, l.Intensity);
    }
    for (const Fog& f : m_fogs)
        SetFogDensity(f.Object, f.Density);
}

void StageLook::Update()
{
    const bool wanted = m_wanted.load() && m_gameplay.PlayersValidCached();
    if (!wanted && !m_applied)
        return;
    const void* world = unreal::GetWorld();
    if (world != m_world) { // a new level: everything we knew is gone
        m_world = world;
        m_lights.clear();
        m_fogs.clear();
        m_applied = false;
        m_passDone = false;
        m_passSteps = 0;
        m_lightCount = m_fogCount = 0;
    }
    // drop what the game has removed
    std::erase_if(m_lights, [](const Light& l) { return !unreal::IsAlive(l.Object, l.Index); });
    std::erase_if(m_fogs, [](const Fog& f) { return !unreal::IsAlive(f.Object, f.Index); });

    if (!wanted) { // switched off or the fight ended: put the values back
        Restore();
        m_applied = false;
        return;
    }
    if (!m_offsetsLooked) {
        m_offsetsLooked = true;
        m_intensityOffset = OffsetOf("LightComponentBase", "SceneComponent", "Intensity");
        m_skyIntensityOffset = OffsetOf("SkyLightComponent", "LightComponentBase", "Intensity");
        if (m_skyIntensityOffset < 0)
            m_skyIntensityOffset = m_intensityOffset;
        m_densityOffset = OffsetOf("ExponentialHeightFogComponent", "SceneComponent", "FogDensity");
        LOG_F(INFO, "STAGE look: light intensity offset %d, fog density offset %d", m_intensityOffset, m_densityOffset);
    }
    auto visit = [this](unreal::UObject* object, uint32_t index, size_t which) { Visit(object, index, which); };
    if (!m_passDone) { // one slice a frame: no hitch when the fight starts
        m_scanner.Step(FirstPassSlice, visit);
        if (++m_passSteps * FirstPassSlice >= unreal::ObjectCount() + FirstPassSlice) {
            m_passDone = true;
            LOG_F(INFO, "STAGE look: found %d lights and %d fog components in this stage", static_cast<int>(m_lights.size()), static_cast<int>(m_fogs.size()));
        }
    } else {
        m_scanner.Step(LaterSlice, visit); // lights that appear later in the fight
    }
    m_lightCount = static_cast<int>(m_lights.size());
    m_fogCount = static_cast<int>(m_fogs.size());

    const uint32_t version = m_version.load();
    ++m_frame;
    Params p;
    {
        std::lock_guard lock(m_mutex);
        p = m_params;
    }
    const bool moving = p.active && p.fx > 0;   // a moving effect writes the lights about 30 times a second (never more), only while it is on
    const uint64_t nowMs = static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
    if (m_applied && version == m_appliedVersion) {
        if (moving) { if (nowMs - m_lastFxMs < 33) return; }
        else if (m_frame % ApplyEvery != 0) return;
    }
    if (moving) {
        m_lastFxMs = nowMs;
        const double t = static_cast<double>(nowMs % 3600000ull) / 1000.0, period = p.fxSpd == 0 ? 6.0 : p.fxSpd == 2 ? 1.2 : 3.0, a = p.fxAmt;
        if (p.fx == 1) {
            p.bright *= static_cast<float>(1.0 + a * std::sin(6.2831853 * t / period));
        } else if (p.fx == 2) {
            const uint64_t step = p.fxSpd == 0 ? 160 : p.fxSpd == 2 ? 45 : 90;
            if (nowMs - m_flickMs >= step) { m_flickMs = nowMs; m_rng ^= m_rng << 13; m_rng ^= m_rng >> 17; m_rng ^= m_rng << 5; const float r = static_cast<float>(m_rng % 1000u) / 1000.0f; m_flick = 1.0f - static_cast<float>(a) * r; }
            p.bright *= m_flick;
        } else if (p.fx == 3) {
            for (int k = 0; k < 3; ++k) p.tint[k] *= static_cast<float>((std::max)(0.0, 1.0 + 1.5 * a * std::sin(6.2831853 * t / (period * 3.0) + k * 2.0944)));
        }
        p.bright = (std::max)(0.0f, p.bright);
    }
    Apply(p);
    m_applied = true;
    m_appliedVersion = version;
}

} // namespace t8e
