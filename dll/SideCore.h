#pragma once
// SIDES: which side of the game screen "mine" goes on, for each overlay. Included INSIDE namespace menu (after ExtrasState.h), so there are no #include lines here.
//   per overlay: 0 = Auto (follows my real side, default), 1 = me on the left (Player 1), 2 = me on the right (Player 2). The opponent's piece is always on the other side.
//   Ex.sideTile / Ex.sideCam / Ex.sideCtrl / Ex.sideScore hold the four choices; the all-overlays drop-down (header, VOICE tab, Latency & Diagnostics) sets all four, "Custom" lets each have its own.
//   Reading a side costs one atomic read and a compare, no waiting, no background work.
enum { kSideTile = 0, kSideCam = 1, kSideCtrl = 2, kSideScore = 3, kSideHud = 4, kSideFd = 5, kSideKinds = 6 };
static int& SideRef(int kind) { return kind == kSideTile ? Ex.sideTile : kind == kSideCam ? Ex.sideCam : kind == kSideCtrl ? Ex.sideCtrl : kind == kSideHud ? Ex.sideHud : kind == kSideFd ? Ex.sideFd : Ex.sideScore; }
static const char* const kSideName[kSideKinds] = {"Tiles (voice and lobby)", "Camera windows", "Controller panels", "Scoreboard", "HUD elements", "Frame data boxes"};
static const char* const kSideChoice[3] = {"Auto (follows my side)", "Me on the left (Player 1)", "Me on the right (Player 2)"};
static const char* const kSideAll[4] = {"Auto (default)", "Me on the left (Player 1)", "Me on the right (Player 2)", "Custom (each overlay its own)"};
static bool sideGearOpenReq = false; static ImVec2 sideGearAt{};

// 0 = left, 1 = right, -1 = not known yet. previewSide >= 0: what a preview uses while the choice is Auto AND my real side is not known (for example in the main menu).
static int SideFor(int kind, int previewSide = -1) {
    const int m = SideRef(kind);
    if (m == 1) return 0;
    if (m == 2) return 1;
    const int real = VoiceChat::localScreenSide.load();   // Auto: the side I really stand on; a preview's own side is only used while it is not known (main menu)
    return real >= 0 ? real : previewSide;
}
static int SideUniform() { const int v = Ex.sideTile; return (Ex.sideCam == v && Ex.sideCtrl == v && Ex.sideScore == v && Ex.sideHud == v && Ex.sideFd == v) ? v : -1; }   // -1 = the overlays have different choices
static int SideDropIndex() { const int u = SideUniform(); return (Ex.sideCustom || u < 0) ? 3 : u; }
static void SideSetAll(int v) { v = std::clamp(v, 0, 2); Ex.sideTile = Ex.sideCam = Ex.sideCtrl = Ex.sideScore = Ex.sideHud = Ex.sideFd = v; Ex.sideCustom = false; SaveAllSettings(); }
static void SideSetOne(int kind, int v) { SideRef(kind) = std::clamp(v, 0, 2); if (SideUniform() >= 0) Ex.sideCustom = false; SaveAllSettings(); }
static void SideSwapOne(int kind) { const int e = SideFor(kind); SideSetOne(kind, e == 0 ? 2 : 1); }   // from where it is now to the other side
static bool SideAnyNotAuto() { return Ex.sideTile != 0 || Ex.sideCam != 0 || Ex.sideCtrl != 0 || Ex.sideScore != 0 || Ex.sideHud != 0 || Ex.sideFd != 0; }
static std::string SideSummaryText() {
    char b[240]; static const char* const s[3] = {"Auto", "left (P1)", "right (P2)"};
    snprintf(b, sizeof b, "Overlay sides: all-overlays choice '%s' | tiles %s, camera windows %s, controllers %s, scoreboard %s, HUD %s, frame data %s | real side now: %s | find-my-side method %d, swap tick %s",
        kSideAll[SideDropIndex()], s[Ex.sideTile], s[Ex.sideCam], s[Ex.sideCtrl], s[Ex.sideScore], s[Ex.sideHud], s[Ex.sideFd],
        VoiceChat::localScreenSide.load() == 0 ? "left" : VoiceChat::localScreenSide.load() == 1 ? "right" : "unknown", globals::sideDetect, globals::swapTileSides ? "on" : "off");
    return b;
}
// Where each side setting can be found (shown in the "?" text; the hover shows only the first sentence)
static const char* const kSideWhere[6] = {
    "VOICE, TEXT, CAMERA > Voice, Effects & Text > OVERLAY SIDES, TILE POSITIONS & LOBBY SPEAKING TILES > MY SIDE ON THE SCREEN; also in the Sides drop-down in the overlay header, in the settings of the tile, and on the small icon above the tile while this overlay is open.",
    "The Sides drop-down in the overlay header; VOICE, TEXT, CAMERA > Voice, Effects & Text > OVERLAY SIDES... > MY SIDE ON THE SCREEN; the Camera tab > CAMERA PREVIEWS AND CAMERA SETTINGS > My side for the camera windows; and on the small icon above a camera window while this overlay is open.",
    "The Sides drop-down in the overlay header; VOICE, TEXT, CAMERA > Voice, Effects & Text > OVERLAY SIDES... > MY SIDE ON THE SCREEN; the controller section (Show my controller inputs on screen) > Controller panels: my side; and on the small icon above a controller panel while this overlay is open.",
    "The Sides drop-down in the overlay header; VOICE, TEXT, CAMERA > Voice, Effects & Text > OVERLAY SIDES... > MY SIDE ON THE SCREEN; TOURNAMENT TOOLS > Overlays > the scoreboard row (SCOREBOARD SIDE); and on the small icon above the scoreboard while this overlay is open.",
    "The Sides drop-down in the overlay header; the HUD ELEMENTS chapter > MY SIDE FOR THE HUD. It only matters for the choices 'Hide mine' and 'Hide my opponent's'; 'Hide the left / right player' never need it.",
    "The Sides drop-down in the overlay header; TRAINING chapter > CENTRE NUMBERS > My box is on the side; hover the middle boxes while the overlay is open and click the small arrow icon above them."};
