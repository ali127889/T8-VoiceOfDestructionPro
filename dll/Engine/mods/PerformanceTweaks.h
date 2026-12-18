#pragma once
// Default materials, no effects and similar tweaks, kept applied during fights and undone when turned off.

#include <atomic>
#include <map>
#include <utility>

#include "Engine/game/Gameplay.h"
#include "Engine/game/GameThread.h"
#include "Engine/game/ObjectScanner.h"
#include "Engine/mods/Mod.h"
#include "Engine/mods/ShowFlags.h"

namespace t8e {

class PerformanceTweaks : public Mod {
public:
    PerformanceTweaks(GameThread& gameThread, Gameplay& gameplay, ShowFlags& showFlags, void* staticLoadObject);
    const char* SettingsKey() const override { return "perf"; }
    void Load(const YAML::Node& section) override;
    void Save(YAML::Node section) const override;

public:   // the Engine & FPS tab reads and sets these directly
    struct ReplacedMaterial {
        uint32_t ComponentIndex; // GObjects slots, to tell whether the objects still exist
        unreal::UObject* Original;
        uint32_t OriginalIndex;
    };

    void ApplyAtFightStart();
    void Update(); // game thread, every rendered frame
    bool FindDefaultMaterial();
    void ReplaceMaterials(unreal::UObject* mesh, uint32_t index);
    void RestoreMaterials();

    GameThread& m_gameThread;
    Gameplay& m_gameplay;
    ShowFlags& m_showFlags;
    void* m_staticLoadObject;
    bool m_simplifiedStage = false;
    std::atomic<bool> m_defaultMaterials { false };
    bool m_disableAllLights = false;
    bool m_disableClothPhysics = false;
    std::atomic<bool> m_disableEffects { false };
    bool m_disableCameraShakes = false;

    ObjectScanner m_meshScanner; // everything below belongs to the game thread
    std::map<std::pair<unreal::UObject*, int>, ReplacedMaterial> m_replaced; // (mesh, material slot)
    unreal::UObject* m_material = nullptr;
    uint32_t m_materialIndex = 0;
    bool m_materialMissing = false;
    bool m_replacing = false;
    uint32_t m_frame = 0;
    const void* m_world = nullptr;
    std::atomic<int> m_replacedCount { 0 };
    std::atomic<bool> m_effectsHidden { false };
};

} // namespace t8e
