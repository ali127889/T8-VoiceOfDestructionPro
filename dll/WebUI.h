// WINDOWS chapter (included by menu.cpp after ExtrasUI.h, inside namespace menu). Browser windows drawn by the overlay; the pages live in WebWindows.h.
// (WebWindows.h and WebTexture.h are included at the top of menu.cpp, outside the namespace)

struct WebSite { const char* name; const char* url; };
static const WebSite kWebSites[] = {
    {"YouTube", "https://www.youtube.com"}, {"YouTube Music", "https://music.youtube.com"}, {"Twitch", "https://www.twitch.tv"},
    {"Google", "https://www.google.com"}, {"Bing", "https://www.bing.com"}, {"DuckDuckGo", "https://duckduckgo.com"},
    {"X (Twitter)", "https://x.com"}, {"Reddit", "https://www.reddit.com"}, {"Reddit - r/Tekken", "https://www.reddit.com/r/Tekken"},
    {"Wavu Wiki (Tekken frame data)", "https://wavu.wiki"}, {"TekkenDocs (frame data)", "https://tekkendocs.com"}, {"Tekken Official Site", "https://www.tekken-official.jp"},
    {"Steam Community", "https://steamcommunity.com"}, {"Steam Store", "https://store.steampowered.com"}, {"Discord (web)", "https://discord.com/app"},
    {"Spotify (web)", "https://open.spotify.com"}, {"Netflix", "https://www.netflix.com"}, {"Kick", "https://kick.com"},
    {"Wikipedia", "https://www.wikipedia.org"}, {"GitHub", "https://github.com"}, {"Google Maps", "https://maps.google.com"},
    {"Google Translate", "https://translate.google.com"}, {"Gmail", "https://mail.google.com"}, {"Calculator (Google)", "https://www.google.com/search?q=calculator"},
};
struct WebRes { const char* name; int w, h; };
static const WebRes kWebRes[] = {{"640 x 360", 640, 360}, {"960 x 540", 960, 540}, {"1280 x 720 (720p)", 1280, 720}, {"1920 x 1080 (1080p)", 1920, 1080}, {"2560 x 1440 (1440p)", 2560, 1440}, {"3840 x 2160 (4K)", 3840, 2160}, {"Desktop resolution", 0, 0}};
static const char* kWebResShort[] = {"360p", "540p", "720p", "1080p", "1440p", "4K", "Desk"};
static const int kWebFps[] = {5, 10, 15, 20, 24, 30, 45, 60};
struct WebQuick { const char* name; int res, fps; };
static const WebQuick kWebQuick[] = {{"Battery saver (360p, 10 fps)", 0, 10}, {"Low (360p, 30 fps)", 0, 30}, {"Low but smooth (360p, 60 fps)", 0, 60}, {"Medium (720p, 30 fps) - default", 2, 30},
    {"Medium but smooth (720p, 60 fps)", 2, 60}, {"High (1080p, 30 fps)", 3, 30}, {"High but smooth (1080p, 60 fps)", 3, 60}, {"Ultra (desktop resolution, 60 fps)", 6, 60}};
static bool WebQualityPicker(int& resIdx, int& fps) {   // quick presets + free choice of resolution and frame rate (any resolution can use any frame rate)
    bool changed = false;
    ImGui::SetNextItemWidth(300);
    if (ImGui::BeginCombo("Quick preset##qp", "Choose a preset...")) {
        for (const auto& q : kWebQuick) if (ImGui::Selectable(q.name, resIdx == q.res && fps == q.fps)) { resIdx = q.res; fps = q.fps; changed = true; }
        ImGui::EndCombo();
    }
    ImGui::SetNextItemWidth(220);
    if (ImGui::BeginCombo("Resolution##rs", kWebRes[std::clamp(resIdx, 0, 6)].name)) {
        for (int r = 0; r < 7; ++r) if (ImGui::Selectable(kWebRes[r].name, resIdx == r)) { resIdx = r; changed = true; }
        ImGui::EndCombo();
    }
    char cur[32]; snprintf(cur, sizeof cur, "%d fps", fps);
    ImGui::SetNextItemWidth(220);
    if (ImGui::BeginCombo("Frames per second##fp", cur)) {
        for (int f : kWebFps) { char l[32]; snprintf(l, sizeof l, "%d fps", f); if (ImGui::Selectable(l, fps == f)) { fps = f; changed = true; } }
        ImGui::EndCombo();
    }
    return changed;
}

struct WebWin {
    bool placed = false, kbFocus = false, mouseDown[3] = {false, false, false}, viewOnly = true; int resIdx = 3, fps = 30, order = 0;   // viewOnly: programs only (this window's own tickbox, default ON)
    float x = 0, y = 0, w = 0, h = 0;               // window position and size on screen
    ImVec2 imgMin{0, 0}, imgMax{0, 0};              // where the page picture is drawn (also used while the menu is closed)
    char addr[512] = {}; char custom[256] = {};
    int lastX = -1, lastY = -1; uint64_t lastMove = 0; bool wasDragging = false; bool pinned = false;   // pinned: this window cannot be moved or resized (not saved)
    bool hoverSent = false, barShown = false, barDrag = false, addrActive = false; int panel = 0; float btnX[3] = {0, 0, 0}; int vol = 100, zoom = 100; bool muted = false; uint64_t barUntil = 0; int rsMask = 0; ImVec2 rsMin{0, 0}, rsMax{0, 0}, rsMouse{0, 0}, pMin{0, 0}, pMax{0, 0};   // rsMask: edges being dragged (1 left, 2 right, 4 top, 8 bottom); p*: the quality list below the toolbar   // toolbar while the menu is closed: visible now / being dragged / address box in use / hide time
};
static WebWin webWins[webwin::kMax];
static int webOrderCounter = 0;
static char webSearch[96] = {}, webCustomUrl[512] = {}, progSearch[96] = {};
// Programs: "view only" = the picture is shown and nothing is sent to the program. Mode 0 = all windows view-only, 1 = each window decides (its own tickbox, default ON), 2 = all interactive.
static bool ProgViewOnly(const WebWin& s) { return Ex.webProgMode == 0 ? true : Ex.webProgMode == 2 ? false : s.viewOnly; }
static const char* const kProgModeNames[3] = {"All windows view-only", "Each window decides (default)", "All windows interactive"};
static const char* const kProgModeInfo[3] = {
    "Every program window is a picture only: nothing you click or type on it reaches the program.\nThe 'View only' tickbox on each window's gear panel is locked ON.",
    "Default. Each program window has its own 'View only' tickbox on its gear panel (default ON).\nUntick it on one window to try passing your mouse and keyboard to that program; the other windows stay view only.",
    "Every program window tries to pass your mouse and keyboard to its program (the per-window tickbox is locked OFF).\nThis only works with programs that naturally accept input this way, not all do. Careful: clicks and keys really reach the program."};
static const char* const kProgViewOnlyInfo = "Default ON: the program is only shown as a picture. Nothing you click or type here reaches it.\nUntick it to try passing your mouse and keyboard to the program. This only works with programs that naturally accept input this way, and not all do.\nNothing in the program is changed either way, and the picture stays on this PC.";

static void WebDesktopRes(int& w, int& h) {
    w = GetSystemMetrics(SM_CXSCREEN); h = GetSystemMetrics(SM_CYSCREEN);
    if (w < 640 || h < 360) { w = 1920; h = 1080; }
    if (w > 3840 || h > 2160) { const double k = (std::min)(3840.0 / w, 2160.0 / h); w = static_cast<int>(w * k); h = static_cast<int>(h * k); }
    w &= ~1; h &= ~1;
}
static void WebResolveQuality(const WebWin& s, int& w, int& h, int& fps) {
    const WebRes& r = kWebRes[std::clamp(s.resIdx, 0, 6)];
    if (r.w) { w = r.w; h = r.h; } else WebDesktopRes(w, h);
    fps = std::clamp(s.fps, 1, 60);
}
static std::wstring WebDataDir() {
    auto dir = SettingsDir(); if (dir.empty()) { wchar_t t[MAX_PATH]{}; GetTempPathW(MAX_PATH, t); dir = t; }
    return (dir / "webview2").wstring();
}
static std::filesystem::path WebLogDir() { if (!Ex.webLogDir.empty()) return std::filesystem::path(WidenUtf8(Ex.webLogDir)); return SettingsDir(); }
// ---- remembered positions: "x,y,w;x,y,w;..." one entry per window slot
static bool WebLoadPos(int slot, float& x, float& y, float& w) {
    size_t p = 0; for (int i = 0; i < slot; ++i) { p = Ex.webPos.find(';', p); if (p == std::string::npos) return false; ++p; }
    const char* q = Ex.webPos.c_str() + p; char* e1 = nullptr; char* e2 = nullptr; char* e3 = nullptr;
    const float a = strtof(q, &e1); if (e1 == q || *e1 != ',') return false;
    const float b = strtof(e1 + 1, &e2); if (e2 == e1 + 1 || *e2 != ',') return false;
    const float c = strtof(e2 + 1, &e3); if (e3 == e2 + 1 || c < 100) return false;
    x = a; y = b; w = c; return true;
}
static void WebStorePos(int slot, float x, float y, float w) {
    std::string e[webwin::kMax]; size_t p = 0;
    for (int i = 0; i < webwin::kMax; ++i) { const size_t q = Ex.webPos.find(';', p); if (q == std::string::npos) break; e[i] = Ex.webPos.substr(p, q - p); p = q + 1; }
    char buf[96]; snprintf(buf, sizeof buf, "%.0f,%.0f,%.0f", x, y, w); e[slot] = buf;
    Ex.webPos.clear(); for (int i = 0; i < webwin::kMax; ++i) Ex.webPos += e[i] + ";";
    SaveAllSettings();
}
static const float kWebPad = 4.0f;
static float WebToolbarExtraH() { return kWebPad * 2 + ImGui::GetFrameHeight() + kWebPad; }   // everything in a window that is not the picture
static void WebSetImageRect(WebWin& s, float aspect) {
    s.imgMin = ImVec2(s.x + kWebPad, s.y + kWebPad + ImGui::GetFrameHeight() + kWebPad);
    const float iw = s.w - kWebPad * 2; s.imgMax = ImVec2(s.imgMin.x + iw, s.imgMin.y + iw / aspect);
}
// default place: 1st window bottom left, 2nd bottom right, the rest stack above them with a small step sideways and up
static void WebDefaultPlace(int slot, const ImVec2& disp, float aspect) {
    WebWin& s = webWins[slot];
    int rank = 0; for (int i = 0; i < webwin::kMax; ++i) if (i != slot && webWins[i].placed && webWins[i].order < s.order) ++rank;
    s.w = std::clamp(disp.x * Ex.webSizePct / 100.0f, 240.0f, disp.x * 0.48f);
    s.h = (s.w - kWebPad * 2) / aspect + WebToolbarExtraH();
    const float margin = 12.0f, stepX = 26.0f, stepY = 34.0f; const int side = rank % 2, level = rank / 2;
    s.x = side == 0 ? margin + level * stepX : disp.x - s.w - margin - level * stepX;
    s.y = disp.y - s.h - margin - level * stepY;
    float rx, ry, rw;
    if (Ex.webRemember && WebLoadPos(slot, rx, ry, rw)) { s.w = std::clamp(rw, 240.0f, disp.x * 0.9f); s.h = (s.w - kWebPad * 2) / aspect + WebToolbarExtraH(); s.x = rx; s.y = ry; }
    s.x = std::clamp(s.x, 0.0f, (std::max)(0.0f, disp.x - s.w)); s.y = std::clamp(s.y, 0.0f, (std::max)(0.0f, disp.y - s.h));
}
// rect (optional) = x, y, width of the window on screen (used by saved layouts)
static int WebCountKind(bool prog);
static int WebOpen(const std::string& rawUrl, int resIdx = -1, int fps = -1, const float* rect = nullptr) {
    const std::string url = webwin::NormaliseUrl(rawUrl); if (url.empty()) return -1;
    if (WebCountKind(false) >= (std::min)(Ex.webMax, webwin::kMax)) return -1;   // the website limit (Most website windows allowed)
    const int slot = webwin::FreeSlot(); if (slot < 0) return -1;
    WebWin& s = webWins[slot]; s = WebWin{}; s.resIdx = resIdx >= 0 ? std::clamp(resIdx, 0, 6) : Ex.webRes; s.fps = fps > 0 ? std::clamp(fps, 1, 60) : Ex.webFps; s.order = ++webOrderCounter;
    strncpy_s(s.addr, url.c_str(), _TRUNCATE);
    int w, h, f; WebResolveQuality(s, w, h, f);
    webwin::Open(slot, url, w, h, f, WebDataDir());
    s.placed = false;
    if (rect) { const float aspect = static_cast<float>(w) / h; s.x = rect[0]; s.y = rect[1]; s.w = (std::max)(rect[2], 240.0f); s.h = (s.w - kWebPad * 2) / aspect + WebToolbarExtraH(); WebSetImageRect(s, aspect); s.placed = true; }
    return slot;
}
static void WebApplyQuality(int slot) {
    WebWin& s = webWins[slot]; int w, h, fps; WebResolveQuality(s, w, h, fps);
    if (progwin::IsProg(slot)) { progwin::SetQuality(slot, w, h, fps); return; }   // programs: the picture is made at most this big, at most this often
    webwin::Command r; r.type = webwin::Cmd::Resize; r.slot = slot; r.a = w; r.b = h; webwin::Push(r);
    webwin::Command f; f.type = webwin::Cmd::Fps; f.slot = slot; f.a = fps; webwin::Push(f);
}
static void WebCloseWin(int slot) { progwin::Release(slot); webwin::Close(slot); webWins[slot] = WebWin{}; }

