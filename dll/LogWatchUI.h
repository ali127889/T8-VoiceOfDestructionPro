#pragma once
// ---------------------------------------------------------------- LOG WATCHER: the list of every log, the icon in the overlay header, the pop-up list and the Diagnostics section.
// Reads switches that sit in memory (no disk work in a frame). File sizes are looked up only while the Diagnostics section is open, every two seconds.
// The original author's Frame / SETTINGS pages and CONSOLE are not part of this.
struct LwLog {
    int id; const char* name; const char* chapter; const char* path;   // path: tab > section, shown after the chapter name
    int page; const char* tabs[3]; const char* header;                    // where "Go there" walks to: left-menu page, tabs, a fold-away section to open
    int cost;                                                              // 0 light, 1 medium, 2 heavy (estimates from how often each log writes; not measured)
    bool inAll, canOn;                                                     // inAll: part of the 'turn all on' buttons; canOn: the list may switch it on
    const char* file; const char* note;
    bool (*get)(); void (*set)(bool); std::wstring (*dir)(); gfx::LogCh* ch;   // ch: the log channel (null when it has none), used by "mark this moment"
};
static const std::vector<LwLog>& LwList() {
    static const std::vector<LwLog> v = {
        {0, "Matches log", "MATCHES & HISTORY", "Log file tab", 8, {"Log file", nullptr, nullptr}, nullptr, 0, true, true, "t8matches.log", "A few lines per match: when it was seen and ended, what was read, any file problem.",
            [] { return Ex.mh.log; }, [](bool on) { Ex.mh.log = on; }, [] { return MhLogDir(); }, &logMh},
        {1, "Results research log", "MATCHES & HISTORY", "Log file tab > Results research log", 8, {"Log file", nullptr, nullptr}, nullptr, 2, true, true, "t8research.log", "About four lines a second while the fighters can be read (rounds, damage, side). Meant for one short test.",
            [] { return Ex.mh.rsLog; }, [](bool on) { Ex.mh.rsLog = on; }, [] { return MhLogDir(); }, &logRs},
        {2, "Tournament log", "TOURNAMENT & TOOLS", "Log file tab", 9, {"Log file", nullptr, nullptr}, nullptr, 0, true, true, "t8tournament.log", "One line per score change, finished set, timer event or coin flip.",
            [] { return Ex.tt.log; }, [](bool on) { Ex.tt.log = on; }, [] { return TtLogDir(); }, &logTt},
        {3, "Moveset selector log", "MOVESETS", "Setup & help tab > Log file for troubleshooting", 7, {"Setup & help", nullptr, nullptr}, "LOG FILE FOR TROUBLESHOOTING (moveset selector)", 0, true, true, "t8moveset.log", "One line per command sent to the moveset engine (file names only), with the answer.",
            [] { return Ex.mvs.log; }, [](bool on) { Ex.mvs.log = on; }, [] { return MvsLogDir(); }, &mvs::logMvs},
        {4, "Graphics effects log", "GRAPHICS", "Look tab > Log file (effects)", 6, {"Look", nullptr, nullptr}, nullptr, 1, true, true, "t8gfx_effects.log", "What the effects did and why (shader, pictures made, looks picked). Lines when something changes.",
            [] { return Ex.gfx.logFx; }, [](bool on) { Ex.gfx.logFx = on; }, [] { return GfxLogDir(Ex.gfx.logFxDir); }, &gfx::logFx},
        {5, "Graphics frames log", "GRAPHICS", "Frames & screenshots tab > Log file", 6, {"Frames & screenshots", nullptr, nullptr}, "LOG FILE FOR TROUBLESHOOTING (frames & screenshots)", 2, true, true, "t8gfx_frames.log", "Every screenshot step, and frame times every 5 seconds. While it is on, frame timing runs even when the counter is off.",
            [] { return Ex.gfx.logFrames; }, [](bool on) { Ex.gfx.logFrames = on; }, [] { return GfxLogDir(Ex.gfx.logFramesDir); }, &gfx::logFrames},
        {6, "Graphics setup log", "GRAPHICS", "Setup & help tab > Log file (this PC's setup)", 6, {"Setup & help", nullptr, nullptr}, "LOG FILE FOR TROUBLESHOOTING (setup)", 0, true, true, "t8gfx_setup.log", "A short description of this PC's graphics setup, written once.",
            [] { return Ex.gfx.logSetup; }, [](bool on) { Ex.gfx.logSetup = on; }, [] { return GfxLogDir(Ex.gfx.logSetupDir); }, &gfx::logSetup},
        {7, "Text chat saving log", "VOICE, TEXT & CAMERA", "Voice, Effects & Text tab > TEXT CHAT > Settings", 2, {"Voice, Effects & Text", "Settings", nullptr}, "TEXT CHAT  (click to open)", 0, true, true, "t8chatlog.log", "Counts only (chats loaded, saved, trimmed). Never names or messages.",
            [] { return Ex.clDiag; }, [](bool on) { Ex.clDiag = on; }, [] { return SettingsDir().wstring(); }, &logChat},
        {8, "Camera log", "VOICE, TEXT & CAMERA", "Camera tab > CAMERA LOG", 2, {"Camera", nullptr, nullptr}, "CAMERA LOG (find out what causes lag)", 1, true, true, "voice_camera_log.txt", "One line a second: connection numbers, frame times and every camera change. About 0.5 MB per hour.",
            [] { return Ex.camLogOn; }, [](bool on) { Ex.camLogOn = on; }, [] { return CamLogDir().wstring(); }, nullptr},
        {9, "Network log", "VOICE, TEXT & CAMERA", "Network tab > HISTORY GRAPH", 2, {"Network", nullptr, nullptr}, "HISTORY GRAPH", 1, true, true, "voice_network_log.txt", "One line a second while you are connected to an opponent (ping, jitter, loss, speed). Written in the background.",
            [] { return Ex.netLog; }, [](bool on) { Ex.netLog = on; }, [] { return NetLogDir().wstring(); }, nullptr},
        {10, "Audio state log", "VOICE, TEXT & CAMERA", "Latency & Diagnostics tab > AUDIO STATE", 2, {"Latency & Diagnostics", nullptr, nullptr}, "AUDIO STATE (diagnostic: what audio the mod has open)", 0, true, true, "audio_state.log", "A line when something changes and every 10 seconds. Settings and on/off states only; no audio.",
            [] { return Ex.audioLog; }, [](bool on) { Ex.audioLog = on; }, [] { return WidenUtf8(AudioLogFolder()); }, nullptr},
        {11, "Voice debug log", "VOICE, TEXT & CAMERA", "Latency & Diagnostics tab > VOICE DEBUG LOG", 2, {"Latency & Diagnostics", nullptr, nullptr}, nullptr, 2, true, true, "steam_diagnostics.log", "Detailed connection, room and audio counters while voice runs. No audio is recorded.",
            [] { return VoiceChat::voiceDebugLog.load(); }, [](bool on) { VoiceChat::voiceDebugLog = on; }, [] { return WidenUtf8(helper::GetCurrentDllDirectory()); }, nullptr},
        {12, "Mouse and controller log", "UPDATES & DIAGNOSTICS", "Diagnostics tab", 5, {"Diagnostics", nullptr, nullptr}, nullptr, 1, true, true, "t8input.log", "Up to twice a second, only when something changes (and every 5 seconds): pointer, blocking and controller state.",
            [] { return Ex.diagInput; }, [](bool on) { Ex.diagInput = on; }, [] { return SettingsDir().wstring(); }, &logInput},
        {13, "Slow steps log", "UPDATES & DIAGNOSTICS", "Diagnostics tab", 5, {"Diagnostics", nullptr, nullptr}, nullptr, 2, true, true, "t8slow.log", "Times every part of the mod each frame and writes a line when one takes 20 ms or more.",
            [] { return Ex.diagSlow; }, [](bool on) { Ex.diagSlow = on; }, [] { return SettingsDir().wstring(); }, &logSlow},
        {14, "Browser windows log", "WINDOWS", "Setup & Help tab > log file", 4, {"Setup & Help", nullptr, nullptr}, nullptr, 0, true, true, "t8web.log", "One short line per step of the browser engine (started, page created, picture taken, errors). No addresses.",
            [] { return Ex.webLog; }, [](bool on) { Ex.webLog = on; }, [] { return WebLogDir().wstring(); }, nullptr},
        {15, "Research Lab recording", "RESEARCH LAB", "Watch list tab > Start recording", 10, {"Watch list", nullptr, nullptr}, nullptr, 2, false, false, "t8lab_watch.log", "Records the watch-list values many times a second while you press 'Start recording'. Stops with 'Stop recording'.",
            [] { return labRecord; }, [](bool on) { if (!on && labRecord) LabToggleRecord(); }, [] { return LabDir().wstring(); }, nullptr},
        {16, "Engine & FPS log", "FPS & ENGINE", "Log file at the bottom of the page", 11, {nullptr, nullptr, nullptr}, "LOG FILE FOR TROUBLESHOOTING (engine & FPS)", 0, true, true, "t8engine.log", "A line when the engine part starts, finds or misses a game function, switches something on or off, or something fails. With the counters tickbox: a few lines every 5 seconds.",
            [] { return Ex.gfx.logEng; }, [](bool on) { Ex.gfx.logEng = on; }, [] { return GfxLogDir(Ex.gfx.logEngDir); }, &gfx::logEng},
        {17, "Console log", "UPDATES & DIAGNOSTICS", "Diagnostics tab > Logs and the game-close zip", 5, {"Diagnostics", nullptr, nullptr}, nullptr, 0, true, true, "t8console.log", "Our own copy of everything the CONSOLE shows (frame-data reader messages, address problems, commands). The original mod's files are not touched.",
            [] { return Ex.conLog; }, [](bool on) { Ex.conLog = on; }, [] { return SettingsDir().wstring(); }, &logCon},
        {18, "Frame data log", "TRAINING", "TRAINING chapter > FRAME DATA LOG", 1, {nullptr, nullptr, nullptr}, "FRAME DATA LOG", 0, true, true, "t8framedata.log", "One line for every frame data number that is shown and one when the opponent check decides. Our own file; the original mod's files are not touched.",
            [] { return Ex.fdn.log; }, [](bool on) { Ex.fdn.log = on; }, [] { return SettingsDir().wstring(); }, &logFd},
        {19, "Hit effects log", "HIT EFFECTS", "HIT EFFECTS chapter > HIT EFFECTS LOG", 13, {nullptr, nullptr, nullptr}, "HIT EFFECTS LOG", 0, true, true, "t8hiteffects.log", "One line for every hit, block, counter hit, throw, combo hit, launcher or wall hit that the hit effects saw, and whether a picture was shown. No frame numbers, no names.",
            [] { return hitfx::cfg.log; }, [](bool on) { hitfx::cfg.log = on; }, [] { return SettingsDir().wstring(); }, &logHf},
        {20, "Visual effects log", "HIT EFFECTS", "HIT EFFECTS chapter > VISUAL EFFECTS tab > VISUAL EFFECTS LOG", 13, {"VISUAL EFFECTS", nullptr, nullptr}, "VISUAL EFFECTS LOG", 0, true, true, "t8visualeffects.log", "One line for every game effect that starts in a fight (its name, what it belongs to) while the effect list is on, every 'mark this moment', and every change that was put on an effect. No names of players, no paths.",
            [] { return vfx::cfg.log; }, [](bool on) { vfx::cfg.log = on; }, [] { return SettingsDir().wstring(); }, &logVf},
        {21, "HUD elements log", "HUD ELEMENTS", "HUD ELEMENTS chapter > HUD ELEMENTS LOG", 14, {nullptr, nullptr, nullptr}, "HUD ELEMENTS LOG", 0, true, true, "t8hud.log", "One line for every change in the HUD ELEMENTS chapter: the switch, a part hidden or shown, my side of the screen, searches and the name check. No names of players, no paths.",
            [] { return Ex.hud.log; }, [](bool on) { Ex.hud.log = on; }, [] { return SettingsDir().wstring(); }, &logHud},
    };
    return v;
}
static const char* const kLwCostTip[3] = {
    "Light (turquoise): a few lines now and then. No noticeable effect on the game.",
    "Medium (amber): about a line a second, or a little extra measuring while it is on. Fine for a normal test; switch it off when you are done.",
    "Heavy (red): many lines, or it measures every frame. It can add lag or stutter on a slower PC and makes bigger files. Use it for one test, then switch it off."};

