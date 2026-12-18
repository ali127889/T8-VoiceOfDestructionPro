#include "Engine/mods/NetworkLag.h"

#include <algorithm>

#include "Engine/core/Hook.h"
#include "Engine/core/Yaml.h"

namespace t8e {

struct InputLag; // Tekken8::Entities::InputLag
using InputLagHook = Hook<int(InputLag*, int), 0>;

static std::atomic<bool> g_online { false };
void NetworkLag::SetOnlineNow(bool online) { g_online.store(online, std::memory_order_relaxed); }
bool NetworkLag::OnlineNow() { return g_online.load(std::memory_order_relaxed); }

NetworkLag::NetworkLag(void* inputLagGetter) : m_getter(inputLagGetter) {}

void NetworkLag::SetFrames(int which, int frames) { m_lag[which] = std::clamp(frames, 0, 20); }

void NetworkLag::EnsureHook()
{
    if (!m_hook && m_getter)
        m_hook = std::make_shared<InputLagHook>(m_getter,
                                                [this](InputLagHook::Function original, InputLag* self, int arg) {
                                                    const int which = g_online.load(std::memory_order_relaxed) ? 1 : 0;
                                                    if (which == 1) {
                                                        const int o = m_ovOnline.load(std::memory_order_relaxed);
                                                        if (o >= 0)
                                                            return o;
                                                    }
                                                    return m_enabled[which].load(std::memory_order_relaxed) ? m_lag[which].load(std::memory_order_relaxed)
                                                                                                           : original(self, arg);
                                                });
}

// Hooked only once one of the settings (or the online sync) is switched on for the first time.
void NetworkLag::SetEnabled(int which, bool enabled)
{
    if (enabled)
        EnsureHook();
    m_enabled[which] = enabled && m_hook != nullptr;
}

void NetworkLag::SetOnlineOverride(int frames)
{
    if (frames >= 0)
        EnsureHook();
    m_ovOnline = (frames >= 0 && m_hook) ? std::clamp(frames, 0, 20) : -1;
}

void NetworkLag::Load(const YAML::Node& section)
{
    SetFrames(0, Get(section, "OfflineInputLag", 0));
    SetFrames(1, Get(section, "OnlineInputLag", 0));
    SetEnabled(0, Get(section, "OfflineEnabled", false));
    SetEnabled(1, Get(section, "OnlineEnabled", false));
}

void NetworkLag::Save(YAML::Node section) const
{
    section["OfflineEnabled"] = m_enabled[0].load();
    section["OfflineInputLag"] = m_lag[0].load();
    section["OnlineEnabled"] = m_enabled[1].load();
    section["OnlineInputLag"] = m_lag[1].load();
}

} // namespace t8e
