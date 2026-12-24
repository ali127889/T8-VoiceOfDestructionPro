// Camera feature UI (Pro v0.6): hotkey actions, prompts, the in-battle camera windows and the Camera tab.
// Included INSIDE namespace menu from ExtrasUI.h. Everything here is off by default (F3 = all cameras on / off).
#pragma once

// ------------------------------------------------------------------ helpers
static void CamCopy(ExtrasCfg& d, const ExtrasCfg& s) {   // every camera setting (used by the resets, which must never touch other tabs)
    d.camOn = s.camOn; d.camKey = s.camKey; d.camMineKey = s.camMineKey; d.camOppKey = s.camOppKey; d.camDevice = s.camDevice;
    d.camCapRes = s.camCapRes; d.camCapFps = s.camCapFps; d.camSendMax = s.camSendMax; d.camRxMax = s.camRxMax; d.camAuto = s.camAuto; d.camSendFps = s.camSendFps; d.camAskFps = s.camAskFps; d.camAutoStyle = s.camAutoStyle; d.camUpCap = s.camUpCap; d.camRxCap = s.camRxCap; d.camPvSec = s.camPvSec;
    d.camShare = s.camShare; d.camHideOpp = s.camHideOpp; d.camShowMine = s.camShowMine; d.camMirrorView = s.camMirrorView;
    d.camShowNoMod = s.camShowNoMod; d.camNoModWhen = s.camNoModWhen; d.camHiddenWarn = s.camHiddenWarn; d.camHiddenPlaceholder = s.camHiddenPlaceholder; d.camHiddenLive = s.camHiddenLive; d.camStatusPopup = s.camStatusPopup; d.camLagPopup = s.camLagPopup; d.camLoadPrompt = s.camLoadPrompt;
    d.camFoundPrompt = s.camFoundPrompt; d.camLiveBadge = s.camLiveBadge; d.camAspect = s.camAspect; d.camSize = s.camSize; d.camAlpha = s.camAlpha;
    d.camQualDownKey = s.camQualDownKey; d.camQualUpKey = s.camQualUpKey; d.camQualPanicKey = s.camQualPanicKey; d.camLogSummary = s.camLogSummary; d.camRemember = s.camRemember; d.camLoadSafe = s.camLoadSafe; d.camInfoOn = s.camInfoOn; d.camInfoMode = s.camInfoMode;
    d.camPreviewAuto = s.camPreviewAuto; d.camPrevMeP2 = s.camPrevMeP2; d.camPrevHideOffTab = s.camPrevHideOffTab; d.camPreviewOppAuto = s.camPreviewOppAuto; d.camOppPreviewOwn = s.camOppPreviewOwn; d.camPrevOppOwn = s.camPrevOppOwn; d.camPrevOn = s.camPrevOn; d.camPrevLive = s.camPrevLive; d.camPrevTiles = s.camPrevTiles; d.camPrevMoves = s.camPrevMoves; d.camPrevBg = s.camPrevBg; d.camPrevX = s.camPrevX; d.camPrevY = s.camPrevY; d.camPrevW = s.camPrevW; d.camPrevH = s.camPrevH;
    d.camSwap = s.camSwap; d.camPosMode = s.camPosMode; d.camOppPosMode = s.camOppPosMode; d.camMarkKey = s.camMarkKey; d.camLogOn = s.camLogOn; d.camLogDir = s.camLogDir; d.camMineX = s.camMineX; d.camMineY = s.camMineY; d.camOppX = s.camOppX; d.camOppY = s.camOppY;
    d.camShape = s.camShape; d.camRadius = s.camRadius; d.camBorder = s.camBorder; d.camPreset = s.camPreset; d.camBright = s.camBright;
    d.camContrast = s.camContrast; d.camSat = s.camSat; d.camTint = s.camTint; d.camVig = s.camVig; d.camPoster = s.camPoster; d.camPixel = s.camPixel;
    d.camRulesLocked = s.camRulesLocked; d.camRulesLimited = s.camRulesLimited; d.camRulesBlurStart = s.camRulesBlurStart; d.camRulesStyle = s.camRulesStyle; d.camBlurAnnounce = s.camBlurAnnounce; d.camMineBlur = s.camMineBlur; d.camOppBlur = s.camOppBlur; d.camLockBlur = s.camLockBlur; d.camLimitBlur = s.camLimitBlur; d.camBlurMin = s.camBlurMin; d.camBlurMax = s.camBlurMax; d.camOppAlpha = s.camOppAlpha; d.camLayerTiles = s.camLayerTiles; d.camLayerPrompts = s.camLayerPrompts; d.camLayerPopups = s.camLayerPopups; d.camLockAlpha = s.camLockAlpha; d.camLimitAlpha = s.camLimitAlpha; d.camAlphaMin = s.camAlphaMin; d.camAlphaMax = s.camAlphaMax; d.camStreamHide = s.camStreamHide; d.camOppSize = s.camOppSize; d.camLockResize = s.camLockResize; d.camLimitResize = s.camLimitResize; d.camLimitPct = s.camLimitPct; d.camBlurStart = s.camBlurStart; d.camOppStartBlur = s.camOppStartBlur; d.camOppStartLevel = s.camOppStartLevel; d.camOppStartSecs = s.camOppStartSecs; d.camBlurSecs = s.camBlurSecs; d.camBlockPrompt = s.camBlockPrompt; d.camResizePrompt = s.camResizePrompt;
    d.camBlur = s.camBlur; d.camMirrorSent = s.camMirrorSent; d.camRxGrey = s.camRxGrey; d.camRxPixel = s.camRxPixel;
    for (int i = 0; i < 3; ++i) { d.camBorderCol[i] = s.camBorderCol[i]; d.camTintCol[i] = s.camTintCol[i]; }
    d.camCount = s.camCount; d.camSendCount = s.camSendCount; d.camWatchCount = s.camWatchCount; d.camMultiSend = s.camMultiSend; d.camMultiRecv = s.camMultiRecv; d.camEx[0] = s.camEx[0]; d.camEx[1] = s.camEx[1]; d.camPinMine = s.camPinMine; d.camPinOpp = s.camPinOpp; d.camHoverBar = s.camHoverBar;
}

// best quality that stayed good per opponent (only used when 'Remember' is on): a tiny text file, one "steamId level" line per opponent
static std::filesystem::path CamMemPath() { return SettingsDir() / "voice_camera_quality.txt"; }
static void CamMemLoad() {
    std::ifstream in(CamMemPath()); std::string line;
    std::lock_guard lock(VoiceChat::camMemMutex);
    while (std::getline(in, line) && VoiceChat::camMem.size() < 300) {
        const auto sp = line.find(' ');
        if (sp == std::string::npos) continue;
        try { const uint64_t id = std::stoull(line.substr(0, sp)); const int level = std::stoi(line.substr(sp + 1)); if (id && level >= 0 && level <= 4) VoiceChat::camMem[id] = level; } catch (...) {}
    }
}
static void CamMemSave() {
    std::vector<std::pair<uint64_t, int>> rows;
    { std::lock_guard lock(VoiceChat::camMemMutex); for (const auto& [id, level] : VoiceChat::camMem) rows.emplace_back(id, level); }
    std::ofstream out(CamMemPath(), std::ios::trunc);
    for (const auto& [id, level] : rows) out << id << " " << level << "\n";
}
static void CamMemTick(uint64_t now) {
    static uint64_t at = 0;
    if (now < at) return;
    at = now + 5000;
    if (VoiceChat::camMemDirty.exchange(false)) CamMemSave();
}
static bool camInited = false;
static uint64_t camHiddenPreviewUntil = 0;   // 10 s preview of the placeholder box and LIVE badge shown where my window would be
static uint64_t camPreviewXUntil[2] = {0, 0}, camPreviewOppXUntil[2] = {0, 0};   // 10 s previews of my / the opponent's second and third camera
static uint64_t camPreviewUntil = 0, camPreviewOppUntil = 0;   // my / the opponent's window preview on the real screen (UINT64_MAX = until turned off)

// The sample opponent picture (texture slot 3): my real camera (own = true) or a drawn placeholder person, with the opponent-window blur and
// receive-side effects. Called every frame by whatever draws a sample opponent window.
static void CamSampleWant(bool own, uint64_t now, int ch, int blur) {   // ch 0: on-screen opponent preview (texture slot 3), ch 1: scene preview (slot 4)
    VoiceChat::camSampleBlur[ch] = std::clamp(blur, 0, 3);
    VoiceChat::camSampleUntil[ch] = now + 1500;
    camtex::Want(3 + ch, now);
    static bool placeholderShown[2] = {false, false}; static int placeholderKey[2] = {-1, -1}; static uint64_t placeholderId[2] = {0, 0};
    if (own) { VoiceChat::camSampleOwnAt[ch] = now; VoiceChat::camLocalWantedUntil = now + 1500; placeholderShown[ch] = false; return; }
    VoiceChat::camSampleOwnAt[ch] = 0;   // the camera thread stops writing into this picture at once
    const int key = std::clamp(blur, 0, 3) | (Ex.camRxPixel << 4) | ((Ex.camRxGrey ? 1 : 0) << 12) | (Ex.camAspect << 13);
    uint64_t current = 0;   // the picture now in the slot: if it is not our placeholder (a camera frame was written meanwhile), draw the placeholder again
    { std::lock_guard lock(VoiceChat::camMutex); if (VoiceChat::camSampleFrame[ch]) current = VoiceChat::camSampleFrame[ch]->id; }
    if (!placeholderShown[ch] || key != placeholderKey[ch] || current != placeholderId[ch]) {
        static camproc::Img base, a, b;
        if (base.w == 0) camengine::MakePlaceholder(base);
        camengine::PublishSample(base, a, b, ch);
        placeholderShown[ch] = true; placeholderKey[ch] = key; placeholderId[ch] = VoiceChat::camSampleId.load();
    }
}
static void CamInit() {
    if (camInited) return;
    camInited = true;
    { std::lock_guard lock(VoiceChat::camDeviceMutex); VoiceChat::camDeviceChoice = WidenUtf8(Ex.camDevice); }
    VoiceChat::camAllowVirtual = Ex.camAllowVirtual;
    { std::lock_guard lock(VoiceChat::camDeviceMutex); for (int k = 0; k < 2; ++k) VoiceChat::camX[k].deviceChoice = WidenUtf8(Ex.camEx[k].device); }
    ExtrasApplyRuntime();
    CamPushFx();
    CamMemLoad();
    camengine::Start();
}

static int CamRemote(uint64_t now) {   // status bits of a Pro opponent, -1 = none / stale (original mod or no mod)
    const int bits = VoiceChat::camRemoteStatus.load();
    const auto at = VoiceChat::camRemoteStatusAt.load();
    return (bits >= 0 && now >= at && now - at < 6000) ? bits : -1;
}
static void CamDropRemoteFrame() { std::lock_guard lock(VoiceChat::camMutex); VoiceChat::camRemoteFrame.reset(); }

// ---- device names: "Device 1", "Device 2" ... = the real cameras plugged in (real cameras first, phone / virtual last). The roles are called Main camera / Second camera / Third camera. The real name is only added when the matching tickbox allows it.
static std::string CamLabelOf(const VoiceChat::CamDeviceInfo& d, int index, bool hideName) {
    std::string s = "Device " + std::to_string(index + 1);
    if (!hideName) s += ": " + Utf8(d.name);
    if (d.virt) s += " (phone / virtual)";
    return s;
}
struct CamPick { bool any = false, onlyVirtual = false, virt = false; int index = -1; std::string label; };
static CamPick CamPickNow(bool hideName) {   // which camera would be used right now (no camera is opened by this)
    CamPick r;
    std::lock_guard lock(VoiceChat::camDeviceMutex);
    r.any = !VoiceChat::camDevices.empty();
    bool onlyV = false;
    const std::wstring link = camengine::PickDeviceLocked(onlyV);
    r.onlyVirtual = onlyV;
    for (size_t i = 0; i < VoiceChat::camDevices.size(); ++i) if (!link.empty() && VoiceChat::camDevices[i].link == link) {
        r.index = static_cast<int>(i); r.virt = VoiceChat::camDevices[i].virt; r.label = CamLabelOf(VoiceChat::camDevices[i], r.index, hideName); break;
    }
    return r;
}
// One camera message at a time: a new camera notice replaces the previous camera notice instead of stacking under it.
static void NotifyCam(const std::string& title, const std::string& detail, double seconds) {
    std::erase_if(notifications, [](const Notification& n) { return n.microphone < 0 && !n.voice && n.title.rfind("CAMERA", 0) == 0; });
    Notify(title.c_str(), detail.c_str(), seconds);
}
static uint64_t camF3At = 0; static int camF3Seq = 0, camF3Phase = 0; static bool camF3WaitShown = false;   // phase 1 = waiting to report what the camera did after the camera key was pressed

static void SetCamMaster(bool on) {
    VoiceChat::camMaster = on;
    if (!on) CamDropRemoteFrame();
    if (on && !VoiceChat::camMyOn.load()) {   // the feature is on, but I muted my own camera with the box in the player list
        NotifyCam("CAMERAS ON - YOUR CAMERA IS MUTED", "Your own camera is muted, so nothing is sent. To unmute it: Voice, Effects & Text tab > Participants list > your row > untick the Cam box (or press your 'my camera' key).", 6);
        return;
    }
    camF3Phase = 0;
    if (on) { camF3At = GetTickCount64(); camF3Seq = VoiceChat::camOpenSeq.load(); camF3Phase = 1; camF3WaitShown = false; return; }   // CamF3Report says what the camera is doing
    NotifyCam("CAMERAS OFF", "The whole camera feature is off: no camera is opened and nothing is sent or shown. Pro opponents are told.", 4);
}
static void ToggleCamMaster() { SetCamMaster(!VoiceChat::camMaster.load()); }
static void ToggleMyCam() {
    if (!VoiceChat::camMaster.load()) { NotifyCam("CAMERAS ARE OFF", "Turn the camera feature on first (camera key, default F3).", 3); return; }
    const bool on = !VoiceChat::camMyOn.load();
    VoiceChat::camMyOn = on;
    NotifyCam(on ? "MY CAMERA ON" : "MY CAMERA OFF", on ? "Your camera is back on." : "Your camera is off: nothing is sent and it is released.", 3);
}
static void ToggleOppCam() {
    if (!VoiceChat::camMaster.load()) { NotifyCam("CAMERAS ARE OFF", "Turn the camera feature on first (camera key, default F3).", 3); return; }
    const bool watch = !VoiceChat::camWatch.load();
    VoiceChat::camWatch = watch;
    if (watch && VoiceChat::camMuteHide.load()) {
        NotifyCam("OPPONENT CAMERA IS MUTED", "You muted their camera, so it stays hidden. To unmute it: Voice, Effects & Text tab > Participants list > their row > untick the Cam box (or their 'Mute all' box).", 6);
        return;
    }
    if (!watch) CamDropRemoteFrame();
    NotifyCam(watch ? "OPPONENT CAMERA SHOWN" : "OPPONENT CAMERA HIDDEN", watch ? "You can see your opponent's camera again." :
        "Your opponent's camera is hidden and no picture is requested. A Pro opponent sees that you are not watching.", 3);
}


// ---- hover toolbar on a camera window. Only while the menu is open and the pointer is on the window; gone the moment the pointer leaves.
// Starts as one tiny icon in the top-right corner; click it to open the buttons, click again to fold it. Returns 0 none, 1 pin/unpin, 2 smaller, 3 bigger, 4 reset position.
static void CamDrawText(ImDrawList* draw, ImFont* font, float size, ImVec2 at, ImU32 col, const char* text);
static int CamHoverBar(int id, ImDrawList* draw, ImFont* font, ImVec2 mn, ImVec2 mx, float scale, bool pinned, bool& barHit, float leftX = -1.0f) {   // leftX >= 0: the toolbar sits at that x and opens to the right (used on the right-hand scoreboard box); otherwise at the box's right edge and opens to the left
    static bool open[40] = {}; static uint64_t seenAt[40] = {}; static ImVec2 bA[40], bB[40];   // 0 my camera 1, 1-2 my cameras 2-3, 3 opponent camera 1, 4-5 opponent cameras 2-3; bA / bB: where the toolbar was drawn last time
    barHit = false; if (id < 0 || id >= 40) return 0;
    const ImGuiIO& io = ImGui::GetIO();
    const bool overBox = io.MousePos.x >= mn.x && io.MousePos.x <= mx.x && io.MousePos.y >= mn.y && io.MousePos.y <= mx.y;
    const bool overBar = open[id] && io.MousePos.x >= bA[id].x && io.MousePos.x <= bB[id].x && io.MousePos.y >= bA[id].y && io.MousePos.y <= bB[id].y;   // the toolbar stays while the pointer is on it, even if it sticks out of the box
    const uint64_t nowT = GetTickCount64(); bool over = overBox || overBar; if (over) seenAt[id] = nowT; else if (open[id] && nowT - seenAt[id] < 2000) over = true;   // an opened toolbar stays about 2 s after the pointer left, so it can be reached
    OvLiveRegister(mn, mx); if (overBar) OvLiveRegister(bA[id], bB[id]);
    OvBusyAdd(mn, mx);
    if ((!isOpen && !ovLiveActive) || !Ex.camHoverBar || io.WantCaptureMouse || !over) { open[id] = false; return 0; }
    const float rx = (std::min)(mx.x, io.DisplaySize.x - 6.0f), ty = (std::max)(mn.y, 4.0f);   // a stretched or screen-edge box: the toolbar is pulled back onto the screen
    const float fs = 12.0f * scale, bh = 20.0f * scale, pad = 4.0f * scale;
    int act = 0;
    const auto inR = [&](ImVec2 a, ImVec2 b) { return io.MousePos.x >= a.x && io.MousePos.x < b.x && io.MousePos.y >= a.y && io.MousePos.y < b.y; };
    const auto button = [&](ImVec2 a, ImVec2 b, const char* t, bool on, const char* tip) {
        const bool h = inR(a, b);
        draw->AddRectFilled(a, b, on ? IM_COL32(40, 120, 220, 250) : h ? IM_COL32(80, 80, 80, 252) : IM_COL32(18, 18, 18, 245), 4 * scale); draw->AddRect(a, b, IM_COL32(255, 255, 255, h ? 200 : 110), 4 * scale);
        const ImVec2 ts = font->CalcTextSizeA(fs, 1000, 0, t);
        CamDrawText(draw, font, fs, ImVec2(a.x + (b.x - a.x - ts.x) * 0.5f, a.y + (b.y - a.y - ts.y) * 0.5f), IM_COL32(255, 255, 255, 255), t);
        if (h) { barHit = true; if (tip) TipShow("%s", tip); }
        return h && !sideMenuOpen && ImGui::IsMouseClicked(0);
    };
    const bool onLeft = leftX >= 0.0f; const float lx = (std::max)(leftX, 4.0f);
    const ImVec2 i0 = onLeft ? ImVec2(lx + pad, ty + pad) : ImVec2(rx - bh - pad, ty + pad), i1 = onLeft ? ImVec2(lx + pad + bh, ty + pad + bh) : ImVec2(rx - pad, ty + pad + bh); bA[id] = onLeft ? ImVec2(lx, ty) : i0; bB[id] = onLeft ? ImVec2(i1.x + pad, ty + pad * 2 + bh) : ImVec2(rx, ty + pad * 2 + bh);
    if (button(i0, i1, open[id] ? "x" : "...", false, open[id] ? "Close this toolbar." : "Open the toolbar for this camera window.")) open[id] = !open[id];
    if (open[id]) {
        struct B { const char* t; const char* tip; int code; bool on; };
        const B bs[4] = {
            {pinned ? "Pinned" : "Pin", pinned ? "Pinned: this window is locked where it is.\nClick to unpin, then drag it while the menu is open." : "Not pinned: drag this window while the menu is open.\nClick to pin it (lock it in place).", 1, pinned},
            {"-", "Make this window smaller.", 2, false}, {"+", "Make this window bigger.", 3, false},
            {"Reset", "Put this window back in its default place.", 4, false}};
        float x = onLeft ? i1.x + pad : i0.x - pad;
        for (int q = 0; q < 4; q++) {
            const int k = onLeft ? q : 3 - q;
            const float w = font->CalcTextSizeA(fs, 1000, 0, bs[k].t).x + 14.0f * scale;
            const ImVec2 a(onLeft ? x : x - w, i0.y), b(onLeft ? x + w : x, i1.y);
            if (button(a, b, bs[k].t, bs[k].on, bs[k].tip)) act = bs[k].code;
            if (onLeft) { x = b.x + pad; bB[id].x = (std::max)(bB[id].x, b.x + pad); } else { x = a.x - pad; bA[id].x = (std::min)(bA[id].x, a.x - pad); }
        }
    }
    return act;
}
// Free positions are saved as "me on the left". While I stand on the right (real or chosen side) they are mirrored on the screen only; the saved numbers never change.
// Set once per frame by the camera drawing (and by the preview scene); everything below reads it, so no extra work is done.
static bool camMirror = false;
static float CamMirDrag() { return camMirror ? 0.01f : 0.0f; }   // PreviewDrag's "mirrored" switch (the camera stores the CENTRE, so no width is needed)
// Unpinning keeps the window exactly where it is: its spot is stored as a free position (position mode 7).
static void CamUnpinHere(int& posMode, int& xPct, int& yPct, ImVec2 mn, ImVec2 mx) {
    const ImGuiIO& io = ImGui::GetIO();
    if (io.DisplaySize.x <= 0 || io.DisplaySize.y <= 0) return;
    posMode = 7;
    xPct = std::clamp(static_cast<int>(std::lround((mn.x + mx.x) * 0.5f / io.DisplaySize.x * 100.0f)), 0, 100);
    if (camMirror) xPct = 100 - xPct;
    yPct = std::clamp(static_cast<int>(std::lround(mn.y / io.DisplaySize.y * 100.0f)), 0, 90);
}

// A small key row (label, key name, Assign, Clear) under a tickbox; 'id' is the same binding id as the main hotkey row at the top of the tab, so both rows are one setting.
// An unpinned window can be dragged from ANY position mode: the first click on it turns its current spot into a free position (nothing jumps).
static void CamFreeOnClick(bool pinned, int& posMode, int freeMode, int& xPct, int& yPct, ImVec2 mn, ImVec2 mx, bool barHit) {
    if (pinned || barHit || sideMenuOpen || (!isOpen && !(ovLiveActive && ovLiveOk)) || posMode == freeMode) return;
    const ImGuiIO& io = ImGui::GetIO();
    if (io.WantCaptureMouse || !ImGui::IsMouseClicked(0)) return;
    if (io.MousePos.x < mn.x || io.MousePos.x > mx.x || io.MousePos.y < mn.y || io.MousePos.y > mx.y) return;
    CamUnpinHere(posMode, xPct, yPct, mn, mx);
    posMode = freeMode;
}
static void CamKeyRowSmall(const char* idStr, const char* label, int id, int* key, const char* tip) {
    ImGui::PushID(idStr); ImGui::Indent();
    ImGui::TextDisabled("%s: %s", label, HotkeyName(*key).c_str());
    Tip(tip);
    ImGui::SameLine();
    if (ImGui::SmallButton(bindingExtra == id ? "Press a key or Ctrl / Alt / Shift + key (Esc cancels, Backspace clears)" : "Assign")) { bindingExtra = id; bindingMicrophoneKey = false; bindingMenuKey = false; }
    ImGui::SameLine();
    if (ImGui::SmallButton("Clear")) { *key = 0; if (bindingExtra == id) bindingExtra = 0; SaveAllSettings(); }
    ImGui::Unindent(); ImGui::PopID();
}

static bool CamInMatch(uint64_t now) {   // no copy of the pair: this runs every frame
    static bool lastAnswer = false;
    std::unique_lock lock(VoiceChat::presentationMutex, std::try_to_lock); if (!lock.owns_lock()) return lastAnswer;   // never wait for the voice thread on the frame thread: keep the last answer
    const auto& pair = VoiceChat::matchVoicePair;
    // PC opponent: both Steam IDs known. Console opponent: no Steam ID, but the verified opponent record is present (pair.present).
    return lastAnswer = (VoiceChat::FreshMatchVoicePair(pair, now) || (pair.present && now >= pair.presentAt && now - pair.presentAt < 500));
}

// ------------------------------------------------------------------ prompts (opponent changed something, lag guard)

