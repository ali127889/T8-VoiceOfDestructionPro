#include "Engine/mods/FovChanger.h"

#include <algorithm>

#include "Engine/core/Hook.h"
#include "Engine/core/Yaml.h"
#include "Engine/game/Unreal.h"

namespace t8e {

namespace Offsets = unreal::Offsets;

using ProjectionHook = Hook<void(void* viewInfo, uint8_t aspectRatioAxisConstraint, void*, void*), 5>;
constexpr uintptr_t ViewInfoFOV = 0x30;
constexpr uintptr_t ViewInfoAspectRatio = 0x48;
constexpr float MinFov = 5.0f, MaxFov = 500.0f;   // the menu limits this to 200 unless 'unlimited' is ticked
constexpr uintptr_t ViewInfoConstrainFlags = 0x4C; // bit 0 = bConstrainAspectRatio

FovChanger::FovChanger(GameThread& gameThread, void* calculateProjectionMatrixGivenView)
    : m_gameThread(gameThread), m_target(calculateProjectionMatrixGivenView)
{
}

// The camera function is only hooked once the field of view is switched on for the first time.
void FovChanger::SetEnabled(bool enabled)
{
    if (enabled)
        EnsureHook();
    m_enabled = enabled && m_hook != nullptr;
}

void FovChanger::EnsureHook()
{
    if (m_hook || !m_target)
        return;
    void* calculateProjectionMatrixGivenView = m_target;
    m_hook = std::make_shared<ProjectionHook>(
        calculateProjectionMatrixGivenView,
        [this](ProjectionHook::Function original, void* view, uint8_t constraint, void* a, void* b) {
            float& fov = unreal::Field<float>(view, ViewInfoFOV);
            float& aspectRatio = unreal::Field<float>(view, ViewInfoAspectRatio);
            uint8_t& flags = unreal::Field<uint8_t>(view, ViewInfoConstrainFlags);
            const float gameFov = fov, gameAspectRatio = aspectRatio;
            const uint8_t gameFlags = flags;
            m_gameFov = gameFov;
            if (m_enabled) { // 0x180021d20
                if (const float wanted = m_wantedFOV; wanted > 0.0f)
                    fov = wanted;
                if (const float wanted = m_cameraAspectRatio; wanted > 0.0f) {
                    aspectRatio = wanted;
                    flags |= 1; // the engine ignores the ratio of an unconstrained camera
                }
                if (m_unlockAspectRatio)
                    flags &= ~1;
            }
            original(view, constraint, a, b);
            fov = gameFov; // some callers keep the view
            aspectRatio = gameAspectRatio;
            flags = gameFlags;
        });
}

void FovChanger::Load(const YAML::Node& section)
{
    m_preserveYFOV = Get(section, "PreserveYFOV", false);
    m_unlockAspectRatio = Get(section, "UnlockAspectRatio", false);
    SetFov(Get(section, "WantedFOV", -1.0f));
    SetAspectRatio(Get(section, "CameraAspectRatio", -1.0f));
    SetEnabled(Get(section, "IsEnabled", false));
    if (m_unlockAspectRatio)
        ApplyAspectRatioConstraint();
    if (m_preserveYFOV)
        ApplyPreserveYFOV();
}

void FovChanger::Save(YAML::Node section) const
{
    section["IsEnabled"] = m_enabled.load();
    section["PreserveYFOV"] = m_preserveYFOV;
    section["UnlockAspectRatio"] = m_unlockAspectRatio.load();
    section["CameraAspectRatio"] = m_cameraAspectRatio.load();
    section["WantedFOV"] = m_wantedFOV.load();
}

// Anything not positive means "leave it to the game".
void FovChanger::SetFov(float fov)
{
    m_wantedFOV = m_fovInput = fov > 0.0f ? std::clamp(fov, MinFov, MaxFov) : -1.0f;
}

void FovChanger::SetAspectRatio(float ratio)
{
    m_cameraAspectRatio = m_aspectRatioInput = ratio > 0.0f ? std::clamp(ratio, 0.5f, 10.0f) : -1.0f;
}

// "Black bars fix": UCameraComponent::SetConstraintAspectRatio(!unlock) on every camera.
void FovChanger::ApplyAspectRatioConstraint()
{
    m_gameThread.Run([constrain = !m_unlockAspectRatio.load()] {
        for (void* camera : unreal::GetAllObjectsOfClass(unreal::FindClass("CameraComponent")))
            unreal::SetConstraintAspectRatio(camera, constrain);
    });
}

// ULocalPlayer::AspectRatioAxisConstraint: 0 = MaintainYFOV, 1 = MaintainXFOV.
void FovChanger::ApplyPreserveYFOV()
{
    m_gameThread.Run([value = static_cast<uint8_t>(!m_preserveYFOV)] {
        for (void* player : unreal::GetAllObjectsOfClass(unreal::FindClass("LocalPlayer")))
            unreal::Field<uint8_t>(player, Offsets::LocalPlayerAspectRatioAxisConstraint) = value;
    });
}

} // namespace t8e
