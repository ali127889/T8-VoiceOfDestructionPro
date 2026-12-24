#pragma once
// ---------------------------------------------------------------- "needs attention after a game update": one list for every chapter
// Collects what is wrong after a Tekken 8 update (moveset engine addresses, built movesets, game offsets, saved watch rows, engine functions that were not found),
// gives each a ! on its chapter button, a calm banner at the top of the chapter, the exact place to go, and what to press. A warning goes away by itself when the
// thing is fixed, can be hidden for one game build, and comes back after the next game update. Nothing here reads the game; it only reads states other parts already keep.
// Included after LogWatchUI.h (it uses the "Go there" walk of the log list for tab jumps).

struct UpdIssue { int section; std::string key, what, where, fix, tab; std::vector<std::string> list; bool tryBox = false, findBtn = false, watchBtn = false, mvsBtn = false; };   // list: one line per thing that is wrong (shown under "Show")
static std::vector<UpdIssue> updIssues;
static uint64_t updAt = 0;
static bool updOpen[16] = {};

static std::string UpdStamp() { return offStampNow.empty() ? std::string("?") : offStampNow; }
static std::string VfxGameStamp() { return UpdStamp(); }   // for the VISUAL EFFECTS tab (saved moves are tied to the game build)
static int VfxMovesNeedCheck(std::vector<std::string>* names);   // VfxUI.h
static void UpdRefresh() {
    const uint64_t now = GetTickCount64();
    if (updAt && now - updAt < 1000) return;   // once a second is plenty
    updAt = now ? now : 1;
    updIssues.clear();
    const std::string st = UpdStamp();
    // MOVESETS: the engine's own addresses, and the movesets that were built from the game's files
    if (MvsExeOk() && (mvsMadeState == 2 || mvsMadeState == 3) && mvsBuildState.load() == 3 && !UpdIgnored("mvseng:" + st)) {
        UpdIssue u; u.section = 7; u.key = "mvseng:" + st; u.tab = "Setup & help";
        u.mvsBtn = true; u.what = "The moveset engine's addresses are out of date for this game version.";
        u.where = "MOVESETS > Setup & help";
        u.fix = "Press 'Update for this game version' (takes a few seconds). If it says some addresses were not found, press 'Get the latest game data (online)'.";
        u.list.push_back(std::to_string(mvsBuildChanges.load()) + " address(es) changed, " + std::to_string(mvsBuildFailed.load()) + " not found.");
        updIssues.push_back(u);
    }
    if (Ex.mvs.warnOld && mvsMadeState == 3 && !UpdIgnored("mvsbuilt:" + st)) {
        UpdIssue u; u.section = 7; u.key = "mvsbuilt:" + st; u.tab = "Get movesets";
        u.what = "Your built movesets were made for an older game version.";
        u.where = "MOVESETS > Get movesets";
        u.fix = "Press 'Rebuild everything'. (If the line above says the engine's addresses are out of date, update those first.) Updating the addresses does not rebuild the movesets by itself.";
        u.list.push_back(std::to_string(mvsMadeCount) + " moveset file(s) built on " + (mvsMadeDate.empty() ? std::string("an earlier date") : mvsMadeDate) + " are for the old game files.");
        updIssues.push_back(u);
    }
    // RESEARCH LAB: offsets that no longer match, and saved watch rows from an older game build
    if (offProblem && !UpdIgnored("off:" + st)) {
        UpdIssue u; u.section = 10; u.key = "off:" + st; u.tab = "Known addresses";
        std::string names;
        for (const auto& it : offItems) if (it.state == 2) { u.list.push_back(it.name + ": " + it.why); names += (names.empty() ? "" : ", ") + it.name; }
        u.what = "Some game offsets do not match this game any more: " + names + ".";
        u.where = "RESEARCH LAB > Known addresses (tick 'Allow the lab to read the game's memory' first). Each line shows what was tested and why it failed.";
        u.fix = "Features that read the game (frame data, results, side detection, camera) may show nothing or wrong numbers until the offsets are updated. The mod can not repair these by itself: they need new values (a newer memory_address.ini, or a hunt in the Research Lab). Voice chat is not affected. Press 'Hide for this game version' if you do not use those features.";
        updIssues.push_back(u);
    }
    if (LabOlderCount() > 0 && !UpdIgnored("watch:" + st)) {
        UpdIssue u; u.section = 10; u.key = "watch:" + st; u.tab = "Watch list";
        u.what = std::to_string(LabOlderCount()) + " saved watch-list row(s) were found on an older game version.";
        u.where = "RESEARCH LAB > Watch list";
        u.watchBtn = true;
        u.fix = "Press \"Update the rows\" here (or in RESEARCH LAB > Watch list). The rows that can be moved by themselves are moved to this game version; any that cannot stay amber for you to check or delete. Nothing is written to the game from those rows until they are confirmed.";
        for (const auto& w : labWatch) if (LabRowOlder(w)) u.list.push_back(w.name);
        updIssues.push_back(u);
    }
    // VOICE / CAMERA / MATCHES / TOURNAMENT: the address file (memory_address.ini) was made for another game build
    if (!offStampNow.empty() && VoiceChat::iniStamp.load()) {
        char fb[40]; std::snprintf(fb, sizeof fb, "ts%08X-sz%08X", VoiceChat::iniStamp.load(), VoiceChat::iniImageSize.load());
        const int ls = VoiceChat::loungeStatusNow.load(); const bool readerBad = ls == static_cast<int>(VoiceChat::LoungeReadStatus::UnsupportedBuild) || ls == static_cast<int>(VoiceChat::LoungeReadStatus::UnsupportedLayout) || ls == static_cast<int>(VoiceChat::LoungeReadStatus::InvalidData);
        if (offStampNow != fb && (readerBad || offProblem) && !UpdIgnored("addr:" + st)) {
            { static ULONGLONG badSince = 0; static bool marked = false; const ULONGLONG now = GetTickCount64(); if (!badSince) badSince = now;
              if (!marked && now - badSince > 25000) { marked = true; AddressLists::MarkActiveFailed(AddressLists::ActivePath()); } }   // this list does not work with this build: the next game start goes on to the next list
            UpdIssue u; u.key = "addr:" + st; u.tab = ""; u.tryBox = true;
            u.what = "The game was updated, and the address file this mod reads the game with was made for an older build.";
            u.where = "T8FrameOfDestruction\\config\\memory_address.ini (made for " + std::string(fb) + "; your game is " + offStampNow + ")";
            u.fix = std::string("Voice chat, the camera, matches and tournament tools read the game through that file. The mod carries several address lists inside itself: at game start it uses the one made for your game, and if none is, it tries them one after the other (this list is now marked as not working, so the next start goes on to the next one; or press \"Try the next list\" below and restart). The mod is trying the old addresses carefully (read-only; every structure is checked, so wrong addresses are never used). ")
                + (VoiceChat::tryOldAddresses.load() ? "That try is ON. " : "That try is OFF: tick the box below. ")
                + "If the lines below still say 'unsupported' or 'does not match', the addresses moved in this patch: a new memory_address.ini for this game build is needed (from the mod author's next release, or made with the Research Lab). Until then voice, camera, matches and tournament can not work; everything else does.";
            u.list.push_back(std::string("Voice / game-mode reader: ") + VoiceChat::LoungeStatusName(static_cast<VoiceChat::LoungeReadStatus>((std::max)(ls, 0))) + (ls < 0 ? " (not read yet)" : "") + (VoiceChat::oldAddressesInUse.load() ? ", running on the old addresses" : ""));
            for (const auto& it : offItems) if (it.state == 2) u.list.push_back("Fight data: " + it.name + ": " + it.why);
            for (int sec : {2, 8, 9}) { u.section = sec; updIssues.push_back(u); }
        }
    }
    // VOICE: the online player list (online voice, the profile in the main menu) could not be read
    {
        static const ULONGLONG t0 = GetTickCount64();
        if (VoiceChat::identityStatusNow.load() == static_cast<int>(VoiceChat::IdentityReadStatus::UnsupportedBuild) && GetTickCount64() - t0 > 40000 && !UpdIgnored("idl:" + st)) {
            UpdIssue u; u.section = 2; u.key = "idl:" + st; u.tab = ""; u.findBtn = true;
            u.what = "The online player list could not be read, so voice in online matches and the profile in the main menu do not work yet.";
            u.where = "VOICE CHAT (this line); RESEARCH LAB > Known addresses > 'Online player identities'";
            u.fix = "The address of that list moved in the game update. The mod looks for it by itself in the menus (about 45 seconds after the game started, up to 6 tries) and remembers what it finds; the button below starts the search now. It only reads and waits during a match.";
            const int fs = VoiceChat::identityFindState.load();
            u.list.push_back(std::string("Search: ") + (fs == 1 ? "running, " + std::to_string(VoiceChat::identityFindPct.load()) + "%" : fs == 2 ? "found and saved" : fs == 3 ? "last try found nothing" : "not started yet"));
            updIssues.push_back(u);
        }
    }
    // HIT EFFECTS > VISUAL EFFECTS: saved moves that were made for an older game build
    {
        std::vector<std::string> nm; const int n = VfxMovesNeedCheck(&nm);
        if (n > 0 && !UpdIgnored("vfxmoves:" + st)) {
            UpdIssue u; u.section = 13; u.key = "vfxmoves:" + st; u.tab = "VISUAL EFFECTS";
            u.what = std::to_string(n) + " saved visual-effects move(s) were made for an older game version.";
            u.where = "HIT EFFECTS > VISUAL EFFECTS > the amber bar at the top (MOVES THAT NEED CHECKING)";
            u.fix = "An update can rename or change effects. Switch visual effects ON, play the move once: when every effect of the move shows up again the warning goes away by itself. Or open the amber bar and press 'It is fine', 'Ignore for this game version', 'Switch it off' or 'Delete' on each move.";
            for (const auto& x : nm) u.list.push_back(x);
            updIssues.push_back(u);
        }
    }
    // GRAPHICS: game functions the engine part could not find
    if (t8e::GetMods() && !t8e::Failed()) {
        std::string names; int n = 0; std::vector<std::string> list;
        for (const auto& a : t8e::AddressReport()) if (!a.second) { ++n; names += (names.empty() ? "" : ", ") + a.first; list.push_back(a.first + ": not found in this game version"); }
        const std::string key = "eng:" + st + ":" + names;
        if (n > 0 && !UpdIgnored(key)) {
            UpdIssue u; u.section = 11; u.key = key; u.tab = "";
            u.what = std::to_string(n) + " game function(s) were not found by the engine part: " + names + ".";
            u.where = "FPS & ENGINE (the switches that need them say NOT FOUND)";
            u.fix = "Those switches can not work on this game version: leave them off. Nothing else is affected. A newer mod version (or a pattern update) is needed for them.";
            u.list = list; updIssues.push_back(u);
        }
    }
}
static void UcAutoTick(uint64_t now);
static void UpdFrame() { VoiceChat::tryOldAddresses.store(Ex.tryOld, std::memory_order_relaxed); VoiceChat::autoFindIdentity.store(Ex.idAuto, std::memory_order_relaxed); VoiceChat::liveOnlineMatch.store(VoiceChat::onlineMatchOpen.load(), std::memory_order_relaxed); UcAutoTick(GetTickCount64()); }   // liveOnlineMatch: set by the match recorder, does not depend on the voice pair   // every frame, also with the menu closed
static int UpdCount(int section) {   // section 5 (UPDATES & DIAGNOSTICS) shows the total, every problem once
    UpdRefresh(); int n = 0;
    if (section == 5) { std::set<std::string> keys; for (const auto& u : updIssues) keys.insert(u.key); return static_cast<int>(keys.size()); }
    for (const auto& u : updIssues) if (u.section == section) ++n; return n;
}
static std::string UpdIssuesText() {   // for diagnostics.txt
    UpdRefresh(); if (updIssues.empty()) return "Game update warnings: none";
    std::string t = "Game update warnings: " + std::to_string(updIssues.size());
    for (const auto& u : updIssues) t += "\r\n  - " + u.where.substr(0, u.where.find(" (")) + ": " + u.what;
    return t;
}
static void UpdGo(const UpdIssue& u) {   // opens the chapter and the tab with the thing to press
    lwGoId = 98; lwGoUntil = GetTickCount64() + 4000; lwGoSection = u.section; lwGoHeader = nullptr;
    static std::string goTab; goTab = u.tab; lwGoTabs[0] = goTab.c_str(); lwGoTabs[1] = nullptr; lwGoTabs[2] = nullptr;
}
static void DrawUpdIssues(int section) {   // the list of what is wrong in one chapter (section 5: everything, each problem once): where it is, what to press, and the buttons that fix it
    const ImVec4 amber(1.0f, 0.75f, 0.3f, 1.0f); std::set<std::string> seen;
    ImGui::Indent();
    for (size_t i = 0; i < updIssues.size(); ++i) {
        const UpdIssue u = updIssues[i]; if (u.section != section && section != 5) continue;   // a copy: the list can be rebuilt while a button is pressed
        if (section == 5 && !seen.insert(u.key).second) continue;
        ImGui::PushID(static_cast<int>(i));
        ImGui::PushTextWrapPos(ImGui::GetFontSize() * 44.0f);
        ImGui::TextColored(amber, "%s", u.what.c_str());
        ImGui::TextDisabled("Where: %s", u.where.c_str());
        ImGui::TextUnformatted(("What to do: " + u.fix).c_str());
        for (const auto& l : u.list) ImGui::BulletText("%s", l.c_str());
        ImGui::PopTextWrapPos();
        if (u.tryBox) { AlDrawBar("updal", false); }
        if (u.findBtn) AlDrawFind();
        if (u.watchBtn) { if (ImGui::SmallButton("Update the rows")) { int l = 0; LabUpdateOlderRows(&l); } Tip("Moves the saved watch-list rows to this game version where that is safe. Rows it cannot work out stay amber.");  ImGui::SameLine(); LabDrawDeleteOlder("updbanner"); }
        if (u.mvsBtn) { ImGui::BeginDisabled(MvsBusy() || !MvsExeOk()); if (ImGui::SmallButton("Update the moveset engine's addresses now")) MvsUpdateBuildJob(); ImGui::EndDisabled(); Tip("Lets the moveset engine find its addresses again in this game version (a few seconds). The same as 'Update for this game version' in MOVESETS > Setup & help. It does not rebuild your movesets."); }
        if (u.tryBox) { if (ImGui::Checkbox("Try the old addresses on this game build (read-only, checked)##updtry", &Ex.tryOld)) SaveAllSettings(); Tip("ON by default. The readers use the address file even though it was made for an older game build. Every value is checked before it is used; a wrong one shows nothing instead of a wrong number."); }
        if (ImGui::SmallButton("Go there")) UpdGo(u); Tip("Opens the tab where this is. If the Research Lab says 'Tick the box', tick 'Allow the lab to read the game's memory' first."); ImGui::SameLine();
        if (ImGui::SmallButton("Hide this one for this game version")) { UpdIgnore(u.key); SaveAllSettings(); updAt = 0; }
        ImGui::PopID(); ImGui::Spacing();
    }
    ImGui::Unindent();
}
static void DrawUpdBanner(int section) {   // top of a chapter: one calm amber line; the list, places and steps open with "Show"
    const int n = UpdCount(section); if (n <= 0) return;
    const ImVec4 amber(1.0f, 0.75f, 0.3f, 1.0f);
    ImGui::TextColored(amber, "! %d thing%s need%s attention after the game update.", n, n == 1 ? "" : "s", n == 1 ? "s" : "");
    ImGui::SameLine(); if (ImGui::SmallButton(updOpen[section & 15] ? "Hide details##updshow" : "Show details##updshow")) updOpen[section & 15] = !updOpen[section & 15];
    Tip("Shows what is wrong, exactly where it is, and what to press. The ! on the chapter button goes away by itself when it is fixed.");
    ImGui::SameLine(); if (ImGui::SmallButton("Hide for this game version##updhideall")) { for (const auto& u : updIssues) if (u.section == section || section == 5) UpdIgnore(u.key); SaveAllSettings(); updAt = 0; }
    Tip("Hides these warnings and the ! for this game build only. They come back after the next game update.");
    if (!updOpen[section & 15]) return;
    DrawUpdIssues(section);
}

