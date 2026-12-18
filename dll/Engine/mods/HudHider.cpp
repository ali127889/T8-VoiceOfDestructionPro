#include "Engine/mods/HudHider.h"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <string>

#include "Engine/core/Diagnostics.h"
#include "Engine/core/Log.h"
#include "Engine/game/Unreal.h"

namespace t8e {

using unreal::Field;
namespace Diag = Diagnostics;

constexpr uint32_t HudScanSlice = 4096;
constexpr int MaxOuterDepth = 16;
constexpr const char* HudClassWords[] = {
    "hud",           "gamemessage",    "buttonhelp",     "controlguide", "guide_button",
    "ragearts",      "matchinfo",      "replayinfo",     "replaycontrol", "combochallenge",
    "counterpractice", "storyiw",      "suppressiongauge", "wbp_ui_practice_",
};
constexpr const char* HudExactNames[] = { "polarisumgpractice" }; // not PolarisUMGPracticeMenu
constexpr const char* NotHudWords[] = { "menu", "option", "dialog", "fader", "arrowbutton", "wbp_ui_op_" };

static bool IsChildOf(const unreal::UClass* cls, const unreal::UClass* base)
{
    for (; cls; cls = Field<unreal::UClass*>(cls, unreal::Offsets::SuperStruct))
        if (cls == base)
            return true;
    return false;
}

static bool Alive(unreal::UObject* object, uint32_t index)
{
    return unreal::ObjectAt(index) == object;
}

static std::string LowerName(const unreal::UObject* object)
{
    std::string name = unreal::GetName(object);
    for (char& c : name)
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return name;
}

// The class and its parents up to (not including) UserWidget.
static bool ClassIsHud(unreal::UClass* cls, const unreal::UClass* userWidget)
{
    bool hud = false;
    for (auto* c = cls; c && c != userWidget; c = Field<unreal::UClass*>(c, unreal::Offsets::SuperStruct)) {
        const std::string name = LowerName(c);
        for (const char* word : NotHudWords)
            if (name.find(word) != std::string::npos)
                return false;
        for (const char* word : HudClassWords)
            hud = hud || name.find(word) != std::string::npos;
        for (const char* exact : HudExactNames)
            hud = hud || name == exact;
    }
    return hud;
}

HudHider::HudHider(Gameplay& gameplay) : m_gameplay(gameplay)
{
    gameplay.FightStart.Connect([this] { // same game thread as Update
        m_inFight = true;
        m_fightStart = std::chrono::steady_clock::now();
    });
    // Gameplay frames, not the GameMode tick: that one may not run while the game is paused.
    gameplay.Frame.Connect([this](double) { Update(); });
}

// Don't list widgets with WidgetBlueprintLibrary::GetAllWidgetsOfClass: it crashed the game (docs/features.md).
bool HudHider::IsHudClass(unreal::UClass* cls, unreal::UClass* userWidget)
{
    auto [it, isNew] = m_classes.try_emplace(cls, false);
    if (isNew && IsChildOf(cls, userWidget)) {
        it->second = ClassIsHud(cls, userWidget);
        if (Diag::IsEnabled())
            LOG_F(INFO, "[fps-diag] widget class %s%s", unreal::GetName(cls).c_str(), it->second ? " (HUD)" : "");
    }
    return it->second;
}

void HudHider::ScanForWidgets()
{
    unreal::UClass* userWidget = unreal::FindClass("UserWidget");
    const uint32_t count = unreal::ObjectCount();
    if (!userWidget || count == 0)
        return;
    unreal::UClass* lastClass = nullptr;
    bool lastMatch = false;
    for (uint32_t n = 0; n < HudScanSlice; ++n) {
        const uint32_t index = m_scanCursor;
        m_scanCursor = m_scanCursor + 1 < count ? m_scanCursor + 1 : 0;
        if (m_scanCursor == 0 && Diag::IsEnabled()) { // a full pass is done; log at most every 5 s
            const auto now = std::chrono::steady_clock::now();
            if (now - m_lastScanLog >= std::chrono::seconds(5)) {
                m_lastScanLog = now;
                int hidden = 0;
                for (const HudWidget& w : m_widgets)
                    hidden += w.Ours;
                LOG_F(INFO, "[fps-diag] HUD scan: %u objects, %zu HUD widgets tracked, %d hidden by us, opacity offset %d",
                      count, m_widgets.size(), hidden, m_opacityOffset);
            }
        }
        unreal::UObject* object = unreal::ObjectAt(index);
        if (!object)
            continue;
        auto* cls = Field<unreal::UClass*>(object, unreal::Offsets::ClassPrivate);
        if (cls != lastClass) {
            lastClass = cls;
            lastMatch = IsHudClass(cls, userWidget);
        }
        if (!lastMatch || (Field<uint32_t>(object, unreal::Offsets::ObjectFlags) & 0x10 /*RF_ClassDefaultObject*/))
            continue;
        if (std::any_of(m_widgets.begin(), m_widgets.end(),
                        [&](const HudWidget& w) { return w.Object == object && w.Index == index; }))
            continue;
        // Skip children of another HUD widget (their Outer chain is WidgetTree -> parent UserWidget).
        bool nested = false;
        auto* outer = Field<unreal::UObject*>(object, unreal::Offsets::OuterPrivate);
        for (int depth = 0; outer && depth < MaxOuterDepth && !nested; ++depth) {
            auto* outerClass = Field<unreal::UClass*>(outer, unreal::Offsets::ClassPrivate);
            nested = outerClass && IsHudClass(outerClass, userWidget);
            outer = Field<unreal::UObject*>(outer, unreal::Offsets::OuterPrivate);
        }
        if (!nested)
            m_widgets.push_back({ object, index, 1.0f, false });
    }
}

// fps-diag only: what restored widgets look like (visibility, opacity, animation) shortly after restoring.
void HudHider::LogRestoredWidgets(const char* when)
{
    for (const HudWidget& w : m_restoreChecks) {
        if (!Alive(w.Object, w.Index)) {
            LOG_F(INFO, "[fps-diag] HUD restore %s: (gone)", when);
            continue;
        }
        LOG_F(INFO, "[fps-diag] HUD restore %s: %s visibility %d opacity %.2f animating %d", when,
              unreal::GetName(Field<unreal::UClass*>(w.Object, unreal::Offsets::ClassPrivate)).c_str(),
              static_cast<int>(unreal::GetWidgetVisibility(w.Object)), unreal::GetWidgetRenderOpacity(w.Object),
              unreal::IsAnyWidgetAnimationPlaying(w.Object));
    }
}

void HudHider::Update()
{
    if (m_restoreCheckStage > 0 && Diag::IsEnabled()) {
        const auto elapsed = std::chrono::steady_clock::now() - m_restoreStart;
        if (m_restoreCheckStage == 1 && elapsed >= std::chrono::seconds(1)) {
            LogRestoredWidgets("+1s");
            m_restoreCheckStage = 2;
        } else if (m_restoreCheckStage == 2 && elapsed >= std::chrono::seconds(3)) {
            LogRestoredWidgets("+3s");
            m_restoreCheckStage = 0;
            m_restoreChecks.clear();
        }
    }
    // Only inside a fight: changing the HUD while the game sets it up left parts of it stuck.
    constexpr auto FightStartDelay = std::chrono::seconds(1);
    const bool settled = m_inFight && std::chrono::steady_clock::now() - m_fightStart >= FightStartDelay;
    if (settled && !m_gameplay.PlayersValidCached()) // the cached flag lags fight start by a step
        m_inFight = false;
    const bool wanted = m_wanted.load(std::memory_order_relaxed) && m_inFight && settled;
    if (!wanted && !m_hidden)
        return;
    Diag::ScopedCost cost(Diag::Cost::Hud);

    if (!wanted) { // turning off: put back what we changed, checking that each restore took effect
        const auto now = std::chrono::steady_clock::now();
        if (!m_restoring) {
            m_restoring = true;
            m_restoreStart = now;
            m_pendingRestore.clear();
            int restored = 0, changedByGame = 0, gone = 0;
            for (const HudWidget& w : m_widgets) {
                if (!w.Ours)
                    continue;
                if (!Alive(w.Object, w.Index)) {
                    ++gone;
                } else if (const float opacity = ReadOpacity(w.Object); opacity != 0.0f) {
                    ++changedByGame; // the game set its own opacity since; leave it
                    LOG_F(INFO, "HUD widget %s was set to opacity %.2f by the game while hidden; left as is",
                          unreal::GetName(Field<unreal::UClass*>(w.Object, unreal::Offsets::ClassPrivate)).c_str(), opacity);
                } else {
                    unreal::SetWidgetRenderOpacity(w.Object, w.Original);
                    if (ReadOpacity(w.Object) == 0.0f)
                        m_pendingRestore.push_back(w);
                    else
                        ++restored;
                    if (Diag::IsEnabled())
                        m_restoreChecks.push_back(w);
                }
            }
            if (Diag::IsEnabled()) {
                m_restoreCheckStage = 1;
                LogRestoredWidgets("now");
            }
            LOG_F(INFO, "HUD shown again: restored %d widgets, %d changed by the game, %d gone, %zu to retry", restored,
                  changedByGame, gone, m_pendingRestore.size());
        } else {
            std::erase_if(m_pendingRestore, [this](const HudWidget& w) {
                if (!Alive(w.Object, w.Index) || ReadOpacity(w.Object) != 0.0f)
                    return true;
                unreal::SetWidgetRenderOpacity(w.Object, w.Original);
                return ReadOpacity(w.Object) != 0.0f;
            });
        }
        if (!m_pendingRestore.empty() && now - m_restoreStart < std::chrono::seconds(2))
            return;
        for (const HudWidget& w : m_pendingRestore)
            LOG_F(WARNING, "HUD widget %s stayed transparent after restoring",
                  unreal::GetName(Field<unreal::UClass*>(w.Object, unreal::Offsets::ClassPrivate)).c_str());
        m_pendingRestore.clear();
        m_widgets.clear();
        m_classes.clear(); // classes can unload; start fresh next time
        m_loggedClasses.clear();
        m_hidden = false;
        m_restoring = false;
        return;
    }
    m_restoring = false; // ticked again while restoring: hide everything as before
    m_pendingRestore.clear();
    if (!m_hidden) {
        m_hidden = true;
        m_scanCursor = 0;
        LOG_F(INFO, "Hiding all HUD elements");
    }

    ScanForWidgets();
    std::erase_if(m_widgets, [](const HudWidget& w) { return !Alive(w.Object, w.Index); });
    for (HudWidget& w : m_widgets) {
        const float opacity = ReadOpacity(w.Object);
        if (opacity == 0.0f)
            continue; // already transparent (ours, or the game's own choice)
        auto* cls = Field<unreal::UClass*>(w.Object, unreal::Offsets::ClassPrivate);
        if (!w.Ours && m_loggedClasses.insert(cls).second)
            LOG_F(INFO, "Hiding HUD widget %s", unreal::GetName(cls).c_str());
        w.Original = opacity;
        w.Ours = true;
        HideWidget(w.Object, opacity);
    }
}

// Reads the opacity from memory once its offset is known; the first reads are checked against the engine.
float HudHider::ReadOpacity(unreal::UObject* widget)
{
    if (m_opacityOffset < 0)
        return unreal::GetWidgetRenderOpacity(widget);
    const float value = Field<float>(widget, static_cast<uintptr_t>(m_opacityOffset));
    if (m_opacityChecksLeft > 0) {
        --m_opacityChecksLeft;
        const float actual = unreal::GetWidgetRenderOpacity(widget);
        if (actual != value) {
            LOG_F(WARNING, "HUD: learned RenderOpacity offset 0x%X read %.2f, engine says %.2f; using the engine call",
                  m_opacityOffset, value, actual);
            m_opacityOffset = OpacityOffsetFailed;
            return actual;
        }
    }
    return value;
}

// Opacity, not Hidden: hidden widgets stop ticking, which froze HUD intros. Also learns the opacity offset.
void HudHider::HideWidget(unreal::UObject* widget, float current)
{
    if (m_opacityOffset != OpacityOffsetUnknown) {
        unreal::SetWidgetRenderOpacity(widget, 0.0f);
        return;
    }
    auto* cls = Field<unreal::UClass*>(widget, unreal::Offsets::ClassPrivate);
    const int size = cls ? Field<int32_t>(cls, unreal::Offsets::PropertiesSize) : 0;
    constexpr int First = 0x28; // past the UObjectBase header
    const int last = (std::min)(size, 0x800) & ~3;
    if (size < 0x30 || size > 0x100000) { // not a plausible object size: just hide it
        unreal::SetWidgetRenderOpacity(widget, 0.0f);
        return;
    }
    const auto* bytes = reinterpret_cast<const uint8_t*>(widget);
    std::vector<uint8_t> before(bytes + First, bytes + last);
    unreal::SetWidgetRenderOpacity(widget, 0.0f);

    std::vector<int> changed;
    for (int o = First; o + 4 <= last; o += 4) {
        float was, now;
        std::memcpy(&was, before.data() + (o - First), 4);
        std::memcpy(&now, bytes + o, 4);
        if (was == current && now == 0.0f)
            changed.push_back(o);
    }
    if (m_opacitySamples++ == 0) {
        m_opacityCandidates = std::move(changed);
    } else {
        std::erase_if(m_opacityCandidates,
                      [&](int o) { return std::find(changed.begin(), changed.end(), o) == changed.end(); });
    }
    if (m_opacityCandidates.empty()) {
        m_opacityOffset = OpacityOffsetFailed;
        LOG_F(WARNING, "HUD: could not learn the RenderOpacity offset; using the engine call");
    } else if (m_opacitySamples >= 3 && m_opacityCandidates.size() == 1) {
        m_opacityOffset = m_opacityCandidates.front();
        LOG_F(INFO, "HUD: learned UWidget::RenderOpacity offset 0x%X", m_opacityOffset);
    }
}

} // namespace t8e