// After the camera key switched cameras ON: say what the camera is doing, once, in plain words (no pop-up at automatic match starts).
static void CamF3Report(uint64_t now) {
    if (camF3Phase != 1) return;
    const uint64_t since = now - camF3At;
    if (!VoiceChat::camMaster.load()) { camF3Phase = 0; return; }
    if (!VoiceChat::camScanDone.load() && since < 2500) return;
    const CamPick pick = CamPickNow(Ex.camHideNamePopup);
    if (!pick.any) { NotifyCam("CAMERAS ON - NO CAMERA", "No camera detected. Plug one in, or pick one in the Camera tab.", 5); camF3Phase = 0; return; }
    if (pick.onlyVirtual) { NotifyCam("CAMERAS ON - PHONE CAMERA NOT USED", "Only a phone camera found, not used. Allow it in the Camera tab or plug in a webcam.", 6); camF3Phase = 0; return; }
    if (VoiceChat::camLive.load() || VoiceChat::camOpenSeq.load() != camF3Seq) { NotifyCam("CAMERA CONNECTED", pick.label, 4); camF3Phase = 0; return; }
    const int err = VoiceChat::camError.load();
    if (since > 1500 && (err == 2 || err == 3)) {
        NotifyCam("CAMERA PROBLEM", err == 2 ? "The camera is busy or blocked. Is another app using it?" : "This camera's picture format is not supported. Try another camera.", 6);
        camF3Phase = 0; return;
    }
    const bool engineTrying = VoiceChat::camLocalWantedUntil.load() > now;
    if (engineTrying) {
        if (!camF3WaitShown && since > 700) { camF3WaitShown = true; NotifyCam("CAMERAS ON", "Waiting for the camera...", 3); }
        if (since > 12000) { NotifyCam("CAMERAS ON - CAMERA NOT READY", "The camera did not start. Check that no other app is using it.", 6); camF3Phase = 0; }
        return;
    }
    if (since >= 400) { NotifyCam("CAMERAS ON", "Main camera uses " + pick.label + ". It switches on when a match needs it.", 5); camF3Phase = 0; }
}
static void CamPromptTick(uint64_t now) {
    CamF3Report(now);
    static int prevBits = -2, prevLag = 0;
    static bool wasMatch = false;
    const bool match = CamInMatch(now);
    const int bits = match ? CamRemote(now) : -1;
    if (!match || !VoiceChat::camMaster.load()) { prevBits = -2; prevLag = 0; wasMatch = match; return; }
    if (!wasMatch) { prevBits = -2; prevLag = 0; }
    wasMatch = true;
    if (Ex.camStatusPopup && bits >= 0 && prevBits >= 0) {
        const int changed = bits ^ prevBits;
        if (changed & VoiceChat::CamStatMaster) Notify((bits & VoiceChat::CamStatMaster) ? "OPPONENT CAMERA ON" : "OPPONENT CAMERA OFF",
            (bits & VoiceChat::CamStatMaster) ? "Your opponent turned their camera feature on." : "Your opponent turned their camera feature off.", 4);
        else if ((changed & VoiceChat::CamStatMyOn) && (bits & VoiceChat::CamStatMaster)) Notify((bits & VoiceChat::CamStatMyOn) ? "OPPONENT CAMERA ON" : "OPPONENT CAMERA OFF",
            (bits & VoiceChat::CamStatMyOn) ? "Your opponent switched their camera back on." : "Your opponent switched their camera off.", 4);
        if ((changed & VoiceChat::CamStatWatching) && Ex.camShare && VoiceChat::camMyOn.load()) Notify((bits & VoiceChat::CamStatWatching) ? "THEY CAN SEE YOUR CAMERA" : "THEY HID YOUR CAMERA",
            (bits & VoiceChat::CamStatWatching) ? "Your opponent is watching your camera again." : "Your opponent hid your camera. Nothing is sent to them now.", 4);
    }
    {   // how many cameras each side shows: a short message whenever it changes during a match (also when I change my own setting)
        static int pSend = -1, pWatchRemote = -1, pTheirN = -1, pMyWatch = -1;
        const int xm = VoiceChat::camRemoteExtra.load(), theirN = 1 + ((xm & 1) ? 1 : 0) + ((xm & 2) ? 1 : 0), sendN = VoiceChat::CamSendN(), rw = VoiceChat::camRemoteWatch.load(), myW = VoiceChat::camWatchCount.load();
        const auto note = [](const std::string& t, const std::string& d) { Notify(t.c_str(), d.c_str(), 4); };
        if (Ex.camStatusPopup && bits >= 0 && pSend >= 0) {
            if (sendN != pSend) note(std::string("SHOWING ") + std::to_string(sendN) + (sendN == 1 ? " CAMERA" : " CAMERAS"), "You now show your opponent " + std::to_string(sendN) + " of your cameras.");
            else if (rw != pWatchRemote && sendN > 1) note(std::string("OPPONENT WATCHES ") + std::to_string((std::min)(rw, sendN)) + (rw == 1 ? " CAMERA" : " CAMERAS"), "Your opponent now looks at " + std::to_string((std::min)(rw, sendN)) + " of your " + std::to_string(sendN) + " cameras.");
            if (theirN != pTheirN) note(std::string("OPPONENT SHOWS ") + std::to_string(theirN) + (theirN == 1 ? " CAMERA" : " CAMERAS"), "Your opponent now shows " + std::to_string(theirN) + (theirN == 1 ? " camera." : " cameras."));
            else if (myW != pMyWatch && theirN > 1) note(std::string("YOU LOOK AT ") + std::to_string((std::min)(myW, theirN)) + (myW == 1 ? " CAMERA" : " CAMERAS"), "You now look at " + std::to_string((std::min)(myW, theirN)) + " of your opponent's " + std::to_string(theirN) + " cameras.");
        }
        pSend = sendN; pWatchRemote = rw; pTheirN = theirN; pMyWatch = myW;
    }
    if (bits >= 0) prevBits = bits;
    const int lag = VoiceChat::camLagState.load();
    if (Ex.camLagPopup && lag != prevLag && lag > 0) Notify(lag == 2 ? "CAMERA PAUSED" : "CAMERA QUALITY LOWERED",
        lag == 2 ? "The connection was struggling, so your camera picture is paused for a few seconds to protect voice and gameplay." :
                   "The connection was struggling, so your camera picture was made smaller to protect voice and gameplay.", 5);
    prevLag = lag;
}


// ------------------------------------------------------------------ camera log (off by default)
// One text file, one line per event or per second: network numbers (ping, packets, queue), the overlay's frame times, the camera's own cost and
// every camera state change. Lines are collected in memory and written about once a second by the overlay, so the log itself can never stall the game.
static std::string camLogStatus;
static bool camLogHeaderDue = false;
static std::filesystem::path CamLogDir() {
    if (!Ex.camLogDir.empty()) return std::filesystem::path(WidenUtf8(Ex.camLogDir));
    return SettingsDir();
}
static std::filesystem::path CamLogPath() { return CamLogDir() / "voice_camera_log.txt"; }
static std::string CamClock(int64_t ms) {
    const time_t t = static_cast<time_t>(ms / 1000); tm local{};
    localtime_s(&local, &t);
    char buf[24]; snprintf(buf, sizeof(buf), "%02d:%02d:%02d.%03d", local.tm_hour, local.tm_min, local.tm_sec, static_cast<int>(ms % 1000));
    return buf;
}
static void CamLogMark() {
    if (!Ex.camLogOn) { Notify("CAMERA LOG IS OFF", "Turn on 'Write a camera log' in the Camera tab first.", 3); return; }
    VoiceChat::CamLog("MARK   >>> you pressed the marker key: lag or a problem was felt right now <<<");
    Notify("LOG MARKER ADDED", "The moment was written to the camera log.", 2.5);
}
static std::string CamHeaderText() {
    static const char* res[] = {"360p", "480p", "720p", "1080p", "4K"};
    std::string h = "\n==== Camera log started " + CamClock(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count()) + " ====\n";
    h += "Pro build v0.6. Settings: cameras " + std::string(VoiceChat::camMaster.load() ? "ON" : "off") + ", capture " + res[std::clamp(Ex.camCapRes, 0, 4)] + " @" + std::to_string(Ex.camCapFps) +
         " fps, send max level " + std::to_string(Ex.camSendMax) + ", ask level " + std::to_string(Ex.camRxMax) + ", auto " + (Ex.camAuto ? "on" : "off") +
         ", share " + (Ex.camShare ? "on" : "off") + ".\n";
    h += "How to read it:  NET = connection numbers once a second while a Pro opponent is connected (ping, qLocal/qRemote 1.00 = perfect, out/in KB/s of the whole session,\n";
    h += "  queueMs = data waiting to be sent, serving = my camera is being sent). PERF = my overlay frame rate and camera cost. STATE / EVENT / GUARD / ENGINE = things that changed.\n";
    h += "  MARK = you pressed the marker key. Compare NET lines with serving=0 and serving=1: if ping and queueMs stay the same, the camera is not the cause.\n";
    return h;
}
static void CamLogFlush(uint64_t now) {
    static uint64_t flushAt = 0;
    if (now < flushAt) return;
    flushAt = now + 1000;
    std::vector<std::pair<int64_t, std::string>> lines;
    { std::lock_guard lock(VoiceChat::camLogMutex); lines.swap(VoiceChat::camLogQueue); }
    if (lines.empty() && !camLogHeaderDue) return;
    std::stable_sort(lines.begin(), lines.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    const auto dir = CamLogDir(); const auto path = CamLogPath();
    static uint64_t checkAt = 0; static std::atomic<bool> checking{false};
    if (now >= checkAt && !checking.exchange(true)) {   // folder / size check only now and then, on a helper thread (a slow disk or a synced folder must never stop the game's frame)
        checkAt = now + 30000;
        std::thread([dir, path] {
            std::error_code ec;
            std::filesystem::create_directories(dir, ec);
            if (std::filesystem::exists(path, ec) && std::filesystem::file_size(path, ec) > 6u * 1024 * 1024) {   // keep the file small: the old one becomes .old
                std::filesystem::rename(path, dir / "voice_camera_log.old.txt", ec);
                if (ec) std::filesystem::remove(path, ec);
            }
            checking = false;
        }).detach();
    }
    std::string data;
    if (camLogHeaderDue) { data += CamHeaderText(); camLogHeaderDue = false; }
    for (const auto& [ms, text] : lines) data += CamClock(ms) + " " + text + "\n";
    gfx::AppendAsync(path.wstring(), std::move(data), false);   // written by a helper thread
    camLogStatus = "Writing to the log file.";
}
struct CamSummary {
    uint64_t start = 0; int secs = 0, n[2] = {0, 0}, maxPing[2] = {0, 0}, maxQueue = 0, spikes = 0, guardDown = 0, dropped0 = 0, cpuN = 0, upN = 0;
    double sum[2] = {0, 0}, cpuSum = 0, upSum = 0;
};
static void CamLogSummary(const CamSummary& m) {   // a short "what happened in this match" block, with a plain verdict
    char buf[400];
    snprintf(buf, sizeof(buf), "SUMMARY ---- match summary (%d s) ----", m.secs); VoiceChat::CamLog(buf);
    for (int g = 0; g < 2; ++g) {
        if (m.n[g] == 0) snprintf(buf, sizeof(buf), "SUMMARY ping while my camera was %s: no data", g ? "SENDING" : "not sending");
        else snprintf(buf, sizeof(buf), "SUMMARY ping while my camera was %s: average %.0f ms, worst %d ms (%d s)", g ? "SENDING" : "not sending", m.sum[g] / m.n[g], m.maxPing[g], m.n[g]);
        VoiceChat::CamLog(buf);
    }
    snprintf(buf, sizeof(buf), "SUMMARY worst send queue %d ms | overlay frames over 40 ms: %d | lag-guard reductions: %d | lost camera pictures: %d | camera cost %.1f ms | average send %.0f KB/s",
        m.maxQueue, m.spikes, m.guardDown, VoiceChat::camRxDropped.load() - m.dropped0, m.cpuN ? m.cpuSum / m.cpuN / 1000.0 : 0.0, m.upN ? m.upSum / m.upN : 0.0);
    VoiceChat::CamLog(buf);
    std::string verdict;
    if (m.n[1] >= 5 && m.n[0] >= 5) {
        const double diff = m.sum[1] / m.n[1] - m.sum[0] / m.n[0];
        if (diff >= 15.0) { snprintf(buf, sizeof(buf), "ping was %.0f ms higher while my camera was sending: the camera MAY be adding lag (look at the GUARD and NET lines)", diff); verdict = buf; }
        else verdict = "ping did not rise while my camera was sending: the camera is unlikely to be the cause of lag";
    } else if (m.n[1] < 5) verdict = "my camera was sent for only " + std::to_string(m.n[1]) + " s, too little to compare";
    else verdict = "not enough time without the camera to compare";
    if (m.maxQueue > 60) verdict += "; data sometimes waited more than 60 ms to be sent (connection busy)";
    if (m.spikes >= 5) verdict += "; the overlay had " + std::to_string(m.spikes) + " slow frames (game or PC stutter, not necessarily the camera)";
    VoiceChat::CamLog("SUMMARY verdict: " + verdict);
}
static void CamLogTick(const ImGuiIO& io, uint64_t now) {
    static CamSummary sum;
    static bool wasOn = false, wasMatch = false;
    static uint64_t secondAt = 0; static float maxDt = 0; static int spikes = 0, frames = 0;
    static int pMaster = -1, pMy = -1, pWatch = -1, pErr = -1, pLag = -1, pLevel = -1, pRemote = -2, pLive = -1;
    if (!Ex.camLogOn) {
        if (wasOn) { wasOn = false; camLogHeaderDue = false; std::lock_guard lock(VoiceChat::camLogMutex); VoiceChat::camLogQueue.clear(); camLogStatus.clear(); }
        return;
    }
    if (!wasOn) { wasOn = true; camLogHeaderDue = true; pMaster = pMy = pWatch = pErr = pLag = pLevel = pLive = -1; pRemote = -2; wasMatch = false; secondAt = now; maxDt = 0; spikes = 0; frames = 0; }
    ++frames; if (io.DeltaTime > maxDt) maxDt = io.DeltaTime; if (io.DeltaTime > 0.040f) ++spikes;
    const bool match = CamInMatch(now);
    if (match != wasMatch) {
        wasMatch = match; VoiceChat::CamLog(match ? "EVENT  match started (1v1 voice pair found)" : "EVENT  match ended");
        if (match) { sum = CamSummary{}; sum.start = now; sum.dropped0 = VoiceChat::camRxDropped.load(); }
        else if (Ex.camLogSummary && sum.start) { sum.secs = static_cast<int>((now - sum.start) / 1000); CamLogSummary(sum); sum.start = 0; }
    }
    // state changes
    const int master = VoiceChat::camMaster.load(), my = VoiceChat::camMyOn.load(), watch = VoiceChat::camWatch.load(), err = VoiceChat::camError.load(), lag = VoiceChat::camLagState.load(), level = VoiceChat::camEffLevel.load(), live = VoiceChat::camLive.load();
    const int remote = CamRemote(now);
    if (master != pMaster || my != pMy || watch != pWatch || err != pErr || lag != pLag || level != pLevel || remote != pRemote || live != pLive) {
        char buf[300];
        snprintf(buf, sizeof(buf), "STATE  cameras=%s myCamera=%s watching=%s cameraOpen=%s error=%d lagGuard=%d sendLevel=%d opponentStatus=%s0x%02X",
            master ? "ON" : "off", my ? "on" : "off", watch ? "yes" : "hidden", live ? "yes" : "no", err, lag, level, remote < 0 ? "none " : "", remote < 0 ? 0 : remote);
        VoiceChat::CamLog(buf);
        if (lag > 0 && lag != pLag && sum.start) ++sum.guardDown;
        pMaster = master; pMy = my; pWatch = watch; pErr = err; pLag = lag; pLevel = level; pRemote = remote; pLive = live;
    }
    if (now - secondAt >= 1000) {
        const float seconds = (now - secondAt) / 1000.0f;
        static uint64_t perfIdleAt = 0;   // the camera log is a plain file: with nothing going on (no match, camera closed, nothing sent or received, no slow frame) one PERF line every 10 s is enough instead of one a second (it was 6 MB of identical lines)
        const bool perfBusy = match || live || spikes > 0 || VoiceChat::camUpKBs.load() > 0 || VoiceChat::camDownKBs.load() > 0 || VoiceChat::camRxDropped.load() > 0;
        if ((match || master) && (perfBusy || now - perfIdleAt >= 10000)) {
            if (!perfBusy) perfIdleAt = now;
            char buf[320];
            snprintf(buf, sizeof(buf), "PERF   overlayFps=%.0f maxFrame=%.1fms framesOver40ms=%d | camera: cpu=%.1fms send=%dKB/s(%dfps) receive=%dKB/s(%dfps) droppedPictures=%d capture=%dx%d@%d",
                frames / seconds, maxDt * 1000.0f, spikes, VoiceChat::camCpuUs.load() / 1000.0f, VoiceChat::camUpKBs.load(), VoiceChat::camTxFps.load(), VoiceChat::camDownKBs.load(), VoiceChat::camRxFps.load(),
                VoiceChat::camRxDropped.load(), VoiceChat::camCaptureW.load(), VoiceChat::camCaptureH.load(), VoiceChat::camCaptureFps.load());
            VoiceChat::CamLog(buf);
        }
        if (match && sum.start) {
            const int ping = VoiceChat::camPingMs.load(), g = VoiceChat::camServingNow.load() ? 1 : 0;
            if (ping >= 0) { ++sum.n[g]; sum.sum[g] += ping; sum.maxPing[g] = (std::max)(sum.maxPing[g], ping); }
            sum.maxQueue = (std::max)(sum.maxQueue, VoiceChat::camQueueMs.load()); sum.spikes += spikes;
            if (VoiceChat::camCpuUs.load() > 0) { sum.cpuSum += VoiceChat::camCpuUs.load(); ++sum.cpuN; }
            if (g) { sum.upSum += VoiceChat::camUpKBs.load(); ++sum.upN; }
        }
        secondAt = now; maxDt = 0; spikes = 0; frames = 0;
    }
    CamLogFlush(now);
}

// ------------------------------------------------------------------ drawing
static void CamDrawText(ImDrawList* draw, ImFont* font, float size, ImVec2 at, ImU32 col, const char* text) {
    draw->AddText(font, size, ImVec2(at.x + 1, at.y + 1), IM_COL32(0, 0, 0, 200), text);
    draw->AddText(font, size, at, col, text);
}
static ImU32 CamCol(const int c[3], int a) { return IM_COL32(c[0], c[1], c[2], std::clamp(a, 0, 255)); }

// One camera window. tex < 0: placeholder with a message instead of a picture.
// "Show my camera on the screen even if my opponent has no mod": the SAME setting is shown in MASTER SWITCH AND HOTKEYS and in SHARING AND SAFETY,
// and it is also the third choice of the "Show my own camera window" list. Greyed out while that list says Never.
static void CamNoModCheck(const char* id) {
    bool v = Ex.camShowMine && Ex.camShowNoMod;
    ImGui::BeginDisabled(!Ex.camShowMine);
    const bool changed = ImGui::Checkbox((std::string("Show my camera on the screen even if my opponent has no mod##") + id).c_str(), &v);
    ImGui::EndDisabled();
    if (changed) { Ex.camShowNoMod = v; ExtrasApplyRuntime(); SaveAllSettings(); }
    ImGui::SameLine();
    {
        static const char* const whenNames[] = {"Always on (default)", "On when an online match begins", "On when an offline or online match begins"};
        ImGui::BeginDisabled(!Ex.camShowMine || !Ex.camShowNoMod);
        ImGui::SetNextItemWidth(ImGui::GetFontSize() * 20.0f);
        if (ImGui::BeginCombo((std::string("##camwhen") + id).c_str(), whenNames[std::clamp(Ex.camNoModWhen, 0, 2)])) {
            for (int i = 0; i < 3; ++i) if (ImGui::Selectable(whenNames[i], i == Ex.camNoModWhen)) { Ex.camNoModWhen = i; ExtrasApplyRuntime(); SaveAllSettings(); }
            ImGui::EndCombo();
        }
        ImGui::EndDisabled();
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) TipShow("%s",
            "When your own camera window appears (only used while the tickbox on the left is ticked and your camera is on, F3 or your own key).\n"
            "Always on (default): the window is there as soon as your camera is on, also in menus and lobbies, so nothing has to start when a match begins. Turn the camera off with F3 or your own key. While it is up, the 'preview' of your camera is not shown a second time.\n"
            "On when an online match begins: only in online matches (how it worked before).\n"
            "On when an offline or online match begins: also in offline fights (training, versus).\n"
            "The window can be dragged, resized and moved like before (CAMERA PREVIEWS AND CAMERA SETTINGS > Windows).");
    }
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) TipShow("%s",
        !Ex.camShowMine ? "Greyed out because 'Show my own camera window' (SHARING AND SAFETY) is set to Never, so you do not see your own camera at all. Change that list first."
        : "ON by default. When you press the camera key (F3), your own camera window is shown in every 1v1 match, even against players who do not have the mod or are on console. They cannot see you; this is only what YOU see.\n"
          "OFF: your window is shown only against opponents who have the Pro camera.\n"
          "This only changes what you see. It does not change what your opponent can see (that is 'Let my opponent see my camera'). If an opponent has muted your camera, you still get the usual icon and the loading-screen prompt.\n"
          "Same setting as 'Show my own camera window' in SHARING AND SAFETY and the one in MASTER SWITCH AND HOTKEYS.");
}
static void CamDrawWindow(ImDrawList* draw, ImFont* font, ImVec2 mn, ImVec2 mx, int slot, bool mirror, const char* message, float scale, float alphaF) {
    const float w = mx.x - mn.x, h = mx.y - mn.y;
    const int shape = std::clamp(Ex.camShape, 0, 2);
    const float round = shape == 0 ? 0.0f : shape == 2 ? (std::min)(w, h) * 0.5f : Ex.camRadius * scale;
    const int a = static_cast<int>(255 * alphaF);
    const bool pic = slot >= 0 && camtex::Ready(slot);
    if (pic) {
        float u0 = 0, u1 = 1;
        if (shape == 2 && camtex::Width(slot) > 0 && camtex::Height(slot) > 0) {   // circle: centre square crop of a wider picture
            const float ratio = static_cast<float>(camtex::Height(slot)) / static_cast<float>(camtex::Width(slot));
            u0 = (1.0f - ratio) * 0.5f; u1 = u0 + ratio;
        }
        const float tw = static_cast<float>(camtex::Width(slot)) / 640.0f, th = static_cast<float>(camtex::Height(slot)) / 360.0f;   // the texture is 640x360, the picture fills the top-left
        const float ua = u0 * tw, ub = u1 * tw;
        draw->AddImageRounded(camtex::Id(slot), mn, mx, ImVec2(mirror ? ub : ua, 0), ImVec2(mirror ? ua : ub, th), IM_COL32(255, 255, 255, a), round);
    } else {
        draw->AddRectFilled(mn, mx, IM_COL32(20, 20, 24, static_cast<int>(210 * alphaF)), round);
        const bool noCam = message && (strncmp(message, "No camera", 9) == 0 || strncmp(message, "Only a phone", 12) == 0);
        if (noCam) {   // a camera icon with a slash and a short text, all inside the window (nothing is written outside it)
            const float isz = (std::min)(w, h) * 0.34f, fs = (std::max)(9.0f * scale, (std::min)(13.0f * scale, w / 18.0f));
            const bool two = h > 70 * scale && strncmp(message, "No camera", 9) == 0;
            const float blockH = isz + 6 * scale + fs * (two ? 2.6f : 1.4f);
            const float top = mn.y + (h - blockH) * 0.5f;
            DrawCamIcon(draw, ImVec2(mn.x + w * 0.5f, top + isz * 0.5f), isz, IM_COL32(235, 90, 90, a), true);
            const char* l1 = strncmp(message, "No camera", 9) == 0 ? "No camera detected" : message;
            const ImVec2 t1 = font->CalcTextSizeA(fs, w - 12 * scale, w - 12 * scale, l1);
            font->RenderText(draw, fs, ImVec2(mn.x + (w - t1.x) * 0.5f, top + isz + 6 * scale), IM_COL32(235, 235, 240, a), ImVec4(mn.x, mn.y, mx.x, mx.y), l1, nullptr, w - 12 * scale, false);
            if (two) {
                const char* l2 = "Plug one in, then press Scan in the Camera tab.";
                const float fs2 = fs * 0.8f; const ImVec2 t2 = font->CalcTextSizeA(fs2, w - 12 * scale, w - 12 * scale, l2);
                font->RenderText(draw, fs2, ImVec2(mn.x + (w - t2.x) * 0.5f, top + isz + 6 * scale + t1.y + 2 * scale), IM_COL32(170, 172, 182, a), ImVec4(mn.x, mn.y, mx.x, mx.y), l2, nullptr, w - 12 * scale, false);
            }
        } else if (message && *message) {
            const float fs = 13.0f * scale;
            const ImVec2 ts = font->CalcTextSizeA(fs, w - 12 * scale, w - 12 * scale, message);
            font->RenderText(draw, fs, ImVec2(mn.x + (w - ts.x) * 0.5f, mn.y + (h - ts.y) * 0.5f), IM_COL32(230, 230, 235, a), ImVec4(mn.x, mn.y, mx.x, mx.y), message, nullptr, w - 12 * scale, false);
        }
    }
    if (Ex.camBorder > 0) {
        const float t = (Ex.camBorder == 1 ? 1.5f : 4.0f) * scale;
        if (shape == 2) draw->AddCircle(ImVec2((mn.x + mx.x) * 0.5f, (mn.y + mx.y) * 0.5f), (std::min)(w, h) * 0.5f, CamCol(Ex.camBorderCol, a), 0, t);
        else draw->AddRect(mn, mx, CamCol(Ex.camBorderCol, a), round, 0, t);
    }
}

