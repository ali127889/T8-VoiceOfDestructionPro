// Camera scene preview (Pro v0.6): a small movable, resizable window in the overlay that shows a drawn Tekken-style screen (life bars, timer,
// fighters, voice tiles, optional move-list panels, or the user's own screenshot) with the camera windows exactly where they would be in a fight.
// OFF by default. It exists only while the menu is open on the Camera tab; it does no network work and never touches the game. Included
// INSIDE namespace menu from CamUI.h.
#pragma once

static int camTabFrame = -100;            // frame in which the Camera tab was last drawn
static std::string camSceneStatus;
static std::atomic<int> camBgState{0};    // 0 nothing loaded, 1 loading, 2 ready, 3 could not load
static uint64_t camBgVisibleAt = 0;
static uint64_t camSceneSaveAt = 0;

// ---- the user's own screenshot (decoded on a short-lived thread, kept only while the preview is in use)
static void CamBgStart(const std::wstring& path) {
    if (camBgState.exchange(1) != 0) return;
    std::thread([path] {
        const HRESULT init = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        camproc::Img img;
        const bool ok = camengine::LoadImageFile(path, 1280, 720, img);
        if (SUCCEEDED(init)) CoUninitialize();
        static std::atomic<uint64_t> bgId{0};
        if (ok) camengine::Publish(VoiceChat::camBgFrame, img, ++bgId);
        camBgState = ok ? 2 : 3;
    }).detach();
}
static void CamBgFree() { { std::lock_guard lock(VoiceChat::camMutex); VoiceChat::camBgFrame.reset(); } if (camBgState.load() != 1) camBgState = 0; }
static void CamBgTick(bool visible, uint64_t now) {
    if (visible) camBgVisibleAt = now;
    const int st = camBgState.load();
    if (Ex.camPrevBg.empty()) { if (st == 2) CamBgFree(); return; }
    if (visible && st == 0) CamBgStart(WidenUtf8(Ex.camPrevBg));
    else if (!visible && st == 2 && now - camBgVisibleAt > 30000) CamBgFree();   // not needed any more: give the memory back
}

// ---- drawing helpers (all coordinates are fractions of the scene rectangle)
static void CamSceneFighter(ImDrawList* d, ImVec2 o, ImVec2 sz, float cx, bool facingRight, ImU32 body, ImU32 accent) {
    const float feet = o.y + sz.y * 0.96f, fh = sz.y * 0.68f, X = o.x + sz.x * cx, dir = facingRight ? 1.0f : -1.0f;
    const float headR = fh * 0.075f, headY = feet - fh + headR;
    const float torsoTop = headY + headR * 1.1f, torsoH = fh * 0.34f, torsoW = fh * 0.27f;
    const float hipY = torsoTop + torsoH;
    // legs
    d->AddRectFilled(ImVec2(X - torsoW * 0.50f, hipY), ImVec2(X - torsoW * 0.05f, feet), body, fh * 0.02f);
    d->AddRectFilled(ImVec2(X + torsoW * 0.05f + dir * fh * 0.06f, hipY), ImVec2(X + torsoW * 0.50f + dir * fh * 0.06f, feet), body, fh * 0.02f);
    // torso + shoulder accent
    d->AddRectFilled(ImVec2(X - torsoW * 0.5f, torsoTop), ImVec2(X + torsoW * 0.5f, hipY + fh * 0.02f), body, fh * 0.04f);
    d->AddRectFilled(ImVec2(X - torsoW * 0.5f, torsoTop), ImVec2(X + torsoW * 0.5f, torsoTop + torsoH * 0.18f), accent, fh * 0.03f);
    // arms: front fist towards the opponent, back arm bent
    const float sy = torsoTop + torsoH * 0.18f;
    d->AddLine(ImVec2(X + dir * torsoW * 0.4f, sy), ImVec2(X + dir * fh * 0.36f, sy + torsoH * 0.12f), body, fh * 0.07f);
    d->AddCircleFilled(ImVec2(X + dir * fh * 0.38f, sy + torsoH * 0.12f), fh * 0.05f, accent);
    d->AddLine(ImVec2(X - dir * torsoW * 0.4f, sy), ImVec2(X + dir * fh * 0.10f, sy + torsoH * 0.50f), body, fh * 0.06f);
    // head
    d->AddCircleFilled(ImVec2(X, headY), headR, IM_COL32(205, 170, 145, 255));
    d->AddCircleFilled(ImVec2(X, headY - headR * 0.35f), headR * 0.95f, IM_COL32(25, 25, 30, 255), 16);   // hair
    d->AddCircleFilled(ImVec2(X, headY + headR * 0.25f), headR * 0.85f, IM_COL32(205, 170, 145, 255));
}

