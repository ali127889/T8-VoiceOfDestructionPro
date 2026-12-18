#pragma once
// Block list shared by the overlay (which owns the saved list) and the network code (which enforces it).
// Bits: 1 voice (the opponent is muted for me), 2 text (their chat messages are dropped), 4 camera (never requested, shown or sent).
// Reading is a single atomic check when nobody is blocked, so the voice, chat and camera paths pay nothing in the normal case.
#include <atomic>
#include <cstdint>
#include <mutex>
#include <unordered_map>

namespace VoiceChat {
enum BlockBits { BlockVoice = 1, BlockText = 2, BlockCamera = 4 };
inline std::mutex blockMutex;
inline std::unordered_map<uint64_t, int> blockMap;
inline std::atomic<int> blockCount{0};
inline int BlockOf(uint64_t id) {
    if (!id || blockCount.load(std::memory_order_relaxed) == 0) return 0;
    std::lock_guard lock(blockMutex);
    const auto it = blockMap.find(id);
    return it == blockMap.end() ? 0 : it->second;
}
// Session mutes made with the little mute boxes and the mute keys (never saved to disk). bits = BlockBits. Without "until restart" they are dropped when the next
// match loads; with it they last until the game is closed. The block list above always wins and is never changed by these.
struct TempMute { int bits = 0; bool untilRestart = false; };
inline std::mutex tempMuteMutex;
inline std::unordered_map<uint64_t, TempMute> tempMuteMap;
inline std::atomic<int> tempMuteCount{0};   // entries with at least one bit set (cheap check for the voice / text / camera paths)
inline void TempMuteRecount() { int n = 0; for (const auto& [id, t] : tempMuteMap) if (t.bits) ++n; tempMuteCount = n; }
inline int TempMuteOf(uint64_t id) {
    if (!id || tempMuteCount.load(std::memory_order_relaxed) == 0) return 0;
    std::lock_guard lock(tempMuteMutex);
    const auto it = tempMuteMap.find(id);
    return it == tempMuteMap.end() ? 0 : it->second.bits;
}
inline bool TempMuteUntilRestart(uint64_t id) {
    std::lock_guard lock(tempMuteMutex);
    const auto it = tempMuteMap.find(id);
    return it != tempMuteMap.end() && it->second.untilRestart;
}
inline void TempMuteSetBits(uint64_t id, int bits) {   // replaces the muted kinds of this player (0 = nothing muted)
    if (!id) return;
    std::lock_guard lock(tempMuteMutex);
    tempMuteMap[id].bits = bits & 7;
    TempMuteRecount();
}
inline void TempMuteSetUntilRestart(uint64_t id, bool on) {
    if (!id) return;
    std::lock_guard lock(tempMuteMutex);
    tempMuteMap[id].untilRestart = on;
}
inline void TempMuteMatchChanged() {   // a new match is loading: only the "until the game restarts" mutes stay
    std::lock_guard lock(tempMuteMutex);
    for (auto it = tempMuteMap.begin(); it != tempMuteMap.end();) { if (it->second.untilRestart) ++it; else it = tempMuteMap.erase(it); }
    TempMuteRecount();
}
inline int MuteOf(uint64_t id) { return BlockOf(id) | TempMuteOf(id); }   // what is really muted: the saved block list plus the session mutes
inline void BlockReplace(std::unordered_map<uint64_t, int>&& next) {
    std::lock_guard lock(blockMutex);
    blockMap = std::move(next);
    blockCount = static_cast<int>(blockMap.size());
}
}  // namespace VoiceChat
