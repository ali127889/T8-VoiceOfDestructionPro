#pragma once
// Field of view and aspect ratio, set right before the projection matrix is computed.

#include <atomic>
#include <memory>

#include "Engine/game/GameThread.h"
#include "Engine/mods/Mod.h"

namespace t8e {

class FovChanger : public Mod {
public:
    FovChanger(GameThread& gameThread, void* calculateProjectionMatrixGivenView);
    const char* SettingsKey() const override { return "fov"; }
    void Load(const YAML::Node& section) override;
    void Save(YAML::Node section) const override;

    bool Available() const { return m_target != nullptr; }
    void SetEnabled(bool enabled);

public:   // the Engine & FPS tab reads and sets these directly
    void EnsureHook();
    void* m_target = nullptr;
    void ApplyAspectRatioConstraint();
    void ApplyPreserveYFOV();
    GameThread& m_gameThread;
    std::shared_ptr<void> m_hook;
    void SetFov(float fov);
    void SetAspectRatio(float ratio);
    std::atomic<bool> m_enabled { false };
    std::atomic<bool> m_unlockAspectRatio { false };
    bool m_preserveYFOV = false;
    std::atomic<float> m_wantedFOV { -1.0f };
    std::atomic<float> m_cameraAspectRatio { -1.0f };
    std::atomic<float> m_gameFov { 0.0f }; // what the game asked for last
    float m_fovInput = -1.0f;
    float m_aspectRatioInput = -1.0f;
};

} // namespace t8e