struct LwCounts { int on = 0, total = 0, allOn = 0, allTotal = 0, worst = -1; bool every = false; };
static LwCounts LwCount() {   // reads in-memory switches only
    LwCounts c; for (const LwLog& e : LwList()) { const bool on = e.get(); ++c.total; if (on) { ++c.on; if (e.cost > c.worst) c.worst = e.cost; } if (e.inAll) { ++c.allTotal; if (on) ++c.allOn; } }
    c.every = c.allTotal > 0 && c.allOn == c.allTotal; return c;
}
static std::string LwPathText(const LwLog& e) { return std::string(e.chapter) + " > " + e.path; }
static std::string LwDetail(const LwLog& e) {
    std::string s = std::string(e.name) + "\nWhere: " + LwPathText(e) + "\nWrites: " + e.note + "\n" + kLwCostTip[e.cost] + "\nFile: " + e.file;
    s += "\n(The ratings are estimates from how often each log writes; they were not measured.)"; return s;
}
static void LwGo(const LwLog& e) {   // open the page, the tab(s) and the section of this log's own tickbox, scroll to it and outline it
    lwGoId = e.id; lwGoUntil = GetTickCount64() + 4000; lwGoSection = e.page; lwGoHeader = e.header;
    for (int i = 0; i < 3; ++i) lwGoTabs[i] = e.tabs[i];
}
static uint64_t lwAutoAt = 0;   // when the auto-off timer ends (0 = not running)
static void LwArm() { lwAutoAt = Ex.lwAutoMin > 0 ? GetTickCount64() + static_cast<uint64_t>(Ex.lwAutoMin) * 60000ull : 0; }
static int LwAllOffNow() {
    int n = 0; for (const LwLog& e : LwList()) if (e.get()) { e.set(false); ++n; }
    lwAutoAt = 0;
    if (n) { ExtrasApplyRuntime(); SaveAllSettings(); BbAdd("all logs switched off (%d)", n); }   // the existing log files stay; only the switches go off
    return n;
}
static int LwApplyAll(int mode) {   // mode 1: light and medium; mode 2: every log (including heavy)
    int n = 0; for (const LwLog& e : LwList()) if (e.inAll && e.canOn && (mode == 2 || e.cost < 2) && !e.get()) { e.set(true); ++n; }
    if (n) { ExtrasApplyRuntime(); SaveAllSettings(); BbAdd("logs switched on: %d (%s)", n, mode == 2 ? "all, with heavy" : "light + medium"); }
    return n;
}
static void LwMarkNow() {   // a MARK line into the black box and into every log that is running, so the moment is easy to find
    int k = 0; for (const LwLog& e : LwList()) if (e.get() && e.ch && e.ch->on.load()) { gfx::LogLine(*e.ch, "MARK: you pressed the mark key here"); ++k; }
    BbAdd("MARK: you pressed the mark key (%d log(s) running)", lwRunN);
    Notify("MARKED", "This moment is marked in the black box and in the logs that are running.", 2.5);
}
static std::string LwHeavyNames() { std::string s; for (const LwLog& e : LwList()) if (e.inAll && e.cost == 2) { if (!s.empty()) s += ", "; s += e.name; } return s; }

