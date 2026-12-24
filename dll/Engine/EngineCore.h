#pragma once
// The engine part of the mod ("Engine & FPS" tab): finds the game's code, hooks what is needed and owns the ported mods.
// Nothing here draws a menu; the tab itself is in dll/EngineUI.h. Everything starts switched off.
#include <windows.h>

#include <memory>
#include <string>
#include <vector>

#include "Engine/core/Diagnostics.h"
#include "Engine/core/Log.h"
#include "Engine/EngineInfo.h"
#include "Engine/game/GameAddresses.h"
#include "Engine/game/Gameplay.h"
#include "Engine/game/GameThread.h"
#include "Engine/mods/Console.h"
#include "Engine/mods/EffectControl.h"
#include "Engine/mods/FovChanger.h"
#include "Engine/mods/FpsUnlocker.h"
#include "Engine/mods/GraphicsSettings.h"
#include "Engine/mods/Interpolation.h"
#include "Engine/mods/MatchmakingRecovery.h"
#include "Engine/mods/Mod.h"
#include "Engine/mods/NetworkLag.h"
#include "Engine/mods/PerformanceTweaks.h"
#include "Engine/mods/ShowFlags.h"
#include "Engine/mods/StageProbe.h"
#include "Engine/mods/StageWatch.h"
#include "Engine/mods/StageLook.h"
#include "Engine/mods/Upscaling.h"
#include "Engine/render/FsrUpscaler.h"

namespace t8e {

struct Mods {
    std::shared_ptr<Upscaling> upscaling;
    std::shared_ptr<GraphicsSettings> graphics;
    std::shared_ptr<FpsUnlocker> fps;
    std::shared_ptr<ShowFlags> flags;
    std::shared_ptr<PerformanceTweaks> performance;
    std::shared_ptr<FovChanger> fov;
    std::shared_ptr<NetworkLag> networkLag;
    std::shared_ptr<MatchmakingRecovery> matchmaking;
    std::shared_ptr<Console> console;
    std::shared_ptr<Interpolation> interpolation;
    std::shared_ptr<FsrUpscaler> fsr;
    std::shared_ptr<Gameplay> gameplay;
    std::shared_ptr<GameThread> gameThread;
    std::shared_ptr<StageLook> stageLook;
    std::shared_ptr<EffectControl> effects;
};

// Called once from the mod's start-up thread. Returns at once; the work is done on its own thread.
void Start(HMODULE module);
// Puts every game value back and removes the hooks (F11 unload).
void Shutdown();

// The mods, or null until the game is far enough. Render thread only.
Mods* GetMods();
// One short line about where the start-up is ("Starting...", "Ready", "The game was not recognised...").
std::string StatusLine();
bool Failed();
// One line with every engine switch (on / off), for the diagnostics file. No names, no paths.
std::string StateSummary();
// What was and was not found in the game (for the diagnostics zip and the tab).
std::vector<std::pair<std::string, bool>> AddressReport();
// Search again for the game's functions (reads only, low priority, nothing in the engine part changes). SearchState: 0 idle, 1 running, 2 done.
// SearchNewlyFound = what was missing at start and is found now (used after the next game start); SearchStillMissing = how many are still not found. SearchClear goes back to idle.
void SearchAgain();
int SearchState();
std::vector<std::string> SearchNewlyFound();
int SearchStillMissing();
void SearchClear();

// Once per rendered frame, on the render thread, right before Present. Cheap when nothing is on.
void OnPresent();

// Settings. The mods keep their settings in a flat list (core/Yaml.h); these copy it to / from the mod's settings file keys.
// SaveToSettings: mods -> list -> given writer. LoadFromSettings: given reader -> list -> mods (applied on the game thread).
void SaveToSettings(void (*write)(const std::string& key, const std::string& value));
bool LoadsPending();   // saved values waiting for the game thread (it only runs them while a warm-up / fight is ticking)
void LoadFromSettings(const std::vector<std::pair<std::string, std::string>>& keysAndValues);
// Back to the defaults for every engine setting (reset button).
void ResetToDefaults();

} // namespace t8e
