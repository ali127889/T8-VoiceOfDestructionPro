#pragma once
// GRAPHICS chapter (menu side): the page, the looks, the hotkeys, the on-screen frame counter. Included by menu.cpp inside namespace menu, after ExtrasUI.h and WebUI.h.
// The drawing itself is in GfxFx.h (render hook); the two meet in GfxCore.h (gfx::params, gfx::status, frame times, screenshot state).
#include "GfxCore.h"

static const char* const kGfxLookNames[] = {"Natural (no change)", "Vivid", "Clear & sharp", "Soft & warm", "Cinematic", "Cool night", "Black & white", "Retro screen", "High contrast", "Custom", "Faded film", "Sepia photo", "Comic", "Neon night", "Pixel retro",
                                            "Night vision", "Thermal camera", "Old CRT monitor", "VHS tape", "Dreamy glow", "Terminal green"};
static constexpr int kGfxLookCount = 21, kGfxLookCustom = 9;   // "Custom" keeps its place (9) so older saved settings still mean the same thing

// Gradient map presets (dark, middle, bright colour, where the middle colour sits) and black & white filter mixes.
struct GfxGm { const char* name; int a, b, c, mid; };
static const GfxGm kGfxGm[] = {{"Custom", 0x000000, 0x808080, 0xFFFFFF, 50}, {"Night vision", 0x001A00, 0x1FBF1F, 0xC8FFC8, 50}, {"Thermal camera", 0x10104A, 0xE0301E, 0xFFF5A0, 45}, {"Terminal green", 0x000800, 0x00A020, 0x7CFF7C, 55},
                               {"Ice", 0x0A1E3C, 0x4FA8E0, 0xF0FAFF, 50}, {"Fire", 0x1A0000, 0xE04010, 0xFFE060, 50}, {"Sunset", 0x2B1055, 0xD8456B, 0xFFD27A, 50}, {"Teal & orange", 0x0B3C49, 0x8A8A7A, 0xFFB066, 50},
                               {"Sepia ink", 0x1A1008, 0x8A6A44, 0xF2E2C0, 50}, {"Amber monitor", 0x120800, 0xB86A00, 0xFFD060, 50}};
static constexpr int kGfxGmCount = 10;
struct GfxMono { const char* name; int r, g, b; };
static const GfxMono kGfxMono[] = {{"Normal (as the eye sees it)", 30, 59, 11}, {"Red filter (dark skies, bright skin)", 90, 10, 0}, {"Orange filter", 70, 30, 0}, {"Yellow filter", 50, 50, 0}, {"Green filter (bright plants)", 10, 80, 10},
                                   {"Blue filter (bright skies)", 0, 15, 85}, {"Infrared style", -20, 150, -30}};
static constexpr int kGfxMonoCount = 7, kGfxMonoCustom = 7;