// ---- once per frame (called next to the other per-frame parts, also while the overlay is closed): refreshes the "is a log running" cache, keeps the black box, runs the auto-off timer and the start-up notice.
// Cost: 16 in-memory reads, a few compares. No allocation, no disk, no waiting.
static void LwFrame(uint64_t now) {
    static bool init = false, prev[32], prevOpen = false, prevOn = false, prevOff = false, noticed = false; static uint64_t t0 = 0, last = 0, hitchAt = 0;
    const std::vector<LwLog>& L = LwList();
    if (!init) {
        init = true; t0 = last = now; lwMetaN = static_cast<int>((std::min)(L.size(), static_cast<size_t>(32)));
        for (int i = 0; i < lwMetaN; ++i) { LwMeta& m = lwMeta[i]; m.page = L[i].page; for (int k = 0; k < 3; ++k) m.tabs[k] = L[i].tabs[k]; m.header = L[i].header; m.cost = L[i].cost; m.name = L[i].name; m.on = prev[i] = L[i].get(); }
        BbAdd("mod running; black box started");
    }
    int n = 0;
    for (int i = 0; i < lwMetaN; ++i) { const bool on = L[i].get(); lwMeta[i].on = on; if (on) ++n; if (on != prev[i]) { prev[i] = on; BbAdd("log '%s' switched %s", L[i].name, on ? "ON" : "off"); } }
    lwRunN = n;
    const uint64_t dt = now - last; last = now;
    if (dt > 120 && dt < 60000 && now - t0 > 6000 && now - hitchAt >= 1000) {   // a long frame (not the first seconds after loading, not more than one line a second)
        hitchAt = now;
        BbAdd("HITCH: one frame took %llu ms | overlay %s | page %d | graphics effects %s | %s | logs running %d", static_cast<unsigned long long>(dt), isOpen ? "open" : "closed", lwCurPage, Ex.gfx.on ? "on" : "off", mhOpen ? "online match" : (mhOffAct ? "offline fight" : "no match"), n);
    }
    if (isOpen != prevOpen) { prevOpen = isOpen; BbAdd("overlay %s", isOpen ? "opened" : "closed"); }
    if (static_cast<bool>(mhOpen) != prevOn) { prevOn = static_cast<bool>(mhOpen); BbAdd("online match %s", prevOn ? "started" : "ended"); }
    if (static_cast<bool>(mhOffAct) != prevOff) { prevOff = static_cast<bool>(mhOffAct); BbAdd("offline fight %s", prevOff ? "started" : "ended"); }
    if (lwAutoAt && now >= lwAutoAt) { lwAutoAt = 0; const int k = LwAllOffNow(); Notify("LOG TIMER ENDED", k ? (std::to_string(k) + " log(s) switched off by the auto-off timer. The files stay.").c_str() : "No log was running.", 5); BbAdd("auto-off timer ended"); }
    if (!noticed && now - t0 > 6000) {   // once per game start: logs left on from last time
        noticed = true;
        if (n > 0) BbAdd("%d log(s) were left on from the last session", n);
        if (n > 0 && Ex.lwNotice) {
            std::string names; int k = 0; for (const LwLog& e : L) if (e.get()) { if (k < 4) { if (!names.empty()) names += ", "; names += e.name; } ++k; }
            Notify("LOGS WERE LEFT ON", (std::to_string(n) + " log(s) still run from last time: " + names + (k > 4 ? ", ..." : "") + ".\nLogs can add lag. Open the overlay and click the log icon, or press your 'turn all logs off' key.").c_str(), 9);
        }
    }
}

static int lwAsk = 0;          // 0 nothing; 1 / 2 = 'turn on' waiting for the answer (inside the list and the Diagnostics section)
static bool lwHideAsk = false; // the 'hide the icon?' question is to be shown
static bool lwBbAsk = false;   // the 'switch off the black box?' question is to be shown
static bool lwGuideOpen = false;   // the guide window (closed until the coloured button is pressed)
static ImVec2 lwIconMin, lwIconMax;

