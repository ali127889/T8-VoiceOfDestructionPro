#include "../stdafx.h"
#include "SteamChannelProbe.h"
#include "SteamDiagnostics.h"
#include "SteamProbeProtocol.h"
#include "VoiceAudio.h"
#include "LoungeVoice.h"
#include "SteamPeerProfile.h"
#include "ResearchScan.h"
#include "PeerPreferences.h"
#include "CamShare.h"
#include "../third_party/GameNetworkingSocketsHeaders/isteamnetworkingmessages.h"
#include "../third_party/GameNetworkingSocketsHeaders/isteamnetworkingsockets.h"
#include <bcrypt.h>
#include <charconv>
#include <utility>
#include <unordered_map>
#include <unordered_set>
#ifdef T8_PEER_TRACE_TEST
#include <cassert>
#endif
#pragma comment(lib, "bcrypt.lib")

namespace VoiceChat {
namespace {
    using namespace ProbeProtocol;
    static_assert(sizeof(SteamNetworkingIdentity) == 136);
    static_assert(offsetof(SteamNetworkingMessage_t, m_identityPeer) == 16);

    bool Read(uintptr_t address, void* output, size_t size) {
        SIZE_T copied = 0;
        return ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<void*>(address), output, size, &copied) && copied == size;
    }
    bool SteamCandidate(const std::array<std::string, 4>& ids, uint64_t& value) {
        if (ids[2].empty() || ids[2] != ids[3]) return false;
        const auto& text = ids[2];
        const auto result = std::from_chars(text.data(), text.data() + text.size(), value);
        // Public individual account, desktop instance, nonzero account ID.
        return result.ec == std::errc{} && result.ptr == text.data() + text.size() &&
            (value >> 32) == 0x01100001ULL && uint32_t(value) != 0 && std::to_string(value) == text;
    }
    bool Tekken(const std::string& value, TekkenId& output) {
        if (value.size() != output.size()) return false;
        for (const unsigned char c : value)
            if (!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'))) return false;
        memcpy(output.data(), value.data(), output.size());
        return true;
    }
    std::optional<Pair> SelectedPair(const IdentitySessionState& state) {
        Pair pair;
        if (!SteamCandidate(state.localIds, pair.localSteam) || !SteamCandidate(state.remoteIds, pair.remoteSteam) ||
            pair.localSteam == pair.remoteSteam || !Tekken(state.localIds[1], pair.localTekken) ||
            !Tekken(state.remoteIds[1], pair.remoteTekken)) return {};
        return pair;
    }
    SteamNetworkingIdentity Identity(uint64_t steamId) {
        SteamNetworkingIdentity result{};
        result.SetSteamID64(steamId);
        return result;
    }
}

struct SteamChannelProbe::Impl {
    Log log;
    ResearchScan research; // pre-accept voice check scanner; inactive unless enabled in the menu
    VoiceAudio audio;
    SteamPeerProfile profile;
    PeerView peer;
    PeerView localPeer;
    struct CachedProfile { PeerView peer; uint64_t refreshedAt = 0; };
    std::unordered_map<uint64_t, CachedProfile> loungeProfiles;
    std::string loungeRoom;
    std::unordered_map<uint64_t, std::string> recentGameNames;
    LoungeSnapshot loungeSnapshot;
    uint64_t loungeAt = 0;
    bool loungeRouting = false;
    uint64_t nextDebug = 0;
    void DebugTick() {
        if (!voiceDebugLog) { nextDebug = 0; return; }
        const auto now = GetTickCount64();
        if (now < nextDebug) return;
        nextDebug = now + 2000;
        log("voice-debug mode=%s read=%s local=%llu room=%s age=%llu members=%zu eligible=%zu ready=%zu radius=%d enabled=%d muted=%d capture=%d test=%d unknown-senders=%llu",
            loungeRouting ? (loungeSnapshot.customRoom ? "custom" : "lounge/wait") : "match",
            LoungeStatusName(loungeSnapshot.status), static_cast<unsigned long long>(localPeer.steamId),
            loungeSnapshot.roomKey.c_str(), static_cast<unsigned long long>(now - loungeAt),
            loungeSnapshot.participants.size(), lounge.Peers().size(), lounge.ConnectedCount(),
            DefaultLoungeVoiceDistance, int(voiceEnabled.load()), int(microphoneMuted.load()),
            int(captureActive.load()), int(microphoneTest.load()), static_cast<unsigned long long>(lounge.UnknownSenders()));
        for (const auto& member : loungeSnapshot.participants) {
            log("voice-debug roster steam=%llu platform=%d distance=%.1f",
                static_cast<unsigned long long>(member.steamIdCandidate), member.platform, member.distance);
        }
        for (const auto& [id, p] : lounge.Peers())
            log("voice-debug peer=%llu ready=%d gain=%.3f mute=%d volume=%d mic=%d ack-age=%llu wire=%llu rejected=%llu sent=%llu received=%llu failed=%llu hello=%llu hello-failed=%llu",
                static_cast<unsigned long long>(id), int(p.handshake.Ready()), p.gain, int(p.controls.muted), p.controls.volume,
                p.micState, static_cast<unsigned long long>(now - p.lastAck), static_cast<unsigned long long>(p.wireReceived),
                static_cast<unsigned long long>(p.rejected), static_cast<unsigned long long>(p.sent),
                static_cast<unsigned long long>(p.received), static_cast<unsigned long long>(p.failed),
                static_cast<unsigned long long>(p.helloSent), static_cast<unsigned long long>(p.helloFailed));
        if (selected)
            log("voice-debug match-peer=%llu ready=%d sent=%llu received=%llu failed=%llu",
                static_cast<unsigned long long>(selected->remoteSteam), int(handshake.Ready()),
                static_cast<unsigned long long>(sentAudio), static_cast<unsigned long long>(receivedAudio),
                static_cast<unsigned long long>(failedAudio));
    }
    LoungeVoice lounge{
        [this](uint64_t id, const LoungeProtocol::Bytes& bytes, bool reliable) {
            return messages && messages->SendMessageToUser(Identity(id), bytes.data(), static_cast<uint32>(bytes.size()),
                reliable ? k_nSteamNetworkingSend_Reliable | k_nSteamNetworkingSend_NoNagle |
                    k_nSteamNetworkingSend_AutoRestartBrokenSession : k_nSteamNetworkingSend_UnreliableNoDelay,
                LoungeProtocol::Channel) == k_EResultOK;
        },
        [this](uint64_t id) { if (messages) messages->CloseChannelWithUser(Identity(id), LoungeProtocol::Channel); },
        [](LoungeProtocol::Nonce& nonce) {
            return BCryptGenRandom(nullptr, nonce.data(), static_cast<ULONG>(nonce.size()),
                BCRYPT_USE_SYSTEM_PREFERRED_RNG) == 0;
        },
        [](uint64_t id) { const auto p = peerPreferences.Get(id); return LoungeVoice::Controls{p.volume, p.is_mute}; }
    };
    void UpdateLounge(const LoungeSnapshot& snapshot, const LoungeCameraLayout& camera) {
        if ((loungeSnapshot.status == LoungeReadStatus::Ok || !lounge.Peers().empty()) &&
            (snapshot.status != LoungeReadStatus::Ok || snapshot.world != loungeSnapshot.world ||
            snapshot.roomKey != loungeSnapshot.roomKey)) {
            lounge.Reset();
            audio.Stop(); // Discard capture as well when changing rooms/modes.
        }
        loungeSnapshot = snapshot;
        loungeAt = GetTickCount64();
        LoungeView view;
        view.status = snapshot.status;
        view.customRoom = snapshot.customRoom;
        view.capturedAt = GetTickCount64();
        if (snapshot.status == LoungeReadStatus::Ok) {
            if (loungeRoom != snapshot.roomKey) loungeProfiles.clear();
            loungeRoom = snapshot.roomKey;
            view.world = snapshot.world;
            view.roomKey = snapshot.roomKey;
            view.camera = camera;
            auto self = localPeer;
            self.gameName = "You";
            self.connected = voiceEnabled && lounge.ConnectedCount() != 0;
            if (snapshot.customRoom) for (const auto& member : snapshot.participants)
                if (member.steamIdCandidate == self.steamId) self.gameName = member.name;
            view.members.push_back({self, snapshot.localActor, 0, snapshot.localPosition, 0, 0, true});
            std::unordered_set<uint64_t> present;
            for (const auto& member : snapshot.participants)
                if (member.steamIdCandidate) present.insert(member.steamIdCandidate);
            std::erase_if(loungeProfiles, [&](const auto& item) { return !present.contains(item.first); });
            // Bound Steam work on the guarded voice worker; rotate by oldest refresh.
            for (const auto id : present) {
                auto& cached = loungeProfiles[id];
                cached.peer.steamId = id;
                if (cached.peer.name == "Opponent") cached.peer.name.clear();
            }
            for (int budget = 0; budget < 2 && profile.Available(); ++budget) {
                auto oldest = loungeProfiles.end();
                for (auto it = loungeProfiles.begin(); it != loungeProfiles.end(); ++it)
                    if ((!it->second.refreshedAt || view.capturedAt - it->second.refreshedAt >= 3000) &&
                        (oldest == loungeProfiles.end() || it->second.refreshedAt < oldest->second.refreshedAt)) oldest = it;
                if (oldest == loungeProfiles.end()) break;
                profile.Refresh(oldest->second.peer);
                oldest->second.refreshedAt = view.capturedAt;
            }
            for (const auto& member : snapshot.participants) {
                if (member.steamIdCandidate && member.steamIdCandidate == localPeer.steamId) continue;
                PeerView presentation;
                presentation.name.clear();
                if (member.steamIdCandidate) presentation = loungeProfiles.at(member.steamIdCandidate).peer;
                presentation.gameName = member.name;
                if (const auto it = lounge.Peers().find(presentation.steamId); it != lounge.Peers().end()) {
                    const auto& p = it->second;
                    presentation.connected = p.handshake.Ready();
                    presentation.level = p.level; presentation.levelAt = p.levelAt;
                    presentation.spokeAt = p.spokeAt; presentation.micState = p.micState; presentation.clipAt = p.clipAt;
                    presentation.micStateAt = p.micStateAt;
                    presentation.flags = p.flags; presentation.flagsAt = p.flagsAt;
                    presentation.sent = p.sent; presentation.received = p.received; presentation.failed = p.failed;
                    presentation.connectedSeconds = presentation.connected ? (view.capturedAt - p.connectedAt) / 1000 : 0;
                    SteamNetConnectionRealTimeStatus_t stats{};
                    if (messages && presentation.connected &&
                        messages->GetSessionConnectionInfo(Identity(presentation.steamId), nullptr, &stats) ==
                        k_ESteamNetworkingConnectionState_Connected) {
                        presentation.ping = stats.m_nPing;
                        presentation.qualityLocal = stats.m_flConnectionQualityLocal;
                        presentation.qualityRemote = stats.m_flConnectionQualityRemote;
                        presentation.incoming = stats.m_flInBytesPerSec; presentation.outgoing = stats.m_flOutBytesPerSec;
                        presentation.pendingBytes = stats.m_cbPendingReliable + stats.m_cbPendingUnreliable;
                    }
                }
                if (presentation.steamId) {
                    if (recentGameNames.size() >= 128 && !recentGameNames.contains(presentation.steamId)) recentGameNames.clear();
                    recentGameNames[presentation.steamId] = member.name;
                }
                view.members.push_back({presentation, member.actor, member.cosmosId,
                    member.position, member.distance, member.platform, false});
                view.members.back().userId = member.userId; view.members.back().platformId = member.platformId;
            }
        } else { loungeProfiles.clear(); loungeRoom.clear(); }
        std::lock_guard lock(presentationMutex);
        loungeView = std::move(view);
    }
    uint64_t nextMicState = 0;
    uint32_t micSequence = 0, receivedMicSequence = 0;
    bool haveMicSequence = false;
    int lastMicState = -1, lastFlags = -1;
    uint64_t nextFlagsSend = 0;
    uint32_t flagsSequence = 0, receivedFlagsSequence = 0;
    bool haveFlagsSequence = false;
    void ResetRemoteAudioState() {
        remoteMicState = -1; remoteMicStateAt = 0;
        opponentLevel = 0; remoteSpokeAt = 0; remoteLevelAt = 0;
        haveMicSequence = false; nextMicState = 0;
        remoteFlags = -1; remoteFlagsAt = 0; haveFlagsSequence = false; lastFlags = -1; nextFlagsSend = 0;
    }
    bool announced = false;
    uint64_t connectedAt = 0, nextStats = 0;
    void Disconnected() {
        ResetRemoteAudioState();
        if (announced) NotifyVoice(peer, false);
        announced = false;
        peer.connected = false;
        peer.ping = -1;
        peer.qualityLocal = peer.qualityRemote = -1;
        peer.incoming = peer.outgoing = 0;
        peer.pendingBytes = 0;
        PublishPeer(peer);
    }
    // Pictures and names for the match history list: at most two Steam IDs every 400 ms, only ones the overlay asked for.
    uint64_t histNext = 0; std::map<uint64_t, int> histAttempts;
    void HistAvatarTick() {
        const auto now = GetTickCount64();
        if (now < histNext) return;
        histNext = now + 400;
        std::vector<uint64_t> ids;
        { std::lock_guard lock(histAvatarMutex); for (const auto id : histAvatarWanted) { ids.push_back(id); if (ids.size() >= 2) break; } }
        for (const auto id : ids) {
            PeerView tmp; tmp.steamId = id;
            profile.Refresh(tmp);
            std::lock_guard lock(histAvatarMutex);
            if (tmp.avatar) {
                histAvatars[id] = tmp.avatar;
                if (!tmp.name.empty() && tmp.name != "Opponent") histNames[id] = tmp.name;
                histAvatarWanted.erase(id); histAttempts.erase(id);
            } else if (++histAttempts[id] > 25) { histAvatars[id] = nullptr; histAvatarWanted.erase(id); histAttempts.erase(id); }   // give up after about 10 s
            else if (!tmp.name.empty() && tmp.name != "Opponent") histNames[id] = tmp.name;
        }
    }
    void RefreshPeer() {
        const auto now = GetTickCount64();
        if (now < nextStats) return;
        nextStats = now + 500;
        if (localPeer.steamId) {
            profile.Refresh(localPeer);
            std::lock_guard lock(presentationMutex); localView = localPeer;
        }
        if (!selected) return;
        profile.Refresh(peer);
        if (const auto name = recentGameNames.find(peer.steamId); name != recentGameNames.end()) peer.gameName = name->second;
        peer.connected = handshake.Ready();
        peer.level = opponentLevel.load(); peer.levelAt = remoteLevelAt.load();
        peer.spokeAt = remoteSpokeAt.load(); peer.micState = remoteMicState.load(); peer.clipAt = remoteClipAt.load();
        peer.micStateAt = remoteMicStateAt.load();
        peer.flags = remoteFlags.load(); peer.flagsAt = remoteFlagsAt.load();
        peer.sent = sentAudio; peer.received = receivedAudio; peer.failed = failedAudio;
        peer.connectedSeconds = peer.connected ? (now - connectedAt) / 1000 : 0;
        SteamNetConnectionRealTimeStatus_t stats{};
        SteamNetConnectionInfo_t info{};
        const auto state = messages->GetSessionConnectionInfo(Identity(selected->remoteSteam), &info, &stats);
        peer.sessionState = static_cast<int>(state);
        if (state == k_ESteamNetworkingConnectionState_Connected) {
            peer.relayState = (info.m_nFlags & k_nSteamNetworkConnectionInfoFlags_Relayed) ? 1 : 0;
            peer.popRelay = info.m_idPOPRelay; peer.popRemote = info.m_idPOPRemote;
            peer.ping = stats.m_nPing;
            peer.qualityLocal = stats.m_flConnectionQualityLocal;
            peer.qualityRemote = stats.m_flConnectionQualityRemote;
            peer.outgoing = stats.m_flOutBytesPerSec;
            peer.incoming = stats.m_flInBytesPerSec;
            peer.pendingBytes = stats.m_cbPendingUnreliable + stats.m_cbPendingReliable;
        } else {
            peer.relayState = -1;
            peer.ping = -1; peer.qualityLocal = peer.qualityRemote = -1;
            peer.incoming = peer.outgoing = 0; peer.pendingBytes = 0;
        }
        PublishPeer(peer);
        if (peer.connected && !announced && (peer.avatar || now - connectedAt >= 3000)) {
            NotifyVoice(peer, true); announced = true;
        }
    }
    uint32_t sendSequence = 0, receivedSequence = 0;
    bool haveSequence = false;
    uint64_t sentAudio = 0, receivedAudio = 0, failedAudio = 0;
    ISteamNetworkingMessages* messages = nullptr;
    ISteamNetworkingSockets* sockets = nullptr;
    HMODULE factoryModule = nullptr, userModule = nullptr;
    std::optional<ProbeProtocol::Pair> selected;
    ProbeProtocol::Handshake handshake;
    uint64_t generation = 0, reportedGeneration = 0;
    uint64_t startedAt = 0, nextHello = 0, lastAck = 0, nextBind = 0;
    bool noReplyShown = false;
    int lastSendResult = -1;
    std::string lastBindError;