static void GfxClearLook() {   // every look slider back to no change (switch, strength, frame settings, guides, screenshot options and hotkeys are not part of a look)
    GfxCfg& g = Ex.gfx; const GfxCfg d;
    g.bright = d.bright; g.contrast = d.contrast; g.sat = d.sat; g.gamma = d.gamma; g.warm = d.warm; g.tint = d.tint; g.sharp = d.sharp; g.vig = d.vig; g.vigSoft = d.vigSoft; g.grain = d.grain; g.scan = d.scan; g.bars = d.bars;
    g.vibrance = d.vibrance; g.hue = d.hue; g.shadows = d.shadows; g.highlights = d.highlights; g.blackPt = d.blackPt; g.whitePt = d.whitePt; g.gainR = d.gainR; g.gainG = d.gainG; g.gainB = d.gainB; g.fade = d.fade;
    g.tone = d.tone; g.toneStr = d.toneStr; g.duoA = d.duoA; g.duoB = d.duoB; g.chroma = d.chroma; g.pixel = d.pixel; g.poster = d.poster; g.outline = d.outline; g.vigShape = d.vigShape; g.vigCol = d.vigCol;
    g.zoom = d.zoom; g.panX = d.panX; g.panY = d.panY; g.mirror = d.mirror; g.crtCurve = d.crtCurve; g.crtMask = d.crtMask; g.crtGlow = d.crtGlow; g.wobble = d.wobble; g.flicker = d.flicker; g.pulse = d.pulse;
    g.monoAmt = d.monoAmt; g.monoR = d.monoR; g.monoG = d.monoG; g.monoB = d.monoB; g.monoPreset = d.monoPreset; g.cbSim = d.cbSim; g.cbSimStr = d.cbSimStr;
    g.gmAmt = d.gmAmt; g.gmMid = d.gmMid; g.gmPreset = d.gmPreset; g.gmA = d.gmA; g.gmB = d.gmB; g.gmC = d.gmC; g.stAmt = d.stAmt; g.stBal = d.stBal; g.stSh = d.stSh; g.stHi = d.stHi; g.dither = d.dither;
    g.blurSoft = d.blurSoft; g.blurSize = d.blurSize; g.clarity = d.clarity; g.glow = d.glow; g.glowThr = d.glowThr; g.lutAmt = d.lutAmt;
}
static void GfxSetGm(int preset) {   // a gradient map preset: sets the three colours and turns the map on
    Ex.gfx.gmPreset = preset; const GfxGm& m = kGfxGm[preset];
    Ex.gfx.gmA = m.a; Ex.gfx.gmB = m.b; Ex.gfx.gmC = m.c; Ex.gfx.gmMid = m.mid; if (Ex.gfx.gmAmt == 0) Ex.gfx.gmAmt = 100;
}
static gfx::Params gfxFadeFrom; static uint64_t gfxFadeStart = 0;   // smooth look changes: where the fade starts from, and when
static void GfxApplyLook(int p) {
    if (Ex.gfx.smooth && Ex.gfx.on) { gfxFadeFrom = gfx::params; gfxFadeStart = GetTickCount64(); }
    gfx::LogLine(gfx::logFx, "look: picked '%s' (smooth fade %s)", kGfxLookNames[std::clamp(p, 0, kGfxLookCount - 1)], (Ex.gfx.smooth && Ex.gfx.on) ? "on" : "off");
    GfxClearLook(); GfxCfg& g = Ex.gfx; g.look = p;
    switch (p) {
    case 1: g.sat = 130; g.contrast = 108; g.sharp = 35; break;
    case 2: g.sharp = 60; g.contrast = 105; break;
    case 3: g.warm = 20; g.bright = 4; g.contrast = 95; g.sat = 105; g.vig = 20; break;
    case 4: g.contrast = 115; g.sat = 90; g.warm = 8; g.vig = 45; g.vigSoft = 60; g.bars = 10; break;
    case 5: g.warm = -25; g.bright = -6; g.sat = 90; g.vig = 30; break;
    case 6: g.sat = 0; g.contrast = 112; break;
    case 7: g.scan = 40; g.grain = 20; g.vig = 40; g.sat = 115; break;
    case 8: g.contrast = 130; g.sat = 120; g.sharp = 40; g.gamma = 95; break;
    case 10: g.fade = 25; g.contrast = 92; g.sat = 85; g.warm = 10; g.grain = 20; g.vig = 25; g.highlights = -10; break;                 // Faded film
    case 11: g.tone = 1; g.toneStr = 100; g.contrast = 105; g.vig = 35; g.grain = 10; break;                                           // Sepia photo
    case 12: g.outline = 70; g.poster = 10; g.sat = 140; g.contrast = 115; g.sharp = 20; break;                                        // Comic
    case 13: g.sat = 130; g.vibrance = 40; g.contrast = 120; g.shadows = -20; g.highlights = 10; g.chroma = 30; g.vig = 30; g.warm = -20; break;   // Neon night
    case 14: g.pixel = 4; g.poster = 8; g.sat = 120; g.scan = 20; break;                                                               // Pixel retro
    case 15: GfxSetGm(1); g.grain = 30; g.vig = 40; g.sharp = 20; g.bright = 8; g.contrast = 115; g.glow = 25; g.glowThr = 50; break;   // Night vision
    case 16: GfxSetGm(2); g.contrast = 105; g.blurSoft = 10; break;                                                                      // Thermal camera
    case 17: g.crtCurve = 30; g.crtMask = 35; g.scan = 35; g.crtGlow = 60; g.vig = 35; g.chroma = 12; g.contrast = 110; g.bright = 3; g.glow = 20; break;   // Old CRT monitor
    case 18: g.wobble = 35; g.chroma = 30; g.grain = 25; g.scan = 15; g.sat = 85; g.fade = 15; g.flicker = 15; g.blurSoft = 12; g.contrast = 95; g.warm = 8; break;   // VHS tape
    case 19: g.glow = 60; g.glowThr = 45; g.blurSoft = 15; g.sat = 108; g.warm = 10; g.contrast = 95; g.vig = 15; break;                 // Dreamy glow
    case 20: GfxSetGm(3); g.scan = 30; g.crtMask = 20; g.glow = 35; g.glowThr = 40; g.vig = 40; g.contrast = 110; break;                // Terminal green
    default: break;
    }
}
static void GfxNextLook() {   // hotkey: next ready-made look (skips "Custom"), turns the effects on
    static const int order[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20};
    constexpr int n = static_cast<int>(sizeof order / sizeof order[0]);
    int at = -1; for (int i = 0; i < n; ++i) if (order[i] == Ex.gfx.look) at = i;
    const int next = order[(at + 1) % n];
    GfxApplyLook(next); Ex.gfx.on = next != 0 || Ex.gfx.on; SaveAllSettings();
    Notify("GRAPHICS LOOK", kGfxLookNames[next], 2.0);
}
// Copies the chosen look to the render hook (every frame; cheap).
static void GfxUnpack(int v, float out[3]) { out[0] = ((v >> 16) & 255) / 255.0f; out[1] = ((v >> 8) & 255) / 255.0f; out[2] = (v & 255) / 255.0f; }
static int GfxPack(const float c[3]) { const auto b = [](float x) { return static_cast<int>(std::clamp(x, 0.0f, 1.0f) * 255.0f + 0.5f); }; return (b(c[0]) << 16) | (b(c[1]) << 8) | b(c[2]); }
static std::wstring GfxLogDir(const std::string& d) { return d.empty() ? SettingsDir().wstring() : WidenUtf8(d); }
static std::string gfxLogStatus[4];   // short messages under the three log boxes
static std::wstring GfxShotFolder() { return Ex.gfx.shotDirOwn.empty() ? (SettingsDir() / "screenshots").wstring() : WidenUtf8(Ex.gfx.shotDirOwn); }
static void GfxPush() {
    const GfxCfg& g = Ex.gfx; gfx::Params& p = gfx::params;
    p.on = g.on; p.bright = g.bright / 100.0f; p.contrast = g.contrast / 100.0f; p.sat = g.sat / 100.0f; p.gamma = g.gamma / 100.0f;
    p.warm = g.warm / 100.0f; p.tint = g.tint / 100.0f; p.sharp = g.sharp / 100.0f; p.vig = g.vig / 100.0f; p.vigSoft = g.vigSoft / 100.0f;
    p.grain = g.grain / 100.0f; p.scan = g.scan / 100.0f; p.bars = g.bars / 100.0f; p.cb = g.cb; p.cbStr = g.cbStr / 100.0f;
    p.split = g.split; p.splitPos = g.splitPos / 100.0f; p.fpsCap = g.fpsCap; p.fpsShow = g.fpsShow;
    p.strength = g.strength / 100.0f; p.vibrance = g.vibrance / 100.0f; p.hue = g.hue * 3.14159265f / 180.0f; p.fade = g.fade / 100.0f;
    p.shadows = g.shadows / 100.0f; p.highlights = g.highlights / 100.0f; p.blackPt = g.blackPt / 100.0f; p.whitePt = (std::max)(g.whitePt, g.blackPt + 10) / 100.0f;
    p.gainR = g.gainR / 100.0f; p.gainG = g.gainG / 100.0f; p.gainB = g.gainB / 100.0f; p.tone = g.tone; p.toneStr = g.toneStr / 100.0f;
    p.chroma = g.chroma / 100.0f; p.pixel = static_cast<float>(g.pixel); p.poster = static_cast<float>(g.poster); p.outline = g.outline / 100.0f; p.vigShape = g.vigShape;
    GfxUnpack(g.duoA, p.duoA); GfxUnpack(g.duoB, p.duoB); GfxUnpack(g.vigCol, p.vigCol);
    p.zoom = g.zoom / 100.0f; p.panX = g.panX / 100.0f; p.panY = g.panY / 100.0f; p.mirror = g.mirror;
    p.crtCurve = g.crtCurve / 100.0f; p.crtMask = g.crtMask / 100.0f; p.crtGlow = g.crtGlow / 100.0f; p.wobble = g.wobble / 100.0f; p.flicker = g.flicker / 100.0f; p.pulse = g.pulse / 100.0f;
    p.monoAmt = g.monoAmt / 100.0f; p.monoW[0] = g.monoR / 100.0f; p.monoW[1] = g.monoG / 100.0f; p.monoW[2] = g.monoB / 100.0f; p.cbSim = g.cbSim; p.cbSimStr = g.cbSimStr / 100.0f;
    p.gmAmt = g.gmAmt / 100.0f; p.gmMid = g.gmMid / 100.0f; GfxUnpack(g.gmA, p.gmA); GfxUnpack(g.gmB, p.gmB); GfxUnpack(g.gmC, p.gmC);
    p.stAmt = g.stAmt / 100.0f; p.stBal = g.stBal / 100.0f; GfxUnpack(g.stSh, p.stSh); GfxUnpack(g.stHi, p.stHi); p.dither = g.dither / 100.0f;
    p.blurSoft = g.blurSoft / 100.0f; p.blurSize = g.blurSize / 10.0f; p.clarity = g.clarity / 100.0f; p.glow = g.glow / 100.0f; p.glowThr = g.glowThr / 100.0f; p.lutAmt = g.lutAmt / 100.0f;
    p.shotFmt = g.shotFmt; p.jpgQ = g.jpgQ; p.shotClip = g.shotClip;
    static std::wstring dir, pat; static std::string dirSrc, patSrc;
    if (dir.empty() || dirSrc != g.shotDirOwn) { dirSrc = g.shotDirOwn; if (kv::userSettings || !g.shotDirOwn.empty()) dir = GfxShotFolder(); }
    if (patSrc != g.shotPattern || pat.empty()) { patSrc = g.shotPattern; pat = WidenUtf8(g.shotPattern); }
    if (p.shotDir != dir) p.shotDir = dir;
    if (p.shotPattern != pat) p.shotPattern = pat;
    if (g.smooth && gfxFadeStart) {   // a look was just picked: blend from the old picture to the new one
        const float t = static_cast<float>(GetTickCount64() - gfxFadeStart) / 400.0f;
        if (t >= 1.0f) gfxFadeStart = 0;
        else { const float e = t * t * (3.0f - 2.0f * t); p = gfx::Lerp(gfxFadeFrom, p, e); }
    }
}
static void GfxToggle() {
    Ex.gfx.on = !Ex.gfx.on; SaveAllSettings();
    gfx::LogLine(gfx::logFx, "effects switch turned %s with the hotkey", Ex.gfx.on ? "ON" : "off");
    Notify(Ex.gfx.on ? "GRAPHICS EFFECTS ON" : "GRAPHICS EFFECTS OFF", Ex.gfx.on ? "Your chosen look is drawn on the game picture." : "The game picture is untouched.", 2.5);
}
static void GfxShot() { gfx::RequestShot(); }
// Guides: thin lines drawn on the overlay only (never in screenshots, never part of the game picture).
static void GfxGuides(const ImGuiIO& io) {
    const GfxCfg& g = Ex.gfx;
    if (!g.guides) return;
    const float W = io.DisplaySize.x, H = io.DisplaySize.y; if (W < 8 || H < 8) return;
    const float scale = (std::max)(0.5f, H / 1080.0f);
    float rgb[3]; GfxUnpack(g.gCol, rgb);
    const ImU32 col = IM_COL32(static_cast<int>(rgb[0] * 255), static_cast<int>(rgb[1] * 255), static_cast<int>(rgb[2] * 255), static_cast<int>(g.gAlpha * 2.55f));
    const float th = (std::max)(1.0f, g.gThick * scale);
    ImDrawList* d = ImGui::GetForegroundDrawList();
    if (g.gThirds) {
        for (int i = 1; i <= 2; ++i) { d->AddLine(ImVec2(W * i / 3.0f, 0), ImVec2(W * i / 3.0f, H), col, th); d->AddLine(ImVec2(0, H * i / 3.0f), ImVec2(W, H * i / 3.0f), col, th); }
    }
    if (g.gSafe) {   // action safe (90 %) and title safe (80 %)
        d->AddRect(ImVec2(W * 0.05f, H * 0.05f), ImVec2(W * 0.95f, H * 0.95f), col, 0.0f, 0, th);
        d->AddRect(ImVec2(W * 0.10f, H * 0.10f), ImVec2(W * 0.90f, H * 0.90f), col, 0.0f, 0, th);
    }
    if (g.gAspect > 0) {
        static const float ratios[] = {0.0f, 16.0f / 9.0f, 21.0f / 9.0f, 4.0f / 3.0f, 1.0f};
        const float r = ratios[std::clamp(g.gAspect, 0, 4)]; float bw = W, bh = W / r;
        if (bh > H) { bh = H; bw = H * r; }
        const float x0 = (W - bw) * 0.5f, y0 = (H - bh) * 0.5f;
        d->AddRect(ImVec2(x0, y0), ImVec2(x0 + bw, y0 + bh), col, 0.0f, 0, th);
    }
    if (g.gCross) {
        const float len = g.gSize * scale * 2.0f, gap = 4.0f * scale, cx = W * 0.5f, cy = H * 0.5f;
        d->AddLine(ImVec2(cx - gap - len, cy), ImVec2(cx - gap, cy), col, th); d->AddLine(ImVec2(cx + gap, cy), ImVec2(cx + gap + len, cy), col, th);
        d->AddLine(ImVec2(cx, cy - gap - len), ImVec2(cx, cy - gap), col, th); d->AddLine(ImVec2(cx, cy + gap), ImVec2(cx, cy + gap + len), col, th);
    }
    if (g.gDot) d->AddCircleFilled(ImVec2(W * 0.5f, H * 0.5f), (std::max)(1.5f, g.gSize * scale * 0.25f), col, 24);
}
// File choosers finished (colour table, screenshot folder): picked up here, every frame, whichever tab is open.
static void GfxPickDone() {
    const int st = pickState.load(); if ((st != 2 && st != 3) || (pickKind < 14 || pickKind > 19)) return;
    std::wstring chosen; { std::lock_guard lock(pickMutex); chosen = pickResult; }
    const int kind = pickKind; pickState = 0;
    if (st != 2 || chosen.empty()) return;
    if (kind == 14) { Ex.gfx.lutFile = Utf8(chosen); Ex.gfx.look = kGfxLookCustom; if (Ex.gfx.lutAmt == 0) Ex.gfx.lutAmt = 100; gfx::LutLoad(chosen); SaveAllSettings(); }
    else if (kind == 15) { Ex.gfx.shotDirOwn = Utf8(chosen); SaveAllSettings(); }
    else {
        const int i = kind - 16; (i == 0 ? Ex.gfx.logFxDir : i == 1 ? Ex.gfx.logFramesDir : i == 2 ? Ex.gfx.logSetupDir : Ex.gfx.logEngDir) = Utf8(chosen); SaveAllSettings();
        gfxLogStatus[i] = "The log file will now be written in: " + Utf8(chosen);
    }
}
// Engine & FPS log: the engine part writes its lines through this (one helper thread does the file work); the frame-rate counters follow the tickbox.
static void EngineLogSink(const std::string& line) { if (gfx::logEng.on.load()) gfx::LogLine(gfx::logEng, "%s", line.c_str()); }
static void EngineLogTick() {
    static bool init = false; static unsigned gen = ~0u;
    if (!init) { init = true; t8e::g_logSink = &EngineLogSink; }
    t8e::Diagnostics::SetEnabled(Ex.gfx.logEng && Ex.gfx.logEngCnt);
    t8e::NetworkLag::SetOnlineNow(VoiceChat::onlineMatchOpen.load() || VoiceChat::matchVoicePair.present);   // which input delay setting applies
    if (gfx::logEng.on.load() && gen != gfx::logEng.gen.load()) {   // the log was just started: add what happened before
        gen = gfx::logEng.gen.load();
        for (const std::string& l : t8e::LogRecent()) gfx::LogLine(gfx::logEng, "(earlier) %s", l.c_str());
    }
}
// Every frame: hands the look to the render hook, reports a finished screenshot, draws the guides and the small frame counter.
static bool gfxDirty = false;   // a colour picker changed: save once the mouse button is up (not on every frame of a drag)
static void GfxFrame(const ImGuiIO& io, ImFont* font) {
    GfxPush();
    static bool first = true;
    if (first) { first = false; gfx::shotCounter = Ex.gfx.shotN; if (!Ex.gfx.lutFile.empty()) gfx::LutLoad(WidenUtf8(Ex.gfx.lutFile)); }
    GfxPickDone();
    {   // log files: opened / closed here (cheap while nothing changes)
        const GfxCfg& lg = Ex.gfx;
        if (lg.logFx) gfx::LogSet(gfx::logFx, true, GfxLogDir(lg.logFxDir)); else gfx::LogSet(gfx::logFx, false, L"");
        if (lg.logFrames) gfx::LogSet(gfx::logFrames, true, GfxLogDir(lg.logFramesDir)); else gfx::LogSet(gfx::logFrames, false, L"");
        if (lg.logSetup) gfx::LogSet(gfx::logSetup, true, GfxLogDir(lg.logSetupDir)); else gfx::LogSet(gfx::logSetup, false, L"");
        if (lg.logEng) gfx::LogSet(gfx::logEng, true, GfxLogDir(lg.logEngDir)); else gfx::LogSet(gfx::logEng, false, L"");
        EngineLogTick();
        if (gfx::logFx.on.load()) {   // guides: written when they change (and once when the log starts)
            static std::string last; static unsigned gen = ~0u;
            char b[200]; snprintf(b, sizeof b, "guides: master %s | thirds %d safe %d cross %d dot %d frame %d | opacity %d%% thickness %d size %d", lg.guides ? "ON" : "off", lg.gThirds, lg.gSafe, lg.gCross, lg.gDot, lg.gAspect, lg.gAlpha, lg.gThick, lg.gSize);
            if (gen != gfx::logFx.gen.load()) { gen = gfx::logFx.gen.load(); last.clear(); }
            if (last != b) { last = b; gfx::LogLine(gfx::logFx, "%s | overlay %.0fx%.0f", b, io.DisplaySize.x, io.DisplaySize.y); }
        }
    }
    if (const int n = gfx::shotCounter.load(); n != Ex.gfx.shotN) { Ex.gfx.shotN = n; gfxDirty = true; }   // the screenshot number moved on: remember it
    if (hk::Valid(Ex.gfx.peekKey) && Ex.gfx.on && !bindingExtra && !io.WantTextInput) {   // hold the key: the untouched game
        DWORD process = 0; GetWindowThreadProcessId(GetForegroundWindow(), &process);
        if (process == GetCurrentProcessId() && hk::Held(Ex.gfx.peekKey)) gfx::params.on = false;
    }
    if (gfxDirty && !ImGui::IsMouseDown(0)) { gfxDirty = false; SaveAllSettings(); }
    static unsigned seen = 0;
    const unsigned sq = gfx::shotSeq.load();
    if (sq != seen) { seen = sq; std::string m; { std::lock_guard lock(gfx::shotMutex); m = gfx::shotMsg; } Notify("SCREENSHOT", m.c_str(), 5.0); }
    GfxGuides(io);
    if (!Ex.gfx.fpsShow || gfx::fps <= 0.0f) return;
    char text[48]; snprintf(text, sizeof text, "%.0f FPS   %.1f ms", gfx::fps, gfx::frameMs);
    const float scale = (std::max)(0.5f, io.DisplaySize.y / 1080.0f); const float size = 20.0f * scale; ImFont* f = font ? font : ImGui::GetFont();
    const ImVec2 ts = f->CalcTextSizeA(size, 10000.0f, 0.0f, text); const float m = 12.0f * scale, pad = 5.0f * scale;
    const int c = std::clamp(Ex.gfx.fpsCorner, 0, 3);
    const ImVec2 pos((c & 1) ? io.DisplaySize.x - ts.x - m - pad : m + pad, (c & 2) ? io.DisplaySize.y - ts.y - m - pad : m + pad);
    ImDrawList* draw = ImGui::GetForegroundDrawList();
    draw->AddRectFilled(ImVec2(pos.x - pad, pos.y - pad), ImVec2(pos.x + ts.x + pad, pos.y + ts.y + pad), IM_COL32(0, 0, 0, 150), 4.0f * scale);
    draw->AddText(f, size, pos, IM_COL32(235, 235, 235, 255), text);
}

