#pragma once
// ---------------------------------------------------------------- SETTINGS (frame data) > "ONLINE: OPPONENT CHECK" and the frame data log
// 1. Tells a paired opponent (own channel "T8VF", see VoiceChat/SteamChannelProbe.cpp) whether my frame data is on, and reads theirs.
// 2. "Only use frame data online when the opponent uses it too" (default ON): decided on the loading screen and again at a rematch, never in the middle of a match. An opponent with the original
//    author's mod is taken as using frame data (the mod cannot read its settings); an opponent with no mod, or with frame data off, switches mine off for that match.
// 3. A calm prompt on the loading screen (top right) that says what was found, with previews. Nothing is built while the match is a fight or while no match is online.
// Not in the voice-only package and not in the online-restricted package (frame data does not work online there).
// Included after EngineNetUI.h (it reuses the box drawing helpers and the slide-away code).

static uint64_t fdPreviewStart = 0;
static uint64_t fdNext = 0, fdPairSince = 0, fdFightSince = 0, fdIdleSince = 0, fdPromptUntil = 0, fdPreviewPromptUntil = 0;
static bool fdWasOnline = false, fdWasFight = false, fdStarted = false, fdPublished = false, fdLatched = false, fdPromptKeep = false, fdEarlyKeep = false;
static int fdKind = 4;           // 0 no mod found, 1 original mod, 2 Pro build without frame data, 3 Pro build with frame data ON, 4 checking, 5 Pro build with frame data OFF, 6 Pro build with frame data OFF that allows MY frame data
static int fdPromptSig = -1;
static std::vector<EngNetLine> fdLines; static std::string fdTitle = "FRAME DATA"; static EngSlideState fdSlide;

static bool FdAvailable() { return !globals::voiceOnly && !globals::hideOnlineCombatHints; }
static const char* FdKindText(int k) {
    switch (k) {
    case 3: return "Pro build, frame data ON";
    case 6: return "Pro build, frame data off but they allow mine";
    case 5: return "Pro build, frame data not active";
    case 2: return "Pro build without frame data";
    case 1: return "original mod (its frame data settings cannot be read)";
    case 0: return "no mod found";
    default: return "checking...";
    }
}
static bool FdWhenOff(bool online) { const int w = menu::frameAdvantageHints.when; return w == 1 ? online : w == 2 ? !online : false; }   // the 'where' choice: 1 offline only, 2 online only
static bool FdNeedOpp() { return globals::fdMutual || menu::frameAdvantageHints.onlyWithOpp; }   // the Mutual package: always
static uint8_t FdMyFlags() {
    const auto& h = menu::frameAdvantageHints;
    const bool mm = h.master && h.when != 1;   // 'Offline only': for an online opponent my frame data counts as off (it is not used online), so their check stays fair
    return static_cast<uint8_t>((mm ? 1 : 0) | ((mm && h.enabled) ? 2 : 0) | ((mm && h.throwTimeline) ? 4 : 0) | ((mm && h.centre) ? 8 : 0) | (FdNeedOpp() ? 16 : 0) | (overlay::fdOnlineBlocked ? 32 : 0) | (h.allowOpp ? 64 : 0));   // 64: I allow my opponent to use frame data even if mine is off
}
// the text of the prompt for one situation (used by the real prompt and by the previews)
static void FdBuildLines(int kind, bool master, bool onlyOpp, bool blocked, bool allow, std::vector<EngNetLine>& out, bool offlineOnly = false) {
    out.clear();
    const auto push = [&](const std::string& t, int k = 0) { out.push_back({t, k}); };
    if (!master && allow) { push("Your frame data is OFF, but you allow your opponent to use theirs.", 0); push("Nothing is shown for you in this match.", 2); }
    else if (!master) { push("Your frame data is switched OFF (master switch in TRAINING).", 3); push("Nothing is shown for you in this match.", 2); }
    switch (kind) {
    case 3: push("The opponent also uses frame data.", 0); break;
    case 6: push("The opponent's frame data is OFF, but they allow you to use yours.", 0); break;
    case 5: push("The opponent has the mod, but their frame data is not active.", 3); break;
    case 2: push("The opponent has a Pro build that cannot do frame data.", 3); break;
    case 1: push("The opponent uses the original mod (not a Pro build).", 0); push("Frame data is part of it; its settings cannot be read, so it is taken as ON.", 2); break;
    case 0: push("No mod was found for the opponent.", 3); break;
    default: push("Checking what the opponent runs...", 2); break;
    }
    if (master) {
        if (offlineOnly) push("Frame data is OFF online: you chose 'Offline only' (TRAINING chapter).", 1);
        else if (blocked) push(globals::fdMutual ? "Frame data is OFF for this match (in this version it is only used when the opponent uses it too)." : "Frame data is OFF for this match (you chose: only if the opponent uses it too).", 1);
        else if (kind == 3 || kind == 1 || kind == 6) push("Frame data is ON for this match.", 1);
        else if (kind != 4) push("Frame data is ON for you (you chose to use it even if the opponent does not).", 3);
    }
    push("Checked on the loading screen and at a rematch only; changes during a match do nothing.", 2);
}

