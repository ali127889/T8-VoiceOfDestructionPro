#pragma once
#include <array>
#include <atomic>
#include <cstdint>
#include <memory>
#include <map>
#include <mutex>
#include <optional>
#include <set>
#include <string>
#include <vector>
#include "LoungeScene.h"

namespace VoiceChat {
struct Avatar { int resolution = 32; std::vector<uint8_t> rgba = std::vector<uint8_t>(32 * 32 * 4); };
struct PeerView {
    uint64_t steamId = 0;
    std::string name = "Opponent";
    std::string gameName;
    std::shared_ptr<const Avatar> avatar;
    bool connected = false;
    int ping = -1;
    float qualityLocal = -1, qualityRemote = -1, outgoing = 0, incoming = 0;
    int pendingBytes = 0;
    uint64_t sent = 0, received = 0, failed = 0, connectedSeconds = 0;
    float level = 0;
    uint64_t levelAt = 0, spokeAt = 0, micStateAt = 0, clipAt = 0;
    int micState = -1;
    int flags = -1;        // -1 unknown (old client); bit0 muted-you, bit1 voice disabled, bit2 mic muted, bit3 text chat on (Pro only)
    uint64_t flagsAt = 0;
    int relayState = -1;   // -1 unknown, 0 direct (peer-to-peer), 1 via a Steam relay
    int sessionState = -1; // Steam session to this player: -1 none yet, 1 connecting, 2 finding route, 3 connected, 4/5 closed or problem
    uint32_t popRelay = 0, popRemote = 0; // Steam data-centre codes (3-4 letters packed); never an IP address
};
struct LoungeMemberView {
    PeerView peer;
    uintptr_t actor = 0;
    uint64_t cosmosId = 0;
    LoungePosition position;
    double distance = 0;
    int platform = -1;
    bool self = false;
    std::string userId, platformId;   // console players: the in-game account strings (no Steam profile exists)
};
struct LoungeView {
    LoungeReadStatus status = LoungeReadStatus::NotReady;
    uint64_t capturedAt = 0;
    uintptr_t world = 0;
    std::string roomKey;
    LoungeCameraLayout camera;
    std::vector<LoungeMemberView> members;
    bool customRoom = false;
};
struct VoiceNotice { PeerView peer; bool connected; };
inline std::mutex presentationMutex;
inline PeerView peerView;
inline PeerView localView;
inline LoungeView loungeView;
struct MatchVoicePair {
    uint64_t local = 0, remote = 0, capturedAt = 0;
    bool present = false, steam = false; // verified opponent record exists / opponent is a Steam player
    uint64_t since = 0, presentAt = 0;   // when the opponent record appeared / last refreshed
    uint64_t remoteKey = 0;              // opponent record number (also set for console opponents)
    std::string remoteTekken, remotePlat; // Tekken ID (12 letters/digits, shown in game as xxxx-xxxx-xxxx) and platform account string
};
inline MatchVoicePair matchVoicePair;
// Pre-accept voice check (voice status only - no name, picture or profile of the opponent is ever read or shown).
struct EarlyVoiceView {
    bool active = false;
    uint64_t startedAt = 0, heardAt = 0, updatedAt = 0;
    int flags = 0;          // bit0 you muted them, bit1 they disabled voice, bit2 their mic is muted, bit3 their text chat is on
    int ping = -1; float quality = -1; int relayState = -1; // from the Steam session, once the early ping is flowing
};
inline EarlyVoiceView earlyVoice;
// ---- Opponent controller display (Pro-to-Pro, own channel 21564; opponents with the original mod never read it)
struct InputShare { int kind = 0, dx = 0, dy = 0; uint8_t on = 0; uint8_t nKeys = 0; char keys[6][4]{}; uint64_t at = 0; };
inline std::mutex inputMutex;
inline InputShare localInputShare;                 // written by the overlay while the opponent is watching
inline InputShare remoteInputShare;                // written by the Steam thread when the opponent's state arrives
inline std::atomic<uint64_t> inputWantUntil{0};    // the overlay wants to see the opponent's inputs until this time
inline std::atomic<uint64_t> inputServeUntil{0};   // the opponent asked to see ours until this time (and we allow it)
inline std::atomic<uint64_t> inputDeniedAt{0};     // the opponent told us they do not share
inline std::atomic<bool> inputAllow{false};        // we allow the opponent to see our inputs
// ---- Text chat (Pro-to-Pro, own channel; opponents with the original mod simply never read it)
struct ChatLine { std::string from; std::string text; uint64_t at = 0; bool mine = false; uint64_t id = 0; bool noSave = false; }; // id = sender Steam ID (0 = unknown / you)
inline std::mutex chatMutex;
inline std::vector<std::string> chatOutbox;   // typed by you, waiting for the Steam thread
inline std::vector<ChatLine> chatInbox;       // received from the opponent, waiting for the overlay
inline std::atomic<bool> chatEnabled{false};
inline std::atomic<bool> chatNoSaveMine{false};   // "ask other players not to save my messages": a small notice goes ahead of each message I send (Pro mods that know it do not keep the text; every other build ignores the notice)
inline std::atomic<bool> chatSendMuted{false};   // "mute my text": my messages are not sent (session only); opponents are told my chat is off
inline bool ChatAdvertised() { return chatEnabled.load() && !chatSendMuted.load(); }
// ---- Sharing a saved setup with another Pro user (own channel 21566, offer / accept / chunks; the original mod never reads this channel)
struct ShareOutReq { uint64_t to = 0; std::string name, text; char kind = 'v'; int settings = 0; };
struct ShareInOffer { int state = 0; /* 0 none, 1 waiting for my answer, 2 receiving */ uint64_t from = 0; uint16_t id = 0; char kind = 'v'; std::string name; int settings = 0; uint32_t total = 0; int chunks = 0; uint64_t at = 0; };
inline std::mutex shareMutex;
inline bool shareOutValid = false; inline ShareOutReq shareOutReq;      // overlay -> Steam thread: "send this to that player"
inline ShareInOffer shareIn;                                            // Steam thread -> overlay: an offer is waiting for an answer
inline bool shareInReady = false; inline uint64_t shareInFrom = 0; inline std::string shareInText;   // a finished download, waiting for the overlay to add it to the list
inline std::string shareStatus;                                          // one line for the overlay
inline std::atomic<bool> shareAllow{true};                               // send and receive allowed (also during fights and lobbies)
inline std::atomic<int> shareAnswer{0};                                  // overlay -> Steam thread: 1 accept, 2 decline
inline std::set<uint64_t> shareBlocked;                                  // guarded by shareMutex
inline std::atomic<bool> shareFriendsOnly{false};                        // receive setups only from players I ticked "Friend" (sending to others is still allowed)
inline std::set<uint64_t> shareFriends;                                  // guarded by shareMutex; copy of my Friend ticks, kept up to date by the overlay
inline std::atomic<int> shareProgress{-1};                               // percent of my own send, -1 none
// ---- Online moveset agreement (own channel 21567 "T8VM"; Pro build to Pro build only). Each side says: "I allow it, this is not ranked, this is my pick".
struct MvsNetMine { bool on = false; uint8_t flags = 0; uint8_t cats = 0; uint64_t stamp = 0; std::string label; };   // overlay -> Steam thread (flags bit0 allow, bit1 not ranked)
struct MvsNetPeer { bool have = false; uint64_t at = 0, from = 0; uint8_t flags = 0, cats = 0; uint64_t stamp = 0; std::string label; };   // Steam thread -> overlay
// Engine settings shared with the paired opponent (own channel, "T8VE"). Overlay -> Steam thread: EngNetMine. Steam thread -> overlay: EngNetPeer.
// flags bit0 frame limit on, bit1 online input delay on, bit2 smooth motion on, bit3 upscaler on, bit4 wants frame-limit sync, bit5 wants input-delay sync, bit6 sync applied now.
struct EngNetMine { bool on = false, slow = false; uint16_t slowMs = 5000; uint8_t flags = 0; uint16_t fps = 0, fpsNow = 0; uint8_t delay = 0xFF, delayNow = 0xFF, upq = 0; };   // fps/delay: saved setting; fpsNow/delayNow: in force now (0 / 0xFF = the game's own)
struct EngNetPeer { bool have = false; uint64_t at = 0, from = 0; uint8_t flags = 0; uint16_t fps = 0, fpsNow = 0; uint8_t delay = 0xFF, delayNow = 0xFF, upq = 0; };
inline std::mutex engNetMutex; inline EngNetMine engNetMine; inline EngNetPeer engNetPeer;
// Frame data state shared with the paired opponent (own channel, "T8VF"). flags: bit0 frame data ON, bit1 flying numbers, bit2 throw timeline, bit3 centre numbers, bit4 "only if the opponent uses it too", bit5 hidden in this match.
struct FdNetMine { bool on = false, slow = false; uint8_t flags = 0; };
struct FdNetPeer { bool have = false; uint64_t at = 0, from = 0; uint8_t flags = 0; };
inline std::mutex fdNetMutex; inline FdNetMine fdNetMine; inline FdNetPeer fdNetPeer;
inline std::mutex mvsNetMutex; inline MvsNetMine mvsNetMine; inline MvsNetPeer mvsNetPeer;
inline std::atomic<int> fdEarlyBits{0};   // what the early check tells the opponent about frame data: 32 this is a frame data build, 64 its frame data is ON, 128 its frame data is OFF but it allows the opponent's (set by the overlay)
inline std::atomic<int> loungeVoiceRadius{-1};   // -1 = unlimited (default); otherwise lounge voice only within this many game units
inline std::atomic<bool> voiceDebugLog{false};
inline std::mutex debugLogDirMutex;
inline std::wstring debugLogDir;                 // empty = next to the DLL (default)
inline std::atomic<uint32_t> debugLogDirGen{0};  // bumped when the folder changes so the log file is reopened
inline std::atomic<bool> researchScanEnabled{false}; // TEST build: pre-accept research scan (see ResearchScan.h)
inline std::atomic<uint64_t> avatarPreviewUntil{0}, matchupPreviewUntil{0}, earlyPreviewUntil{0};
inline std::atomic<uint64_t> openProfileRequest{0};
// Pictures / names for the match history list (any Steam ID). The overlay asks; the Steam thread fetches a few at a time.
inline std::mutex histAvatarMutex;
inline std::map<uint64_t, std::shared_ptr<const Avatar>> histAvatars;   // null = could not be loaded
inline std::map<uint64_t, std::string> histNames;
inline std::set<uint64_t> histAvatarWanted;
inline void WantHistAvatar(uint64_t id) {
    std::lock_guard lock(histAvatarMutex);
    if (id && !histAvatars.count(id) && histAvatarWanted.size() < 64) histAvatarWanted.insert(id);
}
inline std::shared_ptr<const Avatar> HistAvatar(uint64_t id) {
    std::lock_guard lock(histAvatarMutex);
    const auto it = histAvatars.find(id); return it == histAvatars.end() ? nullptr : it->second;
}
inline std::string HistName(uint64_t id) {
    std::lock_guard lock(histAvatarMutex);
    const auto it = histNames.find(id); return it == histNames.end() ? std::string() : it->second;
}
inline std::atomic<bool> localMeterWanted{false}; // "show my tile even if my opponent has no mod": keep the microphone meter running locally (nothing is sent)
// Preview tile level (see MicMeter.h): read from the Windows level meter, no audio stream is opened.
inline std::atomic<bool> micMeterActive{false};          // the Windows level meter is bound to a microphone right now
inline std::atomic<uint64_t> micMeterWantUntil{0};      // the preview tile keeps this fresh while it is shown
inline std::atomic<uint64_t> micOpenMicUntil{0};        // old method (opens the microphone) only: kept fresh while the preview tile is shown
inline std::atomic<int> micMeterMethod{0};               // 0 = Windows level meter (default, no stream), 1 = open the microphone (old method, for comparison)
inline std::atomic<float> micMeterPeak{0};               // last raw peak (0..1), diagnostics only
inline std::mutex micMeterNameMutex;
inline std::string micMeterName;                         // friendly name of the microphone the meter is bound to, diagnostics only
inline std::atomic<int> snapshotLocalSlot{-1}; // my slot (0 / 1) from the match info at the loading screen, -1 unknown
inline std::atomic<int> localPlayerSlot{-1}; // 0=P1, 1=P2, -1=unknown: which FIGHTER (index in the game memory) is mine
inline std::atomic<int> localScreenSide{-1};  // 0=left, 1=right, -1=unknown: which SIDE OF THE SCREEN I stand on (tiles, camera). Online this follows the match info of the loading screen, which is what the screen really shows
inline std::atomic<bool> onlineMatchOpen{false}; // an online match is open (set by the match recorder), so the match info of the loading screen is current
inline bool IsLocalHudSlot(int slot, int localSlot) { return slot == localSlot; }
inline std::vector<VoiceNotice> voiceNotices;
inline void PublishPeer(const PeerView& peer) {
    std::lock_guard lock(presentationMutex); peerView = peer;
}
inline void NotifyVoice(const PeerView& peer, bool connected) {
    std::lock_guard lock(presentationMutex);
    if (voiceNotices.size() == 8) voiceNotices.erase(voiceNotices.begin());
    voiceNotices.push_back({peer, connected});
}
}
