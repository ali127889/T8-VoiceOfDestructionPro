#pragma once
// VISUAL EFFECTS (v0.68_254): lists the game's own particle effects (Niagara components) that start during a fight, and changes the ones the user chose:
// hide, size, a colour or a number of the effect's own settings. Off until the master switch in the HIT EFFECTS chapter is ticked; the settings and the lists
// are in dll/VfxCore.h. Game thread only. Everything it changes is put back when the switch goes off, a rule is removed, the effect stops or the fight ends.
#include <cstdint>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>

#include "Engine/game/Gameplay.h"
#include "Engine/game/ObjectScanner.h"
#include "Engine/game/Unreal.h"
#include "VfxCore.h"

namespace t8e {

class EffectControl {
public:
    explicit EffectControl(Gameplay& gameplay);
    ~EffectControl();

private:
    struct Comp {
        unreal::UObject* Object = nullptr;
        uint32_t Index = 0;
        std::string Name;     // the effect (its Niagara system)
        std::string Owner;    // "class:name" of what it belongs to
        int Side = -1;        // 0 / 1 when it belongs to a fighter
        bool WasActive = false;
        bool HasRule = false;
        uint32_t RuleVer = 0;
        bool Hidden = false, Scaled = false, HasOrig = false;
        uint64_t InactiveAt = 0;   // when the part went quiet while hidden (it stays hidden a moment)
        bool RenderOff = false;   // rendering was switched off by "hide"
        bool Killed = false;      // already stopped by a "stop it" rule for this run of the effect
        bool ParamsDone = false;  // colour / number were already given for this run of the effect
        bool Seen = false;        // asked at least once
        double Orig[3] = { 1, 1, 1 };
    };
    void Update();
    void Clear();                         // forget everything (new world, switch off)
    void ReleaseAll();                    // put back what was changed
    void Release(Comp& c);
    void Add(unreal::UObject* object, uint32_t index);
    void Describe(const std::string& name);
    void ResolveOffsets();
    bool IsActiveNow(Comp& c);
    uint64_t MakeName(const std::string& text);
    void Apply(Comp& c, const vfx::Rule& r);

    Gameplay& m_gameplay;
    ObjectScanner m_scanner;
    std::vector<Comp> m_comps;
    std::unordered_map<uint32_t, size_t> m_byIndex;
    std::unordered_map<std::string, uint64_t> m_names;
    const void* m_world = nullptr;
    int m_assetOffset = -1, m_scaleOffset = -1;
    bool m_resolved = false, m_active = false, m_loggedProps = false;
    uint32_t m_cursor = 0, m_frame = 0, m_seenVer = 0, m_ruleVer = 1;
    bool m_wantRules = false;
    std::map<std::string, vfx::Rule> m_rules;   // a copy of the user's rules (loose changes + moves that are on), re-read when they change
    std::map<std::string, int> m_appliedLog;    // how many "changed" lines were written per effect (the first few only)
    uint64_t m_activeSince = 0;                 // when watching started (effects already running then are not counted as "started")
    std::string ReadAssetName(unreal::UObject* object);   // the effect (Niagara system) a part plays, "" when not known
    static void SetRendering(Comp& c, bool on);
    static void StopNow(Comp& c);
};

} // namespace t8e