static void FdNetStep(uint64_t now) {
    t8e::Mods* m = t8e::GetMods();
    const bool online = VoiceChat::onlineMatchOpen.load() || VoiceChat::matchVoicePair.present;
    const bool inFight = m && m->gameplay->PlayersValidCached();
    overlay::fdInFight = inFight;
    const bool fightEdge = inFight && !fdWasFight;
    if (fightEdge) overlay::ClearCentre(menu::frameAdvantageHints.cDetailMode == 1, menu::frameAdvantageHints.cBoxMode == 2);   // a new match / warm-up: start empty when the user chose so
    if (online && !fdWasOnline) { fdPairSince = now; fdStarted = false; fdPromptSig = -1; fdLatched = false; }
    if (!online && fdWasOnline) { fdStarted = false; fdLatched = false; fdPromptSig = -1; }
    if (fightEdge) { fdFightSince = now; fdStarted = true; }
    if (!inFight && fdWasFight) fdIdleSince = now;
    if (!inFight && fdStarted && fdIdleSince && now - fdIdleSince >= 6000) { fdStarted = false; fdPromptSig = -1; }   // a long pause between fights: a loading screen / rematch, check again
    fdWasOnline = online; fdWasFight = inFight;
    auto& h = menu::frameAdvantageHints;
    if (!FdAvailable()) {
        VoiceChat::fdEarlyBits = 0;
        overlay::fdOnlineBlocked = false;
        if (fdPublished) { std::lock_guard lock(VoiceChat::fdNetMutex); VoiceChat::fdNetMine = VoiceChat::FdNetMine(); fdPublished = false; }
        return;
    }
    VoiceChat::FdNetPeer p; { std::lock_guard lock(VoiceChat::fdNetMutex); p = VoiceChat::fdNetPeer; }
    const bool peerPro = online && p.have && now - p.at < 12000;
    bool voiceConnected = false; int voiceFlags = -1; { std::lock_guard lock(VoiceChat::presentationMutex); voiceConnected = VoiceChat::peerView.connected; voiceFlags = VoiceChat::peerView.flags; }
    int kind;
    if (!online) kind = 4;
    else if (peerPro) kind = (p.flags & 1) ? 3 : ((p.flags & 64) ? 6 : 5);   // 64: their frame data is off but they allow mine
    else if (voiceConnected && voiceFlags >= 0) kind = now - fdPairSince > 4000 ? 2 : 4;
    else if (voiceConnected) kind = now - fdPairSince > 4000 ? 1 : 4;
    else kind = now - fdPairSince > 6000 ? 0 : 4;
    if (kind == 4 && fightEdge && online) kind = voiceConnected ? (voiceFlags >= 0 ? 2 : 1) : 0;   // the fight starts: no more waiting for an answer
    if (!fdStarted || fightEdge) {   // only before the fight (loading screen) and at a rematch: never in the middle of a match
        fdKind = kind;
        const bool usesFd = kind == 3 || kind == 1 || kind == 6;   // 6: they allow mine, so the check passes
        const bool blocked = online && FdNeedOpp() && !usesFd;   // not tied to the master switch: switching it on in the middle of a match cannot get round the check
        if (blocked != fdLatched) { fdLatched = blocked; if (overlay::fdLogSink) overlay::fdLogSink(std::string("opponent check: ") + FdKindText(kind) + " -> frame data " + (blocked ? "OFF" : "ON") + " for this match"); }
    }
    overlay::fdOnlineBlocked = (online && fdLatched) || FdWhenOff(online);   // the opponent check (online) or my own 'where' choice (TRAINING chapter)
    const bool mmEarly = h.master && h.when != 1;
    VoiceChat::fdEarlyBits = 32 | (mmEarly ? 64 : 0) | ((!mmEarly && h.allowOpp) ? 128 : 0);   // for the "Opponent found" check before the match is accepted
    // publish my state (a few bytes; slow in a fight)
    { VoiceChat::FdNetMine me; me.on = true; me.slow = inFight; me.flags = FdMyFlags(); std::lock_guard lock(VoiceChat::fdNetMutex); VoiceChat::fdNetMine = me; fdPublished = true; }
    // the prompt (online, before the fight)
    const bool oppHasMod = fdKind == 3 || fdKind == 1 || fdKind == 5 || fdKind == 6;   // a frame data mod (this one or the original), on or off
    const int pw = Ex.fdn.promptWhen;
    const bool promptOk = pw == 3 || (pw == 0 && oppHasMod) || (pw == 1 && h.master) || (pw == 2 && h.master && oppHasMod);
    if (online && Ex.fdn.prompts && promptOk && ((!fdStarted && !inFight) || fightEdge) && fdKind != 4) {
        const int sig = fdKind * 16 + (h.master ? 1 : 0) + (fdLatched ? 2 : 0) + (h.allowOpp ? 4 : 0) + (h.when == 1 ? 8 : 0);
        if (sig != fdPromptSig) {
            fdPromptSig = sig; fdPromptUntil = now + static_cast<uint64_t>(Ex.fdn.hold) * 1000;
            FdBuildLines(fdKind, h.master, FdNeedOpp(), fdLatched, h.allowOpp, fdLines, h.when == 1);
            fdTitle = (h.master && h.when == 1) ? "FRAME DATA: OFFLINE ONLY" : fdLatched ? "FRAME DATA: OFF FOR THIS MATCH" : (!h.master && h.allowOpp) ? "FRAME DATA: ALLOWED FOR THE OPPONENT" : (fdKind == 6) ? "FRAME DATA: THE OPPONENT ALLOWS YOURS" : "FRAME DATA";
            if (overlay::fdLogSink) overlay::fdLogSink(std::string("prompt shown: ") + FdKindText(fdKind) + (h.master ? ", my frame data on" : ", my frame data off") + (h.allowOpp ? ", I allow the opponent to use theirs" : ""));
        }
    }
}