// ---------------------------------------------------------------- UPDATE CHECK: one closed section in UPDATES & DIAGNOSTICS > Diagnostics
// Looks at every chapter that depends on the game version, says which are fine and which need attention, and can start the fixes that are safe to start by themselves.
// It reads states the other parts already keep; "Check everything now" also asks the moveset engine to compare itself with the game (a few seconds, in the background),
// runs the Research Lab's offset check once and (only on a press) asks the update address whether a newer mod version exists.
static bool ucRowOpen[16] = {}; static std::string ucFixMsg;
static std::string UcClock() { char b[16]{}; std::time_t t = std::time(nullptr); std::tm tm{}; localtime_s(&tm, &t); std::strftime(b, sizeof b, "%H:%M:%S", &tm); return b; }
static void UcScan(bool manual) {
    updAt = 0; UpdRefresh();
    offPassed.clear(); offAllPassed = false; OffsetCheck();   // a few dozen bytes read, once (the lab's own check; it also keeps running by itself as set in the Research Lab)
    if (MvsExeOk() && !MvsBusy()) MvsCheckBuildJob(manual);   // the moveset engine compares its addresses with the game (background job)
    if (manual && updateState.load() != 1 /* a press is the permission */) StartUpdateCheck();   // the network is only used when the button is pressed
    updAt = 0; ucLast = UcClock();
}
static void UcFix() {   // everything that is safe to start by itself; nothing here rebuilds movesets or writes to the game
    std::string did; UpdRefresh();
    bool eng = false, watch = false, ident = false, addr = false;
    for (const auto& u : updIssues) { eng |= u.mvsBtn; watch |= u.watchBtn; ident |= u.findBtn; addr |= u.tryBox; }
    if (eng && MvsExeOk() && !MvsBusy()) { MvsUpdateBuildJob(); did += "moveset engine addresses (running), "; }
    if (watch) { int l = 0; LabUpdateOlderRows(&l); did += "saved watch rows, "; }
    if (ident) { VoiceChat::requestIdentityFind = true; did += "online player list search, "; }
    if (addr && !Ex.tryOld) { Ex.tryOld = true; SaveAllSettings(); did += "old addresses allowed, "; }
    { bool anyMiss = false; for (const auto& a : t8e::AddressReport()) if (!a.second) anyMiss = true; if (anyMiss && t8e::SearchState() == 0) { t8e::SearchAgain(); did += "engine functions search, "; } }
    ucFixMsg = did.empty() ? "Nothing needed fixing, or nothing here can be fixed by a button (see the amber lines for what to do yourself)." : "Started: " + did.substr(0, did.size() - 2) + ". Press 'Check everything now' in a few seconds to see the result. Built movesets are never rebuilt by this: that is a button of its own in MOVESETS > Get movesets.";
}
static void UcAutoTick(uint64_t now) {   // only when the tickbox is on: once, 25 s after the game started
    static bool done = false; static uint64_t first = 0; if (done || !Ex.ucAuto) return;
    if (!first) first = now; if (now - first < 25000) return;
    done = true; UcScan(false);
    bool anyMiss = false; for (const auto& a : t8e::AddressReport()) if (!a.second) anyMiss = true; if (anyMiss && t8e::SearchState() == 0) t8e::SearchAgain();
}
struct UcRow { const char* name; int section; const char* checks; int state; std::string text; };   // state 0 not checked yet, 1 fine, 2 needs attention
static void DrawUpdateCheckSection() {
    if (!ImGui::CollapsingHeader("UPDATE CHECK: is everything still right after a game update?##updcheck")) return;   // closed until clicked
    Tip("Looks at every chapter that depends on the game version and says which are fine and which need attention. Closed by default: nothing here runs until you press a button (the ! icons on the chapter buttons work by themselves all the time).");
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 44.0f);
    ImGui::TextDisabled("When Tekken 8 gets an update, some of the places the mod reads can move. This section checks each chapter, shows which ones are fine and which need attention, and starts the fixes that are safe to start by itself. A ! also appears on the chapter button and at the top of the chapter whenever something needs attention.");
    ImGui::PopTextWrapPos();
    UpdRefresh();
    if (ImGui::Checkbox("Also check by itself 25 seconds after the game starts##uauto", &Ex.ucAuto)) SaveAllSettings();
    Tip("OFF by default. When ticked, the check below runs once by itself 25 seconds after the game starts (a few bytes read, the moveset engine compares itself with the game in the background, and the engine functions are searched again if one is missing). It never uses the network, never writes to the game and never rebuilds movesets. The ! icons work either way.");
    if (ImGui::Button("Check everything now")) UcScan(true);
    Tip("Runs the checks again right now: the Research Lab's offset check, the moveset engine's comparison with the game (a few seconds in the background), the address list and the online player list. It also asks the update address once whether a newer mod version exists (nothing is downloaded).");
    ImGui::SameLine(); if (ImGui::Button("Fix what can be fixed")) UcFix();
    Tip("Starts the safe fixes: the moveset engine finds its addresses again, saved watch-list rows are moved to this game version, the online player list is searched for, the old addresses are allowed (read-only, checked) and the engine functions are searched again. Nothing is written to the game and nothing is rebuilt.");
    ImGui::SameLine(); if (ImGui::SmallButton("Reset##ucreset")) { Ex.ucAuto = false; ucFixMsg.clear(); SaveAllSettings(); }
    Tip("Switches 'check by itself' off again (the default).");
    ImGui::TextDisabled("Game build now: %s    Last check here: %s", offStampNow.empty() ? "not read yet" : offStampNow.c_str(), ucLast.empty() ? "not yet" : ucLast.c_str());
    if (!ucFixMsg.empty()) { ImGui::PushTextWrapPos(ImGui::GetFontSize() * 44.0f); ImGui::TextUnformatted(ucFixMsg.c_str()); ImGui::PopTextWrapPos(); }

    const bool engMods = t8e::GetMods() != nullptr; int engMissing = 0; for (const auto& a : t8e::AddressReport()) if (!a.second) ++engMissing;
    const int us = updateState.load();
    const auto cnt = [&](int sec) { return UpdCount(sec); };
    std::vector<UcRow> rows;
    rows.push_back({ "VOICE, TEXT, CAMERA", 2, "the address list fits this game; the online player list can be read (TRAINING frame data, MATCHES and TOURNAMENT use the same address list)", !VoiceChat::iniStamp.load() ? 0 : cnt(2) ? 2 : 1, !VoiceChat::iniStamp.load() ? "not read yet" : cnt(2) ? std::to_string(cnt(2)) + " thing(s) need attention" : "fine" });
    rows.push_back({ "MATCHES & HISTORY", 8, "reads the game through the same address list as VOICE", !VoiceChat::iniStamp.load() ? 0 : cnt(8) ? 2 : 1, !VoiceChat::iniStamp.load() ? "not read yet" : cnt(8) ? "needs attention (same cause as VOICE)" : "fine" });
    rows.push_back({ "TOURNAMENT TOOLS", 9, "reads the game through the same address list as VOICE", !VoiceChat::iniStamp.load() ? 0 : cnt(9) ? 2 : 1, !VoiceChat::iniStamp.load() ? "not read yet" : cnt(9) ? "needs attention (same cause as VOICE)" : "fine" });
    rows.push_back({ "MOVESET SELECTOR", 7, "the moveset engine's addresses; the built movesets were made for this game version", !MvsExeOk() ? 0 : cnt(7) ? 2 : (mvsBuildState.load() == 2 ? 1 : 0), !MvsExeOk() ? "the moveset engine is not set up (nothing to check)" : cnt(7) ? std::to_string(cnt(7)) + " thing(s) need attention" : mvsBuildState.load() == 2 ? "fine" : "not compared with the game yet: press 'Check everything now'" });
    rows.push_back({ "RESEARCH LAB", 10, "the game offsets in memory_address.ini and the saved watch-list rows", offItems.empty() ? 0 : cnt(10) ? 2 : 1, offItems.empty() ? "not checked yet (the lab's offset check has not run)" : cnt(10) ? std::to_string(cnt(10)) + " thing(s) need attention" : "fine" });
    rows.push_back({ "FPS & ENGINE", 11, "the game functions the engine part finds by their byte pattern", !engMods && t8e::Failed() ? 2 : !t8e::GetMods() ? 0 : engMissing ? 2 : 1, t8e::Failed() ? "the engine part did not start: " + t8e::StatusLine() : !t8e::GetMods() ? "waiting for the game to finish loading" : engMissing ? std::to_string(engMissing) + " function(s) not found" : "all functions found" });
    rows.push_back({ "THE MOD ITSELF", 5, "whether a newer version of this mod exists (asked only when you press 'Check everything now' or in UPDATES)", us == 3 ? 2 : us == 2 ? 1 : 0, us == 3 ? "a newer version is available: see the UPDATES tab" : us == 2 ? "up to date" : us == 1 ? "checking..." : us == 4 ? "could not check (no internet?)" : us == 5 ? "no update address is set in this build (nothing to ask)" : "not checked in this session" });
    ImGui::Spacing(); ImGui::TextUnformatted("WHAT WAS LOOKED AT");
    if (ImGui::BeginTable("uctable", 3, ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH)) {
        for (size_t i = 0; i < rows.size(); ++i) {
            const UcRow& r = rows[i]; ImGui::PushID(static_cast<int>(i)); ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0); ImGui::TextUnformatted(r.name); Tip(r.checks);
            ImGui::TableSetColumnIndex(1); const ImVec4 col = r.state == 1 ? ImVec4(0.55f, 0.95f, 0.55f, 1) : r.state == 2 ? ImVec4(1.0f, 0.75f, 0.3f, 1) : ImVec4(0.6f, 0.6f, 0.6f, 1);
            ImGui::TextColored(col, "%s%s", r.state == 2 ? "! " : "", r.text.c_str());
            ImGui::TableSetColumnIndex(2);
            if (r.state == 2 && r.section != 5) { if (ImGui::SmallButton(ucRowOpen[r.section & 15] ? "Hide##ucs" : "Show##ucs")) ucRowOpen[r.section & 15] = !ucRowOpen[r.section & 15]; Tip("Shows what is wrong, where it is and what to press."); }
            ImGui::PopID();
        }
        ImGui::EndTable();
    }
    for (const UcRow& r : rows) if (r.state == 2 && r.section != 5 && ucRowOpen[r.section & 15]) { ImGui::TextDisabled("%s", r.name); DrawUpdIssues(r.section); }
    if (engMissing > 0 || t8e::SearchState() != 0) {
        ImGui::Spacing(); ImGui::TextUnformatted("ENGINE FUNCTIONS (FPS & ENGINE)");
        ImGui::BeginDisabled(t8e::SearchState() == 1); if (ImGui::SmallButton("Search again##ucsearch")) t8e::SearchAgain(); ImGui::EndDisabled();
        Tip("Runs the engine part's search for the game's functions once more (reads only, low priority). Useful when the game was still unpacking at start. If a function was missing because a game update changed that code, a new mod version is needed: no search can invent it.");
        const int ss = t8e::SearchState();
        if (ss == 1) ImGui::TextDisabled("Searching...");
        else if (ss == 2) { const auto nf = t8e::SearchNewlyFound(); if (!nf.empty()) { std::string t; for (const auto& n : nf) t += (t.empty() ? "" : ", ") + n; ImGui::TextColored(ImVec4(0.55f, 0.95f, 0.55f, 1), "Found now: %s. Restart the game so the engine part uses them.", t.c_str()); } else ImGui::TextColored(ImVec4(1.0f, 0.75f, 0.3f, 1), "Nothing new was found; %d function(s) are still not found. They need a newer mod version.", t8e::SearchStillMissing()); }
    }
    ImGui::Separator();
}
