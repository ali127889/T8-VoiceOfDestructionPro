#pragma once
// Graphics console variables, lights, post-processing, and the Hide All HUD checkbox.
// Everything starts on "game default" / off: nothing is sent to the game until you choose something.
#include <string>
#include <vector>

#include "Engine/game/Gameplay.h"
#include "Engine/game/GameThread.h"
#include "Engine/game/Unreal.h"
#include "Engine/mods/Upscaling.h"
#include "Engine/mods/HudElements.h"
#include "Engine/mods/HudHider.h"
#include "Engine/mods/GlassFix.h"
#include "Engine/mods/Lights.h"
#include "Engine/mods/Mod.h"

namespace t8e {

class GraphicsSettings : public Mod {
public:
    GraphicsSettings(GameThread& gameThread, Gameplay& gameplay, Upscaling& upscaling);

    const char* SettingsKey() const override { return "gfx"; }
    void Load(const YAML::Node& section) override;
    void Save(YAML::Node section) const override;

    // Quality: -1 = the game's own choice, else 0 Low .. 4 Cinematic. Method: -1 = game's own, else 0 None, 1 Lumen, 2 (GI: SSGI / reflections: SSR).
    int GiQuality() const { return m_globalIlluminationQuality; }
    int ReflectionQuality() const { return m_reflectionQuality; }
    int EffectsQuality() const { return m_effectsQuality; }   // -1 game default, 0..4 Low..Cinematic (the game's own effect scalability)
    void SetEffectsQuality(int value);
    int GiMethod() const { return m_globalIlluminationMethod; }
    int ReflectionMethod() const { return m_reflectionMethod; }
    void SetGiQuality(int value);
    void SetReflectionQuality(int value);
    void SetGiMethod(int value);
    void SetReflectionMethod(int value);

    // Anti-aliasing choice: 0 game default, 1 Off, 2 FXAA, 3 TAA, 4 MSAA, 5 TSR, 6 FSR / DLSS (the upscaler).
    int AntiAliasingChoice() const;
    void SetAntiAliasingChoice(int choice);
    Upscaling& Upscaler() { return m_upscaling; }

    bool CharacterLightsOff() const { return m_disableCharacterLights; }
    bool WaterLightingOff() const { return m_disableWaterLighting; }
    bool OtherLightsOff() const { return m_disableOtherLights; }
    bool CustomLightColour() const { return m_applyCustomCharacterLightingColor; }
    void SetCharacterLightsOff(bool v) { m_disableCharacterLights = v; ApplyLights(); }
    void SetWaterLightingOff(bool v) { m_disableWaterLighting = v; ApplyLights(); }
    void SetOtherLightsOff(bool v) { m_disableOtherLights = v; ApplyLights(); }
    void SetCustomLightColour(bool v) { m_applyCustomCharacterLightingColor = v; ApplyLights(); }
    unreal::FLinearColor& LightColour() { return m_lightColor; }
    void LightColourChanged() { ApplyLights(); }

    bool HideHud() const { return m_hideHud; }
    void SetHideHud(bool v) { m_hideHud = v; m_hudHider.SetHidden(v); }
    HudElements& Hud() { return m_hudElements; }   // single HUD parts (ranks, prowess, win streaks ...): the HUD ELEMENTS chapter
    bool GlassFixOn() const { return m_glassFixOn; }
    void SetGlassFix(bool v) { m_glassFixOn = v; m_glassFix.SetWanted(v); }
    std::string GlassFixStatus() const { return m_glassFix.Status(); }

    bool PostProcessingOff() const { return m_disablePostProcessingVolumes; }
    void SetPostProcessingOff(bool off);

    const std::string& ConsoleCommands() const { return m_consoleConfig; }
    void SetConsoleCommands(const std::string& text) { m_consoleConfig = text; }
    void RunConsoleCommandsNow() { ApplyConsoleConfig(); }

    int LightControllers() const { return m_lights.ControllerCount(); }

    void ApplyAll(); // at every fight start (only what was chosen)

private:
    void ApplyAntiAliasing();
    void SetAntiAliasingMethod(int method); // game thread
    void ApplyConsoleConfig();
    void SetPostProcessingVolumesEnabled(bool enabled);
    void ApplyLights();

    GameThread& m_gameThread;
    int m_globalIlluminationQuality = -1;
    int m_reflectionQuality = -1;
    int m_globalIlluminationMethod = -1;
    int m_reflectionMethod = -1;
    int m_aaMethod = 2;         // r.AntiAliasingMethod
    bool m_gameDefaultAA = true; // leave the game's choice alone
    int m_gameAA = 0, m_setAA = -1; // game thread: the game's method, and ours if we set one
    Upscaling& m_upscaling;
    unreal::FLinearColor m_lightColor;
    std::string m_consoleConfig;
    bool m_disablePostProcessingVolumes = false;
    bool m_ppvTouched = false;   // we switched them off at some point, so turning the option off puts them back
    bool m_disableCharacterLights = false;
    bool m_applyCustomCharacterLightingColor = false;
    bool m_disableWaterLighting = false;
    bool m_disableOtherLights = false;
    bool m_hideHud = false;
    bool m_glassFixOn = false;
    int m_effectsQuality = -1;
    Lights m_lights;
    HudHider m_hudHider;
    HudElements m_hudElements;
    GlassFix m_glassFix;
};

} // namespace t8e
