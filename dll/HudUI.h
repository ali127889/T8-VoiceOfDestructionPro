#pragma once
// HUD ELEMENTS chapter (section 14): hide single parts of the game's fight HUD / loading screen / post-match panel, per player side.
// Defaults: master OFF, every part "as in the game" (shown). Nothing runs in the game while nothing is chosen.
// The engine part (finding the widgets by their design names and making them see-through) is Engine/mods/HudElements.cpp.
// Included inside namespace menu (no includes here).

static const char* const kHudLabel[kHudN] = {
    "Rank badge and rank name", "Promotion / demotion notice", "Tekken Prowess number", "Win streak counter", "Title plate (the banner under the name)",
    "Ghost icon", "Platform icon (PC / console mark)", "Player name and name plate", "Character name", "Character icon", "Post-match bonus panel (after the fight)",
    "Life bars", "Round timer in the middle", "Heat meter (the game calls it Zone)", "Game version number", "Round win lights (the dots by the life bars)", "Life percentage numbers", "Dark boxes at the far left / right (Rage bar base)", "Connection bar (bottom right: RTT, delay, rollback)", "Whole HUD frames (life bar frames, heat bar, name panels)", "Stage name text (top of the screen)",
    "Button hints at the bottom (Open Menu, Restart, Remember)", "Matchmaking banner (Quick Match, searching...)", "Opponent found screen (the blue pop-up before an online match)"};
static const char* const kHudTip[kHudN] = {
    "The rank icon and rank name beside each player's health bar (ranked and player matches).",
    "The text that says a player is close to a promotion or a demotion.",
    "The Tekken Prowess number and its icon next to each player.",
    "The number of wins in a row, next to each player.",
    "The title banner a player picked (the plate under the player name).",
    "The small ghost mark shown for a ghost opponent.",
    "The mark that tells which platform (PC, PlayStation, Xbox) a player is on.",
    "The online name of the player and the plate behind it.",
    "The name of the character each player uses.",
    "The small character picture next to the health bar.",
    "The bonus panel that comes up after a fight (rewards, progress). One panel for both players, so the side choice does not matter.",
    "The two life bars (the bar and its effects). Left / right can be chosen.",
    "The round timer in the middle of the top bar. One timer for both players, so the side choice does not matter. The name is a common one: while it is hidden, other screens with a part of that name may lose theirs too.",
    "The heat meter: the heat icon, the heat timer and the dark base boxes at the far left / right of the top bar. The game calls it Zone (found in a real name list). Left / right can be chosen.",
    "The small 'Ver. 3.03.06' text at the top. One choice for both players.",
    "The round win dots / lights next to each life bar.",
    "The life percentage numbers, if the game shows them.",
    "The dark slanted boxes at the far left and right of the top bar, outside the life bars (the base of the Rage bar and its effects). Names are a first guess: switch it on, look, and write to me if something is still there.",
    "The connection bar at the bottom right (RTT, delay frames, rollback frames, the wifi icon and the connecting symbol). One choice for both players.",
    "The big containers the game builds the fight HUD from (the life bar frames, the heat bar under them, the name panels). Hiding them takes everything inside with it. Only in 'Hide everything' by default; use it when single parts leave a frame behind. One choice for both players.",
    "The stage name text the game shows at the top of the screen. One choice for both players.",
    "The row of button hints at the bottom of the screen in warm-up and training ('Open Menu', 'Restart', 'Remember'). The game calls it ControlGuide (found in a real name list). Not part of any preset: it has its own tickbox next to the preset drop-down, the same setting as this row. One choice for both players.",
    "The banner at the bottom of the screen while the game looks for an opponent (for example 'Quick Match - Searching for opponent...' in warm-up). The game calls it MatchInfo (found in a real list, but not yet tested on the banner itself: if it hides something else or nothing, tell me). Not part of any preset: it has its own tickbox next to the preset drop-down, the same setting as this row. One choice for both players.",
    "The screen that comes up for about 10 seconds when an opponent is found, before the online match starts. The game calls it MatchDialog (found in a real list, not tested yet). Not part of any preset: it has its own tickbox next to the preset drop-down, the same setting as this row. One choice for both players."};
static const char* const kHudTgtName[6] = {"As in the game", "Hide for both players", "Hide the left player (P1)", "Hide the right player (P2)", "Hide mine", "Hide my opponent's"};
static const char* const kHudBuiltinName[5] = {"Show all (as in the game)", "Hide ranked info", "Streamer-safe", "Minimal HUD", "Hide everything"};
static const char* const kHudBuiltinTip[5] = {
    "Nothing is hidden. The same as the game.",
    "Hides the rank, promotion notice, Tekken Prowess, win streak, title plate and ghost icon of both players.",
    "Hides everything that shows how good a player is or where they play: rank, notice, prowess, title plate, ghost icon, platform mark and online name.",
    "Hides the extras (rank, prowess, wins, title plate, ghost, platform) but keeps names and character pictures.",
    "Hides every part in this list, except the three extra ones (button hints, matchmaking banner, opponent found screen): those have their own tickboxes."};

static void HudBuiltinFill(int p, int* t) {
    for (int i = 0; i < kHudN; ++i) t[i] = 0;
    const auto set = [&](std::initializer_list<int> l) { for (int i : l) t[i] = 1; };
    if (p == 1) set({0, 1, 2, 3, 4, 5});
    else if (p == 2) set({0, 1, 2, 4, 5, 6, 7});
    else if (p == 3) set({0, 1, 2, 3, 4, 5, 6});
    else if (p == 4) set({0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20});
}
static int HudPresetCount() { return 5 + static_cast<int>(Ex.hud.user.size()); }
static int HudPresetId(int slot) { return slot < 5 ? slot : 10 + (slot - 5); }   // slot 0.. -> preset number
static void HudApplyPreset(int id) {
    HudCfg& h = Ex.hud; int keep[kHudN - kHudExtraFrom]; for (int i = kHudExtraFrom; i < kHudN; ++i) keep[i - kHudExtraFrom] = h.tgt[i];   // the extra parts are not part of any preset
    if (id >= 0 && id < 5) HudBuiltinFill(id, h.tgt);
    else if (id >= 10 && id - 10 < static_cast<int>(h.user.size())) for (int i = 0; i < kHudExtraFrom; ++i) h.tgt[i] = h.user[id - 10].tgt[i];
    else return;
    for (int i = kHudExtraFrom; i < kHudN; ++i) h.tgt[i] = keep[i - kHudExtraFrom];
    h.preset = id;
}
static const char* HudPresetName(int id) {
    if (id >= 0 && id < 5) return kHudBuiltinName[id];
    if (id >= 10 && id - 10 < static_cast<int>(Ex.hud.user.size())) return Ex.hud.user[id - 10].name.c_str();
    return "Custom (your own mix)";
}
static bool HudSidedPart(int i) { return i < 10 || i == 11 || i == 13 || i == 15 || i == 16 || i == 17; }   // false: one part for both players (the choice is only shown / hidden)
static bool HudAllDefault() { for (int i = 0; i < kHudN; ++i) if (Ex.hud.tgt[i]) return false; return true; }

