#pragma once
// ---------------------------------------------------------------- Engine & FPS > "Online: opponent settings"
// 1. Tells a paired opponent (who also has the Pro build with this switch on) my engine settings, and reads theirs (own channel "T8VE", see VoiceChat/SteamChannelProbe.cpp).
// 2. Shows a calm prompt on the loading screen: my settings, what the opponent runs (Pro build / original voice mod / nothing), and optionally their settings.
// 3. Optional sync (OFF by default): when BOTH sides have it on, both use the safest values: the lower frame limit, the higher input delay.
//    Never lower than the game's own (60 frames a second). The saved settings are never changed: the sync is a temporary override that ends with the match.
// Cheap by design: one small step every 150 ms, one small packet a second (on the Steam thread), nothing built while the master switch is off or no match is open.
// Included after MatchesUI.h (it needs the Ov* helpers) and after EngineInfoUI.h (it reuses the slide-away code).

static bool engNetOnce = false;                  // "sync for this match only" (hotkey); ends with the match
static uint64_t engNetPreviewUntil = 0;
struct EngNetLine { std::string text; int kind = 0; };   // kind: 0 normal, 1 heading, 2 note (dim), 3 changed (amber)
static std::vector<EngNetLine> engNetLines;
static std::string engNetTitle;
static EngSlideState engNetSlide;
static int engNetFpsOv = 0, engNetDelOv = -1, engNetKind = 4;   // overrides in force; kind: 0 no mod, 1 original voice mod, 2 Pro without sharing, 3 Pro sharing, 4 checking
static bool engNetSyncShown = false, engNetMineOk = false, engNetConfirmed = false;
static std::vector<std::string> engNetChanged;
static uint64_t engNetNext = 0, engNetPairSince = 0, engNetFightSince = 0, engNetOfflineUntil = 0;
static bool engNetWasOnline = false, engNetWasFight = false, engNetPublished = false;
static std::string engNetOfflineText;
static std::vector<EngNetLine> engNetOfflineLines;

static void EngNetOnceToggle() {
    if (!Ex.enet.on) { Notify("OPPONENT SETTINGS", "Turn on 'Share my engine settings' (Graphics > Engine & FPS) first.", 3); return; }
    engNetOnce = !engNetOnce;
    Notify("OPPONENT SETTINGS", engNetOnce ? "Sync for this match: ON" : "Sync for this match: OFF", 2);
}
static std::string EngNetFpsTxt(int cfg) { return cfg > 0 ? std::to_string(cfg) + " fps" : std::string("game's own (60)"); }
static std::string EngNetDelTxt(int d) { return d >= 0 && d != 0xFF ? std::to_string(d) + (d == 1 ? " frame" : " frames") : std::string("game's own"); }
static std::string EngNetUpTxt(int upq) { if (!(upq & 7)) return "off"; static const char* const q[] = {"native", "Quality", "Balanced", "Performance"}; return std::string((upq & 8) ? "DLSS " : "FSR ") + q[std::clamp((upq & 7) - 1, 0, 3)]; }
static void EngNetClearOverrides(t8e::Mods* m) {
    if (!m) { engNetFpsOv = 0; engNetDelOv = -1; return; }
    if (engNetFpsOv != 0) { m->fps->SetOverride(0); LOG_F(INFO, "online sync ended: frame limit back to your own setting"); engNetFpsOv = 0; }
    if (engNetDelOv >= 0) { m->networkLag->SetOnlineOverride(-1); LOG_F(INFO, "online sync ended: input delay back to your own setting"); engNetDelOv = -1; }
}
static const char* EngNetKindText(int k) {
    switch (k) {
    case 3: return "Pro build (shares its settings)";
    case 2: return "Pro build (not sharing settings)";
    case 1: return "Original FPS mod (its settings are unknown)";
    case 0: return "no mod found";
    default: return "checking...";
    }
}