// ---- the page
static bool GfxSlider(const char* id, const char* label, int* v, int lo, int hi, int def, const char* fmt, const char* tip, bool marksCustom = true) {
    ImGui::PushID(id);
    const int before = *v;
    ImGui::SetNextItemWidth(260.0f);
    ImGui::SliderInt("##s", v, lo, hi, fmt);
    if (ImGui::IsItemDeactivatedAfterEdit()) SaveAllSettings();
    Tip(tip);
    ImGui::SameLine();
    if (ImGui::SmallButton("Reset")) { *v = def; SaveAllSettings(); }
    Tip("Puts just this one setting back to its default.");
    ImGui::SameLine(); ImGui::TextUnformatted(label);
    ImGui::PopID();
    const bool changed = *v != before;
    if (changed && marksCustom) Ex.gfx.look = kGfxLookCustom;
    return changed;
}
static void GfxColour(const char* id, const char* label, int* packed, const char* tip, bool marksCustom = true) {   // a colour swatch: click it to pick
    float c[3]; GfxUnpack(*packed, c);
    ImGui::PushID(id);
    if (ImGui::ColorEdit3("##c", c, ImGuiColorEditFlags_NoInputs)) { *packed = GfxPack(c); if (marksCustom) Ex.gfx.look = kGfxLookCustom; gfxDirty = true; }
    Tip(tip);
    ImGui::SameLine(); ImGui::TextUnformatted(label);
    ImGui::PopID();
}
struct GfxSetup { bool dinput8 = false, winmm = false, dxgi = false, reshadeIni = false, reshadeLoaded = false, fsrFile = false, fsrLoaded = false; std::vector<std::string> asi; std::string dir; };
static GfxSetup GfxScan(bool force) {   // looks at the game folder (and what is loaded) only when asked: when the tab is opened or Refresh is pressed
    static GfxSetup s;
    if (!force && !s.dir.empty()) return s;
    s = GfxSetup{};
    wchar_t buf[MAX_PATH] = {}; GetModuleFileNameW(nullptr, buf, MAX_PATH);
    const std::filesystem::path d = std::filesystem::path(buf).parent_path(); std::error_code ec;
    s.dir = Utf8(d.wstring());
    const auto has = [&](const wchar_t* n) { return std::filesystem::exists(d / n, ec); };
    s.dinput8 = has(L"dinput8.dll"); s.winmm = has(L"winmm.dll"); s.dxgi = has(L"dxgi.dll"); s.reshadeIni = has(L"ReShade.ini");
    s.reshadeLoaded = GetModuleHandleW(L"ReShade64.dll") != nullptr || GetModuleHandleW(L"ReShade.dll") != nullptr;
    s.fsrFile = has(L"FSR2FSR3.asi") || std::filesystem::exists(d / L"scripts" / L"FSR2FSR3.asi", ec);
    s.fsrLoaded = GetModuleHandleW(L"FSR2FSR3.asi") != nullptr;
    for (const std::filesystem::path& dir : {d, d / L"scripts", d / L"plugins"}) {
        for (const auto& e : std::filesystem::directory_iterator(dir, ec)) {
            if (s.asi.size() >= 30) break;
            std::wstring ext = e.path().extension().wstring(); for (auto& ch : ext) ch = static_cast<wchar_t>(towlower(ch));
            if (ext == L".asi") s.asi.push_back(Utf8(e.path().filename().wstring()));
        }
        ec.clear();
    }
    return s;
}
// ---- resets (every group has its own; the page has one for everything)
static void GfxResetMaster() { GfxCfg& g = Ex.gfx; const GfxCfg d; g.on = d.on; g.strength = d.strength; g.smooth = d.smooth; g.split = d.split; g.splitPos = d.splitPos; SaveAllSettings(); }
static void GfxResetColour() { GfxCfg& g = Ex.gfx; const GfxCfg d; g.bright = d.bright; g.contrast = d.contrast; g.sat = d.sat; g.gamma = d.gamma; g.warm = d.warm; g.tint = d.tint; g.vibrance = d.vibrance; g.hue = d.hue; g.shadows = d.shadows; g.highlights = d.highlights; g.blackPt = d.blackPt; g.whitePt = d.whitePt; g.gainR = d.gainR; g.gainG = d.gainG; g.gainB = d.gainB; g.fade = d.fade; g.look = kGfxLookCustom; SaveAllSettings(); }
static void GfxResetStyle() { GfxCfg& g = Ex.gfx; const GfxCfg d; g.vig = d.vig; g.vigSoft = d.vigSoft; g.vigShape = d.vigShape; g.vigCol = d.vigCol; g.chroma = d.chroma; g.grain = d.grain; g.scan = d.scan; g.pixel = d.pixel; g.poster = d.poster; g.outline = d.outline; g.bars = d.bars; g.look = kGfxLookCustom; SaveAllSettings(); }
static void GfxResetLookTab() { GfxResetColour(); GfxResetStyle(); Ex.gfx.sharp = GfxCfg().sharp; Ex.gfx.look = 0; SaveAllSettings(); }
static void GfxResetMono() { GfxCfg& g = Ex.gfx; const GfxCfg d; g.monoAmt = d.monoAmt; g.monoR = d.monoR; g.monoG = d.monoG; g.monoB = d.monoB; g.monoPreset = d.monoPreset; g.look = kGfxLookCustom; SaveAllSettings(); }
static void GfxResetGm() { GfxCfg& g = Ex.gfx; const GfxCfg d; g.gmAmt = d.gmAmt; g.gmMid = d.gmMid; g.gmPreset = d.gmPreset; g.gmA = d.gmA; g.gmB = d.gmB; g.gmC = d.gmC; g.look = kGfxLookCustom; SaveAllSettings(); }
static void GfxResetSplitTone() { GfxCfg& g = Ex.gfx; const GfxCfg d; g.stAmt = d.stAmt; g.stBal = d.stBal; g.stSh = d.stSh; g.stHi = d.stHi; g.look = kGfxLookCustom; SaveAllSettings(); }
static void GfxResetTone() { GfxCfg& g = Ex.gfx; const GfxCfg d; g.tone = d.tone; g.toneStr = d.toneStr; g.duoA = d.duoA; g.duoB = d.duoB; g.look = kGfxLookCustom; SaveAllSettings(); }
static void GfxResetLut() { GfxCfg& g = Ex.gfx; const GfxCfg d; g.lutAmt = d.lutAmt; g.lutFile.clear(); gfx::LutClear(); g.look = kGfxLookCustom; SaveAllSettings(); }
static void GfxResetCb() { GfxCfg& g = Ex.gfx; const GfxCfg d; g.cb = d.cb; g.cbStr = d.cbStr; g.cbSim = d.cbSim; g.cbSimStr = d.cbSimStr; SaveAllSettings(); }
static void GfxResetColourTools() { GfxResetMono(); GfxResetGm(); GfxResetSplitTone(); GfxResetTone(); GfxResetLut(); GfxResetCb(); Ex.gfx.dither = GfxCfg().dither; SaveAllSettings(); }
static void GfxResetZoom() { GfxCfg& g = Ex.gfx; const GfxCfg d; g.zoom = d.zoom; g.panX = d.panX; g.panY = d.panY; g.mirror = d.mirror; g.look = kGfxLookCustom; SaveAllSettings(); }
static void GfxResetCrt() { GfxCfg& g = Ex.gfx; const GfxCfg d; g.crtCurve = d.crtCurve; g.crtMask = d.crtMask; g.crtGlow = d.crtGlow; g.look = kGfxLookCustom; SaveAllSettings(); }
static void GfxResetAnim() { GfxCfg& g = Ex.gfx; const GfxCfg d; g.flicker = d.flicker; g.wobble = d.wobble; g.pulse = d.pulse; g.look = kGfxLookCustom; SaveAllSettings(); }
static void GfxResetShape() { GfxResetZoom(); GfxResetCrt(); GfxResetAnim(); }
static void GfxResetBlur() { GfxCfg& g = Ex.gfx; const GfxCfg d; g.blurSoft = d.blurSoft; g.blurSize = d.blurSize; g.clarity = d.clarity; g.glow = d.glow; g.glowThr = d.glowThr; g.look = kGfxLookCustom; SaveAllSettings(); }
static void GfxResetGuides() { GfxCfg& g = Ex.gfx; const GfxCfg d; g.guides = d.guides; g.gThirds = d.gThirds; g.gCross = d.gCross; g.gDot = d.gDot; g.gSafe = d.gSafe; g.gAspect = d.gAspect; g.gCol = d.gCol; g.gAlpha = d.gAlpha; g.gSize = d.gSize; g.gThick = d.gThick; SaveAllSettings(); }
static void GfxResetFramesTab() { GfxCfg& g = Ex.gfx; const GfxCfg d; g.fpsCap = 0; g.fpsShow = false; g.fpsCorner = 1; g.graph = true; g.shotFmt = d.shotFmt; g.jpgQ = d.jpgQ; g.shotClip = d.shotClip; g.shotPattern = d.shotPattern; g.shotDirOwn.clear(); g.shotN = 1; gfx::shotCounter = 1; g.logFrames = false; g.logFramesDir.clear(); SaveAllSettings(); }
static void GfxResetAll() {   // everything on the Graphics page; the four hotkeys are kept
    const GfxCfg keep = Ex.gfx; GfxCfg d; d.key = keep.key; d.shotKey = keep.shotKey; d.peekKey = keep.peekKey; d.nextKey = keep.nextKey; Ex.gfx = d;
    gfx::LutClear(); gfx::shotCounter = 1; t8e::ResetToDefaults(); { const int k = Ex.eov.key; Ex.eov = EngOvCfg(); Ex.eov.key = k; } { const int k = Ex.enet.key; Ex.enet = EngNetCfg(); Ex.enet.key = k; } SaveAllSettings();
}
static bool GfxResetButton(const char* label, const char* tip) { const bool hit = ImGui::SmallButton(label); Tip(tip); return hit; }

static void GfxGradientPreview(int a, int b, int c, int mid) {   // a small strip showing the three colours blending
    const ImVec2 p = ImGui::GetCursorScreenPos(); const float w = 260.0f, h = 14.0f; ImDrawList* d = ImGui::GetWindowDrawList();
    const auto col = [](int v) { return IM_COL32((v >> 16) & 255, (v >> 8) & 255, v & 255, 255); };
    const float xm = p.x + w * mid / 100.0f;
    d->AddRectFilledMultiColor(p, ImVec2(xm, p.y + h), col(a), col(b), col(b), col(a));
    d->AddRectFilledMultiColor(ImVec2(xm, p.y), ImVec2(p.x + w, p.y + h), col(b), col(c), col(c), col(b));
    d->AddRect(p, ImVec2(p.x + w, p.y + h), IM_COL32(255, 255, 255, 70));
    ImGui::Dummy(ImVec2(w, h));
}