static t8e::HudElements* HudEngine() {
    t8e::Mods* m = t8e::GetMods();
    return (m && m->graphics) ? &m->graphics->Hud() : nullptr;
}
static int HudMaskOf(int target, int side) {   // what the engine needs: bit 0 left, bit 1 right
    switch (target) {
    case 1: return 3; case 2: return 1; case 3: return 2;
    case 4: return side >= 0 ? (1 << side) : 0;          // my side is not known yet: nothing is hidden by mistake
    case 5: return side >= 0 ? (1 << (1 - side)) : 0;
    default: return 0; }
}
static bool HudStreamerPart(int i) { return i == 0 || i == 1 || i == 2 || i == 4 || i == 6 || i == 7; }

static const std::string& HudNow() { static const std::string s = AddressLists::GameBuildText(); return s; }   // read once

// The lists of what is on the screen (button 'Write what is visible right now', or its key): numbered, each with the game state, all in t8hud.log
static int hudListNo = 0; static bool hudDumpAsked = false; static int hudDumpMode = 0; static std::string hudDumpMsg, hudDumpCtx; static unsigned hudDumpGen = ~0u;
static void HudDumpStart(int mode) {
    t8e::HudElements* he = HudEngine(); if (!he || he->FindBusy()) return;
    HudCfg& h = Ex.hud; if (!h.log) { h.log = true; SaveAllSettings(); }
    hudDumpAsked = true; hudDumpMode = mode; hudDumpMsg.clear(); hudDumpGen = he->FindGen();
    hudDumpCtx = mhOpen ? "online match" : (mhOffAct ? "offline fight or warm-up" : "no fight counted (menu, loading or warm-up)");
    he->Find(mode == 1 ? "**" : "*");
    gfx::LogLine(logHud, mode == 1 ? "visible list requested (game state: %s)" : "name list requested (game state: %s)", hudDumpCtx.c_str());
}
static void HudDumpTick() {   // every frame, cheap: when the scan is finished, write the numbered list
    if (!hudDumpAsked) return; t8e::HudElements* he = HudEngine(); if (!he || he->FindBusy() || hudDumpGen == he->FindGen()) return;
    hudDumpAsked = false; hudDumpGen = he->FindGen();
    const std::vector<std::string> all = he->FindResults(); const int no = hudDumpMode == 1 ? ++hudListNo : 0;
    if (hudDumpMode == 1) gfx::LogLine(logHud, "VISIBLE LIST #%d: %zu parts | game state: %s | overlay %s", no, all.size(), hudDumpCtx.c_str(), isOpen ? "open" : "closed");
    else gfx::LogLine(logHud, "NAME LIST: %zu names | game state: %s", all.size(), hudDumpCtx.c_str());
    for (const std::string& s : all) gfx::LogLine(logHud, "  %s", s.c_str());
    if (hudDumpMode == 1) gfx::LogLine(logHud, "END OF VISIBLE LIST #%d", no);
    hudDumpMsg = std::to_string(all.size()) + (hudDumpMode == 1 ? " visible parts written as list #" + std::to_string(no) : " names written") + " into t8hud.log (in the diagnostics zip).";
    if (!isOpen) Notify(hudDumpMode == 1 ? "HUD LIST WRITTEN" : "HUD NAMES WRITTEN", hudDumpMsg.c_str(), 3);
}

