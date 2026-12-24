#pragma once
// HUD ELEMENTS: hides single parts of the game's HUD (ranks, Tekken Prowess, win streaks, title plates ...), each for the left side, the right side or both.
// Same idea as "Hide All HUD Elements" (HudHider), but per element: the widgets are found by their design names, and made transparent (render opacity, nothing is removed).
// The UI (render thread) only writes small atomics; everything that touches the game's objects runs on the game thread. Nothing runs while nothing is wanted.

#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "Engine/game/GameThread.h"
#include "Engine/game/Gameplay.h"
#include "Engine/game/Unreal.h"

namespace t8e {

struct HudElementDef {
    const char* id;        // short name for the settings and the log
    const char* names[2][8]; // design names of the widgets: [left / right][up to 3], nullptr = unused
    bool sided;            // false: one widget for both players (the mask is only on / off)
    const char* patterns[5]; // names are guessed: a widget whose name CONTAINS one of these (any letter case) counts (nullptr = unused); not confirmed on a real game yet
};

constexpr int HudElementCount = 24;
constexpr int HudCustomCount = 60;     // the free name slots (the UI's "Other parts" tab); one more slot (index 60) is used by the 'Test' button
constexpr int HudSlots = HudCustomCount + 1;
extern const HudElementDef HudElementDefs[HudElementCount];

class HudElements {
public:
    HudElements(GameThread& gameThread, Gameplay& gameplay);

    // render thread (cheap, atomics only)
    void SetMaster(bool on) { m_master.store(on, std::memory_order_relaxed); }
    void SetLevel(int percentLeft) { m_level.store(percentLeft < 0 ? 0 : percentLeft > 90 ? 90 : percentLeft, std::memory_order_relaxed); }   // 0 = fully see-through (default), 25 / 50 = the part is only faded
    void SetMask(int element, int mask) { if (element >= 0 && element < HudElementCount) m_mask[element].store(mask & 3, std::memory_order_relaxed); }  // bit 0 = left, bit 1 = right
    void SetCustom(int slot, const std::string& name, bool on);
    int Found(int element) const { return element >= 0 && element < HudElementCount ? m_found[element].load(std::memory_order_relaxed) : 0; }
    int HiddenNow(int element) const { return element >= 0 && element < HudElementCount ? m_hidden[element].load(std::memory_order_relaxed) : 0; }
    // round lights (read only): how many lights of each player are lit; -1 = not known. Only watched while SetLightWatch(true) (an online match is open); written to the engine log whenever it changes
    void SetLightWatch(bool on) { m_lightWatch.store(on, std::memory_order_relaxed); }
    int LightsLit(int side) const { return side >= 0 && side < 2 ? m_lightsLit[side].load(std::memory_order_relaxed) : -1; }
    int CustomFound(int slot) const { return slot >= 0 && slot < HudSlots ? m_customFound[slot].load(std::memory_order_relaxed) : 0; }
    // "Check names": one look through the game's widgets (also while nothing is hidden). Seen() says which design names exist in the game right now.
    void RequestCheck() { m_checkPending.store(true); m_checkBusy.store(true); }
    bool CheckBusy() const { return m_checkBusy.load(std::memory_order_relaxed); }
    int Seen(int element, int side) const { return element >= 0 && element < HudElementCount && side >= 0 && side < 2 ? m_seen[element][side].load(std::memory_order_relaxed) : 0; }
    int TrackedCount() const { return m_trackedCount.load(std::memory_order_relaxed); }
    int ScanPasses() const { return m_passes.load(std::memory_order_relaxed); }
    int LastPassMs() const { return m_lastPassMs.load(std::memory_order_relaxed); }
    // "Find widgets": looks for widgets whose name contains the text (a few hundred thousand objects, in slices, only when asked)
    void Find(const std::string& text);   // text '*' lists every widget name once (up to 6000): used to write the names into the log
    void TestHide(const std::string& name);   // hides the part with this exact name for about 6 seconds, to see what it is
    unsigned FindGen() const { return m_findGen.load(std::memory_order_relaxed); }
    bool FindBusy() const { return m_findBusy.load(std::memory_order_relaxed); }
    std::vector<std::string> FindResults();

private:
    struct Tracked { unreal::UObject* Object; uint32_t Index; int Element; int Side; float Original; float Applied; bool Ours; uint64_t FirstSeen; };
    void Update();   // game thread
    void RebuildNames();
    bool WantHidden(const Tracked& t, bool master) const;
    bool IsWidgetClass(unreal::UClass* cls);

    std::atomic<bool> m_master { false };
    std::atomic<int> m_level { 0 };
    std::atomic<int> m_mask[HudElementCount] {};
    std::atomic<int> m_found[HudElementCount] {}, m_hidden[HudElementCount] {}, m_customFound[HudSlots] {};
    std::atomic<int> m_trackedCount { 0 }, m_passes { 0 }, m_lastPassMs { 0 };
    std::atomic<int> m_seen[HudElementCount][2] {};
    std::atomic<bool> m_checkPending { false }, m_checkBusy { false };
    std::mutex m_mutex;                       // custom names and the find request
    std::string m_customName[HudSlots];
    std::atomic<bool> m_customOn[HudSlots] {};
    std::atomic<uint32_t> m_namesVersion { 1 };
    std::atomic<unsigned> m_findGen { 0 }; std::atomic<uint64_t> m_testUntil { 0 }; std::unordered_set<std::string> m_findSeen;
    std::string m_findText; std::vector<std::string> m_findResults; std::atomic<bool> m_findPending { false }, m_findBusy { false };

    // game thread only
    struct NameHit { int Element; int Side; };
    std::string m_patLower[HudElementCount][5];
    std::unordered_map<std::string, NameHit> m_names; uint32_t m_namesBuilt = 0;
    std::unordered_map<unreal::UClass*, bool> m_widgetClasses;
    unreal::UClass* m_widgetClass = nullptr;
    std::vector<Tracked> m_tracked;
    uint32_t m_cursor = 0; uint64_t m_lastRun = 0, m_passStart = 0;
    uint32_t m_findCursor = 0; std::string m_findLower; std::vector<std::string> m_findTmp;
    int m_oursCount = 0;
    std::atomic<bool> m_lightWatch { false }; std::atomic<int> m_lightsLit[2] { -1, -1 }; uint64_t m_lightNext = 0, m_lightScanNext = 0; std::string m_lightSig;
};

} // namespace t8e
