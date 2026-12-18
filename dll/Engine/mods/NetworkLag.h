#pragma once
// Replaces the game's input delay with a fixed number of frames. Two separate settings: one for OFFLINE fights, one for ONLINE matches. Both OFF by default.

#include <atomic>
#include <memory>

#include "Engine/mods/Mod.h"

namespace t8e {

class NetworkLag : public Mod {
public:
    explicit NetworkLag(void* inputLagGetter);
    const char* SettingsKey() const override { return "netlag"; }
    void Load(const YAML::Node& section) override;
    void Save(YAML::Node section) const override;
    bool Available() const { return m_getter != nullptr; }
    // which: 0 = offline fights, 1 = online matches
    bool Enabled(int which) const { return m_enabled[which].load(); }
    void SetEnabled(int which, bool enabled);
    int Frames(int which) const { return m_lag[which].load(); }
    void SetFrames(int which, int frames);
    bool AnyEnabled() const { return m_enabled[0].load() || m_enabled[1].load(); }
    // A temporary ONLINE input delay set by the online sync (never saved). -1 = none. Only ever used for online matches.
    void SetOnlineOverride(int frames);
    int OnlineOverride() const { return m_ovOnline.load(); }
    int OnlineActive() const { const int o = m_ovOnline.load(); return o >= 0 ? o : (m_enabled[1].load() ? m_lag[1].load() : -1); }
    // Set every rendered frame by the menu: is an online match open right now?
    static void SetOnlineNow(bool online);
    static bool OnlineNow();

private:
    void EnsureHook();
    void* m_getter = nullptr;
    std::shared_ptr<void> m_hook;
    std::atomic<bool> m_enabled[2] {};
    std::atomic<int> m_lag[2] {};
    std::atomic<int> m_ovOnline { -1 };
};

} // namespace t8e
