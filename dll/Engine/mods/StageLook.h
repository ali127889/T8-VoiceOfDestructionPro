#pragma once
// STAGE LOOK: changes how the stage looks while a fight runs (light colour and brightness, fog thickness and colour). Visual only:
// it never touches floors, walls, fighters or anything the fight is calculated from. The Blueprint of a stage may set its own values
// again, so the look is applied again every few frames. Everything is put back when the look is switched off or the stage unloads.
// The scan and the changes run on the game thread (Gameplay::Frame, only while a fight / warm-up is running).

#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <vector>

#include "Engine/game/Gameplay.h"
#include "Engine/game/ObjectScanner.h"
#include "Engine/game/Unreal.h"

namespace t8e {

class StageLook {
public:
    struct Params {
        bool active = false;
        float tint[3] = { 1.0f, 1.0f, 1.0f };   // multiplies each light's own colour
        float bright = 1.0f;                     // multiplies each light's own brightness
        float fog = 1.0f;                        // multiplies the fog thickness
        bool fogColorOn = false;
        float fogColor[3] = { 0.5f, 0.5f, 0.5f };
        int fx = 0;           // moving effect: 0 none, 1 pulse, 2 flicker, 3 colour cycle
        float fxAmt = 0.3f;   // strength 0.05 .. 0.8
        int fxSpd = 1;        // 0 slow, 1 medium, 2 fast
    };

    explicit StageLook(Gameplay& gameplay);
    void Set(const Params& params); // any thread
    std::string Status() const;     // any thread: one short line

private:
    struct Light {
        unreal::UObject* Object;
        uint32_t Index;
        bool Sky;
        unreal::FLinearColor Color;
        float Intensity;
    };
    struct Fog {
        unreal::UObject* Object;
        uint32_t Index;
        float Density;
    };

    void Update(); // game thread, every rendered frame
    void Visit(unreal::UObject* object, uint32_t index, size_t which);
    void Apply(const Params& params);
    void Restore();

    Gameplay& m_gameplay;
    std::mutex m_mutex;
    Params m_params;
    std::atomic<bool> m_wanted { false };
    std::atomic<uint32_t> m_version { 0 };
    std::atomic<int> m_lightCount { 0 }, m_fogCount { 0 };

    ObjectScanner m_scanner; // everything below belongs to the game thread
    std::vector<Light> m_lights;
    std::vector<Fog> m_fogs;
    const void* m_world = nullptr;
    bool m_applied = false;
    uint32_t m_appliedVersion = 0;
    uint32_t m_frame = 0;
    uint64_t m_lastFxMs = 0, m_flickMs = 0; float m_flick = 1.0f; uint32_t m_rng = 2463534242u;   // the moving effect: last write, last flicker step
    bool m_passDone = false;
    uint32_t m_passSteps = 0;
    int m_intensityOffset = -1, m_skyIntensityOffset = -1, m_densityOffset = -1;
    bool m_offsetsLooked = false;
    bool m_logged = false;
};

} // namespace t8e