// one step: publish my settings, read the opponent's, apply or end the sync, rebuild the prompt text
static void EngNetStep(uint64_t now) {
    t8e::Mods* m = t8e::GetMods();
    const EngNetCfg& cfg = Ex.enet;
    const bool online = VoiceChat::onlineMatchOpen.load() || VoiceChat::matchVoicePair.present;
    const bool inFight = m && m->gameplay->PlayersValidCached();
    if (online && !engNetWasOnline) { engNetPairSince = now; engNetConfirmed = false; engNetChanged.clear(); }
    if (!online && engNetWasOnline) engNetOnce = false;
    if (inFight && !engNetWasFight) engNetFightSince = now;
    const bool fightEdge = inFight && !engNetWasFight;
    engNetWasOnline = online; engNetWasFight = inFight;
    if (!cfg.on || !m) {   // switched off: say nothing, end any sync
        if (engNetPublished) { std::lock_guard lock(VoiceChat::engNetMutex); VoiceChat::engNetMine = VoiceChat::EngNetMine(); engNetPublished = false; }
        if (engNetFpsOv != 0 || engNetDelOv >= 0) EngNetClearOverrides(m);
        engNetLines.clear(); engNetSyncShown = false; engNetKind = 4;
        return;
    }
    // In a fight almost nothing is done: the sync is only ever applied on the loading screen. The one exception is the first step of a fight (to tell the Steam thread to send slowly).
    if (!online && (engNetFpsOv != 0 || engNetDelOv >= 0)) EngNetClearOverrides(m);
    if (inFight && !fightEdge) { if (now - engNetFightSince > 4000) engNetLines.clear(); return; }
    if (inFight && fightEdge && online) { static const uint16_t kMs[] = {5000, 2000, 0, 1000}; std::lock_guard lock(VoiceChat::engNetMutex); VoiceChat::engNetMine.slow = true; VoiceChat::engNetMine.slowMs = kMs[std::clamp(cfg.fightSend, 0, 3)]; }
    // my settings (saved ones, and the ones in force now)
    const int fpsCfg = m->fps->Enabled() ? m->fps->Fps() : 0, fpsNow = m->fps->Active() ? m->fps->ActiveFps() : 0;
    const int delCfg = m->networkLag->Enabled(1) ? m->networkLag->Frames(1) : 0xFF, delNow = m->networkLag->OnlineActive() >= 0 ? m->networkLag->OnlineActive() : 0xFF;
    const bool interp = m->interpolation->Enabled(), upOn = m->upscaling->Enabled();
    const int upq = upOn ? (1 + std::clamp(m->upscaling->Quality(), 0, 3)) | (m->upscaling->UsesDlss() ? 8 : 0) : 0;
    const bool want = cfg.sync || engNetOnce;
    VoiceChat::EngNetPeer p; { std::lock_guard lock(VoiceChat::engNetMutex); p = VoiceChat::engNetPeer; }
    static const uint64_t kKeepMs[] = {12000, 6000, 30000, UINT64_MAX};   // the opponent sends slowly (or not at all) during a fight: keep their last settings for this long
    const bool peerPro = online && p.have && now - p.at < kKeepMs[std::clamp(cfg.keep, 0, 3)];
    bool voiceConnected = false; int voiceFlags = -1; { std::lock_guard lock(VoiceChat::presentationMutex); voiceConnected = VoiceChat::peerView.connected; voiceFlags = VoiceChat::peerView.flags; }
    if (!online) engNetKind = 0;
    else if (peerPro) engNetKind = 3;
    else if (voiceConnected && voiceFlags >= 0) engNetKind = 2;
    else if (voiceConnected) engNetKind = now - engNetPairSince > 4000 ? 1 : 4;
    else engNetKind = now - engNetPairSince > 6000 ? 0 : 4;
    // the sync: both sides compute the same answer from the two saved settings
    const auto eff = [](int v) { return v > 0 ? (std::max)(60, v) : 60; };
    const bool fpsBoth = peerPro && want && cfg.syncFps && (p.flags & 16);
    const bool delBoth = peerPro && want && cfg.syncDelay && (p.flags & 32);
    const int agreedFps = fpsBoth ? (std::min)(eff(fpsCfg), eff(p.fps)) : 0;
    const bool delData = delBoth && delCfg != 0xFF && p.delay != 0xFF;
    const int agreedDel = delData ? (std::max)(delCfg, static_cast<int>(p.delay)) : -1;
    const int wantFpsOv = (fpsBoth && fpsCfg > agreedFps) ? agreedFps : 0;
    const int wantDelOv = (delData && delCfg < agreedDel) ? agreedDel : -1;
    if (!online) EngNetClearOverrides(m);
    else if (!inFight) {   // never change anything in the middle of a fight
        if (wantFpsOv != engNetFpsOv) {
            m->fps->SetOverride(wantFpsOv);
            if (wantFpsOv) { LOG_F(INFO, "online sync: frame limit %d -> %d (opponent %d)", fpsCfg, wantFpsOv, static_cast<int>(p.fps)); engNetChanged.push_back("Frame limit: " + EngNetFpsTxt(fpsCfg) + "  ->  " + EngNetFpsTxt(wantFpsOv)); }
            else LOG_F(INFO, "online sync: frame limit back to your own setting");
            engNetFpsOv = wantFpsOv;
        }
        if (wantDelOv != engNetDelOv) {
            m->networkLag->SetOnlineOverride(wantDelOv);
            engNetDelOv = m->networkLag->OnlineOverride();
            if (engNetDelOv >= 0) { LOG_F(INFO, "online sync: online input delay %d -> %d (opponent %d)", delCfg, engNetDelOv, static_cast<int>(p.delay)); engNetChanged.push_back("Input delay (online): " + EngNetDelTxt(delCfg) + "  ->  " + EngNetDelTxt(engNetDelOv)); }
            else LOG_F(INFO, "online sync: input delay back to your own setting");
        }
    }
    engNetMineOk = online && (fpsBoth || delData) && engNetFpsOv == wantFpsOv && engNetDelOv == wantDelOv;
    engNetConfirmed = engNetMineOk && peerPro && (p.flags & 64);
    // publish to the Steam thread
    {
        VoiceChat::EngNetMine me; me.on = true; me.slow = inFight; { static const uint16_t kMs[] = {5000, 2000, 0, 1000}; me.slowMs = kMs[std::clamp(cfg.fightSend, 0, 3)]; }
        me.flags = static_cast<uint8_t>((fpsCfg > 0 ? 1 : 0) | (delCfg != 0xFF ? 2 : 0) | (interp ? 4 : 0) | (upOn ? 8 : 0) | ((want && cfg.syncFps) ? 16 : 0) | ((want && cfg.syncDelay) ? 32 : 0) | (engNetMineOk ? 64 : 0));
        me.fps = static_cast<uint16_t>(fpsCfg); me.fpsNow = static_cast<uint16_t>(fpsNow); me.delay = static_cast<uint8_t>(delCfg); me.delayNow = static_cast<uint8_t>(delNow); me.upq = static_cast<uint8_t>(upq);
        std::lock_guard lock(VoiceChat::engNetMutex); VoiceChat::engNetMine = me; engNetPublished = true;
    }
    // offline note: when a fight starts with engine changes on
    if (fightEdge && !online && cfg.offlineNote) {
        engNetOfflineLines.clear();
        if (m->fps->Active()) engNetOfflineLines.push_back({"Frame limit: " + EngNetFpsTxt(m->fps->ActiveFps()), 0});
        if (interp) engNetOfflineLines.push_back({"Smooth motion: on", 0});
        if (upOn) engNetOfflineLines.push_back({"Upscaler: " + EngNetUpTxt(upq), 0});
        if (m->networkLag->Enabled(0)) engNetOfflineLines.push_back({"Input delay (offline): " + EngNetDelTxt(m->networkLag->Frames(0)), 0});
        if (m->fov->m_enabled.load()) engNetOfflineLines.push_back({"Camera field of view changed", 0});
        engNetOfflineUntil = engNetOfflineLines.empty() ? 0 : now + 6000;
    }
    // the prompt text (online)
    engNetLines.clear(); engNetSyncShown = false;
    if (!online || !cfg.showOnline || now - engNetPairSince >= static_cast<uint64_t>(cfg.hold) * 1000) return;   // the text is only built while the prompt can be on screen
    const auto push = [&](const std::string& t, int k = 0) { engNetLines.push_back({t, k}); };
    const bool syncPrompt = want && peerPro;
    if (syncPrompt) {
        engNetSyncShown = true; engNetTitle = "SYNC WITH OPPONENT";
        const bool oppWants = (p.flags & 48) != 0;
        if (!oppWants) push("The opponent has sync OFF: nothing was changed.", 2);
        else {
            if (cfg.syncFps) {
                if (fpsBoth) push("Frame limit:  you " + EngNetFpsTxt(fpsCfg) + ",  opponent " + EngNetFpsTxt(p.fps) + "  ->  both " + std::to_string(agreedFps) + " fps");
                else push("Frame limit: the opponent has this sync off.", 2);
            }
            if (cfg.syncDelay) {
                if (delData) push("Input delay:  you " + EngNetDelTxt(delCfg) + ",  opponent " + EngNetDelTxt(p.delay) + "  ->  both " + EngNetDelTxt(agreedDel));
                else if (delBoth) push("Input delay: only one of you has the lock on: nothing to match.", 2);
                else push("Input delay: the opponent has this sync off.", 2);
            }
            if (!engNetChanged.empty()) { push("Changed on your side:", 1); for (const auto& c : engNetChanged) push(c, 3); }
            else push("Nothing needed to change on your side.", 2);
            push(engNetConfirmed ? "Status: SYNCED (both sides agree)" : "Status: waiting for the opponent...", 1);
        }
        push("Never lower than the game's own settings. It ends with the match; your saved settings are untouched.", 2);
        return;
    }
    engNetTitle = "ENGINE SETTINGS";
    push("Frame limit: " + EngNetFpsTxt(fpsNow));
    push("Input delay (online): " + EngNetDelTxt(delNow));
    if (interp) push("Smooth motion: on");
    if (upOn) push("Upscaler: " + EngNetUpTxt(upq));
    if (cfg.detail >= 1) {
        push(std::string("Opponent: ") + EngNetKindText(engNetKind), 1);
        if (cfg.detail >= 2 && peerPro) {
            push("Opponent frame limit: " + EngNetFpsTxt(p.fpsNow));
            push("Opponent input delay (online): " + EngNetDelTxt(p.delayNow));
            if (p.flags & 4) push("Opponent smooth motion: on");
            if (p.flags & 8) push("Opponent upscaler: " + EngNetUpTxt(p.upq));
        }
        if (want && engNetKind != 3 && engNetKind != 4) push("Sync is on, but this opponent can not sync.", 2);
    }
}