// ---- OTHER PARTS tab: the list of exact design names, helpers (clean text, add, export / import, folder)
static std::string HudClean(std::string t, size_t mx = 80) {
    for (char& c : t) if (c == ';' || c == '|' || c == '\n' || c == '\r' || c == '\t') c = ' ';
    while (!t.empty() && t.front() == ' ') t.erase(t.begin());
    while (!t.empty() && t.back() == ' ') t.pop_back();
    if (t.size() > mx) { t.resize(mx); while (!t.empty() && (static_cast<unsigned char>(t.back()) & 0xC0) == 0x80) t.pop_back(); if (!t.empty() && (static_cast<unsigned char>(t.back()) & 0x80)) t.pop_back(); }
    return t;
}
static std::string HudCleanLive(std::string t, size_t mx = 80) {   // while typing: only the characters that would break the saved list are replaced (spaces stay, so a note can have several words)
    for (char& c : t) if (c == ';' || c == '|' || c == '\n' || c == '\r' || c == '\t') c = ' ';
    if (t.size() > mx) { t.resize(mx); while (!t.empty() && (static_cast<unsigned char>(t.back()) & 0xC0) == 0x80) t.pop_back(); if (!t.empty() && (static_cast<unsigned char>(t.back()) & 0x80)) t.pop_back(); }
    return t;
}
static int HudOtherAdd(const std::string& nameIn, const std::string& noteIn, bool on) {   // 0 added, 1 empty name, 2 already in the list, 3 list is full
    HudCfg& h = Ex.hud; const std::string name = HudClean(nameIn), note = HudClean(noteIn);
    if (name.empty()) return 1;
    for (const HudOther& o : h.other) if (o.name == name) return 2;
    if (static_cast<int>(h.other.size()) >= kHudCust) return 3;
    HudOther o; o.name = name; o.note = note; o.on = on; h.other.push_back(o); SaveAllSettings(); return 0;
}
static std::filesystem::path HudOtherDir() { const HudCfg& h = Ex.hud; return h.otherDir.empty() ? SettingsDir() : std::filesystem::path(WidenUtf8(h.otherDir)); }
static std::filesystem::path HudOtherFile() { return HudOtherDir() / L"t8_hud_other_parts.txt"; }
static bool HudOtherExport() {
    std::error_code ec; std::filesystem::create_directories(HudOtherDir(), ec);
    std::ofstream f(HudOtherFile(), std::ios::binary | std::ios::trunc); if (!f) return false;
    f << "T8 HUD other parts v1\r\n# one part per line: 1 (hidden) or 0, a tab, the exact design name, a tab, a note\r\n";
    for (const HudOther& o : Ex.hud.other) f << (o.on ? "1" : "0") << '\t' << o.name << '\t' << o.note << "\r\n";
    return static_cast<bool>(f);
}
static bool HudOtherImport(int& added, int& skipped) {   // merges: names that are already in the list are left as they are
    added = skipped = 0; std::ifstream f(HudOtherFile(), std::ios::binary); if (!f) return false;
    std::string line; bool first = true;
    while (std::getline(f, line)) {
        while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) line.pop_back();
        if (first) { first = false; if (line.rfind("T8 HUD other parts", 0) == 0) continue; }
        if (line.empty() || line[0] == '#') continue;
        const size_t a = line.find('\t'); if (a == std::string::npos) { ++skipped; continue; }
        const size_t c = line.find('\t', a + 1); const bool on = line.substr(0, a) == "1";
        const std::string name = line.substr(a + 1, c == std::string::npos ? std::string::npos : c - a - 1), note = c == std::string::npos ? std::string() : line.substr(c + 1);
        if (HudOtherAdd(name, note, on) == 0) ++added; else ++skipped;
    }
    return true;
}
static std::atomic<bool> hudDirBusy{false}, hudDirHave{false}; static std::mutex hudDirMx; static std::string hudDirResult;
static void HudDirBrowse() {   // its own thread: a window that waits for the user must never stop the game
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    wchar_t nm[MAX_PATH]{}; BROWSEINFOW bi{}; bi.lpszTitle = L"Folder for the exported list of other HUD parts"; bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE; bi.pszDisplayName = nm;
    std::string out;
    if (PIDLIST_ABSOLUTE pidl = SHBrowseForFolderW(&bi)) { wchar_t path[MAX_PATH]{}; if (SHGetPathFromIDListW(pidl, path)) out = Utf8(std::wstring(path)); CoTaskMemFree(pidl); }
    { std::lock_guard<std::mutex> lk(hudDirMx); hudDirResult = out; } hudDirHave = true; CoUninitialize(); hudDirBusy = false;
}
static void HudDirTick() {   // every frame, cheap: takes the folder the user picked
    if (!hudDirHave.load()) return; hudDirHave = false; std::string r; { std::lock_guard<std::mutex> lk(hudDirMx); r = hudDirResult; }
    if (!r.empty()) { Ex.hud.otherDir = r.substr(0, 260); SaveAllSettings(); gfx::LogLine(logHud, "other parts: the folder of the exported list was changed"); }
}
static bool hudGoOther = false; static std::string hudOtherMsg;

// Called every frame (cheap): hands the choices to the engine, but only when something changed.
static void HudPush() {
    HudDumpTick(); HudDirTick();
    HudCfg& h = Ex.hud; static int lastMask[kHudN]; static bool lastMaster = false, lastCust[kHudCust] = {}, first = true; static std::string lastName[kHudCust]; static int lastSide = -2, lastLevel = -1;
    t8e::HudElements* he = HudEngine(); if (!he) return;
    const int side = SideFor(kSideHud);   // my side: Auto follows the real side (-1 until it is known); or the one chosen in the Sides drop-down
    if (first || h.on != lastMaster) { he->SetMaster(h.on); gfx::LogLine(logHud, "master %s", h.on ? "ON" : "OFF"); lastMaster = h.on; }
    if (first || h.level != lastLevel) { he->SetLevel(h.level == 1 ? 25 : h.level == 2 ? 50 : 0); lastLevel = h.level; if (!first) gfx::LogLine(logHud, "how much stays visible: %s", h.level == 1 ? "a quarter" : h.level == 2 ? "half" : "nothing (fully hidden)"); }
    for (int i = 0; i < kHudN; ++i) {
        int t = h.tgt[i]; if (t == 0 && Ex.streamer && h.streamerHides && HudStreamerPart(i)) t = 1;
        const int m = h.on ? HudMaskOf(t, side) : 0;
        if (first || m != lastMask[i]) { he->SetMask(i, m); lastMask[i] = m; if (!first) gfx::LogLine(logHud, "%s: %s (mask %d, my side %d)", kHudLabel[i], kHudTgtName[t], m, side); }
    }
    for (int i = 0; i < kHudCust; ++i) {   // the Other parts tab -> the engine slots (empty slots are cleared)
        const bool used = i < static_cast<int>(h.other.size()); const std::string& nm = used ? h.other[i].name : std::string(); const bool on = used && h.other[i].on;
        if (first || on != lastCust[i] || nm != lastName[i]) { he->SetCustom(i, nm, on); lastCust[i] = on; lastName[i] = nm; if (!first && (used || !nm.empty())) gfx::LogLine(logHud, "other part %d '%s': %s", i + 1, nm.c_str(), on ? "hidden" : "shown"); }
    }
    if (side != lastSide) { if (!first) gfx::LogLine(logHud, "my side of the screen: %d (0 left, 1 right, -1 unknown)", side); lastSide = side; }
    first = false;
    // after a game update the names are checked once by themselves (only when something is switched on)
    static bool autoChecked = false;
    if (h.on && !autoChecked && !HudAllDefault() && h.checkedBuild != HudNow()) { autoChecked = true; he->RequestCheck(); gfx::LogLine(logHud, "game build changed (%s -> %s): checking the names", h.checkedBuild.c_str(), HudNow().c_str()); }
    static bool wasBusy = false; const bool busy = he->CheckBusy();
    if (wasBusy && !busy) { h.checkedBuild = HudNow(); SaveAllSettings(); int missing = 0; for (int e = 0; e < kHudN; ++e) if (!he->Seen(e, 0) && !he->Seen(e, 1)) ++missing; gfx::LogLine(logHud, "name check done: %d of %d parts seen right now", kHudN - missing, kHudN); }
    wasBusy = busy;
}

