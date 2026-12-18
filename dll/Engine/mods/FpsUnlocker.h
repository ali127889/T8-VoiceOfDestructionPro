#pragma once
// Raises the 60 fps cap and limits frames with FramePacer.

#include <algorithm>
#include <atomic>

#include "Engine/core/FramePacer.h"
#include "Engine/game/Gameplay.h"
#include "Engine/mods/Mod.h"

namespace t8e {

class FpsUnlocker : public Mod {
public:
    FpsUnlocker(Gameplay& gameplay, float** fpsVariable);
    ~FpsUnlocker() override;
    const char* SettingsKey() const override { return "fps"; }
    void Load(const YAML::Node& section) override;
    void Save(YAML::Node section) const override;
    void PaceFrame() { m_pacer.Wait(); } // presenting thread, right before Present
    bool Enabled() const { return m_enabled; }
    void SetEnabled(bool enabled) { m_enabled = enabled; }
    int Fps() const { return m_fps; }
    void SetFps(int fps) { m_fps = (std::max)(fps, 1); }
    bool Precise() const { return m_precise.load(); }
    void SetPrecise(bool precise) { m_precise = precise; }
    bool Available() const { return m_fpsVariable != nullptr; }
    // A temporary frame limit set by the online sync (never saved, never shown as the setting). 0 = none. It can only act while it is lower than the saved limit or the limit is off.
    void SetOverride(int fps) { m_ovFps = fps > 0 ? (std::max)(fps, 1) : 0; }
    int Override() const { return m_ovFps.load(); }
    bool Active() const { return m_enabled || m_ovFps.load() > 0; }
    int ActiveFps() const { const int o = m_ovFps.load(); return o > 0 ? (m_enabled ? (std::min)(o, m_fps) : o) : m_fps; }

private:
    void Apply(); // 0x180029580, every rendered frame
    void Restore(); // puts back the game's own values wherever ours are still in place
    float** m_fpsVariable;
    // The game's own frame-rate values, captured before our writes (and whenever the game changes them).
    struct {
        bool Applied = false;
        bool FixedFrameRateFlag = false; // UEngine+0x9DC bit 0x40
        float EngineFrameRate = 0, MaxFps = 0;
        float Written = 0;
    } m_native;
    FramePacer m_pacer;
    std::atomic<bool> m_precise { true }; // rebuild-only: limit with m_pacer instead of Unreal's t.MaxFPS
    bool m_enabled = false;
    int m_fps = 144;
    std::atomic<int> m_ovFps { 0 };
};

} // namespace t8e