struct WebAspect { float aspect, extraW, extraH; };
static void WebAspectCallback(ImGuiSizeCallbackData* d) {
    const WebAspect* a = static_cast<const WebAspect*>(d->UserData);
    d->DesiredSize.y = (d->DesiredSize.x - a->extraW) / a->aspect + a->extraH;
}
static void WebSendMouse(int slot, int msg, int px, int py, int wp) { if (progwin::IsProg(slot)) { progwin::Mouse(slot, msg, px, py, wp); return; } webwin::Command c; c.type = webwin::Cmd::Mouse; c.slot = slot; c.a = msg; c.b = px; c.c = py; c.d = wp; webwin::Push(c); }
static void WebSendKey(int slot, UINT vk, bool down) {
    const UINT sc = MapVirtualKeyW(vk, MAPVK_VK_TO_VSC);
    const bool ext = vk == VK_LEFT || vk == VK_RIGHT || vk == VK_UP || vk == VK_DOWN || vk == VK_HOME || vk == VK_END || vk == VK_PRIOR || vk == VK_NEXT || vk == VK_DELETE;
    LPARAM lp = 1 | (static_cast<LPARAM>(sc) << 16) | (ext ? (1 << 24) : 0); if (!down) lp |= (1 << 30) | static_cast<LPARAM>(1u << 31);
    if (progwin::IsProg(slot)) { progwin::Key(slot, down ? WM_KEYDOWN : WM_KEYUP, static_cast<int>(vk), static_cast<long long>(lp)); return; }
    webwin::Command c; c.type = webwin::Cmd::Key; c.slot = slot; c.a = down ? WM_KEYDOWN : WM_KEYUP; c.b = static_cast<int>(vk); c.c = static_cast<int>(lp); webwin::Push(c);
}
static void WebSendChar(int slot, int ch) { if (progwin::IsProg(slot)) { progwin::Char(slot, ch); return; } webwin::Command c; c.type = webwin::Cmd::Char; c.slot = slot; c.a = ch; webwin::Push(c); }
static void WebPasteFromClipboard(int slot) {   // the text on the clipboard is typed into the page (one line; line breaks become spaces)
    std::wstring t;
    if (OpenClipboard(nullptr)) { HANDLE h = GetClipboardData(CF_UNICODETEXT); if (h) { const wchar_t* p = static_cast<const wchar_t*>(GlobalLock(h)); if (p) { t = p; GlobalUnlock(h); } } CloseClipboard(); }
    if (t.size() > 4000) t.resize(4000);
    for (wchar_t ch : t) { if (ch == L'\r') continue; if (ch == L'\n' || ch == L'\t') ch = L' '; if (ch < 32) continue; WebSendChar(slot, ch); }
}
static void WebScript(int slot, const char* js) { webwin::Command c; c.type = webwin::Cmd::Script; c.slot = slot; c.text = js; webwin::Push(c); }
static const char* kWebBarHoldNames[] = {"Instantly", "3 seconds", "5 seconds", "10 seconds", "15 seconds", "30 seconds"};
static const float kWebBarHoldSecs[] = {0.0f, 3.0f, 5.0f, 10.0f, 15.0f, 30.0f};
static const char* kWebKeyPresetNames[] = {"Select all + Copy", "Select all, Copy, Paste", "Copy, Paste, Cut", "Copy, Paste, Cut, Undo"};
static void WebForwardInput(int slot, const ImGuiIO& io, bool hovered, ImVec2 mouse) {
    WebWin& s = webWins[slot]; const auto inf = webwin::Info(slot); if (inf.resW < 2) return;
    if (progwin::IsProg(slot) && ProgViewOnly(s)) {   // view only: nothing is sent to the program (a button that was held when the switch was made is let go first)
        static const int upMsg0[3] = {WM_LBUTTONUP, WM_RBUTTONUP, WM_MBUTTONUP};
        for (int b = 0; b < 3; ++b) if (s.mouseDown[b]) { s.mouseDown[b] = false; WebSendMouse(slot, upMsg0[b], (std::max)(s.lastX, 0), (std::max)(s.lastY, 0), 0); }
        s.kbFocus = false; s.hoverSent = false; return;
    }
    const float iw = s.imgMax.x - s.imgMin.x, ih = s.imgMax.y - s.imgMin.y; if (iw < 2 || ih < 2) return;
    const int px = std::clamp(static_cast<int>((mouse.x - s.imgMin.x) / iw * inf.resW), 0, inf.resW - 1);
    const int py = std::clamp(static_cast<int>((mouse.y - s.imgMin.y) / ih * inf.resH), 0, inf.resH - 1);
    const uint64_t now = GetTickCount64();
    int held = 0; for (int b = 0; b < 3; ++b) if (s.mouseDown[b]) held |= b == 0 ? MK_LBUTTON : b == 1 ? MK_RBUTTON : MK_MBUTTON;
    if (hovered) s.hoverSent = true; else if (s.hoverSent && !held) { s.hoverSent = false; s.lastX = s.lastY = -1; WebSendMouse(slot, WM_MOUSEMOVE, -1, -1, 0); }   // pointer left the window: the page learns it (controls hide, hover ends)
    if ((hovered || held) && (px != s.lastX || py != s.lastY) && now - s.lastMove >= 8) { s.lastX = px; s.lastY = py; s.lastMove = now; WebSendMouse(slot, WM_MOUSEMOVE, px, py, held); }
    static const int downMsg[3] = {WM_LBUTTONDOWN, WM_RBUTTONDOWN, WM_MBUTTONDOWN}, upMsg[3] = {WM_LBUTTONUP, WM_RBUTTONUP, WM_MBUTTONUP};
    static const int flag[3] = {MK_LBUTTON, MK_RBUTTON, MK_MBUTTON};
    for (int b = 0; b < 3; ++b) {
        if (hovered && ImGui::IsMouseClicked(b)) { s.mouseDown[b] = true; s.kbFocus = true; WebSendMouse(slot, downMsg[b], px, py, held | flag[b]); }
        if (s.mouseDown[b] && !ImGui::IsMouseDown(b)) { s.mouseDown[b] = false; WebSendMouse(slot, upMsg[b], px, py, held & ~flag[b]); }   // by state, so a press and release inside one frame (a fast click) can never leave the button stuck down
    }
    if (hovered && io.MouseWheel != 0.0f) WebSendMouse(slot, WM_MOUSEWHEEL, px, py, static_cast<int>(io.MouseWheel * 120.0f));
    if (ImGui::IsMouseClicked(0) && !hovered) s.kbFocus = false;
    if (s.kbFocus && !io.WantTextInput) {
        ImGui::SetNextFrameWantCaptureKeyboard(true);
        if (io.KeyCtrl) {   // only the shortcuts allowed by the chosen preset; everything else with Ctrl is dropped
            if (Ex.webKeys) {
                static const struct { ImGuiKey k; int level; const char* js; } sc[] = {
                    {ImGuiKey_A, 0, "document.execCommand('selectAll')"}, {ImGuiKey_C, 0, "document.execCommand('copy')"}, {ImGuiKey_V, 1, nullptr},
                    {ImGuiKey_X, 2, "document.execCommand('cut')"}, {ImGuiKey_Z, 3, "document.execCommand('undo')"}, {ImGuiKey_Y, 3, "document.execCommand('redo')"}};
                for (const auto& k : sc) if (Ex.webKeyPreset >= k.level && ImGui::IsKeyPressed(k.k, false)) { if (k.js) WebScript(slot, k.js); else WebPasteFromClipboard(slot); }
            }
            return;
        }
        for (int i = 0; i < io.InputQueueCharacters.Size; ++i) { const int ch = io.InputQueueCharacters[i]; if (ch < 32 || ch == 127) continue; WebSendChar(slot, ch); }
        static const struct { ImGuiKey k; UINT vk; } keys[] = {{ImGuiKey_Enter, VK_RETURN}, {ImGuiKey_KeypadEnter, VK_RETURN}, {ImGuiKey_Backspace, VK_BACK}, {ImGuiKey_Tab, VK_TAB}, {ImGuiKey_Delete, VK_DELETE},
            {ImGuiKey_LeftArrow, VK_LEFT}, {ImGuiKey_RightArrow, VK_RIGHT}, {ImGuiKey_UpArrow, VK_UP}, {ImGuiKey_DownArrow, VK_DOWN}, {ImGuiKey_Home, VK_HOME}, {ImGuiKey_End, VK_END},
            {ImGuiKey_PageUp, VK_PRIOR}, {ImGuiKey_PageDown, VK_NEXT}, {ImGuiKey_Escape, VK_ESCAPE}};
        for (const auto& k : keys) if (ImGui::IsKeyPressed(k.k, true)) {
            WebSendKey(slot, k.vk, true);
            if (k.vk == VK_RETURN) { WebSendChar(slot, 13); }
            WebSendKey(slot, k.vk, false);
        }
    }
}
// Called every overlay frame (menu open or closed). Menu open: movable windows with a toolbar, mouse and keyboard go to the page.
// Menu closed: only the pictures, no input, nothing is clickable.
static void WebAutoStartTick();
static void DrawWebQualityList(int slot, WebWin& s, bool keepOpen) {
    const ImGuiSelectableFlags fl = keepOpen ? ImGuiSelectableFlags_DontClosePopups : ImGuiSelectableFlags_None;
    ImGui::TextDisabled("Resolution");
    for (int r = 0; r < 7; ++r) { ImGui::Selectable(kWebRes[r].name, s.resIdx == r, fl); if (ImGui::IsItemActivated()) { s.resIdx = r; WebApplyQuality(slot); } }
    ImGui::Separator(); ImGui::TextDisabled("Frames per second");
    for (int f : kWebFps) { char l[32]; snprintf(l, sizeof l, "%d fps", f); ImGui::Selectable(l, s.fps == f, fl); if (ImGui::IsItemActivated()) { s.fps = f; WebApplyQuality(slot); } }
}
// The toolbar row (Move, back, reload, address, quality, close). Inside the menu window, or in its own small window above the picture while the menu is closed (moved != null).
static const char* const kWebLayerShort[3] = {"Background (default)", "Foreground", "Top"};
static const char* const kWebLayerInfo = "Where the browser windows sit when the menu is closed.\nBackground (default): behind everything else the mod shows - tiles, controller display, messages, pop-ups, prompts - so those stay readable on top of your windows.\nForeground: in front of the tiles and controller display, still behind messages / pop-ups / prompts.\nTop: in front of everything the mod shows.\n(With the menu open the windows are normal menu windows. A window's toolbar always stays a normal menu-style window.)";
static std::vector<std::function<void()>> webTopDraw;   // pictures that are drawn last (layer "Top")
static std::vector<std::string> webLift;   // names of the windows that must be drawn above the mod's tiles / overlays (layer Foreground / Top); their picture lists are moved to the end right before drawing
static void WebDrawTopNow() { if (webTopDraw.empty()) return; for (auto& f : webTopDraw) f(); webTopDraw.clear(); }
static void WebResetGear() { Ex.webLayer = 0; Ex.webHoverKeys = true; Ex.webKeys = true; Ex.webResize = true; Ex.webBar = true; for (int i = 0; i < webwin::kMax; ++i) if (webWins[i].zoom != 100) { webWins[i].zoom = 100; webwin::Command c; c.type = webwin::Cmd::Zoom; c.slot = i; c.a = 100; webwin::Push(c); } SaveAllSettings(); }
static void WebIcon(const ImVec2 a, const ImVec2 b, int kind, bool muted, int vol) {   // small drawn icons: 1 = speaker (waves / crossed when muted), 2 = gear
    ImDrawList* d = ImGui::GetWindowDrawList(); const ImU32 col = ImGui::GetColorU32(ImGuiCol_Text);
    const float cx = (a.x + b.x) * 0.5f, cy = (a.y + b.y) * 0.5f, u = (b.y - a.y) * 0.5f;
    if (kind == 1) {
        const ImVec2 p[5] = {{cx - u * 0.75f, cy - u * 0.25f}, {cx - u * 0.35f, cy - u * 0.25f}, {cx + u * 0.1f, cy - u * 0.6f}, {cx + u * 0.1f, cy + u * 0.6f}, {cx - u * 0.35f, cy + u * 0.25f}};
        d->AddConvexPolyFilled(p, 5, col); d->AddRectFilled(ImVec2(cx - u * 0.75f, cy - u * 0.25f), ImVec2(cx - u * 0.3f, cy + u * 0.25f), col);
        if (muted || vol == 0) { d->AddLine(ImVec2(cx + u * 0.3f, cy - u * 0.35f), ImVec2(cx + u * 0.85f, cy + u * 0.35f), IM_COL32(255, 90, 90, 255), 2.0f); d->AddLine(ImVec2(cx + u * 0.3f, cy + u * 0.35f), ImVec2(cx + u * 0.85f, cy - u * 0.35f), IM_COL32(255, 90, 90, 255), 2.0f); }
        else { d->PathArcTo(ImVec2(cx + u * 0.1f, cy), u * 0.55f, -0.8f, 0.8f, 8); d->PathStroke(col, 0, 1.5f); if (vol > 50) { d->PathArcTo(ImVec2(cx + u * 0.1f, cy), u * 0.9f, -0.8f, 0.8f, 10); d->PathStroke(col, 0, 1.5f); } }
    } else {
        d->AddCircle(ImVec2(cx, cy), u * 0.5f, col, 12, 2.5f);
        for (int i = 0; i < 8; i++) { const float an = i * 0.7853982f, c = cosf(an), s = sinf(an); d->AddLine(ImVec2(cx + c * u * 0.5f, cy + s * u * 0.5f), ImVec2(cx + c * u * 0.85f, cy + s * u * 0.85f), col, 3.0f); }
    }
}
static void WebSendVolume(int slot, const WebWin& s) { if (progwin::IsProg(slot)) { progwin::SetVolume(slot, s.vol, s.muted); return; } webwin::Command c; c.type = webwin::Cmd::Volume; c.slot = slot; c.a = s.vol; c.b = s.muted ? 1 : 0; webwin::Push(c); }
static void DrawWebPanelBody(int slot, WebWin& s, const webwin::SlotInfo& inf, int kind) {
    if (kind == 1) { DrawWebQualityList(slot, s, true); return; }
    if (kind == 2) {   // volume of THIS window only: speaker = mute / unmute, tall slider = level
        const float w = 44.0f;
        if (ImGui::Button(s.muted ? "Unmute" : "Mute", ImVec2(w + 20, 0))) { s.muted = !s.muted; WebSendVolume(slot, s); }
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Click to %s this window.", s.muted ? "unmute" : "mute");
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 20);
        if (ImGui::VSliderInt("##vol", ImVec2(w, 130), &s.vol, 0, 100, "")) { if (s.vol > 0) s.muted = false; WebSendVolume(slot, s); }
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", progwin::IsProg(slot) ? "Volume of this program in the Windows sound mixer (the game and other windows are not changed).\nIt goes back to normal when you close this window." : "Volume of this window only (the game and other windows are not changed).\nWorks together with the page's own volume (e.g. YouTube's slider).");
        ImGui::Text("   %d%%", s.muted ? 0 : s.vol);
        return;
    }
    // gear: zoom + the most useful options (a program window has the "View only" tickbox instead of the page zoom)
    if (progwin::IsProg(slot)) {
        const bool locked = Ex.webProgMode != 1; bool vo = ProgViewOnly(s);
        ImGui::BeginDisabled(locked);
        if (ImGui::Checkbox("View only", &vo)) s.viewOnly = vo;
        ImGui::EndDisabled();
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("%s%s", kProgViewOnlyInfo, progwin::IsStoreApp(slot) ? "\n\nThis program is a Windows Store app (Calculator, Settings...): these ignore forwarded mouse and keyboard, so unticking has no effect on it." : "");
        if (locked) ImGui::TextDisabled(Ex.webProgMode == 0 ? "Locked ON by the Programs mode (WINDOWS page)." : "Locked OFF by the Programs mode (WINDOWS page).");
        ImGui::Separator();
    } else {
    ImGui::TextUnformatted("Page zoom");
    bool zc = false;
    if (ImGui::Button("-##z", ImVec2(28, 0))) { s.zoom = (std::max)(25, s.zoom - 10); zc = true; } ImGui::SameLine();
    ImGui::Text("%d%%", s.zoom); ImGui::SameLine();
    if (ImGui::Button("+##z", ImVec2(28, 0))) { s.zoom = (std::min)(500, s.zoom + 10); zc = true; } ImGui::SameLine();
    if (ImGui::Button("100%##z", ImVec2(0, 0))) { s.zoom = 100; zc = true; }
    if (zc) { webwin::Command c; c.type = webwin::Cmd::Zoom; c.slot = slot; c.a = s.zoom; webwin::Push(c); }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Make the page bigger or smaller (this window only).");
    ImGui::Separator();
    }
    bool ch = false;
    ch |= ImGui::Checkbox("Block game keys/mouse over window", &Ex.webHoverKeys); if (ImGui::IsItemHovered()) ImGui::SetTooltip("Default ON. While the pointer is on a window the game gets no keyboard or mouse.");
    ch |= ImGui::Checkbox("Ctrl shortcuts (copy/paste...)", &Ex.webKeys); if (ImGui::IsItemHovered()) ImGui::SetTooltip("Default ON. Ctrl+C/V/X/A/Z/Y work in the page you clicked.");
    ch |= ImGui::Checkbox("Resize from edges (menu closed)", &Ex.webResize); if (ImGui::IsItemHovered()) ImGui::SetTooltip("Default ON. Drag an edge or corner of a window to resize it.");
    ch |= ImGui::Checkbox("Toolbar when menu is closed", &Ex.webBar); if (ImGui::IsItemHovered()) ImGui::SetTooltip("Default ON. Shows this toolbar while the pointer is on a window.");
    if (ch) SaveAllSettings();
    ImGui::Separator();
    ImGui::TextUnformatted("Where windows sit (menu closed)"); if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", kWebLayerInfo);
    for (int i = 0; i < 3; i++) { if (ImGui::RadioButton(kWebLayerShort[i], Ex.webLayer == i)) { Ex.webLayer = i; SaveAllSettings(); } if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", kWebLayerInfo); }
    if (ImGui::SmallButton("Reset position##lay")) { Ex.webLayer = 0; SaveAllSettings(); } if (ImGui::IsItemHovered()) ImGui::SetTooltip("Back to Background (default).");
    ImGui::Separator();
    if (ImGui::Button("Reset all options here##gear")) { WebResetGear(); s.zoom = 100; if (progwin::IsProg(slot)) s.viewOnly = true; } if (ImGui::IsItemHovered()) ImGui::SetTooltip("Puts everything in this gear panel back to its default:\nzoom 100%%, Background, and the four tickboxes ON.");
    ImGui::TextDisabled("More options: Browser Windows tab.");
    (void)inf;
}
static void DrawWebToolbar(int slot, WebWin& s, const webwin::SlotInfo& inf, const ImGuiIO& io, bool& closeNow, ImVec2* moved) {
    const float bh = ImGui::GetFrameHeight();
    ImGui::BeginDisabled(s.pinned);
    ImGui::Button("Move", ImVec2(0, bh));
    ImGui::EndDisabled();
    const bool dragging = !s.pinned && ImGui::IsItemActive() && ImGui::IsMouseDragging(0, 0.0f);
    if (moved) { s.barDrag = ImGui::IsItemActive(); if (dragging) *moved = ImVec2(io.MouseDelta.x, io.MouseDelta.y); }
    else if (dragging) { const ImVec2 p = ImGui::GetWindowPos(); ImGui::SetWindowPos(ImVec2(p.x + io.MouseDelta.x, p.y + io.MouseDelta.y)); s.wasDragging = true; }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip(moved ? "Hold and drag to move this window.\nTo resize it, open the menu and drag its corner." : "Hold and drag to move this window.\nDrag the bottom-right corner or the edges to resize (the shape stays the same).");
    ImGui::SameLine();
    if (s.pinned) ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.16f, 0.45f, 0.85f, 1.0f));
    ImGui::Button(s.pinned ? "Pinned" : "Pin", ImVec2(0, bh)); if (ImGui::IsItemActivated()) s.pinned = !s.pinned;
    if (s.pinned) ImGui::PopStyleColor();
    if (ImGui::IsItemHovered()) ImGui::SetTooltip(s.pinned ? "Pinned: this window cannot be moved or resized.\nClick to unpin." : "Click to pin this window: it can no longer be moved or resized by accident.");
    const ImVec2 sq(bh, bh); const bool prog = progwin::IsProg(slot);
    if (!prog) {
    ImGui::SameLine(); ImGui::Button("<", sq); if (ImGui::IsItemActivated()) { webwin::Command c; c.type = webwin::Cmd::Back; c.slot = slot; webwin::Push(c); }   // buttons act on the press, not the release: snappier
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Back");
    ImGui::SameLine(); ImGui::Button(">", sq); if (ImGui::IsItemActivated()) { webwin::Command c; c.type = webwin::Cmd::Forward; c.slot = slot; webwin::Push(c); }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Forward");
    ImGui::SameLine(); ImGui::Button("R", sq); if (ImGui::IsItemActivated()) { webwin::Command c; c.type = webwin::Cmd::Reload; c.slot = slot; webwin::Push(c); }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Reload the page");
    }
    ImGui::SameLine();
    const float closeW = bh + kWebPad, qW = 124.0f, ibW = (bh + kWebPad) * 2 + 56.0f;
    ImGui::SetNextItemWidth((std::max)(60.0f, ImGui::GetContentRegionAvail().x - closeW - qW - ibW - kWebPad * 2));
    if (prog) {   // a program window: the name instead of the address box (read only)
        char pt[640]; snprintf(pt, sizeof pt, "%s%s", ProgViewOnly(s) ? "[view only] " : "[interactive] ", inf.title.c_str());
        ImGui::InputText("##addr", pt, sizeof pt, ImGuiInputTextFlags_ReadOnly);
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("A program from your PC, shown as a picture.\n%s", ProgViewOnly(s) ? "View only: nothing you click here reaches the program." : "Interactive: clicks and keys are passed to the program (only works with programs that accept input this way).");
        s.addrActive = false;
    } else {
    if (!ImGui::IsAnyItemActive()) strncpy_s(s.addr, inf.url.c_str(), _TRUNCATE);
    if (ImGui::InputText("##addr", s.addr, sizeof s.addr, ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll)) {
        webwin::Command c; c.type = webwin::Cmd::Navigate; c.slot = slot; c.text = webwin::NormaliseUrl(s.addr); if (!c.text.empty()) webwin::Push(c);
    }
    s.addrActive = ImGui::IsItemActive();
    }
    ImGui::SameLine();
    if (prog && !ProgViewOnly(s) && progwin::IsStoreApp(slot)) {   // caution: a Windows Store app ignores forwarded input
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.78f, 0.2f, 1.0f)); ImGui::TextUnformatted("(!)"); ImGui::PopStyleColor();
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Caution: this is a Windows Store app (Calculator, Settings...).\nThese ignore forwarded mouse and keyboard, so it stays view only.");
        ImGui::SameLine();
    }
    for (int k = 2; k <= 3; k++) {
        if (k == 3) ImGui::SameLine();
        char idb[16]; snprintf(idb, sizeof idb, "##ib%d", k);
        ImGui::Button(idb, ImVec2(bh, bh)); const ImVec2 ra = ImGui::GetItemRectMin(), rb = ImGui::GetItemRectMax();
        WebIcon(ra, rb, k == 2 ? 1 : 2, s.muted, s.vol);
        s.btnX[k - 1] = ra.x;
        if (ImGui::IsItemActivated()) { if (moved) s.panel = s.panel == k ? 0 : k; else ImGui::OpenPopup(k == 2 ? "##pvol" : "##pgear"); }
        if (ImGui::IsItemHovered()) ImGui::SetTooltip(k == 2 ? "Volume / mute for this window" : "Options (zoom and more)");
        if (!moved && ImGui::BeginPopup(k == 2 ? "##pvol" : "##pgear")) { DrawWebPanelBody(slot, s, inf, k); ImGui::EndPopup(); }
    }
    ImGui::SameLine();
    char qLabel[32]; snprintf(qLabel, sizeof qLabel, "%s %d", kWebResShort[std::clamp(s.resIdx, 0, 6)], s.fps);
    if (moved) {   // menu closed: the quality list is a small panel under the toolbar (a normal window, not a popup, so it works with the pointer capture)
        char b[48]; snprintf(b, sizeof b, "%s  v", qLabel);
        ImGui::Button(b, ImVec2(qW, 0)); if (ImGui::IsItemActivated()) s.panel = s.panel == 1 ? 0 : 1; s.btnX[0] = ImGui::GetItemRectMin().x;
    } else {
        ImGui::SetNextItemWidth(qW);
        if (ImGui::BeginCombo("##q", qLabel)) { DrawWebQualityList(slot, s, true); ImGui::EndCombo(); }
    }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Quality of this window only: %dx%d at up to %d fps.\nLower = smoother game.", inf.resW, inf.resH, inf.fps);
    ImGui::SameLine(); if (ImGui::Button("X", ImVec2(bh, bh))) closeNow = true;
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Close this window");
}
static bool webForgetAsk = false; static int webForgetTemp = -1;
static void WebProgNote(ImDrawList* dl, ImVec2 a, ImVec2 b, const std::string& note) {   // a short message over a program's picture (black picture, minimised, window closed ...)
    const float wrap = (std::max)(40.0f, b.x - a.x - 12.0f); const float th = ImGui::CalcTextSize(note.c_str(), nullptr, false, wrap).y;
    dl->AddRectFilled(a, ImVec2(b.x, (std::min)(b.y, a.y + th + 10.0f)), IM_COL32(0, 0, 0, 185));
    dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), ImVec2(a.x + 6, a.y + 5), IM_COL32(255, 205, 120, 255), note.c_str(), nullptr, wrap);
}
static void DrawWebWindows(const ImGuiIO& io) {
    const uint64_t now = GetTickCount64();
    if (isOpen) { webBlockKeys = Ex.blockKM; webBlockMouse = Ex.blockKM; webBlockPads = Ex.blockPads; webHoverMask = false; }   // (menu closed: set once per frame further down, so the flags never flicker)   // while the overlay menu is open (default: keyboard + mouse blocked, controllers not); the two small boxes top right of the menu
    if (Ex.blockKM) mousehooks::EnsureKeyboardHooks();   // installed as soon as the tickbox is on (not only on the first frame the overlay is open)
    if (Ex.blockPads) mousehooks::EnsurePadHooks();   // raw input + DirectInput hooks are only installed the first time they are needed
    if (isOpen && Ex.blockPads) mousehooks::EnsurePadHooks();
    webLiveCapture = false; webLiveKeys = false; webTopDraw.clear(); webLift.clear();
    webwin::maxOpen = webwin::kMax;   // the two limits (website windows / program windows) are checked where a window is opened; together they share the 16 places
     webwin::rememberLogins = Ex.webLogin;
    if (!isOpen) webForgetAsk = false;   // closing the overlay (F1) also closes the question
    if (webForgetTemp >= 0 && webwin::clearState.load() != 1) { WebCloseWin(webForgetTemp); webForgetTemp = -1; }   // the helper window used when no page was open
    WebAutoStartTick();
    webwin::SetLog(Ex.webLog, WebLogDir().wstring());   // log file on/off + folder (does nothing unless it changed)
    if (!webwin::Available() && webwin::OpenCount() == 0) { if (!isOpen) { webBlockKeys = false; webBlockMouse = false; webBlockPads = false; webHoverMask = false; } return; }
    int liveSlot = -1; ImVec2 livePos(-1, -1);   // menu closed: which window is under the real mouse cursor (the window with the highest open order wins)
    if (!isOpen && globals::mainWindow) {
        POINT pt{}; if (GetCursorPos(&pt) && ScreenToClient(static_cast<HWND>(globals::mainWindow), &pt)) {
            livePos = ImVec2(static_cast<float>(pt.x), static_cast<float>(pt.y)); int best = -1; const float rm = Ex.webResize ? 8.0f : 0.0f;
            for (int i = 0; i < webwin::kMax; ++i) if (webwin::Info(i).open && webWins[i].order > best && livePos.x >= webWins[i].imgMin.x - rm && livePos.x < webWins[i].imgMax.x + rm && livePos.y >= webWins[i].imgMin.y - rm && livePos.y < webWins[i].imgMax.y + rm) { best = webWins[i].order; liveSlot = i; }
        }
    }
    if (!isOpen) {   // menu closed: only what a window (its picture, its toolbar or its open panel) covers is kept from the game - decided once per frame
        bool over = false;
        if (globals::mainWindow && livePos.x >= 0) {
            const float barExtra = ImGui::GetFrameHeight() + kWebPad * 2.0f + 4.0f;
            for (int i = 0; i < webwin::kMax && !over; ++i) if (webwin::Info(i).open) {
                const WebWin& w = webWins[i]; if (w.barDrag || w.rsMask || w.mouseDown[0] || w.mouseDown[1] || w.mouseDown[2]) { over = true; break; }   // dragging / holding a button: stays blocked even if the pointer slips off
                const float top = w.imgMin.y - (w.barShown ? barExtra : 0.0f), rm = Ex.webResize ? 8.0f : 0.0f;
                if (livePos.x >= w.imgMin.x - rm && livePos.x < w.imgMax.x + rm && livePos.y >= top - rm && livePos.y < w.imgMax.y + rm) over = true;
                else if (w.barShown && w.panel && livePos.x >= w.pMin.x && livePos.x < w.pMax.x && livePos.y >= w.pMin.y && livePos.y < w.pMax.y) over = true;
            }
        }
        const bool hk = over && Ex.webHoverKeys, hp = over && Ex.webHoverPads;
        if (hk) mousehooks::EnsureKeyboardHooks(); if (hp) mousehooks::EnsurePadHooks();
        webBlockKeys = hk; webBlockMouse = hk; webBlockPads = hp; webHoverMask = hk;   // webHoverMask: the pointer really is over a browser / program window right now
    }
    for (int slot = 0; slot < webwin::kMax; ++slot) {
        const auto inf = webwin::Info(slot); WebWin& s = webWins[slot];
        if (!inf.open) { if (s.order) s = WebWin{}; continue; }
        if (!s.order) { s.order = ++webOrderCounter; s.resIdx = Ex.webRes; s.fps = Ex.webFps; }
        const float aspect = inf.resH > 0 ? static_cast<float>(inf.resW) / inf.resH : 1.78f;
        if (!s.placed) { WebDefaultPlace(slot, io.DisplaySize, aspect); s.placed = true; WebSetImageRect(s, aspect); }
        std::string progNote;
        if (progwin::IsProg(slot)) {   // a program window can change shape when the program's own window is resized: keep the picture's shape right (also while the menu is closed)
            const float iw0 = s.imgMax.x - s.imgMin.x, nh = iw0 / aspect;
            if (iw0 > 1 && std::fabs((s.imgMax.y - s.imgMin.y) - nh) > 0.5f) { s.imgMax.y = s.imgMin.y + nh; s.h = nh + WebToolbarExtraH(); }
            if (inf.status == 2) progNote = inf.error; else if (!inf.stage.empty() && inf.stage != "Showing") progNote = inf.stage;
        }
        webtex::Want(slot, now);
        const bool ready = webtex::Ready(slot);
        if (!isOpen) {   // click-through: the picture only
            ImDrawList* d = Ex.webLayer == 0 ? ImGui::GetBackgroundDrawList() : ImGui::GetForegroundDrawList();   // Background = behind the mod's tiles / messages; Foreground = drawn in order (after the tiles, before messages); Top = drawn last (below)
            auto paint = [slot, ready, a = s.imgMin, b = s.imgMax, progNote](ImDrawList* dl) {
                if (ready) dl->AddImage(static_cast<ImTextureID>(webtex::Id(slot)), a, b); else dl->AddRectFilled(a, b, IM_COL32(15, 15, 15, 230));
                if (!progNote.empty()) WebProgNote(dl, a, b, progNote);
                dl->AddRect(a, b, IM_COL32(255, 255, 255, 60)); };
            if (Ex.webLayer == 2) webTopDraw.push_back([paint] { paint(ImGui::GetForegroundDrawList()); }); else paint(d);
            if (Ex.webLive) {
                const float bh = ImGui::GetFrameHeight(), barH = bh + kWebPad * 2, iw = s.imgMax.x - s.imgMin.x, ih = s.imgMax.y - s.imgMin.y;
                const bool above = s.imgMin.y - barH >= 0;
                const ImVec2 barPos(s.imgMin.x, above ? s.imgMin.y - barH : s.imgMin.y), barMax(barPos.x + iw, barPos.y + barH);
                auto inRect = [&](ImVec2 a, ImVec2 b) { return livePos.x >= a.x && livePos.x < b.x && livePos.y >= a.y && livePos.y < b.y; };
                // ---- resizing from any edge or corner (outside the picture 8 px, inside 3 px; the top edge is the toolbar's top)
                const float topY = (s.barShown && above) ? barPos.y : s.imgMin.y;
                int edge = 0;
                if (Ex.webResize && !s.pinned && slot == liveSlot && s.rsMask == 0) {
                    const float out = 8, in = 3, cor = 10;
                    const bool nearL = livePos.x < s.imgMin.x + in, nearR = livePos.x >= s.imgMax.x - in, nearT = livePos.y < topY + in, nearB = livePos.y >= s.imgMax.y - in;
                    if (nearL) edge |= 1; if (nearR) edge |= 2; if (nearT) edge |= 4; if (nearB) edge |= 8;
                    if (livePos.x < s.imgMin.x + cor && livePos.y >= s.imgMax.y - cor) edge |= 1 | 8;
                    if (livePos.x >= s.imgMax.x - cor && livePos.y >= s.imgMax.y - cor) edge |= 2 | 8;
                    if (livePos.x < s.imgMin.x + cor && livePos.y < topY + cor) edge |= 1 | 4;
                    if (livePos.x >= s.imgMax.x - cor && livePos.y < topY + cor) edge |= 2 | 4;
                    if (livePos.x < s.imgMin.x - out || livePos.x >= s.imgMax.x + out || livePos.y < topY - out || livePos.y >= s.imgMax.y + out) edge = 0;
                    if (s.panel && inRect(s.pMin, s.pMax)) edge = 0;
                }
                const bool inPanel = s.barShown && s.panel && inRect(s.pMin, s.pMax);
                const bool inBar = s.barShown && (inRect(barPos, barMax) || inPanel) && edge == 0;
                const bool hov = slot == liveSlot && !inBar && edge == 0 && s.rsMask == 0;
                if (edge && ImGui::IsMouseClicked(0)) { s.rsMask = edge; s.rsMin = s.imgMin; s.rsMax = s.imgMax; s.rsMouse = livePos; }
                if (s.rsMask) {
                    if (!ImGui::IsMouseDown(0)) { s.rsMask = 0; if (Ex.webRemember) WebStorePos(slot, s.x, s.y, s.w); }
                    else {
                        const float dx = livePos.x - s.rsMouse.x, dy = livePos.y - s.rsMouse.y, aw0 = s.rsMax.x - s.rsMin.x, ah0 = s.rsMax.y - s.rsMin.y;
                        const int hm = s.rsMask & 3, vm = s.rsMask & 12;
                        const float wx = aw0 + ((hm & 2) ? dx : (hm & 1) ? -dx : 0.0f), wy = (ah0 + ((vm & 8) ? dy : (vm & 4) ? -dy : 0.0f)) * aspect;
                        float w1 = (hm && vm) ? (std::max)(wx, wy) : hm ? wx : wy;
                        w1 = std::clamp(w1, 232.0f, (std::max)(240.0f, io.DisplaySize.x * 0.95f - kWebPad * 2));
                        const float h1 = w1 / aspect, nx = (hm & 1) ? s.rsMax.x - w1 : s.rsMin.x, ny = (vm & 4) ? s.rsMax.y - h1 : s.rsMin.y;
                        s.imgMin = ImVec2(nx, ny); s.imgMax = ImVec2(nx + w1, ny + h1);
                        s.x = nx - kWebPad; s.y = ny - kWebPad * 2 - bh; s.w = w1 + kWebPad * 2; s.h = h1 + WebToolbarExtraH();
                    }
                }
                const int showEdge = s.rsMask ? s.rsMask : edge;
                if (showEdge) {   // highlight what will be dragged
                    ImDrawList* fg = ImGui::GetForegroundDrawList(); const ImU32 col = IM_COL32(80, 160, 255, 230);
                    const float x0 = s.imgMin.x, x1 = s.imgMax.x, y0 = (s.barShown && above) ? s.imgMin.y - barH : s.imgMin.y, y1 = s.imgMax.y;
                    if (showEdge & 1) fg->AddLine(ImVec2(x0, y0), ImVec2(x0, y1), col, 3.0f); if (showEdge & 2) fg->AddLine(ImVec2(x1, y0), ImVec2(x1, y1), col, 3.0f);
                    if (showEdge & 4) fg->AddLine(ImVec2(x0, y0), ImVec2(x1, y0), col, 3.0f); if (showEdge & 8) fg->AddLine(ImVec2(x0, y1), ImVec2(x1, y1), col, 3.0f);
                }
                const bool popup = false;
                if (Ex.webBar) {   // toolbar appears while the pointer is on the window and goes away after the chosen time
                    const bool keep = s.barDrag || s.addrActive || s.rsMask != 0;
                    if (slot == liveSlot || inBar || keep) { s.barUntil = now + static_cast<uint64_t>(kWebBarHoldSecs[std::clamp(Ex.webBarHold, 0, 5)] * 1000.0f); s.barShown = true; }
                    else if (now >= s.barUntil) s.barShown = false;
                } else { s.barShown = false; s.barDrag = false; s.addrActive = false; }
                if (!s.barShown || (!inBar && !(s.panel && ImGui::IsMouseDown(0)))) s.panel = 0;   // the quality list closes when the pointer leaves it
                WebForwardInput(slot, ImGui::GetIO(), hov, livePos);
                if (hov || inBar || edge || s.rsMask) { if (Ex.webLayer >= 1) {   // Foreground / Top: the toolbar and its panels sit above the tiles, so the pointer arrow must too (a tiny see-through window that takes no input)
                        ImGui::SetNextWindowPos(livePos, ImGuiCond_Always); ImGui::SetNextWindowSize(ImVec2(24, 24), ImGuiCond_Always);
                        if (ImGui::Begin("##webcursor", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoFocusOnAppearing)) {
                            ImDrawList* wd = ImGui::GetWindowDrawList(); const ImVec2 c = livePos; wd->AddTriangleFilled(c, ImVec2(c.x + 11, c.y + 15), ImVec2(c.x + 3, c.y + 12), IM_COL32(255, 255, 255, 240)); wd->AddTriangle(c, ImVec2(c.x + 11, c.y + 15), ImVec2(c.x + 3, c.y + 12), IM_COL32(0, 0, 0, 255));
                        }
                        ImGui::End(); webLift.push_back("##webcursor");
                    } else { ImDrawList* fg = ImGui::GetForegroundDrawList(); const ImVec2 c = livePos; fg->AddTriangleFilled(c, ImVec2(c.x + 11, c.y + 15), ImVec2(c.x + 3, c.y + 12), IM_COL32(255, 255, 255, 240)); fg->AddTriangle(c, ImVec2(c.x + 11, c.y + 15), ImVec2(c.x + 3, c.y + 12), IM_COL32(0, 0, 0, 255)); } }
                if (hov || inBar || popup || edge || s.rsMask || s.mouseDown[0] || s.mouseDown[1] || s.mouseDown[2] || s.barDrag) webLiveCapture = true;
                if (s.kbFocus) { webLiveKeys = true; if (Ex.webLayer == 2) webTopDraw.push_back([a = s.imgMin, b = s.imgMax] { ImGui::GetForegroundDrawList()->AddRect(a, b, IM_COL32(80, 160, 255, 200)); }); else d->AddRect(s.imgMin, s.imgMax, IM_COL32(80, 160, 255, 200)); }
                if (s.barShown) {
                    if (io.WantTextInput || s.addrActive) webLiveKeys = true;
                    ImGui::SetNextWindowPos(barPos, ImGuiCond_Always); ImGui::SetNextWindowSize(ImVec2(iw, barH), ImGuiCond_Always);
                    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(kWebPad, kWebPad)); ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(kWebPad, kWebPad)); ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
                    char bt[64]; snprintf(bt, sizeof bt, "Toolbar %d##webbar%d", slot + 1, slot);
                    bool closeBar = false; ImVec2 mv(0, 0);
                    if (ImGui::Begin(bt, nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoFocusOnAppearing)) DrawWebToolbar(slot, s, inf, io, closeBar, &mv);
                    ImGui::End(); if (Ex.webLayer >= 1) webLift.push_back(bt);
                    if (s.panel) {
                        const float pw = s.pMax.x - s.pMin.x > 10 ? s.pMax.x - s.pMin.x : 170.0f;
                        ImGui::SetNextWindowPos(ImVec2(std::clamp(s.btnX[s.panel - 1], 0.0f, (std::max)(0.0f, io.DisplaySize.x - pw)), barMax.y), ImGuiCond_Always);
                        if (ImGui::Begin("Quality list##webq", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoFocusOnAppearing)) {
                            DrawWebPanelBody(slot, s, inf, s.panel); s.pMin = ImGui::GetWindowPos(); s.pMax = ImVec2(s.pMin.x + ImGui::GetWindowSize().x, s.pMin.y + ImGui::GetWindowSize().y);
                        }
                        ImGui::End(); if (Ex.webLayer >= 1) webLift.push_back("Quality list##webq");
                    }
                    ImGui::PopStyleVar(3);
                    if (mv.x != 0 || mv.y != 0) {   // dragged with the menu closed: move the picture (and the menu window's remembered place) by the same amount, kept on screen
                        const float nx = std::clamp(s.imgMin.x + mv.x, 0.0f, (std::max)(0.0f, io.DisplaySize.x - 60.0f)), ny = std::clamp(s.imgMin.y + mv.y, barH, (std::max)(barH, io.DisplaySize.y - 40.0f));
                        const float dx = nx - s.imgMin.x, dy = ny - s.imgMin.y;
                        s.imgMin.x += dx; s.imgMax.x += dx; s.imgMin.y += dy; s.imgMax.y += dy; s.x += dx; s.y += dy; s.wasDragging = true;
                    }
                    if (s.wasDragging && !ImGui::IsMouseDown(0)) { s.wasDragging = false; if (Ex.webRemember) WebStorePos(slot, s.x, s.y, s.w); }
                    if (closeBar) { WebCloseWin(slot); continue; }
                }
            } else { for (bool& b : s.mouseDown) b = false; s.kbFocus = false; }
            continue;
        }
        WebAspect asp{aspect, kWebPad * 2, WebToolbarExtraH()};
        ImGui::SetNextWindowPos(ImVec2(s.x, s.y), ImGuiCond_Appearing); ImGui::SetNextWindowSize(ImVec2(s.w, s.h), ImGuiCond_Appearing);
        ImGui::SetNextWindowSizeConstraints(ImVec2(240, 0), ImVec2(io.DisplaySize.x * 0.95f, io.DisplaySize.y * 0.95f), WebAspectCallback, &asp);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(kWebPad, kWebPad)); ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(kWebPad, kWebPad));
        char title[64]; snprintf(title, sizeof title, "Window %d##webwin%d", slot + 1, slot);
        const ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoMove | (s.pinned ? ImGuiWindowFlags_NoResize : 0);
        bool closeNow = false;
        if (ImGui::Begin(title, nullptr, flags)) {
            DrawWebToolbar(slot, s, inf, io, closeNow, nullptr);
            const ImVec2 avail = ImGui::GetContentRegionAvail();
            const ImVec2 sz(avail.x, avail.x / aspect);
            const ImVec2 p0 = ImGui::GetCursorScreenPos();
            ImGui::InvisibleButton("##page", sz, ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight | ImGuiButtonFlags_MouseButtonMiddle);
            const bool hovered = ImGui::IsItemHovered();
            s.imgMin = p0; s.imgMax = ImVec2(p0.x + sz.x, p0.y + sz.y);
            ImDrawList* d = ImGui::GetWindowDrawList();
            if (ready) { d->AddImage(static_cast<ImTextureID>(webtex::Id(slot)), s.imgMin, s.imgMax); if (!progNote.empty()) WebProgNote(d, s.imgMin, s.imgMax, progNote); }
            else {
                d->AddRectFilled(s.imgMin, s.imgMax, IM_COL32(15, 15, 15, 255));
                const std::string msg = inf.status == 2 ? inf.error : (inf.stage.empty() ? std::string("Loading...") : inf.stage);
                const ImVec2 ts = ImGui::CalcTextSize(msg.c_str(), nullptr, false, sz.x - 16);
                ImGui::SetCursorScreenPos(ImVec2(p0.x + 8, p0.y + (std::max)(8.0f, (sz.y - ts.y) * 0.5f)));
                ImGui::PushTextWrapPos(p0.x + sz.x - 8); ImGui::TextColored(inf.status == 2 ? ImVec4(1, 0.6f, 0.3f, 1) : ImVec4(0.7f, 0.7f, 0.7f, 1), "%s", msg.c_str()); ImGui::PopTextWrapPos();
            }
            if (s.kbFocus) d->AddRect(s.imgMin, s.imgMax, IM_COL32(80, 160, 255, 200));
            WebForwardInput(slot, io, hovered, io.MousePos);
            const ImVec2 wp = ImGui::GetWindowPos(), ws = ImGui::GetWindowSize();
            s.x = wp.x; s.y = wp.y; s.w = ws.x; s.h = ws.y;
            if (s.wasDragging && !ImGui::IsMouseDown(0)) { s.wasDragging = false; if (Ex.webRemember) WebStorePos(slot, s.x, s.y, s.w); }
        }
        ImGui::End(); ImGui::PopStyleVar(2); if (Ex.webLayer >= 1) webLift.push_back(title);
        if (closeNow) WebCloseWin(slot);
    }
}