static void HudKeyPoll(const std::function<bool(int)>& edge) {
    HudCfg& h = Ex.hud;
    if (edge(h.keyMaster)) { h.on = !h.on; SaveAllSettings(); Notify(h.on ? "HUD ELEMENTS: ON" : "HUD ELEMENTS: OFF", "Same switch as in the HUD ELEMENTS chapter.", 2); }
    if (edge(h.keyDump)) { if (HudEngine() && !HudEngine()->FindBusy()) { HudDumpStart(1); if (!isOpen) Notify("HUD LIST", "Writing the list of what is visible (about 3 seconds)...", 2); } }
    if (edge(h.keyCycle)) {
        int slot = 0; for (int s = 0; s < HudPresetCount(); ++s) if (HudPresetId(s) == h.preset) slot = s + 1;   // Custom -> first preset
        slot = slot % HudPresetCount(); HudApplyPreset(HudPresetId(slot)); SaveAllSettings();
        Notify("HUD PRESET", HudPresetName(h.preset), 2);
    }
}

static std::string HudDiagText() {
    const HudCfg& h = Ex.hud; t8e::HudElements* he = HudEngine();
    std::string s = std::string("HUD elements: ") + (h.on ? "ON" : "off") + ", preset=" + HudPresetName(h.preset) + ", level=" + std::to_string(h.level) + ", mySide=" + std::to_string(SideFor(kSideHud)) + ", streamerHides=" + (h.streamerHides ? "yes" : "no") + ", checkedBuild=" + (h.checkedBuild.empty() ? "never" : h.checkedBuild) + ", thisBuild=" + HudNow();
    for (int i = 0; i < kHudN; ++i) if (h.tgt[i]) s += std::string(" | ") + kHudLabel[i] + "=" + std::to_string(h.tgt[i]) + (he ? " (found " + std::to_string(he->Found(i)) + ", hidden " + std::to_string(he->HiddenNow(i)) + ")" : "");
    { int on = 0; std::string names; for (const HudOther& o : h.other) if (o.on) { ++on; if (names.size() < 300) names += (names.empty() ? "" : ", ") + o.name; } s += " | other parts: " + std::to_string(h.other.size()) + " entries, " + std::to_string(on) + " ticked" + (names.empty() ? "" : " (" + names + ")"); }
    s += " | visible lists written this session=" + std::to_string(hudListNo) + ", key to write one=" + (h.keyDump ? "set" : "none");
    if (he) s += " | tracked=" + std::to_string(he->TrackedCount()) + " passes=" + std::to_string(he->ScanPasses()) + " lastPassMs=" + std::to_string(he->LastPassMs());
    return s;
}