static void CamSceneBackground(ImDrawList* d, ImVec2 o, ImVec2 sz) {
    const auto P = [&](float x, float y) { return ImVec2(o.x + sz.x * x, o.y + sz.y * y); };
    if (camBgState.load() == 2 && camtex::Ready(2) && camtex::Width(2) > 0) {   // the user's own screenshot, cropped to fill the scene
        const float iw = static_cast<float>(camtex::Width(2)), ih = static_cast<float>(camtex::Height(2));
        const float imgAspect = iw / ih, sceneAspect = sz.x / sz.y;
        float cu = 1.0f, cv = 1.0f;   // visible fraction of the picture
        if (imgAspect > sceneAspect) cu = sceneAspect / imgAspect; else cv = imgAspect / sceneAspect;
        const float u0 = (1.0f - cu) * 0.5f, v0 = (1.0f - cv) * 0.5f;
        const float tw = iw / 1280.0f, th = ih / 720.0f;
        d->AddImage(camtex::Id(2), o, ImVec2(o.x + sz.x, o.y + sz.y), ImVec2((u0) * tw, v0 * th), ImVec2((u0 + cu) * tw, (v0 + cv) * th));
        return;
    }
    d->AddRectFilledMultiColor(o, P(1, 0.58f), IM_COL32(18, 38, 44, 255), IM_COL32(18, 38, 44, 255), IM_COL32(52, 98, 104, 255), IM_COL32(52, 98, 104, 255));
    d->AddRectFilledMultiColor(P(0, 0.58f), P(1, 1), IM_COL32(58, 120, 138, 255), IM_COL32(58, 120, 138, 255), IM_COL32(36, 84, 104, 255), IM_COL32(36, 84, 104, 255));
    for (const float x : {0.08f, 0.22f, 0.37f, 0.50f, 0.74f, 0.88f})   // tree trunks
        d->AddRectFilled(P(x, 0.0f), P(x + 0.035f, 0.60f), IM_COL32(20, 34, 32, 150));
    d->AddEllipseFilled(P(0.5f, 0.50f), ImVec2(sz.x * 0.22f, sz.y * 0.10f), IM_COL32(200, 230, 220, 28));   // haze
}

static void CamSceneHud(ImDrawList* d, ImFont* font, ImVec2 o, ImVec2 sz) {
    const auto P = [&](float x, float y) { return ImVec2(o.x + sz.x * x, o.y + sz.y * y); };
    for (int side = 0; side < 2; ++side) {
        const float x0 = side == 0 ? 0.095f : 0.545f, x1 = side == 0 ? 0.455f : 0.905f;
        d->AddRectFilled(P(x0 - 0.004f, 0.040f), P(x1 + 0.004f, 0.092f), IM_COL32(10, 10, 12, 215), 3.0f);
        d->AddRectFilledMultiColor(P(x0, 0.046f), P(x1, 0.086f), IM_COL32(245, 160, 40, 255), IM_COL32(245, 160, 40, 255), IM_COL32(220, 90, 20, 255), IM_COL32(220, 90, 20, 255));
        d->AddRectFilled(P(side == 0 ? x0 + 0.12f : x0, 0.092f), P(side == 0 ? x1 : x1 - 0.12f, 0.104f), IM_COL32(70, 90, 190, 230));   // rage / heat gauge
        for (int pip = 0; pip < 2; ++pip) d->AddCircleFilled(P(side == 0 ? 0.395f - pip * 0.022f : 0.605f + pip * 0.022f, 0.032f), sz.y * 0.011f, IM_COL32(40, 40, 45, 255));
        d->AddRectFilled(P(side == 0 ? 0.003f : 0.940f, 0.0f), P(side == 0 ? 0.062f : 0.997f, 0.095f), IM_COL32(25, 25, 32, 235));      // portrait
        d->AddCircleFilled(P(side == 0 ? 0.0325f : 0.9685f, 0.040f), sz.y * 0.028f, IM_COL32(150, 125, 110, 255));
        d->AddRectFilled(P(side == 0 ? 0.012f : 0.949f, 0.066f), P(side == 0 ? 0.053f : 0.988f, 0.095f), IM_COL32(70, 70, 85, 255), 4.0f);
        if (font) CamDrawText(d, font, sz.y * 0.034f, P(side == 0 ? 0.015f : 0.93f, 0.100f), IM_COL32(255, 255, 255, 235), side == 0 ? "PLAYER 1" : "PLAYER 2");
    }
    d->AddRectFilled(P(0.466f, 0.030f), P(0.534f, 0.115f), IM_COL32(60, 12, 20, 235), 4.0f);
    if (font) { const float fs = sz.y * 0.075f; const ImVec2 ts = font->CalcTextSizeA(fs, 1000.0f, 0.0f, "56"); CamDrawText(d, font, fs, ImVec2(o.x + sz.x * 0.5f - ts.x * 0.5f, o.y + sz.y * 0.072f - ts.y * 0.5f), IM_COL32(230, 200, 200, 255), "56"); }
}

