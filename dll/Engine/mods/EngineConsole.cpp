#include "Engine/mods/Console.h"

#include "Engine/core/Yaml.h"
#include "Engine/game/Unreal.h"

namespace t8e {

namespace Offsets = unreal::Offsets;

Console::Console(GameThread& gameThread) : m_gameThread(gameThread) {}

void Console::Load(const YAML::Node& section)
{
    SetEnabled(Get(section, "Enabled", false));
}

void Console::Save(YAML::Node section) const
{
    section["Enabled"] = m_enabled;
}

// CreateConsole 0x1800567d0 / DestroyConsole 0x1800565f0
void Console::SetEnabled(bool enabled)
{
    m_enabled = enabled;
    m_gameThread.Run([enabled] {
        void* viewport = unreal::GetGameViewport();
        if (!viewport)
            return;
        void*& console = unreal::Field<void*>(viewport, Offsets::ViewportConsole);
        if (!enabled) {
            console = nullptr;
            return;
        }
        if (!console)
            console = unreal::SpawnObject(unreal::FindClass("Console"), viewport);
    });
}

} // namespace t8e
