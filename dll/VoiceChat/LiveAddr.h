#pragma once
// Addresses the engine part finds by itself in the running game (so they survive game updates). 0 = not found (yet).
// Written on the game thread, read by the voice / lounge reader thread.
#include <atomic>
#include <cstdint>
namespace VoiceChat {
inline std::atomic<uintptr_t> liveWorld{0};        // the active UWorld
inline std::atomic<uintptr_t> liveSubsystem{0};    // the LobbyGameInstanceSubsystem object (only looked for while in a lounge)
inline std::atomic<uintptr_t> liveNamePool{0};     // the game's FNamePool (name blocks are at +0x10)
inline std::atomic<bool> liveWantSubsystem{false};
// the online player list finder (IdentityFinder.h)
inline std::atomic<bool> liveOnlineMatch{false};      // set by the menu: an online match is running
inline std::atomic<bool> autoFindIdentity{true};      // the setting: look for the player list by itself when the address file does not fit the game
inline std::atomic<bool> requestIdentityFind{false};  // the button: look now
inline std::atomic<int> identityFindState{0}, identityFindPct{0};   // 0 idle, 1 searching, 2 found, 3 not found // the lounge reader asks the engine part to look for the subsystem
}