static void CamSceneMoveLists(ImDrawList* d, ImVec2 o, ImVec2 sz) {   // Special Style move-list panels, where the real game draws them
    const auto P = [&](float x, float y) { return ImVec2(o.x + sz.x * x, o.y + sz.y * y); };
    for (int side = 0; side < 2; ++side) {
        const float x0 = side == 0 ? 0.040f : 0.795f, x1 = x0 + 0.150f;
        d->AddRectFilled(P(x0, 0.555f), P(x1, 0.735f), IM_COL32(12, 14, 22, 175), 2.0f);
        for (int row = 0; row < 5; ++row) {
            const float y = 0.568f + row * 0.034f;
            if (row == 4) d->AddRectFilled(P(x0, y - 0.012f), P(x1, y + 0.020f), IM_COL32(60, 60, 170, 200));
            d->AddCircleFilled(P(x0 + 0.015f, y + 0.004f), sz.y * 0.011f, IM_COL32(230, 230, 235, 230));
            d->AddRectFilled(P(x0 + 0.040f, y - 0.002f), P(x0 + 0.040f + 0.055f + (row % 3) * 0.012f, y + 0.010f), IM_COL32(235, 235, 240, 210), 1.0f);
        }
    }
}

// ---- the whole scene, with both camera windows
static void CamSceneDraw(ImDrawList* d, ImFont* font, ImVec2 o, ImVec2 sz, uint64_t now, bool& dragging) {
    const float k = sz.x / 1920.0f;   // virtual screen: 1920 x 1080 units
    const auto V = [&](ImVec2 v) { return ImVec2(o.x + v.x * k, o.y + v.y * k); };
    d->PushClipRect(o, ImVec2(o.x + sz.x, o.y + sz.y), true);
    CamSceneBackground(d, o, sz);
    const bool customBg = camBgState.load() == 2 && camtex::Ready(2);
    if (!customBg) {
        d->AddRectFilled(ImVec2(o.x, o.y + sz.y * 0.80f), ImVec2(o.x + sz.x, o.y + sz.y), IM_COL32(30, 80, 100, 90));
        CamSceneFighter(d, o, sz, 0.28f, true, IM_COL32(52, 52, 62, 255), IM_COL32(210, 210, 225, 255));
        CamSceneFighter(d, o, sz, 0.66f, false, IM_COL32(78, 98, 188, 255), IM_COL32(150, 170, 235, 255));
    }
    CamSceneHud(d, font, o, sz);
    if (Ex.camPrevMoves) CamSceneMoveLists(d, o, sz);

    const int localSlot = SideFor(kSideCam, Ex.camPrevMeP2 ? 1 : 0);   // me on Player 1 (left) unless swapped (or a side was chosen)
    camMirror = localSlot == 1;
    const int mineSlot = Ex.camSwap ? 1 - localSlot : localSlot, oppSlot = 1 - mineSlot;
    const float tile = 42.0f * OverlayScale();
    if (Ex.camPrevTiles) {   // the voice tiles with their mic / chat / camera icons, as in a fight
        for (int side = 0; side < 2; ++side) {
            const ImVec2 at = V(CamTilePos(1920.0f, 1080.0f, side, tile));
            VoiceBadges b; b.flagsKnown = true; b.chatState = 1; b.camState = VoiceChat::camMaster.load() ? 1 : 2;
            DrawVoiceTile(d, at, tile * k, font, VoiceChat::PeerView{}, true, false, false, false, false, b);
        }
    }
    const float alphaMine = std::clamp(Ex.camAlpha, 20, 100) / 100.0f, alphaOpp = std::clamp(Ex.camOppAlpha, 20, 100) / 100.0f;
    const bool live = Ex.camPrevLive;
    if (live) { VoiceChat::camLocalWantedUntil = now + 1500; camtex::Want(0, now); }   // the real camera opens only while the scene is on screen and 'live' is ticked
    const bool pic = live && camtex::Ready(0);
    const float aspect = pic && camtex::Height(0) > 0 ? static_cast<float>(camtex::Width(0)) / static_cast<float>(camtex::Height(0)) : (Ex.camAspect == 1 ? 4.0f / 3.0f : Ex.camAspect == 2 ? 1.0f : 16.0f / 9.0f);
    const char* liveMsg = nullptr;
    if (live && !pic) { const int err = VoiceChat::camError.load(); liveMsg = err == 1 ? "No camera detected" : err == 2 ? "Camera is busy or blocked" : err == 3 ? "Camera format not supported" : "Starting camera..."; }
    const ImGuiIO& io = ImGui::GetIO();
    for (int who = 0; who < 2; ++who) {   // 0 my camera, 1 the sample opponent
        const int side = who == 0 ? mineSlot : oppSlot; int& mode = who == 0 ? Ex.camPosMode : Ex.camOppPosMode;
        int& xPct = who == 0 ? Ex.camMineX : Ex.camOppX; int& yPct = who == 0 ? Ex.camMineY : Ex.camOppY;
        if (who == 0 && !Ex.camShowMine) continue;
        ImVec2 mn, mx;
        const float alphaF = who == 0 ? alphaMine : alphaOpp;
        bool picW = pic; const char* msgW = liveMsg; int slotW = 0; float aspectW = aspect;
        if (who == 1) {   // the sample opponent: my camera or a placeholder person, with the opponent blur and receive effects
            CamSampleWant(Ex.camPrevOppOwn, now, 1, Ex.camOppBlur);
            picW = camtex::Ready(4); slotW = 4;
            aspectW = picW && camtex::Height(4) > 0 ? static_cast<float>(camtex::Width(4)) / static_cast<float>(camtex::Height(4)) : 16.0f / 9.0f;
            const int err = VoiceChat::camError.load();
            msgW = picW ? nullptr : Ex.camPrevOppOwn ? (err == 1 ? "No camera detected" : err == 2 ? "Camera is busy or blocked" : err == 3 ? "Camera format not supported" : "Starting camera...") : nullptr;
        }
        CamComputeBox(1920.0f, 1080.0f, 1.0f, tile, aspectW, side, mode, xPct, yPct, 1.0f, who == 0 ? Ex.camSize : Ex.camOppSize, mn, mx);
        const ImVec2 a = V(mn), b = V(mx);
        CamDrawWindow(d, font, a, b, picW ? slotW : -1, who == 0 && Ex.camMirrorView, picW ? nullptr : msgW, k, alphaF);
        if (!picW && !msgW) DrawCamIcon(d, ImVec2((a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f), (std::min)(b.x - a.x, b.y - a.y) * 0.42f, IM_COL32(215, 215, 225, static_cast<int>(230 * alphaF)), false);
        const float fs = 12.0f * k;
        CamDrawText(d, font, fs, ImVec2(a.x + 5 * k, b.y - fs - 4 * k), IM_COL32(255, 255, 255, 255), who == 0 ? "YOU" : "OPPONENT (sample)");
        if (who == 0 && Ex.camLiveBadge) CamDrawLive(d, font, ImVec2(a.x + 5 * k, a.y + 5 * k), k, "LIVE*");
        if (who == 1) CamDrawInfo(d, font, a, k, true, -1);
        const bool pinnedW = who == 0 ? Ex.camPinMine : Ex.camPinOpp;
        if (!pinnedW) {   // every window can be dragged here unless it is pinned: the first drag turns any position into a free one
            ImGui::SetCursorScreenPos(a);
            ImGui::PushID(who);
            ImGui::InvisibleButton("##camdrag", ImVec2((std::max)(4.0f, b.x - a.x), (std::max)(4.0f, b.y - a.y)));
            if (ImGui::IsItemHovered() || ImGui::IsItemActive()) ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll);
            if (ImGui::IsItemActive() && sz.x > 0 && sz.y > 0) {
                dragging = true; if (mode < 6) mode = 7;
                xPct = std::clamp(static_cast<int>(std::lround((io.MousePos.x - o.x) / sz.x * 100.0f)), 0, 100);
                yPct = std::clamp(static_cast<int>(std::lround((io.MousePos.y - (b.y - a.y) * 0.5f - o.y) / sz.y * 100.0f)), 0, 95);
            }
            if (ImGui::IsItemDeactivated()) camSceneSaveAt = now + 1;
            ImGui::PopID();
        }
    }
    {   // the second and third camera, mine under my main window and the sample opponent's under theirs
        for (int who = 0; who < 2; ++who) {
            const int baseSide = who == 0 ? mineSlot : oppSlot;
            const bool right = baseSide == 1;
            ImVec2 bMn, bMx; bool baseShown = true;
            { int& m0 = who == 0 ? Ex.camPosMode : Ex.camOppPosMode; int& x0 = who == 0 ? Ex.camMineX : Ex.camOppX; int& y0 = who == 0 ? Ex.camMineY : Ex.camOppY;
              float asp = 16.0f / 9.0f; if (who == 0) asp = (live && camtex::Ready(0) && camtex::Height(0) > 0) ? static_cast<float>(camtex::Width(0)) / camtex::Height(0) : (Ex.camAspect == 1 ? 4.0f / 3.0f : Ex.camAspect == 2 ? 1.0f : 16.0f / 9.0f);
              CamComputeBox(1920.0f, 1080.0f, 1.0f, tile, asp, baseSide, m0, x0, y0, 1.0f, who == 0 ? Ex.camSize : Ex.camOppSize, bMn, bMx);
              if (who == 0 && !Ex.camShowMine) baseShown = false; }
            float stackX = right ? bMx.x : bMn.x, stackY = baseShown ? bMx.y + 6.0f : bMn.y;
            for (int ci = 1; ci <= 2; ++ci) {
                CamExtraCfg& c = Ex.camEx[ci - 1];
                if (Ex.camCount <= ci || (who == 0 ? !c.show : !c.oppShow)) continue;
                if (who == 1 && Ex.camWatchCount <= ci) continue;
                const int slotX = who == 0 ? 4 + ci : 4;   // my extra camera / the scene's sample opponent picture
                const bool liveX = who == 0 ? live : true;
                if (who == 0 && live) { VoiceChat::camX[ci - 1].localWantedUntil = now + 1500; camtex::Want(slotX, now); }
                const bool okX = liveX && camtex::Ready(slotX);
                const float aspX = (who == 0 ? CamExtraAspect(slotX, c.aspect) : 16.0f / 9.0f);
                int& posM = who == 0 ? c.posMode : c.oppPosMode; int& xP = who == 0 ? c.x : c.oppX; int& yP = who == 0 ? c.y : c.oppY;
                ImVec2 mn, mx;
                CamExtraBox(1920.0f, 1080.0f, 1.0f, aspX, who == 0 ? c.size : c.oppSize, posM, xP, yP, stackX, stackY, right, mn, mx);
                const ImVec2 a = V(mn), b = V(mx);
                const float alphaX = std::clamp(who == 0 ? c.alpha : c.oppAlpha, 20, 100) / 100.0f;
                CamDrawWindow(d, font, a, b, okX ? slotX : -1, who == 0 && c.mirrorView, nullptr, k, alphaX);
                if (!okX) DrawCamIcon(d, ImVec2((a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f), (std::min)(b.x - a.x, b.y - a.y) * 0.42f, IM_COL32(215, 215, 225, static_cast<int>(230 * alphaX)), false);
                const float fs = 12.0f * k;
                CamDrawText(d, font, fs, ImVec2(a.x + 5 * k, b.y - fs - 4 * k), IM_COL32(255, 255, 255, 255), who == 0 ? (ci == 1 ? "YOU - SECOND" : "YOU - THIRD") : (ci == 1 ? "OPPONENT SECOND (sample)" : "OPPONENT THIRD (sample)"));
                const bool pinnedX = who == 0 ? c.pin : c.oppPin;
                if (!pinnedX) {
                    ImGui::SetCursorScreenPos(a); ImGui::PushID(10 + who * 2 + ci);
                    ImGui::InvisibleButton("##camdragx", ImVec2((std::max)(4.0f, b.x - a.x), (std::max)(4.0f, b.y - a.y)));
                    if (ImGui::IsItemHovered() || ImGui::IsItemActive()) ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll);
                    if (ImGui::IsItemActive() && sz.x > 0 && sz.y > 0) {
                        dragging = true; posM = 1;
                        xP = std::clamp(static_cast<int>(std::lround((io.MousePos.x - o.x) / sz.x * 100.0f)), 0, 100);
                        yP = std::clamp(static_cast<int>(std::lround((io.MousePos.y - (b.y - a.y) * 0.5f - o.y) / sz.y * 100.0f)), 0, 95);
                    }
                    if (ImGui::IsItemDeactivated()) camSceneSaveAt = now + 1;
                    ImGui::PopID();
                }
                stackX = right ? mx.x : mn.x; stackY = mx.y + 6.0f;
            }
        }
    }
    d->PopClipRect();
}