static void EngNetDraw(const ImGuiIO& io) {
    EngNetCfg& e = Ex.enet; OvCfg& c = e.box;
    const uint64_t now = GetTickCount64();
    const bool preview = now < engNetPreviewUntil;
    if (!e.on && !preview) { if (engNetNext || engNetPublished) EngNetStep(now); engNetNext = 0; return; }
    if (now >= engNetNext) { EngNetStep(now); engNetNext = now + (engNetWasFight ? 1000 : 150); }   // in a fight: once a second, and almost nothing done
    const bool online = engNetWasOnline;
    const std::vector<EngNetLine>* L = nullptr; std::string title = engNetTitle;
    std::vector<EngNetLine> sample;
    if (preview) {
        title = "ENGINE SETTINGS (preview)";
        sample = {{"Frame limit: 144 fps", 0}, {"Input delay (online): 2 frames", 0}, {"Smooth motion: on", 0}, {"Opponent: Pro build (shares its settings)", 1}, {"Changed on your side:", 1}, {"Frame limit: 144 fps  ->  60 fps", 3}};
        L = &sample;
    } else if (online && e.showOnline) {
        const bool windowOpen = now - engNetPairSince < static_cast<uint64_t>(e.hold) * 1000 && (!engNetWasFight || now - engNetFightSince < 3000);
        if (windowOpen && !engNetLines.empty()) L = &engNetLines;
    } else if (!online && now < engNetOfflineUntil && !engNetOfflineLines.empty()) {
        title = "ENGINE CHANGES IN THIS FIGHT"; L = &engNetOfflineLines;
    }
    if (!L) { engNetSlide.curInit = false; return; }
    ImDrawList* dl = ImGui::GetForegroundDrawList(); ImFont* font = ChatFontFor(c.fstyle, ImGui::GetFont());
    const float base = ImGui::GetFontSize() * std::clamp(c.size, 50, 400) / 100.0f, pad = base * 0.6f, gap = base * 0.2f;
    float w = font->CalcTextSizeA(base * 1.05f, FLT_MAX, 0.0f, title.c_str()).x; float h = pad * 2.0f + base * 1.05f;
    for (const EngNetLine& l : *L) { w = (std::max)(w, font->CalcTextSizeA(base, FLT_MAX, 0.0f, l.text.c_str()).x); h += gap + base; }
    w = (std::min)(w + pad * 2.0f, io.DisplaySize.x - 8.0f);
    if (c.w > 0) w = (std::max)(w, (std::min)(io.DisplaySize.x * c.w / 100.0f, io.DisplaySize.x));
    ImVec2 mn(io.DisplaySize.x * c.x / 100.0f - w * 0.5f, io.DisplaySize.y * c.y / 100.0f);
    mn.x = std::clamp(mn.x, 0.0f, (std::max)(0.0f, io.DisplaySize.x - w)); mn.y = std::clamp(mn.y, 0.0f, (std::max)(0.0f, io.DisplaySize.y - h));
    if (!engNetSlide.curInit) { engNetSlide.cur = mn; engNetSlide.curInit = true; }
    ImVec2 want = mn;
    if (!isOpen && e.slide > 0 && !preview) want = EngSlideTarget(engNetSlide, mn, w, h, io, e.slide == 1 ? 0 : e.slide); else engNetSlide.targetOk = false;
    if (isOpen || preview || e.slide == 0) engNetSlide.cur = mn;
    else { const float k = std::clamp(io.DeltaTime * 12.0f, 0.0f, 1.0f); engNetSlide.cur.x += (want.x - engNetSlide.cur.x) * k; engNetSlide.cur.y += (want.y - engNetSlide.cur.y) * k; if (std::fabs(want.x - engNetSlide.cur.x) < 0.5f && std::fabs(want.y - engNetSlide.cur.y) < 0.5f) engNetSlide.cur = want; }
    mn = ImVec2(std::round(engNetSlide.cur.x), std::round(engNetSlide.cur.y)); const ImVec2 mx(mn.x + w, mn.y + h);
    engNetSlide.lastMn = mn; engNetSlide.lastMx = mx;
    OvBusyAdd(mn, mx);   // other overlays (the info overlay) slide away from this prompt
    const int a = std::clamp(c.alpha, 10, 100); const float rad = static_cast<float>(c.round) * base / 16.0f;
    if (c.bgAlpha > 0) dl->AddRectFilled(mn, mx, OvPack(c.bg, c.bgAlpha * a / 100), rad);
    if (c.border) dl->AddRect(mn, mx, OvPack(c.borderCol, a), rad, 0, (std::max)(1.0f, base / 12.0f));
    const ImU32 txt = OvPack(c.col, a), dim = OvPack(c.col, a * 65 / 100), shadow = IM_COL32(0, 0, 0, 160 * a / 100), amber = IM_COL32(255, 190, 60, 255 * a / 100);
    const auto text = [&](ImVec2 p, const std::string& s, ImU32 col, float sz) { dl->AddText(font, sz, ImVec2(p.x + 1, p.y + 1), shadow, s.c_str()); AddStyledText(dl, font, sz, p, col, s.c_str(), 0.0f, c.fstyle); };
    float y = mn.y + pad; text(ImVec2(mn.x + pad, y), title, txt, base * 1.05f); y += base * 1.05f;
    for (const EngNetLine& l : *L) { y += gap; text(ImVec2(mn.x + pad, y), l.text, l.kind == 2 ? dim : l.kind == 3 ? amber : txt, base); y += base; }
    if (isOpen) OvInteract(c, mn, mx, preview);
}
static std::string EngNetStateText() {   // for the Diagnostics page
    if (!Ex.enet.on) return "opponent settings: master switch off";
    std::string t = std::string("opponent settings: ") + EngNetKindText(engNetKind) + ", sync " + ((Ex.enet.sync || engNetOnce) ? "on" : "off");
    if (engNetFpsOv) t += ", frame limit forced to " + std::to_string(engNetFpsOv);
    if (engNetDelOv >= 0) t += ", input delay forced to " + std::to_string(engNetDelOv);
    if (engNetConfirmed) t += ", both sides confirmed";
    return t;
}

