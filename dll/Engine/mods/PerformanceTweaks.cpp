#include "Engine/mods/PerformanceTweaks.h"

#include <algorithm>

#include "Engine/core/Log.h"
#include "Engine/core/Memory.h"
#include "Engine/core/Yaml.h"
#include "Engine/game/Unreal.h"

namespace t8e {

using unreal::Field;
using unreal::ObjectsOf;

constexpr uintptr_t SkeletalMeshClothFlags = 0xAAA;  // |= 4

constexpr uint32_t ScanSlice = 4096;

PerformanceTweaks::PerformanceTweaks(GameThread& gameThread, Gameplay& gameplay, ShowFlags& showFlags, void* staticLoadObject)
    : m_gameThread(gameThread), m_gameplay(gameplay), m_showFlags(showFlags), m_staticLoadObject(staticLoadObject),
      m_meshScanner({ "MeshComponent" })
{
    gameplay.FightStart.Connect([this] { ApplyAtFightStart(); });
    gameplay.Frame.Connect([this](double) { Update(); });
}

void PerformanceTweaks::Load(const YAML::Node& section)
{
    m_simplifiedStage = Get(section, "ShouldCreateSimplifiedStage", false);
    m_defaultMaterials = Get(section, "ShouldReplaceAllMaterialsWithDefaultMaterial", false);
    m_disableAllLights = Get(section, "ShouldDisableAllLights", false);
    m_disableClothPhysics = Get(section, "ShouldDisableClothPhysics", false);
    m_disableEffects = Get(section, "ShouldDisableEffects", false);
    m_disableCameraShakes = Get(section, "ShouldDisableCameraShakes", false);
}

void PerformanceTweaks::Save(YAML::Node section) const
{
    section["ShouldCreateSimplifiedStage"] = m_simplifiedStage;
    section["ShouldReplaceAllMaterialsWithDefaultMaterial"] = m_defaultMaterials.load();
    section["ShouldDisableAllLights"] = m_disableAllLights;
    section["ShouldDisableClothPhysics"] = m_disableClothPhysics;
    section["ShouldDisableEffects"] = m_disableEffects.load();
    section["ShouldDisableCameraShakes"] = m_disableCameraShakes;
}

bool PerformanceTweaks::FindDefaultMaterial()
{
    if (m_material && unreal::IsAlive(m_material, m_materialIndex))
        return true;
    m_material = nullptr;
    if (!m_staticLoadObject || m_materialMissing)
        return false;
    using StaticLoadObjectFn = void* (*)(void* cls, void* outer, const wchar_t* name, const wchar_t* file, uint32_t flags,
                                         void* sandbox, bool reconcile, void* context);
    for (const wchar_t* name : { L"/Engine/EngineMaterials/DefaultMaterial.DefaultMaterial",
                                 L"/Engine/EngineMaterials/WorldGridMaterial.WorldGridMaterial" })
        if (!m_material)
            m_material = reinterpret_cast<StaticLoadObjectFn>(m_staticLoadObject)(unreal::FindClass("Material"), nullptr, name,
                                                                                 nullptr, 0, nullptr, true, nullptr);
    m_materialMissing = !m_material;
    if (m_materialMissing) {
        LOG_F(WARNING, "The engine's default material could not be loaded");
        return false;
    }
    m_materialIndex = Field<uint32_t>(m_material, unreal::Offsets::InternalIndex);
    return true;
}

void PerformanceTweaks::ReplaceMaterials(unreal::UObject* mesh, uint32_t index)
{
    constexpr int MaxSlots = 256;
    for (int slot = 0, n = (std::min)(unreal::GetNumMaterials(mesh), MaxSlots); slot < n; ++slot) {
        unreal::UObject* current = unreal::GetMaterial(mesh, slot);
        if (current == m_material)
            continue;
        m_replaced[{ mesh, slot }] = { index, current,
                                       current ? Field<uint32_t>(current, unreal::Offsets::InternalIndex) : 0 };
        unreal::SetMaterial(mesh, slot, m_material);
    }
}

void PerformanceTweaks::RestoreMaterials()
{
    const unreal::UClass* materialClass = unreal::FindClass("MaterialInterface");
    int restored = 0;
    for (const auto& [key, replaced] : m_replaced) {
        if (!unreal::IsAlive(key.first, replaced.ComponentIndex))
            continue;
        const bool usable = unreal::IsAlive(replaced.Original, replaced.OriginalIndex)
                            && !unreal::IsTemplateOrDying(replaced.Original) && unreal::IsA(replaced.Original, materialClass);
        unreal::SetMaterial(key.first, key.second, usable ? replaced.Original : nullptr); // null = the mesh's own
        ++restored;
    }
    LOG_F(INFO, "Default materials off: restored %d of %zu", restored, m_replaced.size());
    m_replaced.clear();
}

void PerformanceTweaks::Update()
{
    const bool inFight = m_gameplay.PlayersValidCached();

    // Particles draw nothing; destroying the effect managers as the original does missed most and broke quick select.
    const bool hideEffects = m_disableEffects && inFight;
    if (hideEffects || m_effectsHidden)
        m_showFlags.ForceOff("Particles", hideEffects);
    if (hideEffects != m_effectsHidden)
        LOG_F(INFO, "Effects %s", hideEffects ? "hidden" : "shown");
    m_effectsHidden = hideEffects;

    const void* world = unreal::GetWorld();
    const bool newWorld = world != m_world;
    m_world = world;
    const bool replace = m_defaultMaterials && inFight && FindDefaultMaterial();
    if (replace) {
        if (newWorld)
            m_replaced.clear();
        auto visit = [this](unreal::UObject* mesh, uint32_t index, size_t) { ReplaceMaterials(mesh, index); };
        if (!m_replacing || newWorld) {
            m_meshScanner.FullPass(visit);
            LOG_F(INFO, "Default materials on: replaced %zu", m_replaced.size());
        } else {
            m_meshScanner.Step(ScanSlice, visit);
            constexpr uint32_t PruneFrames = 600;
            if (++m_frame % PruneFrames == 0)
                std::erase_if(m_replaced, [](const auto& r) { return !unreal::IsAlive(r.first.first, r.second.ComponentIndex); });
        }
    } else if (m_replacing) {
        RestoreMaterials();
    }
    m_replacing = replace;
    m_replacedCount = static_cast<int>(m_replaced.size());
}

void PerformanceTweaks::ApplyAtFightStart()
{
    auto destroyAll = [](const char* className) {
        for (void* actor : ObjectsOf(className))
            if (IsReadable(actor, 0x298) && (Field<uint8_t>(actor, 0xB) & 0x30) == 0)
                unreal::DestroyActor(actor);
    };

    if (m_disableCameraShakes)
        m_gameThread.Run([destroyAll] { destroyAll("PolarisDramaManager"); });

    if (m_disableAllLights)
        m_gameThread.Run([] {
            for (void* light : ObjectsOf("LightComponent"))
                unreal::SetVisibility(light, false, true);
        });

    if (m_disableClothPhysics)
        m_gameThread.Run([] {
            for (void* mesh : ObjectsOf("SkeletalMeshComponent")) {
                Field<uint8_t>(mesh, SkeletalMeshClothFlags) |= 4;
                unreal::SuspendClothingSimulation(mesh);
                unreal::SetAllBodiesSimulatePhysics(mesh, false);
            }
        });

    if (m_simplifiedStage)
        LOG_F(WARNING, "Simplified stages are not reconstructed (geometry tables were not recovered).");
}

} // namespace t8e
