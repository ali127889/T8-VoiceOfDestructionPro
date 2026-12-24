#pragma once
// GAME CHECK tab (UPDATES & DIAGNOSTICS): one list of what the mod found in the game and what it did not, a Scan button and an Update button.
// Nothing here runs by itself except one cheap compare at start (the game's build stamp against the one saved by the last scan -> a pop-up).
// The scan only READS (switches and state that already sit in memory, the engine's own address report, the HUD name check). It never changes the game.
// Included inside namespace menu (no includes here).

struct GcRow { std::string name, where, detail; int page = -1; int status = 3; };   // status: 0 found, 1 not found / problem, 2 needs a fight or another screen, 3 information
static std::vector<GcRow> gcRows;
static bool gcWaitHud = false, gcHaveScan = false, gcUpdateRun = false; static int gcHudRow = -1; static uint64_t gcScanAt = 0, gcHudStart = 0;
static std::string gcMsg, gcPrevBuild; static std::vector<std::string> gcUpdateLines;

static void GcGo(int page, const char* tab) {   // the same walk as the log list's "Go there": open the page (and the tab)
    lwGoId = 97; lwGoSection = page; lwGoTabs[0] = tab; lwGoTabs[1] = lwGoTabs[2] = nullptr; lwGoHeader = nullptr; lwGoUntil = GetTickCount64() + 3000;
}
static void GcAdd(const char* name, const char* where, int page, int status, const std::string& detail) { GcRow r; r.name = name; r.where = where; r.page = page; r.status = status; r.detail = detail; gcRows.push_back(std::move(r)); }
static std::string GcWhen(long long t) { if (t <= 0) return "never"; std::time_t tt = static_cast<std::time_t>(t); std::tm tmv{};
#ifdef _WIN32
    localtime_s(&tmv, &tt);
#else
    localtime_r(&tt, &tmv);
#endif
    char b[40]; std::strftime(b, sizeof b, "%d %b %Y %H:%M", &tmv); return b; }

