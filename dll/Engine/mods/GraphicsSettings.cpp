#include "Engine/mods/GraphicsSettings.h"

#include <algorithm>
#include <cfloat>
#include <cstdio>
#include <sstream>

#include "Engine/core/Log.h"
#include "Engine/core/Memory.h"
#include "Engine/core/Yaml.h"

namespace t8e {

using unreal::Field;
using unreal::ObjectsOf;

// Byte offsets recovered from the GraphicsSettings lambdas (features report section 7).
constexpr uintptr_t PostProcessVolumeEnabled = 0x9CC;   // bit 0 (bEnabled)
constexpr uintptr_t PPVOverrideReflectionMethod = 0x2F9; // bit 0x04
constexpr uintptr_t PPVOverrideGIMethod = 0x2FD;         // bit 0x10

// Entries of the Anti Aliasing Method menu; 1..5 are r.AntiAliasingMethod 0..4.
constexpr int GameDefaultAA = 0, FirstMethodAA = 1, UpscalingAA = 6;   // see AntiAliasingChoice()

GraphicsSettings::GraphicsSettings(GameThread& gameThread, Gameplay& gameplay, Upscaling& upscaling)
    : m_gameThread(gameThread), m_upscaling(upscaling), m_lights(gameplay), m_hudHider(gameplay), m_hudElements(gameThread, gameplay), m_glassFix(gameplay)
{
    // Most of these reset when a map loads, so what was chosen is re-applied at fight start.
    gameplay.FightStart.Connect([this] { ApplyAll(); });
}

void GraphicsSettings::Load(const YAML::Node& section)
{
    m_globalIlluminationQuality = std::clamp(Get(section, "WantedGlobalIlluminationQuality", -1), -1, 4);
    m_reflectionQuality = std::clamp(Get(section, "WantedReflectionQuality", -1), -1, 4);
    m_globalIlluminationMethod = std::clamp(Get(section, "WantedGlobalIlluminationMethod", -1), -1, 2);
    m_reflectionMethod = std::clamp(Get(section, "WantedReflectionMethod", -1), -1, 2);
    m_aaMethod = std::clamp(Get(section, "WantedAAMethod", 2), 0, 4);
    m_gameDefaultAA = Get(section, "UseGameAA", true);
    m_lightColor = { Get(section, "LightColorR", 1.0f), Get(section, "LightColorG", 1.0f), Get(section, "LightColorB", 1.0f), Get(section, "LightColorA", 1.0f) };
    m_consoleConfig = Get(section, "LastAppliedConfig", std::string());
    m_disablePostProcessingVolumes = Get(section, "ShouldDisablePostProcessingVolumes", false);
    m_disableCharacterLights = Get(section, "ShouldDisableCharacterLights", false);
    m_applyCustomCharacterLightingColor = Get(section, "ShouldApplyCustomCharacterLightingColor", false);
    m_disableWaterLighting = Get(section, "ShouldDisableWaterLighting", false);
    m_disableOtherLights = Get(section, "ShouldDisableOtherLights", false);
    m_hideHud = Get(section, "ShouldDisableHUD", false);
    m_hudHider.SetHidden(m_hideHud);
    m_effectsQuality = std::clamp(Get(section, "WantedEffectsQuality", -1), -1, 4);
    m_glassFixOn = Get(section, "ShouldFixGlass", false);
    m_glassFix.SetWanted(m_glassFixOn);
    ApplyLights();
    if (m_disablePostProcessingVolumes) {
        m_ppvTouched = true;
        SetPostProcessingVolumesEnabled(false);
    } else if (m_ppvTouched) {
        m_ppvTouched = false;
        SetPostProcessingVolumesEnabled(true);
    }
    ApplyAntiAliasing();
}

void GraphicsSettings::Save(YAML::Node section) const
{
    section["WantedGlobalIlluminationQuality"] = m_globalIlluminationQuality;
    section["WantedReflectionQuality"] = m_reflectionQuality;
    section["WantedGlobalIlluminationMethod"] = m_globalIlluminationMethod;
    section["WantedReflectionMethod"] = m_reflectionMethod;
    section["WantedAAMethod"] = m_aaMethod;
    section["UseGameAA"] = m_gameDefaultAA;
    section["LightColorR"] = m_lightColor.R;
    section["LightColorG"] = m_lightColor.G;
    section["LightColorB"] = m_lightColor.B;
    section["LightColorA"] = m_lightColor.A;
    section["LastAppliedConfig"] = m_consoleConfig;
    section["ShouldDisablePostProcessingVolumes"] = m_disablePostProcessingVolumes;
    section["ShouldDisableCharacterLights"] = m_disableCharacterLights;
    section["ShouldApplyCustomCharacterLightingColor"] = m_applyCustomCharacterLightingColor;
    section["ShouldDisableWaterLighting"] = m_disableWaterLighting;
    section["ShouldDisableOtherLights"] = m_disableOtherLights;
    section["ShouldDisableHUD"] = m_hideHud;
    section["ShouldFixGlass"] = m_glassFixOn;
    section["WantedEffectsQuality"] = m_effectsQuality;
}

int GraphicsSettings::AntiAliasingChoice() const
{
    return m_upscaling.Enabled() ? UpscalingAA : m_gameDefaultAA ? GameDefaultAA : FirstMethodAA + m_aaMethod;
}

void GraphicsSettings::SetAntiAliasingChoice(int choice)
{
    m_gameDefaultAA = choice == GameDefaultAA;
    if (choice == UpscalingAA)
        m_aaMethod = 2; // the game only runs an upscaler with TAA or TSR
    else if (choice != GameDefaultAA)
        m_aaMethod = std::clamp(choice - FirstMethodAA, 0, 4);
    m_upscaling.SetEnabled(choice == UpscalingAA);
    ApplyAntiAliasing();
}

void GraphicsSettings::SetGiQuality(int value)
{
    m_globalIlluminationQuality = std::clamp(value, -1, 4);
    if (m_globalIlluminationQuality >= 0)
        m_gameThread.ExecuteConsoleCommand(L"sg.GlobalIlluminationQuality =" + std::to_wstring(m_globalIlluminationQuality));
}

void GraphicsSettings::SetEffectsQuality(int value)
{
    m_effectsQuality = std::clamp(value, -1, 4);
    if (m_effectsQuality >= 0)
        m_gameThread.ExecuteConsoleCommand(L"fx.Niagara.QualityLevel =" + std::to_wstring(m_effectsQuality));
}

void GraphicsSettings::SetReflectionQuality(int value)
{
    m_reflectionQuality = std::clamp(value, -1, 4);
    if (m_reflectionQuality >= 0)
        m_gameThread.ExecuteConsoleCommand(L"sg.ReflectionQuality =" + std::to_wstring(m_reflectionQuality));
}

void GraphicsSettings::SetGiMethod(int value)
{
    m_globalIlluminationMethod = std::clamp(value, -1, 2);
    ApplyAll();
}

void GraphicsSettings::SetReflectionMethod(int value)
{
    m_reflectionMethod = std::clamp(value, -1, 2);
    ApplyAll();
}

void GraphicsSettings::SetPostProcessingOff(bool off)
{
    m_disablePostProcessingVolumes = off;
    if (off)
        m_ppvTouched = true;
    if (off || m_ppvTouched) {
        SetPostProcessingVolumesEnabled(!off);
        if (!off)
            m_ppvTouched = false;
    }
}

void GraphicsSettings::ApplyAntiAliasing()
{
    m_gameThread.Run([this, method = m_gameDefaultAA ? -1 : m_aaMethod] { SetAntiAliasingMethod(method); });
    m_upscaling.Apply();
}

// -1 = the game's own choice. The game sets the same variable when its options are applied; the last one set counts.
void GraphicsSettings::SetAntiAliasingMethod(int method)
{
    constexpr const wchar_t* Variable = L"r.AntiAliasingMethod";
    const int current = unreal::GetConsoleInt(Variable);
    if (method < 0 && m_setAA < 0)
        return;
    if (m_setAA < 0 || current != m_setAA)
        m_gameAA = current; // the game chose it
    m_setAA = method;
    unreal::ExecuteConsoleCommand(std::wstring(Variable) + L" =" + std::to_wstring(method < 0 ? m_gameAA : method));
}

void GraphicsSettings::ApplyAll()
{
    if (m_globalIlluminationQuality >= 0)
        m_gameThread.ExecuteConsoleCommand(L"sg.GlobalIlluminationQuality =" + std::to_wstring(m_globalIlluminationQuality));
    if (m_reflectionQuality >= 0)
        m_gameThread.ExecuteConsoleCommand(L"sg.ReflectionQuality =" + std::to_wstring(m_reflectionQuality));
    if (m_effectsQuality >= 0)
        m_gameThread.ExecuteConsoleCommand(L"fx.Niagara.QualityLevel =" + std::to_wstring(m_effectsQuality));
    if (!m_gameDefaultAA || m_upscaling.Enabled())
        ApplyAntiAliasing();

    // Volumes may override the method; clear their override bits first (lambda_4 / lambda_5). Only for what was chosen.
    const int giMethod = m_globalIlluminationMethod, reflectionMethod = m_reflectionMethod;
    if (giMethod >= 0 || reflectionMethod >= 0)
        m_gameThread.Run([giMethod, reflectionMethod] {
            for (void* volume : ObjectsOf("PostProcessVolume")) {
                if (giMethod >= 0)
                    Field<uint8_t>(volume, PPVOverrideGIMethod) &= ~0x10;
                if (reflectionMethod >= 0)
                    Field<uint8_t>(volume, PPVOverrideReflectionMethod) &= ~0x04;
            }
            if (giMethod >= 0)
                unreal::ExecuteConsoleCommand(L"r.DynamicGlobalIlluminationMethod =" + std::to_wstring(giMethod));
            if (reflectionMethod >= 0)
                unreal::ExecuteConsoleCommand(L"r.ReflectionMethod =" + std::to_wstring(reflectionMethod));
        });

    if (m_disablePostProcessingVolumes)
        SetPostProcessingVolumesEnabled(false);
    ApplyConsoleConfig();
}

// "Custom Config": one console command per line (FUN_18001b320).
void GraphicsSettings::ApplyConsoleConfig()
{
    std::istringstream lines(m_consoleConfig);
    std::string line;
    while (std::getline(lines, line)) {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        if (!line.empty())
            m_gameThread.ExecuteConsoleCommand(std::wstring(line.begin(), line.end()));
    }
}

void GraphicsSettings::SetPostProcessingVolumesEnabled(bool enabled)
{
    m_gameThread.Run([enabled] {
        for (void* volume : ObjectsOf("PostProcessVolume")) {
            uint8_t& flags = Field<uint8_t>(volume, PostProcessVolumeEnabled);
            flags = enabled ? (flags | 1) : (flags & ~1);
        }
    });
}

void GraphicsSettings::ApplyLights()
{
    m_lights.SetCharacterHidden(m_disableCharacterLights);
    m_lights.SetWaterOff(m_disableWaterLighting);
    m_lights.SetOthersHidden(m_disableOtherLights);
    m_lights.SetCharacterColor(m_applyCustomCharacterLightingColor, m_lightColor);
}

} // namespace t8e