static void FdNetDraw(const ImGuiIO& io) {
    overlay::fdPageOpen = isOpen && currentSection == 1 && !globals::voiceOnly;
    const uint64_t now = GetTickCount64();
    if (now >= fdNext) { FdNetStep(now); fdNext = now + (fdWasFight ? 1000 : 150); }   // also tells the centre numbers whether a fight is running (all packages)
    if (!FdAvailable()) return;
    if (fdEarlyKeep) {   // "keep the preview on" for the 'Opponent found' box: refreshed while no fight runs, dropped when a real match starts
        if (fdWasFight) { fdEarlyKeep = false; VoiceChat::earlyPreviewUntil = 0; }
        else if (VoiceChat::earlyPreviewUntil.load() < now + 30000) VoiceChat::earlyPreviewUntil = now + 60000;
    }
    FdNetCfg& e = Ex.fdn; OvCfg& c = e.box;
    const bool online = fdWasOnline;
    const bool pv = fdPreviewPromptUntil > now || (fdPromptKeep && !fdWasFight);
    const std::vector<EngNetLine>* L = nullptr; std::string title = fdTitle;
    std::vector<EngNetLine> sample;
    if (pv) {   // previews cycle through the situations, 3 seconds each
        struct Case { const char* title; int kind; bool master, blocked, allow; };
        static const Case cs[] = { {"FRAME DATA (preview)", 3, true, false, false}, {"FRAME DATA: OFF FOR THIS MATCH (preview)", 5, true, true, false}, {"FRAME DATA: OFF FOR THIS MATCH (preview)", 0, true, true, false}, {"FRAME DATA (preview)", 1, true, false, false}, {"FRAME DATA: OFF FOR THIS MATCH (preview)", 2, true, true, false}, {"FRAME DATA (preview)", 3, false, false, false},
            {"FRAME DATA: ALLOWED FOR THE OPPONENT (preview)", 3, false, false, true}, {"FRAME DATA: THE OPPONENT ALLOWS YOURS (preview)", 6, true, false, false}, {"FRAME DATA: ALLOWED FOR THE OPPONENT (preview)", 6, false, false, true} };
        constexpr int kCases = static_cast<int>(sizeof cs / sizeof cs[0]);
        const int ix = static_cast<int>(((fdPreviewPromptUntil > now ? now - fdPreviewStart : now) / 3000) % kCases);
        const Case& k = cs[ix]; title = k.title; FdBuildLines(k.kind, k.master, true, k.blocked, k.allow, sample); L = &sample;
    } else if (online && e.prompts && now < fdPromptUntil && !fdLines.empty() && (!fdWasFight || now - fdFightSince < 3000)) L = &fdLines;
    if (!L) { fdSlide.curInit = false; return; }
    ImDrawList* dl = ImGui::GetForegroundDrawList(); ImFont* font = ChatFontFor(c.fstyle, ImGui::GetFont());
    const float base = ImGui::GetFontSize() * std::clamp(c.size, 50, 400) / 100.0f, pad = base * 0.6f, gap = base * 0.2f;
    const float wrapW = (std::min)(io.DisplaySize.x * 0.30f, base * 26.0f);
    float w = font->CalcTextSizeA(base * 1.05f, FLT_MAX, 0.0f, title.c_str()).x; float h = pad * 2.0f + base * 1.05f;
    std::vector<std::vector<std::string>> wrapped;
    for (const EngNetLine& l : *L) {   // simple word wrap so long sentences stay inside the box
        std::vector<std::string> ls; std::string cur, word; std::string t = l.text + " ";
        for (char ch : t) { if (ch == ' ') { std::string trial = cur.empty() ? word : cur + " " + word; if (!cur.empty() && font->CalcTextSizeA(base, FLT_MAX, 0.0f, trial.c_str()).x > wrapW) { ls.push_back(cur); cur = word; } else cur = trial; word.clear(); } else word += ch; }
        if (!cur.empty()) ls.push_back(cur);
        for (const auto& s : ls) { w = (std::max)(w, font->CalcTextSizeA(base, FLT_MAX, 0.0f, s.c_str()).x); h += base; }
        h += gap; wrapped.push_back(std::move(ls));
    }
    w = (std::min)(w + pad * 2.0f, io.DisplaySize.x - 8.0f);
    ImVec2 mn(io.DisplaySize.x * c.x / 100.0f - w * 0.5f, io.DisplaySize.y * c.y / 100.0f);
    mn.x = std::clamp(mn.x, 0.0f, (std::max)(0.0f, io.DisplaySize.x - w)); mn.y = std::clamp(mn.y, 0.0f, (std::max)(0.0f, io.DisplaySize.y - h));
    if (!fdSlide.curInit) { fdSlide.cur = mn; fdSlide.curInit = true; }
    ImVec2 want = mn;
    if (!isOpen && e.slide > 0 && !pv) want = EngSlideTarget(fdSlide, mn, w, h, io, e.slide == 1 ? 0 : e.slide); else fdSlide.targetOk = false;
    if (isOpen || pv || e.slide == 0) fdSlide.cur = mn;
    else { const float k = std::clamp(io.DeltaTime * 12.0f, 0.0f, 1.0f); fdSlide.cur.x += (want.x - fdSlide.cur.x) * k; fdSlide.cur.y += (want.y - fdSlide.cur.y) * k; }
    mn = ImVec2(std::round(fdSlide.cur.x), std::round(fdSlide.cur.y)); const ImVec2 mx(mn.x + w, mn.y + h);
    fdSlide.lastMn = mn; fdSlide.lastMx = mx;
    OvBusyAdd(mn, mx);
    const int a = std::clamp(c.alpha, 10, 100); const float rad = static_cast<float>(c.round) * base / 16.0f;
    if (c.bgAlpha > 0) dl->AddRectFilled(mn, mx, OvPack(c.bg, c.bgAlpha * a / 100), rad);
    if (c.border) dl->AddRect(mn, mx, OvPack(c.borderCol, a), rad, 0, (std::max)(1.0f, base / 12.0f));
    const ImU32 txt = OvPack(c.col, a), dim = OvPack(c.col, a * 65 / 100), shadow = IM_COL32(0, 0, 0, 160 * a / 100), amber = IM_COL32(255, 190, 60, 255 * a / 100);
    const auto text = [&](ImVec2 p, const std::string& s, ImU32 col, float sz) { dl->AddText(font, sz, ImVec2(p.x + 1, p.y + 1), shadow, s.c_str()); AddStyledText(dl, font, sz, p, col, s.c_str(), 0.0f, c.fstyle); };
    float y = mn.y + pad; text(ImVec2(mn.x + pad, y), title, title.find("OFF") != std::string::npos ? amber : txt, base * 1.05f); y += base * 1.05f;
    size_t li = 0;
    for (const EngNetLine& l : *L) { y += gap; for (const auto& s : wrapped[li]) { text(ImVec2(mn.x + pad, y), s, l.kind == 2 ? dim : (l.kind == 3 ? amber : txt), base); y += base; } ++li; }
    if (isOpen) OvInteract(c, mn, mx, pv);
}
static std::string FdNetStateText() {   // for the Diagnostics page
    if (!FdAvailable()) return "frame data opponent check: not in this package";
    const auto& h = menu::frameAdvantageHints;
    std::string t = std::string("frame data: master ") + (h.master ? "on" : "off") + ", only with opponent " + (globals::fdMutual ? "fixed on (Mutual package)" : h.onlyWithOpp ? "on" : "off") + ", allow opponent when mine is off " + (h.allowOpp ? "on" : "off") + ", where: " + (h.when == 1 ? "offline only" : h.when == 2 ? "online only" : "online and offline") + ", centre numbers " + (h.centre ? "on" : "off") + ", look " + std::to_string(h.look);
    t += ", keys (master / middle numbers / detail list / allow opponent): " + (Ex.fdn.keyMaster ? HotkeyName(Ex.fdn.keyMaster) : std::string("-")) + " / " + (Ex.fdn.keyCentre ? HotkeyName(Ex.fdn.keyCentre) : std::string("-")) + " / " + (Ex.fdn.keyDetail ? HotkeyName(Ex.fdn.keyDetail) : std::string("-")) + " / " + (Ex.fdn.keyAllow ? HotkeyName(Ex.fdn.keyAllow) : std::string("-"));
    t += std::string(", ring shape (P1 / P2) ") + std::to_string(h.ringShape) + " / " + std::to_string(h.ringShape2) + ", samples in front (numbers / throw cards / boxes): " + (h.frontFly ? "on" : "off") + " / " + (h.frontThrow ? "on" : "off") + " / " + (h.frontBox ? "on" : "off");
    t += std::string(", opponent: ") + FdKindText(fdKind) + ", switched off for this match: " + (overlay::fdOnlineBlocked ? "yes" : "no");
    return t;
}