// small info chip on the opponent's camera window (off by default): their connection, and whether either camera is being reduced by the lag guard
static void CamDrawInfo(ImDrawList* draw, ImFont* font, ImVec2 mn, float scale, bool preview, int remote) {
    if (!Ex.camInfoOn) return;
    const int mode = std::clamp(Ex.camInfoMode, 0, 3);
    const int ping = preview ? 38 : VoiceChat::camPingMs.load(), link = preview ? 100 : VoiceChat::camLinkPct.load();
    const bool mine = !preview && VoiceChat::camLagState.load() > 0, theirs = !preview && remote >= 0 && (remote & VoiceChat::CamStatLagged) != 0;
    std::string t;
    const auto add = [&](const std::string& piece) { if (!t.empty()) t += "   "; t += piece; };
    if (mode != 2) add(ping >= 0 ? "Ping " + std::to_string(ping) + " ms" : std::string("Ping ?"));
    if (mode == 1 || mode == 3) add(link >= 0 ? "Link " + std::to_string(link) + "%" : std::string("Link ?"));
    if (mode >= 2) add(std::string("Camera guard: you ") + (mine ? "reduced" : "OK") + ", them " + (theirs ? "reduced" : "OK"));
    const float fs = 11.0f * scale;
    const ImVec2 ts = font->CalcTextSizeA(fs, 1000.0f, 0.0f, t.c_str());
    const ImVec2 a(mn.x + 4 * scale, mn.y + 4 * scale), b(a.x + ts.x + 10 * scale, a.y + ts.y + 6 * scale);
    const bool warn = mine || theirs || ping >= 150;
    draw->AddRectFilled(a, b, warn ? IM_COL32(210, 130, 20, 225) : IM_COL32(15, 15, 20, 200), 4 * scale);
    draw->AddText(font, fs, ImVec2(a.x + 5 * scale, a.y + 3 * scale), IM_COL32(255, 255, 255, 255), t.c_str());
}

// Window placement, shared by the real game screen and the scene preview (which calls it with a virtual 1920x1080 screen).
// mode: 0 life bar adjacent (above the tile), 1 below the tile, 2 bottom corner, 3 middle of the side, 4 bottom middle (to the side), 5 top middle (to the side), 6 free
static ImVec2 CamTilePos(float W, float H, int side, float tile) {   // same as FighterVoicePosition, for any screen size
    const float hudScale = (std::min)(W / 1920.0f, H / 1080.0f);
    const float left = (W - 1920 * hudScale) * .5f + voiceHudReference.x * hudScale;
    return {side == 0 ? left : W - left - tile, voiceHudReference.y * hudScale};
}
static void CamComputeBox(float W, float H, float scale, float tile, float aspect, int side, int mode, int xPct, int yPct, float heightScale, int sizePct, ImVec2& mn, ImVec2& mx) {
    float w = 200.0f * scale * std::clamp(sizePct, 20, 300) / 100.0f;
    float h = w / (std::max)(0.2f, aspect);
    if (Ex.camShape == 2) { const float s = (std::min)(w, h); w = h = s; }
    const float maxW = W * 0.45f; if (w > maxW) { h *= maxW / w; w = maxW; }
    h *= heightScale;   // the opponent's quiet message box is flatter than a picture
    const float margin = 12.0f * scale;
    const ImVec2 at = CamTilePos(W, H, side, tile);
    const float edgeX = side == 0 ? margin : W - w - margin;
    const float tileX = side == 0 ? at.x : at.x + tile - w;
    const float midX = side == 0 ? W * 0.5f - w - 24.0f * scale : W * 0.5f + 24.0f * scale;
    float x = 0, y = 0;
    switch (std::clamp(mode, 0, 7)) {
    case 0: x = tileX; y = at.y - h - 6.0f * scale; break;
    case 1: x = tileX; y = at.y + tile + 6.0f * scale; break;
    case 2: x = edgeX; y = H - h - margin; break;
    case 3: x = edgeX; y = (H - h) * 0.5f; break;
    case 4: x = midX; y = H - h - margin; break;
    case 5: x = midX; y = margin; break;
    default: x = W * (camMirror ? 100 - xPct : xPct) / 100.0f - w * 0.5f; y = H * yPct / 100.0f; break;
    }
    mn = ImVec2(std::round(std::clamp(x, 0.0f, (std::max)(0.0f, W - w))), std::round(std::clamp(y, 2.0f, (std::max)(2.0f, H - h))));
    mx = ImVec2(mn.x + w, mn.y + h);
}
static void CamDrawLive(ImDrawList* draw, ImFont* font, ImVec2 p, float scale, const char* text) {
    const float fs = 12.0f * scale;
    draw->AddRectFilled(p, ImVec2(p.x + fs * 3.6f, p.y + fs + 6 * scale), IM_COL32(200, 30, 30, 230), 4 * scale);
    draw->AddCircleFilled(ImVec2(p.x + 8 * scale, p.y + (fs + 6 * scale) * 0.5f), 3.0f * scale, IM_COL32(255, 255, 255, 255));
    CamDrawText(draw, font, fs, ImVec2(p.x + 15 * scale, p.y + 3 * scale), IM_COL32(255, 255, 255, 255), text);
}

// Size of the OPPONENT's window on my screen. Normally my own choice; if the opponent (Pro build) asked that their window is locked or limited, their request wins.
static int camOppSizeLive = -1;   // 'limited' mode: the size I am using right now (starts at their size, never saved)
static int CamRestrictMode(uint64_t now) { return CamRemote(now) >= 0 ? std::clamp(VoiceChat::camRemoteMode.load(), 0, 2) : 0; }
static int CamOppEffectiveSize(uint64_t now) {
    static int prevMode = 0;
    const int mode = CamRestrictMode(now);
    const int limit = std::clamp(VoiceChat::camRemoteLimit.load(), 20, 300), theirs = std::clamp(VoiceChat::camRemoteSize.load(), 40, 300);
    if (mode != prevMode) { prevMode = mode; if (mode == 2) camOppSizeLive = (std::min)(theirs, limit); }
    if (mode == 1) return theirs;
    if (mode == 2) { if (camOppSizeLive < 0) camOppSizeLive = (std::min)(theirs, limit); camOppSizeLive = std::clamp(camOppSizeLive, (std::min)(40, limit), limit); return camOppSizeLive; }
    return std::clamp(Ex.camOppSize, 40, 300);
}

// Same idea for the OPACITY of the opponent's window (Pro opponents may lock it, or limit it to a range).
static int camOppAlphaLive = -1;
static int CamRestrictAlphaMode(uint64_t now) { return CamRemote(now) >= 0 ? std::clamp(VoiceChat::camRemoteAlphaMode.load(), 0, 2) : 0; }
static int CamOppEffectiveAlpha(uint64_t now) {
    static int prevMode = 0;
    const int mode = CamRestrictAlphaMode(now);
    const int lo = std::clamp(VoiceChat::camRemoteAlphaMin.load(), 20, 100), hi = std::clamp(VoiceChat::camRemoteAlphaMax.load(), lo, 100), theirs = std::clamp(VoiceChat::camRemoteAlpha.load(), 20, 100);
    if (mode != prevMode) { prevMode = mode; if (mode == 2) camOppAlphaLive = std::clamp(theirs, lo, hi); }
    if (mode == 1) return theirs;
    if (mode == 2) { if (camOppAlphaLive < 0) camOppAlphaLive = std::clamp(theirs, lo, hi); camOppAlphaLive = std::clamp(camOppAlphaLive, lo, hi); return camOppAlphaLive; }
    return std::clamp(Ex.camOppAlpha, 20, 100);
}

// ... and for the blur of the opponent's window (levels 0 off .. 3 heavy).
static int camOppBlurLive = -1;
static int CamRestrictBlurMode(uint64_t now) { return CamRemote(now) >= 0 ? std::clamp(VoiceChat::camRemoteWinBlurMode.load(), 0, 2) : 0; }
static uint64_t CamMatchSince() { std::lock_guard lock(VoiceChat::presentationMutex); return VoiceChat::matchVoicePair.since; }
// 'Show my opponent's camera blurry at the start of each match': blur level (0 = none) for the first seconds after the opponent's FIRST picture of the match arrives.
static int CamOppStartBlurLevel(uint64_t now) {
    static uint64_t armedFor = 0, until = 0; static bool started = false;
    const uint64_t since = CamMatchSince();
    if (since != armedFor) { armedFor = since; until = 0; started = false; }   // new match: wait for its first picture again
    if (!Ex.camOppStartBlur) return 0;
    if (!started && camtex::Ready(1)) { started = true; until = now + static_cast<uint64_t>(std::clamp(Ex.camOppStartSecs, 1, 30)) * 1000; }
    return started && now < until ? std::clamp(Ex.camOppStartLevel, 1, 3) : 0;
}
static int CamOppEffectiveBlur(uint64_t now) {
    static int prevMode = 0;
    const int mode = CamRestrictBlurMode(now);
    const int lo = std::clamp(VoiceChat::camRemoteWinBlurMin.load(), 0, 3), hi = std::clamp(VoiceChat::camRemoteWinBlurMax.load(), lo, 3), theirs = std::clamp(VoiceChat::camRemoteWinBlur.load(), 0, 3);
    if (mode != prevMode) { prevMode = mode; if (mode == 2) camOppBlurLive = std::clamp(theirs, lo, hi); }
    if (mode == 1) return theirs;
    if (mode == 2) { if (camOppBlurLive < 0) camOppBlurLive = std::clamp(theirs, lo, hi); camOppBlurLive = std::clamp(camOppBlurLive, lo, hi); return camOppBlurLive; }
    return std::clamp(Ex.camOppBlur, 0, 3);
}


// ---------------------------------------------------------------- cameras 2 and 3: windows on the game screen
// Where an extra camera window goes: position mode 0 stacks it right under the previous camera window (camera 2 under camera 1, camera 3 under camera 2), mode 1 is a free spot.
static void CamExtraBox(float W, float H, float scale, float aspect, int sizePct, int posMode, int xPct, int yPct, float stackX, float stackY, bool alignRight, ImVec2& mn, ImVec2& mx) {
    float w = 200.0f * scale * std::clamp(sizePct, 20, 300) / 100.0f, h = w / (std::max)(0.2f, aspect);
    if (Ex.camShape == 2) { const float s = (std::min)(w, h); w = h = s; }
    const float maxW = W * 0.45f; if (w > maxW) { h *= maxW / w; w = maxW; }
    float x, y;
    if (posMode == 0) { x = alignRight ? stackX - w : stackX; y = stackY; }
    else { x = W * (camMirror ? 100 - xPct : xPct) / 100.0f - w * 0.5f; y = H * yPct / 100.0f; }
    mn = ImVec2(std::round(std::clamp(x, 0.0f, (std::max)(0.0f, W - w))), std::round(std::clamp(y, 2.0f, (std::max)(2.0f, H - h))));
    mx = ImVec2(mn.x + w, mn.y + h);
}
static float CamExtraAspect(int slot, int cfgAspect) {
    if (camtex::Ready(slot) && camtex::Height(slot) > 0) return static_cast<float>(camtex::Width(slot)) / static_cast<float>(camtex::Height(slot));
    return cfgAspect == 1 ? 4.0f / 3.0f : cfgAspect == 2 ? 1.0f : 16.0f / 9.0f;
}
// my cameras 2 and 3. 'gate' = the same conditions that show camera 1's window. baseMx.y is where the stack starts.
static void CamDrawMineExtras(ImDrawList* draw, ImFont* font, uint64_t now, int pv, bool gate, float scale, ImVec2 baseMn, ImVec2 baseMx, bool baseDrawn) {
    if (!gate && !(pv & 6)) return;
    const ImGuiIO& io = ImGui::GetIO();
    float stackX = baseMn.x, stackY = baseDrawn ? baseMx.y + 6.0f * scale : baseMn.y;
    for (int ci = 1; ci <= 2; ++ci) {
        const bool px = ((pv >> ci) & 1) != 0, pm = px || (pv & 1) != 0;   // px: this camera's own preview button; pm: any preview that shows it
        if (Ex.camCount <= ci && !px) continue;
        CamExtraCfg& c = Ex.camEx[ci - 1]; VoiceChat::CamExtraState& X = VoiceChat::camX[ci - 1];
        if (!c.show && !px) continue;
        if (!gate && !px) continue;
        const int slot = 4 + ci;
        if (VoiceChat::camMyOn.load() || pm) X.localWantedUntil = now + 1500;
        camtex::Want(slot, now);
        const char* msg = nullptr;
        if (!VoiceChat::camMyOn.load() && !pm) msg = "My camera is off";
        else if (!camtex::Ready(slot)) {
            const int err = X.error.load();
            msg = err == 1 ? (X.onlyVirtual.load() ? "Only a phone camera found, not used. Allow it in this camera's options." : "No camera detected") : err == 2 ? "Camera is busy or blocked" : err == 3 ? "Camera format not supported" : "Starting camera...";
        }
        ImVec2 mn, mx;
        CamExtraBox(io.DisplaySize.x, io.DisplaySize.y, scale, CamExtraAspect(slot, c.aspect), c.size, c.posMode, c.x, c.y, stackX, stackY, false, mn, mx);
        CamDrawWindow(draw, font, mn, mx, (VoiceChat::camMyOn.load() || pm) && camtex::Ready(slot) ? slot : -1, c.mirrorView, msg, scale, std::clamp(c.alpha, 20, 100) / 100.0f);
        bool barHit = false;
        {
            const int a = CamHoverBar(ci, draw, font, mn, mx, scale, c.pin, barHit);
            if (a == 1) { if (c.pin) { int dummy = 0; CamUnpinHere(dummy, c.x, c.y, mn, mx); c.posMode = 1; c.pin = false; } else c.pin = true; SaveAllSettings(); }
            else if (a == 2 || a == 3) { c.size = std::clamp(c.size + (a == 3 ? 10 : -10), 40, 300); SaveAllSettings(); }
            else if (a == 4) { c.posMode = 0; SaveAllSettings(); }
        }
        CamFreeOnClick(c.pin, c.posMode, 1, c.x, c.y, mn, mx, barHit);
        if (!barHit && c.posMode == 1 && !c.pin) PreviewDrag(mn, mx, c.x, c.y, 0, CamMirDrag());
        const float fs = 12.0f * scale; char label[16]; snprintf(label, sizeof label, ci == 1 ? "YOU - SECOND" : "YOU - THIRD");
        if (pm) CamDrawText(draw, font, fs, ImVec2(mn.x + 5 * scale, mx.y - fs - 4 * scale), IM_COL32(255, 255, 255, 255), label);
        stackX = mn.x; stackY = mx.y + 6.0f * scale;
    }
}
// the opponent's cameras 2 and 3 (only when they send them and I want to see them)
static void CamDrawOppExtras(ImDrawList* draw, ImFont* font, uint64_t now, float scale, ImVec2 baseMn, ImVec2 baseMx, bool allowShow, int sampleMask = 0) {   // sampleMask: bit 0 / 1 = draw a SAMPLE of the opponent's second / third camera (previews)
    const ImGuiIO& io = ImGui::GetIO();
    const int mask = VoiceChat::camRemoteExtra.load() & 3;
    const bool rightSide = (baseMn.x + baseMx.x) * 0.5f >= io.DisplaySize.x * 0.5f;
    float stackX = rightSide ? baseMx.x : baseMn.x, stackY = baseMx.y + 6.0f * scale;
    const int rSize = CamRestrictMode(now), rAlpha = CamRestrictAlphaMode(now), rBlur = CamRestrictBlurMode(now);
    for (int ci = 1; ci <= 2; ++ci) {
        CamExtraCfg& c = Ex.camEx[ci - 1]; VoiceChat::CamExtraState& X = VoiceChat::camX[ci - 1];
        const bool smp = ((sampleMask >> (ci - 1)) & 1) != 0;
        if (!smp && (!((mask >> (ci - 1)) & 1) || !c.oppShow || !allowShow || Ex.camWatchCount <= ci)) continue;
        const int slot = smp ? 3 : 6 + ci;
        if (!smp) camtex::Want(slot, now);
        X.oppBlurEff = (std::max)(rBlur != 0 ? CamOppEffectiveBlur(now) : std::clamp(c.oppBlur, 0, 3), CamOppStartBlurLevel(now));
        const char* msg = camtex::Ready(slot) ? nullptr : smp ? (ci == 1 ? "Opponent second camera (sample)" : "Opponent third camera (sample)") : "Waiting for picture...";
        const int sizePct = rSize != 0 ? CamOppEffectiveSize(now) : c.oppSize, alphaPct = rAlpha != 0 ? CamOppEffectiveAlpha(now) : c.oppAlpha;
        ImVec2 mn, mx;
        CamExtraBox(io.DisplaySize.x, io.DisplaySize.y, scale, CamExtraAspect(slot, 0), sizePct, c.oppPosMode, c.oppX, c.oppY, stackX, stackY, rightSide, mn, mx);
        CamDrawWindow(draw, font, mn, mx, camtex::Ready(slot) ? slot : -1, false, msg, scale, std::clamp(alphaPct, 20, 100) / 100.0f);
        bool barHit = false;
        const int a = CamHoverBar(3 + ci, draw, font, mn, mx, scale, c.oppPin, barHit);
        if (a == 1) { if (c.oppPin) { int dummy = 0; CamUnpinHere(dummy, c.oppX, c.oppY, mn, mx); c.oppPosMode = 1; c.oppPin = false; } else c.oppPin = true; SaveAllSettings(); }
        else if ((a == 2 || a == 3) && rSize == 0) { c.oppSize = std::clamp(c.oppSize + (a == 3 ? 10 : -10), 40, 300); SaveAllSettings(); }
        else if (a == 4) { c.oppPosMode = 0; SaveAllSettings(); }
        CamFreeOnClick(c.oppPin, c.oppPosMode, 1, c.oppX, c.oppY, mn, mx, barHit);
        if (!barHit && c.oppPosMode == 1 && !c.oppPin) PreviewDrag(mn, mx, c.oppX, c.oppY, 0, CamMirDrag());
        stackX = rightSide ? mx.x : mn.x; stackY = mx.y + 6.0f * scale;
    }
}