// the asking part of the two 'turn all on' buttons (the same text in the list and in the Diagnostics section)
static void LwAskBlock() {
    if (!lwAsk) return;
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 26.0f);
    if (lwAsk == 1) ImGui::TextColored(LwCostCol(1), "Turn on every LIGHT and MEDIUM log? They write small files in the background. Switch them off again after your test.");
    else ImGui::TextColored(LwCostCol(2), "Turn on EVERY log, including the heavy ones (%s)? Heavy logs can add lag or stutter on a slower PC and make big files. Use this only to collect a full set for support, then press 'Turn all logs off'.", LwHeavyNames().c_str());
    ImGui::PopTextWrapPos();
    if (ImGui::SmallButton("Yes, turn them on##lwyes")) { const int n = LwApplyAll(lwAsk); lwAsk = 0; LwArm(); Notify("LOGS TURNED ON", (std::to_string(n) + " log(s) switched on. Turn them off when you are done.").c_str(), 4); }
    ImGui::SameLine(); if (ImGui::SmallButton("Cancel##lwno")) lwAsk = 0;
}
static void LwBulkButtons() {
    if (ImGui::SmallButton("Turn all logs off##lwalloff")) { lwAsk = 0; const int n = LwAllOffNow(); Notify("ALL LOGS OFF", n ? (std::to_string(n) + " log(s) switched off. The files stay where they are.").c_str() : "No log was running.", 3); }
    Tip("Switches every log off. The log files that already exist are kept (nothing is deleted). The black box is not a log file and stays as it is.");
    ImGui::SameLine(); if (ImGui::SmallButton("Turn on light + medium##lwon1")) lwAsk = lwAsk == 1 ? 0 : 1;
    Tip("Light logs write a few lines now and then. Medium logs write about a line a second or measure a little extra. Both are fine for a normal test. Asks first.");
    ImGui::SameLine(); if (ImGui::SmallButton("Turn on ALL (with heavy)##lwon2")) lwAsk = lwAsk == 2 ? 0 : 2;
    Tip("Also turns on the HEAVY logs: they write many lines or measure every frame and can add lag or stutter on a slower PC. Only for collecting a full set of logs for support. Asks first.");
    LwAskBlock();
}

// ---- the coloured "how to find what is wrong" button (opens the guide window; closed until pressed)
static void LwGuideButton(float width) {
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.40f, 0.28f, 0.88f, 1)); ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.52f, 0.40f, 1.0f, 1)); ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.34f, 0.22f, 0.78f, 1));
    if (ImGui::Button(lwGuideOpen ? "HOW TO FIND WHAT IS WRONG  -  open, click to close##lwgb" : "HOW TO FIND WHAT IS WRONG  -  click to read##lwgb", ImVec2(width, 0))) lwGuideOpen = !lwGuideOpen;
    ImGui::PopStyleColor(3);
    Tip("A short guide in its own window beside the overlay: what logs are, light / medium / heavy, which logs to turn on for which problem, and how to send the result. It also has a drop-down that turns on the right logs for you.");
}

// ---- the options that appear in both the list and the Diagnostics section (one setting each, so they are tied everywhere)
static void LwOptions(bool askBeforeOff) {
    { bool bb = Ex.bbOn;
      if (ImGui::Checkbox("Black box: keep the last events in memory##lwbb", &bb)) { if (!bb && askBeforeOff) lwBbAsk = true; else { Ex.bbOn = bb; BbAdd("black box switched %s", bb ? "on" : "off"); SaveAllSettings(); } }
      Tip("ON by default. Keeps the last 500 or so events (long frames, matches starting and ending, errors, logs switched on or off) in memory only. It is added to the diagnostics zip as t8_blackbox_log.txt even when every log was off. No names, chat or addresses. About 50 KB, no disk work, never waits for anything.");
      ImGui::SameLine(); ImGui::TextDisabled("(%llu events so far)", BbTotal()); }
    if (ImGui::SmallButton("Mark this moment now##lwmark")) LwMarkNow();
    Tip("Writes MARK into the black box and into every log that is running, so the moment is easy to find in the zip. Use it right when a freeze or a problem happens (the key below does the same).");
    { bool show = Ex.lwIcon;
      if (ImGui::Checkbox("Show the log icon in the overlay header##lwshow", &show)) { if (!show && askBeforeOff) lwHideAsk = true; else { Ex.lwIcon = show; SaveAllSettings(); } }
      Tip("ON by default. The icon sits next to the menu key all the time (grey \"Logs\" while nothing runs, coloured with a number while logs run); click it for the list. Switching it off keeps your logs running as they are; the Diagnostics section keeps its own dot."); }
    if (ImGui::Checkbox("Tell me at game start when logs were left on##lwnotice", &Ex.lwNotice)) SaveAllSettings(); LwTarget(231);
    Tip("ON by default. A short top-right message when the game starts and logs from your last session are still running (they can add lag).");
    { static const int mins[] = {0, 15, 30, 60}; static const char* labels[] = {"Never", "after 15 minutes", "after 30 minutes", "after 1 hour"};
      int idx = 0; for (int i = 0; i < 4; ++i) if (Ex.lwAutoMin == mins[i]) idx = i;
      ImGui::SetNextItemWidth(ImGui::GetFontSize() * 11);
      if (ImGui::Combo("Switch all logs off by itself##lwauto", &idx, labels, 4)) { Ex.lwAutoMin = mins[idx]; if (lwAutoAt || idx == 0) LwArm(); SaveAllSettings(); }
      Tip("Never = logs stay on until you switch them off (default). Otherwise the timer starts when you turn logs on with the buttons here (or the picker or the key) and switches EVERY running log off when it ends, so a test set cannot be forgotten. The files stay.");
      if (lwAutoAt) { const uint64_t now = GetTickCount64(); ImGui::SameLine(); ImGui::TextDisabled("(ends in %d min)", static_cast<int>((lwAutoAt > now ? lwAutoAt - now : 0) / 60000 + 1)); } }
    HotkeyRow("Key: turn all logs off", 97, &Ex.logsOffKey, "Unassigned by default. One press switches every log off (the files stay) and shows a short message. Works any time, also with the overlay closed.");
    HotkeyRow("Key: turn on light + medium logs", 98, &Ex.logsOnKey, "Unassigned by default. One press switches the light and medium logs on (no question asked, so heavy logs are never included). Works any time.");
    HotkeyRow("Key: mark this moment", 99, &Ex.markKey, "Unassigned by default. Press it when a freeze or a problem happens: MARK goes into the black box and every running log, so the moment is easy to find in the zip.");
}