// ---- log file boxes (one per log: EFFECTS, FRAMES & SCREENSHOTS, SETUP). All default OFF; the file goes next to the settings unless you pick another folder.
static void DrawGfxLogBox(int idx, const char* tickLabel, const char* tickTip, const char* what) {
    GfxCfg& g = Ex.gfx;
    bool& on = idx == 0 ? g.logFx : idx == 1 ? g.logFrames : idx == 2 ? g.logSetup : g.logEng;
    std::string& dir = idx == 0 ? g.logFxDir : idx == 1 ? g.logFramesDir : idx == 2 ? g.logSetupDir : g.logEngDir;
    gfx::LogCh& ch = idx == 0 ? gfx::logFx : idx == 1 ? gfx::logFrames : idx == 2 ? gfx::logSetup : gfx::logEng;
    ImGui::PushID(7000 + idx);
    if (ImGui::Checkbox(tickLabel, &on)) { SaveAllSettings(); gfxLogStatus[idx].clear(); }
    LwHere(idx == 3 ? 16 : 4 + idx, on);
    Tip(tickTip);
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 40.0f); ImGui::TextDisabled("%s", what); ImGui::PopTextWrapPos();
    const std::filesystem::path file = std::filesystem::path(GfxLogDir(dir)) / ch.name;
    ImGui::TextDisabled("Log file: %s", Utf8(file.wstring()).c_str());
    if (on && !ch.on.load()) ImGui::TextColored(ImVec4(1, 0.6f, 0.3f, 1), "The log file could not be created in this folder. Choose another folder.");
    const bool picking = pickState.load() == 1;
    ImGui::BeginDisabled(picking);
    if (ImGui::Button("Choose folder...")) PickAsync(16 + idx, GfxLogDir(dir));
    ImGui::EndDisabled();
    Tip("Choose the folder the log file is written to. It is saved with your settings.");
    ImGui::SameLine();
    ImGui::BeginDisabled(dir.empty());
    if (ImGui::Button("Use default folder")) { dir.clear(); SaveAllSettings(); gfxLogStatus[idx] = "The log file is back next to the settings."; }
    ImGui::EndDisabled();
    Tip("Puts the log file back next to your settings file.");
    ImGui::SameLine();
    if (ImGui::Button("Open folder")) { std::error_code ec; std::filesystem::create_directories(GfxLogDir(dir), ec); const std::wstring d = GfxLogDir(dir); ShellExecuteW(nullptr, L"open", d.c_str(), nullptr, nullptr, SW_SHOWNORMAL); }
    Tip("Opens the folder in Windows Explorer.");
    ImGui::SameLine();
    if (ImGui::Button("Delete log")) { std::error_code ec; std::filesystem::remove(file, ec); gfxLogStatus[idx] = "Log file deleted."; }
    Tip("Deletes the log file. It is created again while the tickbox is on.");
    ImGui::SameLine();
    if (ImGui::Button("Reset log settings")) { on = false; dir.clear(); SaveAllSettings(); gfxLogStatus[idx] = "Log turned off and its folder set back to the default."; }
    Tip("Turns this log off and puts its folder back to the default.");
    if (!gfxLogStatus[idx].empty()) ImGui::TextDisabled("%s", gfxLogStatus[idx].c_str());
    ImGui::PopID();
}
static void DrawGfxEffectsLog() {   // the same box (and the same setting) at the bottom of the Look, Colour tools, Shape & retro, Blur & glow and Guides tabs
    if (!ImGui::CollapsingHeader("LOG FILE FOR TROUBLESHOOTING (effects)")) return;
    DrawGfxLogBox(0, "Save a log file of the effects",
        "Default OFF. Writes t8gfx_effects.log: what the effect did and why. Use it when an effect looks wrong, the picture goes black or odd, a colour table does not work, blur / glow does nothing, guides are missing or the game slows down.\n"
        "Turn it on, reproduce the problem for about 20 seconds, then send me the file. No player names or web addresses are written.",
        "This one box is shared by the Look, Colour tools, Shape & retro, Blur & glow and Guides tabs. It records: the screen format, whether the effect shader compiled (and the compiler's message if not), every picture and pipeline it made (or could not make, with the Windows error code), which settings are in use and when they change, the colour table loading, the guides, and a 5-second summary with how long the effect takes on the CPU.");
}

// ---- main switch, ready-made looks and hotkeys (above the tabs: they apply to every effect tab)
static void DrawGfxMaster() {
    GfxCfg& g = Ex.gfx;
    LwHeader("MAIN SWITCH, READY-MADE LOOKS & HOTKEYS");
    if (!ImGui::CollapsingHeader("MAIN SWITCH, READY-MADE LOOKS & HOTKEYS", ImGuiTreeNodeFlags_DefaultOpen)) return;
    if (ImGui::Checkbox("Turn effects on##gfxon", &g.on)) SaveAllSettings(); LwTarget(208);
    Tip("Default OFF. When on, the look you set up in the tabs below is drawn over the game picture just before the overlay. The overlay, menus and browser windows are never filtered.\nNothing in the game is read or changed: only the finished picture on your screen is touched.\nUntested on every PC: if the picture ever looks wrong, untick this (or press the hotkey) and everything is back to normal.");
    ImGui::SameLine();
    if (!g.on) ImGui::TextDisabled("(off: nothing below changes the game yet)");
    else if (!gfx::status.formatOk) ImGui::TextColored(ImVec4(1, 0.6f, 0.3f, 1), "Not available in this display mode (HDR or an unusual format).");
    else if (!gfx::status.error.empty()) ImGui::TextColored(ImVec4(1, 0.6f, 0.3f, 1), "%s", gfx::status.error.c_str());
    else if (gfx::status.applied) ImGui::TextColored(ImVec4(0.45f, 0.9f, 0.55f, 1), "On and drawing.");
    else ImGui::TextDisabled("On (nothing to draw while every slider is at its default).");
    ImGui::TextDisabled("Hotkey to turn the effects on or off while you play: %s  (set it below under 'Effects on / off key')", g.key > 0 ? HotkeyName(g.key).c_str() : "not set yet");
    ImGui::SetNextItemWidth(260.0f);
    if (ImGui::BeginCombo("Ready-made look##gfxlook", kGfxLookNames[std::clamp(g.look, 0, kGfxLookCount - 1)])) {
        for (int i = 0; i < kGfxLookCount; ++i) {
            if (i == kGfxLookCustom) continue;   // "Custom" is only what you get after moving a slider
            if (ImGui::Selectable(kGfxLookNames[i], g.look == i)) { GfxApplyLook(i); if (i != 0) g.on = true; SaveAllSettings(); }
        }
        ImGui::EndCombo();
    }
    Tip("Ready-made looks. Picking one sets every slider in the tabs below (you can change them afterwards, the name then shows 'Custom') and turns the effects on.\nNatural puts every look slider back to no change. Looks that use blur, glow or a gradient map need nothing extra.");
    GfxSlider("stren", "Effect strength", &g.strength, 0, 100, 100, "%d %%", "How much of the whole look is blended in: 100 = full, 50 = half way between the untouched game and your look, 0 = untouched. Black bars grow in with it too.", false);
    if (ImGui::Checkbox("Fade smoothly when a look is picked##gfxsmooth", &g.smooth)) SaveAllSettings();
    Tip("Default ON. Picking a ready-made look (or pressing the next-look key) blends from the old picture to the new one in under half a second instead of jumping. Moving a slider by hand is always instant.");
    ImGui::Spacing();
    if (ImGui::Checkbox("Before / after line##gfxsplit", &g.split)) SaveAllSettings();
    Tip("Default OFF. Draws a thin white line: to its left the game is untouched, to its right your look is applied. Handy to judge a setting. Needs 'Turn effects on'.");
    if (g.split) GfxSlider("sp", "Line position", &g.splitPos, 5, 95, 50, "%d %%", "Where the line sits, from the left edge.", false);
    ImGui::Spacing();
    HotkeyRow("Effects on / off key", 20, &g.key, "Unassigned by default. Turns the effects on or off while you play, with the overlay closed.");
    HotkeyRow("Hold to see the untouched game", 22, &g.peekKey, "Unassigned by default. Hold this key and the game is shown without any effect; let go and your look comes back. Handy to compare while playing.");
    HotkeyRow("Next look key", 23, &g.nextKey, "Unassigned by default. Each press switches to the next ready-made look (and turns the effects on). The name is shown for a moment.");
    ImGui::Spacing();
    ImGui::TextDisabled("Something wrong? Log files (all off by default) are at the bottom of each tab:");
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 42.0f);
    ImGui::TextDisabled("- Picture looks wrong, black, slow, a colour table / blur / glow / guides problem: turn on the EFFECTS log (Look, Colour tools, Shape & retro, Blur & glow or Guides tab).");
    ImGui::TextDisabled("- Screenshots or the frame counter / frame limit: turn on the FRAMES & SCREENSHOTS log (Frames & screenshots tab).");
    ImGui::TextDisabled("- Effects 'not available', ReShade or other mods in the game folder: turn on the SETUP log (Setup & help tab).");
    ImGui::PopTextWrapPos();
    if (GfxResetButton("Reset this section##gfxrm", "Effects off, strength 100, smooth fade on, before / after line off. Your look sliders and hotkeys are kept.")) GfxResetMaster();
    ImGui::Spacing();
}