// ---- the section in the Engine & FPS tab -------------------------------------------------------------------------
static void EngDrawOnlineSection() {
    EngNetCfg& e = Ex.enet; const EngNetCfg def; OvCfg& c = e.box;
    if (!EngSection("ONLINE: OPPONENT SETTINGS (prompts and sync)", "Shows your engine settings on the loading screen, tells you what the opponent runs, and can match the safest settings with an opponent who also has it on. Online only. The master tickbox is OFF by default.")) return;
    EngNote("Needs the Pro build on both sides to share settings. An opponent with the original voice mod can be recognised, but its settings can not be read. Nothing here is sent or shown while the master tickbox is off.");
    if (ImGui::Checkbox("Share my engine settings with the opponent and show the prompts##engnetmaster", &e.on)) SaveAllSettings();
    Tip("OFF by default. ON: your frame limit, input delay and a few other settings are sent to an opponent who also has this ON (a tiny message once a second, only in an online match), and the prompts below are shown. The sync stays OFF until you tick it.");
    ImGui::BeginDisabled(!e.on);
    if (ImGui::Checkbox("Show the prompt on the loading screen of an online match##engnetshow", &e.showOnline)) SaveAllSettings();
    Tip("ON by default (once the master tickbox is on). A small box on the loading screen. It moves out of the way of other prompts.");
    if (ImGui::Checkbox("Show a short prompt when an offline fight starts with engine changes on##engnetoff", &e.offlineNote)) SaveAllSettings();
    Tip("ON by default. Offline only: a short note listing what is changed (frame limit, smooth motion, upscaler, input delay, camera). Nothing shows if nothing is changed.");
    static const char* const det[] = {"Short: only my settings (default)", "Medium: my settings and what the opponent runs (Pro, original voice mod, none)", "Full: my settings and the opponent's settings"};
    ImGui::SetNextItemWidth(420.0f); int d2 = std::clamp(e.detail, 0, 2);
    if (ImGui::Combo("What the prompt shows##engnetdet", &d2, det, 3)) { e.detail = d2; SaveAllSettings(); }
    Tip("Short is the default. When the sync is on and the opponent has it on too, a bigger prompt with both sides' numbers and the changes is shown whatever you pick here.");
    static const int kHold[] = {8, 15, 25, 40}; static const char* const holdN[] = {"8 seconds", "15 seconds (default)", "25 seconds", "40 seconds"};
    int hi = 1; for (int i = 0; i < 4; ++i) if (kHold[i] == e.hold) hi = i;
    ImGui::SetNextItemWidth(220.0f); if (ImGui::Combo("How long it stays##engnethold", &hi, holdN, 4)) { e.hold = kHold[hi]; SaveAllSettings(); }
    Tip("Counted from the moment the opponent is found. It always goes away 3 seconds after the fight begins.");
    static const char* const fs[] = {"Every 5 seconds (default)", "Every 2 seconds", "None: only on the loading screen", "Every second (same as the loading screen)"};
    ImGui::SetNextItemWidth(380.0f); int f2 = std::clamp(e.fightSend, 0, 3);
    if (ImGui::Combo("Messages to the opponent during a fight##engnetfs", &f2, fs, 4)) { e.fightSend = f2; SaveAllSettings(); }
    Tip("The tiny settings message (14 bytes) that goes to the opponent. On the loading screen it always goes once a second. During a fight nothing changes, so it can go slower: every 5 seconds (default) is enough for the prompt and the sync to stay correct. 'None' sends nothing in a fight: the least traffic, but the opponent's settings can show as unknown after a while and the sync can not be confirmed again until the fight is over. Faster options only help the prompt react sooner.");
    static const char* const kp[] = {"12 seconds (default)", "6 seconds", "30 seconds", "Until the match ends"};
    ImGui::SetNextItemWidth(260.0f); int k2 = std::clamp(e.keep, 0, 3);
    if (ImGui::Combo("Keep the opponent's last settings for##engnetkeep", &k2, kp, 4)) { e.keep = k2; SaveAllSettings(); }
    Tip("How long the last settings you received from the opponent are used when no new message arrives (for example during a fight). Too short and the prompt can flicker or the sync can be undone between rounds. 'Until the match ends' never forgets them, which is the steadiest choice when you send nothing during a fight.");
    ImGui::Spacing(); ImGui::TextUnformatted("Sync with the opponent");
    if (ImGui::Checkbox("Match the safest settings with an opponent who also has the sync ON##engnetsync", &e.sync)) SaveAllSettings();
    Tip("OFF by default. When both of you have this ON, you both use the lower frame limit and the higher input delay. Never lower than the game's own (60 frames a second). Your saved settings are never changed: it is a temporary change for this match, made on the loading screen and never in a fight. Changing settings together can still cause problems online (for example a desync).");
    ImGui::BeginDisabled(!e.sync);
    if (ImGui::Checkbox("Frame limit may be changed by the sync##engnetsfps", &e.syncFps)) SaveAllSettings();
    Tip("Takes the lower of the two frame limits (not under 60). It only ever lowers yours.");
    if (ImGui::Checkbox("Online input delay may be changed by the sync##engnetsdel", &e.syncDelay)) SaveAllSettings();
    Tip("Takes the higher of the two input delays. It only works when you both have the online input delay lock on. It only ever raises yours.");
    ImGui::EndDisabled();
    HotkeyRow("Key: sync for this match only", 85, &e.key, "Unassigned by default. Turns the sync on for the current match only, even when the tickbox above is off. It switches off again when the match ends.");
    ImGui::Spacing(); ImGui::TextUnformatted("Where the prompt goes");
    static const char* const slideNames[] = {"Stay where it is", "Move to the nearest free place (default)", "Slide to the right first", "Slide to the left first", "Slide down first", "Slide up first"};
    ImGui::SetNextItemWidth(320.0f); int s2 = std::clamp(e.slide, 0, 5);
    if (ImGui::Combo("When another prompt is in the way##engnetslide", &s2, slideNames, 6)) { e.slide = s2; SaveAllSettings(); }
    Tip("The prompt slides smoothly to the side, up or down when it would cover another box (notifications, camera windows, chat, the info overlay moves away from it instead).");
    { const bool on = engNetPreviewUntil > GetTickCount64(); if (ImGui::Button(on ? "Close preview##engnetpv" : "Preview for 20 seconds##engnetpv")) { if (on) engNetPreviewUntil = 0; else engNetPreviewUntil = GetTickCount64() + 20000; } }
    Tip("Shows a sample prompt for 20 seconds so you can place it. While the menu is open you can drag it with the left mouse button; the toolbar on it works like on the other boxes.");
    if (OvRSlider("Left / right position##engnetx", &c.x, 0, 100, def.box.x, "%d%%")) SaveAllSettings(); Tip("0 = left edge, 50 = middle, 100 = right edge. The middle of the box.");
    if (OvRSlider("Up / down position##engnety", &c.y, 0, 95, def.box.y, "%d%%")) SaveAllSettings(); Tip("0 = top of the screen. The top of the box.");
    if (OvRSlider("Size##engnetsz", &c.size, 50, 400, def.box.size, "%d%%")) SaveAllSettings();
    if (OvRSlider("Opacity##engnetop", &c.alpha, 10, 100, def.box.alpha, "%d%%")) SaveAllSettings();
    if (OvRSlider("Background opacity##engnetbg", &c.bgAlpha, 0, 100, def.box.bgAlpha, "%d%%")) SaveAllSettings();
    { ImGui::SetNextItemWidth(240); int fs2 = std::clamp(c.fstyle, 0, kChatStyleCount - 1); if (ImGui::Combo("Font / text style##engnetfont", &fs2, kChatStyleNames, kChatStyleCount)) { c.fstyle = fs2; SaveAllSettings(); } }
    OvColor("Text colour##engnettc", c.col); ImGui::SameLine(); OvColor("Background colour##engnetbc", c.bg); if (ovDirty) { ovDirty = false; SaveAllSettings(); }
    if (ImGui::Checkbox("Pin (lock position and size)##engnetpin", &c.pin)) SaveAllSettings();
    ImGui::EndDisabled();
    ImGui::Spacing();
    ImGui::TextDisabled("Right now: %s", EngNetStateText().c_str());
    if (GfxResetButton("Reset the opponent settings##engnetreset", "This section back to its default: master switch off, sync off, prompts on, default place and look. Your hotkey is kept.")) { const int k = e.key; e = EngNetCfg(); e.key = k; engNetPreviewUntil = 0; engNetSlide = EngSlideState(); SaveAllSettings(); }
}