static void DrawCameraWindows(const ImGuiIO& io, ImFont* font, uint64_t now) {
    struct LiveOk { LiveOk() { ovLiveOk = true; } ~LiveOk() { ovLiveOk = false; } } liveOk;   // drag also works with the menu closed when that option is chosen
    if (io.DisplaySize.x <= 0 || io.DisplaySize.y <= 0) return;
    const bool pm0 = now < camPreviewUntil, po = now < camPreviewOppUntil, ph = now < camHiddenPreviewUntil;   // preview of my window / of the opponent's window
    const bool pmx[2] = {now < camPreviewXUntil[0], now < camPreviewXUntil[1]}, pox[2] = {now < camPreviewOppXUntil[0], now < camPreviewOppXUntil[1]};   // previews of my / the opponent's second and third camera
    const bool master = VoiceChat::camMaster.load();
    // "Show my camera even if my opponent has no mod": when it is "always" (or the offline fight has started) my window needs no match; then the preview of my window is not drawn a second time
    bool earlyLive = false;
    if (master && Ex.camShowMine && Ex.camShowNoMod && VoiceChat::camMyOn.load()) {
        if (Ex.camNoModWhen == 0) earlyLive = true;
        else if (Ex.camNoModWhen == 2) { t8e::Mods* em = t8e::GetMods(); earlyLive = em && em->gameplay->PlayersValidCached(); }
    }
    const bool pm = pm0 && !earlyLive;
    const bool poAny = po || pox[0] || pox[1], preview = pm || po || ph || pmx[0] || pmx[1] || pox[0] || pox[1];
    if (!preview && !master) return;   // cameras off: nothing to do (and nothing locked) every frame
    const int sideNow = SideFor(kSideCam);   // Auto: my real side; a chosen side (header, VOICE tab, Camera tab, the icon on the window) always wins
    const int localSlot = preview ? SideFor(kSideCam, Ex.camPrevMeP2 ? 1 : 0) : (sideNow < 0 && earlyLive ? 0 : sideNow);
    if (localSlot < 0) return;
    camMirror = localSlot == 1;   // free positions are mirrored while I am on the right
    if (!preview && !CamInMatch(now) && !earlyLive) return;
    if (!font) font = ImGui::GetFont();
    const int remote = poAny ? -1 : CamRemote(now);
    const float scale = std::clamp(io.DisplaySize.y / 1080.0f, .75f, 1.5f);
    const float tile = 42 * scale * OverlayScale();
    const int mineSlot = Ex.camSwap ? 1 - localSlot : localSlot, oppSlot = 1 - mineSlot;
    auto* draw = ImGui::GetForegroundDrawList();
    const float alphaF = std::clamp(Ex.camAlpha, 20, 100) / 100.0f;   // my window
    const float alphaOpp = (po ? std::clamp(Ex.camOppAlpha, 20, 100) : CamOppEffectiveAlpha(now)) / 100.0f;   // the opponent's window
    static bool wasPo = false; static uint64_t poStart = 0;   // the opponent preview also shows the blurry start, for its first seconds
    if (po && !wasPo) poStart = now;
    wasPo = po;
    int samplePreviewBlur = std::clamp(Ex.camOppBlur, 0, 3);
    if (po && Ex.camOppStartBlur && now - poStart < static_cast<uint64_t>(std::clamp(Ex.camOppStartSecs, 1, 30)) * 1000) samplePreviewBlur = (std::max)(samplePreviewBlur, std::clamp(Ex.camOppStartLevel, 1, 3));
    if (po) VoiceChat::camOppBlurEff = samplePreviewBlur; else VoiceChat::camOppBlurEff = (std::max)(CamOppEffectiveBlur(now), CamOppStartBlurLevel(now));

    // sizes (the picture is drawn at the sender's aspect when known)
    const auto aspectOf = [&](int slot) {
        if (camtex::Ready(slot) && camtex::Height(slot) > 0) return static_cast<float>(camtex::Width(slot)) / static_cast<float>(camtex::Height(slot));
        return slot == 0 ? (Ex.camAspect == 1 ? 4.0f / 3.0f : Ex.camAspect == 2 ? 1.0f : 16.0f / 9.0f) : 16.0f / 9.0f;
    };
    const int mySizePct = Ex.camSize, oppSizePct = po ? Ex.camOppSize : CamOppEffectiveSize(now);
    const auto boxFor = [&](int slot, int side, int mode, int xPct, int yPct, float heightScale, ImVec2& mn, ImVec2& mx) {
        CamComputeBox(io.DisplaySize.x, io.DisplaySize.y, scale, tile, aspectOf(slot), side, mode, xPct, yPct, heightScale, slot == 0 ? mySizePct : oppSizePct, mn, mx);
    };

    // ---- my camera
    const bool showMine = Ex.camShowMine && (pm || (!preview && master && (remote >= 0 || Ex.camShowNoMod)));
    const bool serving = master && VoiceChat::camShare.load() && VoiceChat::camMyOn.load() && VoiceChat::camLive.load() && now < VoiceChat::camServeUntil.load();
    ImVec2 mMn{}, mMx{};
    bool mineDrawn = false;
    if (showMine) {
        if (VoiceChat::camMyOn.load() || pm) VoiceChat::camLocalWantedUntil = now + 1500;
        camtex::Want(0, now);
        const char* msg = nullptr;
        if (!VoiceChat::camMyOn.load() && !pm) msg = "My camera is off";
        else if (!camtex::Ready(0)) {
            const int err = VoiceChat::camError.load();
            msg = err == 1 ? (VoiceChat::camOnlyVirtual.load() ? "Only a phone camera found, not used. Allow it in the Camera tab or plug in a webcam." : "No camera detected") : err == 2 ? "Camera is busy or blocked" : err == 3 ? "Camera format not supported" : "Starting camera...";
        }
        boxFor(0, mineSlot, Ex.camPosMode, Ex.camMineX, Ex.camMineY, 1.0f, mMn, mMx);
        const bool picOk = VoiceChat::camMyOn.load() || pm;
        CamDrawWindow(draw, font, mMn, mMx, picOk && camtex::Ready(0) ? 0 : -1, Ex.camMirrorView, msg, scale, alphaF);
        mineDrawn = true;
        bool barHitM = false;
        {
            const int a = CamHoverBar(0, draw, font, mMn, mMx, scale, Ex.camPinMine, barHitM);
            if (a == 1) { if (Ex.camPinMine) { CamUnpinHere(Ex.camPosMode, Ex.camMineX, Ex.camMineY, mMn, mMx); Ex.camPinMine = false; } else Ex.camPinMine = true; SaveAllSettings(); }
            else if (a == 2 || a == 3) { Ex.camSize = std::clamp(Ex.camSize + (a == 3 ? 10 : -10), 40, 300); SaveAllSettings(); }
            else if (a == 4) { Ex.camPosMode = 1; Ex.camMineX = 12; Ex.camMineY = 45; SaveAllSettings(); }
        }
        CamFreeOnClick(Ex.camPinMine, Ex.camPosMode, 7, Ex.camMineX, Ex.camMineY, mMn, mMx, barHitM);
        if (!barHitM && ((pm && Ex.camPosMode >= 6) || (Ex.camPosMode == 7 && !Ex.camPinMine))) PreviewDrag(mMn, mMx, Ex.camMineX, Ex.camMineY, 0, CamMirDrag());   // preview: free positions drag; real screen: only when unpinned
        SideHoverIcon(kSideCam, "cam_me", mMn, mMx, 1);   // menu open + mouse near: a small side icon above the window
        const float fs = 12.0f * scale;
        if (pm) CamDrawText(draw, font, fs, ImVec2(mMn.x + 5 * scale, mMx.y - fs - 4 * scale), IM_COL32(255, 255, 255, 255), "YOU");
        const int lag = VoiceChat::camLagState.load();
        if (lag > 0 && !pm) {
            const char* t = lag == 2 ? "CAM PAUSED" : "CAM REDUCED";
            const ImVec2 ts = font->CalcTextSizeA(fs, 1000, 0, t);
            draw->AddRectFilled(ImVec2(mMx.x - ts.x - 14 * scale, mMn.y + 3 * scale), ImVec2(mMx.x - 3 * scale, mMn.y + fs + 8 * scale), IM_COL32(230, 150, 20, 220), 4 * scale);
            CamDrawText(draw, font, fs, ImVec2(mMx.x - ts.x - 8 * scale, mMn.y + 5 * scale), IM_COL32(255, 255, 255, 255), t);
        }
    }
    // my own window is hidden ("Never") but cameras are on: optional placeholder box and / or LIVE badge where the window would be
    bool hiddenLiveDrawn = false;
    if (ph) {   // 10 s preview: cycles placeholder / LIVE badge / both / "nothing sent", whatever the tickboxes say
        const int phase = std::clamp(static_cast<int>((10000 - (camHiddenPreviewUntil - now)) / 2500), 0, 3);
        ImVec2 hMn{}, hMx{};
        boxFor(0, mineSlot, Ex.camPosMode, Ex.camMineX, Ex.camMineY, 1.0f, hMn, hMx);
        if (phase == 1) draw->AddRect(hMn, hMx, IM_COL32(255, 255, 255, 70), 6 * scale, 0, 1.0f * scale);   // only the spot, so you can see where the badge sits
        else CamDrawWindow(draw, font, hMn, hMx, -1, false, phase == 3 ? "Camera hidden" : "Camera hidden - your opponent can see you", scale, alphaF);
        if (phase == 1 || phase == 2) { CamDrawLive(draw, font, ImVec2(hMn.x + 5 * scale, hMn.y + 5 * scale), scale, "LIVE"); }
        hiddenLiveDrawn = true;
        const float fs = 12.0f * scale;
        CamDrawText(draw, font, fs, ImVec2(hMn.x, hMx.y + 3 * scale), IM_COL32(255, 255, 255, 230), phase == 0 ? "PREVIEW: placeholder" : phase == 1 ? "PREVIEW: LIVE badge" : phase == 2 ? "PREVIEW: both" : "PREVIEW: nothing being sent");
    } else if (!Ex.camShowMine && !preview && master && (Ex.camHiddenPlaceholder || Ex.camHiddenLive)) {
        ImVec2 hMn{}, hMx{};
        boxFor(0, mineSlot, Ex.camPosMode, Ex.camMineX, Ex.camMineY, 1.0f, hMn, hMx);
        if (Ex.camHiddenPlaceholder) CamDrawWindow(draw, font, hMn, hMx, -1, false, serving ? "Camera hidden - your opponent can see you" : "Camera hidden", scale, alphaF);
        if (Ex.camHiddenLive && serving) { CamDrawLive(draw, font, ImVec2(hMn.x + 5 * scale, hMn.y + 5 * scale), scale, "LIVE"); hiddenLiveDrawn = true; }
    }
    // LIVE badge: shown whenever my picture is really being sent (even when my own window is hidden)
    if ((serving || pm) && Ex.camLiveBadge && !hiddenLiveDrawn) {
        const float fs = 12.0f * scale;
        ImVec2 p;
        if (mineDrawn) p = ImVec2(mMn.x + 5 * scale, mMn.y + 5 * scale);
        else { const ImVec2 at = FighterVoicePosition(io, mineSlot, tile); p = ImVec2(at.x, (std::max)(2.0f, at.y - fs - 10 * scale)); }
        const float bw = fs * 3.6f;
        draw->AddRectFilled(p, ImVec2(p.x + bw, p.y + fs + 6 * scale), IM_COL32(200, 30, 30, 230), 4 * scale);
        draw->AddCircleFilled(ImVec2(p.x + 8 * scale, p.y + (fs + 6 * scale) * 0.5f), 3.0f * scale, IM_COL32(255, 255, 255, 255));
        CamDrawText(draw, font, fs, ImVec2(p.x + 15 * scale, p.y + 3 * scale), IM_COL32(255, 255, 255, 255), pm ? "LIVE*" : "LIVE");
    }

    {   // my cameras 2 and 3 stack under camera 1
        ImVec2 bMn = mMn, bMx = mMx;
        if (!mineDrawn) boxFor(0, mineSlot, Ex.camPosMode, Ex.camMineX, Ex.camMineY, 1.0f, bMn, bMx);
        CamDrawMineExtras(draw, font, now, (pm ? 1 : 0) | (pmx[0] ? 2 : 0) | (pmx[1] ? 4 : 0), pm || (!preview && master && (remote >= 0 || Ex.camShowNoMod)), scale, bMn, bMx, mineDrawn);
    }
    // ---- opponent camera
    ImVec2 oMn{}, oMx{};
    if (poAny) {
        const bool own = Ex.camOppPreviewOwn;   // my real camera as the sample, or a placeholder person
        CamSampleWant(own, now, 0, samplePreviewBlur);
        boxFor(3, oppSlot, Ex.camOppPosMode, Ex.camOppX, Ex.camOppY, 1.0f, oMn, oMx);
        if (po) {
        const bool ok = camtex::Ready(3);
        const int err = VoiceChat::camError.load();
        const char* smsg = ok ? nullptr : own ? (err == 1 ? "No camera detected" : err == 2 ? "Camera is busy or blocked" : err == 3 ? "Camera format not supported" : "Starting camera...") : "Opponent camera (sample)";
        CamDrawWindow(draw, font, oMn, oMx, ok ? 3 : -1, false, smsg, scale, alphaOpp);
        bool barHitP = false;
        {
            const int a = CamHoverBar(3, draw, font, oMn, oMx, scale, Ex.camPinOpp, barHitP);
            if (a == 1) { if (Ex.camPinOpp) { CamUnpinHere(Ex.camOppPosMode, Ex.camOppX, Ex.camOppY, oMn, oMx); Ex.camPinOpp = false; } else Ex.camPinOpp = true; SaveAllSettings(); }
            else if (a == 2 || a == 3) { Ex.camOppSize = std::clamp(Ex.camOppSize + (a == 3 ? 10 : -10), 40, 300); SaveAllSettings(); }
            else if (a == 4) { Ex.camOppPosMode = 1; Ex.camOppX = 88; Ex.camOppY = 45; SaveAllSettings(); }
        }
        CamFreeOnClick(Ex.camPinOpp, Ex.camOppPosMode, 7, Ex.camOppX, Ex.camOppY, oMn, oMx, barHitP);
        if (!barHitP && Ex.camOppPosMode >= 6) PreviewDrag(oMn, oMx, Ex.camOppX, Ex.camOppY, 0, CamMirDrag());
        const float fs = 12.0f * scale;
        CamDrawText(draw, font, fs, ImVec2(oMn.x + 5 * scale, oMx.y - fs - 4 * scale), IM_COL32(255, 255, 255, 255), "OPPONENT (sample)");
        CamDrawInfo(draw, font, oMn, scale, true, -1);
        }
        int smask = (pox[0] ? 1 : 0) | (pox[1] ? 2 : 0);   // the sample opponent cameras: the ones I asked to preview, and with the main preview the ones I use / look at
        if (po) for (int ci = 1; ci <= 2; ++ci) if (Ex.camCount > ci && Ex.camEx[ci - 1].oppShow && Ex.camWatchCount > ci) smask |= 1 << (ci - 1);
        CamDrawOppExtras(draw, font, now, scale, oMn, oMx, true, smask);
        return;
    }
    if (!CamInMatch(now)) return;   // (a preview skips this check above)
    if (remote < 0) return;   // no Pro opponent: nothing to show (the loading screen already says so)
    if (VoiceChat::camBlockedNow.load()) return;   // this opponent is on my camera block list: no window, no picture
    const bool streamHide = Ex.streamer && Ex.camStreamHide;   // streamer mode: the opponent's face never shows on stream
    const bool muteHide = VoiceChat::camMuteHide.load();   // I muted their camera from the player list
    const bool watching = VoiceChat::camWatch.load() && !streamHide && !muteHide;
    const bool theirMaster = (remote & VoiceChat::CamStatMaster) != 0, theirSharing = (remote & VoiceChat::CamStatSharing) != 0;
    const bool theirOn = (remote & VoiceChat::CamStatMyOn) != 0, theirLive = (remote & VoiceChat::CamStatLive) != 0;
    const char* msg = nullptr;
    if (muteHide) msg = "Opponent camera muted (by you)";
    else if (streamHide) msg = "Opponent camera hidden (streamer mode)";
    else if (!watching) msg = "Opponent camera hidden";
    else if (!theirMaster) msg = "Opponent camera is off";
    else if (!theirSharing) msg = "Opponent does not share";
    else if (!theirOn) msg = "Opponent turned their camera off";
    else if (!theirLive) msg = "Opponent has no camera";
    else if (!camtex::Ready(1)) msg = "Waiting for picture...";
    const bool want = watching && theirMaster && theirSharing && theirOn && theirLive;
    if (want) camtex::Want(1, now);
    // a quiet small box while there is nothing to see, so the screen stays clean
    boxFor(1, oppSlot, Ex.camOppPosMode, Ex.camOppX, Ex.camOppY, (want && camtex::Ready(1)) ? 1.0f : 0.45f, oMn, oMx);
    CamDrawWindow(draw, font, oMn, oMx, want && camtex::Ready(1) ? 1 : -1, false, msg, scale, alphaOpp);
    bool barHitO = false;
    {
        const int a = CamHoverBar(3, draw, font, oMn, oMx, scale, Ex.camPinOpp, barHitO);
        if (a == 1) { if (Ex.camPinOpp) { CamUnpinHere(Ex.camOppPosMode, Ex.camOppX, Ex.camOppY, oMn, oMx); Ex.camPinOpp = false; } else Ex.camPinOpp = true; SaveAllSettings(); }
        else if ((a == 2 || a == 3) && CamRestrictMode(now) == 0) { Ex.camOppSize = std::clamp(Ex.camOppSize + (a == 3 ? 10 : -10), 40, 300); SaveAllSettings(); }
        else if (a == 4) { Ex.camOppPosMode = 1; Ex.camOppX = 88; Ex.camOppY = 45; SaveAllSettings(); }
    }
    CamFreeOnClick(Ex.camPinOpp, Ex.camOppPosMode, 7, Ex.camOppX, Ex.camOppY, oMn, oMx, barHitO);
    if (!barHitO && Ex.camOppPosMode == 7 && !Ex.camPinOpp) PreviewDrag(oMn, oMx, Ex.camOppX, Ex.camOppY, 0, CamMirDrag());   // free position on the real game screen (menu open), only when unpinned
    SideHoverIcon(kSideCam, "cam_opp", oMn, oMx, 1);
    CamDrawInfo(draw, font, oMn, scale, false, remote);
    CamDrawOppExtras(draw, font, now, scale, oMn, oMx, watching && theirMaster && theirSharing && theirOn);   // their cameras 2 and 3, under their camera 1
}

// ------------------------------------------------------------------ camera-only presets
static std::string camPresetName, camPresetStatus; static bool camPresetDirty = true;
static bool CamKeySaved(const std::string& key) { return key.rfind("x_cam_", 0) == 0 && !SkipProfileKey(key); }
static std::vector<std::string> CamPresetFiles() {
    std::vector<std::string> files;
    std::error_code ec; const auto dir = SettingsDir();
    if (dir.empty()) return files;
    for (const auto& entry : std::filesystem::directory_iterator(dir, ec)) {
        const auto name = entry.path().filename().string();
        if (name.rfind("voice_camera_", 0) == 0 && entry.path().extension() == ".ini") files.push_back(name);
    }
    std::sort(files.begin(), files.end());
    return files;
}
static void CamExport(const std::string& rawName) {
    FlushSettings();
    std::string name; for (char c : rawName) if (std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '-') name += c;
    if (name.empty() || name.size() > 32) { camPresetStatus = "Use 1-32 letters, numbers, - or _ for the preset name."; return; }
    SaveSettings(false);
    std::ofstream out(SettingsDir() / ("voice_camera_" + name + ".ini"));
    if (!out) { camPresetStatus = "Could not write the preset file."; return; }
    out << "[T8CameraPreset]\n";
    int count = 0;
    for (const auto& key : kv::userSettings->GetKeysInSection("VoiceChat")) {
        if (!CamKeySaved(key)) continue;
        out << key << "=" << kv::userSettings->GetValue(key, "VoiceChat") << "\n"; ++count;
    }
    camPresetStatus = "Saved " + std::to_string(count) + " camera settings to voice_camera_" + name + ".ini";
    camPresetDirty = true;
}
static void CamImport(const std::string& file) {
    FlushSettings();
    if (file.rfind("voice_camera_", 0) != 0 || file.find_first_of("/\\") != std::string::npos) { camPresetStatus = "Not a camera preset file."; return; }
    std::ifstream in(SettingsDir() / file);
    if (!in) { camPresetStatus = "Could not open the preset file."; return; }
    std::string line; int count = 0; bool header = false;
    while (std::getline(in, line)) {
        while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) line.pop_back();
        if (line == "[T8CameraPreset]") { header = true; continue; }
        const auto eq = line.find('=');
        if (!header || eq == std::string::npos || eq == 0 || line[0] == ';' || line[0] == '[') continue;
        const std::string key = line.substr(0, eq), value = line.substr(eq + 1);
        if (!CamKeySaved(key) || key.size() > 64 || value.size() > 400) continue;
        setKey("VoiceChat", key, value); ++count;
    }
    if (!header) { camPresetStatus = "That file is not a camera preset."; return; }
    const bool master = VoiceChat::camMaster.load(), mine = VoiceChat::camMyOn.load(), watch = VoiceChat::camWatch.load();
    LoadSettings();
    VoiceChat::camMaster = master; VoiceChat::camMyOn = mine; VoiceChat::camWatch = watch;
    SaveAllSettings();
    camPresetStatus = "Loaded " + std::to_string(count) + " camera settings. Your camera device, hotkeys and the on / sharing switches were kept.";
}

// ---- preset manager helpers (list, delete, import, export, undo)
static const int kCamPresetMax = 30;
static std::vector<std::string> camPresetList; static uint64_t camPresetListAt = 0;
static ExtrasCfg camUndoCfg; static bool camUndoValid = false;
static std::string CamPresetClean(const std::string& raw) { std::string n; for (char c : raw) if (std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '-') n += c; return n.substr(0, 32); }
static std::string CamPresetShort(const std::string& file) { std::string n = file; if (n.rfind("voice_camera_", 0) == 0) n = n.substr(13); if (n.size() > 4 && n.substr(n.size() - 4) == ".ini") n.resize(n.size() - 4); return n; }
static const std::vector<std::string>& CamPresetListGet(uint64_t now) {
    if (camPresetDirty || now - camPresetListAt > 4000) { camPresetList = CamPresetFiles(); camPresetListAt = now; camPresetDirty = false; }
    return camPresetList;
}
static bool CamPresetExists(const std::string& name) { std::error_code ec; return !SettingsDir().empty() && std::filesystem::exists(SettingsDir() / ("voice_camera_" + name + ".ini"), ec); }
static long long CamPresetTime(const std::string& file) {
    std::error_code ec; const auto ft = std::filesystem::last_write_time(SettingsDir() / file, ec);
    if (ec) return 0;
    return std::chrono::duration_cast<std::chrono::seconds>(std::chrono::clock_cast<std::chrono::system_clock>(ft).time_since_epoch()).count();
}
static bool CamPresetFileOk(const std::filesystem::path& path) {   // a real preset: small, and starts with the preset header
    std::error_code ec; const auto size = std::filesystem::file_size(path, ec);
    if (ec || size > 65536) return false;
    std::ifstream in(path); std::string line;
    while (std::getline(in, line)) { while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) line.pop_back(); if (line.empty()) continue; return line == "[T8CameraPreset]"; }
    return false;
}
static void CamPresetDelete(const std::string& file) {
    if (file.rfind("voice_camera_", 0) != 0 || file.find_first_of("/\\") != std::string::npos) { camPresetStatus = "Not a camera preset file."; return; }
    std::error_code ec; std::filesystem::remove(SettingsDir() / file, ec);
    camPresetStatus = ec ? "Could not delete the preset file." : "Deleted the preset '" + CamPresetShort(file) + "'.";
    camPresetDirty = true;
}
static void CamPresetUndo() {
    if (!camUndoValid) return;
    const std::string dev = Ex.camDevice; const int keys[9] = {Ex.camKey, Ex.camMineKey, Ex.camOppKey, Ex.camQualDownKey, Ex.camQualUpKey, Ex.camQualPanicKey, Ex.camMarkKey, 0, 0}; const bool on = Ex.camOn, share = Ex.camShare;
    CamCopy(Ex, camUndoCfg);
    Ex.camDevice = dev; Ex.camKey = keys[0]; Ex.camMineKey = keys[1]; Ex.camOppKey = keys[2]; Ex.camQualDownKey = keys[3]; Ex.camQualUpKey = keys[4]; Ex.camQualPanicKey = keys[5]; Ex.camMarkKey = keys[6]; Ex.camOn = on; Ex.camShare = share;
    camUndoValid = false; ExtrasApplyRuntime(); SaveAllSettings();
    camPresetStatus = "Undone: your camera settings from before the last load are back.";
}
static void CamPresetLoad(const std::string& file) { camUndoCfg = Ex; camUndoValid = true; CamImport(file); }
static std::filesystem::path camPresetImportSrc; static std::string camPresetImportName, camPresetExportFile;
static void CamPresetImportDo(const std::filesystem::path& src, const std::string& name) {
    std::error_code ec; std::filesystem::copy_file(src, SettingsDir() / ("voice_camera_" + name + ".ini"), std::filesystem::copy_options::overwrite_existing, ec);
    camPresetStatus = ec ? "Could not copy the preset into the settings folder." : "Imported the preset '" + name + "'. Press Load next to it to use it.";
    camPresetDirty = true;
}
static void CamPresetPickTick() {   // results of the Import / Export file dialogs; runs every frame the Camera tab is drawn, even when the presets section is folded
    const int st = pickState.load();
    if ((st != 2 && st != 3) || (pickKind != 6 && pickKind != 7)) return;
    std::wstring chosen; { std::lock_guard lock(pickMutex); chosen = pickResult; }
    if (st == 2 && !chosen.empty()) {
        const std::filesystem::path path(chosen);
        if (pickKind == 7) {
            std::error_code ec; std::filesystem::copy_file(SettingsDir() / camPresetExportFile, path, std::filesystem::copy_options::overwrite_existing, ec);
            camPresetStatus = ec ? "Could not write the exported preset there." : "Exported the preset to " + Utf8(chosen);
        } else if (!CamPresetFileOk(path)) camPresetStatus = "That file is not a camera preset (or it is too big).";
        else {
            std::string name = CamPresetClean(CamPresetShort(Utf8(path.filename().wstring()))); if (name.empty()) name = "Imported";
            if (CamPresetExists(name)) { camPresetImportSrc = path; camPresetImportName = name; }   // asks first (pop-up in the presets section)
            else CamPresetImportDo(path, name);
        }
    }
    pickState = 0;
}

// ------------------------------------------------------------------ the Camera tab
static void CamLookSlider(const char* label, int& value, int lo, int hi, const char* fmt, const char* tip) {
    const int before = value;
    XSlider(label, value, lo, hi, fmt, tip);
    if (value != before) Ex.camPreset = kCamPresetCustom;
}
static const char* CamLevelName(int level) { return VoiceChat::kCamLevels[std::clamp(level, 0, VoiceChat::kCamLevelCount - 1)].name; }
// Quality + frame rate pick list: 5 sizes x 3 frame rates (lower / normal / higher) in one dropdown. The size is sent as the normal level number and
// the frame rate step as one extra byte that older Pro builds ignore, so mixed builds keep working.
static const char* CamQualityLabel(int level, int rank) {
    static char labels[4][160]; static int n = 0;   // a few rotating buffers: the combo asks for the shown label and each list entry in the same frame
    static const char* names[5] = {"Tiny 160x90", "Low 240x135", "Medium 320x180", "High 480x270", "Very high 640x360"};
    static const char* tags[5] = {"  (lighter)", "", "  (higher)", "  (smooth)", "  (30 fps)"};
    level = std::clamp(level, 0, 4); rank = std::clamp(rank, 0, VoiceChat::kCamRanks - 1);
    char* out = labels[n++ & 3];
    const char* tag = (level == 2 && rank == 1) ? "  (default)" : tags[rank];
snprintf(out, sizeof labels[0], "%s - %d fps, ~%d KB/s%s", names[level], VoiceChat::CamFpsOf(level, rank), VoiceChat::CamBudgetOf(level, rank), tag);
    return out;
}
static void CamQualityCombo(const char* label, int& level, int& rank, int& capKBs, bool sending, const char* tip) {
    level = std::clamp(level, 0, 4); rank = std::clamp(rank, 0, VoiceChat::kCamRanks - 1);
    if (ImGui::BeginCombo(label, CamQualityLabel(level, rank))) {
        for (int l = 0; l < 5; ++l) {
            for (int r = 0; r < VoiceChat::kCamRanks; ++r) {
                const bool sel = l == level && r == rank;
                if (ImGui::Selectable(CamQualityLabel(l, r), sel)) { level = l; rank = r; ExtrasApplyRuntime(); SaveAllSettings(); }
                if (sel) ImGui::SetItemDefaultFocus();
            }
            if (l < 4) ImGui::Separator();
        }
        ImGui::EndCombo();
    }
    Tip(tip);
    const ImVec4 warn(.95f, .65f, .2f, 1);
    if (rank >= 2 || level >= 3) {
        ImGui::Indent();
        const int fit = VoiceChat::CamFitCap(level, rank, capKBs);
        if (rank >= 2) ImGui::TextColored(warn, "Warning: %s about %d KB/s at %d fps. On Wi-Fi or a slow connection this can cause lag.", sending ? "this sends up to" : "this asks for up to", VoiceChat::CamBudgetOf(fit, rank), VoiceChat::CamFpsOf(fit, rank));
        if (fit != level) {
            static const char* sizeNames[5] = {"Tiny 160x90", "Low 240x135", "Medium 320x180", "High 480x270", "Very high 640x360"};
            ImGui::TextDisabled("%s as %s to stay under your %d KB/s limit.", sending ? "Sent" : "Asked for", sizeNames[fit], capKBs);
            ImGui::SameLine();
            char btn[64]; snprintf(btn, sizeof btn, "Raise limit to %d KB/s##raise%d", VoiceChat::CamBudgetOf(level, rank), sending ? 1 : 0);
            if (ImGui::SmallButton(btn)) { capKBs = (std::min)(1000, VoiceChat::CamBudgetOf(level, rank)); ExtrasApplyRuntime(); SaveAllSettings(); }
            Tip("Sets the limit just high enough for the choice above. Only do this on a fast, stable connection: higher limits can cause lag for you and your opponent.");
        }
        else ImGui::TextColored(warn, "Heads up: this size needs about %d KB/s. If the game feels laggy, go down a step.", VoiceChat::CamBudgetOf(level, rank));
        ImGui::Unindent();
    }
}
static void CamQualityStep(int dir) {   // hotkeys: one step down / up for this match (cleared when the match ends)
    if (!VoiceChat::camMaster.load()) { Notify("CAMERAS ARE OFF", "Turn the camera feature on first (camera key, default F3).", 3); return; }
    int cur = VoiceChat::camQualityOverride.load();
    if (cur < 0) cur = VoiceChat::camEffLevel.load();
    cur = std::clamp(cur + dir, 0, 4);
    if (cur >= std::clamp(Ex.camSendMax, 0, 4)) {
        VoiceChat::camQualityOverride = -1;
        Notify("CAMERA QUALITY NORMAL", (std::string("Back to your normal limit: ") + CamLevelName(std::clamp(Ex.camSendMax, 0, 4))).c_str(), 3);
    } else {
        VoiceChat::camQualityOverride = cur;
        Notify("CAMERA QUALITY LOWERED", (std::string("Sending at most: ") + CamLevelName(cur) + " (until the match ends)").c_str(), 3);
    }
    VoiceChat::CamLog(std::string("EVENT  quality hotkey: limit is now ") + (VoiceChat::camQualityOverride.load() < 0 ? "normal" : std::to_string(VoiceChat::camQualityOverride.load())));
}
static void CamQualityPanic() {   // one key: smallest picture, press again to go back
    if (!VoiceChat::camMaster.load()) { Notify("CAMERAS ARE OFF", "Turn the camera feature on first (camera key, default F3).", 3); return; }
    const bool on = VoiceChat::camQualityOverride.load() != 0;
    VoiceChat::camQualityOverride = on ? 0 : -1;
    Notify(on ? "CAMERA QUALITY: SMALLEST" : "CAMERA QUALITY NORMAL", on ? "Your camera is sent as small as possible. Press the key again to go back." : "Back to your normal quality limit.", 3);
    VoiceChat::CamLog(on ? "EVENT  quality panic key: smallest picture" : "EVENT  quality panic key: back to normal");
}
static void CamGroupReset(const char* id, const char* tip, const std::function<void()>& fn) {
    ImGui::PushID(id);
    if (ImGui::Button("Reset this group")) { fn(); ExtrasApplyRuntime(); SaveAllSettings(); }
    Tip(tip);
    ImGui::PopID();
}