// "Where is frame data used": online and offline (default), offline only, online only. Drawn next to both master switches (the same setting). It can only narrow the opponent rule, never widen it.
static void FdDrawWhenRow(const char* id) {
    if (!FdAvailable() || globals::hideOnlineCombatHints) return;
    auto& h = menu::frameAdvantageHints;
    static const char* const names[] = {"Online and offline (default)", "Offline only", "Online only"};
    ImGui::PushID(id);
    ImGui::SetNextItemWidth(ImGui::GetFontSize() * 17.0f);
    if (ImGui::Combo("Use frame data in##fdwhen", &h.when, names, 3)) { SaveAllSettings(); if (overlay::fdLogSink) overlay::fdLogSink(std::string("where frame data is used: ") + names[h.when]); }
    Tip("Where frame data is used at all (the flying numbers, the throw timeline and the middle numbers).\nOnline and offline: everywhere (default).\nOffline only: practice, warm-ups and offline fights; in online matches nothing is shown, and an opponent is told your frame data is off.\nOnline only: only in online matches; offline nothing is shown.\nThe opponent rule below still applies on top of this: this choice can only switch frame data off in more places, never on. The same setting appears next to both master switches. It is applied within a second, but the opponent is only told on the next loading screen or rematch.");
    ImGui::SameLine(); ImGui::BeginDisabled(h.when == 0); if (ImGui::SmallButton("R")) { h.when = 0; SaveAllSettings(); } ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) TipShow("Back to the default (online and offline)");
    if (h.when == 1) ImGui::TextColored(ImVec4(1.0f, 0.82f, 0.25f, 1.0f), "Frame data is off in online matches.");
    else if (h.when == 2) ImGui::TextColored(ImVec4(1.0f, 0.82f, 0.25f, 1.0f), "Frame data is off offline (practice and warm-ups).");
    ImGui::PopID();
}