static const char* const kSideTipBase =
    "Which side of the game screen your own piece goes on. The opponent's piece goes on the other side.\n"
    "- Auto (default): follows the side you really stand on, also when you pick Player 2 in a warm-up or are Player 2 in an online match.\n"
    "- Me on the left: always the Player 1 side.\n"
    "- Me on the right: always the Player 2 side.\n"
    "It only changes what you see on your own screen.";

// the drop-down for ONE overlay, with its R (back to Auto) next to it
static void SideKindCombo(int kind, float width, int salt = 0) {   // salt: a different number for each place a combo of the same overlay is drawn in the same window (two controls with one ID would clash)
    ImGui::PushID(kind + 7700 + salt * 100);
    int v = SideRef(kind);
    ImGui::SetNextItemWidth(width);
    static const char* const kShortChoice[3] = {"Auto", "Left (P1)", "Right (P2)"};   // short text in the box (compact); the open list has the full words
    if (ImGui::BeginCombo("##sidek", kShortChoice[v])) {
        for (int i = 0; i < 3; ++i) if (ImGui::Selectable(kSideChoice[i], i == v)) SideSetOne(kind, i);
        ImGui::EndCombo();
    }
    { const std::string tip = std::string(kSideName[kind]) + ": " + kSideChoice[v] + ". Choose Auto, Player 1 (left) or Player 2 (right).\n" + kSideTipBase + "\nWhere to find it: " + kSideWhere[kind]; Tip(tip.c_str()); }   // hover: the first sentence; the ? opens everything
    if (v != 0) { ImGui::SameLine(); if (ImGui::SmallButton("R##sidekr")) SideSetOne(kind, 0); Tip("Back to Auto."); }
    ImGui::PopID();
}
// the all-overlays drop-down (header, VOICE tab, Latency & Diagnostics): all show and change the same four choices
static const char* const kSideShort[4] = {"Auto", "Left (P1)", "Right (P2)", "Custom"};
static void SideUniversalCombo(const char* id, float width, bool compact = false, bool withWord = false) {
    const int idx = SideDropIndex();
    ImGui::SetNextItemWidth(width);
    const std::string shown = withWord ? std::string("Sides: ") + kSideShort[idx] : std::string(compact ? kSideShort[idx] : kSideAll[idx]);
    if (ImGui::BeginCombo(id, shown.c_str())) {
        for (int i = 0; i < 4; ++i) if (ImGui::Selectable(kSideAll[i], i == idx)) { if (i < 3) SideSetAll(i); else { Ex.sideCustom = true; SaveAllSettings(); } }
        ImGui::EndCombo();
    }
}
// the list of every overlay with its own choice (the gear window, and the section in the VOICE tab)
static void SideListBody() {
    for (int k = 0; k < kSideKinds; ++k) { ImGui::AlignTextToFramePadding(); ImGui::TextUnformatted(kSideName[k]); ImGui::SameLine(ImGui::GetFontSize() * 12.0f); SideKindCombo(k, ImGui::GetFontSize() * 9.0f); }
}
// the small gear that shows only while "Custom" is the choice: it opens the list. hit = its size (the place is reserved by the caller even when it is not drawn)
static void SideGear(float hit) {
    const ImVec2 p = ImGui::GetCursorScreenPos();
    ImGui::InvisibleButton("##sidegear", ImVec2(hit, hit));
    const bool hov = ImGui::IsItemHovered();
    ImDrawList* dl = ImGui::GetWindowDrawList(); const ImVec2 c(p.x + hit * 0.5f, p.y + hit * 0.5f); const float r = hit * 0.30f;
    const ImU32 col = ImGui::GetColorU32(hov ? ImGuiCol_CheckMark : ImGuiCol_Text);
    for (int i = 0; i < 8; ++i) { const float a = static_cast<float>(i) * 0.7853982f; dl->AddLine(ImVec2(c.x + std::cos(a) * r, c.y + std::sin(a) * r), ImVec2(c.x + std::cos(a) * (r + hit * 0.14f), c.y + std::sin(a) * (r + hit * 0.14f)), col, (std::max)(1.5f, hit * 0.14f)); }
    dl->AddCircle(c, r, col, 16, (std::max)(1.2f, hit * 0.1f)); dl->AddCircleFilled(c, r * 0.35f, col);
    if (hov) TipShow("Custom sides: choose a side for every overlay on its own (tiles, camera windows, controller panels, scoreboard).");
    if (ImGui::IsItemClicked()) { sideGearOpenReq = true; sideGearAt = ImVec2(p.x, p.y + hit + 4.0f); }
}
static void SideDrawPopup() {   // call every frame from the overlay (cheap while nothing is open)
    static const char* const kId = "##sidepop";
    if (sideGearOpenReq) { sideGearOpenReq = false; ImGui::OpenPopup(kId); }
    if (!ImGui::IsPopupOpen(kId, ImGuiPopupFlags_None)) return;
    ImGui::SetNextWindowPos(sideGearAt, ImGuiCond_Appearing);
    if (!ImGui::BeginPopup(kId, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings)) return;
    ImGui::TextColored(Theme().accent, "Where each overlay puts MY piece");
    ImGui::TextDisabled("The opponent's piece always goes on the other side.");
    ImGui::Separator();
    SideListBody();
    ImGui::Separator();
    if (ImGui::SmallButton("Set all to Auto")) SideSetAll(0);
    Tip("Every overlay back to Auto (follows my real side).");
    ImGui::SameLine(); if (ImGui::SmallButton("Close")) ImGui::CloseCurrentPopup();
    ImGui::EndPopup();
}