// Camera previews on the real screen (my window / the opponent's window), shown in the Previews section.
static void CamPreviewButton(uint64_t now, uint64_t& until, bool& autoOff, const char* what, const char* idSuffix) {
    const bool on = now < until;
    char label[112];
    if (!on) snprintf(label, sizeof label, autoOff ? "%s preview (10 s)###pb%s" : "%s preview (stays on)###pb%s", what, idSuffix);
    else if (until == UINT64_MAX) snprintf(label, sizeof label, "Press again to turn off the %s preview###pb%s", what, idSuffix);
    else snprintf(label, sizeof label, "Turn off the %s preview (%d s left)###pb%s", what, static_cast<int>((until - now) / 1000) + 1, idSuffix);
    if (ImGui::Button(label)) {
        if (on) until = 0;
        else { until = autoOff ? now + 10000 : UINT64_MAX; VoiceChat::camLocalWantedUntil = now + 1500; }
    }
}
// Quality preview inside the overlay (what I send / what I receive). Only on a button press, one at a time (a new press replaces the old one), never on the game screen.
// In a match it shows a copy of the picture already being sent / received (no extra encoding, the live camera is never touched);
// between matches "send" opens the camera briefly and lets go when the timer ends; "receive" with nobody there shows a clearly labelled sample.
static void CamQualityPreview(uint64_t now) {
    static uint64_t until = 0; static int mode = 0; static bool wasInMatch = false;
    const bool master = VoiceChat::camMaster.load();
    const bool inMatch = VoiceChat::camServingNow.load() || (VoiceChat::camRemoteFrameAt.load() != 0 && now - VoiceChat::camRemoteFrameAt.load() < 3000);
    if (mode && (!master || now >= until || (inMatch && !wasInMatch))) { mode = 0; until = 0; }   // timer end, cameras off, or a match starting ends it at once
    wasInMatch = inMatch;
    ImGui::SeparatorText("Preview what is sent / received");
    XSlider("Preview time##pvsec", Ex.camPvSec, 10, 60, "%d s", "How long a preview stays open (10 s to 1 minute, default 30 s). It ends by itself, and also when cameras are turned off or a match starts.");
    if (!master) ImGui::TextColored(ImVec4(.9f, .35f, .3f, 1), "Turn cameras on first (tick the box at the top or press the camera key).");
    ImGui::BeginDisabled(!master);
    if (ImGui::Button(mode == 1 ? "Stop preview##pvs" : "Preview what I send##pvs")) { if (mode == 1) { mode = 0; until = 0; } else { mode = 1; until = now + static_cast<uint64_t>(Ex.camPvSec) * 1000; } }
    Tip("Shows my own picture at the size and frame rate I am sending. In a match it is a copy of the live picture. Outside a match my camera opens just for this and is released when the time is up.");
    ImGui::SameLine();
    if (ImGui::Button(mode == 2 ? "Stop preview##pvr" : "Preview what I receive##pvr")) { if (mode == 2) { mode = 0; until = 0; } else { mode = 2; until = now + static_cast<uint64_t>(Ex.camPvSec) * 1000; } }
    Tip("Shows the picture my opponent sends me. If nobody is sending, a drawn SAMPLE person is shown (clearly labelled) so you can see the size and effects.");
    ImGui::EndDisabled();
    if (!mode) return;
    ImGui::TextDisabled("%d s left", static_cast<int>((until - now) / 1000) + 1);
    const int level = std::clamp(inMatch ? VoiceChat::camEffLevel.load() : std::min(Ex.camSendMax, 4), 0, 4);
    int slot = 0; const char* what = "";
    if (mode == 1) {
        VoiceChat::camLocalWantedUntil = now + 1500; camtex::Want(0, now); slot = 0;
        const int fit = VoiceChat::CamFitCap(level, inMatch ? VoiceChat::camEffFpsRank.load() : Ex.camSendFps, Ex.camUpCap);
        const int rank = inMatch ? VoiceChat::camEffFpsRank.load() : Ex.camSendFps;
        ImGui::TextWrapped("What I send: %s, %d fps, about %d KB/s.", CamLevelName(inMatch ? level : fit), VoiceChat::CamFpsOf(inMatch ? level : fit, rank), VoiceChat::CamBudgetOf(inMatch ? level : fit, rank));
        what = inMatch ? "live copy" : "my camera (sample size)";
    } else if (inMatch && VoiceChat::camRemoteFrameAt.load() != 0 && now - VoiceChat::camRemoteFrameAt.load() < 3000) {
        camtex::Want(1, now); slot = 1;
        ImGui::TextWrapped("What I receive: %d fps from my opponent.", VoiceChat::camRxFps.load());
        what = "live copy";
    } else {
        CamSampleWant(false, now, 0, 0); slot = 3;
        ImGui::TextWrapped("SAMPLE picture (nobody is sending to you right now). Size: %s.", CamLevelName(std::min(Ex.camRxMax, 4)));
        what = "sample";
    }
    if (camtex::Ready(slot)) {
        const float w = (std::min)(ImGui::GetContentRegionAvail().x, 320.0f), aspect = camtex::Height(slot) > 0 ? static_cast<float>(camtex::Width(slot)) / camtex::Height(slot) : 16.0f / 9.0f;
        ImGui::Image(static_cast<ImTextureID>(camtex::Id(slot)), ImVec2(w, w / (aspect > 0.1f ? aspect : 1.78f)));
        ImGui::TextDisabled("(%s)", what);
    } else ImGui::TextDisabled("Waiting for a picture...");
}
static void CamPreviewControls(uint64_t now, const char* id, bool heading) {
    ImGui::PushID(id);
    if (heading) ImGui::SeparatorText("Preview on the real game screen");
    ImGui::TextDisabled("Your camera window (on the game screen)");
    ImGui::Indent();
    CamPreviewButton(now, camPreviewUntil, Ex.camPreviewAuto, "My camera", "mine");
    Tip("Shows MY camera window on the real game screen with your real camera (or a message if there is none). Works even when cameras are off. With 'Free position' you can drag it.\n"
        "Press it again to turn it off. With the tickbox below ticked it also turns itself off after 10 seconds; unticked, it stays on until you press the button again.\n"
        "Everything you change (size, position, shape, border, opacity, blur, layers) shows on it live, and on the Scene preview window if that is open. A camera used only for the preview is released afterwards.");
    for (int k = 0; k < 2; ++k) {
        CamPreviewButton(now, camPreviewXUntil[k], Ex.camPreviewAuto, k == 0 ? "My second camera" : "My third camera", k == 0 ? "mx0" : "mx1");
        Tip("Shows MY second / third camera window on the real game screen, under the main camera window, with all of that camera's settings (size, position, look). Works even when that camera is not switched on in 'How many cameras I use' and even when cameras are off.\nPress it again to turn it off. The 10 s tickbox below works for it too. Drag the window with the mouse (the pin icon locks it).");
    }
    if (ImGui::Checkbox("Turn off by itself after 10 s##mine", &Ex.camPreviewAuto)) {
        const uint64_t nt = Ex.camPreviewAuto ? now + 10000 : UINT64_MAX;
        if (now < camPreviewUntil) camPreviewUntil = nt;
        for (int k = 0; k < 2; ++k) if (now < camPreviewXUntil[k]) camPreviewXUntil[k] = nt;
        SaveAllSettings();
    }
    Tip("Ticked (default): my camera preview on the game screen turns itself off after 10 seconds.\nUnticked: it stays on until you press its button again (the button then says 'Press again to turn off...').\nThe same setting is shared by both preview buttons and the Scene preview section.");
    ImGui::Unindent();
    ImGui::TextDisabled("Opponent's camera window (on the game screen)");
    ImGui::Indent();
    CamPreviewButton(now, camPreviewOppUntil, Ex.camPreviewOppAuto, "Opponent camera", "opp");
    Tip("Shows the OPPONENT'S camera window on the real game screen, as a sample, with all the opponent window settings: position, size, opacity, blur, shape, border, info tag, and the 'see opponent in grey / pixelated' options. Works even when cameras are off. With 'Free position' you can drag it.\n"
        "It shows a drawn placeholder person, or your own camera if the tickbox below is ticked. Nothing is sent to anyone.\n"
        "Press it again to turn it off; with the 10 s tickbox ticked it also turns itself off after 10 seconds.");
    if (ImGui::Checkbox("Use my camera as the sample##oppown", &Ex.camOppPreviewOwn)) SaveAllSettings();
    Tip("OFF by default: the sample opponent window on the game screen shows a drawn placeholder person (no camera is opened).\nON: it shows your own camera picture instead (this opens your camera while the preview is on and releases it afterwards).\nEither way every opponent window setting applies to it.");
    for (int k = 0; k < 2; ++k) {
        CamPreviewButton(now, camPreviewOppXUntil[k], Ex.camPreviewOppAuto, k == 0 ? "Opponent second camera" : "Opponent third camera", k == 0 ? "ox0" : "ox1");
        Tip("Shows a SAMPLE of the OPPONENT'S second / third camera window on the real game screen, with all of that window's settings (size, position, opacity, blur). Nothing is sent to anyone.\nPress it again to turn it off. The 10 s tickbox below works for it too.");
    }
    if (ImGui::Checkbox("Turn off by itself after 10 s##opp", &Ex.camPreviewOppAuto)) {
        const uint64_t nt = Ex.camPreviewOppAuto ? now + 10000 : UINT64_MAX;
        if (now < camPreviewOppUntil) camPreviewOppUntil = nt;
        for (int k = 0; k < 2; ++k) if (now < camPreviewOppXUntil[k]) camPreviewOppXUntil[k] = nt;
        SaveAllSettings();
    }
    Tip("Ticked (default): the opponent camera preview on the game screen turns itself off after 10 seconds.\nUnticked: it stays on until you press its button again.\nThe same setting is shared by both preview buttons and the Scene preview section.");
    ImGui::Unindent();
    ImGui::PopID();
}

#include "CamScene.h"

static void DrawCamLogSection() {
    LwHeader("CAMERA LOG (find out what causes lag)");
    const bool clOpen = ImGui::CollapsingHeader("CAMERA LOG (find out what causes lag)", ImGuiTreeNodeFlags_DefaultOpen); LwBarDot("CAMERA LOG (find out what causes lag)");
    if (!clOpen) return;
    if (const int st = pickState.load(); (st == 2 || st == 3) && pickKind == 4) {
        std::wstring chosen; { std::lock_guard lock(pickMutex); chosen = pickResult; }
        if (st == 2 && !chosen.empty()) { Ex.camLogDir = Utf8(chosen); SaveAllSettings(); camLogStatus = "The log file is now in: " + Utf8(chosen); camLogHeaderDue = Ex.camLogOn; }
        pickState = 0;
    }
    XCheck("Write a camera log", Ex.camLogOn,
        "OFF by default. When ON, a text file is written with the connection numbers (ping, packet rates, send queue), your overlay frame times, the camera's own cost\n"
        "and every camera change (opponent turned camera off, lag guard lowered the quality, camera opened or failed...).\n"
        "Play a few matches with it on, then send the file: it shows whether lag came from the camera, the connection or the game.\n"
        "It is only a small text file (about 0.5 MB per hour), written once a second in the background, and nothing in it is sent anywhere."); LwHere(8, Ex.camLogOn);
    XCheck("Write a summary after each match", Ex.camLogSummary,
        "OFF by default. When ON (and the log is on), a short SUMMARY block is added to the log when a match ends: average and worst ping while your camera was sending and while it was not,\n"
        "the worst send queue, slow overlay frames, lag-guard reductions, lost pictures, the camera's cost, and a plain-words verdict on whether the camera looks like the cause of lag.");
    ImGui::TextDisabled("Log file: %s", Utf8(CamLogPath().wstring()).c_str());
    Tip("Where the log is written. By default next to your overlay settings (user_settings.ini). Above about 6 MB the old part is kept as voice_camera_log.old.txt.");
    const bool picking = pickState.load() == 1;
    ImGui::BeginDisabled(picking);
    if (ImGui::Button("Choose folder...##camlog")) PickAsync(4, CamLogDir().wstring());
    Tip("Pick another folder for the camera log file.");
    ImGui::EndDisabled();
    ImGui::SameLine();
    ImGui::BeginDisabled(Ex.camLogDir.empty());
    if (ImGui::Button("Use default folder##camlog")) { Ex.camLogDir.clear(); SaveAllSettings(); camLogHeaderDue = Ex.camLogOn; camLogStatus = "The log file is back in the default folder."; }
    Tip("Go back to the default location, next to the overlay settings.");
    ImGui::EndDisabled();
    ImGui::SameLine();
    if (ImGui::Button("Open folder##camlog")) { const auto d = CamLogDir().wstring(); if (!d.empty()) ShellExecuteW(nullptr, L"open", d.c_str(), nullptr, nullptr, SW_SHOWNORMAL); }
    Tip("Opens the folder that holds the log file.");
    ImGui::SameLine();
    if (ImGui::Button("Clear log##camlog")) {
        std::error_code ec; std::filesystem::remove(CamLogPath(), ec); std::filesystem::remove(CamLogDir() / "voice_camera_log.old.txt", ec);
        camLogStatus = "Log file deleted."; camLogHeaderDue = Ex.camLogOn;
    }
    Tip("Deletes the log file (and the .old one). A new header is written if logging is on.");
    ImGui::SameLine();
    if (ImGui::Button("Add marker now##camlog")) CamLogMark();
    Tip("Writes a MARK line into the log with the exact time. Press it (or the marker key below) the moment you feel lag, so the log shows what happened at that second.");
    HotkeyRow("Marker key (add a marker in game)", 11, &Ex.camMarkKey, "Press this key in game when you feel lag: a MARK line is added to the log. Unassigned by default. Backspace while assigning clears it.");
    if (!camLogStatus.empty()) ImGui::TextDisabled("%s", camLogStatus.c_str());
    CamGroupReset("rlog", "Log off, default folder, marker key cleared.", [&] { Ex.camLogOn = false; Ex.camLogSummary = false; Ex.camLogDir.clear(); Ex.camMarkKey = 0; bindingExtra = 0; camLogStatus.clear(); });
}