// The "Other parts to hide" tab: exact design names, each with its own tickbox, note, test and delete; save / export / import / folder / defaults
static int hudAsk = 0, hudOtherSeen = 0;   // 0 nothing asked, 1 delete all, 2 reset to default (asked inline; every change of tab, chapter or overlay cancels it)
static void DrawHudOtherTab(t8e::HudElements* he) {
    HudCfg& h = Ex.hud; const float fs = ImGui::GetFontSize(); const int fr = ImGui::GetFrameCount();
    if (fr - hudOtherSeen > 2) hudAsk = 0;   // the tab was not on the screen: the question is gone
    hudOtherSeen = fr;
    if (hudAsk && ImGui::IsKeyPressed(ImGuiKey_Escape, false)) hudAsk = 0;
    ImGui::TextWrapped("For HUD parts that are not in the 'What to hide' list, or that the game renamed in an update. Each entry is the exact design name of one part. Tick it to hide it (needs the chapter switch at the top). Find names with 'Find in the game' under 'What was found in the game'; 'Use' there adds a name here.");
    // add
    static char nm[96] = "", nt[96] = "";
    ImGui::SetNextItemWidth(fs * 18); ImGui::InputTextWithHint("##hoadd", "exact design name", nm, sizeof(nm));
    Tip("The exact name of the game's HUD part, as the search shows it. Capital letters count.");
    ImGui::SameLine(0, 6); ImGui::SetNextItemWidth(fs * 11); ImGui::InputTextWithHint("##hoaddn", "note (optional)", nt, sizeof(nt));
    Tip("A note for yourself, for example what the part is. It is only shown here.");
    ImGui::SameLine(0, 6);
    if (ImGui::Button("Add##hoaddb")) { const int r = HudOtherAdd(nm, nt, true); if (r == 0) { hudOtherMsg = std::string("Added '") + HudClean(nm) + "' (ticked)."; gfx::LogLine(logHud, "other part added: '%s'", HudClean(nm).c_str()); nm[0] = 0; nt[0] = 0; } else hudOtherMsg = r == 1 ? "Type a name first." : r == 2 ? "That name is already in the list." : "The list is full (60 entries). Delete one first."; }
    Tip("Adds the name to the list below, already ticked (hidden).");
    if (!hudOtherMsg.empty()) { ImGui::SameLine(0, 8); ImGui::TextColored(ImVec4(0.4f, 0.9f, 0.5f, 1), "%s", hudOtherMsg.c_str()); }
    ImGui::TextDisabled("%d of %d entries, %d ticked.", static_cast<int>(h.other.size()), kHudCust, static_cast<int>(std::count_if(h.other.begin(), h.other.end(), [](const HudOther& o) { return o.on; })));
    // the list
    int del = -1;
    if (ImGui::BeginChild("##holist", ImVec2(0, (std::min)(fs * 1.9f * (std::max)(static_cast<int>(h.other.size()), 2) + fs * 0.6f, fs * 22)), true)) {
        if (h.other.empty()) ImGui::TextDisabled("Nothing here yet. Add a name above, or press 'Use' on a search result.");
        for (int i = 0; i < static_cast<int>(h.other.size()); ++i) {
            HudOther& o = h.other[i]; ImGui::PushID(3000 + i);
            if (ImGui::Checkbox("##on", &o.on)) { SaveAllSettings(); }
            Tip("Hide this part (needs the chapter switch at the top). Untick to show it again.");
            ImGui::SameLine(); char b[96]; snprintf(b, sizeof b, "%s", o.name.c_str()); ImGui::SetNextItemWidth(fs * 18);
            if (ImGui::InputText("##nm", b, sizeof b)) { const std::string c = HudCleanLive(b); if (!c.empty()) { o.name = c; SaveAllSettings(); } }
            Tip("The exact design name. You can edit it; an empty name is not accepted (use Delete).");
            ImGui::SameLine(0, 4); char n2[96]; snprintf(n2, sizeof n2, "%s", o.note.c_str()); ImGui::SetNextItemWidth(fs * 11);
            if (ImGui::InputTextWithHint("##nt", "note", n2, sizeof n2)) { o.note = HudCleanLive(n2); SaveAllSettings(); }
            Tip("Your own note for this entry.");
            ImGui::SameLine(0, 4); if (ImGui::SmallButton("Test")) { he->TestHide(o.name); gfx::LogLine(logHud, "test: hiding '%s' for 6 seconds", o.name.c_str()); }
            Tip("Hides this part for about 6 seconds so you can see what it is. It works even when the chapter switch is off, and the part comes back by itself.");
            ImGui::SameLine(0, 4); if (ImGui::SmallButton("Delete")) del = i;
            Tip("Removes this entry from the list (the part is shown again).");
            ImGui::SameLine(0, 8); { const int f = he->CustomFound(i); if (f) ImGui::TextDisabled("found now: %d", f); else if (o.on) ImGui::TextDisabled("found now: 0"); }
            ImGui::PopID();
        }
    }
    ImGui::EndChild();
    if (del >= 0) { gfx::LogLine(logHud, "other part deleted: '%s'", h.other[del].name.c_str()); h.other.erase(h.other.begin() + del); SaveAllSettings(); }
    // list buttons
    if (ImGui::SmallButton("Untick all##houn")) { for (HudOther& o : h.other) o.on = false; SaveAllSettings(); }
    Tip("Shows every part in the list again. The entries stay.");
    ImGui::SameLine(0, 6);
    if (hudAsk == 0) {
        if (ImGui::SmallButton("Delete all##hodel")) hudAsk = 1;
        Tip("Removes every entry from the list. It asks first.");
        ImGui::SameLine(0, 6); if (ImGui::SmallButton("Reset to default##hoRst")) hudAsk = 2;
        Tip("Default = an empty list and the settings folder for exports. It asks first.");
    } else {
        ImGui::TextColored(ImVec4(1, 0.82f, 0.25f, 1), hudAsk == 1 ? "Delete every entry?" : "Empty the list and use the default folder?"); ImGui::SameLine(0, 6);
        const bool yes = ImGui::SmallButton("Yes##hoyes"); const bool hy = ImGui::IsItemHovered(); ImGui::SameLine(0, 4);
        const bool no = ImGui::SmallButton("No##hono"); const bool hn = ImGui::IsItemHovered();
        Tip("Yes does it. No, Esc, a click elsewhere, or changing tab or chapter cancels.");
        if (yes) { gfx::LogLine(logHud, hudAsk == 1 ? "other parts: all %d entries deleted" : "other parts: reset to default (%d entries removed)", static_cast<int>(h.other.size())); h.other.clear(); if (hudAsk == 2) h.otherDir.clear(); hudAsk = 0; hudOtherMsg.clear(); SaveAllSettings(); }
        else if (no || (ImGui::IsMouseClicked(0) && !hy && !hn)) hudAsk = 0;
    }
    // save / export / import / folder
    ImGui::TextDisabled("Your list is saved by itself (also in Master Save). You can also keep it as a file:");
    static std::string fileMsg;
    if (ImGui::SmallButton("Export the list##hoexp")) { fileMsg = HudOtherExport() ? "Saved " + std::to_string(h.other.size()) + " entries to t8_hud_other_parts.txt." : "Could not write the file."; gfx::LogLine(logHud, "other parts: exported %d entries", static_cast<int>(h.other.size())); }
    Tip("Writes the list to the file t8_hud_other_parts.txt in the folder shown below (an older file is replaced).");
    ImGui::SameLine(0, 6); if (ImGui::SmallButton("Import the list##hoimp")) { int a = 0, sk = 0; if (HudOtherImport(a, sk)) { fileMsg = "Imported " + std::to_string(a) + " new entries" + (sk ? " (" + std::to_string(sk) + " skipped: already there or not valid)." : "."); gfx::LogLine(logHud, "other parts: imported %d entries, %d skipped", a, sk); } else fileMsg = "No file t8_hud_other_parts.txt in that folder."; }
    Tip("Reads t8_hud_other_parts.txt from the folder shown below and adds its entries. Names that are already in your list are left as they are.");
    ImGui::SameLine(0, 6); if (ImGui::SmallButton("Open folder##hoopen")) { std::error_code ec; const auto d = HudOtherDir(); std::filesystem::create_directories(d, ec); const std::wstring w = d.wstring(); ShellExecuteW(nullptr, L"open", w.c_str(), nullptr, nullptr, SW_SHOWNORMAL); }
    Tip("Opens the folder of the exported list in Windows.");
    ImGui::SameLine(0, 6); ImGui::BeginDisabled(hudDirBusy.load()); if (ImGui::SmallButton("Change folder##hochg")) { if (!hudDirBusy.exchange(true)) std::thread(HudDirBrowse).detach(); } ImGui::EndDisabled();
    Tip("Choose another folder for the exported list. The mod does not move the file for you: press 'Export the list' again there.");
    if (!h.otherDir.empty()) { ImGui::SameLine(0, 4); if (ImGui::SmallButton("R##hodir")) { h.otherDir.clear(); SaveAllSettings(); } Tip("Reset: the settings folder."); }
    { const auto d = HudOtherDir(); ImGui::TextDisabled("Folder: %s", h.otherDir.empty() ? "the settings folder (default)" : Utf8(d.filename().wstring()).c_str()); }
    if (!fileMsg.empty()) ImGui::TextColored(ImVec4(0.4f, 0.9f, 0.5f, 1), "%s", fileMsg.c_str());
}

