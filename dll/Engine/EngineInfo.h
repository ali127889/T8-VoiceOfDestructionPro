#pragma once
// Live numbers for the "Info overlay" and the Upscaler section: frame times, game steps, computer load, graphics card, file versions.
// Nothing here changes the game. It only measures, and it only measures while something is showing it (SetActive).
// Frame times are taken on the render thread (OnPresent); the slow lookups (file versions, graphics card) run once on their own thread.
#include <cstdint>
#include <string>
#include <vector>

namespace t8e::Info {

void SetActive(bool active); // the overlay (or a tab that shows live numbers) is on
bool Active();
void OnPresent();            // render thread, once per frame (called by EngineCore::OnPresent)
void OnGameTick();           // game thread, once per game tick

struct FrameStats {
    bool valid = false;
    float ms = 0, fps = 0;          // the last second, averaged
    float low1 = 0, low01 = 0;      // fps of the slowest 1 % / 0.1 % of the frames of the last few seconds
    float worstMs = 0;              // the slowest frame of the last few seconds
    float ticksPerSec = 0;          // game ticks per second
};
FrameStats Frames();                 // render thread; call at most a few times a second
int Graph(float* out, int max);      // render thread; the last frame times in ms, oldest first (cheap, may be called every frame); returns how many

struct Computer {
    bool ok = false;
    float cpuPct = 0;               // this game's share of all CPU cores
    float memoryMb = 0;             // this game's memory
    bool vramOk = false;
    float vramUsedMb = 0, vramBudgetMb = 0; // this game's video memory / what Windows lets it use
};
Computer SampleComputer();           // render thread; call about once a second

struct Versions {
    bool ready = false;
    std::string gpu, vendor, driver;  // graphics card name, NVIDIA / AMD / Intel, driver
    unsigned long long vramMb = 0;
    bool nvidia = false;
    std::string exe;                  // the game's own file version and build date
    std::string dlssVersion;          // file version of nvngx_dlss.dll, e.g. "310.2.1.0" (empty = no such file)
    int dlssWhere = 0;                // 0 no file found, 1 loaded in the game now, 2 found in the game files (not loaded right now)
    std::string ffx;                  // AMD files loaded in the game
    std::string amdFile;              // the AMD upscaler file of this mod, if present
    std::string other;                // other upscaler files seen (XeSS, Streamline)
};
Versions GetVersions();              // starts the lookup on its own thread the first time; ready = false until it is done

// Set by the game thread about once a second while Active.
void SetScreenPercentage(float percent);
float ScreenPercentage();            // 0 = not read yet

} // namespace t8e::Info