// ---- the guide window: in its own window to the right or left of the overlay (whichever side has room), always inside the screen. Built only while open.
struct LwTopic { const char* name; int ids[5]; const char* todo; };
static const LwTopic kLwTopics[] = {
    {"Freezes, stutter or lag in the game", {13, 8, 9, 5, -1}, "Play until the freeze happens and press your mark key. The slow-steps log names the part of the mod that was slow; the black box shows the long frames."},
    {"Voice chat or microphone problems", {10, 11, 9, -1, -1}, "Talk with someone (or an opponent with the mod) until it goes wrong. The audio and voice logs show what the mod had open."},
    {"Camera problems, or lag from the camera", {8, 9, 13, -1, -1}, "Play a few matches with your camera on. The camera log says whether the lag came from the camera, the connection or the game."},
    {"Graphics effects, screenshots or the frame counter", {4, 5, 6, -1, -1}, "Do what goes wrong once (take the screenshot, switch the effect on) and wait about 20 seconds."},
    {"Matches, results or the match history", {0, 1, -1, -1, -1}, "Play a few rounds (a knockout, a time-out, a rematch) and note who won each one."},
    {"Tournament scoreboard or overlays", {2, -1, -1, -1, -1}, "Do what goes wrong once (score a point, start the timer)."},
    {"Text chat saving or the chat log", {7, -1, -1, -1, -1}, "Chat for a minute, then use Save now in TEXT CHAT > Settings."},
    {"Browser or program windows", {14, -1, -1, -1, -1}, "Open the window that goes wrong and use it for a minute."},
    {"Movesets", {3, -1, -1, -1, -1}, "Do what goes wrong once (for example 'Apply to Player 1')."},
    {"Mouse or controller does not work", {12, -1, -1, -1, -1}, "Make the problem happen, and also leave the overlay closed for a while."},
};
static int lwTopic = 0;
static void LwDrawGuide() {
    if (!lwGuideOpen) return;
    const ImVec2 wp = ImGui::GetWindowPos(), ws = ImGui::GetWindowSize(), ds = ImGui::GetIO().DisplaySize; const float fs = ImGui::GetFontSize(), gap = 6.0f;
    const float spL = wp.x - gap, spR = ds.x - (wp.x + ws.x) - gap; const bool right = spR >= spL; const float sp = right ? spR : spL;
    const float W = (std::min)((std::max)(sp, fs * 17.0f), (std::min)(fs * 27.0f, ds.x - 8.0f));
    const float H = (std::min)(ds.y - 16.0f, fs * 40.0f);
    const float x = (std::max)(4.0f, (std::min)(right ? wp.x + ws.x + gap : wp.x - gap - W, ds.x - W - 4.0f));
    const float y = (std::max)(4.0f, (std::min)(wp.y, ds.y - H - 4.0f));
    ImGui::SetNextWindowPos(ImVec2(x, y), ImGuiCond_Always); ImGui::SetNextWindowSize(ImVec2(W, H), ImGuiCond_Always);
    bool open = true;
    if (ImGui::Begin("How to find what is wrong (logs)###lwguide", &open, ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize)) {
        const ImVec4 violet(0.62f, 0.52f, 1.0f, 1);
        const auto head = [&](const char* t) { ImGui::Spacing(); ImGui::TextColored(violet, "%s", t); };
        head("WHAT A LOG IS");
        ImGui::TextWrapped("A text file the mod writes while you play. It records what happened, so the cause can be found. A log only records from the moment it is ON: switch the right ones on BEFORE you play the problem, not after.");
        head("LIGHT, MEDIUM, HEAVY");
        ImGui::PushStyleColor(ImGuiCol_Text, LwCostCol(0)); ImGui::TextWrapped("Light (turquoise): a few lines now and then. No noticeable effect. Fine to leave on for a session."); ImGui::PopStyleColor();
        ImGui::PushStyleColor(ImGuiCol_Text, LwCostCol(1)); ImGui::TextWrapped("Medium (amber): about a line a second, or a little extra measuring. Fine for a normal test; switch it off when you are done."); ImGui::PopStyleColor();
        ImGui::PushStyleColor(ImGuiCol_Text, LwCostCol(2)); ImGui::TextWrapped("Heavy (red): many lines or measuring every frame. It can add lag or stutter on a slower PC and makes big files. Use it for ONE test, then switch it off."); ImGui::PopStyleColor();
        head("STEP BY STEP");
        ImGui::TextWrapped("1. Pick what is wrong in the box below and press 'Turn on these logs'. (For a deep look at everything: press 'Turn on ALL (with heavy)' in the log icon's list or in UPDATES & DIAGNOSTICS > Diagnostics > 'Logs: what is running'. It asks first. Only for one test.)");
        ImGui::TextWrapped("2. Play until the problem happens. At that moment press your 'Mark this moment' key (set it in the same list). It writes MARK into the logs so the time is easy to find.");
        ImGui::TextWrapped("3. Make the zip: UPDATES & DIAGNOSTICS > Diagnostics > 'Make the diagnostics zip'. Send me the zip.");
        ImGui::TextWrapped("4. Switch the logs off: log icon > 'Turn all logs off' (or the auto-off timer does it). The files stay.");
        head("THE BLACK BOX");
        ImGui::TextWrapped("Even with every log off, the mod keeps the last events in memory (long frames, matches starting and ending, errors). It goes into the zip as t8_blackbox_log.txt. It shows THAT a freeze happened and what was on around it, but not the cause inside a part of the mod: for that the logs are needed. Logs turned on AFTER the problem cannot show it; turn them on and play again until it happens.");
        head("WHAT IS WRONG?  (turns on the right logs)");
        ImGui::SetNextItemWidth(W - fs * 2.0f);
        if (ImGui::BeginCombo("##lwtopic", lwTopic ? kLwTopics[lwTopic - 1].name : "Choose...")) {
            for (int i = 0; i < static_cast<int>(sizeof kLwTopics / sizeof kLwTopics[0]); ++i) if (ImGui::Selectable(kLwTopics[i].name, lwTopic == i + 1)) lwTopic = i + 1;
            ImGui::EndCombo();
        }
        if (lwTopic > 0) {
            const LwTopic& t = kLwTopics[lwTopic - 1]; const std::vector<LwLog>& L = LwList();
            ImGui::TextDisabled("These logs will be turned on:");
            for (int k = 0; k < 5 && t.ids[k] >= 0; ++k) { const LwLog& e = L[t.ids[k]]; ImGui::TextColored(LwCostCol(e.cost), "[%s]", kLwCostName[e.cost]); ImGui::SameLine(); ImGui::TextUnformatted(e.name); }
            ImGui::TextWrapped("Then: %s", t.todo);
            if (ImGui::Button("Turn on these logs##lwpick")) {
                int n = 0; for (int k = 0; k < 5 && t.ids[k] >= 0; ++k) { const LwLog& e = L[t.ids[k]]; if (!e.get()) { e.set(true); ++n; } }
                ExtrasApplyRuntime(); SaveAllSettings(); LwArm(); BbAdd("picker '%s': %d log(s) switched on", t.name, n);
                Notify("LOGS TURNED ON", "Now do what goes wrong, press your mark key when it happens, then make the zip (Diagnostics tab).", 6);
            }
            Tip("Switches on exactly these logs (the heavy ones too, as you asked for this problem). Turn them off afterwards with 'Turn all logs off'.");
        }
        ImGui::Spacing();
        if (Ex.lwAutoMin > 0) ImGui::TextDisabled("Auto-off timer: %d minutes after you turn logs on.", Ex.lwAutoMin); else ImGui::TextDisabled("Auto-off timer: never (you can set one in the log list).");
        ImGui::Spacing(); if (ImGui::Button("Close##lwgclose")) open = false;
        if (ImGui::IsKeyPressed(ImGuiKey_Escape) && ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows)) open = false;
    }
    ImGui::End();
    if (!open) lwGuideOpen = false;
}

