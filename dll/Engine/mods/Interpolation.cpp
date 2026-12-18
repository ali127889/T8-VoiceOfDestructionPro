#include "Engine/mods/Interpolation.h"

#include <algorithm>
#include <cmath>
#include <mutex>

#include "Engine/core/Diagnostics.h"
#include "Engine/core/Hook.h"
#include "Engine/core/Log.h"
#include "Engine/core/Memory.h"
#include "Engine/core/Yaml.h"

namespace t8e {

using unreal::Field;
using unreal::FRotator;
using unreal::FVector;
namespace Offsets = unreal::Offsets;
namespace Diag = Diagnostics;

using unreal::FTransform;
using CameraHook = Hook<void(void* cameraManager, float deltaTime), 11>;
// bool AActor::SetActorLocationAndRotation(FVector, FRotator, bool, FHitResult*, ETeleportType)
using ActorHook = Hook<bool(void* actor, FVector location, FRotator rotation, bool sweep, void* hit, uint8_t teleport), 2>;
// void USkeletalMeshComponent::PerformAnimationProcessing(...)
using BoneHook = Hook<void(void* component, void* skeletalMesh, void* animInstance, bool evaluate,
                           unreal::TArray<FTransform>* spaceBases, unreal::TArray<FTransform>* boneSpaceTransforms,
                           FVector* rootBoneTranslation, void* curve, void* attributes),
                      3>;

using InterpolationHistory::Finite;
using InterpolationHistory::Sample;

Interpolation::Interpolation(GameThread& gameThread, Gameplay& gameplay, void* doUpdateCamera,
                             void* setActorLocationAndRotation, void* performAnimationProcessing)
    : m_gameplay(gameplay)
{
    gameplay.FightStart.Connect([this, &gameThread] { gameThread.Run([this] { OnFightStart(); }); });
    gameplay.GameplayStep.Connect([this] { // game thread
        const auto now = std::chrono::steady_clock::now();
        if (m_rescan.load(std::memory_order_relaxed) && now - m_lastRescan >= std::chrono::seconds(1)) {
            m_lastRescan = now;
            OnFightStart();
        }
    });

    m_doUpdateCamera = doUpdateCamera;
    m_setActorLocationAndRotation = setActorLocationAndRotation;
    m_performAnimationProcessing = performAnimationProcessing;
}

// The three game functions are only hooked once the interpolation is switched on for the first time.
void Interpolation::EnsureHooks()
{
    if (m_hooked)
        return;
    m_hooked = true;
    void* doUpdateCamera = m_doUpdateCamera;
    void* setActorLocationAndRotation = m_setActorLocationAndRotation;
    void* performAnimationProcessing = m_performAnimationProcessing;
    if (doUpdateCamera)
        m_cameraHook = std::make_shared<CameraHook>(doUpdateCamera,
                                                    [this](CameraHook::Function original, void* manager, float dt) {
                                                        original(manager, dt);
                                                        if (m_enabled) {
                                                            Diag::ScopedCost cost(Diag::Cost::Camera);
                                                            InterpolateCamera(manager);
                                                        }
                                                    });

    if (setActorLocationAndRotation)
        m_actorHook = std::make_shared<ActorHook>(
            setActorLocationAndRotation,
            [this](ActorHook::Function original, void* actor, FVector location, FRotator rotation, bool sweep, void* hit,
                   uint8_t teleport) {
                {
                    Diag::ScopedCost cost(Diag::Cost::Actors); // overlay work only, not the game's original
                    const auto frame = m_gameplay.Visual();
                    for (size_t i = 0; m_enabled && frame.Tick != 0 && i < m_characters.size(); ++i) {
                        if (actor != m_characters[i])
                            continue;
                        InterpolationHistory::Track& track = m_characterTracks[i];
                        if (!CharacterAlive(i)) { // freed; this address now belongs to another object
                            m_characters[i] = nullptr;
                            track.Tick = 0;
                            m_rescan = true;
                            continue;
                        }
                        // Sweeps, physics resets and bad values are left to the game; history restarts.
                        if (sweep || teleport == 2 /*ETeleportType::ResetPhysics*/ || !Finite(location)
                            || !Finite(rotation)) {
                            track.Tick = 0;
                            continue;
                        }
                        Sample(track, frame, location, rotation);
                        if (Diag::IsEnabled())
                            Diag::Fps().ActorInterpolations++;
                    }
                }
                return original(actor, location, rotation, sweep, hit, teleport);
            });

    // 0x180024480 is a post-listener: the engine has just evaluated the new pose into OutSpaceBases.
    if (performAnimationProcessing)
        m_boneHook = std::make_shared<BoneHook>(
            performAnimationProcessing,
            [this](BoneHook::Function original, void* component, void* mesh, void* anim, bool evaluate,
                   unreal::TArray<FTransform>* spaceBases, unreal::TArray<FTransform>* boneSpace, FVector* root,
                   void* curve, void* attributes) {
                const auto start = m_gameplay.Visual();
                original(component, mesh, anim, evaluate, spaceBases, boneSpace, root, curve, attributes);
                if (Diag::IsEnabled())
                    Diag::Fps().BoneHookCalls++;
                Diag::ScopedCost cost(Diag::Cost::Bones);
                if (!m_enabled || !component || !spaceBases)
                    return;
                for (size_t i = 0; i < m_meshes.size(); ++i)
                    if (component == m_meshes[i].load()) {
                        if (!MeshAlive(i, component)) {
                            m_rescan = true;
                            return;
                        }
                        // A step that finished during this evaluation makes the pose belong to neither tick.
                        const auto frame = m_gameplay.Visual();
                        if (m_gameplay.PlayersValidCached() && frame.Tick == start.Tick) // FUN_180070310
                            InterpolateBones(m_boneTracks[i], *spaceBases, mesh, anim, evaluate, frame);
                        return;
                    }
            });
}

void Interpolation::SetEnabled(bool enabled)
{
    if (enabled)
        EnsureHooks();
    if (enabled && !m_enabled)
        m_rescan = true; // look the fighters up again
    m_enabled = enabled;
}

// 0x180023e90: the camera cache POV is written after DoUpdateCamera.
void Interpolation::InterpolateCamera(void* manager)
{
    if (!IsReadable(manager, Offsets::CameraCachePOVRotation + sizeof(FRotator)) || unreal::IsGamePaused())
        return;
    FVector& location = Field<FVector>(manager, Offsets::CameraCachePOVLocation);
    FRotator& rotation = Field<FRotator>(manager, Offsets::CameraCachePOVRotation);
    const auto frame = m_gameplay.Visual();
    if (frame.Tick == 0 || !Finite(location) || !Finite(rotation)) {
        m_camera.Tick = 0;
        return;
    }
    Sample(m_camera, frame, location, rotation);
    if (Diag::IsEnabled())
        Diag::Fps().CameraInterpolations++;
}

// FUN_1800244e0
void Interpolation::InterpolateBones(BoneTrack& track, unreal::TArray<FTransform>& spaceBases, const void* mesh,
                                     const void* animation, bool evaluated, Gameplay::VisualFrame frame)
{
    const int count = spaceBases.Num;
    if (count <= 0 || !spaceBases.Data || !IsReadable(spaceBases.Data, count * sizeof(FTransform)))
        return;
    std::lock_guard lock(track.Lock);
    if (InterpolationHistory::UpdatePose(track.History, spaceBases.Data, count, mesh, animation, evaluated, frame)
        && Diag::IsEnabled()) {
        Diag::Fps().BoneBlends++;
        Diag::Fps().BoneCount = count;
    }
}

// PolarisCharacterActor::GetMeshComponent (FUN_180077170), called through ProcessEvent.
static void* GetMeshComponent(void* character)
{
    struct {
        void* ReturnValue;
    } params { nullptr };
    static unreal::FunctionRef ref { "PolarisCharacterActor", "GetMeshComponent" };
    unreal::CallFunction(character, ref, &params);
    return params.ReturnValue;
}

// FUN_180024a10
bool Interpolation::CharacterAlive(size_t side) const
{
    return m_characters[side] && unreal::ObjectAt(m_characterSlots[side]) == m_characters[side];
}

bool Interpolation::MeshAlive(size_t side, const void* mesh) const
{
    return unreal::ObjectAt(m_meshSlots[side].load(std::memory_order_relaxed)) == mesh;
}

// Also runs when a fighter or mesh disappeared mid-match (m_rescan).
void Interpolation::OnFightStart()
{
    m_rescan = false;
    m_camera = {};
    m_characterTracks = {};
    m_characters = {};
    for (auto& mesh : m_meshes)
        mesh = nullptr;

    for (void* actor : unreal::GetAllObjectsOfClass(unreal::FindClass("PolarisCharacterActor"))) {
        if (!IsReadable(actor, Offsets::PolarisCharacterSide + 4))
            continue;
        const int side = Field<int>(actor, Offsets::PolarisCharacterSide);
        if (side != 0 && side != 1)
            continue;
        m_characters[side] = actor;
        m_characterSlots[side] = Field<uint32_t>(actor, Offsets::InternalIndex);
        void* mesh = GetMeshComponent(actor);
        if (mesh)
            m_meshSlots[side] = Field<uint32_t>(mesh, Offsets::InternalIndex);

        BoneTrack& track = m_boneTracks[side];
        std::lock_guard lock(track.Lock);
        track.History = {}; // the first fresh pose restarts the history
        m_meshes[side] = mesh;
    }
    if (Diag::IsEnabled())
        LOG_F(INFO, "[fps-diag] fight start: P1 actor %p mesh %p, P2 actor %p mesh %p", m_characters[0],
              m_meshes[0].load(), m_characters[1], m_meshes[1].load());
}

void Interpolation::Load(const YAML::Node& section)
{
    SetEnabled(Get(section, "Enabled", false));
}

void Interpolation::Save(YAML::Node section) const
{
    section["Enabled"] = m_enabled;
}

} // namespace t8e
