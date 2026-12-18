#pragma once
// Character lights (hidden or recoloured) and every other light (hidden), kept that way during fights.

#include <atomic>
#include <cstdint>
#include <mutex>
#include <vector>

#include "Engine/game/Gameplay.h"
#include "Engine/game/ObjectScanner.h"
#include "Engine/game/Unreal.h"

namespace t8e {

class Lights {
public:
    explicit Lights(Gameplay& gameplay);
    void SetCharacterHidden(bool hidden) { m_wantHidden = hidden; }
    void SetWaterOff(bool off) { m_wantWaterOff = off; } // character lights on water and other translucent materials
    void SetOthersHidden(bool hidden) { m_wantOthersHidden = hidden; }
    void SetCharacterColor(bool enabled, const unreal::FLinearColor& color);
    int ControllerCount() const { return m_controllerCount; } // in the current fight

private:
    struct Light {
        unreal::UObject* Object;
        uint32_t Index;
        unreal::FLinearColor Original;
        uint8_t Channels = 0; // bits 0..2, while hidden
        bool WaterOff = false; // we stopped it reaching translucent materials
    };
    struct ColorArray {
        int Offset;
        std::vector<unreal::FLinearColor> Original;
    };
    struct Controller { // one BP_CharacterLightController_C
        unreal::UObject* Object;
        uint32_t Index;
        std::vector<Light> Parts;
        std::vector<ColorArray> Arrays;
        bool Hidden = false;
        bool Colored = false;
    };

    void Update(); // game thread, every rendered frame
    void Visit(unreal::UObject* object, uint32_t index, size_t which);
    void AddController(unreal::UObject* object, uint32_t index);
    void UpdateController(Controller& controller, bool hidden, bool waterOff, bool colored, const unreal::FLinearColor& color);
    void ShowOthers();

    Gameplay& m_gameplay;
    std::atomic<bool> m_wantHidden { false }, m_wantOthersHidden { false }, m_wantWaterOff { false }, m_wantColor { false };
    std::mutex m_colorMutex;
    unreal::FLinearColor m_color;
    std::atomic<int> m_controllerCount { 0 };

    ObjectScanner m_scanner; // everything below belongs to the game thread
    std::vector<Controller> m_controllers;
    std::vector<Light> m_hiddenOthers;
    const void* m_world = nullptr;
    int m_channelsOffset = -1, m_translucentOffset = -1; // in LightComponent
    bool m_active = false;
    bool m_hidingOthers = false;
};

} // namespace t8e