// ---- the small icon in the overlay header, right next to the menu key. Hidden while no log runs. The colour is the cost of the heaviest log that runs (turquoise / amber / red); "ALL" = every log runs.
static void LwHeaderIcon(float x, float y, float h) {
    const LwCounts c = LwCount();   // always drawn (grey "Logs" while nothing runs) so the list is one click away
    ImGui::SameLine(x); ImGui::SetCursorPosY(y);
    const float w = h * 3.0f;   // one fixed width (the caller reserves the same), so "Logs" / a number / "ALL" never overlap the menu key button
    ImGui::InvisibleButton("##lwicon", ImVec2(w, h));
    const bool hov = ImGui::IsItemHovered(); lwIconMin = ImGui::GetItemRectMin(); lwIconMax = ImGui::GetItemRectMax();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec4 v = c.on == 0 ? ImVec4(0.36f, 0.39f, 0.46f, 1) : ImGui::ColorConvertU32ToFloat4(LwCostU32(c.worst)); if (hov) { v.x = (std::min)(1.0f, v.x * 1.15f + 0.05f); v.y = (std::min)(1.0f, v.y * 1.15f + 0.05f); v.z = (std::min)(1.0f, v.z * 1.15f + 0.05f); }
    dl->AddRectFilled(lwIconMin, lwIconMax, ImGui::ColorConvertFloat4ToU32(v), h * 0.28f);
    if (c.every) dl->AddRect(ImVec2(lwIconMin.x - 2, lwIconMin.y - 2), ImVec2(lwIconMax.x + 2, lwIconMax.y + 2), IM_COL32(255, 255, 255, 230), h * 0.32f, 0, 1.6f);
    const float lx = lwIconMin.x + h * 0.26f; for (int i = 0; i < 3; ++i) { const float ly = lwIconMin.y + h * (0.27f + i * 0.23f); dl->AddLine(ImVec2(lx, ly), ImVec2(lx + h * 0.42f, ly), c.on == 0 ? IM_COL32(225, 228, 235, 255) : IM_COL32(25, 15, 0, 255), 1.4f); }   // a little page with lines = a log file
    char b[12]; if (c.on == 0) std::snprintf(b, sizeof b, "Logs"); else if (c.every) std::snprintf(b, sizeof b, "ALL"); else std::snprintf(b, sizeof b, "%d", c.on);
    const ImVec2 ts = ImGui::CalcTextSize(b);
    dl->AddText(ImVec2(lwIconMax.x - h * 0.2f - ts.x, lwIconMin.y + (h - ts.y) * 0.5f), c.on == 0 ? IM_COL32(235, 238, 245, 255) : IM_COL32(25, 15, 0, 255), b);
    if (ImGui::IsItemClicked(0)) { ImGui::OpenPopup("##lwpop"); lwAsk = 0; }
    if (ImGui::IsItemClicked(1)) ImGui::OpenPopup("##lwctx");
    if (hov && !ImGui::IsPopupOpen("##lwpop") && c.on == 0) TipShow("No log is running.\nClick for the log list: turn any log on or off, jump to where it is, read the guide.\nRight-click: hide this icon.");
    else if (hov && !ImGui::IsPopupOpen("##lwpop")) {
        std::string t = c.every ? "EVERY log is running (" + std::to_string(c.on) + ")." : std::to_string(c.on) + " log(s) running";
        int k = 0; std::string names; for (const LwLog& e : LwList()) if (e.get()) { if (k < 6) { if (!names.empty()) names += ", "; names += e.name; } ++k; }
        if (!c.every) t += ": " + names + (k > 6 ? ", ..." : "") + ".";
        t += std::string("\nHeaviest: ") + kLwCostName[c.worst] + " (turquoise = light, amber = medium, red = heavy).\nClick to see them, jump to where each one is, or switch them off.\nRight-click: turn all logs off, hide this icon.\nLogs can slow the game slightly.";
        TipShow("%s", t.c_str());
    }
}

