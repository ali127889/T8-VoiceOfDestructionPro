#pragma once
// "Hide All HUD Elements": keeps the fight HUD transparent during fights (docs/features.md).

#include <atomic>
#include <chrono>
#include <cstdint>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "Engine/game/Gameplay.h"
#include "Engine/game/Unreal.h"

namespace t8e {

class HudHider {
public:
    explicit HudHider(Gameplay& gameplay);
    void SetHidden(bool hidden) { m_wanted = hidden; }

private:
    struct HudWidget {
        unreal::UObject* Object;
        uint32_t Index; // GObjects slot; the widget is alive while the slot still holds Object
        float Original; // render opacity we replaced (valid when Ours)
        bool Ours;      // we made it transparent
    };

    void Update(); // game thread, every rendered frame
    void ScanForWidgets();
    bool IsHudClass(unreal::UClass* cls, unreal::UClass* userWidget);
    float ReadOpacity(unreal::UObject* widget);
    void HideWidget(unreal::UObject* widget, float current);
    void LogRestoredWidgets(const char* when);

    Gameplay& m_gameplay;
    std::atomic<bool> m_wanted { false }; // the checkbox; everything below belongs to the game thread
    bool m_inFight = false;
    std::chrono::steady_clock::time_point m_fightStart;
    bool m_hidden = false;

    std::vector<HudWidget> m_widgets;                   // top-level HUD widgets only
    std::unordered_map<unreal::UClass*, bool> m_classes; // widget class -> is HUD
    std::unordered_set<unreal::UClass*> m_loggedClasses; // "Hiding HUD widget" logged once per class
    uint32_t m_scanCursor = 0;
    std::chrono::steady_clock::time_point m_lastScanLog;

    bool m_restoring = false;                // restores are being verified and retried
    std::vector<HudWidget> m_pendingRestore; // restores that didn't take effect yet
    std::chrono::steady_clock::time_point m_restoreStart;
    std::vector<HudWidget> m_restoreChecks; // diagnostics: restored widgets re-checked 1 s and 3 s later
    int m_restoreCheckStage = 0;

    // Offset of UWidget::RenderOpacity, learned from the first widgets hidden (see HideWidget).
    static constexpr int OpacityOffsetUnknown = -1, OpacityOffsetFailed = -2;
    int m_opacityOffset = OpacityOffsetUnknown;
    std::vector<int> m_opacityCandidates;
    int m_opacitySamples = 0;
    int m_opacityChecksLeft = 64; // reads still cross-checked against Widget::GetRenderOpacity
};

} // namespace t8e
