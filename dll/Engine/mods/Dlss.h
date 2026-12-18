#pragma once
// Drives the Nvidia DLSS plugin that ships with the game. Game thread, except Status.

#include <mutex>
#include <string>
#include <vector>

namespace t8e {

class Dlss {
public:
    static bool IsSupported(); // false on other GPUs, GTX cards and outdated drivers
    // What IsSupported found (set when it ran, at load). Read from any thread.
    static bool PluginChecked();   // IsSupported has run
    static bool PluginPresent();   // the game contains the DLSS plugin
    static int SupportReason();    // the plugin's own answer: 0 supported, 1 not supported, 2 no suitable graphics card, 3 driver too old, 4 Windows too old, 5 not built into this game
    void Apply(int quality, bool restart); // 0 DLAA, 1 Quality, 2 Balanced, 3 Performance
    void Restore();
    std::string Status(); // one line for the menu

private:
    struct SavedVariable {
        std::wstring Name;
        float Value;
    };
    std::vector<SavedVariable> m_saved; // the game's values before DLSS was turned on
    float m_screenPercentage = 0.0f;    // what the plugin chose
    std::mutex m_statusMutex;
    std::string m_status = "DLSS will start in the next frame.";
};

} // namespace t8e