// ---- LOOK tab: colour, sharpness, style
static void DrawGraphicsLookTab() {
    GfxCfg& g = Ex.gfx;
    ImGui::TextDisabled("The basics: colour, sharpness and finishing touches. More in the other tabs.");
    if (ImGui::CollapsingHeader("COLOUR", ImGuiTreeNodeFlags_DefaultOpen)) {
        GfxSlider("br", "Brightness", &g.bright, -50, 50, 0, "%+d", "Lighter or darker overall. 0 = no change.");
        GfxSlider("co", "Contrast", &g.contrast, 50, 150, 100, "%d %%", "Difference between light and dark. 100 = no change.");
        GfxSlider("sa", "Colour strength", &g.sat, 0, 200, 100, "%d %%", "0 = black and white, 100 = no change, 200 = very vivid.");
        GfxSlider("vb", "Vibrance", &g.vibrance, -100, 100, 0, "%+d", "A smarter colour boost: lifts dull colours more than colours that are already strong, so skin and effects do not go neon. Negative calms the dull colours down.");
        GfxSlider("hu", "Hue shift", &g.hue, -180, 180, 0, "%+d deg", "Rotates every colour around the colour wheel. 0 = no change. Large values give strange colours (180 swaps to opposite colours).");
        GfxSlider("ga", "Mid-tones (gamma)", &g.gamma, 50, 150, 100, "%d %%", "Lifts (above 100) or darkens (below 100) the middle tones without clipping the darkest and brightest parts.");
        GfxSlider("sd", "Shadows", &g.shadows, -50, 50, 0, "%+d", "Lighten (+) or darken (-) only the dark parts of the picture.");
        GfxSlider("hl", "Highlights", &g.highlights, -50, 50, 0, "%+d", "Lighten (+) or darken (-) only the bright parts of the picture. Negative can bring back detail in glare.");
        GfxSlider("bp", "Black point", &g.blackPt, 0, 40, 0, "%d %%", "Everything darker than this becomes pure black: richer blacks, and fixes a washed-out picture. 0 = no change.");
        GfxSlider("wp", "White point", &g.whitePt, 60, 100, 100, "%d %%", "Everything brighter than this becomes pure white. 100 = no change. Always kept at least 10 above the black point.");
        GfxSlider("wa", "Warm / cool", &g.warm, -50, 50, 0, "%+d", "Negative = cooler (bluer), positive = warmer (orange).");
        GfxSlider("ti", "Green / magenta", &g.tint, -50, 50, 0, "%+d", "Negative = greener, positive = more magenta.");
        GfxSlider("rb", "Red balance", &g.gainR, -50, 50, 0, "%+d", "Less (-) or more (+) red everywhere.");
        GfxSlider("gb", "Green balance", &g.gainG, -50, 50, 0, "%+d", "Less (-) or more (+) green everywhere.");
        GfxSlider("bb", "Blue balance", &g.gainB, -50, 50, 0, "%+d", "Less (-) or more (+) blue everywhere.");
        GfxSlider("fa", "Fade (matte blacks)", &g.fade, 0, 50, 0, "%d %%", "Lifts the darkest parts to grey for a soft, matte film look. 0 = off.");
        if (GfxResetButton("Reset colour##gfxrc", "Puts every colour slider in this group back to no change.")) GfxResetColour();
    }
    if (ImGui::CollapsingHeader("SHARPNESS", ImGuiTreeNodeFlags_DefaultOpen)) {
        GfxSlider("sh", "Sharpen", &g.sharp, 0, 100, 0, "%d %%", "Makes edges crisper (an adaptive sharpen: flat areas stay clean). 0 = off. Very high values can look harsh. For a softer, more detailed look try Clarity in the Blur & glow tab.");
        if (GfxResetButton("Reset sharpness##gfxrsh", "Sharpen back to off.")) { g.sharp = GfxCfg().sharp; g.look = kGfxLookCustom; SaveAllSettings(); }
    }
    if (ImGui::CollapsingHeader("STYLE (corners, grain, lines, pixels, bars)")) {
        GfxSlider("vi", "Dark corners (vignette)", &g.vig, 0, 100, 0, "%d %%", "Darkens the edges of the picture. 0 = off.");
        GfxSlider("vs", "Corner softness", &g.vigSoft, 0, 100, 50, "%d %%", "How far in the dark corners reach and how gently they fade. Only matters when dark corners are above 0.");
        static const char* shapes[] = {"Round", "Screen shape (oval)"};
        ImGui::SetNextItemWidth(200.0f);
        if (ImGui::BeginCombo("Corner shape##gfxvs", shapes[std::clamp(g.vigShape, 0, 1)])) {
            for (int i = 0; i < 2; ++i) if (ImGui::Selectable(shapes[i], g.vigShape == i)) { g.vigShape = i; g.look = kGfxLookCustom; SaveAllSettings(); }
            ImGui::EndCombo();
        }
        Tip("Round = the same fade distance in every direction. Screen shape = an oval that follows the widescreen shape.");
        GfxColour("vc", "Corner colour", &g.vigCol, "Click to pick the colour of the corners. Black = a normal vignette.");
        GfxSlider("ch", "Colour fringe (chromatic aberration)", &g.chroma, 0, 100, 0, "%d %%", "Splits red and blue slightly apart, more towards the screen edges, like a cheap lens. 0 = off.");
        GfxSlider("gr", "Film grain", &g.grain, 0, 100, 0, "%d %%", "Fine moving noise like old film. 0 = off.");
        GfxSlider("sc", "Scan lines", &g.scan, 0, 100, 0, "%d %%", "Dark lines on every second row of pixels, like an old screen. 0 = off. The CRT section (Shape & retro tab) can make them weaker on bright parts.");
        GfxSlider("px", "Pixel blocks", &g.pixel, 0, 40, 0, "%d px (0 = off)", "Turns the picture into big square pixels of this size. 0 or 1 = off. Hard to read the game with large blocks.");
        GfxSlider("ps", "Colour steps (posterize)", &g.poster, 0, 16, 0, "%d (0 = off)", "Limits each colour to this many levels for a flat, poster look. 0 or 1 = off. Lower = flatter. With 'Dither' (Colour tools tab) the steps get a retro dot pattern.");
        GfxSlider("ol", "Outline", &g.outline, 0, 100, 0, "%d %%", "Draws dark lines where the picture changes quickly (edges), for a comic look. 0 = off. Can look busy on detailed scenes.");
        GfxSlider("ba", "Black bars (cinema)", &g.bars, 0, 25, 0, "%d %%", "Black bars at the top and bottom, each this percent of the screen height. 0 = off. They hide part of the game picture.");
        if (GfxResetButton("Reset style##gfxrs", "Puts every style slider back to off.")) GfxResetStyle();
    }
    DrawGfxEffectsLog();
    ImGui::Separator();
    if (ImGui::Button("Reset this tab to defaults##gfxrl")) GfxResetLookTab();
    Tip("Colour, sharpness and style back to no change. Everything else (other tabs, hotkeys) is kept.");
}

// ---- COLOUR TOOLS tab
static void DrawGraphicsColourTab() {
    GfxCfg& g = Ex.gfx;
    ImGui::TextDisabled("Black & white, gradient maps, toning, colour files and colour-blind tools. All off by default.");
    if (ImGui::CollapsingHeader("BLACK & WHITE (with a colour filter)")) {
        GfxSlider("ma", "Amount", &g.monoAmt, 0, 100, 0, "%d %%", "How much of the picture becomes black and white. 100 = fully. (Colour strength 0 in the Look tab also removes colour, but cannot choose how colours turn into grey.)");
        ImGui::SetNextItemWidth(300.0f);
        if (ImGui::BeginCombo("Filter##gfxmono", g.monoPreset >= 0 && g.monoPreset < kGfxMonoCount ? kGfxMono[g.monoPreset].name : "Custom mix")) {
            for (int i = 0; i < kGfxMonoCount; ++i) if (ImGui::Selectable(kGfxMono[i].name, g.monoPreset == i)) { g.monoPreset = i; g.monoR = kGfxMono[i].r; g.monoG = kGfxMono[i].g; g.monoB = kGfxMono[i].b; if (g.monoAmt == 0) g.monoAmt = 100; g.look = kGfxLookCustom; SaveAllSettings(); }
            ImGui::EndCombo();
        }
        Tip("Like putting a coloured filter on a black and white camera: a red filter turns reds light and blues dark, a green filter makes plants bright, and so on. Picking one sets the three mixer sliders below.");
        if (GfxSlider("mr", "Red into grey", &g.monoR, -100, 200, 30, "%d %%", "How much the red part of the picture counts towards the grey. The three mixers together are about 100 for natural brightness; above that the picture gets brighter.")) g.monoPreset = kGfxMonoCustom;
        if (GfxSlider("mg", "Green into grey", &g.monoG, -100, 200, 59, "%d %%", "How much the green part counts towards the grey.")) g.monoPreset = kGfxMonoCustom;
        if (GfxSlider("mb", "Blue into grey", &g.monoB, -100, 200, 11, "%d %%", "How much the blue part counts towards the grey.")) g.monoPreset = kGfxMonoCustom;
        if (GfxResetButton("Reset black & white##gfxrmono", "Amount off, mixer back to the natural mix.")) GfxResetMono();
    }
    if (ImGui::CollapsingHeader("GRADIENT MAP (night vision, thermal camera, terminal green, ice, fire...)")) {
        ImGui::SetNextItemWidth(260.0f);
        if (ImGui::BeginCombo("Preset##gfxgm", g.gmPreset >= 0 && g.gmPreset < kGfxGmCount ? kGfxGm[g.gmPreset].name : "Custom")) {
            for (int i = 1; i < kGfxGmCount; ++i) if (ImGui::Selectable(kGfxGm[i].name, g.gmPreset == i)) { GfxSetGm(i); g.look = kGfxLookCustom; SaveAllSettings(); }
            ImGui::EndCombo();
        }
        Tip("Ready-made colour ramps. The picture is turned into brightness first, then every brightness gets a colour from the ramp: darkest parts the first colour, middle parts the second, brightest parts the third. Picking one turns the map on.");
        GfxSlider("gma", "Amount", &g.gmAmt, 0, 100, 0, "%d %%", "How much of the gradient map is mixed in. 0 = off, 100 = fully.");
        GfxSlider("gmm", "Middle colour position", &g.gmMid, 10, 90, 50, "%d %%", "Where in the brightness range the middle colour sits. Lower = the middle colour reaches the dark parts sooner.");
        const int a0 = g.gmA, b0 = g.gmB, c0 = g.gmC;
        GfxColour("gmc1", "Dark colour (shadows)", &g.gmA, "Click to pick the colour of the darkest parts.");
        GfxColour("gmc2", "Middle colour", &g.gmB, "Click to pick the colour of the middle tones.");
        GfxColour("gmc3", "Bright colour (highlights)", &g.gmC, "Click to pick the colour of the brightest parts.");
        if (g.gmA != a0 || g.gmB != b0 || g.gmC != c0) g.gmPreset = 0;
        ImGui::TextDisabled("Preview of the ramp (dark to bright):"); GfxGradientPreview(g.gmA, g.gmB, g.gmC, g.gmMid);
        if (GfxResetButton("Reset gradient map##gfxrgm", "Gradient map off, colours back to black / grey / white.")) GfxResetGm();
    }
    if (ImGui::CollapsingHeader("SPLIT TONING (one tint for the dark parts, another for the bright parts)")) {
        GfxSlider("sta", "Amount", &g.stAmt, 0, 100, 0, "%d %%", "How strongly the two tints are applied. 0 = off. The picture keeps its own brightness; only the colour cast changes.");
        GfxSlider("stb", "Balance", &g.stBal, -50, 50, 0, "%+d", "Moves the dividing line between 'dark' and 'bright'. Negative = the bright tint takes over more of the picture, positive = the dark tint does.");
        GfxColour("stc1", "Shadow tint", &g.stSh, "Click to pick the tint for the dark parts (classic film looks use teal or blue here).");
        GfxColour("stc2", "Highlight tint", &g.stHi, "Click to pick the tint for the bright parts (classic film looks use orange or gold here).");
        if (GfxResetButton("Reset split toning##gfxrst", "Amount off, tints back to teal shadows and orange highlights.")) GfxResetSplitTone();
    }
    if (ImGui::CollapsingHeader("ONE-COLOUR LOOK (sepia / duotone / negative)")) {
        static const char* tones[] = {"Off", "Sepia (old photo)", "Duotone (two colours)", "Negative (inverted)"};
        ImGui::SetNextItemWidth(260.0f);
        if (ImGui::BeginCombo("Type##gfxtone", tones[std::clamp(g.tone, 0, 3)])) {
            for (int i = 0; i < 4; ++i) if (ImGui::Selectable(tones[i], g.tone == i)) { g.tone = i; g.look = kGfxLookCustom; SaveAllSettings(); }
            ImGui::EndCombo();
        }
        Tip("Sepia = brown old-photo tones. Duotone = the picture drawn with just two colours: your dark colour for the shadows and your light colour for the highlights. Negative = every colour inverted.");
        GfxSlider("ts", "Amount", &g.toneStr, 0, 100, 100, "%d %%", "How much of this look is mixed in. 100 = fully.");
        if (g.tone == 2) {
            GfxColour("duoa", "Dark colour (shadows)", &g.duoA, "Click to pick the colour used for the dark parts.");
            GfxColour("duob", "Light colour (highlights)", &g.duoB, "Click to pick the colour used for the bright parts.");
        }
        if (GfxResetButton("Reset one-colour look##gfxrt", "Type off, amount 100, duotone colours back to their defaults.")) GfxResetTone();
    }
    if (ImGui::CollapsingHeader("COLOUR TABLE (.cube file)")) {
        ImGui::TextWrapped("A colour table (also called a LUT) is a small file that holds a complete colour grade made in a photo or video editor. Pick a 3D .cube file and your game picture gets that grade. Free packs of .cube files are easy to find; only 3D tables are supported.");
        const bool picking = pickState.load() == 1;
        if (ImGui::Button("Choose a .cube file...##gfxlutpick") && !picking) PickAsync(14, g.lutFile.empty() ? std::wstring() : std::filesystem::path(WidenUtf8(g.lutFile)).parent_path().wstring());
        Tip("Opens a file chooser. The file is read once and kept in memory; it is not changed. Needs 'Turn effects on'.");
        ImGui::SameLine();
        if (GfxResetButton("Remove##gfxlutrm", "Forgets the colour table (the file itself is not touched).")) GfxResetLut();
        std::string name, err; int n = 0; { std::lock_guard lock(gfx::lutData.m); name = gfx::lutData.name; err = gfx::lutData.error; n = gfx::lutData.size; }
        if (gfx::lutLoading.load()) ImGui::TextDisabled("Reading the file...");
        else if (n >= 2) ImGui::TextColored(ImVec4(0.45f, 0.9f, 0.55f, 1), "Loaded: %s  (%d x %d x %d)", name.c_str(), n, n, n);
        else if (!err.empty()) ImGui::TextColored(ImVec4(1, 0.6f, 0.3f, 1), "%s", err.c_str());
        else ImGui::TextDisabled("No file chosen.");
        if (!g.lutFile.empty()) ImGui::TextDisabled("File: %s", g.lutFile.c_str());
        GfxSlider("lta", "Strength", &g.lutAmt, 0, 100, 100, "%d %%", "How much of the colour table is mixed in. 100 = fully. Has no effect until a file is loaded.");
    }
    if (ImGui::CollapsingHeader("COLOUR-BLIND TOOLS (helper and simulation)")) {
        static const char* kinds[] = {"Off", "Red-weak / red-blind (protan)", "Green-weak / green-blind (deutan)", "Blue-weak / blue-blind (tritan)"};
        ImGui::TextUnformatted("HELPER: makes colours easier to tell apart for you");
        ImGui::SetNextItemWidth(300.0f);
        if (ImGui::BeginCombo("Type##gfxcb", kinds[std::clamp(g.cb, 0, 3)])) {
            for (int i = 0; i < 4; ++i) if (ImGui::Selectable(kinds[i], g.cb == i)) { g.cb = i; SaveAllSettings(); }
            ImGui::EndCombo();
        }
        Tip("Moves colours you may have trouble telling apart into colours you can. This is a simple common method, not a medical device, and it was tested by looking at it only. Try each type and keep what helps. Needs 'Turn effects on'.");
        GfxSlider("cs", "Helper strength", &g.cbStr, 0, 100, 100, "%d %%", "How strongly the colours are shifted.", false);
        ImGui::Spacing();
        ImGui::TextUnformatted("SIMULATION: shows how the game looks to someone with that kind of colour vision");
        static const char* sims[] = {"Off", "Red-blind (protanopia)", "Green-blind (deuteranopia)", "Blue-blind (tritanopia)", "No colour at all (achromatopsia)"};
        ImGui::SetNextItemWidth(300.0f);
        if (ImGui::BeginCombo("Type##gfxcbsim", sims[std::clamp(g.cbSim, 0, 4)])) {
            for (int i = 0; i < 5; ++i) if (ImGui::Selectable(sims[i], g.cbSim == i)) { g.cbSim = i; g.look = kGfxLookCustom; SaveAllSettings(); }
            ImGui::EndCombo();
        }
        Tip("For checking: do your stage colours, health bars or UI choices still work for players with colour-blindness? It is an approximation, not a medical simulation. Needs 'Turn effects on'.");
        GfxSlider("css", "Simulation strength", &g.cbSimStr, 0, 100, 100, "%d %%", "100 = full colour blindness of that type, lower = a milder form.");
        if (GfxResetButton("Reset colour-blind tools##gfxrcb", "Helper and simulation both off.")) GfxResetCb();
    }
    if (ImGui::CollapsingHeader("DITHER (smoother gradients, retro dots)")) {
        GfxSlider("di", "Dither", &g.dither, 0, 100, 0, "%d %%", "Adds a very fine, even pattern that hides visible steps in smooth gradients (sky, fog) after other effects. With 'Colour steps' (Look tab > Style) turned on, it turns the flat steps into a dotted, retro pattern. 0 = off.");
        if (GfxResetButton("Reset dither##gfxrdi", "Dither back to off.")) { g.dither = GfxCfg().dither; g.look = kGfxLookCustom; SaveAllSettings(); }
    }
    DrawGfxEffectsLog();
    ImGui::Separator();
    if (ImGui::Button("Reset this tab to defaults##gfxrct")) GfxResetColourTools();
    Tip("Black & white, gradient map, split toning, one-colour look, colour table, colour-blind tools and dither all back to off.");
}