// ---------------------------------------------------------------- MORE CAMERAS (camera 2 and 3): settings
static void DrawExtraCamera(int k, uint64_t now) {
    CamExtraCfg& c = Ex.camEx[k]; VoiceChat::CamExtraState& X = VoiceChat::camX[k];
    const int n = k + 2;   // the camera's number
    const char* role = k == 0 ? "second" : "third"; char hdr[128]; snprintf(hdr, sizeof hdr, "%s CAMERA (my %s camera and my opponent's %s camera)##xcam%d", k == 0 ? "SECOND" : "THIRD", role, role, k);
    if (!ImGui::TreeNodeEx(hdr, ImGuiTreeNodeFlags_DefaultOpen)) return;
    ImGui::PushID(k);
    const ImVec4 green(.35f, .85f, .45f, 1), red(.9f, .35f, .3f, 1), grey(.6f, .6f, .6f, 1), orange(.95f, .65f, .2f, 1);
    {   // state line
        const int err = X.error.load();
        if (X.live.load()) ImGui::TextColored(green, "The %s camera is open: %dx%d at %d fps.", role, X.captureW.load(), X.captureH.load(), X.captureFps.load());
        else if (X.localWantedUntil.load() > now && err == 1) ImGui::TextColored(red, X.onlyVirtual.load() ? "Only a phone / virtual camera is left and it is not allowed (tick the box below)." : "No device left for the %s camera (plug in another, pick one below, or choose 'same as the main camera', then press Scan).", role);
        else if (X.localWantedUntil.load() > now && err == 2) ImGui::TextColored(red, "The %s camera is busy or blocked (is it the same device as another camera here? Choose 'same as the main camera' to copy it).", role);
        else ImGui::TextColored(grey, "The %s camera is closed. It opens only while its window or my opponent needs it.", role);
    }
    // ---- device
    {
        std::vector<VoiceChat::CamDeviceInfo> devices;
        { std::lock_guard lock(VoiceChat::camDeviceMutex); devices = VoiceChat::camDevices; }
        const std::wstring chosen = WidenUtf8(c.device);
        std::string cur = "Automatic (first device not used by a lower camera)";
        const bool isCopy = chosen == VoiceChat::kCamSameAsMain;
        if (isCopy) cur = "Same as the main camera (a copy of its picture)";
        for (size_t i = 0; i < devices.size(); ++i) if (!chosen.empty() && devices[i].link == chosen) cur = CamLabelOf(devices[i], static_cast<int>(i), Ex.camHideNameUi);
        if (!chosen.empty() && !isCopy && cur.rfind("Automatic", 0) == 0) cur = "Saved device (not found right now)";
        if (ImGui::BeginCombo("Camera##xdev", cur.c_str())) {
            if (ImGui::Selectable("Same as the main camera (a copy of its picture)", isCopy)) { c.device = Utf8(VoiceChat::kCamSameAsMain); { std::lock_guard lock(VoiceChat::camDeviceMutex); X.deviceChoice = VoiceChat::kCamSameAsMain; } ++X.deviceRequest; SaveAllSettings(); }
            if (ImGui::Selectable("Automatic (first device not used by a lower camera)", chosen.empty())) { c.device.clear(); { std::lock_guard lock(VoiceChat::camDeviceMutex); X.deviceChoice.clear(); } ++X.deviceRequest; SaveAllSettings(); }
            for (size_t i = 0; i < devices.size(); ++i) {
                ImGui::PushID(static_cast<int>(i));
                if (ImGui::Selectable(CamLabelOf(devices[i], static_cast<int>(i), Ex.camHideNameUi).c_str(), devices[i].link == chosen)) { c.device = Utf8(devices[i].link); { std::lock_guard lock(VoiceChat::camDeviceMutex); X.deviceChoice = devices[i].link; } ++X.deviceRequest; SaveAllSettings(); }
                ImGui::PopID();
            }
            ImGui::EndCombo();
        }
        Tip("Which device this camera uses. Automatic (default) takes the first device the lower cameras are not using, so a phone camera works out of the box.\nSame as the main camera: a copy of the main camera's picture, with this camera's own look and quality. Use it when you have only one device and still want two or three feeds. No second device is opened.\nTwo cameras cannot open the same device, so to use one device twice pick 'Same as the main camera'.");
        ImGui::SameLine(); if (ImGui::Button("Scan##xscan")) VoiceChat::camScanRequest = true;
        Tip("Looks for cameras again (after plugging one in).");
        const bool same = !c.device.empty() && !isCopy && (c.device == Ex.camDevice || (k == 1 && c.device == Ex.camEx[0].device));
        if (same) ImGui::TextColored(orange, "This is the same device as a lower camera. Pick another one, or choose 'Same as the main camera' to copy it.");
        if (XCheck("Allow phone and virtual devices (Automatic)", c.allowPhone, "ON by default: a phone camera (Phone Link, DroidCam, Iriun...) or a virtual camera (OBS...) can be used by Automatic.\nTurn it OFF if your game audio glitches when a phone camera connects.")) ++X.deviceRequest;
    }
    static const char* resNames[] = {"360p (lowest CPU, default)", "480p", "720p", "1080p", "4K (very heavy)"};
    XCombo("Capture resolution", c.capRes, resNames, 5, "How sharply this camera is read. Higher = more CPU and possibly lag. 360p is plenty for an extra camera.");
    XSlider("Capture frame rate", c.capFps, 5, 60, "%d fps", "Pictures per second read from this camera (default 15). Lower = less CPU.");
    XCheck("Send this camera to my opponent", c.share, "ON by default. OFF: this camera is only for my own screen. Cameras are sent only to a Pro opponent who is watching, and only while the main camera switch is on.");
    XCheck("Show this camera's window on my screen", c.show, "ON by default. OFF hides the window (the camera can still be sent).");
    {
        int level = c.sendMax, rank = c.sendFps;
        CamQualityCombo("Quality I send##xsend", level, rank, Ex.camUpCap, true, "The biggest picture size and frame rate I send for THIS camera. The smart safety below and the lag guard can still lower it. Default Medium.");
        c.sendMax = level; c.sendFps = rank;
    }
    if (ImGui::TreeNodeEx("Look and effects of this camera##xlook", ImGuiTreeNodeFlags_None)) {
        static const char* aspects[] = {"16:9 (default)", "4:3", "Square"};
        XCombo("Shape of the picture", c.aspect, aspects, 3, "Cropping of this camera's picture (centre crop).");
        XCheck("Mirror my own view", c.mirrorView, "ON by default: my window shows me like a mirror. Only changes my screen.");
        XCheck("Mirror the picture I send", c.mirrorSent, "OFF by default. ON flips the picture my opponent sees.");
        XSlider("Brightness", c.bright, -50, 50, "%d", "0 = unchanged.");
        XSlider("Contrast", c.contrast, 50, 150, "%d%%", "100 = unchanged.");
        XSlider("Colour", c.sat, 0, 200, "%d%%", "100 = unchanged, 0 = black and white.");
        XSlider("Tint strength", c.tint, 0, 100, "%d%%", "0 = no tint.");
        XColor("Tint colour", c.tintCol, "The colour of the tint.");
        XSlider("Dark corners", c.vig, 0, 100, "%d%%", "0 = off.");
        XSlider("Poster levels", c.poster, 0, 8, "%d", "0 = off. Fewer levels = flatter colours.");
        XSlider("Pixelate", c.pixel, 0, 8, "%d", "0 = off.");
        XSlider("Blur (the picture itself)", c.blur, 0, 3, "%d", "0 = off. Blurs the picture my opponent sees and my own.");
        XSlider("Blur of my window (my screen only)", c.winBlur, 0, 3, "%d", "0 = off. Only how my window looks to me.");
        ImGui::TreePop();
    }
    if (ImGui::TreeNodeEx("My window for this camera##xwin", ImGuiTreeNodeFlags_None)) {
        XSlider("Size", c.size, 40, 300, "%d%%", "Size of this window on my screen. Default 70%.");
        XSlider("Opacity", c.alpha, 20, 100, "%d%%", "100 = solid.");
        static const char* pos[] = {"Under the previous camera (default)", "Free position"};
        XCombo("Position", c.posMode, pos, 2, "Under the previous camera: camera 2 sits under camera 1, camera 3 under camera 2.\nFree position: place it anywhere (drag it with the toolbar's Pin button, or use the sliders).");
        if (c.posMode == 1) { XSlider("Left-right", c.x, 0, 100, "%d%%", "Horizontal centre."); XSlider("Up-down", c.y, 0, 95, "%d%%", "Top edge."); }
        XCheck("Pin (lock in place)", c.pin, "OFF by default: the window can be dragged while the menu is open. Tick it (or use the Pin button on the window's toolbar) to lock it.");
        ImGui::TreePop();
    }
    if (ImGui::TreeNodeEx("My opponent's matching camera on my screen##xopp", ImGuiTreeNodeFlags_None)) {
        const int mask = VoiceChat::camRemoteExtra.load();
        if ((mask >> k) & 1) ImGui::TextColored(green, "My opponent is sending their camera %d.", n); else ImGui::TextColored(grey, "My opponent is not sending a camera %d right now.", n);
        XCheck("Show my opponent's camera on my screen", c.oppShow, "ON by default. OFF: it is not requested at all (saves download).");
        const int rmode = CamRestrictMode(now);
        if (rmode == 0) XSlider("Size", c.oppSize, 40, 300, "%d%%", "Size of their camera window on my screen. Default 70%."); else ImGui::TextDisabled("Size follows the limit my opponent set for their camera window.");
        if (CamRestrictAlphaMode(now) == 0) XSlider("Opacity", c.oppAlpha, 20, 100, "%d%%", "100 = solid."); else ImGui::TextDisabled("Opacity follows the limit my opponent set.");
        if (CamRestrictBlurMode(now) == 0) XSlider("Blur (my screen only)", c.oppBlur, 0, 3, "%d", "0 = off."); else ImGui::TextDisabled("Blur follows the limit my opponent set.");
        static const char* pos[] = {"Under their previous camera (default)", "Free position"};
        XCombo("Position##opp", c.oppPosMode, pos, 2, "Under their previous camera: their camera 2 sits under their camera 1, their camera 3 under camera 2.");
        if (c.oppPosMode == 1) { XSlider("Left-right##opp", c.oppX, 0, 100, "%d%%", "Horizontal centre."); XSlider("Up-down##opp", c.oppY, 0, 95, "%d%%", "Top edge."); }
        XCheck("Pin (lock in place)##opp", c.oppPin, "OFF by default (draggable while the menu is open). Tick to lock it.");
        {
            int level = c.rxMax, rank = c.askFps;
            CamQualityCombo("Quality I ask for##xask", level, rank, Ex.camRxCap, false, "The biggest picture I ask my opponent to send for their camera. The smart safety below can lower it. Default Medium.");
            c.rxMax = level; c.askFps = rank;
        }
        ImGui::TreePop();
    }
    if (ImGui::Button("Reset camera settings##xreset")) { c = CamExtraCfg{}; { std::lock_guard lock(VoiceChat::camDeviceMutex); X.deviceChoice.clear(); } ++X.deviceRequest; ExtrasApplyRuntime(); SaveAllSettings(); }
    Tip("Puts every option of this camera back to its default (Automatic device, phone allowed, 360p, stacked under the previous camera, draggable).");
    ImGui::PopID(); ImGui::TreePop();
}
static void DrawMoreCamerasSection(uint64_t now) {
    if (!ImGui::CollapsingHeader("SECOND AND THIRD CAMERA (extra cameras)")) return;
    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
    ImGui::TextWrapped("Use up to 3 cameras: the main camera plus a second and third camera. Each can use its own device (webcam, phone...) or be a copy of the main camera. The main camera is set up in the sections below. Extra cameras are sent only to a Pro opponent who is watching them, "
        "and the safety settings here and in SHARING AND SAFETY apply to all cameras. The lag guard and Auto quality lower the second and third camera first.");
    ImGui::PopStyleColor();
    {
        static const char* counts[] = {"Main camera only (default)", "Main + second camera", "Main + second + third camera"};
        int cc = std::clamp(Ex.camCount, 1, 3) - 1;
        XCombo("How many cameras I use", cc, counts, 3, "Main camera only = as before. The other choices open the settings for the second (and third) camera below and show their windows under the main camera.\nEach extra camera uses its own device, or a copy of the main camera.");
        if (cc + 1 != Ex.camCount) { Ex.camCount = cc + 1; ExtrasApplyRuntime(); SaveAllSettings(); }
    }
    {   // how many of the cameras each side shows (instant, also in a match)
        static const char* sc[] = {"Only my main camera", "Main + second camera", "All the cameras I use (default)"};
        static const char* wc[] = {"Only their main camera", "Main + second camera", "All the cameras they show (default)"};
        int a = std::clamp(Ex.camSendCount, 1, 3) - 1, b = std::clamp(Ex.camWatchCount, 1, 3) - 1;
        XCombo("How many of my cameras my opponent sees", a, sc, 3, "Default: all the cameras you use (up to 3). Choose fewer to show your opponent only your main camera, or main + second. It never shows more than 'How many cameras I use'.\nChanging it in a match works at once, and your opponent gets a small message.");
        XCombo("How many of my opponent's cameras I look at", b, wc, 3, "Default: all the cameras they show (up to 3). Choose fewer to look at only their main camera, or main + second; the other pictures are then not even downloaded. Works at once, also in a match. Your opponent sees on their loading screen how many you look at.");
        if (a + 1 != Ex.camSendCount || b + 1 != Ex.camWatchCount) { Ex.camSendCount = a + 1; Ex.camWatchCount = b + 1; ExtrasApplyRuntime(); SaveAllSettings(); }
    }
    static const char* styles[] = {"Off (no limit)", "Gentle", "Safe (default)", "Strict"};
    static const char* styleTip =
        "Smart safety (with Auto quality) for when 2 or 3 cameras flow at the same time. The more cameras, the smaller each picture, so the game, voice and chat stay smooth.\n"
        "Off: no extra limit (the lag guard still works).\n"
        "Gentle: a small step down, only with 3 cameras camera 1 stays at full quality.\n"
        "Safe (default): camera 1 one step lower, extra cameras Low or Medium, extras never above the normal frame rate.\n"
        "Strict: everything small (best for Wi-Fi or a slow connection).\n"
        "It only applies while 2 or more cameras are really being sent / watched, and it never raises anything you chose.";
    XCombo("When I send 2 or 3 cameras", Ex.camMultiSend, styles, 4, styleTip);
    XCombo("When my opponent shows 2 or 3 cameras", Ex.camMultiRecv, styles, 4,
        "Smart safety for what I ask for when my opponent sends more than one camera: I ask for smaller pictures from each of their cameras.\nOff / Gentle / Safe (default) / Strict, as above. It only applies while they really send 2 or 3 cameras.");
    ImGui::TextDisabled("Right now: sending %d camera(s), watching %d.", VoiceChat::camMultiNowSend.load(), VoiceChat::camMultiNowRecv.load());
    Tip("Counts the camera pictures that are really flowing at this moment.");
    for (int k = 0; k < 2; ++k) if (Ex.camCount > k + 1) DrawExtraCamera(k, now);
    if (Ex.camCount == 1) ImGui::TextDisabled("Choose 'Main + second camera' above to see the settings for the second and third camera.");
}

