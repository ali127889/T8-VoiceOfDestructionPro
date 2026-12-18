#pragma once
// Brings back the "~" Unreal console.

#include "Engine/game/GameThread.h"
#include "Engine/mods/Mod.h"

namespace t8e {

class Console : public Mod {
public:
    explicit Console(GameThread& gameThread);
    const char* SettingsKey() const override { return "console"; }
    void Load(const YAML::Node& section) override;
    void Save(YAML::Node section) const override;

public:   // the Engine & FPS tab reads and sets these directly
    void SetEnabled(bool enabled);
    GameThread& m_gameThread;
    bool m_enabled = false;
};

} // namespace t8e