// ---- the movable, resizable window (called every overlay frame; draws only when it should)
static void DrawCameraScene(const ImGuiIO& io, ImFont* font, uint64_t now) {
    const bool visible = isOpen && Ex.camPrevOn && (!Ex.camPrevHideOffTab || ImGui::GetFrameCount() - camTabFrame <= 2);   // remembered; hides on other tabs unless the tickbox is off   // menu closed or another tab: it is simply gone
    CamBgTick(visible, now);
    if (!visible || io.DisplaySize.x <= 0 || io.DisplaySize.y <= 0) return;
    if (!font) font = ImGui::GetFont();
    if (Ex.camPrevBg.size() && camBgState.load() == 2) camtex::Want(2, now);
    const float W = io.DisplaySize.x, H = io.DisplaySize.y;
    const float defW = std::clamp(W * 0.30f, 380.0f, 760.0f), defH = defW * 9.0f / 16.0f + 62.0f;
    const float pw = Ex.camPrevW > 0 ? static_cast<float>(Ex.camPrevW) : defW, ph = Ex.camPrevH > 0 ? static_cast<float>(Ex.camPrevH) : defH;
    const float px = Ex.camPrevX >= 0 ? static_cast<float>(Ex.camPrevX) : (std::max)(0.0f, W - pw - 24.0f), py = Ex.camPrevY >= 0 ? static_cast<float>(Ex.camPrevY) : 70.0f;
    ImGui::SetNextWindowPos(ImVec2(std::clamp(px, 0.0f, (std::max)(0.0f, W - 80.0f)), std::clamp(py, 0.0f, (std::max)(0.0f, H - 60.0f))), ImGuiCond_Appearing);
    ImGui::SetNextWindowSize(ImVec2(std::clamp(pw, 260.0f, W), std::clamp(ph, 170.0f, H)), ImGuiCond_Appearing);
    ImGui::SetNextWindowSizeConstraints(ImVec2(260.0f, 170.0f), ImVec2(W, H));
    bool open = true, dragging = false;
    if (ImGui::Begin("Camera scene preview##camscene", &open, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse)) {
        const ImVec2 avail = ImGui::GetContentRegionAvail();
        const float footer = ImGui::GetTextLineHeightWithSpacing();
        float sw = avail.x, sh = (std::max)(20.0f, avail.y - footer);
        if (sw / sh > 16.0f / 9.0f) sw = sh * 16.0f / 9.0f; else sh = sw * 9.0f / 16.0f;   // keep the screen's 16:9 shape
        const ImVec2 top = ImGui::GetCursorScreenPos();
        const ImVec2 o(top.x + (avail.x - sw) * 0.5f, top.y);
        if (sw >= 40.0f && sh >= 20.0f) {
            CamSceneDraw(ImGui::GetWindowDrawList(), font, o, ImVec2(sw, sh), now, dragging);
            ImGui::SetCursorScreenPos(ImVec2(top.x, top.y + sh + 2.0f));
        }
        ImGui::TextDisabled("Drag any camera window here to move it (the pin keeps one in place). The second and third camera show as you use them.");
        if (camSceneSaveAt && now >= camSceneSaveAt) { camSceneSaveAt = 0; SaveAllSettings(); }
        // remember where the user put / how big they made the window (saved once they stop moving it)
        const ImVec2 wp = ImGui::GetWindowPos(), ws = ImGui::GetWindowSize();
        const int nx = static_cast<int>(std::lround(wp.x)), ny = static_cast<int>(std::lround(wp.y)), nw = static_cast<int>(std::lround(ws.x)), nh = static_cast<int>(std::lround(ws.y));
        if (nx != Ex.camPrevX || ny != Ex.camPrevY || nw != Ex.camPrevW || nh != Ex.camPrevH) { Ex.camPrevX = nx; Ex.camPrevY = ny; Ex.camPrevW = nw; Ex.camPrevH = nh; camSceneSaveAt = now + 1000; }
    }
    ImGui::End();
    if (!open) { Ex.camPrevOn = false; SaveAllSettings(); }
}

