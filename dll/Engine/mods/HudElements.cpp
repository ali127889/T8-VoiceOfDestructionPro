#include "Engine/mods/HudElements.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>
#include <windows.h>

#include "Engine/core/Log.h"
#include "Engine/game/Unreal.h"

namespace t8e {

using unreal::Field;

// The design names of the widgets (as the game's HUD blueprints call them). Left = Player 1 side of the screen, right = Player 2 side.
const HudElementDef HudElementDefs[HudElementCount] = {
    { "ranks",       {{ "RNK_Root_L", "Rep_RNK_M_L", nullptr },                   { "RNK_Root_R", "Rep_RNK_M_R", nullptr }},                      true },
    { "rankNotice",  {{ "TB_RNK_Notice_L", nullptr, nullptr },                   { "TB_RNK_Notice_R", nullptr, nullptr }},                      true },
    { "prowess",     {{ "TekkenPower_Root_L", nullptr, nullptr },                { "TekkenPower_Root_R", nullptr, nullptr }},                   true },
    { "wins",        {{ "WINS_L", nullptr, nullptr },                            { "WINS_R", nullptr, nullptr }},                               true },
    { "titlePlate",  {{ "WBP_UI_ShogoPanel_L", nullptr, nullptr },               { "WBP_UI_ShogoPanel_R", nullptr, nullptr }},                  true },
    { "ghost",       {{ "Ghost_Icon_L", nullptr, nullptr },                      { "Gh_Icon_R", nullptr, nullptr }},                            true },
    { "platform",    {{ "Rep_T_UI_CMN_Platform_Lobby_L", nullptr, nullptr },     { "Rep_T_UI_CMN_Platform_Lobby_R", nullptr, nullptr }},        true },
    { "playerName",  {{ "TB_OnlIneID_L2", "CH_Name_Plate2_L", nullptr },         { "TB_OnlIneID_R2", "CH_Name_Plate2_R", nullptr }},            true },
    { "charName",    {{ "Rep_T_UI_HUD_Character_Name_L", "Rep_T_UI_HUD_Character_Name_L2", nullptr }, { "Rep_T_UI_HUD_Character_Name_R", "Rep_T_UI_HUD_Character_Name_R2", nullptr }}, true },
    { "charIcon",    {{ "Rep_T_UI_HUD_CH_ICON_L", nullptr, nullptr },            { "Rep_T_UI_HUD_CH_ICON_R", nullptr, nullptr }},               true },
    { "resultBonus", {{ "WBP_UI_Result_BonusMenu_RP", nullptr, nullptr },        { nullptr, nullptr, nullptr }},                                false, {} },
    // Names taken from a real name list of the game (build 3.03.06). Timer and version are one widget for both players; life bars, heat and the others have a left and a right one.
    { "lifeBar",     {{ "Gauge_L", "Gauge_L_1", nullptr },  { "Gauge_R", "Gauge_R_1", nullptr }},                                         true,  {} },
    { "timer",       {{ "Timer", "CanvasPanel_Timer", "WBP_UI_HUD_Timer" }, { nullptr, nullptr, nullptr }},                                             false, {} },
    { "heat",        {{ "Zone_L", "WBP_UI_HUD_Pow_1P", "WBP_UI_HUD_Pow_1P_Poss", nullptr },  { "Zone_R", "WBP_UI_HUD_Pow_2P", "WBP_UI_HUD_Pow_2P_Poss", nullptr }},       true,  { "UI_HUD_Pow", "Pow_First", "Pow_Second", "Pow_Third", "Pow_Max" } },
    { "version",     {{ "WBP_UI_HUD_Version", nullptr, nullptr }, { nullptr, nullptr, nullptr }},                                             false, {} },
    { "roundLights", {{ "WBP_UI_HUD_RoundCounter_L_1", "WBP_UI_HUD_RoundCounter_L_2", "WBP_UI_HUD_RoundCounter_L_3", "WBP_UI_HUD_RoundCounter_L_4", "WBP_UI_HUD_RoundCounter_L_5" }, { "WBP_UI_HUD_RoundCounter_R_1", "WBP_UI_HUD_RoundCounter_R_2", "WBP_UI_HUD_RoundCounter_R_3", "WBP_UI_HUD_RoundCounter_R_4", "WBP_UI_HUD_RoundCounter_R_5" }}, true, {} },
    { "hpPercent",   {{ "HP_Percentage_L", nullptr, nullptr },    { "HP_Percentage_R", nullptr, nullptr }},                                   true,  {} },
    { "sideBoxes",   {{ "Gauge_Base_Rage_L", "Rage_L", "RageBG" },  { "Gauge_Base_Rage_R", "Rage_R", nullptr }},                                  true,  { "Pow_bee", "Rage_Glow", "Rage_Blink" } },
    { "connection",  {{ "WBP_UI_HUD_RTT", "WBP_UI_HUD_RTT_Debug", "ConnectingIcon", "Communicationstate" }, { nullptr, nullptr, nullptr }},                         false, { "Icon_Connecting", "UI_HUD_RTT" } },
    { "frames",      {{ "WBP_UI_HUD_Gauge_New", "WBP_UI_HUD_Gauge_S2", "WBP_UI_HUD_GaugeCustom", "WBP_UI_HUD_Player", "WBP_UI_HUD_Player_S2", "WBP_UI_HUD_Zone_S2", "WBP_UI_HUD_Zone", "WBP_UI_HUD_Information" }, { nullptr, nullptr, nullptr }}, false, {} },
    { "stage",       {{ "StageInfo", nullptr, nullptr }, { nullptr, nullptr, nullptr }},                                                         false, {} },
    // The top widgets of the game are instances with a number at the end of the name (WBP_UI_HUD_ControlGuide_C_2147374888), so these two are found by a part of the name.
    // the three button hint lists at the bottom (Open Menu / Restart / Remember): found with the 'Test' button (WBP_UI_Guide_ButtonList hid them); the exact names are the ones in the online warm-up; in the offline fight the hints are numbered copies (WBP_UI_Guide_ButtonList_C_<number>, seen in a v0.68_284 log), found by the pattern
    { "controlGuide", {{ "WBP_UI_Guide_ButtonList", "WBP_UI_Guide_ButtonList_1", "WBP_UI_Guide_ButtonList_2" }, { nullptr, nullptr, nullptr }},     false, { "WBP_UI_HUD_ControlGuide", "WBP_UI_Guide_ButtonList_C_" } },
    { "matchInfo",    {{ nullptr, nullptr, nullptr }, { nullptr, nullptr, nullptr }},                                                           false, { "WBP_UI_MatchInfo" } },     // the matchmaking banner (found in a real list, shown outside the viewport)
    { "matchDialog",  {{ nullptr, nullptr, nullptr }, { nullptr, nullptr, nullptr }},                                                           false, { "WBP_UI_MatchDialog" } },   // the 'opponent found' screen
};

constexpr uint32_t ScanSlice = 3000;      // objects looked at per tick
constexpr uint64_t ShowDelayMs = 300;     // a widget that was just created is left alone for this long (the game sets it up first)
constexpr size_t MaxTracked = 600;

HudElements::HudElements(GameThread& gameThread, Gameplay& gameplay)
{
    gameThread.PostTick.Connect([this] { Update(); });          // menus and loading screens (the game mode ticks there too)
    gameplay.Frame.Connect([this](double) { Update(); });       // fights
}

void HudElements::SetCustom(int slot, const std::string& name, bool on)
{
    if (slot < 0 || slot >= HudSlots)
        return;
    {
        std::lock_guard lock(m_mutex);
        if (m_customName[slot] != name) {
            m_customName[slot] = name;
            m_namesVersion.fetch_add(1);
        }
    }
    m_customOn[slot].store(on, std::memory_order_relaxed);
}

void HudElements::TestHide(const std::string& name)
{
    SetCustom(HudCustomCount, name, true);
    m_testUntil.store(GetTickCount64() + 6000);
}

void HudElements::Find(const std::string& text)
{
    std::lock_guard lock(m_mutex);
    m_findText = text;
    m_findResults.clear();
    m_findPending.store(!text.empty());
    m_findBusy.store(!text.empty());
}

std::vector<std::string> HudElements::FindResults()
{
    std::lock_guard lock(m_mutex);
    return m_findResults;
}

bool HudElements::IsWidgetClass(unreal::UClass* cls)
{
    auto [it, isNew] = m_widgetClasses.try_emplace(cls, false);
    if (isNew && m_widgetClass) {
        for (auto* c = cls; c; c = Field<unreal::UClass*>(c, unreal::Offsets::SuperStruct))
            if (c == m_widgetClass) { it->second = true; break; }
    }
    return it->second;
}

void HudElements::RebuildNames()
{
    m_names.clear();
    for (int e = 0; e < HudElementCount; ++e) for (int k = 0; k < 5; ++k) { m_patLower[e][k].clear(); if (const char* p = HudElementDefs[e].patterns[k]) { m_patLower[e][k] = p; for (char& ch : m_patLower[e][k]) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch))); } }
    for (int e = 0; e < HudElementCount; ++e)
        for (int s = 0; s < 2; ++s)
            for (const char* n : HudElementDefs[e].names[s])
                if (n)
                    m_names.emplace(n, NameHit { e, HudElementDefs[e].sided ? s : 2 });
    std::lock_guard lock(m_mutex);
    for (int i = 0; i < HudSlots; ++i)
        if (!m_customName[i].empty())
            m_names.emplace(m_customName[i], NameHit { HudElementCount + i, 2 });
    m_namesBuilt = m_namesVersion.load();
}