// ---- SHAPE & RETRO tab
static void DrawGraphicsShapeTab() {
    GfxCfg& g = Ex.gfx;
    ImGui::TextDisabled("Zoom and mirror the picture, and old-screen looks. All off by default.");
    if (ImGui::CollapsingHeader("ZOOM, CROP & MIRROR")) {
        GfxSlider("zo", "Zoom", &g.zoom, 100, 400, 100, "%d %%", "Enlarges the middle of the picture (a crop: the edges are cut away). 100 = normal. Remember the game's own menus and health bars are part of the picture and get enlarged too.");
        GfxSlider("zx", "Move left / right", &g.panX, -100, 100, 0, "%+d", "Which part of the zoomed picture is shown. Only has an effect when zoom is above 100.");
        GfxSlider("zy", "Move up / down", &g.panY, -100, 100, 0, "%+d", "Which part of the zoomed picture is shown. Only has an effect when zoom is above 100.");
        static const char* mir[] = {"Off", "Flip left-right", "Flip up-down", "Turn upside down (both)", "Copy the left half onto the right", "Copy the right half onto the left"};
        ImGui::SetNextItemWidth(300.0f);
        if (ImGui::BeginCombo("Mirror##gfxmir", mir[std::clamp(g.mirror, 0, 5)])) {
            for (int i = 0; i < 6; ++i) if (ImGui::Selectable(mir[i], g.mirror == i)) { g.mirror = i; g.look = kGfxLookCustom; SaveAllSettings(); }
            ImGui::EndCombo();
        }
        Tip("Flips the finished picture. Your inputs are NOT flipped, so the game is hard to play flipped: this is for looking at things (replays, stages), not for fighting. Needs 'Turn effects on'.");
        if (GfxResetButton("Reset zoom & mirror##gfxrz", "Zoom 100, centred, no mirror.")) GfxResetZoom();
    }
    if (ImGui::CollapsingHeader("OLD CRT SCREEN")) {
        GfxSlider("cc", "Screen curve", &g.crtCurve, 0, 100, 0, "%d %%", "Bends the picture like the glass of an old tube screen; the corners go black. Part of the picture is cut off at the edges. 0 = off.");
        GfxSlider("cm", "Phosphor dots", &g.crtMask, 0, 100, 0, "%d %%", "Fine red, green and blue stripes like the dots of a tube screen. Looks best on high resolutions and darkens the picture a little. 0 = off.");
        GfxSlider("cg", "Scan lines fade on bright parts", &g.crtGlow, 0, 100, 0, "%d %%", "Makes the scan lines (Look tab > Style) weaker on bright parts, as on a real tube where bright lines glow wider. Only matters when scan lines are above 0.");
        if (GfxResetButton("Reset CRT##gfxrcrt", "All three CRT sliders back to off.")) GfxResetCrt();
    }
    if (ImGui::CollapsingHeader("ANIMATED EXTRAS")) {
        GfxSlider("fl", "Film flicker", &g.flicker, 0, 100, 0, "%d %%", "The brightness jumps slightly between pictures, like an old projector. 0 = off.");
        GfxSlider("wo", "VHS wobble", &g.wobble, 0, 100, 0, "%d %%", "Rows shift sideways a little and a band of tracking noise crawls down the picture, like a worn tape. 0 = off.");
        GfxSlider("pu", "Corner pulse", &g.pulse, 0, 100, 0, "%d %%", "Makes the dark corners slowly breathe in and out. Only matters when dark corners (Look tab > Style) are above 0.");
        if (GfxResetButton("Reset animated extras##gfxra", "Flicker, wobble and pulse back to off.")) GfxResetAnim();
    }
    DrawGfxEffectsLog();
    ImGui::Separator();
    if (ImGui::Button("Reset this tab to defaults##gfxrsh")) GfxResetShape();
    Tip("Zoom, mirror, CRT and animated extras all back to off.");
}

// ---- BLUR & GLOW tab (these three share one blurred copy of the picture)
static void DrawGraphicsBlurTab() {
    GfxCfg& g = Ex.gfx;
    ImGui::TextWrapped("Soft focus, clarity and glow all work from a blurred half-size copy of the picture. They use a little extra graphics memory and time while any of them is above 0; with all three at 0 nothing extra is made.");
    if (ImGui::CollapsingHeader("SOFT FOCUS", ImGuiTreeNodeFlags_DefaultOpen)) {
        GfxSlider("bs", "Soft focus", &g.blurSoft, 0, 100, 0, "%d %%", "Blends the picture towards a blurred copy for a dreamy, soft look. 100 = fully blurred (hard to play). 0 = off.");
    }
    if (ImGui::CollapsingHeader("CLARITY (local contrast)", ImGuiTreeNodeFlags_DefaultOpen)) {
        GfxSlider("cl", "Clarity", &g.clarity, -100, 100, 0, "%+d", "Positive makes mid-sized details pop (like a 'texture' or 'HDR' slider) without making edges harsh. Negative smooths and softens detail. 0 = off. Different from Sharpen, which only affects the finest edges.");
    }
    if (ImGui::CollapsingHeader("GLOW (bloom)", ImGuiTreeNodeFlags_DefaultOpen)) {
        GfxSlider("gl", "Glow", &g.glow, 0, 100, 0, "%d %%", "Bright parts bleed light into their surroundings, like a lens or a dreamy film. 0 = off.");
        GfxSlider("gt", "Glow starts at brightness", &g.glowThr, 0, 95, 60, "%d %%", "Only parts brighter than this glow. Lower = more of the picture glows, higher = only lights and effects.");
    }
    if (ImGui::CollapsingHeader("BLUR SIZE (shared by the three above)", ImGuiTreeNodeFlags_DefaultOpen)) {
        GfxSlider("bz", "Blur size", &g.blurSize, 10, 40, 15, "%d", "How wide the blur is: 10 = small, 40 = wide. Very wide values can show faint ghost copies around sharp edges.");
    }
    DrawGfxEffectsLog();
    ImGui::Separator();
    if (ImGui::Button("Reset this tab to defaults##gfxrbt")) GfxResetBlur();
    Tip("Soft focus, clarity, glow, blur size and glow start all back to default.");
}

// ---- GUIDES tab (drawn on the overlay only)
static void DrawGraphicsGuidesTab() {
    GfxCfg& g = Ex.gfx;
    ImGui::TextWrapped("Thin lines drawn on top of the game to help you frame, aim or check things. They are part of the overlay: they never appear in screenshots, and they work even when 'Turn effects on' is off.");
    if (ImGui::Checkbox("Show guides##gfxguides", &g.guides)) SaveAllSettings();
    Tip("Default OFF. The master switch for every guide below.");
    if (ImGui::CollapsingHeader("WHICH GUIDES", ImGuiTreeNodeFlags_DefaultOpen)) {
        if (ImGui::Checkbox("Rule of thirds##gfxgt", &g.gThirds)) SaveAllSettings();
        Tip("Two vertical and two horizontal lines that split the screen into nine equal parts. Useful for framing replay and photo shots.");
        if (ImGui::Checkbox("Safe areas##gfxgs", &g.gSafe)) SaveAllSettings();
        Tip("Two frames: the outer one is the 'action safe' area (90 %) and the inner one the 'title safe' area (80 %) that TVs and capture setups use. Keep stream overlays and text inside.");
        if (ImGui::Checkbox("Crosshair in the middle##gfxgc", &g.gCross)) SaveAllSettings();
        Tip("A small cross with a gap in the centre of the screen.");
        if (ImGui::Checkbox("Dot in the middle##gfxgd", &g.gDot)) SaveAllSettings();
        Tip("A small filled dot at the exact centre of the screen.");
        static const char* asp[] = {"Off", "16:9 frame", "21:9 frame (ultrawide)", "4:3 frame", "1:1 square"};
        ImGui::SetNextItemWidth(260.0f);
        if (ImGui::BeginCombo("Picture frame##gfxga", asp[std::clamp(g.gAspect, 0, 4)])) {
            for (int i = 0; i < 5; ++i) if (ImGui::Selectable(asp[i], g.gAspect == i)) { g.gAspect = i; SaveAllSettings(); }
            ImGui::EndCombo();
        }
        Tip("Outlines the largest picture of that shape that fits in the middle of the screen. Handy to see what a clip or a post in that format would show.");
    }
    if (ImGui::CollapsingHeader("LOOK OF THE LINES", ImGuiTreeNodeFlags_DefaultOpen)) {
        GfxColour("gcol", "Line colour", &g.gCol, "Click to pick the colour of every guide.", false);
        GfxSlider("gal", "Opacity", &g.gAlpha, 10, 100, 60, "%d %%", "How solid the lines are. Lower = more see-through.", false);
        GfxSlider("gth", "Line thickness", &g.gThick, 1, 4, 2, "%d", "Thickness of the lines (grows with the screen size).", false);
        GfxSlider("gsz", "Crosshair / dot size", &g.gSize, 3, 80, 14, "%d", "Length of the crosshair arms and size of the dot.", false);
    }
    DrawGfxEffectsLog();
    ImGui::Separator();
    if (ImGui::Button("Reset this tab to defaults##gfxrgt")) GfxResetGuides();
    Tip("Guides off, every guide off, line look back to default.");
}