// ---------------------------------------------------------------- programs in windows (the capture itself is in ProgWindows.h)
static bool ProgContains(const std::string& text, const char* filter) {
    if (!*filter) return true;
    std::string a = text, b = filter; for (auto& c : a) c = static_cast<char>(tolower(static_cast<unsigned char>(c))); for (auto& c : b) c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
    return a.find(b) != std::string::npos;
}
static void ProgPlaceNew(int slot) {   // a new program window: view only (its own tickbox starts ON), quality from the defaults for new windows (frame rate at most 15: a program picture costs more than a page's)
    WebWin& s = webWins[slot]; s = WebWin{}; s.resIdx = Ex.webRes; s.fps = (std::min)(Ex.webFps, 15); s.order = ++webOrderCounter; s.viewOnly = true; s.placed = false;
    int w, h, f; WebResolveQuality(s, w, h, f); progwin::SetQuality(slot, w, h, f);
}
static void ProgQuality(int& w, int& h, int& f) { WebWin t; t.resIdx = Ex.webRes; t.fps = (std::min)(Ex.webFps, 15); WebResolveQuality(t, w, h, f); }
static void ProgNoSlot() { Notify("Windows", "No free program window (limit reached). Close one first, or allow more in the Websites & Programs tab.", 3.5); }
static void ProgOpenRunning(const progwin::Running& r) {
    if (WebCountKind(true) >= (std::min)(Ex.progMax, webwin::kMax)) { ProgNoSlot(); return; }
    int w, h, f; ProgQuality(w, h, f);
    const int slot = progwin::OpenRunning(r.hwnd, r.title, w, h, f); if (slot < 0) { ProgNoSlot(); return; }
    ProgPlaceNew(slot);
}
static void ProgLaunch(const std::wstring& path, const std::string& name) {
    if (WebCountKind(true) >= (std::min)(Ex.progMax, webwin::kMax)) { ProgNoSlot(); return; }
    int w, h, f; ProgQuality(w, h, f);
    const int slot = progwin::OpenLaunch(path, name, w, h, f); if (slot < 0) { ProgNoSlot(); return; }
    ProgPlaceNew(slot);
}
static void ProgFinishedPick() {   // the file chooser of "Browse for a program" finished
    const int st = pickState.load(); if ((st != 2 && st != 3) || pickKind != 13) return;
    std::wstring chosen; { std::lock_guard lock(pickMutex); chosen = pickResult; }
    pickState = 0;
    if (st == 2 && !chosen.empty()) ProgLaunch(chosen, Utf8(std::filesystem::path(chosen).stem().wstring()));
}
static void DrawProgramsDropdown() {   // right of the site list
    ImGui::SetNextItemWidth(260);
    const bool open = ImGui::BeginCombo("##prog", "Choose a program...", ImGuiComboFlags_HeightLarge);
    if (!open && ImGui::IsItemHovered()) ImGui::SetTooltip("Show a program from your PC in a window on top of the game.\nOnly a picture of the program is shown: the program is not changed and nothing leaves your PC.\n'Running now' = windows open on your desktop (press Scan to refresh), 'Installed' = programs from your Start Menu, or Browse for any .exe.\nIf you stream or record the game with the overlay, viewers see these windows too.");
    if (!open) return;
    if (ImGui::IsWindowAppearing()) { progwin::ScanRunning(); if (progwin::installedState.load() == 0) progwin::ScanInstalled(); }
    ImGui::TextUnformatted("Running now"); ImGui::SameLine();
    if (ImGui::SmallButton("Scan##progscan")) progwin::ScanRunning();
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Looks at the windows that are open on your desktop right now (takes a moment, nothing else is searched).");
    if (progwin::running.empty()) ImGui::TextDisabled("No program windows found. Open one on your desktop, then press Scan.");
    for (size_t i = 0; i < progwin::running.size(); ++i) {
        const auto& r = progwin::running[i]; char label[400]; snprintf(label, sizeof label, "%s  -  %s%s##run%zu", r.exeName.empty() ? "(program)" : r.exeName.c_str(), r.title.c_str(), r.minimized ? "  (minimised: restore it first)" : "", i);
        if (ImGui::Selectable(label)) ProgOpenRunning(r);
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Show this program's window here.");
    }
    ImGui::Separator();
    ImGui::TextUnformatted("Installed (Start Menu)"); ImGui::SameLine();
    if (ImGui::SmallButton("Refresh##proginst")) progwin::ScanInstalled();
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Reads the shortcuts of your Start Menu again.");
    ImGui::SetNextItemWidth(-1); ImGui::InputTextWithHint("##progfilter", "Search installed programs...", progSearch, sizeof progSearch);
    if (progwin::installedState.load() == 1) ImGui::TextDisabled("Looking...");
    {
        std::lock_guard lock(progwin::instMtx); bool any = false;
        for (size_t i = 0; i < progwin::installed.size(); ++i) {
            const auto& it = progwin::installed[i]; if (!ProgContains(it.name, progSearch)) continue; any = true;
            char label[300]; snprintf(label, sizeof label, "%s##inst%zu", it.name.c_str(), i);
            if (ImGui::Selectable(label)) { const std::wstring lnk = it.lnk; const std::string nm = it.name; ProgLaunch(lnk, nm); progSearch[0] = 0; }
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("Starts the program, then shows its window here.");
        }
        if (!any && progwin::installedState.load() != 1) ImGui::TextDisabled("Nothing found in the Start Menu list.");
    }
    ImGui::Separator();
    if (ImGui::Button("Browse for a program (.exe)...##progbrowse") && pickState.load() != 1) { PickAsync(13, std::wstring()); ImGui::CloseCurrentPopup(); }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Pick any program file on your PC: it is started and its window is shown here.");
    ImGui::EndCombo();
}
static void DrawProgramsMode() {
    ImGui::SetNextItemWidth(ImGui::CalcTextSize(kProgModeNames[1]).x + ImGui::GetStyle().FramePadding.x * 2 + ImGui::GetFrameHeight() + 8);
    if (ImGui::BeginCombo("Programs: mouse and keyboard##progmode", kProgModeNames[std::clamp(Ex.webProgMode, 0, 2)])) {
        for (int m = 0; m < 3; ++m) { if (ImGui::Selectable(kProgModeNames[m], Ex.webProgMode == m)) { Ex.webProgMode = m; SaveAllSettings(); } if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", kProgModeInfo[m]); }
        ImGui::EndCombo();
    }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Whether program windows (the dropdown above) only show a picture or also pass your mouse and keyboard to the program.\n%s", kProgModeInfo[std::clamp(Ex.webProgMode, 0, 2)]);
    ImGui::SameLine(); if (ImGui::SmallButton("Reset##progmode")) { Ex.webProgMode = 1; SaveAllSettings(); }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Back to 'Each window decides'.");
    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
    ImGui::TextWrapped("Programs shown here are part of the overlay picture: if you stream or record the game with the overlay, viewers see them too. Some programs (games, video players, some browsers) cannot be copied this way and show black.");
    ImGui::PopStyleColor();
}

static bool WebSiteMatches(const WebSite& site, const char* filter) {
    if (!*filter) return true;
    std::string a = site.name, b = filter; for (auto& c : a) c = static_cast<char>(tolower(static_cast<unsigned char>(c))); for (auto& c : b) c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
    return a.find(b) != std::string::npos;
}
// The one thing a user may need to do: install Microsoft's free browser component. Shown on top of the first tab while it is missing, and on the Setup tab.
static bool DrawWebSetupBanner() {
    if (!webwin::Available()) {
        ImGui::TextColored(ImVec4(1, 0.7f, 0.3f, 1), "This copy of the mod was built without browser support.");
        ImGui::TextWrapped("Download the latest version of the mod. (Whoever builds the mod: build-release.ps1 fetches the needed package by itself; if that download failed, run it again with internet access.)");
        return false;
    }
    const int st = webwin::installState.load();
    if (webwin::RuntimeInstalled() && st != 1 && st != 2) {
        if (st == 3) ImGui::TextColored(ImVec4(0.5f, 1, 0.5f, 1), "Browser component installed. You can open a window now.");
        return true;
    }
    ImGui::TextColored(ImVec4(1, 0.7f, 0.3f, 1), "One step needed: the browser component is not installed on this PC.");
    ImGui::TextWrapped("It is Microsoft's free \"Edge WebView2 Runtime\" (about 2 MB to download). Click the button, wait a minute, then open a window. No restart of the game is needed.");
    if (st == 1) ImGui::TextDisabled("Downloading...");
    else if (st == 2) ImGui::TextDisabled("Installing... (if Windows asks for permission, say Yes)");
    else {
        if (ImGui::Button("Install browser component")) webwin::InstallRuntime();
        if (st == 4) ImGui::TextColored(ImVec4(1, 0.5f, 0.4f, 1), "That did not work. Check your internet connection and try again, or install \"WebView2 Runtime\" from Microsoft's website (search: Microsoft Edge WebView2 download).");
    }
    return false;
}
static std::string webLogStatus;
static void DrawWebLogBox() {
    if (const int st = pickState.load(); (st == 2 || st == 3) && pickKind == 12) {
        std::wstring chosen; { std::lock_guard lock(pickMutex); chosen = pickResult; }
        if (st == 2 && !chosen.empty()) { Ex.webLogDir = Utf8(chosen); SaveAllSettings(); webLogStatus = "The log file will now be written in: " + Utf8(chosen); }
        pickState = 0;
    }
    XCheck("Save a log file of the browser windows", Ex.webLog,
        "Default OFF. Writes t8web.log: one short line per step (engine started, page created, picture taken, errors). No pages, passwords or addresses you visit are written.\n"
        "Turn it on BEFORE opening a window, play, then send me the file. A new log starts each time the browser engine starts."); LwHere(14, Ex.webLog);
    const auto file = WebLogDir() / "t8web.log";
    ImGui::TextDisabled("Log file: %s", Utf8(file.wstring()).c_str());
    const bool picking = pickState.load() == 1;
    ImGui::BeginDisabled(picking);
    if (ImGui::Button("Choose folder...##weblog")) PickAsync(12, WebLogDir().wstring());
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Choose the folder the log file is written to.");
    ImGui::SameLine();
    ImGui::BeginDisabled(Ex.webLogDir.empty());
    if (ImGui::Button("Use default folder##weblog")) { Ex.webLogDir.clear(); SaveAllSettings(); webLogStatus = "The log file is back next to the settings."; }
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Puts the log file back next to your settings file.");
    ImGui::SameLine();
    if (ImGui::Button("Open folder##weblog")) { std::error_code ec; std::filesystem::create_directories(WebLogDir(), ec); const auto d = WebLogDir().wstring(); if (!d.empty()) ShellExecuteW(nullptr, L"open", d.c_str(), nullptr, nullptr, SW_SHOWNORMAL); }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Opens the folder in Windows Explorer.");
    ImGui::SameLine();
    if (ImGui::Button("Delete log##weblog")) { std::error_code ec; std::filesystem::remove(file, ec); webLogStatus = "Log file deleted."; }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Deletes the log file. It is created again while the tickbox is on.");
    if (!webLogStatus.empty()) ImGui::TextDisabled("%s", webLogStatus.c_str());
}
static void DrawWebSetupHelp() {
    DrawWebSetupBanner();
    if (webwin::Available() && webwin::RuntimeInstalled()) ImGui::TextWrapped("The browser component is installed. Nothing else to set up.");
}
// ---------------------------------------------------------------- layouts (saved sets of windows: site, quality, place on screen)
struct WebLayoutWin { std::string url; int res = 3, fps = 30; float fx = 0, fy = 0, fw = 0.22f; };   // place as a fraction of the screen
struct WebLayout { std::string name; std::vector<WebLayoutWin> wins; };
static std::vector<WebLayout> webLayouts; static bool webLayoutsLoaded = false; static char webLayoutNameBuf[64] = {};
static std::filesystem::path WebLayoutPath() { const auto d = SettingsDir(); return d.empty() ? std::filesystem::path() : d / "web_layouts.txt"; }
static void WebLayoutsLoad() {
    if (webLayoutsLoaded) return; webLayoutsLoaded = true; webLayouts.clear();
    const auto path = WebLayoutPath(); if (path.empty()) return;
    std::ifstream in(path); std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        std::vector<std::string> f; size_t p = 0; while (true) { const size_t q = line.find('\t', p); f.push_back(line.substr(p, q == std::string::npos ? q : q - p)); if (q == std::string::npos) break; p = q + 1; }
        if (f.size() < 7 || f[0].empty()) continue;
        WebLayout l; l.name = f[0];
        for (size_t i = 1; i + 5 < f.size() && l.wins.size() < static_cast<size_t>(webwin::kMax); i += 6) {
            WebLayoutWin w; w.url = f[i]; w.res = std::clamp(atoi(f[i + 1].c_str()), 0, 6); w.fps = std::clamp(atoi(f[i + 2].c_str()), 1, 60);
            w.fx = static_cast<float>(atof(f[i + 3].c_str())); w.fy = static_cast<float>(atof(f[i + 4].c_str())); w.fw = static_cast<float>(atof(f[i + 5].c_str()));
            if (!w.url.empty()) l.wins.push_back(w);
        }
        if (!l.wins.empty()) webLayouts.push_back(l);
    }
}
static void WebLayoutsSave() {
    const auto path = WebLayoutPath(); if (path.empty()) return;
    std::ofstream out(path, std::ios::trunc);
    for (const auto& l : webLayouts) {
        out << l.name;
        for (const auto& w : l.wins) { char b[96]; snprintf(b, sizeof b, "\t%d\t%d\t%.5f\t%.5f\t%.5f", w.res, w.fps, w.fx, w.fy, w.fw); std::string u = w.url; for (char& c : u) if (c == '\t' || c == '\n' || c == '\r') c = ' '; out << "\t" << u << b; }   // the address is written whole (a long address used to be cut and the saved layout was damaged)
        out << "\n";
    }
}
static int WebFindLayout(const std::string& name) { for (size_t i = 0; i < webLayouts.size(); ++i) if (webLayouts[i].name == name) return static_cast<int>(i); return -1; }
static bool WebSaveCurrentAsLayout(std::string name) {   // the windows that are open right now, with their place on screen
    for (auto& c : name) if (c == '\t' || c == '\n' || c == '\r') c = ' ';
    while (!name.empty() && name.back() == ' ') name.pop_back();
    if (name.empty()) return false;
    const ImVec2 disp = ImGui::GetIO().DisplaySize; if (disp.x < 100 || disp.y < 100) return false;
    WebLayout l; l.name = name;
    for (int slot = 0; slot < webwin::kMax; ++slot) {
        const auto inf = webwin::Info(slot); if (!inf.open || !webWins[slot].placed || progwin::IsProg(slot)) continue;   // (program windows are not part of layouts)
        const WebWin& s = webWins[slot]; WebLayoutWin w; w.url = inf.url; w.res = s.resIdx; w.fps = s.fps; w.fx = s.x / disp.x; w.fy = s.y / disp.y; w.fw = s.w / disp.x;
        for (auto& c : w.url) if (c == '\t' || c == '\n') c = ' ';
        l.wins.push_back(w);
    }
    if (l.wins.empty()) return false;
    WebLayoutsLoad();
    const int at = WebFindLayout(name); if (at >= 0) webLayouts[at] = l; else webLayouts.push_back(l);
    WebLayoutsSave(); return true;
}
static void WebCloseAll() { for (int i = 0; i < webwin::kMax; ++i) if (webwin::Info(i).open) WebCloseWin(i); }
static bool WebApplyLayout(const std::string& name) {   // closes the open windows first
    WebLayoutsLoad(); const int at = WebFindLayout(name); if (at < 0) return false;
    if (!webwin::Available()) return false;
    WebCloseAll();
    const ImVec2 disp = ImGui::GetIO().DisplaySize;
    for (const auto& w : webLayouts[at].wins) { const float rect[3] = {w.fx * disp.x, w.fy * disp.y, w.fw * disp.x}; if (WebOpen(w.url, w.res, w.fps, rect) < 0) break; }
    return true;
}
static void WebToggleLayout() {   // the hotkey: windows open -> close them all; none open -> open the chosen layout
    if (webwin::OpenCount() > 0) { WebCloseAll(); Notify("WINDOWS OFF", "Browser windows closed.", 2.5); return; }
    if (!webwin::Available() || !webwin::RuntimeInstalled()) { Notify("WINDOWS", "The browser component is not installed. Open the WINDOWS section.", 4); return; }
    if (Ex.webLayout.empty() || !WebApplyLayout(Ex.webLayout)) { Notify("WINDOWS", "No saved layout chosen. Save one in WINDOWS > Layouts.", 4); return; }
    Notify("WINDOWS ON", ("Layout: " + Ex.webLayout).c_str(), 2.5);
}
static void WebAutoStartTick() {   // once, a few seconds after the game loaded (when the box is ticked)
    static uint64_t first = 0; static bool done = false; if (done) return;
    const uint64_t now = GetTickCount64(); if (!first) first = now; if (now - first < 8000) return;
    done = true;
    if (Ex.webAutoStart && !Ex.webLayout.empty() && webwin::Available() && webwin::RuntimeInstalled() && webwin::OpenCount() == 0) WebApplyLayout(Ex.webLayout);
}