// side: 0 left, 1 right, 2 either (one widget for both players, or a custom name)
bool HudElements::WantHidden(const Tracked& t, bool master) const
{
    if (t.Element >= HudElementCount) {
        const int slot = t.Element - HudElementCount;
        return (master || slot == HudCustomCount) && m_customOn[slot].load(std::memory_order_relaxed);
    }
    if (!master)
        return false;
    const int mask = m_mask[t.Element].load(std::memory_order_relaxed);
    return t.Side == 2 ? mask != 0 : ((mask >> t.Side) & 1) != 0;
}

void HudElements::Update()
{
    const uint64_t now = GetTickCount64();
    if (now - m_lastRun < 8)   // the two ticks of one frame: once is enough
        return;
    m_lastRun = now;

    if (m_customOn[HudCustomCount].load(std::memory_order_relaxed) && now >= m_testUntil.load()) m_customOn[HudCustomCount].store(false);   // the 6 s test is over
    const bool master = m_master.load(std::memory_order_relaxed);
    const bool testOn = m_customOn[HudCustomCount].load(std::memory_order_relaxed);   // the 'Test' button works even when the chapter is off
    bool anyWanted = false;
    if (master) {
        for (int e = 0; e < HudElementCount && !anyWanted; ++e)
            anyWanted = m_mask[e].load(std::memory_order_relaxed) != 0;
        for (int i = 0; i < HudCustomCount && !anyWanted; ++i)
            anyWanted = m_customOn[i].load(std::memory_order_relaxed);
    }
    if (testOn) anyWanted = true;
    const bool watching = m_lightWatch.load(std::memory_order_relaxed) && !anyWanted;   // round lights only: a pass through the object list at most every 2 s, and only while none of the lights is known
    bool watchScan = false;
    if (watching) { bool have = false; for (const Tracked& t : m_tracked) if (t.Element == 15) { have = true; break; } if (!have && now >= m_lightScanNext) { watchScan = true; } }
    if (!m_lightWatch.load(std::memory_order_relaxed)) { m_lightsLit[0].store(-1, std::memory_order_relaxed); m_lightsLit[1].store(-1, std::memory_order_relaxed); }
    const bool finding = m_findPending.load(std::memory_order_relaxed);
    const bool checking = m_checkPending.load(std::memory_order_relaxed);
    if (!anyWanted && !checking && m_oursCount == 0 && !finding && !watching) {   // idle: nothing wanted, nothing changed by us, no search
        if (!m_tracked.empty()) { m_tracked.clear(); m_trackedCount.store(0); for (auto& f : m_found) f.store(0); for (auto& h : m_hidden) h.store(0); for (auto& c : m_customFound) c.store(0); }
        return;
    }

    if (!m_widgetClass) {
        m_widgetClass = unreal::FindClass("Widget", false);
        if (!m_widgetClass)
            return;
    }
    const uint32_t count = unreal::ObjectCount();
    if (count == 0)
        return;

    // 1. a text search (the "Find widgets" button): a few thousand objects per tick, until the whole list was looked at once
    if (finding) {
        std::string text;
        { std::lock_guard lock(m_mutex); text = m_findText; }
        if (m_findCursor == 0) {
            m_findLower = text;
            for (char& c : m_findLower) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            m_findTmp.clear(); m_findSeen.clear();
        }
        const bool visMode = m_findLower == "**"; const bool all = m_findLower == "*" || visMode; const size_t cap = all ? 6000 : 80; int heavy = 0;
        for (uint32_t n = 0; n < ScanSlice && m_findCursor < count; ++n, ++m_findCursor) {
            unreal::UObject* o = unreal::ObjectAt(m_findCursor);
            if (!o) continue;
            auto* cls = Field<unreal::UClass*>(o, unreal::Offsets::ClassPrivate);
            if (!cls || !IsWidgetClass(cls) || unreal::IsTemplateOrDying(o)) continue;
            std::string name = unreal::GetName(o), low = name;
            for (char& c : low) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            if (visMode) {   // "what is really visible": the part and everything it sits in must be shown (visible, not see-through). A few parts per tick: every step is a call into the game
                if (m_findTmp.size() >= cap) continue;
                const auto covered = [&](unreal::UObject* w) { const auto v = unreal::GetWidgetVisibility(w); return v == unreal::ESlateVisibility::Collapsed || v == unreal::ESlateVisibility::Hidden || unreal::GetWidgetRenderOpacity(w) < 0.02f; };
                std::string path; bool hidden = covered(o); unreal::UObject* w = o; int depth = 0;
                while (!hidden && w && depth++ < 40) {
                    unreal::UObject* parent = unreal::GetWidgetParent(w);
                    if (!parent) {   // the root of a widget tree: the tree sits in its user widget (the outer of the tree)
                        unreal::UObject* tree = Field<unreal::UObject*>(w, unreal::Offsets::OuterPrivate);
                        unreal::UObject* owner = tree ? Field<unreal::UObject*>(tree, unreal::Offsets::OuterPrivate) : nullptr;
                        auto* ocls = owner ? Field<unreal::UClass*>(owner, unreal::Offsets::ClassPrivate) : nullptr;
                        parent = (owner && ocls && IsWidgetClass(ocls)) ? owner : nullptr;
                    }
                    if (!parent) break;
                    if (covered(parent)) { hidden = true; break; }
                    path = unreal::GetName(parent) + (path.empty() ? "" : " > ") + path; w = parent;
                }
                if (!hidden) {   // only parts of a widget the game really shows: its top widget is an instance (name ends _C_number) and is in the viewport
                    const std::string topName = unreal::GetName(w); const size_t k = topName.rfind("_C_");
                    const bool inst = !(k == std::string::npos || k + 3 >= topName.size() || !std::isdigit(static_cast<unsigned char>(topName[k + 3])));
                    if (!inst || !unreal::IsWidgetInViewport(w)) {
                        hidden = true;
                        // not dropped without a trace: the top widget is written once, at the end of the list, so a pop-up that is not "in the viewport" can still be named
                        if (w == o || unreal::GetWidgetParent(o) == w) { char tb[64]; snprintf(tb, sizeof tb, "  (%s) op %.2f vis %d", inst ? "instance" : "not an instance", unreal::GetWidgetRenderOpacity(w), static_cast<int>(unreal::GetWidgetVisibility(w))); const std::string tl = "~ shown, but not in the viewport: " + topName + tb; if (m_findSeen.insert(tl).second && m_findTmp.size() < cap) m_findTmp.push_back(tl); }
                    }
                }
                if (hidden) { if (++heavy >= 40) { ++m_findCursor; break; } continue; }
                char b[48]; snprintf(b, sizeof b, "  op %.2f vis %d", unreal::GetWidgetRenderOpacity(o), static_cast<int>(unreal::GetWidgetVisibility(o)));
                std::string line = name + "  (" + unreal::GetName(cls) + ")  in: " + (path.empty() ? "-" : path) + b;
                if (m_findSeen.insert(line).second) m_findTmp.push_back(std::move(line));
                if (++heavy >= 40) { ++m_findCursor; break; }
                continue;
            }
            if ((all || low.find(m_findLower) != std::string::npos) && m_findTmp.size() < cap) {
                std::string line = name + "  (" + unreal::GetName(cls) + ")";
                if (!all || m_findSeen.insert(line).second) m_findTmp.push_back(std::move(line));
            }
        }
        if (m_findCursor >= count) {
            m_findCursor = 0;
            std::lock_guard lock(m_mutex);
            if (all) std::sort(m_findTmp.begin(), m_findTmp.end());
            m_findResults = m_findTmp;
            m_findGen.fetch_add(1);
            m_findPending.store(false);
            m_findBusy.store(false);
            LOG_F(INFO, "[hud] find '%s': %zu widget(s)", text.c_str(), m_findTmp.size());
            if (!all) for (const std::string& s : m_findTmp) LOG_F(INFO, "[hud]   %s", s.c_str());
        }
    }

    // 2. look for the widgets we were asked to change (a slice of the object list per tick)
    if (anyWanted || checking || watchScan) {
        if (m_namesBuilt != m_namesVersion.load() || m_names.empty())
            RebuildNames();
        if (m_cursor == 0) m_passStart = now;
        bool patternsOn = false; for (int e = 0; e < HudElementCount && !patternsOn; ++e) patternsOn = HudElementDefs[e].patterns[0] && ((m_mask[e].load(std::memory_order_relaxed) && master) || (checking && e >= 21));   // the extra parts (21 and up) are also looked for during a name check, so the Game check can see them
        for (uint32_t n = 0; n < ScanSlice; ++n) {
            const uint32_t index = m_cursor;
            m_cursor = m_cursor + 1 < count ? m_cursor + 1 : 0;
            if (m_cursor == 0) {
                m_passes.fetch_add(1);
                m_lastPassMs.store(static_cast<int>(now - m_passStart));
                m_lightScanNext = now + 2000;
                if (checking) { m_checkPending.store(false); m_checkBusy.store(false); LOG_F(INFO, "[hud] name check done: %zu widget(s) of the table found", m_tracked.size()); }
                break;
            }
            unreal::UObject* o = unreal::ObjectAt(index);
            if (!o) continue;
            auto* cls = Field<unreal::UClass*>(o, unreal::Offsets::ClassPrivate);
            if (!cls || !IsWidgetClass(cls)) continue;
            if (Field<uint32_t>(o, unreal::Offsets::ObjectFlags) & 0x10) continue;   // the class default object
            const std::string oname = unreal::GetName(o);
            auto hit = m_names.find(oname);
            NameHit guess { -1, 2 };
            if (hit == m_names.end() && patternsOn) {   // the guessed parts: the name only has to contain a part
                std::string low = oname; for (char& ch : low) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
                for (int e = 0; e < HudElementCount && guess.Element < 0; ++e) {
                    if (!m_mask[e].load(std::memory_order_relaxed) && !(checking && e >= 21)) continue;
                    for (int k = 0; k < 5 && HudElementDefs[e].patterns[k]; ++k) if (low.find(m_patLower[e][k]) != std::string::npos) { guess.Element = e; break; }
                }
            }
            if (hit == m_names.end() && guess.Element < 0) continue;
            if (unreal::IsTemplateOrDying(o)) continue;
            NameHit nh = hit != m_names.end() ? hit->second : guess;
            if (hit == m_names.end() && HudElementDefs[nh.Element].sided) {   // a guessed name of a left / right part: the end of the name says which side
                std::string low = oname; for (char& ch : low) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
                const auto ends = [&](const char* e) { const size_t n = std::strlen(e); return low.size() >= n && low.compare(low.size() - n, n, e) == 0; };
                if (ends("_l") || ends("_l2") || ends("_1p") || ends("_l_1") || ends("_l_2")) nh.Side = 0; else if (ends("_r") || ends("_r2") || ends("_2p") || ends("_r_1") || ends("_r_2")) nh.Side = 1;
            }
            if (watching && nh.Element != 15) continue;   // only the round lights are wanted while nothing is hidden
            if (m_tracked.size() >= MaxTracked) continue;
            if (std::any_of(m_tracked.begin(), m_tracked.end(), [&](const Tracked& t) { return t.Object == o && t.Index == index; })) continue;
            m_tracked.push_back({ o, index, nh.Element, nh.Side, 1.0f, 0.0f, false, now });
        }
    }

    // 3. apply: hide what is wanted, put back what is not wanted any more
    int found[HudElementCount] = {}, hidden[HudElementCount] = {}, customFound[HudSlots] = {}, ours = 0;
    std::erase_if(m_tracked, [&](const Tracked& t) { return !unreal::IsAlive(t.Object, t.Index); });
    for (Tracked& t : m_tracked) {
        if (t.Element < HudElementCount) { ++found[t.Element]; m_seen[t.Element][t.Side == 1 ? 1 : 0].store(1, std::memory_order_relaxed); } else ++customFound[t.Element - HudElementCount];
        const bool want = WantHidden(t, master);
        const float level = static_cast<float>(m_level.load(std::memory_order_relaxed)) * 0.01f;
        if (want && !t.Ours && now - t.FirstSeen >= ShowDelayMs) {
            const float opacity = unreal::GetWidgetRenderOpacity(t.Object);
            if (opacity > 0.0001f) { t.Original = opacity; t.Applied = opacity * level; t.Ours = true; unreal::SetWidgetRenderOpacity(t.Object, t.Applied); }
        } else if (want && t.Ours) {
            const float target = t.Original * level;   // the game sets it again (animations) or the level was changed: apply it again
            if (std::fabs(unreal::GetWidgetRenderOpacity(t.Object) - target) > 0.002f) unreal::SetWidgetRenderOpacity(t.Object, target);
            t.Applied = target;
        } else if (!want && t.Ours) {
            if (std::fabs(unreal::GetWidgetRenderOpacity(t.Object) - t.Applied) <= 0.002f) unreal::SetWidgetRenderOpacity(t.Object, t.Original > 0.0f ? t.Original : 1.0f);   // only when it is still what we set
            t.Ours = false;
        }
        if (t.Ours) { ++ours; if (t.Element < HudElementCount) ++hidden[t.Element]; }
    }
    m_oursCount = ours;
    if (m_lightWatch.load(std::memory_order_relaxed) && now >= m_lightNext) {   // round lights: read-only, 4 times a second at most
        m_lightNext = now + 250;
        int lit[2] = { -1, -1 }, nObj[2] = { 0, 0 }; std::string sig;
        for (const Tracked& t : m_tracked) {
            if (t.Element != 15) continue;
            const int s = t.Side == 1 ? 1 : 0; const auto vis = unreal::GetWidgetVisibility(t.Object); const float op = unreal::GetWidgetRenderOpacity(t.Object);
            const bool on = (vis == unreal::ESlateVisibility::Visible || vis == unreal::ESlateVisibility::SelfHitTestInvisible || vis == unreal::ESlateVisibility::HitTestInvisible) && op > 0.05f;
            ++nObj[s]; if (lit[s] < 0) lit[s] = 0; if (on) ++lit[s];
            sig += unreal::GetName(t.Object); sig += on ? ":1 " : ":0 "; char b[24]; snprintf(b, sizeof b, "v%d/%.2f ", static_cast<int>(vis), op); sig += b;
        }
        m_lightsLit[0].store(lit[0], std::memory_order_relaxed); m_lightsLit[1].store(lit[1], std::memory_order_relaxed);
        if (nObj[0] + nObj[1] > 0 && sig != m_lightSig) { m_lightSig = sig; LOG_F(INFO, "[lights] left %d lit of %d, right %d lit of %d | %s", lit[0], nObj[0], lit[1], nObj[1], sig.c_str()); }
    }
    for (int e = 0; e < HudElementCount; ++e) { m_found[e].store(found[e], std::memory_order_relaxed); m_hidden[e].store(hidden[e], std::memory_order_relaxed); }
    for (int i = 0; i < HudSlots; ++i) m_customFound[i].store(customFound[i], std::memory_order_relaxed);
    m_trackedCount.store(static_cast<int>(m_tracked.size()), std::memory_order_relaxed);
}

} // namespace t8e
