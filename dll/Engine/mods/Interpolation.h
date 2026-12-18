#pragma once
// Shows the camera, fighters and bones between the last two 60 Hz gameplay states.

#include <array>
#include <atomic>
#include <chrono>
#include <memory>
#include <mutex>

#include "Engine/game/Gameplay.h"
#include "Engine/game/GameThread.h"
#include "Engine/game/Unreal.h"
#include "Engine/mods/InterpolationHistory.h"
#include "Engine/mods/Mod.h"

namespace t8e {

class Interpolation : public Mod {
public:
    Interpolation(GameThread& gameThread, Gameplay& gameplay, void* doUpdateCamera,
                  void* setActorLocationAndRotation, void* performAnimationProcessing);
    const char* SettingsKey() const override { return "interp"; }
    bool Enabled() const { return m_enabled; }
    void SetEnabled(bool enabled);
    void Load(const YAML::Node& section) override;
    void Save(YAML::Node section) const override;

    // Per-character bone state (+0x260 / +0x2C0 in the original object).
    struct BoneTrack {
        std::mutex Lock; // fight-start reset (game thread) vs blending (animation worker threads)
        InterpolationHistory::Pose History;
    };

private:
    void OnFightStart();
    void InterpolateCamera(void* cameraManager);
    void InterpolateBones(BoneTrack& track, unreal::TArray<unreal::FTransform>& spaceBases, const void* mesh,
                          const void* animation, bool evaluated, Gameplay::VisualFrame frame); // FUN_1800244e0

    bool CharacterAlive(size_t side) const;
    bool MeshAlive(size_t side, const void* mesh) const;

    Gameplay& m_gameplay;
    std::shared_ptr<void> m_cameraHook;
    std::shared_ptr<void> m_actorHook;
    std::shared_ptr<void> m_boneHook;
    void EnsureHooks();
    void* m_doUpdateCamera = nullptr;
    void* m_setActorLocationAndRotation = nullptr;
    void* m_performAnimationProcessing = nullptr;
    bool m_hooked = false;
    std::atomic<bool> m_enabled { false };
    InterpolationHistory::Track m_camera;
    std::array<void*, 2> m_characters {};
    std::array<uint32_t, 2> m_characterSlots {}; // GObjects slots: an actor is alive while its slot still holds it
    std::array<InterpolationHistory::Track, 2> m_characterTracks;
    std::array<std::atomic<void*>, 2> m_meshes {}; // character skeletal mesh components (+0x258 / +0x2B8)
    std::array<std::atomic<uint32_t>, 2> m_meshSlots {};
    std::array<BoneTrack, 2> m_boneTracks;
    std::atomic<bool> m_rescan { false }; // a fighter or mesh went away: look them up again
    std::chrono::steady_clock::time_point m_lastRescan;
};

} // namespace t8e
