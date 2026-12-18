#pragma once
#include <Windows.h>
#include <filesystem>
#include <map>
#include <mutex>
#include <string>
#include <algorithm>
#include <charconv>
#include <atomic>
#include "Blocks.h"

namespace VoiceChat {
struct PeerPreference { int volume = 100; bool is_mute = false; };
class PeerPreferences {
    std::mutex mutex, ioMutex;   // ioMutex: the slow file write is done outside 'mutex', so the audio thread never waits for the disk
    std::filesystem::path path;
    std::map<uint64_t, PeerPreference> cache;
    std::string error;
public:
    // Off (default): volume / mute choices only last for this game session. On: they are saved per Steam ID in voice_peers.ini and come back next time.
    std::atomic<bool> remember{false};
    void SetRemember(bool on) { std::lock_guard lock(mutex); if (remember.exchange(on) != on) cache.clear(); }
    void Configure(const std::filesystem::path& userSettings) {
        std::lock_guard lock(mutex);
        const auto next = userSettings.parent_path() / "voice_peers.ini";
        if (path != next) { path = next; cache.clear(); error.clear(); }
    }
    // A player whose voice is blocked is always muted for me (the saved mute / volume choice is not touched).
    PeerPreference Get(uint64_t id) {
        PeerPreference p = GetStored(id);
        if (MuteOf(id) & BlockVoice) p.is_mute = true;   // blocked, or muted for now with the mute box / key
        return p;
    }
    PeerPreference GetStored(uint64_t id) {
        std::lock_guard lock(mutex);
        if (!id || path.empty()) return {};
        if (const auto found = cache.find(id); found != cache.end()) return found->second;
        if (!remember.load()) return {};
        const auto section = std::to_wstring(id);
        wchar_t volume[32]{}, mute[16]{};
        GetPrivateProfileStringW(section.c_str(), L"volume", L"100", volume, 32, path.c_str());
        GetPrivateProfileStringW(section.c_str(), L"is_mute", L"false", mute, 16, path.c_str());
        wchar_t* end = nullptr;
        const long parsed = wcstol(volume, &end, 10);
        PeerPreference result;
        if (end != volume && !*end && parsed >= 0 && parsed <= 400) result.volume = static_cast<int>(parsed);
        result.is_mute = wcscmp(mute, L"true") == 0;
        cache[id] = result;
        return result;
    }
    bool Set(uint64_t id, PeerPreference value) {
        std::wstring section, values, file;
        {
            std::lock_guard lock(mutex);
            if (!id || path.empty()) { error = "Opponent settings file is not initialized"; return false; }
            value.volume = std::clamp(value.volume, 0, 400);
            if (MuteOf(id) & BlockVoice) {   // a block or a session mute only LOOKS like a saved mute: keep what was really saved
                const auto found = cache.find(id);
                value.is_mute = found != cache.end() && found->second.is_mute;
            }
            cache[id] = value; // Apply immediately even if saving fails.
            if (!remember.load()) { error.clear(); return true; }
            section = std::to_wstring(id); file = path.wstring();
            values = L"volume=" + std::to_wstring(value.volume);
            values.push_back(0);
            values += value.is_mute ? L"is_mute=true" : L"is_mute=false";
            values.push_back(0); values.push_back(0);
        }
        bool ok;
        { std::lock_guard io(ioMutex); ok = WritePrivateProfileSectionW(section.c_str(), values.c_str(), file.c_str()) != FALSE; }
        { std::lock_guard lock(mutex); error = ok ? "" : "Could not save voice_peers.ini"; }
        return ok;
    }
    std::string Error() { std::lock_guard lock(mutex); return error; }
};
inline PeerPreferences peerPreferences;
}