static void DrawCameraTab() {
    DrawTabPresets(3);
    const uint64_t now = GetTickCount64();
    static const ExtrasCfg def{};
    ImGui::TextWrapped("Live camera for 1v1 fights. EVERYTHING here is a PRO-BUILD FEATURE: your opponent only sees your camera (and you theirs) if they also run this Pro build with cameras on. "
        "The original voice mod and players without a mod are never affected, and nothing is ever sent to them. Cameras are OFF by default; lobbies never carry video.");
    Tip("Camera pictures travel on their own separate channel with tiny, capped bandwidth, and are sent only while your opponent is actually watching.\n"
        "If the connection struggles, the camera is lowered or paused first, so voice, chat and gameplay stay protected.");
    ImGui::Spacing();

    DrawCamLogSection();

    // ---- state line
    {
        const bool master = VoiceChat::camMaster.load();
        const int remote = CamRemote(now);
        const ImVec4 green(.35f, .85f, .45f, 1), grey(.6f, .6f, .6f, 1), red(.9f, .35f, .3f, 1), orange(.95f, .65f, .2f, 1);
        const CamPick pick = CamPickNow(Ex.camHideNameUi);
        if (!master) ImGui::TextColored(red, "Cameras are OFF (all cameras, yours and your opponent's). Tick the box below or press the camera key to turn them on.");
        else if (!pick.any) ImGui::TextColored(red, "Cameras on - no camera detected.");
        else if (pick.onlyVirtual) ImGui::TextColored(orange, "Cameras on - only a phone camera found, not used. Allow it below or plug in a webcam.");
        else if (VoiceChat::camError.load() == 2 && VoiceChat::camLocalWantedUntil.load() > now) ImGui::TextColored(red, "Cameras on - the camera is busy or blocked (is another app using it?).");
        else if (VoiceChat::camLagState.load() > 0) ImGui::TextColored(orange, VoiceChat::camLagState.load() == 2 ? "Cameras on - sending paused to protect the connection." : "Cameras on - quality lowered to protect the connection.");
        else if (!VoiceChat::camMyOn.load()) ImGui::TextColored(orange, "Cameras on - my camera is switched off.");
        else if (VoiceChat::camLive.load()) ImGui::TextColored(green, "Cameras on - connected to %s.", pick.label.c_str());
        else ImGui::TextColored(green, "Cameras on - will use %s (it opens when a match needs it).", pick.label.c_str());
        if (master && remote >= 0) ImGui::TextDisabled("Opponent (Pro build): camera %s%s.", (remote & 1) ? "on" : "off", (remote & 1) && !(remote & 8) ? ", not sharing" : "");
        else if (master) ImGui::TextDisabled("Opponent: no Pro camera detected (yet).");
    }
    ImGui::Spacing();

    if (ImGui::CollapsingHeader("MASTER SWITCH AND HOTKEYS", ImGuiTreeNodeFlags_DefaultOpen)) {
        bool master = VoiceChat::camMaster.load();
        if (ImGui::Checkbox("Cameras on (everything: mine and my opponent's)", &master)) SetCamMaster(master);
        Tip("The master switch, same as the camera key (F3 by default).\nOFF (default): the whole camera mod is off - no camera is opened, nothing is sent, nothing is shown. Pro opponents see that your camera feature is off.\n"
            "ON: your camera is used and your opponent's camera can be shown (if both sides are on).\nThis is the live switch; use the next option to choose the state at game start.");
        XCheck("Turn cameras on when the game starts", Ex.camOn, "Off by default: you must press the camera key (or tick the box above) each time you start the game.\nTurn this on only if you want the camera feature active from the start.");
        CamNoModCheck("master");
        HotkeyRow("All cameras on / off (panic key)", 7, &Ex.camKey,
            "PANIC KEY and master key in one. Default F3. One press turns EVERYTHING off at once: your camera stops being sent, both camera windows disappear, the camera is released and Pro opponents are told. Press again to turn it back on.\n"
            "Changing this key changes the master camera key too (they are the same key). Backspace while assigning clears it.");
        HotkeyRow("My camera on / off", 8, &Ex.camMineKey, "Turns only YOUR camera on or off (the opponent's camera can still be shown). Unassigned by default. Backspace while assigning clears it.");
        HotkeyRow("Hide / show opponent's camera", 9, &Ex.camOppKey, "Hides or shows your opponent's camera for you. While hidden, no picture is requested from them. Unassigned by default. Backspace while assigning clears it.");
        CamGroupReset("rmaster", "Cameras off at start, F3 as the all-cameras key, other camera keys cleared.", [&] { Ex.camOn = def.camOn; Ex.camKey = def.camKey; Ex.camMineKey = 0; Ex.camOppKey = 0; bindingExtra = 0; });
    }

    CamPresetPickTick();
    camTabFrame = ImGui::GetFrameCount();   // the Camera tab is on screen (the scene preview window may stay open even if the sections below are folded)
    DrawMoreCamerasSection(now);
    if (ImGui::CollapsingHeader("CAMERA PREVIEWS AND CAMERA SETTINGS")) {
        DrawCamScenePanel(now);
        if (ImGui::TreeNodeEx("Windows (size, position, shape, border)##subwin", ImGuiTreeNodeFlags_DefaultOpen)) {
        static const char* shapes[] = {"Square", "Rounded (default)", "Circle"};
        XCombo("Window shape", Ex.camShape, shapes, 3, "Square corners, rounded corners or a circle.");
        if (Ex.camShape == 1) XSlider("Corner roundness", Ex.camRadius, 0, 60, "%d", "How round the corners are. Default 14.");
        static const char* borders[] = {"None", "Thin (default)", "Thick"};
        XCombo("Border", Ex.camBorder, borders, 3, "Border around the camera windows.");
        {
            float c[3] = {Ex.camBorderCol[0] / 255.0f, Ex.camBorderCol[1] / 255.0f, Ex.camBorderCol[2] / 255.0f};
            if (ImGui::ColorEdit3("Border colour", c, ImGuiColorEditFlags_NoInputs)) { for (int i = 0; i < 3; ++i) Ex.camBorderCol[i] = std::clamp(static_cast<int>(c[i] * 255.0f + 0.5f), 0, 255); }
            if (ImGui::IsItemDeactivatedAfterEdit()) SaveAllSettings();
            Tip("Pick the border colour from the colour panel. Default white.");
        }
        XSlider("My window size", Ex.camSize, 40, 300, "%d%%", "Size of MY camera window on my screen. Default 100% (about 200 px wide at 1080p).\nThis is also the size your opponent sees your window at when you lock or limit their resizing (see SHARING AND SAFETY).");
        ImGui::SameLine();
        if (ImGui::SmallButton("Reset##mysize")) { Ex.camSize = def.camSize; ExtrasApplyRuntime(); SaveAllSettings(); }
        Tip("Back to 100%.");
        {
            const int rmode = CamRestrictMode(now);
            if (rmode == 0) {
                XSlider("Opponent window size", Ex.camOppSize, 40, 300, "%d%%", "Size of my OPPONENT's camera window on my screen. Default 100%. Separate from my own window's size.");
                ImGui::SameLine();
                if (ImGui::SmallButton("Reset##oppsize")) { Ex.camOppSize = def.camOppSize; ExtrasApplyRuntime(); SaveAllSettings(); }
                Tip("Back to 100%.");
            } else if (rmode == 1) {
                int v = std::clamp(VoiceChat::camRemoteSize.load(), 40, 300);
                ImGui::BeginDisabled(); ImGui::SliderInt("Opponent window size", &v, 40, 300, "%d%%"); ImGui::EndDisabled();
                Tip("Your opponent (Pro build) asked that their camera window is not resized. It stays at their chosen size; you can still move it.");
                ImGui::TextDisabled("Locked by your opponent for this match. You can still move their window.");
            } else {
                const int limit = std::clamp(VoiceChat::camRemoteLimit.load(), 20, 300), lo = (std::min)(40, limit);
                if (camOppSizeLive < 0) camOppSizeLive = (std::min)(std::clamp(VoiceChat::camRemoteSize.load(), 40, 300), limit);
                int v = std::clamp(camOppSizeLive, lo, limit);
                if (ImGui::SliderInt("Opponent window size", &v, lo, limit, "%d%%")) camOppSizeLive = v;
                Tip("Your opponent (Pro build) allows you to resize their camera window only up to the limit shown. This size is for this match only.");
                ImGui::TextDisabled("Limited by your opponent: up to %d%% for this match.", limit);
            }
        }
        XSlider("My window opacity", Ex.camAlpha, 20, 100, "%d%%", "How solid MY camera window is on my screen. Default 100%.\nThis is also the opacity your opponent sees your window at when you lock or limit their opacity (see SHARING AND SAFETY).");
        ImGui::SameLine();
        if (ImGui::SmallButton("Reset##myalpha")) { Ex.camAlpha = def.camAlpha; ExtrasApplyRuntime(); SaveAllSettings(); }
        Tip("Back to 100%.");
        {
            const int amode = CamRestrictAlphaMode(now);
            if (amode == 0) {
                XSlider("Opponent window opacity", Ex.camOppAlpha, 20, 100, "%d%%", "How solid my OPPONENT's camera window is on my screen. Default 100%. Separate from my own window's opacity.");
                ImGui::SameLine();
                if (ImGui::SmallButton("Reset##oppalpha")) { Ex.camOppAlpha = def.camOppAlpha; ExtrasApplyRuntime(); SaveAllSettings(); }
                Tip("Back to 100%.");
            } else if (amode == 1) {
                int v = std::clamp(VoiceChat::camRemoteAlpha.load(), 20, 100);
                ImGui::BeginDisabled(); ImGui::SliderInt("Opponent window opacity", &v, 20, 100, "%d%%"); ImGui::EndDisabled();
                Tip("Your opponent (Pro build) asked that the opacity of their camera window is not changed. It stays at their chosen opacity.");
                ImGui::TextDisabled("Locked by your opponent for this match.");
            } else {
                const int lo = std::clamp(VoiceChat::camRemoteAlphaMin.load(), 20, 100), hi = std::clamp(VoiceChat::camRemoteAlphaMax.load(), lo, 100);
                if (camOppAlphaLive < 0) camOppAlphaLive = std::clamp(VoiceChat::camRemoteAlpha.load(), lo, hi);
                int v = std::clamp(camOppAlphaLive, lo, hi);
                if (ImGui::SliderInt("Opponent window opacity", &v, lo, hi, "%d%%")) camOppAlphaLive = v;
                Tip("Your opponent (Pro build) lets you change the opacity of their camera window only inside the range shown. This value is for this match only.");
                ImGui::TextDisabled("Limited by your opponent: %d%% to %d%% for this match.", lo, hi);
            }
        }
        {
            static const char* blurNames[] = {"Off", "Light", "Medium", "Heavy"};
            XCombo("My window blur", Ex.camMineBlur, blurNames, 4, "Blurs MY camera window on my screen (a soft, privacy-friendly look). Default Off. Only changes how the window is drawn for me; it costs almost nothing.\nFor a blur that your opponent really receives, use 'Blur' in Look and effects.\nIt is also the blur level your opponent sees on my window when I lock or limit blur (see SHARING AND SAFETY).");
            ImGui::SameLine();
            if (ImGui::SmallButton("Reset##myblur")) { Ex.camMineBlur = def.camMineBlur; ExtrasApplyRuntime(); SaveAllSettings(); }
            Tip("Back to Off.");
            const int bmode = CamRestrictBlurMode(now);
            if (bmode == 0) {
                XCombo("Opponent window blur", Ex.camOppBlur, blurNames, 4, "Blurs my OPPONENT's camera window on my screen. Default Off. Only changes how it is drawn for me.");
                ImGui::SameLine();
                if (ImGui::SmallButton("Reset##oppblur")) { Ex.camOppBlur = def.camOppBlur; ExtrasApplyRuntime(); SaveAllSettings(); }
                Tip("Back to Off.");
            } else if (bmode == 1) {
                ImGui::BeginDisabled(); int v = std::clamp(VoiceChat::camRemoteWinBlur.load(), 0, 3); ImGui::Combo("Opponent window blur", &v, blurNames, 4); ImGui::EndDisabled();
                Tip("Your opponent (Pro build) asked that the blur of their camera window is not changed. It stays at their chosen level.");
                ImGui::TextDisabled("Locked by your opponent for this match.");
            } else {
                const int lo = std::clamp(VoiceChat::camRemoteWinBlurMin.load(), 0, 3), hi = std::clamp(VoiceChat::camRemoteWinBlurMax.load(), lo, 3);
                if (camOppBlurLive < 0) camOppBlurLive = std::clamp(VoiceChat::camRemoteWinBlur.load(), lo, hi);
                int v = std::clamp(camOppBlurLive, lo, hi);
                if (ImGui::BeginCombo("Opponent window blur", blurNames[v])) { for (int i = lo; i <= hi; ++i) if (ImGui::Selectable(blurNames[i], i == v)) camOppBlurLive = i; ImGui::EndCombo(); }
                Tip("Your opponent (Pro build) lets you change the blur of their camera window only inside the range shown. This level is for this match only.");
                ImGui::TextDisabled("Limited by your opponent: %s to %s for this match.", blurNames[lo], blurNames[hi]);
            }
        }
        ImGui::SeparatorText("Layers (what is in front of what)");
        {
            static const char* layerNames[] = {"Camera in front", "Camera behind"};
            XCombo("Camera and voice tiles", Ex.camLayerTiles, layerNames, 2, "Default: camera BEHIND the voice tiles (the little speaking icons by the life bars), so the tiles are never hidden. Choose 'in front' to let the camera cover them.");
            XCombo("Camera and loading-screen prompts", Ex.camLayerPrompts, layerNames, 2, "The prompts are the icon panels on the 'opponent found' and loading screens (voice, chat and camera status). Default: camera BEHIND them, so they are never hidden. Choose 'in front' to let the camera cover them.");
            XCombo("Camera and pop-ups", Ex.camLayerPopups, layerNames, 2, "The pop-ups are the corner messages (for example 'opponent turned their camera off', friend and lag messages). Default: camera BEHIND them, so you never miss one. Choose 'in front' to let the camera cover them.");
            if (ImGui::SmallButton("Reset##layers")) { Ex.camLayerTiles = def.camLayerTiles; Ex.camLayerPrompts = def.camLayerPrompts; Ex.camLayerPopups = def.camLayerPopups; SaveAllSettings(); }
            Tip("Behind the tiles, behind the prompts and behind the pop-ups.");
        }
        XCheck("Swap sides (my camera on the other side)", Ex.camSwap, "Normally your camera is on your own side (Player 1 left, Player 2 right, found automatically at the loading screen). Tick this to put it on the other side.");
        static const char* posNames[] = {"Life bar adjacent (above the tile)", "Below the life bar (below the tile) - default", "Bottom corner", "Middle of the side", "Bottom middle (a bit to my side)", "Top middle (a bit to my side)", "Free position (drag in the previews)", "Free position (drag on the real game screen)"};
        static const char* posTip =
            "Where the window sits. 'My side' = the side of the screen of that player (Player 1 left, Player 2 right).\n"
            "Life bar adjacent: directly above that player's voice tile.   Below the life bar: directly under the tile (default).\n"
            "Bottom corner: the bottom corner on that player's side.   Middle of the side: halfway up the screen edge on that side.\n"
            "Bottom middle / Top middle: near the centre of the screen, shifted a little toward that player's side.\n"
            "Free position (drag in the previews): place it anywhere with the sliders, or drag it with the left mouse button inside the scene preview window or on the on-screen preview.\n"
            "Free position (drag on the real game screen): the same place, but you can ALSO drag the real window during a fight: open the menu in a match and drag the camera window with the left mouse button. It cannot be dragged while the menu is closed, because then your clicks belong to the game.";
        XCombo("My camera position", Ex.camPosMode, posNames, 8, posTip);
        if (Ex.camPosMode >= 6) {
            XSlider("My window: left-right", Ex.camMineX, 0, 100, "%d%%", "Horizontal centre of my window.");
            XSlider("My window: up-down", Ex.camMineY, 0, 95, "%d%%", "Top edge of my window.");
        }
        XCombo("Opponent camera position", Ex.camOppPosMode, posNames, 8, posTip);
        if (Ex.camOppPosMode >= 6) {
            XSlider("Opponent window: left-right", Ex.camOppX, 0, 100, "%d%%", "Horizontal centre of the opponent's window.");
            XSlider("Opponent window: up-down", Ex.camOppY, 0, 95, "%d%%", "Top edge of the opponent's window.");
        }
        {   // when the mouse works on camera windows and overlay boxes
            static const char* om[] = {"Only while the F1 menu is open (default)", "Also while the menu is closed"};
            XCombo("Mouse on camera windows and overlay boxes", Ex.ovMouseMode, om, 2, "Default: you can drag, stretch and use the toolbar of camera windows and overlay boxes (scoreboard, timer...) only while the F1 menu is open.\nAlso while the menu is closed: it works in normal play too, but only while the game is in front and the pointer is over that window or box. While the pointer is over one, the game does not get the mouse (the same way the browser windows do it); everywhere else the game keeps it.\nNot tested online yet: leave it on the default if you notice any mouse problem. Browser windows are not affected by this setting.");
        }
        XCheck("Toolbar on camera windows (menu open)", Ex.camHoverBar, "Default ON. With the menu open, point at a camera window (on the game screen or in a preview) and a tiny '...' icon shows in its top-right corner.\nClick it for Pin, - , + and Reset. It disappears as soon as the pointer leaves the window.");
        XCheck("Pin my window (lock it in place)", Ex.camPinMine, "Default OFF: the window can be dragged on the game screen while the menu is open (the first drag turns its spot into a free position).\nTick it (or use the Pin button on the window's toolbar) to lock it in place.");
        XCheck("Pin the opponent window (lock it in place)", Ex.camPinOpp, "Default OFF (draggable). Tick to lock the opponent's window in place.");
        ImGui::TextDisabled("The preview buttons for these windows are in 'Previews' above.");
        CamGroupReset("rwin", "Rounded, thin white border, 100% size and opacity (mine and the opponent's), layers: behind tiles, prompts and pop-ups, both below the life bar (below the tiles).", [&] {
            Ex.camPreviewAuto = def.camPreviewAuto; Ex.camPreviewOppAuto = def.camPreviewOppAuto; Ex.camOppPreviewOwn = def.camOppPreviewOwn; Ex.camShape = def.camShape; Ex.camRadius = def.camRadius; Ex.camBorder = def.camBorder;
            for (int i = 0; i < 3; ++i) Ex.camBorderCol[i] = def.camBorderCol[i];
            Ex.camSize = def.camSize; Ex.camOppSize = def.camOppSize; Ex.camMineBlur = def.camMineBlur; Ex.camOppBlur = def.camOppBlur; Ex.camAlpha = def.camAlpha; Ex.camOppAlpha = def.camOppAlpha; Ex.camLayerTiles = def.camLayerTiles; Ex.camLayerPrompts = def.camLayerPrompts; Ex.camLayerPopups = def.camLayerPopups; Ex.camSwap = def.camSwap; Ex.camPosMode = def.camPosMode; Ex.camOppPosMode = def.camOppPosMode;
            Ex.camMineX = def.camMineX; Ex.camMineY = def.camMineY; Ex.camOppX = def.camOppX; Ex.camOppY = def.camOppY; });
            ImGui::TreePop();
        }
        if (ImGui::TreeNodeEx("Look and effects (what you and your opponent see of you)##sublook", ImGuiTreeNodeFlags_DefaultOpen)) {
        {
            int p = std::clamp(Ex.camPreset, 0, kCamPresetCount - 1);
            if (ImGui::BeginCombo("Look preset", kCamPresetNames[p])) {
                for (int i = 0; i < kCamPresetCount; ++i) if (ImGui::Selectable(kCamPresetNames[i], i == p)) { if (i != kCamPresetCustom) CamApplyPreset(i); else Ex.camPreset = i; ExtrasApplyRuntime(); SaveAllSettings(); }
                ImGui::EndCombo();
            }
            Tip("One-click looks. Choosing one sets the sliders below; moving a slider switches this to Custom. The effect is applied to the picture before it is sent, so your opponent sees it too.");
        }
        CamLookSlider("Brightness", Ex.camBright, -50, 50, "%d", "Default 0.");
        CamLookSlider("Contrast", Ex.camContrast, 50, 150, "%d%%", "Default 100%.");
        CamLookSlider("Saturation (0 = black and white)", Ex.camSat, 0, 200, "%d%%", "Default 100%. 0 = black and white.");
        CamLookSlider("Colour tint strength", Ex.camTint, 0, 100, "%d", "Default 0 (off). Washes the picture in the colour below.");
        {
            float c[3] = {Ex.camTintCol[0] / 255.0f, Ex.camTintCol[1] / 255.0f, Ex.camTintCol[2] / 255.0f};
            if (ImGui::ColorEdit3("Tint colour", c, ImGuiColorEditFlags_NoInputs)) { for (int i = 0; i < 3; ++i) Ex.camTintCol[i] = std::clamp(static_cast<int>(c[i] * 255.0f + 0.5f), 0, 255); Ex.camPreset = kCamPresetCustom; ExtrasApplyRuntime(); }
            if (ImGui::IsItemDeactivatedAfterEdit()) SaveAllSettings();
            Tip("Pick the tint colour from the colour panel.");
        }
        CamLookSlider("Vignette (dark corners)", Ex.camVig, 0, 100, "%d", "Default 0.");
        CamLookSlider("Posterize (colour levels)", Ex.camPoster, 0, 8, "%d", "0 = off, 2 = very few colours (comic look).");
        CamLookSlider("Pixelate", Ex.camPixel, 0, 8, "%d", "0 = off. Bigger = chunkier pixels.");
        CamLookSlider("Blur", Ex.camBlur, 0, 3, "%d", "0 = off. Soft or privacy blur.");
        static const char* aspects[] = {"16:9 (wide, default)", "4:3", "1:1 (square)"};
        XCombo("Shape of the picture", Ex.camAspect, aspects, 3, "Crops the centre of the camera picture to this shape.");
        XCheck("Mirror my own view", Ex.camMirrorView, "Default ON: your own window works like a mirror. Does not change what your opponent sees.");
        XCheck("Mirror the picture I send", Ex.camMirrorSent, "Default OFF: flips the picture my opponent sees (text on a shirt would read backwards if on).");
        CamGroupReset("rlook", "Natural look, all sliders neutral, 16:9, mirror my own view on.", [&] { CamClearLook(); Ex.camPreset = 0; Ex.camAspect = def.camAspect; Ex.camMirrorView = def.camMirrorView; Ex.camMirrorSent = def.camMirrorSent; });
            ImGui::TreePop();
        }
    }

    if (ImGui::CollapsingHeader("CAMERA DEVICE AND QUALITY")) {
        if (ImGui::TreeNodeEx("Camera device and capture (my own camera)##subdev", ImGuiTreeNodeFlags_DefaultOpen)) {
        {
            ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
            ImGui::TextWrapped("This part is only for YOUR OWN camera capture: which camera is read and how sharply. It is not what your opponent sees. "
                "What your opponent sees of you is set in 'Quality and frame rate' below, 'Look and effects' (CAMERA PREVIEWS AND CAMERA SETTINGS) and what they may see at all in SHARING AND SAFETY.");
            ImGui::PopStyleColor();
        }
        std::vector<VoiceChat::CamDeviceInfo> devices;
        { std::lock_guard lock(VoiceChat::camDeviceMutex); devices = VoiceChat::camDevices; }
        std::string current = "Windows default camera";
        const std::wstring chosen = WidenUtf8(Ex.camDevice);
        for (size_t i = 0; i < devices.size(); ++i) if (!chosen.empty() && devices[i].link == chosen) current = CamLabelOf(devices[i], static_cast<int>(i), Ex.camHideNameUi);
        if (!chosen.empty() && current == "Windows default camera") current = "Saved camera (not found right now)";
        if (chosen.empty()) { const CamPick pk = CamPickNow(Ex.camHideNameUi); if (!pk.label.empty()) current += " (now: " + pk.label + ")"; }
        if (ImGui::BeginCombo("Camera##camdev", current.c_str())) {
            if (ImGui::Selectable("Windows default camera", chosen.empty())) {
                Ex.camDevice.clear(); { std::lock_guard lock(VoiceChat::camDeviceMutex); VoiceChat::camDeviceChoice.clear(); } ++VoiceChat::camDeviceRequest; SaveAllSettings();
            }
            for (size_t i = 0; i < devices.size(); ++i) {
                ImGui::PushID(static_cast<int>(i));
                if (ImGui::Selectable(CamLabelOf(devices[i], static_cast<int>(i), Ex.camHideNameUi).c_str(), devices[i].link == chosen)) {
                    Ex.camDevice = Utf8(devices[i].link); { std::lock_guard lock(VoiceChat::camDeviceMutex); VoiceChat::camDeviceChoice = devices[i].link; } ++VoiceChat::camDeviceRequest; SaveAllSettings();
                }
                ImGui::PopID();
            }
            ImGui::EndCombo();
        }
        Tip("Which camera to use. 'Windows default camera' (default) uses the first real webcam, and a phone / virtual camera only if there is nothing else and they are allowed below.\n"
            "Cameras are numbered Camera 1, Camera 2... with real webcams first and phone / virtual cameras last. The list is filled when the game starts and by the Scan button.");
        ImGui::SameLine();
        if (ImGui::Button("Scan##camscan")) VoiceChat::camScanRequest = true;
        Tip("Looks for cameras again (for example after plugging one in). A camera that is in use stays open until the scan finishes, then reopens.");
        ImGui::TextDisabled("%d camera(s) found.", static_cast<int>(devices.size()));
        if (XCheck("Allow phone and virtual cameras when 'Windows default' is chosen", Ex.camAllowVirtual,
            "ON by default, so a phone camera (Phone Link / Link to Windows, DroidCam, Iriun...) or a virtual camera (OBS and similar) can be used out of the box when you have no webcam.\n"
            "Turn it OFF if the game audio goes muffled or glitchy when no webcam is plugged in: phone cameras open a wireless link and can change how Windows routes audio or Bluetooth headsets. With it OFF, 'Windows default' skips such cameras and tells you in the camera window that only a phone camera was found.\n"
            "You can always pick any camera yourself in the list above, whatever this says. Phone / virtual cameras are marked '(phone / virtual)' in the list (found by name only, so an unusual device may not be marked).")) {
            VoiceChat::camAllowVirtual = Ex.camAllowVirtual; ++VoiceChat::camDeviceRequest;
        }
        XCheck("Hide camera names in this overlay (show Camera 1, Camera 2 only)", Ex.camHideNameUi,
            "OFF by default: the list above reads 'Camera 1: <real name>' so you can tell your cameras apart.\n"
            "Turn it ON if you stream or record the screen while this overlay is open: real camera names (for example your phone's name) would otherwise be visible. With it ON the list shows only 'Camera 1', 'Camera 2'...\n"
            "This only changes how names are written in the overlay menus. Pop-up messages have their own tickbox below.");
        XCheck("Hide camera names in pop-up messages", Ex.camHideNamePopup,
            "ON by default, for streamers: camera pop-ups (for example after you press the camera key) say 'Camera connected: Camera 2 (phone / virtual)' and never show the real camera name.\n"
            "Turn it OFF to see the real name in those pop-ups ('Camera 2: <real name>'). Pop-ups are drawn on the game screen, so anyone watching your stream would see the name.");
        static const char* resNames[] = {"360p (lowest CPU)", "480p (default)", "720p", "1080p", "4K (very heavy)"};
        XCombo("Capture resolution", Ex.camCapRes, resNames, 5,
            "How sharply your camera is read. HIGHER = MORE CPU AND POSSIBLY MORE LAG (in the game too). 480p is plenty.\n"
            "The picture that is SENT to your opponent is always small (see Quality), so 1080p / 4K only make your own preview sharper and cost performance. "
            "If the camera cannot do the chosen size it uses the closest one.");
        XSlider("Camera frame rate", Ex.camCapFps, 5, 60, "%d fps", "How many pictures per second are read from the camera (default 30). Lower = less CPU. The picture sent to the opponent is limited to 8-15 per second anyway.");
        if (VoiceChat::camLive.load()) ImGui::TextDisabled("Camera open: %dx%d at %d fps.", VoiceChat::camCaptureW.load(), VoiceChat::camCaptureH.load(), VoiceChat::camCaptureFps.load());
        else ImGui::TextDisabled("Camera closed. It only opens while cameras are on and a camera window or the opponent needs it.");
        CamGroupReset("rdev", "Windows default camera (phone / virtual allowed), names hidden in pop-ups only, 480p, 30 fps.", [&] { Ex.camAllowVirtual = true; VoiceChat::camAllowVirtual = true; Ex.camHideNameUi = false; Ex.camHideNamePopup = true; Ex.camDevice.clear(); { std::lock_guard lock(VoiceChat::camDeviceMutex); VoiceChat::camDeviceChoice.clear(); } Ex.camCapRes = def.camCapRes; Ex.camCapFps = def.camCapFps; ++VoiceChat::camDeviceRequest; });
            ImGui::TreePop();
        }
        if (ImGui::TreeNodeEx("Quality and frame rate (what I send and what I see)##subqual", ImGuiTreeNodeFlags_DefaultOpen)) {
        {   // v0.28 quick presets: they only set the sizes / frame rates / cap below, nothing else
            ImGui::TextUnformatted("Quick presets:");
            struct P { const char* name; int sl, sr, rl, rr, cap; const char* tip; };
            static const P presets[4] = {
                {"Balanced", 2, 1, 2, 1, 150, "Medium, 15 fps, ~70 KB/s each way. This is the default and the safest choice."},
                {"Smooth", 1, 3, 1, 3, 150, "Low picture (240x135) at 24 fps, ~72 KB/s. Moves more smoothly but is less sharp. Good on a wired connection."},
                {"Sharp", 3, 1, 3, 1, 200, "High picture (480x270) at 15 fps, ~110 KB/s. Clearer face, fewer frames. Needs a good upload."},
                {"Weak PC / slow connection", 0, 0, 0, 0, 60, "Tiny picture (160x90) at 5 fps, ~10 KB/s. Lightest on your PC and connection."}};
            for (int i = 0; i < 4; ++i) {
                if (i) ImGui::SameLine();
                if (ImGui::SmallButton(presets[i].name)) { Ex.camSendMax = presets[i].sl; Ex.camSendFps = presets[i].sr; Ex.camRxMax = presets[i].rl; Ex.camAskFps = presets[i].rr; Ex.camUpCap = presets[i].cap; Ex.camRxCap = presets[i].cap; ExtrasApplyRuntime(); SaveAllSettings(); }
                Tip(presets[i].tip);
            }
        }
        XSlider("Upload cap (KB/s)##upcap", Ex.camUpCap, 30, 1000, "%d KB/s",
            "The most upload the camera may use when you pick a higher frame rate (Higher / Smooth / 30 fps). Default 150 KB/s.\n"
            "The more frames per second, the smaller the picture gets, so the upload stays under this number. Frames that do not fit are dropped, never queued, so the game and voice chat are not held back.\n"
            "The normal and lighter choices are never changed by this cap.");
        CamQualityCombo("Quality I send (highest)##qsend", Ex.camSendMax, Ex.camSendFps, Ex.camUpCap, true,
            "The best picture I am willing to SEND: a size and a frame rate. The 'KB/s' is roughly the upload it uses. Default: Medium, 15 fps (about 70 KB/s).\n"
            "'lighter' = fewer pictures per second (saves upload and CPU, good for slow Wi-Fi or a weak PC). 'higher' / 'smooth' / '30 fps' = more pictures per second: the picture size drops automatically to stay under your upload cap (see the cap slider above), but only choose them on a fast wired connection.\n"
            "The real frame rate can be lower: it is limited by 'Camera frame rate' above, by what your opponent asks for (they must run the Pro build; older Pro builds always get the normal rate), and the lag guard never sends 'smoother' while it has lowered anything. "
            "A 4K camera cannot be sent: the sent picture is always small.");
        if (ImGui::SmallButton("Reset##rsendblock")) { const ExtrasCfg d0; Ex.camSendMax = d0.camSendMax; Ex.camSendFps = d0.camSendFps; Ex.camUpCap = d0.camUpCap; ExtrasApplyRuntime(); SaveAllSettings(); }
        Tip("Puts 'Quality I send' and the upload cap back to the default: Medium, 15 fps, 150 KB/s.");
        XCheck("Auto quality", Ex.camAuto,
            "Default ON. Starts small and goes up one step at a time while the connection stays calm, and drops quickly when it does not (never above the limit above). Every size change makes the picture jump a little in sharpness, which is why the style below lets you choose how eager it is.\n"
            "OFF: always the quality you chose above (the lag guard can still lower it when the connection struggles).\n"
            "There is no internet speed test, because a test would itself cause lag; Auto measures the real connection instead.");
        ImGui::BeginDisabled(!Ex.camAuto);
        {
            static const char* styleNames[] = {"Careful (slow to go up)", "Steady (default)", "Quick (reacts fast)"};
            XCombo("Auto quality style##autostyle", Ex.camAutoStyle, styleNames, 3,
                "How much Auto quality moves the picture up and down.\n"
                "Careful: starts at Tiny, goes up one step only after 30 s of calm, steps down after about 1 s of trouble. Fewest changes, lowest risk.\n"
                "Steady (default): starts at Low, goes up one step after 16 s of calm, steps down after about 1.5 s of trouble. After every drop it waits 2x, 3x, then 4x longer before going up again, so a shaky connection does not make the picture bounce all match.\n"
                "Quick: starts at Tiny, goes up every 8 s of calm and does not wait longer after a drop. Sharpest sooner, but on an uneven connection it can go up and down more often (this was the original behaviour).");
        }
        ImGui::EndDisabled();
        XCheck("Remember the best quality for each opponent", Ex.camRemember,
            "OFF by default. When ON, the quality that stayed smooth for 30 seconds (or the level just below one that caused trouble) is remembered per opponent and used as the starting point next time you meet them.\n"
            "Works together with Auto quality. Stored in a small file (voice_camera_quality.txt) next to the settings; it only holds an opponent's Steam ID and a level number.");
        ImGui::SameLine();
        if (ImGui::SmallButton("Forget all##camforget")) { { std::lock_guard lock(VoiceChat::camMemMutex); VoiceChat::camMem.clear(); } VoiceChat::camMemDirty = false; std::error_code ec; std::filesystem::remove(CamMemPath(), ec); }
        Tip("Deletes everything remembered about opponents' quality levels.");
        XCheck("Keep the camera quiet during the loading screen", Ex.camLoadSafe,
            "OFF by default. When ON, no camera picture is sent or requested while the match is still loading; the camera starts only once the fight itself has started (when the game knows your side).\n"
            "Use it if loading is slow or stuttery. If your side is never detected in a match, the camera stays quiet for that match, so leave it off if that happens.");
        CamQualityCombo("Quality I ask for (highest)##qask", Ex.camRxMax, Ex.camAskFps, Ex.camRxCap, false,
            "The best picture I ask my opponent to send me: a size and a frame rate. Lower saves YOUR download and CPU. Default: Medium, 15 fps.\n"
            "They send the lower of this and their own limit, and only while their connection is calm. The frame rate step is honoured by Pro builds with this feature; older Pro builds just send their normal rate. 'higher' / 'smooth' / '30 fps' can cause lag for both of you on a weak connection.");
        XSlider("Download limit (KB/s)##rxcap", Ex.camRxCap, 30, 1000, "%d KB/s",
            "The most download the opponent's camera may use when you ask for a higher frame rate (Higher / Smooth / 30 fps). Default 150 KB/s.\n"
            "I ask your opponent for a smaller picture so what arrives stays under this number. It protects your connection and your CPU. The normal and lighter choices are never changed by this limit.");
        if (ImGui::SmallButton("Reset##raskblock")) { const ExtrasCfg d0; Ex.camRxMax = d0.camRxMax; Ex.camAskFps = d0.camAskFps; Ex.camRxCap = d0.camRxCap; ExtrasApplyRuntime(); SaveAllSettings(); }
        Tip("Puts 'Quality I ask for' and the download limit back to the default: Medium, 15 fps, 150 KB/s.");
        XCheck("Opponent in black and white", Ex.camRxGrey, "Shows the opponent's camera in grey (only on your screen).");
        XSlider("Pixelate opponent's picture", Ex.camRxPixel, 0, 8, "%d", "0 = off. Higher = bigger blocks, hiding detail of the opponent's picture (only on your screen).");
        if (VoiceChat::camMaster.load()) ImGui::TextDisabled("Sending now: %s, %d fps.    Receiving: %d fps.", CamLevelName(VoiceChat::camEffLevel.load()), VoiceChat::CamFpsOf(VoiceChat::camEffLevel.load(), VoiceChat::camEffFpsRank.load()), VoiceChat::camRxFps.load());
        CamQualityPreview(GetTickCount64());
        CamGroupReset("rquality", "Send Medium at 15 fps, ask for Medium at 15 fps, Auto quality on (Steady), no remembering, no loading-screen hold, no black / white or pixelation.", [&] {
            Ex.camSendMax = def.camSendMax; Ex.camSendFps = def.camSendFps; Ex.camUpCap = def.camUpCap; Ex.camRxCap = def.camRxCap; Ex.camRxMax = def.camRxMax; Ex.camAskFps = def.camAskFps; Ex.camAuto = def.camAuto; Ex.camAutoStyle = def.camAutoStyle;
            Ex.camRemember = def.camRemember; Ex.camLoadSafe = def.camLoadSafe; Ex.camRxGrey = def.camRxGrey; Ex.camRxPixel = def.camRxPixel; });
            ImGui::TreePop();
        }
        if (ImGui::TreeNodeEx("Quality hotkeys (turn the camera down fast)##subqhk", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::TextWrapped("For when a match feels laggy: lower your camera with one key press, without opening the menu. Unassigned by default. The change lasts until the match ends, then your normal settings are back.");
        HotkeyRow("Lower my camera quality one step", 12, &Ex.camQualDownKey, "Each press lowers the highest quality you send by one level (Very high > High > Medium > Low > Tiny). Backspace while assigning clears it.");
        HotkeyRow("Raise my camera quality one step", 13, &Ex.camQualUpKey, "Each press raises it one level again, up to your normal limit.");
        HotkeyRow("Smallest picture / back to normal", 14, &Ex.camQualPanicKey, "One key: sends the smallest picture (Tiny). Press again to return to your normal quality.");
        ImGui::TextDisabled("Now: %s", VoiceChat::camQualityOverride.load() < 0 ? "normal limit" : CamLevelName(VoiceChat::camQualityOverride.load()));
        CamGroupReset("rqual", "All three quality keys cleared.", [&] { Ex.camQualDownKey = 0; Ex.camQualUpKey = 0; Ex.camQualPanicKey = 0; bindingExtra = 0; VoiceChat::camQualityOverride = -1; });
            ImGui::TreePop();
        }
    }

    if (ImGui::CollapsingHeader("SHARING AND SAFETY")) {
        CamNoModCheck("safety");
        if (ImGui::TreeNodeEx("Who sees whose camera##subwho", ImGuiTreeNodeFlags_DefaultOpen)) {
        {
            int m = !Ex.camShowMine ? 0 : Ex.camShowNoMod ? 2 : 1;
            static const char* ownNames[] = {"Never", "Only when my opponent has the Pro camera", "Always, even if my opponent has no mod (default)"};
            if (ImGui::BeginCombo("Show my own camera window##ownwin", ownNames[m])) {
                for (int i = 0; i < 3; ++i) if (ImGui::Selectable(ownNames[i], i == m)) { Ex.camShowMine = i != 0; Ex.camShowNoMod = i == 2; ExtrasApplyRuntime(); SaveAllSettings(); }
                ImGui::EndCombo();
            }
            Tip("Only about YOUR screen: do you see your own camera window or not (size, shape and place are set under CAMERA PREVIEWS AND CAMERA SETTINGS > Windows). Works only while cameras are on (F3). It never changes what your opponent sees: that is 'Let my opponent see my camera' below.\n"
                "Never: you do not see yourself, but you can still share your camera (handy if you stream, or do not want to look at yourself). You also lose the red LIVE badge that sits on your own window.\n"
                "Only when my opponent has the Pro camera: your window shows only against Pro players.\n"
                "Always, even if my opponent has no mod (default, plug and play): when you press F3 your camera is also shown against console players and players without the mod, who cannot see you anyway. Same as the tickbox above.");
            ImGui::Indent();
            ImGui::TextDisabled("Only what YOU see of yourself. Who can see you is set by 'Let my opponent see my camera' below.");
            if (!Ex.camShowMine && Ex.camShare) ImGui::TextColored(ImVec4(.95f, .65f, .2f, 1), "You cannot see yourself, but a Pro opponent still can (sharing is on).");
            ImGui::BeginDisabled(Ex.camShowMine);
            XCheck("Loading screen: warn me when my window is hidden but my opponent can see me", Ex.camHiddenWarn,
                "ON by default. Only used when 'Show my own camera window' is Never. On the loading screen a small orange note says 'Your camera window is hidden - your opponent can still see you' and tells you where to change it (Camera tab > SHARING AND SAFETY > Who sees whose camera).\n"
                "It appears only when a Pro opponent is really able to watch you, so you do not wonder why your camera is not showing while someone is looking at it.");
            XCheck("When hidden: show a placeholder box where my window would be", Ex.camHiddenPlaceholder,
                "OFF by default. Only used when 'Show my own camera window' is Never. Draws an empty box with the text 'Camera hidden - your opponent can see you' (or just 'Camera hidden' when nothing is being sent) in the place of your window. No picture is shown. Position, size and shape follow the Windows settings.");
            XCheck("When hidden: show a LIVE badge where my window would be", Ex.camHiddenLive,
                "OFF by default. Only used when 'Show my own camera window' is Never. Shows the red LIVE badge in the place of your window, only while your picture is really being sent. (The normal LIVE badge in the 'Prompts and icons' section keeps showing next to your voice tile if this is off.)");
            ImGui::EndDisabled();
            if (ImGui::Button("Preview the loading-screen note (10 s)##hidmsg")) VoiceChat::camHiddenMsgPreviewUntil = now + 10000;
            Tip("Shows the 'Your camera window is hidden' note for 10 seconds on your screen, as it appears on a real loading screen: top right if that is free, otherwise underneath or beside whatever else is there. "
                "A sample 'Opponent camera options' box is shown with it so you can see how they sit together. Works any time, whatever the tickbox or dropdown says.");
            ImGui::SameLine();
            if (ImGui::Button("Preview placeholder and LIVE badge (10 s)##hidph")) camHiddenPreviewUntil = now + 10000;
            Tip("For 10 seconds, where your window would be on the game screen, it cycles through: the placeholder box, the LIVE badge, both together, and the placeholder when nothing is being sent. Works any time, whatever the tickboxes or dropdown say.");
            ImGui::Unindent();
        }
        XCheck("Let my opponent see my camera", Ex.camShare,
            "ON (default): a Pro opponent can see your camera, in THEIR 'opponent's camera' window on THEIR screen (not on yours). It only works while cameras are on (F3) and your camera is on.\n"
            "Pictures are sent only while THEY are watching: if they hid your camera, you blocked them, or their streamer mode hides pictures, nothing is sent. A red LIVE badge on your window shows whenever your picture is really being sent.\n"
            "OFF: your camera is never sent to anyone. You still see your own window and theirs. Opponents without the Pro mod can never see your camera.");
        CamKeyRowSmall("tieMine", "Key: my camera on / off", 8, &Ex.camMineKey, "The same key as 'My camera on / off' at the top of this tab, so setting it here or there is one setting. Switches your whole camera on or off (your window and what is sent). Unassigned by default. Backspace while assigning clears it.");
        if (VoiceChat::camMaster.load() && !VoiceChat::camMyOn.load()) { ImGui::Indent(); ImGui::TextColored(ImVec4(.95f, .6f, .3f, 1), "My camera is switched off right now (press the key to turn it on)."); ImGui::Unindent(); }
        {
            bool see = VoiceChat::camWatch.load();
            if (ImGui::Checkbox("See my opponent's camera##seeopp", &see)) {
                VoiceChat::camWatch = see; Ex.camHideOpp = !see; if (!see) CamDropRemoteFrame();
                ExtrasApplyRuntime(); SaveAllSettings();
            }
            Tip("ON (default): your opponent's camera is shown to you, when they have the Pro mod and share it. OFF: no picture is requested from them at all, and it also starts hidden in your next games, until you tick it again.\n"
                "The 'hide / show opponent's camera' key flips this tickbox live (the key's change lasts for the current session only). Only affects what YOU see.");
        }
        CamKeyRowSmall("tieOpp", "Key: hide / show opponent's camera", 9, &Ex.camOppKey, "The same key as 'Hide / show opponent's camera' at the top of this tab, so setting it here or there is one setting. While hidden, no picture is requested from them. Unassigned by default. Backspace while assigning clears it.");
            ImGui::TreePop();
        }
        if (ImGui::TreeNodeEx("Protect my camera window (what my opponent may change)##subprot", ImGuiTreeNodeFlags_DefaultOpen)) {
        {
            const int maxSize = 300;
            const ImVec4 grey(.6f, .6f, .6f, 1);
            if (XCheck("Do not let my opponent resize my camera window", Ex.camLockResize,
                "OFF by default. When ON, your opponent (Pro build) sees your camera window at the size YOU chose ('My window size') and cannot resize it. They can still move it.\n"
                "They are told on the loading screen (a small rules box, see the preview button below). Greys the limit option below.\n"
                "This is a polite request that every Pro build honours. It cannot stop a modified program or a screen capture, and nothing is changed for opponents without the Pro build.")) { if (Ex.camLockResize) Ex.camLimitResize = false; ExtrasApplyRuntime(); SaveAllSettings(); }
            ImGui::BeginDisabled(Ex.camLockResize);
            if (XCheck("My opponent may resize it up to a limit", Ex.camLimitResize,
                "OFF by default. When ON, your opponent starts at your window size and may enlarge your window only up to the limit below (in %).\n"
                "Example: limit 200% and my window size 100% = they see 100% and can go up to 200%, never more. They are told on the loading screen (a small rules box, see the preview button below).\n"
                "Same honest limit as above: a request that Pro builds honour, not a guarantee against modified programs.")) { ExtrasApplyRuntime(); SaveAllSettings(); }
            ImGui::BeginDisabled(!Ex.camLimitResize);
            XSlider("Opponent size limit", Ex.camLimitPct, 20, maxSize, "%d%%", "The largest size (in %) your opponent may make your window. From 20% up to the biggest size this mod allows (300%).");
            {
                static const int presets[] = {50, 100, 150, 200, maxSize}; static const char* presetNames[] = {"50%", "100%", "150%", "200%", "Max"};
                for (int i = 0; i < 5; ++i) { if (i) ImGui::SameLine(); ImGui::PushID(i); if (ImGui::SmallButton(presetNames[i])) { Ex.camLimitPct = presets[i]; ExtrasApplyRuntime(); SaveAllSettings(); } ImGui::PopID(); }
                Tip("Quick values for the limit: 50, 100, 150, 200 or the maximum (300%).");
                ImGui::SameLine();
                if (ImGui::SmallButton("Reset##limitpct")) { Ex.camLimitPct = def.camLimitPct; ExtrasApplyRuntime(); SaveAllSettings(); }
                Tip("Back to 200%.");
            }
            ImGui::EndDisabled();
            ImGui::EndDisabled();
            if (Ex.camLockResize) ImGui::TextColored(grey, "Locked: your opponent sees your window at %d%% and cannot resize it.", std::clamp(Ex.camSize, 40, 300));
            else if (Ex.camLimitResize) ImGui::TextColored(grey, "Limited: your opponent starts at %d%% and may go up to %d%%.", (std::min)(std::clamp(Ex.camSize, 40, 300), std::clamp(Ex.camLimitPct, 20, 300)), std::clamp(Ex.camLimitPct, 20, 300));
            if (XCheck("Do not let my opponent change how see-through my camera window is", Ex.camLockAlpha,
                "OFF by default. When ON, your opponent (Pro build) sees your camera window at the opacity YOU chose ('My window opacity') and cannot change it.\n"
                "They are told on the loading screen (a small rules box, see the preview button below). Greys the range option below.\n"
                "Like the size lock this is a request that Pro builds honour; it cannot stop a modified program or a screen capture.")) { if (Ex.camLockAlpha) Ex.camLimitAlpha = false; ExtrasApplyRuntime(); SaveAllSettings(); }
            ImGui::BeginDisabled(Ex.camLockAlpha);
            if (XCheck("My opponent may change it only between a minimum and a maximum", Ex.camLimitAlpha,
                "OFF by default. When ON, your opponent starts at your window opacity and may change it only inside the range below (20% to 100% is the most this mod allows).\n"
                "Example: minimum 60% and maximum 100% means they can never make your window more see-through than 60%. They are told on the loading screen (a small rules box).")) { ExtrasApplyRuntime(); SaveAllSettings(); }
            ImGui::BeginDisabled(!Ex.camLimitAlpha);
            XSlider("Opacity minimum", Ex.camAlphaMin, 20, 100, "%d%%", "The most see-through my opponent may make my window. Never above the maximum. Default 40%.");
            if (Ex.camAlphaMax < Ex.camAlphaMin) Ex.camAlphaMax = Ex.camAlphaMin;
            XSlider("Opacity maximum", Ex.camAlphaMax, 20, 100, "%d%%", "The most solid my opponent may make my window. Never below the minimum. Default 100%.");
            if (Ex.camAlphaMin > Ex.camAlphaMax) Ex.camAlphaMin = Ex.camAlphaMax;
            ImGui::SameLine();
            if (ImGui::SmallButton("Reset##alpharange")) { Ex.camAlphaMin = def.camAlphaMin; Ex.camAlphaMax = def.camAlphaMax; ExtrasApplyRuntime(); SaveAllSettings(); }
            Tip("Back to 40% - 100%.");
            ImGui::EndDisabled();
            ImGui::EndDisabled();
            if (Ex.camLockAlpha) ImGui::TextColored(grey, "Locked: your opponent sees your window at %d%% opacity and cannot change it.", std::clamp(Ex.camAlpha, 20, 100));
            else if (Ex.camLimitAlpha) ImGui::TextColored(grey, "Limited: your opponent may set your window between %d%% and %d%% opacity.", std::clamp(Ex.camAlphaMin, 20, 100), (std::max)(std::clamp(Ex.camAlphaMin, 20, 100), std::clamp(Ex.camAlphaMax, 20, 100)));
            if (XCheck("Do not let my opponent change the blur of my camera window", Ex.camLockBlur,
                "OFF by default. When ON, your opponent (Pro build) sees your camera window at the blur level YOU chose ('My window blur') and cannot change it.\n"
                "Greys the range option below. A request that Pro builds honour; it cannot stop a modified program or a screen capture. For a blur that is really in the picture, use 'Blur' in Look and effects.")) { if (Ex.camLockBlur) Ex.camLimitBlur = false; ExtrasApplyRuntime(); SaveAllSettings(); }
            ImGui::BeginDisabled(Ex.camLockBlur);
            if (XCheck("My opponent may change the blur only between a minimum and a maximum", Ex.camLimitBlur,
                "OFF by default. When ON, your opponent starts at your blur level and may change it only inside the range below (0 = off, 3 = heavy).")) { ExtrasApplyRuntime(); SaveAllSettings(); }
            ImGui::BeginDisabled(!Ex.camLimitBlur);
            XSlider("Blur minimum", Ex.camBlurMin, 0, 3, "%d", "The least blur my opponent may give my window (0 = off, 3 = heavy). Never above the maximum. Default 0.");
            if (Ex.camBlurMax < Ex.camBlurMin) Ex.camBlurMax = Ex.camBlurMin;
            XSlider("Blur maximum", Ex.camBlurMax, 0, 3, "%d", "The most blur my opponent may give my window. Never below the minimum. Default 3.");
            if (Ex.camBlurMin > Ex.camBlurMax) Ex.camBlurMin = Ex.camBlurMax;
            ImGui::SameLine();
            if (ImGui::SmallButton("Reset##blurrange")) { Ex.camBlurMin = def.camBlurMin; Ex.camBlurMax = def.camBlurMax; ExtrasApplyRuntime(); SaveAllSettings(); }
            Tip("Back to 0 - 3.");
            ImGui::EndDisabled();
            ImGui::EndDisabled();
        }
            ImGui::TreePop();
        }
        if (ImGui::TreeNodeEx("Blurred pictures at the start##subblur", ImGuiTreeNodeFlags_DefaultOpen)) {
        {
            ImGui::TextDisabled("The picture I send");
            XCheck("Send a blurred picture for the first few seconds", Ex.camBlurStart,
                "OFF by default. When ON, the picture your opponent sees of you is blurred for the first seconds after they start watching, so you can react (or switch off with the panic key) before they see you clearly.\n"
                "Only the picture that is SENT is blurred; your own window stays sharp. It costs a little CPU for those few seconds only.");
            ImGui::BeginDisabled(!Ex.camBlurStart);
            XSlider("Blurred for (seconds)", Ex.camBlurSecs, 1, 30, "%d s", "How long the blurred start lasts. Default 3 seconds.");
            XCheck("Tell my opponent about the blurred start", Ex.camBlurAnnounce,
                "OFF by default. When ON, a Pro opponent sees 'Camera blurred for the first N seconds' in the camera rules box on their loading screen. When OFF they are not told (they simply see a blurred picture at the start).");
            ImGui::EndDisabled();
            ImGui::TextDisabled("My opponent's picture on my screen (only on my screen)");
            XCheck("Show my opponent's camera blurry at the start of each match", Ex.camOppStartBlur,
                "OFF by default. When ON, your opponent's camera picture is blurred on YOUR screen for the first seconds after it first appears in each match, so you can see roughly what they are showing and look away if it is not something you want to see. It then sharpens by itself.\n"
                "Only your screen changes; nothing is sent to anyone. This is separate from 'Send a blurred picture for the first few seconds', which blurs the picture YOU send.\n"
                "It adds to the opponent window blur set in the Windows part of CAMERA PREVIEWS AND CAMERA SETTINGS (the stronger of the two applies). The 'Preview' button for the opponent's window also shows it for its first seconds.");
            ImGui::BeginDisabled(!Ex.camOppStartBlur);
            {
                static const char* startNames[] = {"Light", "Medium", "Heavy"};
                int lvl = std::clamp(Ex.camOppStartLevel, 1, 3);
                if (ImGui::SliderInt("Blur strength##oppstart", &lvl, 1, 3, startNames[lvl - 1])) Ex.camOppStartLevel = std::clamp(lvl, 1, 3);
                if (ImGui::IsItemDeactivatedAfterEdit()) { ExtrasApplyRuntime(); SaveAllSettings(); }
                Tip("How blurry the opponent's picture is at the start. Light: shapes and faces still recognisable. Medium (default): you can tell roughly what is shown, such as a person, a room or skin colour, but not detail. Heavy: only colours and rough shapes.");
            }
            XSlider("Blurry for (seconds)##oppstart", Ex.camOppStartSecs, 1, 30, "%d s", "How long the opponent's picture stays blurred, counted from the moment their first picture arrives in the match. Default 5 seconds.");
            ImGui::EndDisabled();
        }
            ImGui::TreePop();
        }
        if (ImGui::TreeNodeEx("Loading-screen messages and rules box##subrules", ImGuiTreeNodeFlags_DefaultOpen)) {
        {
            ImGui::BeginDisabled(!Ex.camResizePrompt);
            XCheck("Rules box: show the 'Locked, cannot change' line", Ex.camRulesLocked, "ON by default. On the loading screen: which camera settings your opponent locked (size, opacity, blur).");
            XCheck("Rules box: show the 'Limited change' line", Ex.camRulesLimited, "ON by default. On the loading screen: which camera settings your opponent limited (they can change them only a little).");
            XCheck("Rules box: show the 'Camera blurred for the first x seconds' line", Ex.camRulesBlurStart, "OFF by default. On the loading screen: tells you when your opponent announced that their camera starts blurred.");
            {
                static const char* styleNames[] = {"Orange warning (default)", "Red alert", "Yellow caution", "Calm blue-grey"};
                XCombo("Rules box colour", Ex.camRulesStyle, styleNames, 4, "The colour of the 'Opponent camera options' box on the loading screen. Orange by default: noticeable, not overwhelming.");
            }
            ImGui::EndDisabled();
            if (ImGui::Button("Preview the 'Opponent camera options' box (10 s)##rulesprev")) VoiceChat::camRulesPreviewUntil = now + 10000;
            Tip("Shows the box on your screen for 10 seconds and cycles through sample cases (locked, limited, blurred start, everything), exactly where it appears on a real loading screen: in a corner or low at a side, never in the middle, never over the voice / chat / camera prompts or the pop-ups.\n"
                "The samples are made-up and always shown; in a real match only the lines you left ticked above are shown. Works any time, even when nothing is set.");
            XCheck("Loading screen: remind me about players I blocked", Ex.camBlockPrompt,
                "ON by default. On the loading screen a line only YOU see says which kinds you blocked for this opponent, for example 'YOU BLOCKED THIS PLAYER: VOICE, CAMERA'. Untick to remove the reminder; the blocks keep working.");
            XCheck("Loading screen: tell me about my opponent's camera rules (locked, limited, blurred start)", Ex.camResizePrompt,
                "ON by default. Shows a small 'Opponent camera options' box (in a corner, never in the middle) when a Pro opponent locked or limited their camera window (size, opacity, blur) or announced a blurred start. Untick to remove the line; their request is still honoured.");
        }
            ImGui::TreePop();
        }
        if (ImGui::TreeNodeEx("Streamer mode##substream", ImGuiTreeNodeFlags_DefaultOpen)) {
        XCheck("Streamer mode (same switch as in the Extras tab)", Ex.streamer,
            "OFF by default. Hides opponent NAMES and long Steam ID numbers in the overlay, pop-ups and chat, so they do not show on stream. In this tab that includes the block / friends list below (names, Steam IDs and Tekken IDs).\n"
            "On its own it does not touch the camera pictures: with it on, an opponent's face would still be shown in the game. Use the option below for that.");
        StreamerExplain("cam");
        ImGui::BeginDisabled(!Ex.streamer);
        XCheck("Streamer mode also hides my opponent's camera picture", Ex.camStreamHide,
            "OFF by default, and only works while streamer mode is on. The opponent's camera window shows 'Opponent camera hidden (streamer mode)' instead of their picture, and their picture is not even requested from them, so they cannot appear on your stream by accident.\n"
            "Your own camera window is not affected (it is your face, your choice: set 'Show my own camera window' to Never in SHARING AND SAFETY if you do not want it on stream).");
        ImGui::EndDisabled();
            ImGui::TreePop();
        }
        if (ImGui::TreeNodeEx("Block list and friends (same list as in the Extras tab)##subblock", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::TextWrapped("Block a player's voice, text and / or camera. Works for every opponent you have faced, with or without a mod. Any change here shows in the Extras tab and the other way round.");
        DrawPeopleList(true);
            ImGui::TreePop();
        }
        ImGui::Spacing();
        CamGroupReset("rshare", "Sharing on, own window in every match, opponent camera shown, all protections off, blurred starts off, loading-screen messages on. The block list is NOT changed.", [&] {
            Ex.camShare = def.camShare; Ex.camHideOpp = def.camHideOpp; Ex.camShowMine = def.camShowMine; Ex.camNoModWhen = def.camNoModWhen; Ex.camHiddenWarn = def.camHiddenWarn; Ex.camHiddenPlaceholder = def.camHiddenPlaceholder; Ex.camHiddenLive = def.camHiddenLive; Ex.camShowNoMod = def.camShowNoMod; Ex.camOppStartBlur = def.camOppStartBlur; Ex.camOppStartLevel = def.camOppStartLevel; Ex.camOppStartSecs = def.camOppStartSecs; VoiceChat::camWatch = true;
            Ex.camLockBlur = def.camLockBlur; Ex.camLimitBlur = def.camLimitBlur; Ex.camBlurMin = def.camBlurMin; Ex.camBlurMax = def.camBlurMax;
            Ex.camLockAlpha = def.camLockAlpha; Ex.camLimitAlpha = def.camLimitAlpha; Ex.camAlphaMin = def.camAlphaMin; Ex.camAlphaMax = def.camAlphaMax;
            Ex.camLockResize = def.camLockResize; Ex.camLimitResize = def.camLimitResize; Ex.camLimitPct = def.camLimitPct; Ex.camBlurStart = def.camBlurStart; Ex.camBlurAnnounce = def.camBlurAnnounce; Ex.camBlurSecs = def.camBlurSecs;
            Ex.camRulesLocked = def.camRulesLocked; Ex.camRulesLimited = def.camRulesLimited; Ex.camRulesBlurStart = def.camRulesBlurStart; Ex.camRulesStyle = def.camRulesStyle;
            Ex.camBlockPrompt = def.camBlockPrompt; Ex.camResizePrompt = def.camResizePrompt; });
    }

    if (ImGui::CollapsingHeader("PROMPTS AND ICONS")) {
        XCheck("Camera line on the loading screen", Ex.camLoadPrompt, "After you accept a match, shows whether your opponent's camera is on, off, hidden or missing (small icon + text). Never shows a picture. Default ON; untick to remove it.");
        XCheck("Camera line on 'opponent found' (Pro opponents only)", Ex.camFoundPrompt, "Before you accept: only a small icon, and only when your opponent also runs the Pro build. No picture, name or other information is shown. Default ON.");
        XCheck("Pop-ups when the opponent changes their camera", Ex.camStatusPopup, "Short messages such as 'opponent turned their camera off' or 'they hid your camera'. Default ON.");
        XCheck("Lag-guard icon and pop-up", Ex.camLagPopup, "Shows an orange tag on your camera window and a pop-up when the camera had to be lowered or paused to protect your connection. Default ON.");
        XCheck("Red LIVE badge while my picture is being sent", Ex.camLiveBadge, "Default ON. So you always know when your camera is really being sent. Strongly recommended.");
        XCheck("Show opponent's connection info on their camera window", Ex.camInfoOn,
            "OFF by default. Adds a small tag on the opponent's camera window. It shows YOUR connection to them (ping and link quality) and whether the camera lag guard is reducing either camera, so you can tell if lag comes from the connection.\n"
            "The guard state of your opponent is only known if they run this Pro build.");
        ImGui::BeginDisabled(!Ex.camInfoOn);
        static const char* infoModes[] = {"Ping only", "Ping and link quality", "Camera lag-guard state only", "Everything (ping, link, guard)"};
        XCombo("What to show##caminfo", Ex.camInfoMode, infoModes, 4, "Ping = round-trip time to your opponent. Link quality = how many packets arrive (100% is perfect). Guard = whether you or they had to lower the camera quality.");
        ImGui::EndDisabled();
        CamGroupReset("rprompt", "All prompts and badges on, connection info tag off.", [&] { Ex.camInfoOn = def.camInfoOn; Ex.camInfoMode = def.camInfoMode; Ex.camLoadPrompt = def.camLoadPrompt; Ex.camFoundPrompt = def.camFoundPrompt; Ex.camStatusPopup = def.camStatusPopup; Ex.camLagPopup = def.camLagPopup; Ex.camLiveBadge = def.camLiveBadge; });
    }

    if (ImGui::CollapsingHeader("CAMERA COST (live)")) {
        ImGui::Text("Processing per picture: %.1f ms", VoiceChat::camCpuUs.load() / 1000.0f);
        Tip("Average CPU time to process one camera picture (effects + compression). Low numbers are good; if this is high, lower the capture resolution or frame rate.");
        ImGui::Text("Sending: %d KB/s (%d fps)    Receiving: %d KB/s (%d fps)", VoiceChat::camUpKBs.load(), VoiceChat::camTxFps.load(), VoiceChat::camDownKBs.load(), VoiceChat::camRxFps.load());
        Tip("The camera's own network use. It is small and capped, and shrinks automatically when the connection struggles.");
        ImGui::Text("Quality now: %s, %d fps", CamLevelName(VoiceChat::camEffLevel.load()), VoiceChat::CamFpsOf(VoiceChat::camEffLevel.load(), VoiceChat::camEffFpsRank.load()));
        ImGui::Text("Connection: %s (ping change %+d ms)", VoiceChat::camLagState.load() == 0 ? "fine" : VoiceChat::camLagState.load() == 1 ? "quality lowered" : "sending paused", VoiceChat::camPingDelta.load());
        Tip("Lag guard: if your ping rises or packets are lost while the camera is sending, the camera is lowered first and paused if needed. Voice and gameplay always come first.");
    }

    ImGui::Separator();
    if (ImGui::Button("Reset this tab to defaults##camtab")) {
        CamCopy(Ex, def);
        Ex.camDevice.clear(); { std::lock_guard lock(VoiceChat::camDeviceMutex); VoiceChat::camDeviceChoice.clear(); for (int k = 0; k < 2; ++k) { VoiceChat::camX[k].deviceChoice.clear(); ++VoiceChat::camX[k].deviceRequest; } }
        VoiceChat::camMaster = false; VoiceChat::camMyOn = true; VoiceChat::camWatch = true; VoiceChat::camQualityOverride = -1; CamDropRemoteFrame();
        bindingExtra = 0; ++VoiceChat::camDeviceRequest; ExtrasApplyRuntime(); SaveAllSettings();
    }
    Tip("Puts every option on this tab back to its default: cameras OFF, F3 as the camera key, Windows default camera, natural look, rounded windows below the tiles, all prompts on, log off.");
}

// Called from d3d12hook::release(): stops the camera threads and releases the camera.
void CamShutdown() { VoiceChat::StopMicMeter(); if (camInited) { camInited = false; camengine::Stop(); } }