static void DrawHudPage() {
    HudCfg& h = Ex.hud; t8e::HudElements* he = HudEngine(); const float fs = ImGui::GetFontSize();
    ImGui::TextWrapped("Hide single parts of the game's HUD, for one player or both: ranks, Tekken Prowess, win streaks, title plates, names and more. Nothing is deleted: the parts are only made see-through and shown again at once when you switch them off.");
    if (!he) { ImGui::TextColored(ImVec4(1, 0.75f, 0.3f, 1), "The game engine part is not ready yet (it starts with the game's first screen)."); return; }
    if (ImGui::Checkbox("HUD elements ON (switch for this whole chapter)##hudon", &h.on)) SaveAllSettings();
    Tip("Default OFF. While it is off, nothing in the game is touched. Your choices below are kept.");
    ImGui::SameLine(); if (ImGui::SmallButton("R##hudonr") && h.on) { h.on = false; SaveAllSettings(); } Tip("Reset: switch the chapter off.");
    HotkeyRow("Key: HUD elements on / off", 370, &h.keyMaster, "Unassigned by default. Switches the chapter on and off. You can use Ctrl, Alt or Shift together with a key.");
    if (const t8e::Mods* m = t8e::GetMods(); m && m->graphics && m->graphics->HideHud())
        ImGui::TextColored(ImVec4(1, 0.75f, 0.3f, 1), "'Hide the fight HUD' in FPS & ENGINE is on: it hides the whole HUD, so the choices below are not visible. Switch it off to use them.");

    // presets
    ImGui::SeparatorText("PRESETS");
    { ImGui::SetNextItemWidth(fs * 14);
      if (ImGui::BeginCombo("##hudpreset", HudPresetName(h.preset))) {
          if (ImGui::Selectable("Custom (your own mix)", h.preset == -1)) { h.preset = -1; SaveAllSettings(); }
          for (int s = 0; s < HudPresetCount(); ++s) { ImGui::PushID(s); if (ImGui::Selectable(HudPresetName(HudPresetId(s)), HudPresetId(s) == h.preset)) { HudApplyPreset(HudPresetId(s)); SaveAllSettings(); } if (s < 5 && ImGui::IsItemHovered()) TipShow("%s", kHudBuiltinTip[s]); ImGui::PopID(); }
          ImGui::EndCombo(); }
      Tip("Default: Custom with nothing hidden. Picking a preset fills the list below. Change any row and it becomes Custom again.");
      ImGui::SameLine(); if (ImGui::SmallButton("R##hudpr")) { HudApplyPreset(0); for (int i = kHudExtraFrom; i < kHudN; ++i) h.tgt[i] = 0; h.preset = -1; SaveAllSettings(); } Tip("Reset: every part back to 'As in the game' (the three extra tickboxes too).");
      // the three extra parts: not in any preset; the same setting as their rows in the list below. They sit to the right of the drop-down; when the window is narrow they wrap to the next line
      static const char* const kShort[kHudN - kHudExtraFrom] = {"Hide button hints", "Hide matchmaking banner", "Hide opponent found screen"};
      for (int i = kHudExtraFrom; i < kHudN; ++i) {
          if (ImGui::GetContentRegionAvail().x > fs * 22) ImGui::SameLine(0, 14); else ImGui::AlignTextToFramePadding();
          ImGui::PushID(2000 + i); bool on = h.tgt[i] != 0;
          if (ImGui::Checkbox(kShort[i - kHudExtraFrom], &on)) { h.tgt[i] = on ? 1 : 0; SaveAllSettings(); }
          Tip(kHudTip[i]); if (h.tgt[i] && !h.on) { ImGui::SameLine(0, 4); ImGui::TextDisabled("(chapter is off)"); }
          if (h.tgt[i]) { ImGui::SameLine(0, 4); if (ImGui::SmallButton("R")) { h.tgt[i] = 0; SaveAllSettings(); } Tip("Reset: show it as in the game."); }
          ImGui::PopID();
      } }
    { static char nameBuf[32] = ""; ImGui::SetNextItemWidth(fs * 10); ImGui::InputTextWithHint("##hudpname", "name of your preset", nameBuf, sizeof(nameBuf));
      Tip("Type a name, then press 'Save as preset' to keep the list below as your own preset (up to 6).");
      ImGui::SameLine(); ImGui::BeginDisabled(nameBuf[0] == 0 || static_cast<int>(h.user.size()) >= kHudUserMax);
      if (ImGui::SmallButton("Save as preset##hudsave")) { HudUserPreset u; u.name = nameBuf; for (char& c : u.name) if (c == ';' || c == ',') c = ' '; for (int i = 0; i < kHudN; ++i) u.tgt[i] = h.tgt[i]; h.user.push_back(u); h.preset = 10 + static_cast<int>(h.user.size()) - 1; nameBuf[0] = 0; SaveAllSettings(); }
      ImGui::EndDisabled(); Tip("Saves the current list under that name.");
      ImGui::SameLine(); ImGui::BeginDisabled(h.preset < 10);
      if (ImGui::SmallButton("Delete this preset##hudpdel") && h.preset >= 10) { h.user.erase(h.user.begin() + (h.preset - 10)); h.preset = -1; SaveAllSettings(); }
      ImGui::EndDisabled(); Tip("Deletes the preset that is picked above (only your own presets can be deleted)."); }
    HotkeyRow("Key: write the list of what is visible", 372, &h.keyDump, "Unassigned by default. Writes the list of everything the game shows right now into the HUD log (the same as the button 'Write what is visible right now', under 'What was found in the game'), without opening the overlay. It takes about 3 seconds and a short message tells you when it is done. Each press is a new numbered list. You can use Ctrl, Alt or Shift together with a key.");
    HotkeyRow("Key: next preset", 371, &h.keyCycle, "Unassigned by default. Each press picks the next preset (Custom, then the built-in ones, then your own). Works any time, also with the overlay closed.");
    if (ImGui::Checkbox("Streamer mode also hides ranks, names and platform marks##hudstr", &h.streamerHides)) SaveAllSettings();
    Tip("Default OFF. While Streamer mode is on, the rank, notice, prowess, title plate, platform mark and online name are hidden for both players (parts you set to 'As in the game'). Needs the chapter switch above.");

    // my side + how strongly to hide
    ImGui::SeparatorText("OPTIONS");
    ImGui::AlignTextToFramePadding(); ImGui::TextUnformatted("My side for the HUD"); ImGui::SameLine(fs * 14); SideKindCombo(kSideHud, fs * 9, 5);
    ImGui::SameLine(0, 10); { const int rs = VoiceChat::localScreenSide.load(); ImGui::TextDisabled("seen now: %s", rs == 0 ? "left (P1)" : rs == 1 ? "right (P2)" : "not known yet"); }
    Tip("Only matters for 'Hide mine' and 'Hide my opponent's'. Auto follows the side you really stand on (known once a fight or warm-up starts; until then those two hide nothing). Pick Player 1 or Player 2 to decide it yourself. The same setting as 'HUD elements' in the Sides drop-down in the header.");
    ImGui::AlignTextToFramePadding(); ImGui::TextUnformatted("How much is hidden"); ImGui::SameLine(fs * 14); ImGui::SetNextItemWidth(fs * 13);
    { static const char* const lv[3] = {"Fully hidden (default)", "Mostly hidden (25% shows)", "Half hidden (50% shows)"};
      if (ImGui::BeginCombo("##hudlevel", lv[h.level])) { for (int i = 0; i < 3; ++i) if (ImGui::Selectable(lv[i], h.level == i)) { h.level = i; SaveAllSettings(); } ImGui::EndCombo(); }
      Tip("Default: fully hidden. The faded choices keep a hidden part faintly visible, for example to check it is the right one."); if (h.level) { ImGui::SameLine(0, 4); if (ImGui::SmallButton("R##hudlr")) { h.level = 0; SaveAllSettings(); } Tip("Reset: fully hidden."); } }

    // the list: two tabs
    if (ImGui::BeginTabBar("##hudhidetabs")) {
        if (ImGui::BeginTabItem("What to hide##hudth")) {
        ImGui::TextDisabled("'Mine' and 'my opponent's' follow 'My side for the HUD' above. If that is not known yet, nothing is hidden for them. The last three rows are not in any preset; they are the same as the three tickboxes next to the preset drop-down.");
        for (int i = 0; i < kHudN; ++i) {
            ImGui::PushID(i);
            ImGui::AlignTextToFramePadding(); ImGui::Text("%s", kHudLabel[i]); Tip(kHudTip[i]);
            const bool extra = i >= kHudExtraFrom;   // not part of any preset: changing it keeps the preset name
            ImGui::SameLine(fs * 25); ImGui::SetNextItemWidth(fs * 16);
            const int maxT = HudSidedPart(i) ? 5 : 1;
            if (ImGui::BeginCombo("##t", kHudTgtName[h.tgt[i]])) {
                for (int t = 0; t <= maxT; ++t) if (ImGui::Selectable(kHudTgtName[t], h.tgt[i] == t)) { h.tgt[i] = t; if (!extra) h.preset = -1; SaveAllSettings(); }
                ImGui::EndCombo(); }
            Tip("Default: As in the game (shown). Choose who the part is hidden for.");
            if (h.tgt[i]) { ImGui::SameLine(0, 4); if (ImGui::SmallButton("R##r")) { h.tgt[i] = 0; if (!extra) h.preset = -1; SaveAllSettings(); } Tip("Reset: show it as in the game."); }
            if (h.on && h.tgt[i]) { ImGui::SameLine(0, 8); const int hd = he->HiddenNow(i); if (hd) ImGui::TextColored(ImVec4(0.4f, 0.9f, 0.5f, 1), "hidden now"); else ImGui::TextDisabled("waiting (not on screen)"); }
            ImGui::PopID();
        }

            ImGui::EndTabItem();
        }
        { const bool go = hudGoOther; hudGoOther = false;
          if (ImGui::BeginTabItem("Other parts to hide##hudto", nullptr, go ? ImGuiTabItemFlags_SetSelected : 0)) { DrawHudOtherTab(he); ImGui::EndTabItem(); } }
        ImGui::EndTabBar();
    }

    // game check + found list
    ImGui::SeparatorText("GAME CHECK");
    const std::string now = HudNow(); const bool same = h.checkedBuild == now;
    if (same) ImGui::TextDisabled("The names were checked against this game version.");
    else ImGui::TextColored(ImVec4(1, 0.75f, 0.3f, 1), h.checkedBuild.empty() ? "The names were never checked on this PC. Press 'Check the names now' while a fight or a menu with the HUD is on screen." : "The game was updated since the names were last checked. Press 'Check the names now'.");
    ImGui::BeginDisabled(he->CheckBusy());
    if (ImGui::Button(he->CheckBusy() ? "Checking...##hudchk" : "Check the names now##hudchk")) he->RequestCheck();
    ImGui::EndDisabled();
    Tip("Looks through the game's HUD parts once (a moment, spread over a few frames, no stutter) and marks which of the names in this chapter exist in the game right now. It also happens by itself once after a game update when something is switched on. A part that is not on screen right now (for example ranks outside a ranked fight) shows as 'not seen' - that is normal. If it stays missing in the right place after an update, find the new name with the search below.");
    if (he->CheckBusy()) ImGui::SameLine(), ImGui::TextDisabled("looking...");

    ImGui::SetNextItemOpen(h.foundOpen, ImGuiCond_Always);
    const bool open = ImGui::CollapsingHeader("WHAT WAS FOUND IN THE GAME##hudfound"); h.foundOpen = open;
    Tip("Closed by default. Click to see which HUD parts the mod found in the game right now.");
    if (open) {
            if (ImGui::BeginTable("##hudfoundt", 3, ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp)) {
                ImGui::TableSetupColumn("Part"); ImGui::TableSetupColumn("Left"); ImGui::TableSetupColumn("Right");
                ImGui::TableHeadersRow();
                for (int i = 0; i < kHudN; ++i) {
                    ImGui::TableNextRow(); ImGui::TableNextColumn(); ImGui::TextUnformatted(kHudLabel[i]);
                    for (int s = 0; s < 2; ++s) { ImGui::TableNextColumn();
                        if (!HudSidedPart(i) && s == 1) { ImGui::TextDisabled("-"); continue; }
                        if (he->Seen(i, s)) ImGui::TextColored(ImVec4(0.4f, 0.9f, 0.5f, 1), "found"); else ImGui::TextDisabled("not seen now"); }
                }
                ImGui::EndTable();
            }
            ImGui::TextDisabled("Found = the part exists in the game's screen right now. Not seen = not on screen now, or renamed by a game update.");
        ImGui::TextDisabled("Missed something? Search for it (e.g. RNK, Name, Icon):");
        static char q[48] = ""; ImGui::SetNextItemWidth(fs * 12); ImGui::InputTextWithHint("##hudq", "part of a name", q, sizeof(q));
        ImGui::SameLine(); ImGui::BeginDisabled(q[0] == 0 || he->FindBusy());
        if (ImGui::Button(he->FindBusy() ? "Searching...##hudfind" : "Find in the game##hudfind")) { he->Find(q); gfx::LogLine(logHud, "search '%s'", q); }
        ImGui::EndDisabled(); Tip("Lists the game's HUD parts whose name contains the text (up to 80). Press 'Use' beside one to add it to the 'Other parts to hide' tab (ticked). It is also written to the log if the HUD log is on.");
        static std::vector<std::string> res; static unsigned resGen = ~0u; if (resGen != he->FindGen()) { res = he->FindResults(); resGen = he->FindGen(); if (res.size() > 80) { res.clear(); } }   // (the long name list of the dump button goes to the log, not to this box)
        if (!res.empty()) {
            ImGui::BeginChild("##hudres", ImVec2(0, fs * 9), true);
            for (size_t k = 0; k < res.size(); ++k) {
                ImGui::PushID(static_cast<int>(k)); const std::string nm = res[k].substr(0, res[k].find("  ("));
                if (ImGui::SmallButton("Use")) { const int r = HudOtherAdd(nm, "", true); hudOtherMsg = r == 0 ? "Added '" + nm + "' to 'Other parts to hide' (ticked)." : r == 2 ? "'" + nm + "' is already in 'Other parts to hide'." : r == 3 ? "The list under 'Other parts to hide' is full (60). Delete one first." : "Nothing to add."; if (r == 0) gfx::LogLine(logHud, "other part added from the search: '%s'", nm.c_str()); }
                Tip("Hide this part: adds the name to the 'Other parts to hide' tab and ticks it.");
                ImGui::SameLine(0, 4); if (ImGui::SmallButton("Test")) { he->TestHide(nm); gfx::LogLine(logHud, "test: hiding '%s' for 6 seconds", nm.c_str()); }
                Tip("Hides this part for about 6 seconds, so you can see what it is. It works even when the chapter switch is off, and the part comes back by itself.");
                ImGui::SameLine(0, 6); ImGui::TextUnformatted(res[k].c_str()); ImGui::PopID();
            }
            ImGui::EndChild();
        } else if (!he->FindBusy() && q[0]) ImGui::TextDisabled("Nothing listed yet. Press the button; the result stays here.");
        if (!hudOtherMsg.empty()) { ImGui::TextColored(ImVec4(0.4f, 0.9f, 0.5f, 1), "%s", hudOtherMsg.c_str()); ImGui::SameLine(0, 8); if (ImGui::SmallButton("Show the tab##hogo")) hudGoOther = true; Tip("Jumps to the 'Other parts to hide' tab (above, next to 'What to hide')."); }
        // the name list: every HUD part name the game has on screen right now, written into the HUD log (to send to the author)
        ImGui::Spacing();
        ImGui::BeginDisabled(he->FindBusy());
        if (ImGui::Button(hudDumpAsked && he->FindBusy() ? "Writing the names...##hudname" : "Write all HUD part names into the log##hudname")) HudDumpStart(0);
        ImGui::EndDisabled();
        Tip("Lists the name of every HUD part the game has on screen right now (one line each) in the HUD log. Press it in the screen you care about (a fight, the lobby, the menu). It switches the HUD log on if it was off. It takes about a second, spread over a few frames. The log file is in the diagnostics zip.");
        ImGui::SameLine();
        { const std::string vl = hudDumpAsked && hudDumpMode == 1 && he->FindBusy() ? std::string("Writing what is visible...##hudvis") : "Write what is visible right now (with owners)" + (hudListNo ? " (" + std::to_string(hudListNo) + " written)" : std::string()) + "##hudvis";
          if (ImGui::Button(vl.c_str())) HudDumpStart(1); }
        Tip("For finding parts that stay on the screen after you hide them: hide everything you can, then press this. Every part that is still really showing is written into the HUD log with the parts it sits in (outer > inner), so I can see the real name. Parts under a hidden part are left out. It runs a little slower than the name list (about 1 to 3 seconds, a few parts per frame so the game does not stutter). Press it in a fight. The log file is in the diagnostics zip. Every press writes a new numbered list (#1, #2, ...) with the game state, so you can write one for each screen. It also names a few top widgets that are shown but not in the viewport (lines starting with ~). The same can be done with a key (see the key row above).");
        if (!hudDumpMsg.empty()) ImGui::TextColored(ImVec4(0.4f, 0.9f, 0.5f, 1), "%s", hudDumpMsg.c_str());
    }

    LwHeader("HUD ELEMENTS LOG");
    const bool logOpen = ImGui::CollapsingHeader("HUD ELEMENTS LOG"); LwBarDot("HUD ELEMENTS LOG");
    Tip("The log file of this chapter: t8hud.log in the mod's settings folder. OFF by default; nothing is written while it is off.");
    if (logOpen) {
        if (ImGui::Checkbox("Save a HUD elements log (t8hud.log)##hudlog", &h.log)) SaveAllSettings(); LwHere(21, h.log);
        Tip("Default OFF. One line for every change: the switch, a part hidden or shown, my side of the screen, searches and the name check. No player names, no paths.");
        ImGui::TextDisabled("Log file: %s", Utf8((SettingsDir() / L"t8hud.log").wstring()).c_str());
        ImGui::TextDisabled("The other logs and the zip when the game closes are in UPDATES & DIAGNOSTICS.");
    }
}
