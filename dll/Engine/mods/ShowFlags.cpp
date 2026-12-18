#include "Engine/mods/ShowFlags.h"

#include <algorithm>
#include <cstring>

#include "Engine/core/Memory.h"
#include "Engine/core/Yaml.h"
#include "Engine/game/Unreal.h"

namespace t8e {

using unreal::Field;

// In bit order: 3 x 32-bit words of FEngineShowFlags.
const char* const ShowFlagNames[ShowFlags::FlagCount] = {
    // word 0
    "PostProcessing", "Bloom", "LocalExposure", "AntiAliasing", "TemporalAA", "AmbientCubemap", "EyeAdaptation",
    "GlobalIllumination", "Vignette", "AmbientOcclusion", "Decals", "OnScreenDebug", "VisualizeNanite",
    "VisualizeLumen", "VisualizeSubstrate", "VisualizeGroom", "VisualizeVirtualShadowMap", "PointLights",
    "SpotLights", "RectLights", "DepthOfField", "MotionBlur", "CameraInterpolation", "ToneCurve",
    "SeparateTranslucency", "ScreenPercentage", "ReflectionEnvironment", "Specular", "ScreenSpaceReflections",
    "LumenReflections", "ContactShadows", "RayTracedDistanceFieldShadows",
    // word 1
    "CapsuleShadows", "VolumetricLightmap", "IndirectLightingCache", "TexturedLightProfiles", "LightFunctions",
    "NaniteMeshes", "InstancedStaticMeshes", "InstancedFoliage", "InstancedGrass", "DynamicShadows", "Particles",
    "SkeletalMeshes", "Translucency", "LOD", "Lighting", "DeferredLighting", "StaticMeshes", "Landscape", "Fog",
    "Game", "BSP", "LightShafts", "Atmosphere", "TextRender", "Rendering", "HMDDistortion", "StereoRendering",
    "DistanceCulledPrimitives", "SkyLighting", "Paper2DSprites", "ScreenSpaceAO", "DistanceFieldAO",
    // word 2
    "LumenGlobalIllumination", "VolumetricFog", "WidgetComponents", "MediaPlanes", "PathTracing",
    "VisualizeCalibrationColor", "VisualizeCalibrationGrayscale", "VisualizeCalibrationCustom", "LumenScreenTraces",
    "LumenDetailTraces", "LumenGlobalTraces", "LumenFarFieldTraces", "LumenSecondaryBounces",
    "LumenShortRangeAmbientOcclusion", "ShaderPrint"
};
// View-mode options from the static list at 0x18016e498: { EViewModeIndex, name, tooltip }.
constexpr int ViewModeValues[] = { 2 /*VMI_Unlit*/, 3 /*VMI_Lit*/ };
constexpr int ViewModeUnlit = 2, ViewModeLit = 3;

// The checkboxes, in two columns; flags not listed are saved and applied but have no checkbox.
const char* const ColumnOne[] = { "PostProcessing", "Bloom", "LocalExposure", "AntiAliasing", "TemporalAA",
    "AmbientCubemap", "EyeAdaptation", "Vignette", "Decals", "OnScreenDebug", "VisualizeNanite", "VisualizeLumen",
    "VisualizeSubstrate", "VisualizeGroom", "VisualizeVirtualShadowMap", "PointLights", "SpotLights", "RectLights",
    "DepthOfField", "MotionBlur", "CameraInterpolation", "ToneCurve", "SeparateTranslucency", "ScreenPercentage",
    "ReflectionEnvironment", "Specular", "ScreenSpaceReflections", "LumenReflections", "ContactShadows",
    "RayTracedDistanceFieldShadows", "CapsuleShadows", "VolumetricLightmap", "IndirectLightingCache",
    "TexturedLightProfiles", "LightFunctions", "NaniteMeshes" };
const char* const ColumnTwo[] = { "InstancedStaticMeshes", "InstancedFoliage", "InstancedGrass", "DynamicShadows",
    "Particles", "SkeletalMeshes", "DeferredLighting", "Landscape", "LightShafts", "Atmosphere", "TextRender",
    "DistanceCulledPrimitives", "SkyLighting", "Paper2DSprites", "ScreenSpaceAO", "DistanceFieldAO",
    "LumenGlobalIllumination", "VolumetricFog", "WidgetComponents", "MediaPlanes", "PathTracing",
    "VisualizeCalibrationColor", "VisualizeCalibrationGrayscale", "VisualizeCalibrationCustom", "LumenScreenTraces",
    "LumenDetailTraces", "LumenGlobalTraces", "LumenFarFieldTraces", "LumenSecondaryBounces",
    "LumenShortRangeAmbientOcclusion", "ShaderPrint" };

int ShowFlags::IndexOf(const char* name)
{
    for (int i = 0; i < ShowFlags::FlagCount; ++i)
        if (ShowFlagNames[i] && std::strcmp(ShowFlagNames[i], name) == 0)
            return i;
    return -1;
}

ShowFlags::ShowFlags(GameThread& gameThread, void* applyViewMode, int64_t viewModeIndexOffset,
                     int64_t engineShowFlagsOffset)
    : m_gameThread(gameThread), m_applyViewMode(applyViewMode), m_viewModeIndexOffset(viewModeIndexOffset),
      m_engineShowFlagsOffset(engineShowFlagsOffset)
{
    gameThread.PostTick.Connect([this] {
        // Not earlier: writing show flags while the renderer starts up crashed the game.
        static bool applied = false;
        if (applied || !LiveFlags() || std::chrono::steady_clock::now() - m_created < std::chrono::seconds(5))
            return;
        void* world = unreal::GetWorld();
        if (!world || unreal::GetName(world) == "Boot")
            return;
        applied = true;
        const uint32_t* flags = LiveFlags();
        m_gameDefaults = { flags[0], flags[1], flags[2] };
        m_haveDefaults = true;
        ApplyAll();
    });
}

uint32_t* ShowFlags::LiveFlags() const
{
    void* viewport = unreal::GetGameViewport();
    if (!viewport || m_engineShowFlagsOffset <= 0 || !IsReadable(viewport, m_engineShowFlagsOffset + 12))
        return nullptr;
    return &Field<uint32_t>(viewport, m_engineShowFlagsOffset);
}

// Format 2 stores only what the user changed; from older files only flags turned off are kept.
constexpr int SettingsFormat = 2;

void ShowFlags::Load(const YAML::Node& section)
{
    const bool onlyChanges = Get(section, "Format", 1) >= SettingsFormat;
    m_viewModeIndex = Get(section, "ViewModeIndex", 3);
    m_viewModeChosen = onlyChanges && section && section["ViewModeIndex"];
    for (int i = 0; i < FlagCount; ++i) {
        const bool stored = ShowFlagNames[i] && section && section[ShowFlagNames[i]];
        m_flags[i] = ShowFlagNames[i] ? Get(section, ShowFlagNames[i], true) : true;
        m_loaded[i] = stored && (onlyChanges || !m_flags[i]);
    }
}

void ShowFlags::Save(YAML::Node section) const
{
    section["Format"] = SettingsFormat;
    if (m_viewModeChosen)
        section["ViewModeIndex"] = m_viewModeIndex;
    else if (section["ViewModeIndex"])
        section.remove("ViewModeIndex");
    for (int i = 0; i < FlagCount; ++i) {
        if (!ShowFlagNames[i])
            continue;
        if (m_loaded[i])
            section[ShowFlagNames[i]] = m_flags[i];
        else if (section[ShowFlagNames[i]])
            section.remove(ShowFlagNames[i]);
    }
}

const char* ShowFlags::NameOf(int index)
{
    return index >= 0 && index < FlagCount ? ShowFlagNames[index] : nullptr;
}

bool ShowFlags::Live(uint32_t out[3]) const
{
    const uint32_t* flags = LiveFlags();
    if (!flags)
        return false;
    out[0] = flags[0];
    out[1] = flags[1];
    out[2] = flags[2];
    return true;
}

bool ShowFlags::Value(int index) const
{
    if (index < 0 || index >= FlagCount)
        return false;
    const uint32_t* flags = LiveFlags();
    return flags ? ((flags[index / 32] >> (index % 32)) & 1) != 0 : m_flags[index];
}

void ShowFlags::SetFlag(int index, bool value)
{
    if (index < 0 || index >= FlagCount || !ShowFlagNames[index])
        return;
    m_flags[index] = value;
    m_loaded[index] = true;
    if (uint32_t* flags = LiveFlags())
        flags[index / 32] = (flags[index / 32] & ~(1u << (index % 32))) | (uint32_t(value) << (index % 32));
}

void ShowFlags::SetViewMode(int viewMode)
{
    m_viewModeIndex = viewMode == ViewModeUnlit ? ViewModeUnlit : ViewModeLit;
    m_viewModeChosen = true;
    ApplyAll();
}

void ShowFlags::RestoreDefaults()
{
    if (!m_haveDefaults)
        return;
    m_viewModeIndex = ViewModeLit;
    m_viewModeChosen = true;
    ApplyAll();
    m_gameThread.Run([this] {
        if (uint32_t* live = LiveFlags())
            std::copy(m_gameDefaults->begin(), m_gameDefaults->end(), live);
        m_loaded.fill(false);
        m_viewModeChosen = false;
    });
}

void ShowFlags::ApplyAll()
{
    m_gameThread.Run([this] {
        uint32_t* flags = LiveFlags();
        if (!flags)
            return;
        if (m_viewModeChosen && m_applyViewMode && m_viewModeIndexOffset > 0
            && Field<int>(unreal::GetGameViewport(), m_viewModeIndexOffset) != m_viewModeIndex) {
            using ApplyViewModeFn = void (*)(int viewMode, bool perspective, uint32_t* showFlags);
            reinterpret_cast<ApplyViewModeFn>(m_applyViewMode)(m_viewModeIndex, true, flags);
            Field<int>(unreal::GetGameViewport(), m_viewModeIndexOffset) = m_viewModeIndex;
        }
        for (int i = 0; i < FlagCount; ++i)
            if (m_loaded[i]) {
                uint32_t& word = flags[i / 32];
                word = (word & ~(1u << (i % 32))) | (uint32_t(m_flags[i]) << (i % 32));
            }
    });
}

void ShowFlags::ForceOff(const char* name, bool off)
{
    const int i = IndexOf(name);
    if (i < 0 || (!off && !m_forcedOff[i]))
        return;
    uint32_t* flags = LiveFlags();
    if (!flags)
        return;
    uint32_t& word = flags[i / 32];
    const uint32_t bit = 1u << (i % 32);
    if (off && !m_forcedOff[i])
        m_beforeForced[i] = word & bit;
    const bool on = !off && (m_loaded[i] ? m_flags[i] : m_beforeForced[i]);
    word = on ? word | bit : word & ~bit;
    m_forcedOff[i] = off;
}

} // namespace t8e