// The opponent rule, at the top of the TRAINING chapter (not in the Mutual package: there it is fixed and only explained).
// ---- the confirmation window for switching "only use frame data online when my opponent uses it too" OFF. The tickbox stays ON until the person confirms.
// Nothing here runs unless the person just unticked it. Hotkeys and loaded setups are not asked (the person already agreed here once).
static const char* const kFdOppList[] = {
    "With this off, you see frame data in online matches even when your opponent does not have this mod or frame data on their screen.",
    "That gives you information they do not have, so it can feel unfair to them.",
    "It is meant for specific uses, for example when the other players also have a frame data mod like this one (or similar) and are fine with it.",
    "It is not meant for competitive online play against people who have not agreed.",
    "Tournaments, events and communities may have their own rules about extra tools. Please check them before you play there.",
    "The game and its platform have their own rules and terms. It is up to you to know them and follow them.",
    "Offline modes and practice are not affected by this tick.",
    "It is your choice and your responsibility. The mod is provided as it is, without any promise, and you use it at your own risk.",
    "Turning it back on is instant and asks nothing.",
};
static bool fdOppAsk = false, fdOppOpened = false; static int fdOppSeen = 0, fdOppAt = 0;
static void FdOppAskTick() {   // called every frame from the overlay (cheap: returns at once while nothing is asked)
    if (!fdOppAsk) return;
    const int fr = ImGui::GetFrameCount(); static const char* const kName = "Before you turn this off##fdoppask";
    if (!fdOppOpened) { ImGui::OpenPopup(kName); fdOppOpened = true; fdOppAt = fr; }
    if (fr - fdOppSeen > 2 && fr > fdOppAt + 2) { ImGui::ClosePopupToLevel(0, true); fdOppAsk = fdOppOpened = false; return; }   // the tickbox is no longer on the screen (another tab, section or chapter)
    const float fs = ImGui::GetFontSize(); const ImGuiIO& io = ImGui::GetIO();
    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.45f), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSizeConstraints(ImVec2((std::min)(fs * 30.0f, io.DisplaySize.x * 0.9f), 0.0f), ImVec2((std::min)(fs * 40.0f, io.DisplaySize.x * 0.92f), io.DisplaySize.y * 0.9f));
    if (!ImGui::BeginPopupModal(kName, nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings)) { if (fr > fdOppAt) fdOppAsk = fdOppOpened = false; return; }   // Esc or a click elsewhere: the tickbox stays ON
    ImGui::PushTextWrapPos((std::min)(fs * 36.0f, io.DisplaySize.x * 0.85f));
    ImGui::TextColored(ImVec4(1.0f, 0.82f, 0.25f, 1.0f), "Please read this before you turn it off:");
    ImGui::Spacing();
    for (const char* ln : kFdOppList) { ImGui::Bullet(); ImGui::SameLine(); ImGui::TextUnformatted(ln); }
    ImGui::PopTextWrapPos();
    ImGui::Separator();
    if (ImGui::Button("I understand, turn it off")) { menu::frameAdvantageHints.onlyWithOpp = false; SaveAllSettings(); fdOppAsk = fdOppOpened = false; ImGui::CloseCurrentPopup(); }
    Tip("Only now the tickbox is switched off. The yellow warning line then stays under it.");
    ImGui::SameLine(); if (ImGui::Button("Keep it on")) { fdOppAsk = fdOppOpened = false; ImGui::CloseCurrentPopup(); }
    Tip("Nothing changes. The tickbox stays ON.");
    ImGui::SameLine(); if (ImGui::Button("Close")) { fdOppAsk = fdOppOpened = false; ImGui::CloseCurrentPopup(); }
    Tip("The same as Keep it on. Esc, a click outside this window, or going to another tab or chapter also keeps it ON.");
    ImGui::EndPopup();
}
static void FdDrawOnlyOppRow() {
    if (!FdAvailable()) return;
    auto& h = menu::frameAdvantageHints;
    if (globals::fdMutual) {
        ImGui::PushTextWrapPos(ImGui::GetFontSize() * 42.0f);
        ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f), "Online, frame data only works when your opponent uses it too. Offline it works fully, with no limits.");
        ImGui::PopTextWrapPos();
        Tip("Fixed in this version: nothing in the menu, the settings file or the console changes it. It is checked on the loading screen and at a rematch, never in the middle of a match. An opponent with the original mod counts as using it. An opponent with no mod, or with frame data off, switches yours off for that match. Offline is never affected.");
        return;
    }
    fdOppSeen = ImGui::GetFrameCount();
    { bool v = h.onlyWithOpp; if (ImGui::Checkbox("Only use frame data online when my opponent uses it too", &v)) { if (v) { h.onlyWithOpp = true; SaveAllSettings(); } else if (!fdOppAsk) { fdOppAsk = true; fdOppOpened = false; fdOppSeen = ImGui::GetFrameCount(); } } }   // switching it OFF asks first (the tickbox stays ON until confirmed)
    Tip("ON by default. In an online match, frame data (the flying numbers, the throw timeline and the middle numbers) is only shown when the opponent also has frame data active, so both players have the same information.\n"
        "It is checked on the loading screen and again at a rematch, never in the middle of a match: if the opponent switches theirs off during a match, nothing changes until the next loading screen.\n"
        "An opponent with the original mod counts as using it (its settings cannot be read). An opponent with no mod, or with frame data off, switches yours off for that match. Offline is never affected.\n\n"
        "Unticking it asks you to confirm first. Read this before you do:\n"
        "- With this off, you see frame data in online matches even when your opponent does not have this mod or frame data on their screen.\n"
        "- That gives you information they do not have, so it can feel unfair to them.\n"
        "- It is meant for specific uses, for example when the other players also have a frame data mod like this one (or similar) and are fine with it.\n"
        "- It is not meant for competitive online play against people who have not agreed.\n"
        "- Offline modes and practice are not affected by this tick.\n"
        "- It is your choice and your responsibility. The mod is provided as it is, without any promise, and you use it at your own risk.\n"
        "- Turning it back on is instant and asks nothing.");
    if (!h.onlyWithOpp) {
        ImGui::PushTextWrapPos(ImGui::GetFontSize() * 42.0f);
        ImGui::TextColored(ImVec4(1.0f, 0.82f, 0.25f, 1.0f), "Careful: with this off you see frame data that the other player may not have. In online matches that can feel unfair to them.");
        ImGui::PopTextWrapPos();
    }
}