static std::string GcDiagText() { int c[4] = {0, 0, 0, 0}; for (const GcRow& r : gcRows) ++c[std::clamp(r.status, 0, 3)]; return std::string("Game check: last scan ") + GcWhen(Ex.gcAt) + " at game build '" + Ex.gcBuild + "', game build now '" + AddressLists::GameBuildText() + "'" + (gcHaveScan ? " | this session: found " + std::to_string(c[0]) + ", not found " + std::to_string(c[1]) + ", needs a fight " + std::to_string(c[2]) : " | no scan in this session"); }
static void GcHudRowFill() {   // the HUD name check is done: one row for the whole table, with the parts not seen on this screen
    t8e::HudElements* he = HudEngine(); if (gcHudRow < 0 || gcHudRow >= static_cast<int>(gcRows.size())) return; GcRow& r = gcRows[gcHudRow];
    if (!he) { r.status = 2; r.detail = "The engine part is not loaded in this package or not ready yet."; return; }
    int seen = 0; std::string missing; for (int e = 0; e < kHudN; ++e) { if (he->Seen(e, 0) || he->Seen(e, 1)) ++seen; else { if (!missing.empty()) missing += ", "; missing += kHudLabel[e]; } }
    r.status = seen == 0 ? 1 : (seen == kHudN ? 0 : 2);
    r.detail = std::to_string(seen) + " of " + std::to_string(kHudN) + " HUD parts were found on the screen that is showing now.";
    if (seen == 0) r.detail += " None found: the game's names may have changed, or you are in a menu. Open a fight and scan again; if it stays at 0, press 'Write what is visible right now' in HUD ELEMENTS and send the diagnostics zip.";
    else if (!missing.empty()) r.detail += " Not on this screen (some only exist in a fight, the lobby or after a match): " + missing + ".";
    Ex.hud.checkedBuild = AddressLists::GameBuildText();
}
static void GcBuildRows() {
    gcRows.clear(); gcHudRow = -1; const std::string now = AddressLists::GameBuildText();
    // 1. the game build
    { const bool changed = !gcPrevBuild.empty() && gcPrevBuild != now;
      GcAdd("Game build", "UPDATES & DIAGNOSTICS > Game check", 5, changed ? 1 : 0,
            "Now: " + now + "\nLast scan: " + (gcPrevBuild.empty() ? std::string("none before") : gcPrevBuild) + " (" + GcWhen(Ex.gcAt) + ")" + (changed ? "\nThe game was updated since the last scan. Rows below show what still works. Press 'Update what can be updated'." : "")); }
    // 2. the engine layer
    { t8e::Mods* m = t8e::GetMods(); const bool failed = t8e::Failed();
      GcAdd("Engine layer (finds the game's functions)", "FPS & ENGINE > top of the page", 11, failed ? 1 : (m ? 0 : (globals::voiceOnly ? 3 : 2)),
            t8e::StatusLine() + (failed ? "\nThe mod did not recognise this game build. Everything that needs the engine is off. This needs a new mod build: send the diagnostics zip." : (m ? "" : (globals::voiceOnly ? "\nThis package has no engine part (voice only)." : "\nNot ready yet: start a fight or wait a moment, then scan again.")))); }
    // 3. every address the engine looks for (the engine's own report)
    { const auto rep = t8e::AddressReport(); int ok = 0, bad = 0; std::string miss; for (const auto& p : rep) { if (p.second) ++ok; else { ++bad; if (!miss.empty()) miss += ", "; miss += p.first; } }
      GcAdd("Game addresses found by the engine", "FPS & ENGINE > top of the page", 11, rep.empty() ? 2 : (bad ? 1 : 0),
            rep.empty() ? std::string("No report yet (the engine has not finished starting).") : std::to_string(ok) + " of " + std::to_string(ok + bad) + " found." + (bad ? "\nNot found: " + miss + ".\nThe features that need them are off. After a game update this needs a new mod build: send the diagnostics zip." : "")); }
    // 4. the engine parts, each with its chapter
    { t8e::Mods* m = t8e::GetMods();
      struct P { const char* n; const char* w; int page; bool ok; };
      if (m) { const P ps[] = {
          {"Upscaler (DLSS / FSR)", "FPS & ENGINE > Upscaler", 11, m->upscaling != nullptr && m->fsr != nullptr}, {"Graphics look and HUD hiding", "GRAPHICS / HUD ELEMENTS", 6, m->graphics != nullptr},
          {"FPS unlocker and interpolation", "FPS & ENGINE > FPS", 11, m->fps != nullptr && m->interpolation != nullptr}, {"Field of view", "FPS & ENGINE > Camera", 11, m->fov != nullptr},
          {"Show flags and performance tweaks", "FPS & ENGINE", 11, m->flags != nullptr && m->performance != nullptr}, {"Network lag and matchmaking fix", "FPS & ENGINE > Network", 11, m->networkLag != nullptr && m->matchmaking != nullptr},
          {"Console", "CONSOLE", 0, m->console != nullptr}, {"Gameplay and game thread hooks", "TRAINING / MATCHES & HISTORY", 1, m->gameplay != nullptr && m->gameThread != nullptr},
          {"Stage look", "STAGE EDITOR", 12, m->stageLook != nullptr}, {"Single effects", "HIT EFFECTS > Single effects", 13, m->effects != nullptr} };
        for (const P& p : ps) GcAdd(p.n, p.w, p.page, p.ok ? 0 : 1, p.ok ? "Loaded." : "Not loaded. Its chapter will not work. Check the row 'Game addresses' above; if that is fine, send the diagnostics zip."); }
      else GcAdd("Engine parts (upscaler, FPS, graphics, gameplay ...)", "FPS & ENGINE", 11, globals::voiceOnly ? 3 : 2, globals::voiceOnly ? "This package has no engine part." : "The engine is not ready yet."); }
    // 5. the address list of the readers
    { const int k = AddressLists::startupKind; GcAdd("Address list of the frame data and match readers", "UPDATES & DIAGNOSTICS > Diagnostics > address lists", 5, (k == 3 || k == 4) ? 1 : (k == 0 ? 3 : 0),
            AddressLists::startupNote.empty() ? std::string("No note from the start.") : AddressLists::startupNote + ((k == 3 || k == 4) ? "\nNo list fits this game build. Restart the game (a list is picked at start); if it still says this, the lists need an update: send the diagnostics zip." : "\n(Lists are switched at game start: after a game update, restart the game once.)")); }
    // 6. what only a fight can show
    GcAdd("Fight reader (damage, rounds, characters)", "MATCHES & HISTORY > Results research log", 8, resbus::valid.load() ? 0 : 2, resbus::valid.load() ? "Both fighters are being read right now." : "Not reading: it only works inside a fight. Start a fight and scan again.");
    GcAdd("My side of the screen", "Sides drop-down in the overlay header", 1, (VoiceChat::localPlayerSlot.load() >= 0 || VoiceChat::localScreenSide.load() >= 0) ? 0 : 2, (VoiceChat::localPlayerSlot.load() >= 0 || VoiceChat::localScreenSide.load() >= 0) ? "Known: slot " + std::to_string(VoiceChat::localPlayerSlot.load()) + ", screen side " + std::to_string(VoiceChat::localScreenSide.load()) + " (0 left / 1 right)." : "Not known yet: it is found in a fight. Start a fight and scan again.");
    // 7. the mod's own update
    { const int st = updateState.load(); GcAdd("Mod version", "UPDATES & DIAGNOSTICS > Updates", 5, st == 3 ? 1 : (st == 2 ? 0 : 3), st == 3 ? "A newer mod version is available. See the Updates tab." : (st == 2 ? "You have the latest version." : (st == 1 ? "Checking..." : "Not checked yet or not available. 'Update what can be updated' runs the check."))); }
    // 8. the HUD names (a real look through the game's widgets; finished a moment later)
    gcHudRow = static_cast<int>(gcRows.size()); GcAdd("HUD part names (HUD ELEMENTS chapter)", "HUD ELEMENTS > GAME CHECK", 14, 3, "Checking the game's widgets...");
    if (t8e::HudElements* he = HudEngine()) { he->RequestCheck(); gcWaitHud = true; gcHudStart = GetTickCount64(); } else GcHudRowFill();
}
static void GcWriteReport() {   // t8_build_check_report.txt in the settings folder: it is picked up by the diagnostics zip by itself
    std::ofstream f(SettingsDir() / "t8_build_check_report.txt", std::ios::trunc); if (!f) return;
    f << "Game check report | mod build " << kBuildTag << " | game build " << AddressLists::GameBuildText() << " | " << GcWhen(static_cast<long long>(std::time(nullptr))) << "\n";
    static const char* const st[4] = {"FOUND", "NOT FOUND", "NEEDS A FIGHT / OTHER SCREEN", "INFO"};
    for (const GcRow& r : gcRows) f << "\n[" << st[std::clamp(r.status, 0, 3)] << "] " << r.name << "  (" << r.where << ")\n  " << r.detail << "\n";
}
static void GcScan() {
    gcPrevBuild = Ex.gcBuild; gcUpdateRun = false; gcUpdateLines.clear(); GcBuildRows(); gcHaveScan = true; gcScanAt = GetTickCount64();
    Ex.gcBuild = AddressLists::GameBuildText(); Ex.gcAt = static_cast<long long>(std::time(nullptr)); SaveAllSettings(); gcMsg = "Scan started.";
    if (!gcWaitHud) GcWriteReport();
}
static void GcUpdate() {   // scan + the repairs the mod can really do. Byte patterns and addresses for a new game build cannot be made here: that row stays red.
    GcScan(); gcUpdateRun = true; gcUpdateLines.clear();
    gcUpdateLines.push_back("Game build stored: " + AddressLists::GameBuildText() + " (the 'game was updated' notice is gone).");
    gcUpdateLines.push_back("HUD part names looked for again by name (result in the HUD row).");
    StartUpdateCheck(); gcUpdateLines.push_back("Mod update check started (result in the 'Mod version' row and on the Updates tab).");
    const int k = AddressLists::startupKind;
    gcUpdateLines.push_back((k == 3 || k == 4) ? "Address list: none fits this game build. The list is picked when the game starts: restart the game once. If it still does not fit, it needs a new mod build." : "Address list: nothing to change.");
    if (t8e::Failed()) gcUpdateLines.push_back("Engine: this game build was not recognised. That needs a new mod build; the report file is in the diagnostics zip.");
    gcUpdateLines.push_back("A report of every row was written (t8_build_check_report.txt, included in the diagnostics zip).");
}
// every frame (cheap): finishes the HUD row when the name check is done, and the one start-up notice
static void GcTick() {
    if (gcWaitHud) { t8e::HudElements* he = HudEngine(); if (!he || !he->CheckBusy() || GetTickCount64() - gcHudStart > 20000) { gcWaitHud = false; GcHudRowFill(); GcWriteReport(); SaveAllSettings(); gcMsg = "Scan done."; } }
    static bool noticed = false;
    if (!noticed && ImGui::GetTime() > 12.0) { noticed = true; if (!Ex.gcBuild.empty() && Ex.gcBuild != AddressLists::GameBuildText()) { Notify("GAME WAS UPDATED", "The game build is not the one of the last Game check. Open UPDATES & DIAGNOSTICS > Game check and press Scan.", 9.0); gcPrevBuild = Ex.gcBuild; } }
}
static void DrawGameCheckPage() {
    ImGui::TextWrapped("What the mod found in the game and what it did not, for every chapter. Nothing runs by itself: press Scan after a game update, or when something stops working. Scan only reads; it changes nothing.");
    const std::string now = AddressLists::GameBuildText();
    if (!Ex.gcBuild.empty() && Ex.gcBuild != now) ImGui::TextColored(ImVec4(1.0f, 0.75f, 0.3f, 1), "The game was updated since the last scan (%s -> %s). Press Scan.", Ex.gcBuild.c_str(), now.c_str());
    else ImGui::TextDisabled("Game build: %s   |   last scan: %s", now.c_str(), GcWhen(Ex.gcAt).c_str());
    const bool busy = gcWaitHud;
    ImGui::BeginDisabled(busy); if (ImGui::Button("Scan##gcscan")) GcScan(); ImGui::EndDisabled();
    Tip("Looks at everything the mod needs from the game and lists it below: green found, red not found, amber needs a fight or another screen. It reads only; it changes nothing. The HUD names are looked up in the game's widgets (about a second, a few per frame, no stutter).");
    ImGui::SameLine(); ImGui::BeginDisabled(busy); if (ImGui::Button("Update what can be updated##gcupd")) GcUpdate(); ImGui::EndDisabled();
    Tip("Scans, then does what the mod can really do by itself: looks for the HUD names again, stores the new game build, starts the mod update check and tells you if a restart is needed for the address list. What it cannot make (byte patterns and addresses for a new game build) stays red with the words 'needs a new mod build'. It also writes t8_build_check_report.txt into the diagnostics zip.");
    ImGui::SameLine(); if (ImGui::SmallButton("Copy the red rows##gccopy")) { std::string t; for (const GcRow& r : gcRows) if (r.status == 1) t += r.name + ": " + r.detail + "\n"; ImGui::SetClipboardText(t.empty() ? "Nothing is red." : t.c_str()); }
    Tip("Copies the rows that are not found as plain text, to paste into a message.");
    if (busy) ImGui::TextDisabled("Scanning...");
    else if (!gcMsg.empty()) ImGui::TextDisabled("%s", gcMsg.c_str());
    for (const std::string& l : gcUpdateLines) ImGui::BulletText("%s", l.c_str());
    if (!gcHaveScan) { ImGui::Spacing(); ImGui::TextDisabled("No scan yet in this session. Press Scan."); return; }
    ImGui::Spacing();
    int c[4] = {0, 0, 0, 0}; for (const GcRow& r : gcRows) ++c[std::clamp(r.status, 0, 3)];
    ImGui::Text("Found: %d   Not found: %d   Needs a fight / other screen: %d", c[0], c[1], c[2]);
    static const ImVec4 col[4] = { ImVec4(0.4f, 0.9f, 0.5f, 1), ImVec4(1.0f, 0.4f, 0.4f, 1), ImVec4(1.0f, 0.8f, 0.3f, 1), ImVec4(0.7f, 0.7f, 0.7f, 1) };
    static const char* const lab[4] = {"FOUND", "NOT FOUND", "NEEDS A FIGHT", "INFO"};
    if (ImGui::BeginTable("##gctable", 4, ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_SizingStretchProp)) {
        ImGui::TableSetupColumn("State", ImGuiTableColumnFlags_WidthFixed, ImGui::GetFontSize() * 8.5f); ImGui::TableSetupColumn("What", ImGuiTableColumnFlags_WidthStretch, 1.0f);
        ImGui::TableSetupColumn("Details and what to do", ImGuiTableColumnFlags_WidthStretch, 2.4f); ImGui::TableSetupColumn("Go", ImGuiTableColumnFlags_WidthFixed, ImGui::GetFontSize() * 3.0f);
        for (size_t i = 0; i < gcRows.size(); ++i) {
            const GcRow& r = gcRows[i]; const int s = std::clamp(r.status, 0, 3); ImGui::TableNextRow(); ImGui::PushID(static_cast<int>(i));
            ImGui::TableNextColumn(); ImGui::TextColored(col[s], "%s", lab[s]);
            ImGui::TableNextColumn(); ImGui::TextWrapped("%s", r.name.c_str()); ImGui::TextDisabled("%s", r.where.c_str());
            ImGui::TableNextColumn(); ImGui::TextWrapped("%s", r.detail.c_str());
            ImGui::TableNextColumn(); if (r.page >= 0 && ImGui::SmallButton("Go")) GcGo(r.page, r.page == 5 ? "Diagnostics" : nullptr);
            if (r.page >= 0) { Tip((std::string("Opens: ") + r.where).c_str()); }
            ImGui::PopID();
        }
        ImGui::EndTable();
    }
}