static void DrawGraphicsFramesTab() {
    GfxCfg& g = Ex.gfx;
    gfx::statsHold = 4;   // this tab is on screen: frame timing runs (it is off whenever nothing needs it)
    ImGui::Text("Now: %.0f frames per second (%.1f ms per frame)", gfx::fps, gfx::frameMs);
    Tip("What the game shows right now, measured by this mod at the moment a picture is handed to the screen.");
    if (g.graph) {
        ImGui::PlotLines("##gfxhist", gfx::hist, 180, gfx::histPos, nullptr, 0.0f, 33.3f, ImVec2(ImGui::GetContentRegionAvail().x > 420.0f ? 400.0f : ImGui::GetContentRegionAvail().x - 10.0f, 70.0f));
        Tip("Time of each of the last 180 frames (up to 33 ms). A flat line is smooth; spikes are stutters.");
    }
    if (ImGui::Checkbox("Show the graph##gfxgraph", &g.graph)) SaveAllSettings();
    Tip("Default ON. The small line graph of recent frame times on this tab.");
    ImGui::Separator();
    if (ImGui::Checkbox("Show a small frame counter on the game screen##gfxfps", &g.fpsShow)) SaveAllSettings();
    Tip("Default OFF. A small box with frames per second and milliseconds per frame, drawn over the game in the corner you choose.");
    static const char* corners[] = {"Top left", "Top right", "Bottom left", "Bottom right"};
    ImGui::SetNextItemWidth(160.0f);
    if (ImGui::BeginCombo("Corner##gfxcorner", corners[std::clamp(g.fpsCorner, 0, 3)])) {
        for (int i = 0; i < 4; ++i) if (ImGui::Selectable(corners[i], g.fpsCorner == i)) { g.fpsCorner = i; SaveAllSettings(); }
        ImGui::EndCombo();
    }
    Tip("Which corner the frame counter sits in.");
    ImGui::Separator();
    static const int caps[] = {0, 30, 45, 60, 90, 120, 144, 165, 240};
    char cur[32]; if (g.fpsCap == 0) snprintf(cur, sizeof cur, "Off (game decides)"); else snprintf(cur, sizeof cur, "%d fps", g.fpsCap);
    ImGui::SetNextItemWidth(200.0f);
    if (ImGui::BeginCombo("Frame rate limit##gfxcap", cur)) {
        for (int v : caps) { char l[32]; if (v == 0) snprintf(l, sizeof l, "Off (game decides)"); else snprintf(l, sizeof l, "%d fps", v); if (ImGui::Selectable(l, g.fpsCap == v)) { g.fpsCap = v; SaveAllSettings(); } }
        ImGui::EndCombo();
    }
    Tip("Default OFF. Stops the game from handing over pictures faster than this, which can even out frame times or save power.\nIt can only slow the game down, never speed it up, and the fights themselves keep running at their own speed.\nA very low limit makes the game feel choppy; if something feels wrong, set it back to Off.");
    ImGui::Separator();
    ImGui::TextUnformatted("SCREENSHOT (clean: the game picture only, without the overlay)");
    if (ImGui::Button("Take a screenshot now##gfxshot")) GfxShot();
    Tip("Saves the game picture without any menus or windows (guides are not in it either). If effects are on, they are in the picture. The file name follows the pattern below.\nWith the overlay open you will see the notice on your next frame; the picture is the game as it was when you pressed.");
    HotkeyRow("Screenshot key", 21, &g.shotKey, "Unassigned by default. Takes a clean screenshot while you play, with the overlay closed.");
    static const char* fmts[] = {"PNG (best quality, bigger files)", "JPG (smaller files)"};
    ImGui::SetNextItemWidth(300.0f);
    if (ImGui::BeginCombo("File type##gfxfmt", fmts[std::clamp(g.shotFmt, 0, 1)])) {
        for (int i = 0; i < 2; ++i) if (ImGui::Selectable(fmts[i], g.shotFmt == i)) { g.shotFmt = i; SaveAllSettings(); }
        ImGui::EndCombo();
    }
    Tip("Default PNG. PNG keeps every detail exactly. JPG makes much smaller files with a small loss of detail, which is fine for sharing.");
    if (g.shotFmt == 1) GfxSlider("jq", "JPG quality", &g.jpgQ, 50, 100, 92, "%d", "Higher = better picture and bigger file. 90 to 95 is a good balance.", false);
    if (ImGui::Checkbox("Also copy every screenshot to the clipboard##gfxclip", &g.shotClip)) SaveAllSettings();
    Tip("Default OFF. After saving, the picture is also put on the Windows clipboard so you can paste it straight into a chat or an editor. If the clipboard is busy at that moment, only the file is saved.");
    {   // file name pattern
        static char pat[96]; static bool init = false;
        if (!init || (!ImGui::IsAnyItemActive() && g.shotPattern != pat)) { snprintf(pat, sizeof pat, "%s", g.shotPattern.c_str()); init = true; }
        ImGui::SetNextItemWidth(300.0f);
        ImGui::InputText("File name pattern##gfxpat", pat, sizeof pat);
        if (ImGui::IsItemDeactivatedAfterEdit()) { g.shotPattern = pat[0] ? pat : GfxCfg().shotPattern; SaveAllSettings(); }
        Tip("How screenshot files are named. {date} = 20261207, {time} = 153012, {n} = a running number (0001, 0002...). Anything else is kept as typed. The file type (.png / .jpg) is added for you.\nIf a file with that name exists, _2, _3... is added, so nothing is overwritten.");
        std::string ex = g.shotPattern;
        for (const auto& [tok, val] : std::initializer_list<std::pair<const char*, std::string>>{{"{date}", "20261207"}, {"{time}", "153012"}, {"{n}", [&] { char b[16]; snprintf(b, sizeof b, "%04d", g.shotN); return std::string(b); }()}}) {
            size_t at = 0; while ((at = ex.find(tok, at)) != std::string::npos) { ex.replace(at, strlen(tok), val); at += val.size(); }
        }
        ImGui::TextDisabled("Example: %s%s", ex.c_str(), g.shotFmt == 1 ? ".jpg" : ".png");
        ImGui::SetNextItemWidth(120.0f);
        if (ImGui::InputInt("Next number {n}##gfxn", &g.shotN, 1, 10)) { g.shotN = std::clamp(g.shotN, 1, 999999); gfx::shotCounter = g.shotN; gfxDirty = true; }
        Tip("The number used for {n} in the next screenshot. It goes up by one after every saved screenshot.");
        ImGui::SameLine();
        if (GfxResetButton("Back to 1##gfxn1", "Starts counting from 1 again.")) { g.shotN = 1; gfx::shotCounter = 1; SaveAllSettings(); }
    }
    const std::string dir = Utf8(GfxShotFolder());
    ImGui::TextDisabled("Folder: %s", dir.c_str());
    if (ImGui::SmallButton("Choose folder...##gfxsf") && pickState.load() != 1) PickAsync(15, GfxShotFolder());
    Tip("Pick another folder for screenshots. The folder is made if it does not exist.");
    ImGui::SameLine();
    if (ImGui::SmallButton("Default folder##gfxsfd")) { g.shotDirOwn.clear(); SaveAllSettings(); }
    Tip("Back to the 'screenshots' folder next to the mod's settings.");
    ImGui::SameLine();
    if (ImGui::SmallButton("Open the screenshot folder")) { std::error_code ec; std::filesystem::create_directories(GfxShotFolder(), ec); const std::wstring w = GfxShotFolder(); ShellExecuteW(nullptr, L"open", w.c_str(), nullptr, nullptr, SW_SHOWNORMAL); }
    Tip("Opens the folder in Windows Explorer.");
    { std::string m; { std::lock_guard lock(gfx::shotMutex); m = gfx::shotMsg; } if (!m.empty()) ImGui::TextWrapped("%s", m.c_str()); }
    LwHeader("LOG FILE FOR TROUBLESHOOTING (frames & screenshots)");
    const bool gfOpen = ImGui::CollapsingHeader("LOG FILE FOR TROUBLESHOOTING (frames & screenshots)"); LwBarDot("LOG FILE FOR TROUBLESHOOTING (frames & screenshots)");
    if (gfOpen) {
        DrawGfxLogBox(1, "Save a log file of frames and screenshots",
            "Default OFF. Writes t8gfx_frames.log. Use it when a screenshot fails or looks wrong, the frame counter or the frame limit seems off, or the game stutters.\nTurn it on, take a screenshot and play for about 20 seconds, then send me the file. No player names or web addresses are written.",
            "Records: every screenshot step (asked for, picture copied from the graphics card, saved or the step where it failed, file size, how long it took, the clipboard result) and, every 5 seconds, the frame times seen by this mod (average, worst, slowest 1 %, how many frames were slow, any long hitch, the frame limit in use). While this log is on, frame timing runs even when the counter is off.");
    }
    ImGui::Separator();
    if (ImGui::Button("Reset this tab to defaults##gfxrf")) GfxResetFramesTab();
    Tip("Frame counter off, corner top right, graph on, no frame limit, screenshot options back to default. Hotkeys and the other tabs are kept.");
}