// The tickbox for "my frame data is off, but my opponent may use theirs". Separate from the master switch; default OFF.
static void FdDrawAllowRow() {
    if (!FdAvailable()) return;
    auto& h = menu::frameAdvantageHints;
    if (ImGui::Checkbox("Allow my opponent to use frame data and training help, even when mine is off", &h.allowOpp)) { SaveAllSettings(); if (overlay::fdLogSink) overlay::fdLogSink(std::string("allow the opponent to use frame data: ") + (h.allowOpp ? "ON" : "OFF")); }
    Tip("OFF by default. Works on its own: it does not need the master switch. It covers the whole TRAINING chapter (frame numbers, throw timeline, middle numbers).\n"
        "Use it when you do not want these numbers for yourself but do not mind your opponent having them. Your frame data stays off for you; your opponent is told they may use theirs, so a version that only uses frame data when the other player has it (the restricted_online_use package) lets them.\n"
        "Both of you see a short message about it on the loading screen and on the 'Opponent found' screen. It is read on the loading screen and at a rematch, never in the middle of a match. It only does something when both of you have this build; older versions cannot read it.\n"
        "It cannot switch anything on or off on the opponent's screen: it only tells them they are allowed. There is a hotkey for it under HOTKEYS below.");
    if (h.allowOpp && h.master) { ImGui::PushTextWrapPos(ImGui::GetFontSize() * 42.0f); ImGui::TextDisabled("Your frame data is ON right now, so this changes nothing yet. It counts when you switch yours off."); ImGui::PopTextWrapPos(); }
}

// Hotkeys (ids 350..353). Not assigned by default. Ctrl / Alt / Shift can be part of the key. Always usable, even while the master switch is off.
// The master and the "allow my opponent" keys are here (top of the chapter); the two keys for the middle numbers are in that section (FdDrawCentreKeys).
static void FdDrawKeysSection() {
    FdNetCfg& e = Ex.fdn;
    if (!ImGui::CollapsingHeader("HOTKEYS (frame data on / off, allow my opponent)")) return;
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 42.0f);
    ImGui::TextDisabled("None is assigned by default. Click Assign, then press the key; hold Ctrl, Alt or Shift while pressing it to include them, for example Ctrl + F7 or Ctrl + Alt + F8. Clear removes the key. The keys for the big numbers in the middle are in the CENTRE NUMBERS section below.");
    ImGui::PopTextWrapPos();
    HotkeyRow("Key: frame data on / off", 350, &e.keyMaster, "Unassigned by default. The same switch as 'Frame data ON (master switch)' above. Works at any time, also in a match, and shows a short note on the screen.");
    HotkeyRow("Key: allow my opponent training help on / off", 353, &e.keyAllow, "Unassigned by default. The same switch as 'Allow my opponent to use frame data and training help, even when mine is off'. It counts at the next loading screen or rematch, not in the match you are in.");
    if (GfxResetButton("Reset these keys##fdkeys", "Removes the hotkeys above. Nothing else is changed.")) { e.keyMaster = e.keyAllow = 0; if (bindingExtra == 350 || bindingExtra == 353) bindingExtra = 0; SaveAllSettings(); }
}
// In the CENTRE NUMBERS section: the master switch again (the very same switch as at the top of the chapter), so everything about the middle numbers is in one place.
static void FdDrawCentreMaster() {
    auto& h = menu::frameAdvantageHints;
    if (ImGui::Checkbox("Frame data ON (master switch)##centremaster", &h.master)) SaveAllSettings();
    Tip("The same switch as 'Frame data ON (master switch)' at the top of this chapter: turns ALL frame data on or off (the flying numbers, the throw-break timeline and the big numbers in the middle). Everything below is greyed out while it is off.");
    ImGui::SameLine(); ImGui::TextDisabled("(same switch as at the top)");
    FdDrawWhenRow("centrewhen");
}
// The two hotkeys of the middle numbers. Drawn with the greying switched off by the caller: a key can always be assigned.
static void FdDrawCentreKeys() {
    FdNetCfg& e = Ex.fdn;
    ImGui::Separator(); ImGui::TextDisabled("Keys for the middle numbers (none assigned by default; Ctrl, Alt and Shift can be part of a key)");
    HotkeyRow("Key: big numbers in the middle on / off", 351, &e.keyCentre, "Unassigned by default. The same switch as 'Show the big numbers in the middle' (the two number boxes). The settings of the boxes are kept.");
    HotkeyRow("Key: detail list in the middle on / off", 352, &e.keyDetail, "Unassigned by default. The same switch as 'More details in the middle' (the small list of the latest moves under the boxes).");
    if (GfxResetButton("Reset these two keys##fdckeys", "Removes the two hotkeys above. Nothing else is changed.")) { e.keyCentre = e.keyDetail = 0; if (bindingExtra == 351 || bindingExtra == 352) bindingExtra = 0; SaveAllSettings(); }
}