static void LwPopupBody() {
    const LwCounts c = LwCount();
    if (c.on == 0) ImGui::TextUnformatted("NO LOG IS RUNNING"); else ImGui::TextColored(LwCostCol(c.worst), c.every ? "EVERY LOG IS RUNNING (%d)" : "LOGS RUNNING: %d", c.on);
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 26.0f);
    ImGui::TextDisabled("Logs help find problems but can add a little lag. A log you forgot about is a common reason for lag or freezes. Switch them off when you are done.");
    ImGui::PopTextWrapPos();
    LwGuideButton(ImGui::GetFontSize() * 26.0f);
    LwBulkButtons();
    ImGui::Separator();
    int shown = 0;
    for (const LwLog& e : LwList()) {
        if (!e.get()) continue; ++shown;
        ImGui::PushID(e.id);
        ImGui::TextColored(LwCostCol(e.cost), "[%s]", kLwCostName[e.cost]); Tip(kLwCostTip[e.cost]);
        ImGui::SameLine(); ImGui::TextUnformatted(e.name); if (ImGui::IsItemHovered()) Tip(LwDetail(e).c_str());
        ImGui::SameLine(); if (ImGui::SmallButton("Go there")) { LwGo(e); ImGui::CloseCurrentPopup(); }
        Tip("Opens the chapter, tab and section of this log's own tickbox, scrolls to it and outlines it for a moment.");
        ImGui::SameLine(); if (ImGui::SmallButton("Turn off")) { e.set(false); ExtrasApplyRuntime(); SaveAllSettings(); }
        Tip("Switches this log off. The file that exists stays.");
        ImGui::TextDisabled("    %s", LwPathText(e).c_str());
        ImGui::PopID();
    }
    if (!shown) ImGui::TextDisabled("No log is running.");
    ImGui::TextColored(LwCostCol(0), "[Light]"); ImGui::SameLine(); ImGui::TextUnformatted(Ex.bbOn ? "Black box: ON (memory only, not counted above)" : "Black box: switched off");
    Tip("The black box keeps the last events in memory and adds them to the diagnostics zip. It is not a log file, so 'Turn all logs off' leaves it alone.");
    const int off = c.total - c.on;
    if (off > 0 && ImGui::TreeNode(("Logs that are off (" + std::to_string(off) + ")###lwoff").c_str())) {
        for (const LwLog& e : LwList()) {
            if (e.get()) continue; ImGui::PushID(1000 + e.id);
            ImGui::TextColored(LwCostCol(e.cost), "[%s]", kLwCostName[e.cost]); Tip(kLwCostTip[e.cost]);
            ImGui::SameLine(); ImGui::TextUnformatted(e.name); if (ImGui::IsItemHovered()) Tip(LwDetail(e).c_str());
            ImGui::SameLine(); if (ImGui::SmallButton("Go there")) { LwGo(e); ImGui::CloseCurrentPopup(); }
            Tip("Opens the chapter, tab and section of this log's own tickbox.");
            if (e.canOn) { ImGui::SameLine(); if (ImGui::SmallButton("Turn on")) { e.set(true); ExtrasApplyRuntime(); SaveAllSettings(); LwArm(); } Tip("Switches this log on. It writes its file until you switch it off."); }
            ImGui::PopID();
        }
        ImGui::TreePop();
    }
    ImGui::Separator();
    LwOptions(true);
    if (ImGui::SmallButton("Open the Diagnostics list##lwdiag")) { lwGoId = 99; lwGoSection = 5; lwGoTabs[0] = "Diagnostics"; lwGoTabs[1] = lwGoTabs[2] = nullptr; lwGoHeader = "Logs: what is running"; lwGoUntil = GetTickCount64() + 4000; ImGui::CloseCurrentPopup(); }
    Tip("UPDATES & DIAGNOSTICS > Diagnostics > 'Logs: what is running': every log in one table with its size and folder.");
}
static void LwAskModal(const char* id, const char* title, bool& flag, const char* what, const char* effect, const char* back, void (*doIt)()) {
    if (flag) { ImGui::OpenPopup(id); flag = false; }
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    bool open = true;
    if (ImGui::BeginPopupModal(id, &open, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::PushTextWrapPos(ImGui::GetFontSize() * 30.0f);
        ImGui::TextUnformatted(what);
        ImGui::Spacing(); ImGui::TextUnformatted("If you switch it off:");
        ImGui::BulletText("%s", effect);
        ImGui::BulletText("You can bring it back any time: %s", back);
        ImGui::TextDisabled("Esc, the Close button, the cross and the overlay key all just close this window and keep it ON.");
        ImGui::PopTextWrapPos();
        ImGui::Spacing();
        if (ImGui::Button("Yes, switch it off##lwy")) { doIt(); ImGui::CloseCurrentPopup(); }
        ImGui::SameLine(); if (ImGui::Button("Keep it on##lwk")) ImGui::CloseCurrentPopup();
        ImGui::SameLine(); if (ImGui::Button("Close##lwc")) ImGui::CloseCurrentPopup();
        if (ImGui::IsKeyPressed(ImGuiKey_Escape)) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
    (void)title;
}
static void LwHideIconNow() { Ex.lwIcon = false; SaveAllSettings(); Notify("LOG ICON HIDDEN", "Bring it back: UPDATES & DIAGNOSTICS > Diagnostics > Logs: what is running.", 6); }
static void LwBbOffNow() { BbAdd("black box switched off by the user"); Ex.bbOn = false; SaveAllSettings(); Notify("BLACK BOX OFF", "Bring it back: UPDATES & DIAGNOSTICS > Diagnostics > Logs: what is running.", 6); }
// drawn once per frame by the header code of the overlay (after the header controls, outside their small font)
static void LwDrawPopups() {
    if (lwGoId >= 0 && GetTickCount64() > lwGoUntil) lwGoId = -1;   // never found: stop looking
    ImGui::SetNextWindowPos(ImVec2(lwIconMin.x, lwIconMax.y + 4.0f), ImGuiCond_Appearing);
    if (ImGui::BeginPopup("##lwpop")) { LwPopupBody(); ImGui::EndPopup(); }
    if (ImGui::BeginPopup("##lwctx")) {
        if (ImGui::MenuItem("Turn all logs off")) { const int n = LwAllOffNow(); Notify("ALL LOGS OFF", n ? (std::to_string(n) + " log(s) switched off.").c_str() : "No log was running.", 3); }
        if (ImGui::MenuItem("Hide this icon...")) lwHideAsk = true;
        ImGui::EndPopup();
    }
    LwAskModal("Hide the log icon?##lwhide", "Hide the log icon?", lwHideAsk,
        "The icon is your quick way to see which log files are running (it turns coloured and shows a number) and to switch any log on or off in one click. A log you forgot about can add lag or freezes, and the icon is how you notice it. Without it you will have to look yourself.",
        "Nothing is turned off. Running logs keep running, and you get no icon or warning at the top of the overlay.",
        "UPDATES & DIAGNOSTICS > Diagnostics > 'Logs: what is running' > tick 'Show the log icon in the overlay header'. That section also shows a dot on its title while a log runs.", &LwHideIconNow);
    LwAskModal("Switch off the black box?##lwbbask", "Switch off the black box?", lwBbAsk,
        "The black box keeps the last 500 or so events (long frames, matches starting and ending, errors) in memory only, about 50 KB, with no disk work. It goes into the diagnostics zip even when every log was off. That is often the only way to see a freeze nobody expected.",
        "New events are no longer kept (what is already there stays until the game closes), and the zip's black-box file says it was switched off.",
        "UPDATES & DIAGNOSTICS > Diagnostics > 'Logs: what is running' > tick 'Black box'.", &LwBbOffNow);
    LwDrawGuide();
}

// ---- Diagnostics tab: "Logs: what is running" (closed until opened; its title bar carries a dot while something runs, coloured by the heaviest log)
static void DrawLogWatchSection() {
    const LwCounts c = LwCount();
    LwHeader("Logs: what is running");
    ImGui::PushID("lwdiag");
    const std::string title = std::string("Logs: what is running") + (c.on ? " (" + std::to_string(c.on) + ")" : std::string()) + "###lwhead";
    const bool open = ImGui::CollapsingHeader(title.c_str());
    if (lwGoId == 99) { ImGui::SetScrollHereY(0.15f); lwGoId = -1; }   // arrived from "Open the Diagnostics list"
    if (c.on) {
        const ImVec2 mn = ImGui::GetItemRectMin(), mx = ImGui::GetItemRectMax(); const float fs = ImGui::GetFontSize();
        LwDot(ImGui::GetWindowDrawList(), ImVec2(mx.x - fs * 1.2f, (mn.y + mx.y) * 0.5f), fs * 0.34f, LwCostU32(c.worst));
    }
    Tip("Every log file switch of the mod in one place: which ones run, how much they cost, where they are and how big the files are. Closed until you open it; the dot on this bar shows a log is running (turquoise = light, amber = medium, red = heavy). The same list opens from the \"Logs\" icon next to the menu key.");
    if (!open) { ImGui::PopID(); return; }
    LwGuideButton(-1.0f);
    ImGui::PushTextWrapPos(0);
    ImGui::TextDisabled("Each log has its own tickbox in its own chapter. This table switches the same tickboxes, so nothing here is a second setting. The cost ratings are estimates from how often each log writes; they were not measured. For a deep look, turn on ALL logs before you play the problem, then make the zip.");
    ImGui::PopTextWrapPos();
    LwBulkButtons();
    LwOptions(false);
    if (ImGui::SmallButton("Reset these options##lwreset")) { Ex.lwIcon = true; Ex.bbOn = true; Ex.lwNotice = true; Ex.lwAutoMin = 0; Ex.logsOffKey = Ex.logsOnKey = Ex.markKey = 0; LwArm(); SaveAllSettings(); }
    Tip("Shows the header icon again, switches the black box and the start-up notice on, sets the timer to Never and removes the three keys. It does not switch any log on or off.");
    static std::vector<long long> sizes; static uint64_t sizeAt = 0; const uint64_t now = GetTickCount64();
    if (sizes.size() != LwList().size()) { sizes.assign(LwList().size(), -1); sizeAt = 0; }
    if (now - sizeAt > 2000) {   // a quick look at the file sizes, only while this section is open
        sizeAt = now;
        for (size_t i = 0; i < LwList().size(); ++i) { const LwLog& e = LwList()[i]; std::error_code ec; const std::wstring d = e.dir(); const auto p = std::filesystem::path(d) / e.file; const auto s = std::filesystem::file_size(p, ec); sizes[i] = ec ? -1 : static_cast<long long>(s); }
    }
    if (ImGui::BeginTable("lwtable", 6, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_ScrollX)) {
        ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, ImGui::GetFontSize() * 1.6f);
        ImGui::TableSetupColumn("Log"); ImGui::TableSetupColumn("Cost"); ImGui::TableSetupColumn("Where"); ImGui::TableSetupColumn("File size"); ImGui::TableSetupColumn("");
        ImGui::TableHeadersRow();
        for (size_t i = 0; i < LwList().size(); ++i) {
            const LwLog& e = LwList()[i]; const bool on = e.get(); ImGui::PushID(e.id); ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            { const ImVec2 p = ImGui::GetCursorScreenPos(); const float r = ImGui::GetFontSize() * 0.32f; ImDrawList* dl = ImGui::GetWindowDrawList(); const ImVec2 ctr(p.x + r + 2, p.y + ImGui::GetTextLineHeight() * 0.5f);
              if (on) LwDot(dl, ctr, r, LwCostU32(e.cost)); else dl->AddCircle(ctr, r, IM_COL32(150, 150, 150, 200), 14, 1.4f);
              ImGui::Dummy(ImVec2(r * 2 + 4, ImGui::GetTextLineHeight())); Tip(on ? "Running" : "Off"); }
            ImGui::TableSetColumnIndex(1); ImGui::TextUnformatted(e.name); if (ImGui::IsItemHovered()) Tip(LwDetail(e).c_str());
            ImGui::TableSetColumnIndex(2); ImGui::TextColored(LwCostCol(e.cost), "%s", kLwCostName[e.cost]); Tip(kLwCostTip[e.cost]);
            ImGui::TableSetColumnIndex(3); ImGui::TextUnformatted(LwPathText(e).c_str());
            ImGui::TableSetColumnIndex(4); if (sizes[i] < 0) ImGui::TextDisabled("-"); else if (sizes[i] < 1024) ImGui::Text("%lld B", sizes[i]); else if (sizes[i] < 1048576) ImGui::Text("%.0f KB", sizes[i] / 1024.0); else ImGui::Text("%.1f MB", sizes[i] / 1048576.0);
            ImGui::TableSetColumnIndex(5);
            if (ImGui::SmallButton("Go there")) LwGo(e);
            Tip("Opens the chapter, tab and section of this log's own tickbox, scrolls to it and outlines it.");
            if (e.canOn || on) { ImGui::SameLine(); if (ImGui::SmallButton(on ? "Turn off" : "Turn on")) { e.set(!on); ExtrasApplyRuntime(); SaveAllSettings(); if (!on) LwArm(); } Tip(on ? "Switches this log off. The file stays." : "Switches this log on."); }
            ImGui::SameLine(); if (ImGui::SmallButton("Folder")) OvOpenFolder(std::filesystem::path(e.dir()));
            Tip(Ex.streamer ? "Opens the folder with this log (the path is hidden in streamer mode)." : "Opens the folder this log is written to.");
            ImGui::PopID();
        }
        ImGui::EndTable();
    }
    ImGui::PopID();
}
static std::string LwSummaryText() {
    const LwCounts lc = LwCount(); std::string names; for (const LwLog& e : LwList()) if (e.get()) { if (!names.empty()) names += ", "; names += e.name; }
    return std::string("Log watcher: header icon ") + (Ex.lwIcon ? "shown" : "hidden") + ", black box " + (Ex.bbOn ? "on" : "off") + " (" + std::to_string(BbTotal()) + " events), start-up notice " + (Ex.lwNotice ? "on" : "off") + ", auto-off timer " + (Ex.lwAutoMin ? std::to_string(Ex.lwAutoMin) + " min" : std::string("never")) + ", keys (all off / light+medium on / mark) " + (Ex.logsOffKey ? "set" : "-") + "/" + (Ex.logsOnKey ? "set" : "-") + "/" + (Ex.markKey ? "set" : "-") + ", logs running " + std::to_string(lc.on) + " of " + std::to_string(lc.total) + (lc.on ? " (" + names + ")" : std::string());
}