static bool WebCheck(const char* label, bool& v, const char* tip) {
    const bool ch = ImGui::Checkbox(label, &v); if (ch) SaveAllSettings();
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", tip);
    return ch;
}
static int WebCountKind(bool prog) { int n = 0; for (int i = 0; i < webwin::kMax; ++i) if (webwin::Info(i).open && progwin::IsProg(i) == prog) ++n; return n; }
static void DrawMaxWindowsCombo(const char* label, int& value, const char* tip) {   // 2 to 16, default 8
    ImGui::SetNextItemWidth(ImGui::CalcTextSize("16 windows").x + ImGui::GetStyle().FramePadding.x * 2 + ImGui::GetFrameHeight() + 8);
    char cur[24]; snprintf(cur, sizeof cur, "%d windows", value);
    if (ImGui::BeginCombo(label, cur)) {
        for (int n = 2; n <= 16; n += 2) { char l[24]; snprintf(l, sizeof l, "%d windows", n); if (ImGui::Selectable(l, value == n)) { value = n; SaveAllSettings(); } }
        ImGui::EndCombo();
    }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", tip);
}
static void DrawOpenWindowItem(int slot) {   // one line block per open window (website or program), with its quality and a close button
    const auto inf = webwin::Info(slot); if (!inf.open) return;
    WebWin& s = webWins[slot]; ImGui::PushID(slot);
    ImGui::Text("Window %d: %s", slot + 1, inf.title.c_str());
    const bool prog = progwin::IsProg(slot);
    if (prog) { ImGui::SameLine(); ImGui::TextDisabled(ProgViewOnly(s) ? "(view only)" : "(interactive)"); }
    ImGui::TextDisabled("%dx%d, up to %d fps", inf.resW, inf.resH, inf.fps);
    if (inf.status == 2) ImGui::TextColored(ImVec4(1, 0.6f, 0.3f, 1), "%s", inf.error.c_str()); else if (!inf.stage.empty() && inf.stage != "Showing") ImGui::TextDisabled("%s", inf.stage.c_str());
    if (inf.shownFps > 0) { ImGui::SameLine(); ImGui::TextDisabled("(showing %.0f fps, %.0f ms per picture)", inf.shownFps, inf.capMs); }
    if (prog && Ex.webProgMode == 1) { bool vo = s.viewOnly; if (ImGui::Checkbox("View only", &vo)) s.viewOnly = vo; if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", kProgViewOnlyInfo); }
    if (WebQualityPicker(s.resIdx, s.fps)) WebApplyQuality(slot);
    if (ImGui::Button("Close this window")) WebCloseWin(slot);
    ImGui::PopID(); ImGui::Separator();
}
static void DrawWindowsPage() {
    DrawTabPresets(5);
    if (!ImGui::BeginTabBar("WindowsTabs")) return;
    if (ImGui::BeginTabItem("Websites & Programs")) {
        if (!webwin::Available() || !webwin::RuntimeInstalled() || webwin::installState.load() >= 1) { DrawWebSetupBanner(); ImGui::Separator(); }
        if (ImGui::CollapsingHeader("ALL WINDOWS  -  mouse, keyboard and toolbar (websites and programs)", ImGuiTreeNodeFlags_DefaultOpen)) {
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("These options apply to every window you open, website or program:\nhow the game is kept from clicks under a window, using windows while the menu is closed, the toolbar and resizing.");
            ImGui::Spacing();
            ImGui::Spacing();
            WebCheck("Stop game clicks / keys under a window (menu closed)", Ex.webHoverKeys, "Default ON. With the menu closed, whatever part of the game screen a browser window (or its toolbar) covers cannot be clicked, scrolled or typed into: the game does not see your mouse or keyboard while your pointer is on the window.\nMove the pointer off the window and the game gets everything back straight away. The rest of the game is never blocked.\n(The top-right box 'Block game keyboard + mouse' is different: that one is for when the overlay menu itself is open.)");
            ImGui::Spacing();
            WebCheck("Block game controllers while pointer is over a window", Ex.webHoverPads, "Default OFF. Also hides the game controller from the game while the pointer is on a browser window.");
            ImGui::Spacing();
            WebCheck("Use windows with mouse + keyboard while overlay is closed", Ex.webLive, "Default ON. With the menu closed, point at a window and click it to use the page (a small arrow shows the pointer). A clicked window keeps the keyboard (blue outline); click outside to give it back.\nOFF: with the menu closed the windows are only pictures.");
            ImGui::Spacing();
            WebCheck("Show the toolbar when the pointer is on a window (overlay closed)", Ex.webBar, "Default ON. With the menu closed, point at a window and its toolbar (Move, back, reload, address, quality, close) pops up above it so you can drag the window, change the page or close it, without opening the menu.\nOFF: with the menu closed the windows have no toolbar (use the menu to move them).");
            ImGui::BeginDisabled(!Ex.webBar);
            ImGui::SetNextItemWidth(ImGui::CalcTextSize("30 seconds").x + ImGui::GetStyle().FramePadding.x * 2 + ImGui::GetFrameHeight() + 8);
            if (ImGui::BeginCombo("##barhold", kWebBarHoldNames[std::clamp(Ex.webBarHold, 0, 5)])) {
                for (int k = 0; k < 6; ++k) if (ImGui::Selectable(kWebBarHoldNames[k], Ex.webBarHold == k)) { Ex.webBarHold = k; SaveAllSettings(); }
                ImGui::EndCombo();
            }
            ImGui::EndDisabled();
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("How long the toolbar stays after the pointer leaves the window.\nDefault: Instantly (it is gone as soon as you move back to the game).");
            ImGui::SameLine(); ImGui::TextUnformatted("Toolbar stays visible after leaving");
            ImGui::Spacing();
            WebCheck("Allow resizing a window when the overlay is closed", Ex.webResize, "Default ON. With the menu closed, point at a window and drag any edge or corner to resize it (the shape stays the same; the toolbar shows while you do). The top edge is the toolbar's top.\nOFF: windows can only be resized from the menu.");
            ImGui::Spacing();
            WebCheck("Allow Ctrl shortcuts in pages", Ex.webKeys, "Default ON. Ctrl shortcuts only work on a window that has the keyboard (click it first), and only the ones in the list. Ctrl shortcuts only work on a window that has the keyboard (click it first), and only the ones in the list.\nPaste types your clipboard text into the page (one line, up to 4000 characters).");
            ImGui::SameLine(); ImGui::SetNextItemWidth(ImGui::CalcTextSize("Copy, Paste, Cut, Undo").x + ImGui::GetStyle().FramePadding.x * 2 + ImGui::GetFrameHeight() + 8);
            ImGui::BeginDisabled(!Ex.webKeys);
            if (ImGui::BeginCombo("##keypreset", kWebKeyPresetNames[std::clamp(Ex.webKeyPreset, 0, 3)])) {
                for (int k = 0; k < 4; ++k) if (ImGui::Selectable(kWebKeyPresetNames[k], Ex.webKeyPreset == k)) { Ex.webKeyPreset = k; SaveAllSettings(); }
                ImGui::EndCombo();
            }
            ImGui::EndDisabled();
            ImGui::Spacing();
            ImGui::Separator();
            if (ImGui::Button("Reset these options to defaults##rtall")) { Ex.webHoverKeys = true; Ex.webHoverPads = false; Ex.webLive = true; Ex.webKeys = true; Ex.webKeyPreset = 3; Ex.webBar = true; Ex.webBarHold = 0; Ex.webResize = true; SaveAllSettings(); }
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("Puts the options of this section back to their defaults. Open windows stay open.");
        } else if (ImGui::IsItemHovered()) ImGui::SetTooltip("Options that apply to every window, website or program:\nblocking the game's mouse / keyboard under a window, using windows while the menu is closed, the toolbar and resizing.\nClick to open.");
        if (ImGui::CollapsingHeader("WEBSITE WINDOWS  -  web pages (YouTube, Twitch, any site)")) {
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("Web pages shown in windows on top of the game (needs Microsoft's free WebView2 component).");
            ImGui::Spacing();
        ImGui::TextWrapped("Open up to %d web pages on top of the game. Move and resize them while this menu is open.", (std::min)(Ex.webMax, webwin::kMax));
            ImGui::Spacing();
        DrawMaxWindowsCombo("Most website windows allowed##webmax", Ex.webMax, "Default 8. The most website windows that can be open at once (2 to 16). Program windows have their own limit; together they never use more than 16 window places.\nEach open window runs a web page and a picture of it is taken and drawn every frame, so many windows cost CPU, memory and graphics memory;\nvideos in several windows at high quality can make the game stutter. Windows only cost something while they are visible, and lowering this never closes windows that are already open.\nIf the game stutters, lower this number or use lower quality.");
            ImGui::Spacing();
        ImGui::Spacing();
        ImGui::SetNextItemWidth(320);
        if (ImGui::BeginCombo("##site", "Choose a site...", ImGuiComboFlags_HeightLarge)) {
            if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
            ImGui::SetNextItemWidth(-1); ImGui::InputTextWithHint("##sitefilter", "Search sites...", webSearch, sizeof webSearch);
            ImGui::Separator();
            bool any = false;
            for (const auto& site : kWebSites) {
                if (!WebSiteMatches(site, webSearch)) continue;
                any = true;
                if (ImGui::Selectable(site.name)) { if (WebOpen(site.url) < 0) Notify("Windows", "No free website window (limit reached). Close one first, or allow more in the Websites & Programs tab.", 3.5); webSearch[0] = 0; }
            }
            if (!any) ImGui::TextDisabled("No site matches. Type an address below instead.");
            ImGui::EndCombo();
        }
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Pick a site from the list. Type a few letters to search it.");
        ImGui::SetNextItemWidth(320);
        const bool enter = ImGui::InputTextWithHint("##customurl", "or type any address, e.g. twitch.tv/name", webCustomUrl, sizeof webCustomUrl, ImGuiInputTextFlags_EnterReturnsTrue);
        ImGui::SameLine();
        if ((ImGui::Button("Open") || enter) && webCustomUrl[0]) { if (WebOpen(webCustomUrl) >= 0) webCustomUrl[0] = 0; else Notify("Windows", "No free website window (limit reached). Close one first, or allow more in the Websites & Programs tab.", 3.5); }
        ImGui::Spacing();
        WebCheck("Remember my logins on all websites", Ex.webLogin, "Default ON. You stay signed in to YouTube, Google and any other site, also after you restart the game. The logins are kept only on this PC, in the mod's \"webview2\" folder (next to the settings); the mod never sees or sends them.\nOFF: new windows are private: nothing is saved and you sign in again every time. Applies to windows opened after you change it.");
        ImGui::SameLine();
        if (ImGui::Button("Forget all logins...")) webForgetAsk = true;
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Signs you out of every website and deletes the saved site data (cookies, site storage, autofill) of the browser windows.\nAsks you to confirm first. Windows that are already open keep showing their page until you reload them.");
        if (const int cs = webwin::clearState.load(); cs == 1) ImGui::TextDisabled("Forgetting logins...");
        else if (cs == 2) ImGui::TextColored(ImVec4(0.5f, 1, 0.5f, 1), "All logins forgotten. Reload open windows (R) to see it.");
        else if (cs == 3) ImGui::TextColored(ImVec4(1, 0.5f, 0.4f, 1), "Could not forget the logins. Open a window and try again.");
        if (webForgetAsk) ImGui::OpenPopup("Forget all logins?##webforget");
        {
            bool keepOpen = true;
            ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
            if (webForgetAsk && ImGui::BeginPopupModal("Forget all logins?##webforget", &keepOpen, ImGuiWindowFlags_AlwaysAutoResize)) {
                ImGui::TextWrapped("This signs you out of every website in the browser windows (YouTube, Google, ...) and deletes their saved site data.");
                ImGui::TextWrapped("You will have to sign in again. This cannot be undone.");
                ImGui::Spacing();
                if (ImGui::Button("Yes, forget everything")) {
                    webwin::clearState = 1; int slot = -1; for (int i = 0; i < webwin::kMax; ++i) if (webwin::Info(i).open) { slot = i; break; }
                    if (slot < 0) { slot = WebOpen("about:blank"); webForgetTemp = slot; }   // a page is needed to reach the browser profile; it closes again by itself
                    if (slot >= 0) { webwin::Command c; c.type = webwin::Cmd::ClearData; c.slot = slot; webwin::Push(c); } else webwin::clearState = 3;
                    webForgetAsk = false; ImGui::CloseCurrentPopup();
                }
                ImGui::SameLine();
                if (ImGui::Button("Cancel") || ImGui::IsKeyPressed(ImGuiKey_Escape)) { webForgetAsk = false; ImGui::CloseCurrentPopup(); }
                ImGui::EndPopup();
            }
            if (webForgetAsk && !keepOpen) webForgetAsk = false;   // the X in the corner
        }
        ImGui::Spacing(); ImGui::Separator();
        ImGui::Text("Website windows open: %d / %d", WebCountKind(false), (std::min)(Ex.webMax, webwin::kMax));
        for (int slot = 0; slot < webwin::kMax; ++slot) {
            if (progwin::IsProg(slot)) continue; DrawOpenWindowItem(slot);
        }
            ImGui::Spacing();
            if (ImGui::Button("Reset the website options to defaults##rt1")) { Ex.webMax = 8; SaveAllSettings(); }
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("Back to 8 website windows at most. Open windows stay open.");
        }   // end of WEBSITE WINDOWS
        if (ImGui::CollapsingHeader("PROGRAM WINDOWS  -  programs from your PC (Notepad, a tracker, a chat app...)")) {
            ImGui::Spacing();
            DrawMaxWindowsCombo("Most program windows allowed##progmax", Ex.progMax, "Default 8. The most program windows that can be open at once (2 to 16). Website windows have their own limit; together they never use more than 16 window places.\nEach open program window is a picture of the program that is taken while the window is visible, so many windows cost CPU and graphics memory. Lowering this never closes windows that are already open.");
            ProgFinishedPick();
            ImGui::TextWrapped("Show a program from your PC in a window on top of the game: one that is already open, one from your Start Menu, or any .exe. Move and resize the windows while this menu is open (or with the menu closed, using the toolbar).");
            ImGui::Spacing();
            DrawProgramsDropdown();
            ImGui::Spacing();
            DrawProgramsMode();
            ImGui::Spacing(); ImGui::Separator();
            ImGui::Text("Program windows open: %d / %d", WebCountKind(true), (std::min)(Ex.progMax, webwin::kMax));
            for (int slot = 0; slot < webwin::kMax; ++slot) {
                if (!progwin::IsProg(slot)) continue; DrawOpenWindowItem(slot);
            }
            ImGui::Spacing();
            if (ImGui::Button("Reset the program options to defaults##rtp")) { Ex.webProgMode = 1; Ex.progMax = 8; SaveAllSettings(); }
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("Mouse and keyboard mode back to 'Each window decides', and 8 windows at most. Open windows stay open.");
        }   // end of PROGRAM WINDOWS
        ImGui::Spacing(); ImGui::Separator(); ImGui::Spacing();
        if (ImGui::Button("Reset this tab to defaults##rttab")) { Ex.webHoverKeys = true; Ex.webHoverPads = false; Ex.webLive = true; Ex.webKeys = true; Ex.webKeyPreset = 3; Ex.webBar = true; Ex.webBarHold = 0; Ex.webResize = true; Ex.webMax = 8; Ex.progMax = 8; Ex.webProgMode = 1; SaveAllSettings(); }
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Puts everything on this tab back to its defaults: the all-windows options, 8 website windows, 8 program windows and 'Each window decides'.\nOpen windows stay open; your saved logins are kept.");
        ImGui::EndTabItem();
    }
    if (ImGui::BeginTabItem("Quality & Layout")) {
        ImGui::TextWrapped("Any resolution can use any frame rate, up to 4K and 60 fps. Higher = sharper and smoother but more work for your PC. Each window also has its own quality box in its toolbar. Windows only work (and only cost anything) while they are visible; they slow themselves down automatically when a picture takes too long to make.");
        ImGui::Spacing();
        ImGui::TextDisabled("For new windows (default 720p, 30 fps)");
        WebQualityPicker(Ex.webRes, Ex.webFps);
        { static int lastRes = -1, lastFps = -1; if (lastRes != Ex.webRes || lastFps != Ex.webFps) { if (lastRes != -1) SaveAllSettings(); lastRes = Ex.webRes; lastFps = Ex.webFps; } }
        {
            ImGui::SetNextItemWidth(ImGui::CalcTextSize("Background (default)").x + ImGui::GetStyle().FramePadding.x * 2 + ImGui::GetFrameHeight() + 8);
            if (ImGui::BeginCombo("Where windows sit (menu closed)", kWebLayerShort[std::clamp(Ex.webLayer, 0, 2)])) {
                for (int n = 0; n < 3; n++) if (ImGui::Selectable(kWebLayerShort[n], Ex.webLayer == n)) { Ex.webLayer = n; SaveAllSettings(); }
                ImGui::EndCombo();
            }
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", kWebLayerInfo);
            ImGui::SameLine(); if (ImGui::SmallButton("Reset##weblayer")) { Ex.webLayer = 0; SaveAllSettings(); }
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("Back to Background (default).");
        }
        int dw, dh; WebDesktopRes(dw, dh);
        ImGui::TextDisabled("Your desktop resolution: %d x %d (\"Desktop resolution\" uses it, never above 4K).", dw, dh);
        ImGui::Spacing();
        ImGui::SetNextItemWidth(260);
        if (ImGui::SliderInt("Window width on screen (%)", &Ex.webSizePct, 10, 45)) SaveAllSettings();
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("How wide a new window is, as a part of the screen. The page itself keeps its own resolution (quality above); this is only the size you see.\nAlways kept under half the screen.");
        WebCheck("Remember where I drag the windows", Ex.webRemember, "Default OFF. When ON, the position and size of each window (window 1, 2, 3, 4) is remembered and used the next time that window opens.\nWhen OFF, windows always open bottom left / bottom right / stacked.");
        if (ImGui::Button("Forget remembered positions")) { Ex.webPos.clear(); SaveAllSettings(); }
        ImGui::Spacing(); ImGui::Separator();
        if (ImGui::Button("Reset this tab to defaults##rt2")) { Ex.webRes = 2; Ex.webFps = 30; Ex.webSizePct = 22; Ex.webLayer = 0; Ex.webRemember = false; Ex.webPos.clear(); SaveAllSettings(); }
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("1080p, 30 fps, window width 22%%, positions not remembered. Open windows stay open.");
        ImGui::EndTabItem();
    }
    if (ImGui::BeginTabItem("Layouts & Hotkey")) {
        WebLayoutsLoad();
        ImGui::TextWrapped("A layout is a saved set of windows: which sites, their quality and where they sit on the screen. Arrange your windows, give the layout a name and save it.");
        ImGui::SetNextItemWidth(260); ImGui::InputTextWithHint("##layoutname", "Layout name", webLayoutNameBuf, sizeof webLayoutNameBuf);
        ImGui::SameLine();
        ImGui::BeginDisabled(webwin::OpenCount() == 0 || !webLayoutNameBuf[0]);
        if (ImGui::Button("Save open windows as layout")) { if (WebSaveCurrentAsLayout(webLayoutNameBuf)) { Ex.webLayout = webLayoutNameBuf; SaveAllSettings(); webLayoutNameBuf[0] = 0; } }
        ImGui::EndDisabled();
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Needs at least one open window and a name. A layout with the same name is replaced.");
        ImGui::Spacing();
        ImGui::SetNextItemWidth(300);
        if (ImGui::BeginCombo("Chosen layout", Ex.webLayout.empty() ? "(none)" : Ex.webLayout.c_str())) {
            if (ImGui::Selectable("(none)", Ex.webLayout.empty())) { Ex.webLayout.clear(); SaveAllSettings(); }
            for (const auto& l : webLayouts) if (ImGui::Selectable(l.name.c_str(), l.name == Ex.webLayout)) { Ex.webLayout = l.name; SaveAllSettings(); }
            ImGui::EndCombo();
        }
        const bool have = !Ex.webLayout.empty() && WebFindLayout(Ex.webLayout) >= 0;
        ImGui::BeginDisabled(!have);
        if (ImGui::Button("Open this layout")) { if (!WebApplyLayout(Ex.webLayout)) Notify("WINDOWS", "Could not open the layout (browser component missing?).", 3.5); }
        ImGui::SameLine(); if (ImGui::Button("Delete this layout")) { const int at = WebFindLayout(Ex.webLayout); if (at >= 0) { webLayouts.erase(webLayouts.begin() + at); WebLayoutsSave(); Ex.webLayout.clear(); SaveAllSettings(); } }
        ImGui::EndDisabled();
        ImGui::SameLine(); if (ImGui::Button("Close all windows")) WebCloseAll();
        ImGui::Spacing(); ImGui::Separator();
        HotkeyRow("Turn the layout on / off", 19, &Ex.webKey, "Unassigned by default. Press to open the chosen layout, press again to close all browser windows. Works with the menu closed.");
        WebCheck("Open the chosen layout when the game starts", Ex.webAutoStart, "Default OFF. When ON, a few seconds after the game has loaded the chosen layout opens by itself.\nWhen OFF, nothing opens until you press the hotkey or open a layout here.");
        ImGui::TextDisabled("Layouts are stored in web_layouts.txt next to the mod's settings.");
        ImGui::Spacing(); ImGui::Separator();
        if (ImGui::Button("Reset this tab to defaults##rt3")) { Ex.webKey = 0; Ex.webAutoStart = false; Ex.webLayout.clear(); SaveAllSettings(); }
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Removes the hotkey, turns off start-with-game and un-chooses the layout. Your saved layouts are kept.");
        ImGui::EndTabItem();
    }
    if (LwTabItem("Setup & Help")) {
        DrawWebSetupHelp();
        ImGui::Spacing(); ImGui::Separator();
        DrawWebLogBox();
        ImGui::Spacing(); ImGui::Separator();
        ImGui::TextWrapped("How it works: each window is a normal web page running in the background; the mod takes a picture of it a few times per second and shows it in the overlay. Clicks, scrolling and typing go to the page while this menu is open (click the page once so it takes the keyboard; click outside to give the keyboard back).");
        ImGui::TextWrapped("Videos: sound plays through your normal Windows output like any browser. Sites that need a login keep you signed in (the data is stored next to the mod's settings, in the \"webview2\" folder).");
        ImGui::TextWrapped("If the game stutters: choose a lower quality for the windows, or close some. Pictures are only made while a window is visible.");
        ImGui::Spacing(); ImGui::Separator();
        if (ImGui::Button("Reset this tab to defaults##rt4")) { Ex.webLog = false; Ex.webLogDir.clear(); SaveAllSettings(); }
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Turns the log off and puts its folder back next to the settings. The log file itself is kept.");
        ImGui::EndTabItem();
    }
    ImGui::EndTabBar();
}