// ---- the sections in SETTINGS ---------------------------------------------------------------------------------------
static void FdDrawOnlineSection() {
    if (!FdAvailable()) return;
    auto& h = menu::frameAdvantageHints; FdNetCfg& e = Ex.fdn; const FdNetCfg def; OvCfg& c = e.box;
    if (!ImGui::CollapsingHeader("ONLINE: OPPONENT CHECK (frame data)")) return;
    ImGui::PushID("fdnet");
    ImGui::TextDisabled("The switch 'Only use frame data online when my opponent uses it too' is at the top of this chapter.");
    ImGui::BeginDisabled(!h.master);
    if (ImGui::Checkbox("Show it on the 'Opponent found' screen before I accept (frame data ON / OFF)", &e.preAccept)) SaveAllSettings();
    Tip("ON by default. On the match-found screen, before you accept, the small voice / text / camera box also says whether the opponent has frame data ON or OFF, or has a Pro build without frame data. It needs the Pro build on both sides; opponents with the original mod or no mod say nothing there (they cannot be told apart yet). Its place and size are the ones of that box (VOICE, TEXT, CAMERA > Voice tab). Use its Preview button there to see it.");
    { const bool on = VoiceChat::earlyPreviewUntil.load() > GetTickCount64(); if (ImGui::Button(on ? "Close the preview##fdearly" : "Preview the 'Opponent found' box (10 s)##fdearly")) { fdEarlyKeep = false; VoiceChat::earlyPreviewUntil = on ? 0 : GetTickCount64() + 10000; } }
    Tip("Shows that box where it appears on the match-found screen, cycling through the cases 2.5 seconds each (frame data ON, OFF, no frame data in that Pro build). The box is the same one as the voice / text / camera box, so its place and size are set in VOICE, TEXT, CAMERA > Voice tab.");
    ImGui::SameLine(); ImGui::Checkbox("Keep the preview on##fdearlykeep", &fdEarlyKeep);
    Tip("The preview does not stop after 10 seconds. It goes away when you untick this or when a real match starts (the real box takes its place).");
    if (ImGui::Checkbox("Show a prompt on the loading screen", &e.prompts)) SaveAllSettings();
    Tip("ON by default. A small box at the top right of the loading screen that says what the opponent uses and whether frame data is on for this match. It moves out of the way of other prompts and goes away by itself. The list on the right says when it shows.");
    ImGui::SameLine();
    {
        static const char* const whenNames[] = {"Only if my opponent has a frame data mod (default)", "Only if my frame data is ON", "Only if mine is ON and my opponent has a frame data mod", "Always"};
        ImGui::BeginDisabled(!e.prompts);
        ImGui::SetNextItemWidth(ImGui::GetFontSize() * 26.0f);
        if (ImGui::BeginCombo("##fdpromptwhen", whenNames[std::clamp(e.promptWhen, 0, 3)])) {
            for (int i = 0; i < 4; ++i) if (ImGui::Selectable(whenNames[i], i == e.promptWhen)) { e.promptWhen = i; SaveAllSettings(); }
            ImGui::EndCombo();
        }
        ImGui::EndDisabled();
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) TipShow("%s",
            "When the loading-screen prompt appears.\n"
            "Only if my opponent has a frame data mod (default): when the opponent runs this Pro build with frame data on or off, allowed or not, or the original frame data mod. Not against players with no mod or a Pro build without frame data.\n"
            "Only if my frame data is ON: whenever my own frame data master switch is on.\n"
            "Only if mine is ON and my opponent has a frame data mod: both of the above.\n"
            "Always: in every online match.\n"
            "The prompt itself says what the opponent uses and whether frame data is on for this match.");
    }
    ImGui::SetNextItemWidth(260.0f); if (ImGui::SliderInt("It stays for", &e.hold, 5, 40, "%d s")) SaveAllSettings();
    Tip("Counted from the moment the opponent is found (12 seconds by default). It always goes away 3 seconds after the fight begins.");
    static const char* const slideNames[] = {"Stay where it is", "Move to the nearest free place (default)", "Slide to the right first", "Slide to the left first", "Slide down first", "Slide up first"};
    ImGui::SetNextItemWidth(320.0f); int s2 = std::clamp(e.slide, 0, 5);
    if (ImGui::Combo("When another prompt is in the way", &s2, slideNames, 6)) { e.slide = s2; SaveAllSettings(); }
    Tip("The prompt slides to the side, up or down when it would cover another box (notifications, camera windows, chat, other prompts).");
    { const bool on = fdPreviewPromptUntil > GetTickCount64(); if (ImGui::Button(on ? "Close the prompt preview" : "Preview the prompts (cycles, then stops)")) fdPreviewPromptUntil = on ? 0 : (fdPreviewStart = GetTickCount64()) + 27000; }
    Tip("Shows the prompt as it looks in each situation, 3 seconds each: opponent uses it, opponent has it off, no mod, original mod, Pro build without it, your own switch off, you allow the opponent to use theirs, and the opponent allows you to use yours. You can drag it with the left mouse button while this menu is open.");
    ImGui::SameLine(); ImGui::Checkbox("Keep the preview on", &fdPromptKeep);
    Tip("The preview does not stop by itself. It goes away when you untick this or when a real match starts (the real prompt takes its place).");
    if (OvRSlider("Left / right position##fdx", &c.x, 0, 100, def.box.x, "%d%%")) SaveAllSettings(); Tip("0 = left edge, 50 = middle, 100 = right edge. The middle of the box.");
    if (OvRSlider("Up / down position##fdy", &c.y, 0, 95, def.box.y, "%d%%")) SaveAllSettings(); Tip("0 = top of the screen. The top of the box.");
    if (OvRSlider("Size##fdsz", &c.size, 50, 400, def.box.size, "%d%%")) SaveAllSettings();
    if (OvRSlider("Opacity##fdop", &c.alpha, 10, 100, def.box.alpha, "%d%%")) SaveAllSettings();
    if (OvRSlider("Background opacity##fdbg", &c.bgAlpha, 0, 100, def.box.bgAlpha, "%d%%")) SaveAllSettings();
    { ImGui::SetNextItemWidth(240); int fs2 = std::clamp(c.fstyle, 0, kChatStyleCount - 1); if (ImGui::Combo("Font / text style##fdfont", &fs2, kChatStyleNames, kChatStyleCount)) { c.fstyle = fs2; SaveAllSettings(); } }
    OvColor("Text colour##fdtc", c.col); ImGui::SameLine(); OvColor("Background colour##fdbc", c.bg); if (ovDirty) { ovDirty = false; SaveAllSettings(); }
    if (ImGui::Checkbox("Pin (lock position and size)##fdpin", &c.pin)) SaveAllSettings();
    ImGui::EndDisabled();
    ImGui::TextDisabled("Right now: %s", FdNetStateText().c_str());
    if (GfxResetButton("Reset the opponent check##fdreset", "This section back to its default: only with opponent ON, prompts ON, 12 seconds, top right. Your log tickbox is kept.")) { const bool lg = e.log; const std::string ld = e.logDir; const int k1 = e.keyMaster, k2 = e.keyCentre, k3 = e.keyDetail, k4 = e.keyAllow; e = FdNetCfg(); e.log = lg; e.logDir = ld; e.keyMaster = k1; e.keyCentre = k2; e.keyDetail = k3; e.keyAllow = k4; h.onlyWithOpp = true; fdPreviewPromptUntil = 0; fdPromptKeep = false; SaveAllSettings(); }
    ImGui::PopID();
}
static void FdDrawLogSection() {   // the only log section in SETTINGS: the frame data log. The other logs, the game-close zip and "switch every log on" are in DIAGNOSTICS; the console log is in CONSOLE.
    const bool fdLogOpen = ImGui::CollapsingHeader("FRAME DATA LOG");
    Tip("The log file of this chapter: a plain text file called t8framedata.log in the mod's settings folder, next to your settings. Open the section to switch it on (OFF by default; nothing is written while it is off). It holds one line for every frame data number that is shown and a line when the opponent check decides, so a problem with frame data can be found. It is part of the diagnostics zip. The game and the original mod's files are not touched.");
    if (!fdLogOpen) return;
    ImGui::PushID("fdlog");
    if (ImGui::Checkbox("Save a frame data log (t8framedata.log)", &Ex.fdn.log)) SaveAllSettings(); LwHere(18, Ex.fdn.log);
    Tip("Default OFF. One line for every frame data number that is shown, and a line when the opponent check decides, so a problem with frame data or with the opponent check can be found. It is OUR file next to your settings; the original mod's files are not touched. It is part of the diagnostics zip. Same switch as in Diagnostics and in the log list.");
    ImGui::TextDisabled("Log file: %s", Utf8((SettingsDir() / L"t8framedata.log").wstring()).c_str());
    ImGui::TextDisabled("The other logs, the zip when the game closes and 'switch every log on' are in DIAGNOSTICS. The console log is in CONSOLE.");
    ImGui::PopID();
}
