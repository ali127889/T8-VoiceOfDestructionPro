#pragma once
// Unreal engine show flags and the Lit / Unlit view mode.

#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <optional>

#include "Engine/game/GameThread.h"
#include "Engine/mods/Mod.h"

namespace t8e {

class ShowFlags : public Mod {
public:
    static constexpr int FlagCount = 3 * 32;

    ShowFlags(GameThread& gameThread, void* applyViewMode, int64_t viewModeIndexOffset,
              int64_t engineShowFlagsOffset);
    const char* SettingsKey() const override { return "flags"; }
    void Load(const YAML::Node& section) override;
    void Save(YAML::Node section) const override;
    void ForceOff(const char* name, bool off); // game thread; call every frame while off
    // For the menu (render thread).
    bool Available() const { return LiveFlags() != nullptr; }
    static int IndexOf(const char* name);
    static const char* NameOf(int index);       // null for a bit with no name
    bool Live(uint32_t out[3]) const;           // the live flag words, false while the game is not ready
    bool Value(int index) const;                // the live value of one flag (or the stored one when the game is not ready)
    bool Changed(int index) const { return m_loaded[index]; } // the user changed this flag
    void SetFlag(int index, bool value);        // applies it at once and keeps it for later
    int ViewMode() const { return m_viewModeIndex; }   // 2 = Unlit, 3 = Lit
    bool ViewModeChanged() const { return m_viewModeChosen; }
    void SetViewMode(int viewMode);
    void RestoreDefaults();                     // every flag and the view mode back to what the game had

private:
    uint32_t* LiveFlags() const;
    void ApplyAll();
    GameThread& m_gameThread;
    void* m_applyViewMode;
    int64_t m_viewModeIndexOffset, m_engineShowFlagsOffset;
    int m_viewModeIndex = 3;
    std::array<bool, FlagCount> m_flags {};
    std::array<bool, FlagCount> m_loaded {}; // flags the user changed: the only ones saved and applied
    std::optional<std::array<uint32_t, FlagCount / 32>> m_gameDefaults; // before anything was applied
    std::atomic<bool> m_haveDefaults { false };
    std::array<bool, FlagCount> m_forcedOff {};
    std::array<bool, FlagCount> m_beforeForced {};
    bool m_viewModeChosen = false;           // likewise for the view mode
    std::chrono::steady_clock::time_point m_created = std::chrono::steady_clock::now();
};

} // namespace t8e