    uintptr_t userInitializerRva = 0;
    Impl(Log logger, uintptr_t initializer) : log(logger), userInitializerRva(initializer) {}
    ~Impl() {
        lounge.Reset();
        Stop();
        if (factoryModule) FreeLibrary(factoryModule);
        if (userModule) FreeLibrary(userModule);
    }
    void BindError(const char* error) {
        if (lastBindError == error) return;
        lastBindError = error;
        SetVoiceStatus(error);
        log("steam-probe binding=%s", error);
    }
    bool Bind(uint64_t expectedSteamId) {
        if (messages && sockets) {
            SteamNetworkingIdentity local{};
            if (sockets->GetIdentity(&local) && local.GetSteamID64() == expectedSteamId) return true;
            BindError("Steam identity does not match the local player.");
            return false;
        }
        // Recover the same two resolved import targets used by the game's
        // SteamUser021 initializer. No basename-based choice among SDK copies.
        const uintptr_t base = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
        if (!userInitializerRva || userInitializerRva > UINTPTR_MAX - base) {
            BindError("Missing or invalid Steam initializer RVA in memory_address.ini."); return false;
        }
        const uintptr_t init = base + userInitializerRva;
        unsigned char code[33]{};
        const unsigned char prefix[] = {0x40,0x53,0x48,0x83,0xEC,0x20,0x48,0x8B,0xD9,0xFF,0x15};
        if (!Read(init, code, sizeof(code)) || memcmp(code, prefix, sizeof(prefix)) ||
            code[15] != 0x8B || code[16] != 0xC8 || code[17] != 0x48 || code[18] != 0x8D || code[19] != 0x15 ||
            code[24] != 0xFF || code[25] != 0x15 || code[30] != 0x48 || code[31] != 0x89 || code[32] != 0x03) {
            BindError("Unsupported Steam initializer layout."); return false;
        }
        int32_t relative = 0;
        memcpy(&relative, code + 20, 4);
        char version[sizeof("SteamUser021")]{};
        if (!Read(init + 24 + relative, version, sizeof(version)) || memcmp(version, "SteamUser021", sizeof(version))) {
            BindError("Steam user interface version did not match."); return false;
        }
        uintptr_t userTarget = 0, factoryTarget = 0;
        memcpy(&relative, code + 11, 4);
        if (!Read(init + 15 + relative, &userTarget, sizeof(userTarget))) return false;
        memcpy(&relative, code + 26, 4);
        if (!Read(init + 30 + relative, &factoryTarget, sizeof(factoryTarget))) return false;
        HMODULE userOwner = nullptr, factoryOwner = nullptr;
        const auto flags = GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS;
        if (!GetModuleHandleExW(flags, reinterpret_cast<LPCWSTR>(userTarget), &userOwner)) return false;
        if (!GetModuleHandleExW(flags, reinterpret_cast<LPCWSTR>(factoryTarget), &factoryOwner)) {
            FreeLibrary(userOwner); return false;
        }
        const auto releaseOwners = [&] { FreeLibrary(userOwner); FreeLibrary(factoryOwner); };
        if (userOwner == GetModuleHandleW(nullptr) || factoryOwner == GetModuleHandleW(nullptr)) {
            releaseOwners(); BindError("Waiting for the game to initialize Steam."); return false;
        }
        if (GetProcAddress(userOwner, "SteamAPI_GetHSteamUser") != reinterpret_cast<FARPROC>(userTarget) ||
            GetProcAddress(factoryOwner, "SteamInternal_FindOrCreateUserInterface") != reinterpret_cast<FARPROC>(factoryTarget)) {
            releaseOwners(); BindError("Resolved Steam imports could not be verified."); return false;
        }
        if (!SteamDiagnostics::GuardSteamShutdown(factoryOwner)) {
            releaseOwners(); BindError("Could not guard Steam SDK shutdown."); return false;
        }
        using GetUser = int32_t(__cdecl*)();
        using GetInterface = void*(__cdecl*)(int32_t, const char*);
        const auto user = reinterpret_cast<GetUser>(userTarget)();
        const auto factory = reinterpret_cast<GetInterface>(factoryTarget);
        if (!user) { releaseOwners(); BindError("The game has no active Steam user."); return false; }
        auto* candidateMessages = static_cast<ISteamNetworkingMessages*>(factory(user, STEAMNETWORKINGMESSAGES_INTERFACE_VERSION));
        auto* candidateSockets = static_cast<ISteamNetworkingSockets*>(factory(user, STEAMNETWORKINGSOCKETS_INTERFACE_VERSION));
        if (!candidateMessages || !candidateSockets) {
            releaseOwners(); BindError("Steam networking interfaces are unavailable in this game context."); return false;
        }
        SteamNetworkingIdentity local{};
        if (!candidateSockets->GetIdentity(&local) || local.GetSteamID64() != expectedSteamId) {
            releaseOwners(); BindError("Steam networking returned a different local identity."); return false;
        }
        messages = candidateMessages;
        sockets = candidateSockets;
        factoryModule = factoryOwner;
        userModule = userOwner;
        profile.Bind(factoryModule, user);
        localPeer.steamId = expectedSteamId;
        profile.Refresh(localPeer);
        { std::lock_guard lock(presentationMutex); localView = localPeer; }
        log("voice-profile flat-Steam-API available=%d", profile.Available());
        wchar_t path[MAX_PATH]{};
        GetModuleFileNameW(factoryModule, path, MAX_PATH);
        log("steam-probe bound sdk=%ls localSteam=%llu messages=%p sockets=%p channel=%d",
            path, static_cast<unsigned long long>(expectedSteamId), messages, sockets, ProbeProtocol::Channel);
        lastBindError.clear();
        return true;
    }
    void Send(const ProbeProtocol::Wire& packet) {
        if (!selected || !messages) return;
        const auto peer = Identity(selected->remoteSteam);
        const auto result = messages->SendMessageToUser(peer, packet.data(), static_cast<uint32>(packet.size()),
            k_nSteamNetworkingSend_Reliable | k_nSteamNetworkingSend_NoNagle | k_nSteamNetworkingSend_AutoRestartBrokenSession,
            ProbeProtocol::Channel);
        if (lastSendResult != static_cast<int>(result)) {
            lastSendResult = static_cast<int>(result);
            log("steam-probe send-result=%d peer=%llu (API acceptance, not delivery)", lastSendResult,
                static_cast<unsigned long long>(selected->remoteSteam));
        }
    }
    void Stop() {
        if (!selected) return;
        audio.Stop();
        Disconnected();
        SetVoiceStatus("Waiting for opponent");
        log("voice-audio summary sent=%llu received=%llu send-failed=%llu",
            static_cast<unsigned long long>(sentAudio), static_cast<unsigned long long>(receivedAudio),
            static_cast<unsigned long long>(failedAudio));
        if (const auto bye = handshake.End()) Send(*bye);
        const auto peer = Identity(selected->remoteSteam);
        if (messages) messages->CloseChannelWithUser(peer, ProbeProtocol::Channel);
        log("steam-probe stopped generation=%llu peer=%llu", static_cast<unsigned long long>(generation),
            static_cast<unsigned long long>(selected->remoteSteam));
        selected.reset();
        generation = 0;
        lastAck = 0;
    }
    // ---- Pre-accept voice check (own channel 21562; the original mod never reads it, so nothing changes for it) ----
    static constexpr int EarlyChannel = 21562;
    uint64_t earlyLocal = 0, earlyRemote = 0, earlyNonce = 0, earlyStart = 0, earlyHeardAt = 0, earlyNextHello = 0, earlyLastAck = 0;
    int earlyFlags = 0;
    static void Put64(uint8_t* p, uint64_t v) { for (int i = 0; i < 8; ++i) p[i] = static_cast<uint8_t>(v >> (i * 8)); }
    static uint64_t Get64(const uint8_t* p) { uint64_t v = 0; for (int i = 0; i < 8; ++i) v |= uint64_t(p[i]) << (i * 8); return v; }
    void EarlySend(uint8_t type, uint64_t echo) {
        std::array<uint8_t, 40> pkt{};
        memcpy(pkt.data(), "T8VE", 4); pkt[4] = 1; pkt[5] = type;
        pkt[6] = static_cast<uint8_t>(fdEarlyBits.load() | (camMaster.load() ? 16 : 0) | (ChatAdvertised() ? 8 : 0) | (!voiceEnabled ? 2 : 0) | ((microphoneMuted || microphoneTest) ? 4 : 0));
        Put64(pkt.data() + 8, earlyLocal); Put64(pkt.data() + 16, earlyRemote); Put64(pkt.data() + 24, earlyNonce); Put64(pkt.data() + 32, echo);
        messages->SendMessageToUser(Identity(earlyRemote), pkt.data(), static_cast<uint32>(pkt.size()),
            k_nSteamNetworkingSend_UnreliableNoDelay, EarlyChannel);
    }
    void EarlyStop() {
        if (earlyRemote && messages) messages->CloseChannelWithUser(Identity(earlyRemote), EarlyChannel);
        earlyRemote = 0; earlyHeardAt = 0; earlyPing = -1; earlyQuality = -1; earlyRelay = -1; earlyNextStats = 0;
        std::lock_guard lock(presentationMutex); earlyVoice = {};
    }
    void EarlyTick(const IdentitySession& identities, bool inLounge) {
        const auto now = GetTickCount64();
        const uint64_t candidate = (identities.HasVerifiedIdentityPair() || inLounge || !messages || !earlyLocal) ? 0 : research.EarlyCandidate();
        if (!candidate || candidate == earlyLocal) { if (earlyRemote) EarlyStop(); return; }
        if (candidate != earlyRemote) {
            EarlyStop();
            earlyRemote = candidate; earlyStart = now; earlyNextHello = 0; earlyLastAck = 0;
            uint64_t n = 0;
            if (BCryptGenRandom(nullptr, reinterpret_cast<PUCHAR>(&n), sizeof(n), BCRYPT_USE_SYSTEM_PREFERRED_RNG) != 0 || !n) n = now | 1;
            earlyNonce = n;
            log("early-voice-check started (opponent id withheld from the log until the match is accepted)");
        }
        if (now >= earlyNextHello) { EarlySend(1, 0); earlyNextHello = now + 700; }
        for (int batch = 0; batch < 2; ++batch) {
            SteamNetworkingMessage_t* incoming[8]{};
            const int count = messages->ReceiveMessagesOnChannel(EarlyChannel, incoming, 8);
            if (count <= 0) break;
            for (int i = 0; i < count && i < 8; ++i) {
                auto* m = incoming[i];
                if (!m) continue;
                if (m->m_cbSize == 40 && m->m_pData && m->m_identityPeer.GetSteamID64() == earlyRemote) {
                    const auto* b = static_cast<const uint8_t*>(m->m_pData);
                    if (memcmp(b, "T8VE", 4) == 0 && b[4] == 1 && Get64(b + 8) == earlyRemote && Get64(b + 16) == earlyLocal && (b[5] == 1 || b[5] == 2)) {
                        if (b[5] == 2 && Get64(b + 32) != earlyNonce) { m->Release(); continue; }
                        if (!earlyHeardAt) log("early-voice-check: voice mod answered before accept");
                        earlyHeardAt = now; earlyFlags = b[6] & 254;
                        if (b[5] == 1 && now - earlyLastAck >= 300) { earlyLastAck = now; EarlySend(2, Get64(b + 24)); }
                    }
                }
                m->Release();
            }
            if (count < 8) break;
        }
        EarlyView(now);
    }
    uint64_t earlyNextStats = 0; int earlyPing = -1; float earlyQuality = -1; int earlyRelay = -1;
    void EarlyView(uint64_t now) {
        if (now >= earlyNextStats && messages) {   // Steam's own connection numbers for the early ping session (twice a second)
            earlyNextStats = now + 500;
            SteamNetConnectionRealTimeStatus_t stats{}; SteamNetConnectionInfo_t info{};
            if (messages->GetSessionConnectionInfo(Identity(earlyRemote), &info, &stats) == k_ESteamNetworkingConnectionState_Connected) {
                earlyPing = stats.m_nPing; earlyQuality = stats.m_flConnectionQualityLocal;
                earlyRelay = (info.m_nFlags & k_nSteamNetworkConnectionInfoFlags_Relayed) ? 1 : 0;
            } else { earlyPing = -1; earlyQuality = -1; earlyRelay = -1; }
        }
        EarlyVoiceView v; v.active = true; v.startedAt = earlyStart; v.updatedAt = now;
        v.ping = earlyPing; v.quality = earlyQuality; v.relayState = earlyRelay;
        v.heardAt = (earlyHeardAt && now - earlyHeardAt < 4000) ? earlyHeardAt : 0;
        v.flags = earlyFlags | (peerPreferences.Get(earlyRemote).is_mute ? 1 : 0);
        std::lock_guard lock(presentationMutex); earlyVoice = v;
    }
    // ---- Text chat (own channel 21563). Sent and read only while a match opponent is known. The original mod never reads this channel. ----
    static constexpr int ChatChannel = 21563;
    uint64_t chatNextAllowed = 0; int chatBurst = 0; uint64_t chatBurstAt = 0;
    std::unordered_map<uint64_t, uint64_t> chatNoSaveAt;   // sender -> when their "please do not save my next message" notice arrived (version 2 packet, size 25; the original builds ignore it)
    static bool ValidChatText(const uint8_t* p, size_t n) {
        for (size_t i = 0; i < n; ++i) if (p[i] < 0x20 || p[i] == 0x7F) return false;
        for (size_t i = 0; i < n;) {   // structurally valid UTF-8
            const uint8_t c = p[i]; size_t len = c < 0x80 ? 1 : (c >> 5) == 6 ? 2 : (c >> 4) == 14 ? 3 : (c >> 3) == 30 ? 4 : 0;
            if (!len || i + len > n) return false;
            for (size_t k = 1; k < len; ++k) if ((p[i + k] & 0xC0) != 0x80) return false;
            i += len;
        }
        return true;
    }
    // Chat packet: "T8VC", ver 1, type (1 = 1v1 match, 2 = lounge / room broadcast), length(2), from(8), to(8; 0 for type 2), UTF-8 text.
    // Lounge messages go only to players who have shown they run the Pro build (they sent our extra Flags packet); players with the
    // original mod never read this channel, so nothing is queued for them.
    void ChatTick(bool inLounge) {
        if (!messages) return;
        std::vector<std::string> out;
        { std::lock_guard lock(chatMutex); out.swap(chatOutbox); }
        const auto now = GetTickCount64();
        if (chatEnabled.load() && !chatSendMuted.load()) {   // "mute my text": nothing is sent
            for (const auto& text : out) {
                if (text.empty() || text.size() > 200 || now < chatNextAllowed) continue;
                chatNextAllowed = now + 700;
                std::array<uint8_t, 224> pkt{};
                const bool noSave = chatNoSaveMine.load();
                memcpy(pkt.data(), "T8VC", 4); pkt[4] = 1; pkt[5] = inLounge ? 2 : 1;
                pkt[6] = static_cast<uint8_t>(text.size() & 0xFF); pkt[7] = static_cast<uint8_t>(text.size() >> 8);
                memcpy(pkt.data() + 24, text.data(), text.size());
                const auto size = static_cast<uint32>(24 + text.size());
                if (inLounge) {
                    if (!localPeer.steamId) continue;
                    Put64(pkt.data() + 8, localPeer.steamId); Put64(pkt.data() + 16, 0);
                    std::array<uint8_t, 25> note{}; if (noSave) { memcpy(note.data(), pkt.data(), 24); note[4] = 2; note[6] = 1; note[7] = 0; note[24] = 'N'; }   // notice first, same channel, so it arrives before the message
                    int sentTo = 0;
                    for (const auto& [id, peer] : lounge.Peers()) {
                        if (!peer.handshake.Ready() || peer.flags < 0 || sentTo >= 32) continue;
                        if (noSave) messages->SendMessageToUser(Identity(id), note.data(), 25, k_nSteamNetworkingSend_Reliable, ChatChannel);
                        messages->SendMessageToUser(Identity(id), pkt.data(), size, k_nSteamNetworkingSend_Reliable, ChatChannel);
                        ++sentTo;
                    }
                } else if (selected) {
                    Put64(pkt.data() + 8, selected->localSteam); Put64(pkt.data() + 16, selected->remoteSteam);
                    if (noSave) { std::array<uint8_t, 25> note{}; memcpy(note.data(), pkt.data(), 24); note[4] = 2; note[6] = 1; note[7] = 0; note[24] = 'N';
                        messages->SendMessageToUser(Identity(selected->remoteSteam), note.data(), 25, k_nSteamNetworkingSend_Reliable, ChatChannel); }
                    messages->SendMessageToUser(Identity(selected->remoteSteam), pkt.data(), size, k_nSteamNetworkingSend_Reliable, ChatChannel);
                }
            }
        }
        if (!selected && !inLounge) return;
        const int burstLimit = inLounge ? 16 : 4;
        for (int batch = 0; batch < 4; ++batch) {
            SteamNetworkingMessage_t* incoming[8]{};
            const int count = messages->ReceiveMessagesOnChannel(ChatChannel, incoming, 8);
            if (count <= 0) break;
            for (int i = 0; i < count && i < 8; ++i) {
                auto* m = incoming[i];
                if (!m) continue;
                if (now - chatBurstAt > 2000) { chatBurstAt = now; chatBurst = 0; }
                const auto* b = static_cast<const uint8_t*>(m->m_pData);
                const uint64_t sender = m->m_identityPeer.GetSteamID64();
                if (chatEnabled.load() && b && m->m_cbSize == 25 && memcmp(b, "T8VC", 4) == 0 && b[4] == 2 && b[24] == 'N' && Get64(b + 8) == sender) {   // "do not save my next message" notice
                    bool okNote = b[5] == 1 ? (!inLounge && selected && sender == selected->remoteSteam && Get64(b + 16) == selected->localSteam)
                                : b[5] == 2 ? (inLounge && Get64(b + 16) == 0 && lounge.Peers().contains(sender) && sender != localPeer.steamId) : false;
                    if (okNote && chatNoSaveAt.size() < 64) chatNoSaveAt[sender] = now;
                    m->Release(); continue;
                }
                if (chatEnabled.load() && chatBurst < burstLimit && b && m->m_cbSize >= 25 && m->m_cbSize <= 224 &&
                    memcmp(b, "T8VC", 4) == 0 && b[4] == 1) {
                    const size_t len = b[6] | (size_t(b[7]) << 8);
                    bool ok = len + 24 == static_cast<size_t>(m->m_cbSize) && Get64(b + 8) == sender && ValidChatText(b + 24, len);
                    if (ok && b[5] == 1) ok = !inLounge && selected && sender == selected->remoteSteam && Get64(b + 16) == selected->localSteam;
                    else if (ok && b[5] == 2) ok = inLounge && Get64(b + 16) == 0 && lounge.Peers().contains(sender) && sender != localPeer.steamId;
                    else ok = false;
                    if (ok && (MuteOf(sender) & BlockText)) ok = false;   // text-blocked or text-muted player: their message is dropped
                    if (ok) {
                        ++chatBurst;
                        std::lock_guard lock(chatMutex);
                        bool noSave = false; { const auto it = chatNoSaveAt.find(sender); if (it != chatNoSaveAt.end()) { noSave = now - it->second < 10000; chatNoSaveAt.erase(it); } }   // the notice belongs to the message that follows it
                        if (chatInbox.size() < 32) chatInbox.push_back({"", std::string(reinterpret_cast<const char*>(b + 24), len), now, false, sender, noSave});
                    }
                }
                m->Release();
            }
            if (count < 8) break;
        }
    }
    // ---- Camera (own channel 21565, Pro build to Pro build only; the original mod never reads this channel).
    // "T8VK", ver 1. type 1 status (flags), type 2 picture chunk (frame id, index, count, level, JPEG bytes), type 3 request (level).
    // The receiver asks for the picture (once a second); the sender serves it for 3 s after the last request, only if the camera is on and sharing is allowed.
    static constexpr int CamChannel = 21565;
    static constexpr size_t CamChunk = 1100, CamHeader = 11;
    uint64_t camLogAt = 0; bool camHadSession = false, camHoldNoted = false; int camLogLastCap = -1;
    uint64_t camNextStatus = 0, camNextRequest = 0, camNextLag = 0, camStatAt = 0, camTokenAt = 0, camGoodSince = 0, camBadSince = 0, camPausedUntil = 0, camServeStart = 0;
    int64_t camLastExt = -1; int camLastExt2 = -1;
    int camLastStatus = -1, camBasePing = -1, camAutoLevel = 0, camLagCap = 4, camBadCount = 0, camGoodCount = 0, camClimbGood = 0, camFlaps = 0;
    bool camPingSeeded = false;   // Auto starts lower on a long-ping connection (decided once per match from the first ping reading)
    int CamAutoStart() const { return camAutoStyle.load() == 1 ? 1 : 0; }   // Steady starts at Low, the others at Tiny
    uint32_t camTxSeen = 0; uint16_t camFrameId = 0;
    std::vector<std::vector<uint8_t>> camQueue; size_t camQueueNext = 0; double camTokens = 0;
    uint64_t camTxBytes = 0, camRxBytes = 0; int camTxFrames = 0;
    // extra cameras (2 and 3): one send queue / token bucket and one receive buffer each
    struct XTx { uint32_t seen = 0; uint16_t fid = 0; std::vector<std::vector<uint8_t>> q; size_t next = 0; double tokens = 0; uint64_t tokenAt = 0; } xtx[2];
    struct XRx { uint16_t id = 0; bool active = false; int count = 0, got = 0; size_t size = 0; uint64_t startedAt = 0; std::vector<std::vector<uint8_t>> chunks; } xrx[2];
    uint64_t camNextRequestX[2] = {0, 0}; int camMultiCap0 = 4, camMultiFps0 = kCamRanks - 1;
    void CamResetExtra() {
        for (int k = 0; k < 2; ++k) { xtx[k].q.clear(); xtx[k].next = 0; xtx[k].tokens = 0; xtx[k].tokenAt = 0; xrx[k].active = false; xrx[k].chunks.clear(); camX[k].serveUntil = 0; camNextRequestX[k] = 0; }
        camRemoteExtra = 0; camRemoteWatch = 3; camMultiNowSend = 1; camMultiNowRecv = 1; camMultiCap0 = 4; camMultiFps0 = kCamRanks - 1;
    }
    uint16_t camRxId = 0; bool camRxActive = false; int camRxCount = 0, camRxGot = 0; size_t camRxSize = 0; uint64_t camRxStartedAt = 0; std::vector<std::vector<uint8_t>> camRxChunks;
    void CamReset() {
        camQueue.clear(); camQueueNext = 0; camRxActive = false; camRxChunks.clear(); camLastStatus = -1; camBasePing = -1;
        camAutoLevel = CamAutoStart(); camPingSeeded = false; camLagCap = 4; camBadCount = camGoodCount = camClimbGood = camFlaps = 0; camPausedUntil = 0; camRequestedFps = 1; camEffFpsRank = 1;
        camQualityOverride = -1; camPingMs = -1; camLinkPct = -1; camQueueMs = 0; camServingNow = false; CamResetExtra();
        camRemoteStatus = -1; camRemoteMode = 0; camRemoteAlphaMode = 0; camRemoteWinBlurMode = 0; camRemoteBlurStart = 0; camLastExt2 = -1; camBlockedNow = false; camLastExt = -1; camServeUntil = 0; camLagState = 0; camEffLevel = 0; camUpKBs = 0; camDownKBs = 0; camPingDelta = 0; camTxFps = 0;
    }
    void CamSendSmall(const SteamNetworkingIdentity& to, uint8_t type, uint8_t value, uint8_t value2 = 0) {   // 8 bytes; the last byte (frame rate step + 1) is ignored by older Pro builds
        uint8_t pkt[8] = {'T', '8', 'V', 'K', 1, type, value, value2};
        messages->SendMessageToUser(to, pkt, sizeof(pkt), k_nSteamNetworkingSend_UnreliableNoDelay, CamChannel);
    }
    void CamSendStatus(const SteamNetworkingIdentity& to, uint8_t status, uint8_t mode, uint8_t size5, uint8_t limit5, uint8_t amode, uint8_t alpha, uint8_t amin, uint8_t amax, uint8_t bmode, uint8_t blur, uint8_t bmin, uint8_t bmax, uint8_t blurStart, uint8_t extraMask = 0, uint8_t watchCount = 3) {   // 21 bytes; older Pro builds read only the first 7, 10, 14, 18, 19 or 20
        uint8_t pkt[21] = {'T', '8', 'V', 'K', 1, 1, status, mode, size5, limit5, amode, alpha, amin, amax, bmode, blur, bmin, bmax, blurStart, extraMask, watchCount};
        messages->SendMessageToUser(to, pkt, sizeof(pkt), k_nSteamNetworkingSend_UnreliableNoDelay, CamChannel);
    }
    int CamFpsRank() const {   // frame rate step actually sent: the lower of my limit and what the opponent asked for; never "higher" while the guard has lowered anything or a quality hotkey is active
        int rank = (std::min)(camRequestedFps.load(), camSendFpsMax.load());
        if (camLagState.load() != 0 || camQualityOverride.load() >= 0) rank = (std::min)(rank, 1);
        return (std::clamp)(rank, 0, kCamRanks - 1);
    }
    void CamApplyCap() {   // frame rate steps 2..4 stay inside the upload cap by lowering the picture size (never by queueing frames)
        const int rank = camEffFpsRank.load();
        if (rank >= 2) camEffLevel = CamFitCap(camEffLevel.load(), rank, camUpCap.load());
    }
    void CamLagGuard(uint64_t now, const SteamNetworkingIdentity& remote, bool serving) {
        if (now < camNextLag) return;
        camNextLag = now + 500;
        SteamNetConnectionRealTimeStatus_t stats{};
        if (messages->GetSessionConnectionInfo(remote, nullptr, &stats) != k_ESteamNetworkingConnectionState_Connected) return;
        const int ping = stats.m_nPing; const float quality = stats.m_flConnectionQualityLocal;
        if (ping < 0) return;
        if (camBasePing < 0 || ping < camBasePing) camBasePing = ping; else camBasePing += (ping - camBasePing) / 100;   // slow drift up
        camPingDelta = ping - camBasePing;
        if (!camPingSeeded) { camPingSeeded = true; if (ping > 160) camAutoLevel = 0; else if (ping > 90) camAutoLevel = (std::min)(camAutoLevel, 1); }   // never raises the start level, only lowers it
        if (camLogOn.load() && now >= camLogAt) {   // one line a second: the connection as the game's Steam link sees it (voice + camera together)
            camLogAt = now + 1000;
            char line[420];
            snprintf(line, sizeof(line), "NET    ping=%dms base=%dms delta=%+dms qLocal=%.2f qRemote=%.2f out=%.1fKB/s in=%.1fKB/s outPkts=%.0f/s inPkts=%.0f/s sendRate=%dKB/s queue=%.1fms pendingUnreliable=%dB pendingReliable=%dB unackedReliable=%dB | cameraSending=%d watching=%d askLevel=%d sendLevel=%d guard=%d",
                ping, camBasePing, ping - camBasePing, quality, stats.m_flConnectionQualityRemote, stats.m_flOutBytesPerSec / 1024.0f, stats.m_flInBytesPerSec / 1024.0f, stats.m_flOutPacketsPerSec, stats.m_flInPacketsPerSec,
                stats.m_nSendRateBytesPerSecond / 1024, static_cast<double>(stats.m_usecQueueTime) / 1000.0, stats.m_cbPendingUnreliable, stats.m_cbPendingReliable, stats.m_cbSentUnackedReliable,
                serving ? 1 : 0, camWatch.load() ? 1 : 0, camRequestedLevel.load(), camEffLevel.load(), camLagState.load());
            CamLog(line);
        }
        camPingMs = ping; camQueueMs = static_cast<int>(stats.m_usecQueueTime / 1000); camLinkPct = quality >= 0 ? static_cast<int>(quality * 100.0f + 0.5f) : -1; camServingNow = serving;
        int cap = (std::min)(camRequestedLevel.load(), camSendMax.load());
        { const int hotkeyCap = camQualityOverride.load(); if (hotkeyCap >= 0) cap = (std::min)(cap, hotkeyCap); }   // quality hotkeys
        if (!serving) {   // not sending: nothing to protect. Recover the guard after the pause.
            if (camLagState.load() == 2 && now >= camPausedUntil) { camLagState = 1; camLagCap = 0; camBadCount = camGoodCount = 0; }
            camEffLevel = (std::min)({cap, camLagCap, camAuto.load() ? camAutoLevel : 4});
            camEffFpsRank = CamFpsRank(); CamApplyCap();
            return;
        }
        const bool queued = stats.m_usecQueueTime > 60000;   // 60 ms of data waiting to be sent: something is clogging the link
        const bool bad = ping > camBasePing + (std::max)(25, camBasePing * 35 / 100) || (quality >= 0 && quality < 0.85f) || queued;
        const int style = camAutoStyle.load();   // 0 careful, 1 steady (default), 2 quick (the first version's behaviour)
        const int dropTicks = style == 0 ? 2 : 3, climbTicks = style == 0 ? 60 : style == 1 ? 32 : 16;   // 500 ms ticks: bad ticks before stepping down, calm ticks before one step up
        if (bad) { ++camBadCount; camGoodCount = 0; camClimbGood = 0; } else { ++camGoodCount; ++camClimbGood; camBadCount = 0; }
        if (camBadCount >= dropTicks) {   // 1 to 1.5 seconds of trouble while the camera is sending: step down at once
            camBadCount = 0; if (camFlaps < 1000) ++camFlaps;
            const int now_level = (std::min)({cap, camLagCap, camAuto.load() ? camAutoLevel : 4});   // the level before the upload cap shrank it, so a cap-lowered size does not push Auto down too
            char why[200]; snprintf(why, sizeof(why), "ping=%d base=%d quality=%.2f queue=%.0fms", ping, camBasePing, quality, static_cast<double>(stats.m_usecQueueTime) / 1000.0);
            if (now_level > 0) { camLagCap = now_level - 1; camAutoLevel = camLagCap; camLagState = 1; camLagAt = now; if (camRemember.load() && selected) CamMemSet(selected->remoteSteam, camLagCap); CamLog(std::string("GUARD  camera quality lowered to level ") + std::to_string(camLagCap) + " (" + why + ")"); }
            else { camLagState = 2; camLagAt = now; camPausedUntil = now + 10000; camQueue.clear(); camQueueNext = 0; CamLog(std::string("GUARD  camera sending PAUSED for 10 s (") + why + ")"); }
        } else if (camGoodCount >= 24 && camLagState.load() == 1) {   // 12 s of calm: try one level up again
            camGoodCount = 0; if (camLagCap < 4) ++camLagCap; if (camLagCap >= cap) camLagState = 0; CamLog(std::string("GUARD  12 s calm: camera may go up to level ") + std::to_string(camLagCap));
        }
        {   // Auto: climb one step after a calm spell. Careful and Steady wait longer after every drop (x2, x3, x4), so a shaky connection does not make the picture go up and down all match.
            const int needed = climbTicks * (style == 2 ? 1 : 1 + (std::min)(camFlaps, 3));
            if (camAuto.load() && !bad && camAutoLevel < cap && camAutoLevel < camLagCap && camClimbGood >= needed) { ++camAutoLevel; camClimbGood = 0; }
        }
        if (camAutoLevel > cap) camAutoLevel = cap;
        camEffLevel = (std::min)({cap, camLagCap, camAuto.load() ? camAutoLevel : 4});
        camEffFpsRank = CamFpsRank(); CamApplyCap();
        if (camRemember.load() && selected && serving && camLagState.load() == 0 && camGoodCount >= 60 && camGoodCount % 60 == 0) CamMemSet(selected->remoteSteam, camEffLevel.load());   // 30 s of calm at this level: remember it for this opponent
    }
    void CamTick(bool inLounge) {
        if (!messages) return;
        const auto now = GetTickCount64();
        const bool active = selected && !inLounge;
        const bool pro = active && remoteFlags.load() >= 0;
        const bool master = camMaster.load();
        if (pro && !camHadSession) {
            camHadSession = true; CamLog("EVENT  connected to a Pro opponent (camera channel active)");
            if (camRemember.load() && selected) { const int m = CamMemGet(selected->remoteSteam); if (m >= 0) { camAutoLevel = (std::min)(m, 4); CamLog("EVENT  remembered quality for this opponent: starting at level " + std::to_string(camAutoLevel)); } }
        }
        if (!pro && camHadSession) { camHadSession = false; CamLog("EVENT  Pro opponent connection ended"); }
        if (!pro) { camMuteHide = false; if (camLastStatus != -2) { CamReset(); camLastStatus = -2; } }
        else {
            if (camLastStatus == -2) camLastStatus = -1;
            const auto remote = Identity(selected->remoteSteam);
            int status = (master ? CamStatMaster : 0) | (master && camAvailable.load() && camError.load() != 1 ? CamStatLive : 0) | (master && camWatch.load() && !camStreamHide.load() && !camMuteHide.load() ? CamStatWatching : 0) |
                (master && camShare.load() ? CamStatSharing : 0) | (camMyOn.load() ? CamStatMyOn : 0) | (master && camLagState.load() > 0 ? CamStatLagged : 0);
            camMuteHide = (TempMuteOf(selected->remoteSteam) & BlockCamera) != 0;   // I muted their camera: hidden for me, my own picture is still shared
            const bool blocked = (BlockOf(selected->remoteSteam) & BlockCamera) != 0;   // this opponent is on my camera block list: nothing requested, sent or shown
            if (blocked != camBlockedNow.load()) {
                camBlockedNow = blocked;
                if (blocked) { CamResetExtra(); camRxActive = false; camRxChunks.clear(); camServeUntil = 0; camQueue.clear(); camQueueNext = 0; std::lock_guard lock(camMutex); camRemoteFrame.reset(); }
                CamLog(blocked ? "EVENT  this opponent is on my camera block list: camera is never requested, shown or sent" : "EVENT  this opponent is no longer camera-blocked");
            }
            const bool hold = camLoadSafe.load() && localPlayerSlot.load() < 0;   // loading-screen safety: no camera traffic until the fight itself has started
            if (hold != camHoldNoted) { camHoldNoted = hold; CamLog(hold ? "EVENT  loading-screen safety: camera paused until the fight starts" : "EVENT  fight started: camera allowed again"); }
            if (blocked) status &= ~(CamStatWatching | CamStatSharing | CamStatMyOn);   // tell them I am neither watching nor sharing
            const int resizeMode = (std::clamp)(camResizeMode.load(), 0, 2);
            const int alphaMode = (std::clamp)(camAlphaMode.load(), 0, 2), myAlpha = (std::clamp)(camMyAlpha.load(), 20, 100), alphaMin = (std::clamp)(camAlphaMin.load(), 20, 100), alphaMax = (std::clamp)(camAlphaMax.load(), alphaMin, 100);
            const int64_t ext = static_cast<int64_t>(resizeMode) | (static_cast<int64_t>((std::clamp)(camMySize.load(), 40, 300) / 5) << 8) | (static_cast<int64_t>((std::clamp)(camResizeLimit.load(), 20, 300) / 5) << 16) | (static_cast<int64_t>(alphaMode) << 24) | (static_cast<int64_t>(myAlpha) << 32) | (static_cast<int64_t>(alphaMin) << 40) | (static_cast<int64_t>(alphaMax) << 48);
            const int bMode = (std::clamp)(camWinBlurMode.load(), 0, 2), bMy = (std::clamp)(camWinBlurMy.load(), 0, 3), bMin = (std::clamp)(camWinBlurMin.load(), 0, 3), bMax = (std::clamp)(camWinBlurMax.load(), bMin, 3);
            const int bStart = camBlurAnnounce.load() && camBlurOn.load() ? (std::clamp)(camBlurSecs.load(), 1, 30) : 0;   // announced only when I ticked 'tell my opponent'
            int xMask = 0;   // my extra cameras I can serve right now (bit 0 = camera 2, bit 1 = camera 3)
            for (int k = 0; k < 2; ++k) if (master && !blocked && CamSendN() > k + 1 && camShare.load() && camX[k].share.load() && camX[k].live.load()) xMask |= 1 << k;
            const int myWatchN = (std::clamp)(camWatchCount.load(), 1, 3);   // how many of my opponent's cameras I look at
            const int ext2 = bMode | (bMy << 4) | (bMin << 8) | (bMax << 12) | (bStart << 16) | (xMask << 24) | (myWatchN << 26);
            if (status != camLastStatus || ext != camLastExt || ext2 != camLastExt2 || now >= camNextStatus) {
                CamSendStatus(remote, static_cast<uint8_t>(status), static_cast<uint8_t>(resizeMode), static_cast<uint8_t>((std::clamp)(camMySize.load(), 40, 300) / 5), static_cast<uint8_t>((std::clamp)(camResizeLimit.load(), 20, 300) / 5),
                    static_cast<uint8_t>(alphaMode), static_cast<uint8_t>(myAlpha), static_cast<uint8_t>(alphaMin), static_cast<uint8_t>(alphaMax),
                    static_cast<uint8_t>(bMode), static_cast<uint8_t>(bMy), static_cast<uint8_t>(bMin), static_cast<uint8_t>(bMax), static_cast<uint8_t>(bStart), static_cast<uint8_t>(xMask), static_cast<uint8_t>(myWatchN));
                camLastStatus = status; camLastExt = ext; camLastExt2 = ext2; camNextStatus = now + 1000;
            }
            const int rs = camRemoteStatus.load();
            const bool remoteCanSend = rs >= 0 && (rs & (CamStatMaster | CamStatLive | CamStatSharing | CamStatMyOn)) == (CamStatMaster | CamStatLive | CamStatSharing | CamStatMyOn);
            if (master && camWatch.load() && !camStreamHide.load() && !camMuteHide.load() && remoteCanSend && !hold && !blocked && now >= camNextRequest) {
                camNextRequest = now + 1000;
                const int xm = camRemoteExtra.load() & 3; int nWatch = 1; for (int k = 0; k < 2; ++k) if (((xm >> k) & 1) && camX[k].watch.load()) ++nWatch;
                camMultiNowRecv = nWatch; const int rStyle = camMultiRecv.load();   // the opponent shows more than one camera: ask for smaller pictures (smart safety, can be switched off)
                const int ask0 = (std::min)((std::clamp)(camAskFps.load(), 0, kCamRanks - 1), CamPolicyFpsCap(rStyle, nWatch, 0));
                camWantLevel = CamFitCap((std::min)((std::clamp)(camRxMax.load(), 0, kCamLevelCount - 1), CamPolicyLevelCap(rStyle, nWatch, 0)), ask0, camRxCap.load());   // download limit: with a higher frame rate the size I ask for drops to fit
                CamSendSmall(remote, 3, static_cast<uint8_t>(camWantLevel.load()), static_cast<uint8_t>(ask0 + 1));
                for (int k = 0; k < 2; ++k) if (((xm >> k) & 1) && camX[k].watch.load()) {
                    const int fpsAsk = (std::min)((std::clamp)(camX[k].askFps.load(), 0, kCamRanks - 1), CamPolicyFpsCap(rStyle, nWatch, k + 1));
                    const int lvl = CamFitCap((std::min)((std::clamp)(camX[k].rxMax.load(), 0, kCamLevelCount - 1), CamPolicyLevelCap(rStyle, nWatch, k + 1)), fpsAsk, camRxCap.load());
                    camX[k].wantLevel = lvl;
                    uint8_t rq[9] = {'T', '8', 'V', 'K', 1, 4, static_cast<uint8_t>(k + 1), static_cast<uint8_t>(lvl), static_cast<uint8_t>(fpsAsk + 1)};
                    messages->SendMessageToUser(remote, rq, sizeof(rq), k_nSteamNetworkingSend_UnreliableNoDelay, CamChannel);
                }
            }
            const bool serving = master && camShare.load() && camMyOn.load() && camServeUntil.load() > now && now >= camPausedUntil && !hold && !blocked;   // the camera opens by itself while the opponent asks for it
            if (!master || !camShare.load() || !camMyOn.load() || hold || blocked) { camServeUntil = 0; camQueue.clear(); camQueueNext = 0; for (int k = 0; k < 2; ++k) camX[k].serveUntil = 0; }
            if (serving && !camServeStart) { camServeStart = now; CamLog("EVENT  opponent is watching: my camera picture is now being sent"); }
            else if (!serving && camServeStart) { camServeStart = 0; CamLog("EVENT  my camera picture stopped being sent"); }
            bool xs[2] = {false, false}; int nSrv = serving ? 1 : 0;   // which extra cameras are being watched right now
            for (int k = 0; k < 2; ++k) { xs[k] = master && camShare.load() && camMyOn.load() && !hold && !blocked && CamSendN() > k + 1 && camX[k].share.load() && camX[k].serveUntil.load() > now && now >= camPausedUntil; if (xs[k]) ++nSrv; }
            const int sStyle = camMultiSend.load(); camMultiNowSend = (std::max)(1, nSrv);
            camMultiCap0 = CamPolicyLevelCap(sStyle, nSrv, 0); camMultiFps0 = CamPolicyFpsCap(sStyle, nSrv, 0);
            CamLagGuard(now, remote, serving);
            if (camMultiCap0 < 4 || camMultiFps0 < kCamRanks - 1) { camEffLevel = (std::min)(camEffLevel.load(), camMultiCap0); camEffFpsRank = (std::min)(camEffFpsRank.load(), camMultiFps0); }   // smart safety: more than one camera flows, camera 1 steps down a little
            if (serving && camLagState.load() != 2) {
                if (camTxSeq.load() != camTxSeen) {   // a new picture: it replaces whatever is still waiting (the newest picture always wins)
                    std::vector<uint8_t> jpeg; int level = 0;
                    { std::lock_guard lock(camTxMutex); camTxSeen = camTxSeq.load(); jpeg = camTxJpeg; level = camTxLevel.load(); }
                    camQueue.clear(); camQueueNext = 0; ++camFrameId;
                    const size_t count = (jpeg.size() + CamChunk - 1) / CamChunk;
                    if (!jpeg.empty() && count > 0 && count <= 90) {
                        for (size_t i = 0; i < count; ++i) {
                            const size_t offset = i * CamChunk, length = (std::min)(CamChunk, jpeg.size() - offset);
                            std::vector<uint8_t> pkt(CamHeader + length);
                            memcpy(pkt.data(), "T8VK", 4); pkt[4] = 1; pkt[5] = 2; pkt[6] = static_cast<uint8_t>(camFrameId); pkt[7] = static_cast<uint8_t>(camFrameId >> 8);
                            pkt[8] = static_cast<uint8_t>(i); pkt[9] = static_cast<uint8_t>(count); pkt[10] = static_cast<uint8_t>(level);
                            memcpy(pkt.data() + CamHeader, jpeg.data() + offset, length);
                            camQueue.push_back(std::move(pkt));
                        }
                        ++camTxFrames;
                    }
                }
                // pacing: a token bucket keeps the upload at the level's budget (with a little room), so the pictures never flood the link
                const int level = (std::clamp)(camEffLevel.load(), 0, kCamLevelCount - 1);
                const double rate = CamBudgetOf(level, camEffFpsRank.load()) * 1024.0 * 1.3;
                if (!camTokenAt) camTokenAt = now;
                camTokens = (std::min)(camTokens + (now - camTokenAt) * rate / 1000.0, rate * 0.25 + 1500.0); camTokenAt = now;
                while (camQueueNext < camQueue.size() && camTokens >= static_cast<double>(camQueue[camQueueNext].size())) {
                    const auto& pkt = camQueue[camQueueNext++];
                    messages->SendMessageToUser(remote, pkt.data(), static_cast<uint32>(pkt.size()), k_nSteamNetworkingSend_UnreliableNoDelay, CamChannel);
                    camTokens -= static_cast<double>(pkt.size()); camTxBytes += pkt.size();
                }
            } else { camQueue.clear(); camQueueNext = 0; camTokenAt = 0; camTokens = 0; }
            // ---- cameras 2 and 3: the extra pictures follow the same rules, one step lower while the lag guard has lowered anything, and they stop first when sending pauses
            for (int k = 0; k < 2; ++k) {
                CamExtraState& X = camX[k]; XTx& T = xtx[k];
                if (!(xs[k] && camLagState.load() != 2)) { T.q.clear(); T.next = 0; T.tokenAt = 0; T.tokens = 0; continue; }
                const bool lagged = camLagState.load() > 0;
                int lvl = (std::min)({(std::clamp)(X.requestedLevel.load(), 0, kCamLevelCount - 1), (std::clamp)(X.sendMax.load(), 0, kCamLevelCount - 1), CamPolicyLevelCap(sStyle, nSrv, k + 1), lagged ? (std::max)(0, camLagCap - 1) : 4, camAuto.load() ? camAutoLevel : 4});   // Auto quality also holds the extra cameras at the level the connection allows
                const int rank = (std::min)({(std::clamp)(X.requestedFps.load(), 0, kCamRanks - 1), (std::clamp)(X.sendFps.load(), 0, kCamRanks - 1), CamPolicyFpsCap(sStyle, nSrv, k + 1), lagged ? 1 : kCamRanks - 1});
                if (rank >= 2) lvl = CamFitCap(lvl, rank, camUpCap.load());
                X.effLevel = lvl; X.effFpsRank = rank;
                if (X.txSeq.load() != T.seen) {
                    std::vector<uint8_t> jpeg; int level = 0;
                    { std::lock_guard lock(X.txMutex); T.seen = X.txSeq.load(); jpeg = X.txJpeg; level = X.txLevel.load(); }
                    T.q.clear(); T.next = 0; ++T.fid;
                    const size_t count = (jpeg.size() + CamChunk - 1) / CamChunk;
                    if (!jpeg.empty() && count > 0 && count <= 90) {
                        for (size_t i = 0; i < count; ++i) {
                            const size_t offset = i * CamChunk, length = (std::min)(CamChunk, jpeg.size() - offset);
                            std::vector<uint8_t> pkt(CamHeader + length);
                            memcpy(pkt.data(), "T8VK", 4); pkt[4] = 1; pkt[5] = 5; pkt[6] = static_cast<uint8_t>(T.fid); pkt[7] = static_cast<uint8_t>(T.fid >> 8);
                            pkt[8] = static_cast<uint8_t>(i); pkt[9] = static_cast<uint8_t>(count); pkt[10] = static_cast<uint8_t>((level & 15) | ((k + 1) << 4));
                            memcpy(pkt.data() + CamHeader, jpeg.data() + offset, length);
                            T.q.push_back(std::move(pkt));
                        }
                        ++camTxFrames;
                    }
                }
                const double rate = CamBudgetOf(lvl, rank) * 1024.0 * 1.3;
                if (!T.tokenAt) T.tokenAt = now;
                T.tokens = (std::min)(T.tokens + (now - T.tokenAt) * rate / 1000.0, rate * 0.25 + 1500.0); T.tokenAt = now;
                while (T.next < T.q.size() && T.tokens >= static_cast<double>(T.q[T.next].size())) {
                    const auto& pkt = T.q[T.next++];
                    messages->SendMessageToUser(remote, pkt.data(), static_cast<uint32>(pkt.size()), k_nSteamNetworkingSend_UnreliableNoDelay, CamChannel);
                    T.tokens -= static_cast<double>(pkt.size()); camTxBytes += pkt.size();
                }
            }
        }
        if (now - camStatAt >= 1000) {   // numbers for the "Camera cost" readout
            const uint64_t dt = camStatAt ? now - camStatAt : 1000; camStatAt = now;
            camUpKBs = static_cast<int>(camTxBytes * 1000 / dt / 1024); camDownKBs = static_cast<int>(camRxBytes * 1000 / dt / 1024); camTxFps = static_cast<int>(camTxFrames * 1000 / dt);
            camTxBytes = camRxBytes = 0; camTxFrames = 0;
        }
        for (int batch = 0; batch < 6; ++batch) {
            SteamNetworkingMessage_t* incoming[16]{};
            const int count = messages->ReceiveMessagesOnChannel(CamChannel, incoming, 16);
            if (count <= 0) break;
            for (int i = 0; i < count && i < 16; ++i) {
                auto* m = incoming[i];
                if (!m) continue;
                const auto* b = static_cast<const uint8_t*>(m->m_pData);
                if (pro && b && m->m_cbSize >= 7 && memcmp(b, "T8VK", 4) == 0 && b[4] == 1 && m->m_identityPeer.GetSteamID64() == selected->remoteSteam) {
                    if (b[5] == 1) {
                        camRemoteStatus = b[6] & 63; camRemoteStatusAt = now;
                        if (m->m_cbSize >= 10 && b[7] <= 2) { camRemoteMode = b[7]; camRemoteSize = (std::clamp<int>)(b[8] * 5, 40, 300); camRemoteLimit = (std::clamp<int>)(b[9] * 5, 20, 300); }
                        else camRemoteMode = 0;   // an older Pro build (or garbage): no restriction announced
                        if (m->m_cbSize >= 14 && b[10] <= 2) { camRemoteAlphaMode = b[10]; camRemoteAlpha = (std::clamp<int>)(b[11], 20, 100); camRemoteAlphaMin = (std::clamp<int>)(b[12], 20, 100); camRemoteAlphaMax = (std::clamp<int>)(b[13], camRemoteAlphaMin.load(), 100); }
                        else camRemoteAlphaMode = 0;
                        if (m->m_cbSize >= 18 && b[14] <= 2) { camRemoteWinBlurMode = b[14]; camRemoteWinBlur = (std::clamp<int>)(b[15], 0, 3); camRemoteWinBlurMin = (std::clamp<int>)(b[16], 0, 3); camRemoteWinBlurMax = (std::clamp<int>)(b[17], camRemoteWinBlurMin.load(), 3); }
                        else camRemoteWinBlurMode = 0;
                        camRemoteBlurStart = (m->m_cbSize >= 19) ? (std::clamp<int>)(b[18], 0, 30) : 0;
                        camRemoteWatch = (m->m_cbSize >= 21) ? (std::clamp<int>)(b[20], 1, 3) : 3;   // how many of my cameras the opponent looks at (older builds: all)
                        camRemoteExtra = (m->m_cbSize >= 20) ? (b[19] & 3) : 0;   // which extra cameras the opponent can send (older builds: none)
                    }
                    else if (b[5] == 3) {
                        if (master && camShare.load() && camMyOn.load() && !camBlockedNow.load()) {
                            if (camServeUntil.load() <= now) {   // someone starts watching: blurred for the first seconds (if I chose that), and no old picture is ever sent
                                if (camBlurOn.load()) camBlurUntil = now + static_cast<uint64_t>((std::clamp)(camBlurSecs.load(), 1, 30)) * 1000;
                                std::lock_guard lock(camTxMutex); camTxJpeg.clear();
                            }
                            camServeUntil = now + 3000; camRequestedLevel = (std::min<int>)(b[6], kCamLevelCount - 1); camRequestedFps = (m->m_cbSize >= 8 && b[7] >= 1 && b[7] <= kCamRanks) ? b[7] - 1 : 1; }
                    } else if (b[5] == 4 && m->m_cbSize >= 9) {   // the opponent asks for my camera 2 or 3
                        const int k = b[6] - 1;
                        if (k >= 0 && k < 2 && master && camShare.load() && camMyOn.load() && !camBlockedNow.load() && CamSendN() > k + 1 && camX[k].share.load()) {
                            CamExtraState& X = camX[k];
                            if (X.serveUntil.load() <= now) {
                                if (camBlurOn.load()) camBlurUntil = now + static_cast<uint64_t>((std::clamp)(camBlurSecs.load(), 1, 30)) * 1000;
                                std::lock_guard lock(X.txMutex); X.txJpeg.clear();
                            }
                            X.serveUntil = now + 3000; X.requestedLevel = (std::min<int>)(b[7], kCamLevelCount - 1); X.requestedFps = (b[8] >= 1 && b[8] <= kCamRanks) ? b[8] - 1 : 1;
                        }
                    } else if (b[5] == 5 && m->m_cbSize > CamHeader && m->m_cbSize <= CamHeader + CamChunk && master && camWatch.load() && !camStreamHide.load() && !camMuteHide.load() && !camBlockedNow.load() && (b[10] >> 4) >= 1 && (b[10] >> 4) <= 2 && camX[(b[10] >> 4) - 1].watch.load()) {
                        const int k = (b[10] >> 4) - 1; XRx& R = xrx[k];
                        const uint16_t fid = static_cast<uint16_t>(b[6] | (b[7] << 8)); const int idx = b[8], total = b[9];
                        if (total >= 1 && total <= 90 && idx < total) {
                            const bool newer = !R.active || static_cast<int16_t>(fid - R.id) > 0;
                            if (newer) { R.active = true; R.id = fid; R.count = total; R.got = 0; R.size = 0; R.startedAt = now; R.chunks.assign(total, {}); }
                            if (fid == R.id && total == R.count && R.chunks[idx].empty()) {
                                R.chunks[idx].assign(b + CamHeader, b + m->m_cbSize); R.size += R.chunks[idx].size(); ++R.got; camRxBytes += m->m_cbSize;
                                if (R.got == R.count && R.size <= 90000) {
                                    std::vector<uint8_t> whole; whole.reserve(R.size);
                                    for (const auto& c : R.chunks) whole.insert(whole.end(), c.begin(), c.end());
                                    if (whole.size() > 4 && whole[0] == 0xFF && whole[1] == 0xD8 && whole[2] == 0xFF) { std::lock_guard lock(camX[k].rxMutex); camX[k].rxJpeg = std::move(whole); ++camX[k].rxSeq; }
                                    R.active = false; R.chunks.clear();
                                }
                            }
                        }
                    } else if (b[5] == 2 && m->m_cbSize > CamHeader && m->m_cbSize <= CamHeader + CamChunk && master && camWatch.load() && !camStreamHide.load() && !camMuteHide.load() && !camBlockedNow.load()) {
                        const uint16_t fid = static_cast<uint16_t>(b[6] | (b[7] << 8)); const int idx = b[8], total = b[9];
                        if (total >= 1 && total <= 90 && idx < total) {
                            const bool newer = !camRxActive || static_cast<int16_t>(fid - camRxId) > 0;
                            if (newer) { camRxActive = true; camRxId = fid; camRxCount = total; camRxGot = 0; camRxSize = 0; camRxStartedAt = now; camRxChunks.assign(total, {}); }
                            if (fid == camRxId && total == camRxCount && camRxChunks[idx].empty()) {
                                camRxChunks[idx].assign(b + CamHeader, b + m->m_cbSize); camRxSize += camRxChunks[idx].size(); ++camRxGot; camRxBytes += m->m_cbSize;
                                if (camRxGot == camRxCount && camRxSize <= 90000) {
                                    std::vector<uint8_t> whole; whole.reserve(camRxSize);
                                    for (const auto& c : camRxChunks) whole.insert(whole.end(), c.begin(), c.end());
                                    if (whole.size() > 4 && whole[0] == 0xFF && whole[1] == 0xD8 && whole[2] == 0xFF) { std::lock_guard lock(camRxMutex); camRxJpeg = std::move(whole); ++camRxSeq; }   // only a real JPEG goes to the decoder
                                     camRxActive = false; camRxChunks.clear();
                                }
                            }
                        }
                    }
                }
                m->Release();
            }
            if (count < 16) break;
        }
        for (int k = 0; k < 2; ++k) if (xrx[k].active && now - xrx[k].startedAt > 1500) { ++camRxDropped; xrx[k].active = false; xrx[k].chunks.clear(); }
        if (camRxActive && now - camRxStartedAt > 1500) { ++camRxDropped; CamLog("EVENT  a received camera picture never completed (" + std::to_string(camRxGot) + " of " + std::to_string(camRxCount) + " parts) - lost on the way"); camRxActive = false; camRxChunks.clear(); }   // a picture that never completed
    }
    // ---- Sharing a saved setup (own channel 21566, Pro build to Pro build only; the original mod never reads this channel).
    // "T8VS", ver 1. type 1 offer (id, kind, chunk count, total bytes, setting count, name), type 2 data chunk (id, index, bytes), type 3 reply (id, 1 accept / 2 decline / 3 busy / 4 off).
    // Nothing is sent until the other player accepts. Chunks are small, reliable and one every 250 ms, and wait while the connection shows trouble.
    static constexpr int ShareChannel = 21566;
    static constexpr uint32_t ShareMax = 60000; static constexpr size_t ShareChunk = 1000;
    struct ShareJob { bool active = false; uint64_t to = 0; uint16_t id = 0; std::vector<std::string> chunks; int stage = 0; uint64_t at = 0, nextAt = 0; size_t next = 0; std::string who; std::vector<uint8_t> offer; uint64_t retryAt = 0; int busyCount = 0; } shareJob;
    std::vector<std::string> shareRx; int shareRxGot = 0; uint64_t shareRxAt = 0, shareNextOffer = 0; uint16_t shareIdCounter = 0;
    void ShareSetStatus(const std::string& s) { std::lock_guard lock(shareMutex); shareStatus = s; }
    bool ShareEligible(uint64_t id, bool inLounge) {
        if (!id) return false;
        if (selected && id == selected->remoteSteam) return true;
        if (inLounge) for (const auto& [pid, peer] : lounge.Peers()) { (void)peer; if (pid == id) return true; }
        return false;
    }
    void ShareSend(uint64_t to, const uint8_t* d, size_t n) { messages->SendMessageToUser(Identity(to), d, static_cast<uint32>(n), k_nSteamNetworkingSend_Reliable, ShareChannel); }
    void ShareReply(uint64_t to, uint16_t id, uint8_t code) { const uint8_t p[9] = {'T', '8', 'V', 'S', 1, 3, static_cast<uint8_t>(id), static_cast<uint8_t>(id >> 8), code}; ShareSend(to, p, sizeof p); }
    void ShareTick(bool inLounge) {
        if (!messages) return;
        const uint64_t now = GetTickCount64();
        const bool allow = shareAllow.load() || shareFriendsOnly.load();   // friends-only still lets me SEND to anyone; it only limits who may send to me
        const bool here = selected || inLounge;
        if (!here) {   // nobody to talk to: drop everything
            if (shareJob.active) { shareJob = ShareJob{}; shareProgress = -1; }
            std::lock_guard lock(shareMutex); shareIn = ShareInOffer{}; shareOutValid = false;
        }
        // ---- my request to send
        ShareOutReq req; bool haveReq = false;
        { std::lock_guard lock(shareMutex); if (shareOutValid) { req = std::move(shareOutReq); shareOutValid = false; haveReq = true; } }
        if (haveReq) {
            if (!allow) ShareSetStatus("Sharing is switched off. Tick 'Allow sharing' in the Master save window first.");
            else if (shareJob.active) ShareSetStatus("Another send is still in progress. Wait for it to finish.");
            else if (!ShareEligible(req.to, inLounge)) ShareSetStatus("That player is no longer in your match or lobby.");
            else if ((BlockOf(req.to) & 7) == 7 || [&] { std::lock_guard lock(shareMutex); return shareBlocked.count(req.to) != 0; }()) ShareSetStatus("Not sent: you blocked this player. Unblock them first.");
            else if (req.text.empty() || req.text.size() > ShareMax) ShareSetStatus("That setup is too big to share.");
            else {
                shareJob = ShareJob{}; shareJob.active = true; shareJob.to = req.to; shareJob.id = ++shareIdCounter; shareJob.stage = 1; shareJob.at = now;
                for (size_t o = 0; o < req.text.size(); o += ShareChunk) shareJob.chunks.push_back(req.text.substr(o, ShareChunk));
                std::string nm = req.name.substr(0, 32); shareJob.who = HistName(req.to);
                std::vector<uint8_t> pkt(18 + nm.size());
                memcpy(pkt.data(), "T8VS", 4); pkt[4] = 1; pkt[5] = 1; pkt[6] = static_cast<uint8_t>(shareJob.id); pkt[7] = static_cast<uint8_t>(shareJob.id >> 8);
                pkt[8] = static_cast<uint8_t>(req.kind); pkt[9] = static_cast<uint8_t>(shareJob.chunks.size()); pkt[10] = static_cast<uint8_t>(shareJob.chunks.size() >> 8);
                const uint32_t total = static_cast<uint32_t>(req.text.size()); memcpy(pkt.data() + 11, &total, 4);
                pkt[15] = static_cast<uint8_t>(req.settings); pkt[16] = static_cast<uint8_t>(req.settings >> 8); pkt[17] = static_cast<uint8_t>(nm.size());
                memcpy(pkt.data() + 18, nm.data(), nm.size());
                shareJob.offer = pkt;   // kept so a "busy" answer can be retried automatically
                ShareSend(req.to, pkt.data(), pkt.size());
                ShareSetStatus("Offer sent. Waiting for them to answer...");
            }
        }
        // ---- my answer to an offer
        const int answer = shareAnswer.exchange(0);
        if (answer) {
            ShareInOffer o; { std::lock_guard lock(shareMutex); o = shareIn; }
            if (o.state == 1) {
                if (answer == 1 && allow && ShareEligible(o.from, inLounge)) {
                    ShareReply(o.from, o.id, 1); shareRx.assign(static_cast<size_t>(o.chunks), {}); shareRxGot = 0; shareRxAt = now;
                    std::lock_guard lock(shareMutex); shareIn.state = 2;
                } else { ShareReply(o.from, o.id, answer == 1 ? 4 : 2); std::lock_guard lock(shareMutex); shareIn = ShareInOffer{}; }
            }
        }
        // ---- timeouts and the sending side
        { std::lock_guard lock(shareMutex);
          if (shareIn.state == 1 && now - shareIn.at > 90000) { ShareReply(shareIn.from, shareIn.id, 2); shareIn = ShareInOffer{}; }
          if (shareIn.state == 2 && now - shareRxAt > 30000) { shareIn = ShareInOffer{}; shareRx.clear(); shareStatus = "An incoming setup did not finish and was dropped."; } }
        if (shareJob.active) {
            if (!allow || !ShareEligible(shareJob.to, inLounge)) { shareJob = ShareJob{}; shareProgress = -1; ShareSetStatus("Sending stopped (sharing off, or the player left)."); }
            else if (shareJob.stage == 1 && now - shareJob.at > 60000) { const bool wasBusy = shareJob.busyCount > 0; shareJob = ShareJob{}; ShareSetStatus(wasBusy ? "They stayed busy with other offers. Try again later." : "No answer. They may not use the Pro build, or have sharing off or the window closed."); }
            else if (shareJob.stage == 1 && shareJob.retryAt && now >= shareJob.retryAt && !shareJob.offer.empty()) { shareJob.retryAt = 0; ShareSend(shareJob.to, shareJob.offer.data(), shareJob.offer.size()); }
            else if (shareJob.stage == 2 && now >= shareJob.nextAt && camLagState.load() == 0) {   // paused while the connection shows trouble
                const std::string& c = shareJob.chunks[shareJob.next];
                std::vector<uint8_t> pkt(10 + c.size());
                memcpy(pkt.data(), "T8VS", 4); pkt[4] = 1; pkt[5] = 2; pkt[6] = static_cast<uint8_t>(shareJob.id); pkt[7] = static_cast<uint8_t>(shareJob.id >> 8);
                pkt[8] = static_cast<uint8_t>(shareJob.next); pkt[9] = static_cast<uint8_t>(shareJob.next >> 8); memcpy(pkt.data() + 10, c.data(), c.size());
                ShareSend(shareJob.to, pkt.data(), pkt.size());
                ++shareJob.next; shareJob.nextAt = now + 250; shareProgress = static_cast<int>(shareJob.next * 100 / shareJob.chunks.size());
                if (shareJob.next >= shareJob.chunks.size()) { shareJob = ShareJob{}; shareProgress = -1; ShareSetStatus("Sent. It is in their list now (they still choose whether to load it)."); }
            }
        }
        // ---- incoming (always drained so nothing queues)
        for (int batch = 0; batch < 4; ++batch) {
            SteamNetworkingMessage_t* incoming[8]{};
            const int count = messages->ReceiveMessagesOnChannel(ShareChannel, incoming, 8);
            if (count <= 0) break;
            for (int i = 0; i < count && i < 8; ++i) {
                auto* m = incoming[i]; if (!m) continue;
                const auto* b = static_cast<const uint8_t*>(m->m_pData); const size_t n = m->m_cbSize;
                const uint64_t sender = m->m_identityPeer.GetSteamID64();
                if (here && b && n >= 9 && memcmp(b, "T8VS", 4) == 0 && b[4] == 1 && ShareEligible(sender, inLounge)) {
                    const uint16_t id = static_cast<uint16_t>(b[6] | (b[7] << 8));
                    if (b[5] == 1 && n >= 18) {
                        const size_t nl = b[17]; const char kind = static_cast<char>(b[8]); const int chunks = b[9] | (b[10] << 8);
                        uint32_t total = 0; memcpy(&total, b + 11, 4);
                        bool blocked = false, busy = false, isFriend = false;
                        { std::lock_guard lock(shareMutex); blocked = shareBlocked.count(sender) != 0; busy = shareIn.state != 0; isFriend = shareFriends.count(sender) != 0; }
                        if ((BlockOf(sender) & 7) == 7) blocked = true;   // fully blocked in the Players list (voice, text and camera)
                        if (n < 18 + nl || nl > 32 || !strchr("v01234", kind) || kind == 0 || total == 0 || total > ShareMax || chunks != static_cast<int>((total + ShareChunk - 1) / ShareChunk)) {}
                        else if (blocked) ShareReply(sender, id, 5);   // same wording as "sharing off" on their side: a blocked player is not singled out
                        else if (!allow) ShareReply(sender, id, 4);
                        else if (shareFriendsOnly.load() && !isFriend) ShareReply(sender, id, 6);
                        else if (busy || now < shareNextOffer) ShareReply(sender, id, 3);
                        else {
                            ShareInOffer o; o.state = 1; o.from = sender; o.id = id; o.kind = kind; o.chunks = chunks; o.total = total; o.at = now; o.settings = b[15] | (b[16] << 8);
                            for (size_t k = 0; k < nl; ++k) { const char c = static_cast<char>(b[18 + k]); if (c >= 0x20 && c < 0x7F) o.name += c; }
                            shareNextOffer = now + 10000;
                            std::lock_guard lock(shareMutex); shareIn = o;
                        }
                    } else if (b[5] == 3 && n >= 9 && shareJob.active && shareJob.stage == 1 && sender == shareJob.to && id == shareJob.id) {
                        if (b[8] == 1) { shareJob.stage = 2; shareJob.nextAt = now; ShareSetStatus("Accepted. Sending..."); }
                        else if (b[8] == 3) { shareJob.retryAt = now + 5000; ++shareJob.busyCount; ShareSetStatus("They are busy with another offer. Trying again automatically..."); }
                        else { const char* why = b[8] == 2 ? "They declined." : b[8] == 5 ? "This player is not accepting files from you." : b[8] == 6 ? "This player only accepts files from friends." : "This player does not accept files (sharing is switched off)."; shareJob = ShareJob{}; ShareSetStatus(why); }
                    } else if (b[5] == 2 && n > 10 && n <= 10 + ShareChunk) {
                        std::lock_guard lock(shareMutex);
                        if (shareIn.state == 2 && sender == shareIn.from && id == shareIn.id) {
                            const int idx = b[8] | (b[9] << 8);
                            if (idx >= 0 && idx < static_cast<int>(shareRx.size()) && shareRx[idx].empty()) {
                                shareRx[idx].assign(reinterpret_cast<const char*>(b + 10), n - 10); ++shareRxGot; shareRxAt = now;
                                if (shareRxGot == static_cast<int>(shareRx.size())) {
                                    std::string whole; for (const auto& c : shareRx) whole += c;
                                    if (whole.size() == shareIn.total) { shareInText = std::move(whole); shareInFrom = shareIn.from; shareInReady = true; }
                                    else shareStatus = "An incoming setup was damaged and was dropped.";
                                    shareRx.clear(); shareIn = ShareInOffer{};
                                }
                            }
                        }
                    }
                }
                m->Release();
            }
            if (count < 8) break;
        }
    }
    // ---- Opponent controller display (own channel 21564). "T8VI", ver 1, type 1 request / 2 state / 3 denied.
    // The viewer asks about once a second, only when the opponent has shown they run the Pro build; the sender then streams a small
    // unreliable state packet about 30 times a second for 3 seconds per request, only if they allow it. Always drained so nothing queues.
    static constexpr int InputChannel = 21564;
    uint64_t inputNextRequest = 0, inputNextState = 0, inputNextDenied = 0;
    void InputTick(bool inLounge) {
        if (!messages) return;
        const auto now = GetTickCount64();
        const bool active = selected && !inLounge;
        if (active) {
            const auto remote = Identity(selected->remoteSteam);
            if (inputWantUntil.load() > now && remoteFlags.load() >= 0 && now >= inputNextRequest) {
                inputNextRequest = now + 1000;
                uint8_t pkt[6] = {'T','8','V','I', 1, 1};
                messages->SendMessageToUser(remote, pkt, sizeof(pkt), k_nSteamNetworkingSend_UnreliableNoDelay, InputChannel);
            }
            if (inputServeUntil.load() > now && inputAllow.load() && now >= inputNextState) {
                inputNextState = now + 33;
                InputShare share; { std::lock_guard lock(inputMutex); share = localInputShare; }
                if (share.at && now - share.at < 500) {
                    uint8_t pkt[35]{'T','8','V','I', 1, 2};
                    pkt[6] = static_cast<uint8_t>(share.kind); pkt[7] = static_cast<uint8_t>(static_cast<int8_t>(share.dx)); pkt[8] = static_cast<uint8_t>(static_cast<int8_t>(share.dy));
                    pkt[9] = share.on; pkt[10] = (std::min<uint8_t>)(share.nKeys, 6);
                    memcpy(pkt + 11, share.keys, 24);
                    messages->SendMessageToUser(remote, pkt, sizeof(pkt), k_nSteamNetworkingSend_UnreliableNoDelay, InputChannel);
                }
            }
        }
        for (int batch = 0; batch < 4; ++batch) {
            SteamNetworkingMessage_t* incoming[8]{};
            const int count = messages->ReceiveMessagesOnChannel(InputChannel, incoming, 8);
            if (count <= 0) break;
            for (int i = 0; i < count && i < 8; ++i) {
                auto* m = incoming[i];
                if (!m) continue;
                const auto* b = static_cast<const uint8_t*>(m->m_pData);
                const uint64_t sender = m->m_identityPeer.GetSteamID64();
                if (active && b && m->m_cbSize >= 6 && memcmp(b, "T8VI", 4) == 0 && b[4] == 1 && sender == selected->remoteSteam) {
                    if (b[5] == 1) {   // request
                        if (inputAllow.load()) inputServeUntil = now + 3000;
                        else if (now >= inputNextDenied) {
                            inputNextDenied = now + 1000;
                            uint8_t pkt[6] = {'T','8','V','I', 1, 3};
                            messages->SendMessageToUser(Identity(sender), pkt, sizeof(pkt), k_nSteamNetworkingSend_UnreliableNoDelay, InputChannel);
                        }
                    } else if (b[5] == 2 && m->m_cbSize == 35) {   // state
                        InputShare s; s.kind = (std::min<int>)(b[6], 2); s.dx = static_cast<int8_t>(b[7]); s.dy = static_cast<int8_t>(b[8]);
                        s.dx = std::clamp(s.dx, -1, 1); s.dy = std::clamp(s.dy, -1, 1);
                        s.on = b[9]; s.nKeys = (std::min<uint8_t>)(b[10], 6); memcpy(s.keys, b + 11, 24);
                        for (auto& k : s.keys) k[3] = 0;   // keys are labels of at most 3 characters + terminator
                        for (auto& k : s.keys) for (int c = 0; c < 3; ++c) if (static_cast<uint8_t>(k[c]) < 0x20 || static_cast<uint8_t>(k[c]) > 0x7E) k[c] = 0;
                        s.at = now;
                        std::lock_guard lock(inputMutex); remoteInputShare = s;
                    } else if (b[5] == 3) inputDeniedAt = now;
                }
                m->Release();
            }
            if (count < 8) break;
        }
    }
    // ---- Online moveset agreement (own channel 21567). "T8VM", ver 1, type 1 = presence: flags, cats, stamp (8), label length, label.
    // Sent about once a second to the paired opponent, only while my "play online" box is ticked. The original mod never reads this channel.
    static constexpr int MvsChannel = 21567;
    uint64_t mvsNextSend = 0;
    void MvsNetTick(bool inLounge) {
        if (!messages) return;
        const auto now = GetTickCount64();
        const bool active = selected && !inLounge;
        MvsNetMine mine; { std::lock_guard lock(mvsNetMutex); mine = mvsNetMine; }
        if (active && mine.on && now >= mvsNextSend) {
            mvsNextSend = now + 1000;
            uint8_t pkt[24 + 64]{'T','8','V','M', 1, 1};
            const size_t n = (std::min<size_t>)(mine.label.size(), 64);
            pkt[6] = mine.flags; pkt[7] = mine.cats; memcpy(pkt + 8, &mine.stamp, 8); pkt[16] = static_cast<uint8_t>(n);
            if (n) memcpy(pkt + 17, mine.label.data(), n);
            messages->SendMessageToUser(Identity(selected->remoteSteam), pkt, static_cast<uint32>(17 + n), k_nSteamNetworkingSend_UnreliableNoDelay, MvsChannel);
        }
        for (int batch = 0; batch < 4; ++batch) {
            SteamNetworkingMessage_t* incoming[8]{};
            const int count = messages->ReceiveMessagesOnChannel(MvsChannel, incoming, 8);
            if (count <= 0) break;
            for (int i = 0; i < count && i < 8; ++i) {
                auto* m = incoming[i];
                if (!m) continue;
                const auto* b = static_cast<const uint8_t*>(m->m_pData);
                const uint64_t sender = m->m_identityPeer.GetSteamID64();
                if (active && b && m->m_cbSize >= 17 && memcmp(b, "T8VM", 4) == 0 && b[4] == 1 && b[5] == 1 && sender == selected->remoteSteam && m->m_cbSize == static_cast<int>(17u + b[16])) {
                    MvsNetPeer p; p.have = true; p.at = now; p.from = sender; p.flags = b[6]; p.cats = b[7]; memcpy(&p.stamp, b + 8, 8);
                    for (int k = 0; k < b[16]; ++k) { const char c = static_cast<char>(b[17 + k]); if (static_cast<uint8_t>(c) >= 0x20 && static_cast<uint8_t>(c) < 0x7F) p.label.push_back(c); }
                    std::lock_guard lock(mvsNetMutex); mvsNetPeer = p;
                }
                m->Release();
            }
            if (count < 8) break;
        }
        if (!active) { std::lock_guard lock(mvsNetMutex); mvsNetPeer = {}; }
    }
    // ---- Engine settings (own channel 21568). "T8VE", ver 1, type 1 = presence, 18 bytes: flags, fps (2), fpsNow (2), delay, delayNow, upq.
    // Sent once a second to the paired opponent while my "opponent settings" master box is ticked. The original voice mod never reads this channel.
    static constexpr int EngChannel = 21568;
    uint64_t engNextSend = 0;
    void EngNetTick(bool inLounge) {
        if (!messages) return;
        const auto now = GetTickCount64();
        const bool active = selected && !inLounge;
        EngNetMine mine; { std::lock_guard lock(engNetMutex); mine = engNetMine; }
        if (active && mine.on && now >= engNextSend && !(mine.slow && mine.slowMs == 0)) {
            engNextSend = now + (mine.slow ? mine.slowMs : 1000);   // in a fight: the interval the person chose (default every 5 seconds; 0 = none)
            uint8_t pkt[18]{'T','8','V','E', 1, 1};
            pkt[6] = mine.flags; memcpy(pkt + 7, &mine.fps, 2); memcpy(pkt + 9, &mine.fpsNow, 2); pkt[11] = mine.delay; pkt[12] = mine.delayNow; pkt[13] = mine.upq;
            messages->SendMessageToUser(Identity(selected->remoteSteam), pkt, 14, k_nSteamNetworkingSend_UnreliableNoDelay, EngChannel);
        }
        for (int batch = 0; batch < 4; ++batch) {
            SteamNetworkingMessage_t* incoming[8]{};
            const int count = messages->ReceiveMessagesOnChannel(EngChannel, incoming, 8);
            if (count <= 0) break;
            for (int i = 0; i < count && i < 8; ++i) {
                auto* m = incoming[i];
                if (!m) continue;
                const auto* b = static_cast<const uint8_t*>(m->m_pData);
                const uint64_t sender = m->m_identityPeer.GetSteamID64();
                if (active && b && m->m_cbSize == 14 && memcmp(b, "T8VE", 4) == 0 && b[4] == 1 && b[5] == 1 && sender == selected->remoteSteam) {
                    EngNetPeer p; p.have = true; p.at = now; p.from = sender; p.flags = b[6]; memcpy(&p.fps, b + 7, 2); memcpy(&p.fpsNow, b + 9, 2); p.delay = b[11]; p.delayNow = b[12]; p.upq = b[13];
                    if (p.fps > 1000) p.fps = 1000; if (p.fpsNow > 1000) p.fpsNow = 1000; if (p.delay != 0xFF && p.delay > 20) p.delay = 20; if (p.delayNow != 0xFF && p.delayNow > 20) p.delayNow = 20;
                    std::lock_guard lock(engNetMutex); engNetPeer = p;
                }
                m->Release();
            }
            if (count < 8) break;
        }
        if (!active) { std::lock_guard lock(engNetMutex); engNetPeer = {}; }
    }
    // ---- Frame data state (own channel 21569). "T8VF", ver 1, type 1 = presence, 7 bytes: flags. Once a second on the loading screen, every 5 s in a fight, only while the overlay says it is a frame data build.
    static constexpr int FdChannel = 21569;
    uint64_t fdNextSend = 0;
    void FdNetTick(bool inLounge) {
        if (!messages) return;
        const auto now = GetTickCount64();
        const bool active = selected && !inLounge;
        FdNetMine mine; { std::lock_guard lock(fdNetMutex); mine = fdNetMine; }
        if (active && mine.on && now >= fdNextSend) {
            fdNextSend = now + (mine.slow ? 5000 : 1000);
            uint8_t pkt[7]{'T','8','V','F', 1, 1, mine.flags};
            messages->SendMessageToUser(Identity(selected->remoteSteam), pkt, 7, k_nSteamNetworkingSend_UnreliableNoDelay, FdChannel);
        }
        for (int batch = 0; batch < 4; ++batch) {
            SteamNetworkingMessage_t* incoming[8]{};
            const int count = messages->ReceiveMessagesOnChannel(FdChannel, incoming, 8);
            if (count <= 0) break;
            for (int i = 0; i < count && i < 8; ++i) {
                auto* m = incoming[i];
                if (!m) continue;
                const auto* b = static_cast<const uint8_t*>(m->m_pData);
                const uint64_t sender = m->m_identityPeer.GetSteamID64();
                if (active && b && m->m_cbSize == 7 && memcmp(b, "T8VF", 4) == 0 && b[4] == 1 && b[5] == 1 && sender == selected->remoteSteam) {
                    FdNetPeer p; p.have = true; p.at = now; p.from = sender; p.flags = b[6];
                    std::lock_guard lock(fdNetMutex); fdNetPeer = p;
                }
                m->Release();
            }
            if (count < 8) break;
        }
        if (!active) { std::lock_guard lock(fdNetMutex); fdNetPeer = {}; }
    }
    void ResearchTick(const IdentitySnapshot& snapshot, const IdentitySession& identities) {
        uint64_t localSteam = 0, remoteSteam = 0;
        bool placeholder = false;
        int slotIndex = 0, slotLocal = -1, slotLocalCount = 0;
        if (snapshot.status == IdentityReadStatus::Ok) {
            for (const auto& player : snapshot.players) {
                if (player.rawWords[0] == 1 && localSteam == 0) SteamCandidate(player.ids, localSteam);
                if (player.rawWords[0] == 1) { slotLocal = slotIndex; ++slotLocalCount; }
                if (player.rawWords[0] == 0) placeholder = true;
                ++slotIndex;
            }
        }
        snapshotLocalSlot = (snapshot.status == IdentityReadStatus::Ok && slotLocalCount == 1 && snapshot.players.size() == 2) ? slotLocal : -1;
        if (identities.HasVerifiedIdentityPair() && identities.Current())
            if (const auto pair = SelectedPair(*identities.Current())) remoteSteam = pair->remoteSteam;
        if (localSteam) earlyLocal = localSteam;
        research.Tick(placeholder, localSteam, remoteSteam, log);
    }
    IdentitySnapshot lastDump;
    bool haveDump = false;
    // Diagnostic only (voiceDebugLog): logs every identity record whenever the container changes, so the
    // "Opponent found!" screen can be inspected. Nothing here is shown in the UI or used for networking.
    void DumpIdentities(const IdentitySnapshot& snapshot) {
        if (!voiceDebugLog) { haveDump = false; return; }
        if (haveDump && snapshot == lastDump) return;
        lastDump = snapshot; haveDump = true;
        log("identity-dump status=%d root=%llx players=%zu", static_cast<int>(snapshot.status),
            static_cast<unsigned long long>(snapshot.root), snapshot.players.size());
        for (size_t i = 0; i < snapshot.players.size(); ++i) {
            const auto& pl = snapshot.players[i];
            log("identity-dump [%zu] addr=%llx words=%u,%u,%u,%u id0=%s id1=%s id2=%s id3=%s", i,
                static_cast<unsigned long long>(pl.address), pl.rawWords[0], pl.rawWords[1], pl.rawWords[2], pl.rawWords[3],
                pl.ids[0].c_str(), pl.ids[1].c_str(), pl.ids[2].c_str(), pl.ids[3].c_str());
        }
    }
    void Prepare(const IdentitySnapshot& snapshot) {
        DumpIdentities(snapshot);
        // Check SDK availability in the menu, before arranging the two-player test.
        if (messages || snapshot.status != IdentityReadStatus::Ok || GetTickCount64() < nextBind) return;
        const PlayerIdentity* local = nullptr;
        for (const auto& player : snapshot.players) {
            if (player.rawWords[0] != 1) continue;
            if (local) return;
            local = &player;
        }
        uint64_t steamId = 0;
        if (!local || !SteamCandidate(local->ids, steamId)) return;
        nextBind = GetTickCount64() + 5000;
        if (Bind(steamId)) {
            SetVoiceStatus("Steam ready; waiting for opponent");
        }
    }
    void Update(const IdentitySession& identities) {
        if (!identities.HasVerifiedIdentityPair() || !identities.Current()) { Stop(); return; }
        const auto& session = *identities.Current();
        const auto pair = SelectedPair(session);
        if (!pair) {
            Stop();
            if (reportedGeneration != session.generation) {
                reportedGeneration = session.generation;
                SetVoiceStatus("Unsupported opponent (Steam players only)");
                log("steam-probe skipped generation=%llu: pair is not a canonical Steam candidate",
                    static_cast<unsigned long long>(session.generation));
            }
            return;
        }
        if (selected && (generation != session.generation || *selected != *pair)) Stop();
        const uint64_t now = GetTickCount64();
        if (!selected) {
            if (!messages && now < nextBind) return;
            nextBind = now + 5000;
            if (!Bind(pair->localSteam)) return;
            ProbeProtocol::Nonce nonce{};
            if (BCryptGenRandom(nullptr, nonce.data(), static_cast<ULONG>(nonce.size()), BCRYPT_USE_SYSTEM_PREFERRED_RNG) != 0 ||
                ProbeProtocol::Empty(nonce)) { BindError("Could not generate a fresh handshake nonce."); return; }
            selected = *pair;
            peer = {}; peer.steamId = pair->remoteSteam;
            ResetRemoteAudioState();
            profile.Refresh(peer); PublishPeer(peer);
            nextStats = 0;
            generation = session.generation;
            handshake.Begin(*pair, nonce);
            sendSequence = receivedSequence = 0; haveSequence = false;
            sentAudio = receivedAudio = failedAudio = 0;
            SetVoiceStatus("Connecting to SteamID " + std::to_string(pair->remoteSteam));
            startedAt = now;
            lastAck = 0;
            nextHello = 0;
            lastSendResult = -1;
            noReplyShown = false;
            log("steam-probe started generation=%llu local=%llu remote=%llu channel=%d protocol=1",
                static_cast<unsigned long long>(generation), static_cast<unsigned long long>(pair->localSteam),
                static_cast<unsigned long long>(pair->remoteSteam), ProbeProtocol::Channel);
        }
        if (now >= nextHello) {
            if (const auto hello = handshake.Hello()) Send(*hello);
            nextHello = now + (handshake.Ready() ? 2000 : 1000);
        }
        const auto preference = peerPreferences.Get(selected->remoteSteam);
        audio.SetReceive(preference.volume, preference.is_mute, selected->remoteSteam);
        // Own channel only, bounded work. Sending HELLO in both directions
        // implicitly accepts each other's Steam message session requests.
        for (int batch = 0; batch < 4; ++batch) {
            SteamNetworkingMessage_t* incoming[8]{};
            const int count = messages->ReceiveMessagesOnChannel(ProbeProtocol::Channel, incoming, 8);
            if (count <= 0) break;
            for (int i = 0; i < count && i < 8; ++i) {
                auto* message = incoming[i];
                if (!message) continue;
                if (message->m_nChannel == ProbeProtocol::Channel && message->m_pData && message->m_cbSize == 85) {
                    const auto* bytes = static_cast<const uint8_t*>(message->m_pData);
                    if (bytes[84] <= 1 && handshake.AcceptData(message->m_identityPeer.GetSteamID64(), {bytes, 80}, ProbeProtocol::Type::MicState)) {
                        uint32_t sequence = 0;
                        for (int n = 0; n < 4; ++n) sequence |= uint32_t(bytes[80+n]) << (n*8);
                        if (!haveMicSequence || (sequence != receivedMicSequence && uint32_t(sequence - receivedMicSequence) < 0x80000000u)) {
                            receivedMicSequence = sequence; haveMicSequence = true;
                            remoteMicState = bytes[84]; remoteMicStateAt = now;
                            if (bytes[84]) { opponentLevel = 0; remoteSpokeAt = 0; }
                        }
                    }
                    if (bytes[84] <= 31 && handshake.AcceptData(message->m_identityPeer.GetSteamID64(), {bytes, 80}, ProbeProtocol::Type::Flags)) {
                        uint32_t sequence = 0;
                        for (int n = 0; n < 4; ++n) sequence |= uint32_t(bytes[80+n]) << (n*8);
                        if (!haveFlagsSequence || (sequence != receivedFlagsSequence && uint32_t(sequence - receivedFlagsSequence) < 0x80000000u)) {
                            receivedFlagsSequence = sequence; haveFlagsSequence = true;
                            remoteFlags = bytes[84]; remoteFlagsAt = now;
                        }
                    }
                }
                if (message->m_nChannel == ProbeProtocol::Channel && message->m_pData && message->m_cbSize == 724) {
                    const auto* bytes = static_cast<const uint8_t*>(message->m_pData);
                    if (handshake.AcceptAudio(message->m_identityPeer.GetSteamID64(), {bytes, 80})) {
                        uint32_t sequence = 0;
                        for (int n = 0; n < 4; ++n) sequence |= uint32_t(bytes[80+n]) << (n*8);
                        if (!haveSequence || (sequence != receivedSequence && uint32_t(sequence - receivedSequence) < 0x80000000u)) {
                            receivedSequence = sequence; haveSequence = true;
                            if (++receivedAudio == 1) log("voice-audio first authenticated PCM packet received");
                            const float level = PcmLevel(bytes + 84);
                            opponentLevel = level; remoteLevelAt = now;
                            if (level > .025f) remoteSpokeAt = now;
                            if (level * std::clamp(preference.volume, 0, 400) / 100.0f >= .97f) remoteClipAt = now;
                            audio.Play(bytes + 84, false, true);
                        }
                    }
                }
                if (message->m_nChannel == ProbeProtocol::Channel && message->m_pData && message->m_cbSize == ProbeProtocol::PacketSize) {
                    const bool wasReady = handshake.Ready();
                    const auto previousAudioHeader = handshake.AudioHeader();
                    const auto receipt = handshake.Receive(message->m_identityPeer.GetSteamID64(),
                        {static_cast<const uint8_t*>(message->m_pData), ProbeProtocol::PacketSize});
                    if (previousAudioHeader != handshake.AudioHeader()) {
                        haveSequence = false;
                        ResetRemoteAudioState();
                        audio.Stop();
                    }
                    if (receipt.reply) Send(*receipt.reply);
                    if (receipt.acknowledged) {
                        lastAck = now;
                        if (!wasReady) {
                            connectedAt = now;
                            haveSequence = false;
                            SetVoiceStatus("Connected to SteamID " + std::to_string(selected->remoteSteam));
                            log("steam-probe verified generation=%llu remote=%llu: nonce ACK matched",
                                static_cast<unsigned long long>(generation), static_cast<unsigned long long>(selected->remoteSteam));
                        }
                    }
                    if (receipt.peerClosed) {
                        Disconnected();
                        audio.Stop();
                        SetVoiceStatus("Peer disconnected");
                        log("steam-probe peer-bye remote=%llu", static_cast<unsigned long long>(selected->remoteSteam));
                    }
                }
                message->Release();
            }
            if (count < 8) break;
        }
        if (handshake.Ready() && now - lastAck > 10000) {
            handshake.MarkTimedOut();
            Disconnected();
            audio.Stop();
            SetVoiceStatus("Reconnecting (ACK timeout)");
            log("steam-probe ACK timeout remote=%llu", static_cast<unsigned long long>(selected->remoteSteam));
        }
        if (!handshake.Ready() && !noReplyShown && now - startedAt >= 30000) {
            noReplyShown = true;
            log("steam-probe no-ACK-after-30s remote=%llu", static_cast<unsigned long long>(selected->remoteSteam));
            SetVoiceStatus("Opponent has not joined voice chat");
        }
    }
    void AudioTick() {
        if (const auto id = openProfileRequest.exchange(0); id && !profile.OpenProfile(id))
            log("voice-profile overlay unavailable");
        const bool ready = selected && handshake.Ready();
        const bool peerMuted = selected && peerPreferences.Get(selected->remoteSteam).is_mute;
        const bool meterOnly = !ready && selected && micMeterMethod.load() == 3 && GetTickCount64() < micOpenMicUntil.load();   // OLD method only (diagnostics choice); the default preview tile uses a microphone-only listener (no speakers, not a call stream)   // local level / speaking detection only; the capture callback below sends nothing unless ready
        audio.Update(ready || meterOnly, peerMuted);
        if (ready && messages) {
            const int state = (!voiceEnabled || microphoneMuted || peerMuted || microphoneTest || !captureActive) ? 1 : 0;
            const auto now = GetTickCount64();
            if (state != lastMicState || now >= nextMicState) {
                if (const auto header = handshake.MicStateHeader()) {
                    std::array<uint8_t, 85> packet{};
                    memcpy(packet.data(), header->data(), 80);
                    const uint32_t sequence = ++micSequence;
                    for (int n = 0; n < 4; ++n) packet[80+n] = static_cast<uint8_t>(sequence >> (n*8));
                    packet[84] = static_cast<uint8_t>(state);
                    messages->SendMessageToUser(Identity(selected->remoteSteam), packet.data(), static_cast<uint32>(packet.size()),
                        k_nSteamNetworkingSend_UnreliableNoDelay, ProbeProtocol::Channel);
                }
                lastMicState = state; nextMicState = now + 500;
            }
            const int flags = (camMaster.load() ? 16 : 0) | (ChatAdvertised() ? 8 : 0) | (peerMuted ? 1 : 0) | (!voiceEnabled ? 2 : 0) | ((microphoneMuted || microphoneTest) ? 4 : 0);
            if (flags != lastFlags || now >= nextFlagsSend) {
                if (const auto header = handshake.FlagsHeader()) {
                    std::array<uint8_t, 85> packet{};
                    memcpy(packet.data(), header->data(), 80);
                    const uint32_t sequence = ++flagsSequence;
                    for (int n = 0; n < 4; ++n) packet[80+n] = static_cast<uint8_t>(sequence >> (n*8));
                    packet[84] = static_cast<uint8_t>(flags);
                    messages->SendMessageToUser(Identity(selected->remoteSteam), packet.data(), static_cast<uint32>(packet.size()),
                        k_nSteamNetworkingSend_UnreliableNoDelay, ProbeProtocol::Channel);
                }
                lastFlags = flags; nextFlagsSend = now + 500;
            }
        }
        audio.Capture([&](const short* pcm) {
            if (!ready || !messages || peerPreferences.Get(selected->remoteSteam).is_mute) return;
            const auto header = handshake.AudioHeader();
            if (!header) return;
            std::array<uint8_t, 724> packet{};
            memcpy(packet.data(), header->data(), 80);
            const uint32_t sequence = ++sendSequence;
            for (int i = 0; i < 4; ++i) packet[80+i] = static_cast<uint8_t>(sequence >> (i*8));
            memcpy(packet.data()+84, pcm, 640);
            const auto result = messages->SendMessageToUser(Identity(selected->remoteSteam), packet.data(), static_cast<uint32>(packet.size()),
                k_nSteamNetworkingSend_UnreliableNoDelay, ProbeProtocol::Channel);
            if (result == k_EResultOK) {
                if (++sentAudio == 1) log("voice-audio first captured PCM packet accepted by Steam");
            } else if (++failedAudio == 1) log("voice-audio send failed result=%d", static_cast<int>(result));
        });
    }
    bool LoungeTick() {
        const auto now = GetTickCount64();
        const bool active = loungeSnapshot.status == LoungeReadStatus::Ok && now - loungeAt < 500;
        const bool blockMatch = active || loungeSnapshot.status != LoungeReadStatus::NotInLounge;
        if (blockMatch != loungeRouting) {
            Stop(); lounge.Reset(); audio.Stop(); loungeRouting = blockMatch;
        }
        if (!blockMatch) return false;
        Stop();
        lounge.Sync(localPeer.steamId, active ? loungeSnapshot : LoungeSnapshot{}, now,
            loungeVoiceRadius.load(), voiceEnabled && messages);
        audio.SetReceive(100, false);
        audio.Update(lounge.ConnectedCount() != 0, !lounge.CanSendToAnyone());
        lounge.localCamOn = camMaster.load(); lounge.localChatOn = ChatAdvertised(); lounge.localVoiceDisabled = !voiceEnabled; lounge.localMicMuted = microphoneMuted || microphoneTest;
        lounge.Tick(now, microphoneMuted || microphoneTest || !captureActive);
        if (messages) for (int batch = 0; batch < 8; ++batch) {
            SteamNetworkingMessage_t* incoming[32]{};
            const int count = messages->ReceiveMessagesOnChannel(LoungeProtocol::Channel, incoming, 32);
            if (count <= 0) break;
            for (int i = 0; i < count && i < 32; ++i) {
                auto* m = incoming[i];
                if (!m) continue;
                if (m->m_nChannel == LoungeProtocol::Channel && m->m_pData &&
                    m->m_cbSize >= LoungeProtocol::HeaderSize && m->m_cbSize <= LoungeProtocol::AudioSize)
                    lounge.Receive(m->m_identityPeer.GetSteamID64(),
                        {static_cast<const uint8_t*>(m->m_pData), static_cast<size_t>(m->m_cbSize)}, now);
                m->Release();
            }
            if (count < 32) break;
        }
        lounge.autoGainLevel = micOpponentAutoGain.load();
        audio.Capture([&](const short* pcm) { if (!microphoneTest) lounge.Capture(pcm); });
        if (lounge.TakePlaybackReset()) audio.FlushPlayback();
        for (int budget = 0; budget < 6; ++budget) {
            const auto mixed = lounge.Mix(now);
            if (lounge.TakePlaybackReset()) audio.FlushPlayback();
            if (!mixed) break;
            if (!microphoneTest) audio.PlayMixed(reinterpret_cast<const uint8_t*>(mixed->data()));
        }
        if (const auto id = openProfileRequest.exchange(0)) profile.OpenProfile(id);
        SetVoiceStatus(active ? std::string(loungeSnapshot.customRoom ? "Custom room voice: " : "Lounge voice: ") +
            std::to_string(lounge.ConnectedCount()) + " connected" : "Waiting for game mode");
        return true;
    }
};

SteamChannelProbe::SteamChannelProbe(Log log, uintptr_t userInitializerRva)
    : impl(std::make_unique<Impl>(log, userInitializerRva)) {}
SteamChannelProbe::~SteamChannelProbe() = default;
void SteamChannelProbe::Update(const IdentitySnapshot& snapshot, const IdentitySession& identities) {
    MatchVoicePair fighters;
    static bool wasPresent = false; static uint64_t presentSince = 0;
    const bool present = identities.HasVerifiedIdentityPair() && identities.Current();
    if (present) {
        if (!wasPresent) presentSince = GetTickCount64();
        if (const auto pair = SelectedPair(*identities.Current()))
            fighters = {pair->localSteam, pair->remoteSteam, GetTickCount64()};
        if (const auto& session = identities.Current()) {   // also filled for console opponents (they have no Steam ID)
            const auto& ids = session->remoteIds;
            uint64_t key = 0; const auto r = std::from_chars(ids[0].data(), ids[0].data() + ids[0].size(), key);
            if (r.ec == std::errc{} && r.ptr == ids[0].data() + ids[0].size()) fighters.remoteKey = key;
            TekkenId t{}; if (Tekken(ids[1], t)) fighters.remoteTekken = ids[1];
            fighters.remotePlat = ids[2].substr(0, 64);
        }
        fighters.present = true; fighters.steam = fighters.remote != 0; fighters.since = presentSince;
        fighters.presentAt = GetTickCount64();
    }
    wasPresent = present;
    { std::lock_guard lock(presentationMutex); matchVoicePair = fighters; }
    impl->Prepare(snapshot);
    impl->ResearchTick(snapshot, identities);
    const bool inLounge = impl->LoungeTick();
    impl->EarlyTick(identities, inLounge);
    if (!inLounge) {
        impl->Update(identities);
        impl->AudioTick();
    }
    impl->ChatTick(inLounge);
    impl->InputTick(inLounge);
    impl->CamTick(inLounge);
    impl->ShareTick(inLounge);
    impl->MvsNetTick(inLounge);
    impl->EngNetTick(inLounge);
    impl->FdNetTick(inLounge);
    impl->HistAvatarTick();
    impl->RefreshPeer();
    impl->DebugTick();
}
void SteamChannelProbe::UpdateLounge(const LoungeSnapshot& snapshot, const LoungeCameraLayout& camera) {
    impl->UpdateLounge(snapshot, camera);
}
void SteamChannelProbe::Stop() {
    microphoneTest = false;
    impl->lounge.Reset();
    impl->Stop();
    impl->audio.Stop();
}

#ifdef T8_PEER_TRACE_TEST
void TestSteamProbeCandidates() {
    // Fixed synthetic identities, unrelated to captured players.
    IdentitySessionState state{1,
        {"628491735206819453", "7rQ2mK9vXp4A", "76561202131974853", "76561202131974853"},
        {"716384925018273649", "6tN8bR3wYk5C", "76561202084629517", "76561202084629517"}};
    assert(SelectedPair(state));
    state.remoteIds = {"583729164028375691", "8pD4sH7zWq2E", "test_q7m4", "8274619503827164953"};
    assert(!SelectedPair(state));
    state.remoteIds[2] = state.remoteIds[3];
    assert(!SelectedPair(state));
    state.remoteIds = state.localIds;
    assert(!SelectedPair(state));
    state.remoteIds = {"", "6tN8bR3wYk5C", "76561202084629517x", "76561202084629517x"};
    assert(!SelectedPair(state));
    state.remoteIds[2] = state.remoteIds[3] = "18446744073709551616";
    assert(!SelectedPair(state));
}
#endif
}
