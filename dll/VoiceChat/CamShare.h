#pragma once
// Camera feature: state shared between the overlay (menu thread), the camera engine threads and the Steam channel probe.
// The original voice mod never sees any of this: camera traffic uses its own channel (21565) which it does not read.
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cwctype>
#include <cstring>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>
#include "Blocks.h"

namespace VoiceChat {

// A finished picture (RGBA, top-down). Frames are immutable once published, so readers only copy the shared_ptr.
struct CamFrame {
    int w = 0, h = 0;
    uint64_t id = 0;
    std::vector<uint8_t> rgba;
};

// Quality levels for the picture sent to the opponent. The budget is the approximate upload in KB/s.
struct CamLevelDef { int h; int fps; float quality; const char* name; int budgetKBs; };
inline constexpr CamLevelDef kCamLevels[5] = {
    {90, 8, 0.40f, "Tiny (160x90, ~16 KB/s)", 16},
    {135, 10, 0.45f, "Low (240x135, ~30 KB/s)", 30},
    {180, 15, 0.50f, "Medium (320x180, ~70 KB/s)", 69},
    {270, 15, 0.55f, "High (480x270, ~110 KB/s)", 110},
    {360, 15, 0.60f, "Very high (640x360, ~190 KB/s)", 190},
};
inline constexpr int kCamLevelCount = 5;
// Frame rate options for each level: [0] lower (saves upload / CPU), [1] normal (default, same as kCamLevels[].fps), [2] higher (smoother, more upload, can add lag).
// v0.28: five steps per size: 0 lower, 1 normal (default), 2 higher, 3 smooth, 4 up to 30 fps. Steps 3 and 4 are only used under the upload cap (see CamFitCap).
inline constexpr int kCamRanks = 5;
inline constexpr int kCamFpsTable[5][kCamRanks] = {{5, 8, 12, 20, 30}, {6, 10, 15, 24, 30}, {12, 15, 20, 25, 30}, {10, 15, 24, 30, 30}, {10, 15, 24, 30, 30}};
inline int CamFpsOf(int level, int rank) { return kCamFpsTable[level < 0 ? 0 : level > 4 ? 4 : level][rank < 0 ? 0 : rank > kCamRanks - 1 ? kCamRanks - 1 : rank]; }
inline int CamBudgetOf(int level, int rank) { const int l = level < 0 ? 0 : level > 4 ? 4 : level; return kCamLevels[l].budgetKBs * CamFpsOf(l, rank) / kCamFpsTable[l][1]; }
// Upload cap: with a higher frame rate step (2..4) the SIZE goes down until the picture fits the cap, so more fps never means more upload. Normal / lower steps are never touched.
// Returns the (possibly lower) size; frames that do not fit are dropped, never queued (the sender's token bucket does that).
inline int CamFitCap(int level, int rank, int capKBs) {
    if (rank < 2 || capKBs <= 0) return level;
    while (level > 0 && CamBudgetOf(level, rank) > capKBs) --level;
    return level;
}

// Status bits sent in the small status packet (T8VK type 1). Pro build only.
enum CamStatusBits : uint8_t {
    CamStatMaster = 1,   // the camera feature is switched on (F3)
    CamStatLive = 2,     // a camera is open and could send a picture
    CamStatWatching = 4, // I want to see your camera (not hidden)
    CamStatSharing = 8,  // I allow you to see mine
    CamStatMyOn = 16,    // my own camera is not switched off by hotkey
    CamStatLagged = 32,  // my camera picture is reduced or paused by the lag guard
};

inline std::mutex camMutex;                                     // guards the two frame pointers
inline std::shared_ptr<const CamFrame> camLocalFrame, camRemoteFrame, camBgFrame, camSampleFrame[2];   // camBgFrame: the user's own screenshot for the scene preview; camSampleFrame: the sample OPPONENT picture of the previews (my camera or a placeholder, with the opponent-window blur)

// ---- switches (set by the overlay)
inline std::atomic<bool> camMaster{false};      // whole camera feature on / off (F3)
inline std::atomic<bool> camMyOn{true};         // my own camera on / off (hotkey); the opponent's can still be shown
inline std::atomic<bool> camShare{true};        // allow the opponent to see my camera
inline std::atomic<bool> camWatch{true};        // I want to see the opponent's camera (false = hidden)
inline std::atomic<int> camSendMax{2};          // highest level I am willing to send
inline std::atomic<int> camRxMax{2};            // highest level I ask the opponent to send
inline std::atomic<int> camSendFpsMax{1}, camAskFps{1}, camRequestedFps{1}, camEffFpsRank{1};   // frame rate steps 0 lower / 1 normal / 2 higher: my limit when sending, what I ask for, what the opponent asked for, what is sent now
inline std::atomic<int> camRxCap{150};        // download limit in KB/s for the higher frame rate steps (what I ask the opponent for)
inline std::atomic<int> camUpCap{150};        // upload cap in KB/s for the higher frame rate steps
inline std::atomic<int> camAutoStyle{1};       // Auto quality style: 0 careful, 1 steady (default), 2 quick
inline std::atomic<bool> camAuto{true};         // Auto: start small and move up / down by the measured connection
inline std::atomic<uint64_t> camLocalWantedUntil{0};   // the overlay is showing my camera (window or preview) until this time
inline std::atomic<int> camDeviceRequest{0};    // bumped when the chosen device or capture mode changed
inline std::atomic<bool> camScanRequest{true};  // look for cameras (at start and by the Scan button)
inline std::atomic<bool> camPrivacyBlur{false}; // (receiver side) not used by the sender

// ---- engine -> overlay
inline std::atomic<bool> camAvailable{false};   // at least one camera was found by the last scan
inline std::atomic<bool> camLive{false};        // device open and delivering pictures
inline std::atomic<int> camError{0};            // 0 none, 1 no camera found, 2 could not open (busy / blocked), 3 format not supported
inline std::atomic<int> camCaptureW{0}, camCaptureH{0}, camCaptureFps{0};
inline std::atomic<int> camCpuUs{0};            // average processing time per picture (microseconds)
inline std::atomic<uint64_t> camLastFrameAt{0};

// ---- network (probe thread)
inline std::atomic<int> camRemoteStatus{-1};    // status bits of the opponent, -1 = no Pro camera packet (original mod / not Pro)
inline std::atomic<uint64_t> camRemoteStatusAt{0};
inline std::atomic<uint64_t> camServeUntil{0};  // the opponent asked for my picture until this time
inline std::atomic<int> camRequestedLevel{0};   // what the opponent asked for
inline std::atomic<int> camEffLevel{0};         // level actually sent right now (after Auto / lag guard)
inline std::atomic<int> camWantLevel{0};        // level I currently ask the opponent for
inline std::atomic<uint64_t> camRemoteFrameAt{0};
inline std::atomic<uint64_t> camSampleUntil[2] = {{0}, {0}}, camSampleOwnAt[2] = {{0}, {0}}, camSampleId{0};   // sample opponent picture: wanted until / my real camera wanted for it at / picture counter
inline std::atomic<int> camSampleBlur[2] = {{0}, {0}};   // blur level (0-3) of the sample opponent picture
inline std::atomic<int> camLagState{0};         // 0 fine, 1 quality lowered to protect the connection, 2 sending paused
inline std::atomic<uint64_t> camLagAt{0};       // when the state last got worse
inline std::atomic<int> camUpKBs{0}, camDownKBs{0}, camPingDelta{0}, camRxFps{0}, camTxFps{0};
inline std::atomic<int> camQualityOverride{-1};  // hotkey: highest level I send right now (-1 = no override)
inline std::atomic<bool> camRemember{false}, camLoadSafe{false};
inline std::atomic<int> camPingMs{-1}, camQueueMs{0}, camLinkPct{-1};   // connection numbers for the info chip and the log summary
inline std::atomic<bool> camServingNow{false};
inline std::mutex camMemMutex;                  // best level that stayed good per opponent (Steam id -> level)
inline std::unordered_map<uint64_t, int> camMem;
inline std::atomic<bool> camMemDirty{false};
inline void CamMemSet(uint64_t id, int level) {
    std::lock_guard lock(camMemMutex);
    auto it = camMem.find(id);
    if (it == camMem.end()) { if (camMem.size() >= 300) return; camMem[id] = level; camMemDirty = true; }
    else if (it->second != level) { it->second = level; camMemDirty = true; }
}
inline int CamMemGet(uint64_t id) { std::lock_guard lock(camMemMutex); const auto it = camMem.find(id); return it == camMem.end() ? -1 : it->second; }
// ---- safety (sharing, quality and safety section)
inline std::atomic<int> camResizeMode{0}, camResizeLimit{200}, camMySize{100};   // what I tell the opponent about resizing MY window: 0 free, 1 locked at my size, 2 limited (up to camResizeLimit %)
inline std::atomic<int> camRemoteMode{0}, camRemoteSize{100}, camRemoteLimit{200};   // the same, as announced by my opponent (valid while camRemoteStatus >= 0)
inline std::atomic<int> camAlphaMode{0}, camAlphaMin{40}, camAlphaMax{100}, camMyAlpha{100};   // the same for the OPACITY of my window: 0 free, 1 locked at my opacity, 2 limited to min..max
inline std::atomic<int> camRemoteAlphaMode{0}, camRemoteAlpha{100}, camRemoteAlphaMin{40}, camRemoteAlphaMax{100};
// window blur (display only): how blurred a camera window looks on the screen of the person looking at it
inline std::atomic<int> camWinBlurMode{0}, camWinBlurMy{0}, camWinBlurMin{0}, camWinBlurMax{3};   // what I announce about MY window: 0 free, 1 locked at my level, 2 limited to min..max (levels 0..3)
inline std::atomic<int> camRemoteWinBlurMode{0}, camRemoteWinBlur{0}, camRemoteWinBlurMin{0}, camRemoteWinBlurMax{3};
inline std::atomic<int> camMineBlurEff{0}, camOppBlurEff{0};   // blur level applied right now to my window / the opponent's window (set by the overlay, read by the engine threads)
// What a Pro opponent locked or limited (mode 0 none, 1 locked, 2 limited), as a few short plain lines for the loading-screen box. Empty when nothing (or when every line is switched off).
inline std::vector<std::string> CamRestrictionLines(int sizeMode, int alphaMode, int blurMode, int blurStartSecs, bool showLocked = true, bool showLimited = true, bool showBlurStart = true) {
    std::string locked, limited;
    const auto add = [&](int mode, const char* what) {
        if (mode != 1 && mode != 2) return;
        std::string& to = mode == 1 ? locked : limited;
        if (!to.empty()) to += ", ";
        to += what;
    };
    add(sizeMode, "size"); add(alphaMode, "opacity"); add(blurMode, "blur");
    std::vector<std::string> out;
    if (!locked.empty() && showLocked) out.push_back("Locked, cannot change: " + locked);
    if (!limited.empty() && showLimited) out.push_back("Limited change: " + limited);
    if (blurStartSecs > 0 && showBlurStart) out.push_back("Camera blurred for the first " + std::to_string(blurStartSecs) + " seconds");
    return out;
}
inline std::atomic<bool> camBlurAnnounce{false};   // tell the opponent about my blurred start (off by default)
inline std::atomic<int> camRemoteBlurStart{0};     // seconds the opponent announced (0 = nothing announced)
inline std::atomic<uint64_t> camHiddenMsgPreviewUntil{0};   // preview of the "my window is hidden" loading-screen note
inline std::atomic<uint64_t> camRulesPreviewUntil{0};   // preview of the loading-screen rules panel
inline std::atomic<bool> camMuteHide{false};   // I muted this opponent's camera (mute box / key): not requested, not shown. My own camera is still sent to them.
inline std::atomic<bool> camStreamHide{false};   // streamer mode + 'hide opponent camera': the opponent's picture is neither requested nor shown
inline std::atomic<bool> camBlurOn{false}; inline std::atomic<int> camBlurSecs{3};     // blurred picture for the first seconds after someone starts watching
inline std::atomic<uint64_t> camBlurUntil{0};
inline std::atomic<bool> camBlockedNow{false};   // the opponent of this match is on my camera block list
inline std::atomic<int> camRxDropped{0};        // pictures that never completed (lost chunks)
inline std::atomic<bool> camRemoteHidden{false};// the opponent has told me they are not watching mine

// encoded picture hand-off (engine -> probe) and received picture hand-off (probe -> engine)
inline std::mutex camTxMutex;
inline std::vector<uint8_t> camTxJpeg;
inline std::atomic<uint32_t> camTxSeq{0};
inline std::atomic<int> camTxLevel{0};
inline std::mutex camRxMutex;
inline std::vector<uint8_t> camRxJpeg;
inline std::atomic<uint32_t> camRxSeq{0};

// ---- effect parameters (copied from the settings by the overlay, read by the engine thread)
struct CamFx {
    int aspect = 0;          // 0 16:9, 1 4:3, 2 1:1 (centre crop)
    int displayH = 270;      // height of the picture kept for the local windows
    int brightness = 0;      // -50..50
    int contrast = 100;      // 50..150 (%)
    int saturation = 100;    // 0..200 (%)
    int tintStrength = 0;    // 0..100
    int tint[3] = {255, 180, 80};
    int vignette = 0;        // 0..100
    int posterize = 0;       // 0 off, 2..8 levels
    int pixelate = 0;        // 0 off, 1..8 -> block size
    int blur = 0;            // 0..3
    bool mirrorSent = false; // flip the picture the opponent sees
    int capH = 480;          // requested capture height
    int capFps = 30;
    bool rxGrey = false;     // (receiver) show the opponent in black and white
    int rxPixelate = 0;      // (receiver) pixelate the opponent's picture
};
inline std::mutex camFxMutex;
inline CamFx camFxShared;

// ---- extra cameras (camera 2 and camera 3). Camera 1 keeps all the globals above; each extra camera has its own copy of what a camera needs.
// Extra pictures travel on the same camera channel with their own packet types (4 request, 5 picture part); older builds ignore those.
struct CamExtraState {
    std::atomic<bool> share{true}, watch{true}, live{false}, allowVirtual{true}, onlyVirtual{false};   // share: send this camera to the opponent; watch: ask for the opponent's matching camera
    std::atomic<int> error{0}, deviceRequest{0}, openSeq{0}, captureW{0}, captureH{0}, captureFps{0}, cpuUs{0};
    std::atomic<int> sendMax{2}, sendFps{1}, rxMax{2}, askFps{1}, effLevel{0}, effFpsRank{1}, requestedLevel{0}, requestedFps{1}, mineBlurEff{0}, oppBlurEff{0}, rxFps{0}, wantLevel{0};
    std::atomic<uint64_t> localWantedUntil{0}, lastFrameAt{0}, serveUntil{0}, remoteFrameAt{0};
    std::atomic<uint32_t> txSeq{0}, rxSeq{0};
    std::atomic<int> txLevel{0};
    std::mutex txMutex, rxMutex;
    std::vector<uint8_t> txJpeg, rxJpeg;
    std::wstring deviceChoice, openLink;   // both under camDeviceMutex
    CamFx fx;                              // under camFxMutex (capture mode defaults are lighter than camera 1)
    std::shared_ptr<const CamFrame> localFrame, remoteFrame;   // under camMutex
    CamExtraState() { fx.capH = 360; fx.capFps = 15; }
};
inline CamExtraState camX[2];
// "Same camera as the main camera": camera 2 / 3 show a copy of the main camera's picture (with their own look and quality) instead of opening a second device.
inline const wchar_t* const kCamSameAsMain = L"::main";
inline std::mutex camRawMutex;                       // the main camera's picture before any look effects, handed to copy cameras
inline std::vector<uint8_t> camRawRgba; inline int camRawW = 0, camRawH = 0; inline uint64_t camRawId = 0;
inline std::atomic<uint64_t> camRawWantedUntil{0};   // a copy camera needs the main camera's picture until this time
inline std::atomic<int> camRemoteWatch{3};           // how many of my cameras the opponent said they look at (older builds: 3)
inline std::atomic<int> camCount{1};             // how many cameras I use: 1..3
inline std::atomic<int> camSendCount{3}, camWatchCount{3};   // how many of my cameras my opponent may see (1..3, default 3), and how many of my opponent's cameras I look at (1..3, default 3)
inline int CamSendN() { return (std::clamp)((std::min)(camCount.load(), camSendCount.load()), 1, 3); }   // the cameras I really offer my opponent
inline std::atomic<int> camRemoteExtra{0};       // the opponent can serve: bit 0 = their camera 2, bit 1 = their camera 3
// How many cameras each side shows, as a few plain lines for the loading-screen box (empty when everything is the normal full set).
inline std::vector<std::string> CamCountLines() {
    std::vector<std::string> L;
    const int xm = camRemoteExtra.load(), theirN = 1 + ((xm & 1) ? 1 : 0) + ((xm & 2) ? 1 : 0), mineN = CamSendN(), cams = camCount.load();
    if (camSendCount.load() < cams) L.push_back("You show your opponent only " + std::to_string(mineN) + " of your " + std::to_string(cams) + " cameras.");
    if (mineN > 1 && camRemoteWatch.load() < mineN) L.push_back("Your opponent looks at only " + std::to_string(camRemoteWatch.load()) + " of your " + std::to_string(mineN) + " cameras.");
    if (theirN > 1 && camWatchCount.load() < theirN) L.push_back("You look at only " + std::to_string(camWatchCount.load()) + " of your opponent's " + std::to_string(theirN) + " cameras.");
    if ((std::min)(mineN, camRemoteWatch.load()) > 1 && theirN > 1 && camWatchCount.load() > 1 && camAuto.load()) L.push_back("Both of you show several cameras: Auto quality keeps the pictures smooth.");
    return L;
}
inline std::atomic<int> camMultiSend{2}, camMultiRecv{2};   // smart safety when 2+ cameras flow: 0 off, 1 gentle, 2 safe (default), 3 strict. Send = what I send, Recv = what I ask for
inline std::atomic<int> camMultiNowSend{1}, camMultiNowRecv{1};   // how many camera streams are flowing right now (for the readout)
inline std::atomic<int> camScanSeq{0};           // +1 after every device scan (extra camera threads reopen their device)
// Highest picture size step (0..4) for camera idx (0..2) while n streams flow, and highest frame rate step. n < 2 or style 0 = no limit.
inline int CamPolicyLevelCap(int style, int n, int idx) {
    static const int t[3][2][3] = {{{4, 3, 3}, {4, 3, 2}}, {{3, 2, 2}, {3, 2, 1}}, {{2, 1, 1}, {2, 1, 0}}};
    if (style <= 0 || n < 2) return 4;
    return t[(style > 3 ? 3 : style) - 1][(n > 3 ? 3 : n) - 2][idx < 0 ? 0 : idx > 2 ? 2 : idx];
}
inline int CamPolicyFpsCap(int style, int n, int idx) {
    if (style <= 1 || n < 2) return kCamRanks - 1;
    if (style == 2) return idx == 0 ? 2 : 1;
    return idx == 0 ? 1 : 0;
}
inline std::mutex camDeviceMutex;
inline std::atomic<bool> camAllowVirtual{true};   // false: "Windows default" skips phone / virtual cameras (they can pull in wireless links and audio changes)
inline std::atomic<bool> camOnlyVirtual{false};   // the last open attempt found only phone / virtual cameras and was not allowed to use them
inline bool CamIsPhoneOrVirtual(const std::wstring& name) {   // picked by name only
    std::wstring n = name; for (auto& ch : n) ch = static_cast<wchar_t>(::towlower(ch));
    static const wchar_t* words[] = {L"phone", L"android", L"iphone", L"droidcam", L"iriun", L"epoccam", L"ivcam", L"camo", L"link to windows", L"cross device",
        L"virtual", L"obs-", L"obs ", L"snap camera", L"manycam", L"xsplit", L"nvidia broadcast", L"streamlabs", L"continuity"};
    for (const wchar_t* w : words) if (n.find(w) != std::wstring::npos) return true;
    return false;
}
inline std::wstring camDeviceChoice;   // symbolic link of the chosen camera, empty = Windows default
struct CamDeviceInfo { std::wstring name, link; bool virt = false; };   // virt: phone / virtual camera (by name)
inline std::vector<CamDeviceInfo> camDevices;
inline std::atomic<bool> camScanDone{false};
inline std::wstring camOpenLink;                 // (camDeviceMutex) the camera the last open attempt chose
inline std::atomic<int> camOpenSeq{0};            // +1 every time a camera was opened successfully (the F3 pop-up waits for this)


// ---- camera log (off by default). Any thread may add a line; the overlay writes them to the file about once a second, so nothing here ever waits for the disk.
inline std::atomic<bool> camLogOn{false};
inline std::mutex camLogMutex;
inline std::vector<std::pair<int64_t, std::string>> camLogQueue;   // (milliseconds since 1970, text)
inline void CamLog(const std::string& text) {
    if (!camLogOn.load(std::memory_order_relaxed)) return;
    const int64_t ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
    std::lock_guard lock(camLogMutex);
    if (camLogQueue.size() < 4000) camLogQueue.emplace_back(ms, text);
}

}  // namespace VoiceChat