// SETUP log: one report of what this PC has (written when the log is turned on and every time Refresh is pressed on the Setup & help tab).
static void GfxWriteSetupLog(const GfxSetup& s) {
    using gfx::LogLine; gfx::LogCh& L = gfx::logSetup; const GfxCfg& g = Ex.gfx;
    LogLine(L, "---- report ----");
    LogLine(L, "game folder: %s", s.dir.c_str());
    LogLine(L, "loaders: dinput8.dll %s | winmm.dll %s | dxgi.dll %s", s.dinput8 ? "found" : "not found", s.winmm ? "found" : "not found", s.dxgi ? "found" : "not found");
    if (s.dinput8 && s.winmm) LogLine(L, "NOTE: two ASI loaders (dinput8.dll and winmm.dll) are in the game folder");
    LogLine(L, "ReShade: settings file %s | loaded in the game %s", s.reshadeIni ? "found" : "not found", s.reshadeLoaded ? "YES" : "no");
    LogLine(L, "FSR2FSR3.asi (frame generation mod): file %s | loaded in the game %s", s.fsrFile ? "found" : "not found", s.fsrLoaded ? "YES" : "no");
    { std::string l; for (const auto& a : s.asi) { if (!l.empty()) l += ", "; l += a; } LogLine(L, ".asi files seen (%d): %s", static_cast<int>(s.asi.size()), l.empty() ? "none" : l.c_str()); }
    LogLine(L, "shader compiler (d3dcompiler_47.dll) loaded in the game: %s (it is loaded the first time an effect is drawn)", GetModuleHandleW(L"d3dcompiler_47.dll") ? "yes" : "no");
    if (gfx::status.tried) LogLine(L, "screen: %ux%u, format code %d, %s", gfx::status.w, gfx::status.h, gfx::status.fmt, gfx::status.formatOk ? "supported" : "NOT supported (HDR or unusual)");
    else LogLine(L, "screen: not checked yet (turn effects on or take a screenshot once)");
    LogLine(L, "effects: switch %s | drawing now %s | message: %s", g.on ? "ON" : "off", gfx::status.applied ? "yes" : "no", gfx::status.error.empty() ? "none" : gfx::status.error.c_str());
    { std::lock_guard lock(gfx::lutData.m); LogLine(L, "colour table: %s%s", gfx::lutData.size >= 2 ? "loaded " : "none loaded", gfx::lutData.size >= 2 ? gfx::lutData.name.c_str() : (gfx::lutData.error.empty() ? "" : gfx::lutData.error.c_str())); }
    LogLine(L, "frame counter %s | frame limit %d | guides %s", g.fpsShow ? "ON" : "off", g.fpsCap, g.guides ? "ON" : "off");
    LogLine(L, "settings folder: %s", Utf8(SettingsDir().wstring()).c_str());
    {   // can the screenshot folder be written to?
        const std::filesystem::path d = GfxShotFolder(); std::error_code ec; std::filesystem::create_directories(d, ec);
        const std::filesystem::path t = d / L"t8gfx_write_test.tmp"; bool ok = false;
        { std::ofstream f(t); ok = static_cast<bool>(f); if (ok) f << "x"; }
        std::filesystem::remove(t, ec);
        LogLine(L, "screenshot folder: %s | can write there: %s | format %s | clipboard copy %s | next number %d", Utf8(d.wstring()).c_str(), ok ? "yes" : "NO", g.shotFmt == 1 ? "JPG" : "PNG", g.shotClip ? "on" : "off", g.shotN);
    }
    LogLine(L, "log folders: effects %s | frames %s | setup %s", Utf8(GfxLogDir(g.logFxDir)).c_str(), Utf8(GfxLogDir(g.logFramesDir)).c_str(), Utf8(GfxLogDir(g.logSetupDir)).c_str());
    LogLine(L, "---- end of report ----");
}
static void DrawGraphicsSetupTab() {
    static int lastFrame = -10; const int frameNo = ImGui::GetFrameCount(); const bool justOpened = frameNo != lastFrame + 1; lastFrame = frameNo;
    bool refresh = justOpened;
    ImGui::TextWrapped("What this PC has in the game folder, looked at when you open this tab or press Refresh. Nothing is installed or changed by this page.");
    if (ImGui::SmallButton("Refresh##gfxscan")) refresh = true;
    Tip("Looks at the game folder again (for example after you copied a file in). Nothing is looked at while this tab is closed.");
    const GfxSetup s = GfxScan(refresh);
    { static unsigned seenGen = ~0u; const unsigned gen = gfx::logSetup.gen.load(); if (gfx::logSetup.on.load() && (refresh || gen != seenGen)) { seenGen = gen; GfxWriteSetupLog(s); } }
    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled)); ImGui::TextWrapped("Game folder: %s", s.dir.c_str()); ImGui::PopStyleColor();
    if (ImGui::BeginTable("gfxsetup", 3, ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp)) {
        ImGui::TableSetupColumn("Status", ImGuiTableColumnFlags_WidthFixed, 90.0f * (ImGui::GetFontSize() / 16.0f));
        ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthFixed, 140.0f * (ImGui::GetFontSize() / 16.0f));
        ImGui::TableSetupColumn("What it means", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableHeadersRow();
        const auto row = [](bool yes, const char* name, const char* yesText, const char* noText) {
            ImGui::TableNextRow(); ImGui::TableSetColumnIndex(0);
            ImGui::TextColored(yes ? ImVec4(0.45f, 0.9f, 0.55f, 1) : ImVec4(0.6f, 0.6f, 0.6f, 1), "%s", yes ? "found" : "not found");
            ImGui::TableSetColumnIndex(1); ImGui::TextUnformatted(name);
            ImGui::TableSetColumnIndex(2); ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled)); ImGui::TextWrapped("%s", yes ? yesText : noText); ImGui::PopStyleColor();
        };
        row(s.dinput8, "dinput8.dll", "the loader that starts .asi mods (such as this one).", "no loader there; this mod may be started another way.");
        row(s.winmm, "winmm.dll", "another loader of the same kind.", "none (good, one loader is enough).");
        row(s.dxgi, "dxgi.dll", "a file like this next to the game is usually ReShade or another graphics add-on.", "none.");
        row(s.reshadeIni || s.reshadeLoaded, "ReShade", s.reshadeLoaded ? "loaded in the game right now." : "settings file found.", "not detected.");
        row(s.fsrFile, "FSR2FSR3.asi", s.fsrLoaded ? "found and loaded: a separate frame generation mod." : "found; it is not loaded in the game right now.", "not detected.");
        ImGui::EndTable();
    }
    if (!s.asi.empty()) { std::string l; for (const auto& a : s.asi) { if (!l.empty()) l += ",  "; l += a; } ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled)); ImGui::TextWrapped(".asi files seen: %s", l.c_str()); ImGui::PopStyleColor(); }
    ImGui::Spacing();
    if (s.dinput8 && s.winmm) ImGui::TextColored(ImVec4(1, 0.8f, 0.3f, 1), "Two loaders (dinput8.dll and winmm.dll) are in the folder. One is enough; keep only one so .asi files are not started by both.");
    if (s.reshadeIni || s.reshadeLoaded) ImGui::TextColored(ImVec4(1, 0.8f, 0.3f, 1), "ReShade is present. It and this page's effects both change the picture: while you compare, use one at a time.");
    ImGui::Separator();
    if (ImGui::CollapsingHeader("Display this mod can work with", ImGuiTreeNodeFlags_DefaultOpen)) {
        if (gfx::status.tried) ImGui::Text("Screen: %u x %u, format %s", gfx::status.w, gfx::status.h, gfx::status.formatOk ? "supported" : "NOT supported (HDR or unusual)");
        else ImGui::TextDisabled("Not checked yet: turn effects on or take a screenshot once.");
        Tip("The effects work on normal 8-bit and 10-bit pictures. HDR is left alone on purpose.");
    }
    if (ImGui::CollapsingHeader("120 fps / frame generation")) {
        ImGui::TextWrapped("This mod does not contain a frame generation feature. A separate third-party file (FSR2FSR3.asi) exists that makes the game draw extra in-between pictures, so the screen looks smoother. About it:");
        ImGui::BulletText("It invents the extra pictures; the fight itself still runs at 60 steps a second, and the extra pictures add a little delay.");
        ImGui::BulletText("It is a closed file from someone else: this mod cannot include it, check it or support it. Get it only from a source you trust and read its own notes.");
        ImGui::BulletText("It is started the same way as this mod: put the .asi file in the game folder next to the others. Its zip also holds winmm.dll and winmm.ini: that winmm.dll is the same ASI loader as your dinput8.dll under another name, so it does not replace or overwrite it. With dinput8.dll already in place you can try the .asi alone first; if it does not load, add its winmm.dll and winmm.ini too (two loaders side by side are fine).");
        ImGui::BulletText("Whether an add-on like this is allowed in online play is for you to check against the game's own rules. This mod makes no promise about it.");
        ImGui::BulletText("Use only one picture-changing tool at a time while testing (this page's effects, ReShade, frame generation), so you can tell which one caused a problem.");
        if (ImGui::SmallButton("Open the 120 fps mod page (Tekken Mods)")) OpenLink("https://tekkenmods.com/mod/3689/play-at-120-fps");
        Tip("Opens the 'Play at 120 FPS' page on Tekken Mods in your browser, where you can download it. It is someone else's mod: this mod is not connected to it and cannot check or support it.");
    }
    if (ImGui::CollapsingHeader("ReShade and other graphics add-ons")) {
        ImGui::TextWrapped("ReShade is a popular separate program with a very large collection of effects. It can be used next to this mod. If you want effects this page does not have, ReShade is the place to look; this page is the quick, built-in option that needs nothing installed.");
        ImGui::TextWrapped("Neural / DLSS-style effects need data from inside the game that an overlay like this cannot see, so they cannot be added here.");
        if (ImGui::SmallButton("Open the ReShade website")) OpenLink("https://reshade.me");
        Tip("Opens reshade.me in your browser. It is another person's project with its own rules; this mod is not connected to it.");
        ImGui::SameLine();
        if (ImGui::SmallButton("Open the Ultimate ASI Loader page")) OpenLink("https://github.com/ThirteenAG/Ultimate-ASI-Loader");
        Tip("Opens the page of the dinput8.dll loader that starts .asi mods.");
    }
    LwHeader("LOG FILE FOR TROUBLESHOOTING (setup)");
    const bool gsOpen = ImGui::CollapsingHeader("LOG FILE FOR TROUBLESHOOTING (setup)"); LwBarDot("LOG FILE FOR TROUBLESHOOTING (setup)");
    if (gsOpen) {
        DrawGfxLogBox(2, "Save a log file of this PC's setup",
            "Default OFF. Writes t8gfx_setup.log: one short report of what is in the game folder (loaders, ReShade, frame generation mod, other .asi files), the screen format, whether screenshots can be written to the folder, and the state of the effects. Press Refresh above to write a fresh report.\nUse it when effects say 'not available', something else seems to clash with this mod, or screenshots cannot be saved. No player names or web addresses are written.",
            "Records the same facts as this tab (file names only, nothing from inside the files) plus a few checks: whether the screenshot folder can be written, and which folders the three logs use.");
    }
}

#include "EngineUI.h"
static void DrawGraphicsInfoTab();   // defined in EngineInfoUI.h (included after MatchesUI.h, which it needs)
static void DrawFpsEnginePage() {   // its own chapter below GRAPHICS: frame rate, camera, quality, upscaler, tweaks and the online matchmaking fix
    DrawGraphicsEngineTab();
}
static void DrawGraphicsPage() {
    DrawTabPresets(7);
    ImGui::TextWrapped("Effects drawn on the finished game picture, guides, a frame counter and clean screenshots. Everything is OFF by default; nothing in the game itself is read or changed.");
    DrawGfxMaster();
    if (ImGui::BeginTabBar("GraphicsTabs")) {
        if (LwTabItem("Look")) { DrawGraphicsLookTab(); ImGui::EndTabItem(); }
        if (ImGui::BeginTabItem("Colour tools")) { DrawGraphicsColourTab(); ImGui::EndTabItem(); }
        if (ImGui::BeginTabItem("Shape & retro")) { DrawGraphicsShapeTab(); ImGui::EndTabItem(); }
        if (ImGui::BeginTabItem("Blur & glow")) { DrawGraphicsBlurTab(); ImGui::EndTabItem(); }
        if (ImGui::BeginTabItem("Guides")) { DrawGraphicsGuidesTab(); ImGui::EndTabItem(); }
        if (LwTabItem("Frames & screenshots")) { DrawGraphicsFramesTab(); ImGui::EndTabItem(); }
        if (LwTabItem("Info overlay")) { DrawGraphicsInfoTab(); ImGui::EndTabItem(); }
        if (LwTabItem("Setup & help")) { DrawGraphicsSetupTab(); ImGui::EndTabItem(); }
        ImGui::EndTabBar();
    }
    ImGui::Dummy(ImVec2(0.0f, ImGui::GetTextLineHeight() * 3.0f));   // keep the whole-page reset well apart from the tab's own reset button
    ImGui::Separator();
    ImGui::TextDisabled("Every Graphics setting at once:");
    if (ImGui::Button("Reset the whole Graphics page##gfxall")) GfxResetAll();
    Tip("Every Graphics setting back to its default: effects off, every look slider at no change, guides off, no frame counter, no frame limit, screenshot options and the colour table cleared. Your four hotkeys are kept.");
}