// A small icon above a panel that is drawn on the game screen, ONLY while the menu is open and the mouse is near the panel. Its menu: Auto / left / right / swap / reset.
// The menu is drawn on the TOP layer of the screen (above the camera windows, tiles and every other overlay), by SideMenuTop() at the very end of the frame, so nothing can cover it.
// mn/mx = the panel's box on the screen; id must be unique per panel.
static int sideMenuKind = -1; static ImVec2 sideMenuAt{}; static int sideMenuSeen = -1; static std::string sideMenuId; static int sideMenuOpenedAt = -1;   // sideMenuOpen itself lives in ExtrasState.h
static void SideHoverIcon(int kind, const char* id, ImVec2 mn, ImVec2 mx, int corner = 0) {   // corner 0 = above the top-right of the panel, 1 = above the top-left
    if (!isOpen) return;
    const ImGuiIO& io = ImGui::GetIO(); const float sz = (std::max)(18.0f, ImGui::GetFontSize() * 1.25f);
    ImVec2 ip(corner == 1 ? mn.x + 2.0f : mx.x - sz - 2.0f, mn.y - sz - 3.0f); if (ip.y < 2.0f) ip.y = mn.y + 2.0f; if (ip.x < 2.0f) ip.x = 2.0f;
    const bool nearBox = io.MousePos.x >= mn.x - 6.0f && io.MousePos.x <= mx.x + 6.0f && io.MousePos.y >= ip.y - 6.0f && io.MousePos.y <= mx.y + 6.0f;
    const bool mine = sideMenuOpen && sideMenuId == id;
    if (mine) sideMenuSeen = ImGui::GetFrameCount();   // the panel is still there this frame
    if (!nearBox && !mine) return;
    ImGui::SetNextWindowPos(ip); ImGui::SetNextWindowSize(ImVec2(sz + 2.0f, sz + 2.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0)); ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    const std::string wid = std::string("##sideicon_") + id;
    if (ImGui::Begin(wid.c_str(), nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoMove)) {
        const ImVec2 p = ImGui::GetCursorScreenPos();
        ImGui::InvisibleButton("##sideib", ImVec2(sz, sz));
        const bool hov = ImGui::IsItemHovered();
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->AddRectFilled(p, ImVec2(p.x + sz, p.y + sz), hov ? IM_COL32(40, 120, 90, 235) : IM_COL32(20, 24, 30, 215), sz * 0.22f);
        dl->AddRect(p, ImVec2(p.x + sz, p.y + sz), IM_COL32(230, 235, 240, 200), sz * 0.22f);
        const float cy = p.y + sz * 0.5f, a = sz * 0.2f, m = sz * 0.22f;   // two arrows: left and right
        dl->AddLine(ImVec2(p.x + m, cy), ImVec2(p.x + sz - m, cy), IM_COL32(255, 255, 255, 240), 1.6f);
        dl->AddTriangleFilled(ImVec2(p.x + m - 1.0f, cy), ImVec2(p.x + m + a, cy - a), ImVec2(p.x + m + a, cy + a), IM_COL32(255, 255, 255, 240));
        dl->AddTriangleFilled(ImVec2(p.x + sz - m + 1.0f, cy), ImVec2(p.x + sz - m - a, cy - a), ImVec2(p.x + sz - m - a, cy + a), IM_COL32(255, 255, 255, 240));
        if (hov && !sideMenuOpen) {   // the tip goes on the FOREGROUND list: a normal tip window would be drawn under the frame data boxes that are drawn in front of the menu
            char tb[300]; snprintf(tb, sizeof tb, "%s: side\nNow: %s\nClick to choose Auto, Player 1 (left), Player 2 (right), swap, or reset.", kSideName[kind], kSideChoice[SideRef(kind)]);
            ImDrawList* fg = ImGui::GetForegroundDrawList(); const float tfs = ImGui::GetFontSize() * 0.9f; const ImVec2 ts = ImGui::GetFont()->CalcTextSizeA(tfs, 10000.0f, 0.0f, tb);
            ImVec2 tp(io.MousePos.x + 14.0f, io.MousePos.y + 18.0f); tp.x = (std::max)(2.0f, (std::min)(tp.x, io.DisplaySize.x - ts.x - 14.0f)); tp.y = (std::max)(2.0f, (std::min)(tp.y, io.DisplaySize.y - ts.y - 12.0f));
            fg->AddRectFilled(ImVec2(tp.x - 6.0f, tp.y - 4.0f), ImVec2(tp.x + ts.x + 6.0f, tp.y + ts.y + 4.0f), IM_COL32(18, 22, 28, 245), 4.0f); fg->AddRect(ImVec2(tp.x - 6.0f, tp.y - 4.0f), ImVec2(tp.x + ts.x + 6.0f, tp.y + ts.y + 4.0f), IM_COL32(120, 200, 170, 255), 4.0f);
            fg->AddText(ImGui::GetFont(), tfs, tp, IM_COL32(240, 244, 248, 255), tb);
        }
        if (ImGui::IsItemClicked()) {
            if (mine) sideMenuOpen = false;
            else { sideMenuOpen = true; sideMenuKind = kind; sideMenuId = id; sideMenuAt = ImVec2(p.x, p.y + sz + 3.0f); sideMenuSeen = sideMenuOpenedAt = ImGui::GetFrameCount(); }
        }
    }
    ImGui::End();
    ImGui::PopStyleVar(2);
}
// Called once per frame at the very end (after every overlay): draws and handles the side menu of the icon above. Costs nothing while no menu is open.
static void SideMenuTop() {
    if (!sideMenuOpen) return;
    const ImGuiIO& io = ImGui::GetIO();
    if (!isOpen || sideMenuKind < 0 || sideMenuSeen != ImGui::GetFrameCount() || ImGui::IsKeyPressed(ImGuiKey_Escape, false)) { sideMenuOpen = false; return; }   // menu closed, the panel is gone, or Esc
    ImDrawList* dl = ImGui::GetForegroundDrawList(); ImFont* font = ImGui::GetFont();
    const float fs = ImGui::GetFontSize() * 0.9f, rowH = fs * 1.7f, pad = fs * 0.6f;
    const char* rows[6] = {kSideName[sideMenuKind], kSideChoice[0], kSideChoice[1], kSideChoice[2], "Swap sides", "Back to Auto"};
    float w = 0.0f; for (const char* r : rows) w = (std::max)(w, font->CalcTextSizeA(fs, 10000.0f, 0.0f, r).x);
    w += pad * 2.0f + fs * 1.2f; const float h = rowH * 6.0f + pad;
    ImVec2 mn = sideMenuAt; mn.x = (std::max)(2.0f, (std::min)(mn.x, io.DisplaySize.x - w - 2.0f)); mn.y = (std::max)(2.0f, (std::min)(mn.y, io.DisplaySize.y - h - 2.0f));
    const ImVec2 mx(mn.x + w, mn.y + h);
    dl->AddRectFilled(mn, mx, IM_COL32(18, 22, 28, 245), 6.0f); dl->AddRect(mn, mx, IM_COL32(120, 200, 170, 255), 6.0f);
    const bool inside = io.MousePos.x >= mn.x && io.MousePos.x <= mx.x && io.MousePos.y >= mn.y && io.MousePos.y <= mx.y;
    int pick = -1;
    for (int i = 0; i < 6; ++i) {
        const ImVec2 r0(mn.x, mn.y + pad * 0.5f + rowH * static_cast<float>(i)), r1(mx.x, r0.y + rowH);
        const bool hov = i > 0 && inside && io.MousePos.y >= r0.y && io.MousePos.y < r1.y;
        if (hov) { dl->AddRectFilled(ImVec2(r0.x + 2.0f, r0.y), ImVec2(r1.x - 2.0f, r1.y), IM_COL32(40, 120, 90, 235), 4.0f); if (io.MouseClicked[0]) pick = i; }
        const bool on = i >= 1 && i <= 3 && SideRef(sideMenuKind) == i - 1;
        const ImU32 col = i == 0 ? ImGui::ColorConvertFloat4ToU32(Theme().accent) : IM_COL32(240, 244, 248, 255);
        dl->AddText(font, fs, ImVec2(r0.x + pad, r0.y + (rowH - fs) * 0.5f), col, rows[i]);
        if (on) dl->AddText(font, fs, ImVec2(r1.x - pad - fs, r0.y + (rowH - fs) * 0.5f), IM_COL32(120, 255, 190, 255), "*");
    }
    if (pick >= 1 && pick <= 3) { SideSetOne(sideMenuKind, pick - 1); sideMenuOpen = false; }
    else if (pick == 4) { SideSwapOne(sideMenuKind); sideMenuOpen = false; }
    else if (pick == 5) { SideSetOne(sideMenuKind, 0); sideMenuOpen = false; }
    else if (io.MouseClicked[0] && !inside && sideMenuOpenedAt != ImGui::GetFrameCount()) sideMenuOpen = false;   // a click anywhere else closes it
}
// the block shown in the VOICE tab section and in Latency & Diagnostics: the all-overlays drop-down and the list of every overlay's own choice (same settings as the header drop-down and its gear window)
static void DrawSidesBlock() {
    const float fs = ImGui::GetFontSize();
    ImGui::SetWindowFontScale(0.9f);   // a little smaller than the rest: this block is a compact list
    ImGui::TextColored(Theme().accent, "MY SIDE ON THE SCREEN");
    ImGui::AlignTextToFramePadding(); ImGui::TextUnformatted("All overlays"); ImGui::SameLine(fs * 12.0f);
    SideUniversalCombo("##sideall", fs * 9.0f, true);
    { const std::string tip = std::string("All overlays: ") + kSideAll[SideDropIndex()] + ". Sets every overlay below at once.\n" + kSideTipBase + "\nChoosing Auto, left or right here sets every overlay below; 'Custom' lets each overlay have its own (the gear next to the drop-down in the header opens the same list).\nWhere to find it: the Sides drop-down in the overlay header, and here: VOICE, TEXT, CAMERA > Voice, Effects & Text > OVERLAY SIDES, TILE POSITIONS & LOBBY SPEAKING TILES > MY SIDE ON THE SCREEN."; Tip(tip.c_str()); }
    if (SideAnyNotAuto()) { ImGui::SameLine(); if (ImGui::SmallButton("R##sidealr")) SideSetAll(0); Tip("Every overlay back to Auto."); }
    SideListBody();
    ImGui::TextDisabled("Real side now: %s.", VoiceChat::localScreenSide.load() == 0 ? "left (Player 1)" : VoiceChat::localScreenSide.load() == 1 ? "right (Player 2)" : "not known yet");
    ImGui::SetWindowFontScale(1.0f);
}