// ---- the section in the Camera tab
static void DrawCamScenePanel(uint64_t now) {
    if (!ImGui::TreeNodeEx("Previews (see where the cameras will be)##subprev", ImGuiTreeNodeFlags_DefaultOpen)) return;
    static const ExtrasCfg def{};
    if (const int st = pickState.load(); (st == 2 || st == 3) && pickKind == 5) {
        std::wstring chosen; { std::lock_guard lock(pickMutex); chosen = pickResult; }
        if (st == 2 && !chosen.empty()) { Ex.camPrevBg = Utf8(chosen); SaveAllSettings(); CamBgFree(); camBgState = 0; camSceneStatus = "Screenshot chosen."; }
        pickState = 0;
    }
    ImGui::TextWrapped("A small movable, resizable window that shows a drawn fight screen (life bars, timer, fighters, voice tiles) with your camera and a sample opponent camera exactly where they would appear. "
        "It stays on until you hide it (by default it is only shown on this tab, see the tickbox below). Nothing is sent to anyone and the game is not touched.");
    ImGui::SeparatorText("1. Scene preview window (the drawn fight screen)");
    ImGui::Indent();
    if (ImGui::Button(Ex.camPrevOn ? "Hide the scene preview##scenebtn" : "Show the scene preview##scenebtn")) { Ex.camPrevOn = !Ex.camPrevOn; ExtrasApplyRuntime(); SaveAllSettings(); }
    Tip("Press to show or hide the floating scene preview window (drag its title bar to move it, drag its corner to resize it, X also closes it). It follows every camera setting live: position, size, shape, border, opacity, blur, icons, info tag.\n"
        "It is remembered: once on, it comes back every time the menu is opened until you press the button again. With the tickbox below ticked (default) it is hidden on other tabs and returns on the Camera tab; unticked, it stays on every tab. Drawing it costs almost nothing and only happens while the menu is open.");
    XCheck("Hide the scene preview when I leave the Camera tab", Ex.camPrevHideOffTab,
        "ON by default: the floating scene preview disappears when you open another tab, and comes back by itself when you return to the Camera tab (as long as the show / hide button above is on).\n"
        "OFF: it stays on screen on every tab while the menu is open, until you press the button again.");
    ImGui::TextDisabled("What the scene preview shows");
    ImGui::Indent();
    XCheck("Sample opponent: use my camera", Ex.camPrevOppOwn,
        "OFF by default: the sample OPPONENT window in this scene shows a drawn placeholder person (face and shoulders in front of a room), so you can see what blur, grey, pixelate, opacity and the other opponent settings do. No camera is used for it.\n"
        "ON: it shows your own camera picture instead (this opens your camera while the scene preview is on screen and releases it again shortly after).\nEither way, every opponent window setting shows on it live.");
    XCheck("My window: use my real camera", Ex.camPrevLive,
        "OFF by default: the camera windows show a camera symbol, so no camera is opened at all.\n"
        "ON: your real camera picture (with your look and effects) is shown on MY sample window (the opponent sample has its own tickbox above). This opens your camera while the preview is on screen (the same small CPU load as the 10-second preview) and releases it again shortly after you leave the tab or close the menu.");
    XCheck("Show voice tiles and icons in the scene", Ex.camPrevTiles, "Shows both players' voice tiles with their microphone, text-chat and camera icons, so you can see how the windows sit next to them. On by default.");
    XCheck("Show Special Style move-list panels", Ex.camPrevMoves, "OFF by default. Draws the move-list panels that Special Style and practice modes show at the sides (about 55-73% down the screen), so you can avoid placing a camera over them.");
    ImGui::Unindent();
    ImGui::TextDisabled("Background screenshot (scene preview only)");
    ImGui::Indent();
    ImGui::TextDisabled("Your screenshot: %s", Ex.camPrevBg.empty() ? "none (drawn scene)" : Utf8(std::filesystem::path(WidenUtf8(Ex.camPrevBg)).filename().wstring()).c_str());
    Tip("Use a screenshot of your own as the preview background (PNG, JPEG or BMP). It is only read from your disk, shrunk to at most 1280x720 in memory while the preview is on screen, and never sent anywhere.");
    const bool picking = pickState.load() == 1;
    ImGui::BeginDisabled(picking);
    if (ImGui::Button("Choose screenshot...##campv")) PickAsync(5, std::wstring());
    ImGui::EndDisabled();
    Tip("Pick a PNG, JPEG or BMP of your game. The picture is cropped to fit the preview. Windows may not read AVIF / WebP files: save the screenshot as PNG or JPEG.");
    ImGui::SameLine();
    ImGui::BeginDisabled(Ex.camPrevBg.empty());
    if (ImGui::Button("Remove screenshot##campv")) { Ex.camPrevBg.clear(); CamBgFree(); camSceneStatus = "Back to the drawn scene."; SaveAllSettings(); }
    Tip("Go back to the drawn scene.");
    ImGui::EndDisabled();
    if (camBgState.load() == 1) ImGui::TextDisabled("Loading the screenshot...");
    else if (camBgState.load() == 3 && !Ex.camPrevBg.empty()) ImGui::TextColored(ImVec4(.95f, .6f, .3f, 1), "That picture could not be read (try PNG or JPEG, under 60 MB).");
    else if (!camSceneStatus.empty()) ImGui::TextDisabled("%s", camSceneStatus.c_str());
    ImGui::Unindent();
    ImGui::Unindent();
    ImGui::SeparatorText("2. Preview on the real game screen");
    ImGui::Indent();
    CamPreviewControls(now, "pscene", false);
    ImGui::TextDisabled("Voice tiles");
    ImGui::Indent();
    XCheck("Show voice tiles and icons on the game screen", Ex.tilePreviewKeep, "OFF by default. Shows the real voice-tile preview (your tile and a '?' tile for the opponent) on the game screen while this menu is open, so you can see how the camera windows sit next to the real tiles.\nThe same setting is in the Voice tab, next to 'Preview tile position'.");
    ImGui::Unindent();
    ImGui::Unindent();
    ImGui::SeparatorText("My side for the camera windows");
    ImGui::Indent();
    ImGui::AlignTextToFramePadding(); ImGui::TextUnformatted("Camera windows: my side"); ImGui::SameLine(ImGui::GetFontSize() * 17.0f);
    SideKindCombo(kSideCam, ImGui::GetFontSize() * 9.0f, 2);   // the same setting as the Sides drop-down in the header, VOICE tab and the icon on the camera windows
    ImGui::Unindent();
    ImGui::SeparatorText("Both previews");
    ImGui::Indent();
    XCheck("Swap sides: me on Player 2 (right)", Ex.camPrevMeP2, "OFF by default: in the previews (this scene and the on-screen camera previews) you are Player 1 on the left and the sample opponent is on the right.\nTick it to put yourself on the right (Player 2). Only the previews change; in a real fight your side is found automatically (or the side you chose above).\nWhen 'Camera windows: my side' is set to left or right, the previews use that side. On Auto the previews use the side you really stand on when the game knows it (this tickbox only matters while it does not, for example in the main menu).");
    ImGui::Unindent();
    if (ImGui::Button("Reset window position and size##campv")) { Ex.camPrevX = Ex.camPrevY = Ex.camPrevW = Ex.camPrevH = -1; SaveAllSettings(); }
    Tip("Puts the preview window back at its default place (top right) and size. Hide and show it again with the button if it is already showing.");
    ImGui::SameLine();
    if (ImGui::Button("Reset scene preview##campv")) {
        Ex.camPreviewAuto = def.camPreviewAuto; Ex.camPrevMeP2 = def.camPrevMeP2; Ex.camPrevHideOffTab = def.camPrevHideOffTab; Ex.camPreviewOppAuto = def.camPreviewOppAuto; Ex.camOppPreviewOwn = def.camOppPreviewOwn; Ex.camPrevOppOwn = def.camPrevOppOwn; Ex.camPrevOn = def.camPrevOn; Ex.camPrevLive = def.camPrevLive; Ex.camPrevTiles = def.camPrevTiles; Ex.camPrevMoves = def.camPrevMoves; Ex.camPrevBg.clear();
        Ex.camPrevX = Ex.camPrevY = Ex.camPrevW = Ex.camPrevH = -1; CamBgFree(); camSceneStatus.clear(); ExtrasApplyRuntime(); SaveAllSettings();
    }
    Tip("Everything in this section back to default: preview off, camera symbols instead of your real camera, tiles on, move-list panels off, no screenshot, default window place and size.");
    ImGui::TreePop();
}
