#pragma once
// ---------------------------------------------------------------- BACKGROUND FEATURES and POP-UP MESSAGES: two tabs, one icon, one Diagnostics section.
// Tab 1: the list of what works while you play. Tab 2: the on-screen messages (hide whole groups, plus the other pop-up switches).
// A small icon in the overlay header (next to the log icon), a click-open list, and a section in UPDATES & DIAGNOSTICS. Both show the same list and the same buttons and keys.
// Every row is the SAME tickbox as in its own chapter (nothing here is a second setting). Reads switches that sit in memory: no disk work, no work while nothing is open.
// The load colours are ESTIMATES from how often each feature works (turquoise light, amber medium, red heavy); they are not measured.
struct PwItem {
    int id; const char* name; const char* chapter; int page; int cost; bool defOn; const char* note;   // page: left-menu page "Go there" opens; cost 0 light, 1 medium, 2 heavy
    bool (*get)(); void (*set)(bool);
};
static const std::vector<PwItem>& PwList() {
    static const std::vector<PwItem> v = {
        {0, "Frame data", "TRAINING", 1, 0, true, "The numbers after each move, the throw-break timeline and the big numbers. It reads the game's own numbers a few times a frame.",
            [] { return frameAdvantageHints.master; }, [](bool on) { frameAdvantageHints.master = on; }},
        {1, "Matches & History recording", "MATCHES & HISTORY", 8, 0, true, "Notes who you played and how it ended. A few small updates per match.",
            [] { return Ex.mh.on; }, [](bool on) { Ex.mh.on = on; }},
        {2, "Text chat (send and receive)", "VOICE, TEXT, CAMERA", 2, 0, true, "Sends and receives chat messages. Idle until somebody types.",
            [] { return Ex.chat; }, [](bool on) { Ex.chat = on; }},
        {3, "Live chat box", "VOICE, TEXT, CAMERA", 2, 0, false, "Draws the chat box on the game screen.",
            [] { return Ex.liveChat; }, [](bool on) { Ex.liveChat = on; }},
        {4, "Saving chats to the log", "VOICE, TEXT, CAMERA", 2, 0, false, "Keeps your chats on this computer. A helper thread writes the files a few seconds after the talk stops.",
            [] { return Ex.clOn; }, [](bool on) { Ex.clOn = on; }},
        {5, "Tournament tools", "TOURNAMENT TOOLS", 9, 0, false, "The scoreboard, timer, notes and the tournament helpers. Light.",
            [] { return Ex.tt.master; }, [](bool on) { Ex.tt.master = on; }},
        {6, "Hit effects (pictures)", "HIT EFFECTS", 13, 0, false, "Draws your own pictures on hits. Only works when a hit lands.",
            [] { return hitfx::cfg.on; }, [](bool on) { hitfx::cfg.on = on; }},
        {7, "Single effects (watch and change one effect)", "HIT EFFECTS", 13, 1, false, "While it is ON it looks at the game's effects in a fight (about 0.3 ms a frame in the last test) and changes the ones you picked. OFF = no work at all.",
            [] { return vfx::cfg.on; }, [](bool on) { vfx::cfg.on = on; vfx::Touch(); }},
        {8, "Graphics look (colour and effects)", "GRAPHICS", 6, 1, false, "Changes the look of the picture with the effects you chose. Works on every frame while it is ON.",
            [] { return Ex.gfx.on; }, [](bool on) { Ex.gfx.on = on; }},
        {9, "HUD elements (hide parts of the game HUD)", "HUD ELEMENTS", 14, 0, false, "Hides the parts of the game HUD you chose (ranks, names, timer ...). While it is ON a few widgets are looked at in small slices; nothing runs when no part is chosen.",
            [] { return Ex.hud.on; }, [](bool on) { Ex.hud.on = on; }},
    };
    return v;
}
struct PwCounts { int on = 0, total = 0, worst = -1; };
static PwCounts PwCount() { PwCounts c; for (const PwItem& e : PwList()) { ++c.total; if (e.get()) { ++c.on; if (e.cost > c.worst) c.worst = e.cost; } } return c; }
static ImVec2 pwIconMin, pwIconMax;
static std::vector<char> pwSavedAll, pwSavedHeavy; static bool pwPausedAll = false, pwPausedHeavy = false;
static void PwApplyAndSave() { ExtrasApplyRuntime(); SaveAllSettings(); }
static void PwAllTo(bool on) { for (const PwItem& e : PwList()) e.set(on); pwPausedAll = pwPausedHeavy = false; PwApplyAndSave(); }
static void PwHeavyOff() { for (const PwItem& e : PwList()) if (e.cost >= 1) e.set(false); pwPausedHeavy = false; PwApplyAndSave(); }
static void PwDefaults() { for (const PwItem& e : PwList()) e.set(e.defOn); pwPausedAll = pwPausedHeavy = false; PwApplyAndSave(); }
static void PwPause(int minCost, std::vector<char>& saved, bool& paused, const char* what) {   // first press: remember what is on and switch it off; next press: bring back what was on
    if (!paused) {
        saved.assign(PwList().size(), 0); int n = 0;
        for (size_t i = 0; i < PwList().size(); ++i) { const PwItem& e = PwList()[i]; if (e.cost < minCost) continue; if (e.get()) { saved[i] = 1; ++n; e.set(false); } }
        paused = true; PwApplyAndSave(); Notify("BACKGROUND FEATURES PAUSED", n ? (std::string(what) + ": " + std::to_string(n) + " switched off. Press the key again to bring them back.").c_str() : "Nothing of that kind was on. Press the key again to undo.", 4);
    } else {
        int n = 0; for (size_t i = 0; i < PwList().size() && i < saved.size(); ++i) if (saved[i]) { PwList()[i].set(true); ++n; }
        paused = false; PwApplyAndSave(); Notify("BACKGROUND FEATURES BACK", (std::to_string(n) + " switched on again.").c_str(), 3);
    }
}
static void PwKeyAll() { PwPause(0, pwSavedAll, pwPausedAll, "All"); }
static void PwKeyHeavy() { PwPause(1, pwSavedHeavy, pwPausedHeavy, "The heavier ones"); }
// Where every switch really is: tab(s) to select, the fold-away section to open (header, may be null), a plain name for the section, and the tickbox's own text.
struct PwWhere { const char* tab0; const char* tab1; const char* header; const char* section; const char* option; };
static const PwWhere kPwWhere[10] = {
    {nullptr, nullptr, nullptr, "the green bar FRAME DATA / On or off, and where it works", "Frame data ON (master switch)"},
    {"Match log", nullptr, nullptr, nullptr, "Record my matches"},
    {"Voice, Effects & Text", "General", "TEXT CHAT  (click to open)", "TEXT CHAT", "Enable text chat"},
    {"Voice, Effects & Text", "General", nullptr, "LIVE CHAT BOX (this match)", "Show as a live chat box"},
    {"Voice, Effects & Text", "Logs", "TEXT CHAT  (click to open)", "TEXT CHAT", "Save text chats to the log"},
    {"Set", nullptr, nullptr, nullptr, "Tournament tools ON (everything in this chapter)"},
    {"HIT PICTURES & SOUNDS", nullptr, nullptr, nullptr, "Hit effects ON (master switch for the pictures)"},
    {"VISUAL EFFECTS", nullptr, nullptr, nullptr, "Single effects ON: watch and change one effect at a time"},
    {nullptr, nullptr, "MAIN SWITCH, READY-MADE LOOKS & HOTKEYS", "MAIN SWITCH, READY-MADE LOOKS & HOTKEYS", "Turn effects on"},
    {nullptr, nullptr, nullptr, nullptr, "HUD elements ON (switch for this whole chapter)"},
};
static const PwWhere kPopWhere[6] = {   // the pop-up switches, ids 6..11
    {"Latency & Diagnostics", nullptr, nullptr, nullptr, "Show 'player joined / left voice chat' pop-ups"},
    {"Network", nullptr, "PRE-MATCH CONNECTION WARNING (Pro opponents only)", "PRE-MATCH CONNECTION WARNING (Pro opponents only)", "Warn about a bad connection before I accept"},
    {nullptr, nullptr, nullptr, "the sharing part at the bottom", "Allow sharing setups with everyone (all Pro users)"},
    {"Updates", nullptr, nullptr, "ONLY WHEN THE GAME STARTS", "Tell me about updates when the game starts"},
    {"Updates", nullptr, nullptr, "ONLY WHEN THE GAME STARTS", "Show a small star on the UPDATES & DIAGNOSTICS button"},
    {"Diagnostics", nullptr, "Logs: what is running", "Logs: what is running", "Tell me at game start when logs were left on"},
};
static std::string PwPath(const char* chapter, const PwWhere& w) {   // "CHAPTER > tab > tab > section > option"
    std::string s = chapter;
    if (w.tab0) s += std::string(" > tab ") + w.tab0;
    if (w.tab1) s += std::string(" > tab ") + w.tab1;
    if (w.section) s += std::string(" > ") + w.section;
    return s + " > tickbox \"" + w.option + "\"";
}
static const PwWhere* PwWhereOfFeature(int id) { return id >= 0 && id < 10 ? &kPwWhere[id] : nullptr; }
static const PwWhere* PwWhereOfPop(int id) { return id >= 6 && id <= 11 ? &kPopWhere[id - 6] : nullptr; }
static void PwWalk(int target, int page, const PwWhere* w) {   // open the chapter, select the tabs, open the section, scroll to the tickbox and outline it
    static std::string liveHdr;
    lwGoId = target; lwGoUntil = GetTickCount64() + 4000; lwGoSection = page;
    lwGoTabs[0] = w ? w->tab0 : nullptr; lwGoTabs[1] = w ? w->tab1 : nullptr; lwGoTabs[2] = nullptr; lwGoHeader = w ? w->header : nullptr;
    if (target == 203) { liveHdr = std::string("LIVE CHAT BOX (this match)  -  ") + (Ex.liveChat ? "ON" : "OFF"); lwGoHeader = liveHdr.c_str(); }
}
static void PwGoPage(int page) { lwGoId = 98; lwGoSection = page; lwGoTabs[0] = lwGoTabs[1] = lwGoTabs[2] = nullptr; lwGoHeader = nullptr; lwGoUntil = GetTickCount64() + 3000; }
static void PwGo(const PwItem& e) { PwWalk(200 + e.id, e.page, PwWhereOfFeature(e.id)); }
// ---- tab 2: POP-UP MESSAGES. Groups of Notify() messages (hide / show a whole group) and the existing pop-up switches. Defaults = how they are when the mod is new (everything shown).
struct PopItem { int id; const char* name; const char* where; int page; bool defOn; const char* note; int group; bool (*get)(); void (*set)(bool); };   // group >= 0: a group of messages; -1: an existing switch in its own chapter. on = shown
static void PopSetGroup(int g, bool shown) { unsigned m = popHideMask.load(); if (shown) m &= ~(1u << g); else m |= (1u << g); popHideMask = m; Ex.popOff = static_cast<int>(m); }
static const std::vector<PopItem>& PopList() {
    static const std::vector<PopItem> v = {
        {0, kPopGroupName[0], "messages", 0, true, "The short message after a key press or a switch, for example 'FRAME DATA: ON'.", 0, [] { return !(popHideMask.load() & 1u); }, [](bool on) { PopSetGroup(0, on); }},
        {1, kPopGroupName[1], "messages", 0, true, "Messages about the match and the other player: opponent settings, played before, a friend in your match, who won, time is up.", 1, [] { return !(popHideMask.load() & 2u); }, [](bool on) { PopSetGroup(1, on); }},
        {2, kPopGroupName[2], "messages", 0, true, "Messages about voice, text chat and the camera: presets, microphone, text muted, camera quality, chats deleted.", 2, [] { return !(popHideMask.load() & 4u); }, [](bool on) { PopSetGroup(2, on); }},
        {3, kPopGroupName[3], "messages", 0, true, "Short confirmations: saved, copied, reset, a marker added, logs on or off, a screenshot taken.", 3, [] { return !(popHideMask.load() & 8u); }, [](bool on) { PopSetGroup(3, on); }},
        {4, kPopGroupName[4], "messages", 0, true, "Messages from the tool chapters: movesets, Research Lab, stage editor, browser windows, graphics and effects.", 4, [] { return !(popHideMask.load() & 16u); }, [](bool on) { PopSetGroup(4, on); }},
        {5, kPopGroupName[5], "messages", 0, true, "Any message that does not fit the groups above.", 5, [] { return !(popHideMask.load() & 32u); }, [](bool on) { PopSetGroup(5, on); }},
        {6, "Voice join / leave notices", "VOICE, TEXT, CAMERA", 2, true, "The message when an opponent joins or leaves voice chat. The same tickbox as on the Latency & Diagnostics tab.", -1, [] { return globals::notifyVoice; }, [](bool on) { globals::notifyVoice = on; }},
        {7, "Warning before accepting a match", "VOICE, TEXT, CAMERA", 2, false, "The check box shown before you accept a match (opponent has the mod, connection). OFF by default.", -1, [] { return Ex.preWarn; }, [](bool on) { Ex.preWarn = on; }},
        {8, "Setup offers from other players", "MASTER SAVE", 3, true, "The pop-up when another Pro user offers you a saved setup. OFF = offers are ignored.", -1, [] { return Ex.shareAllow; }, [](bool on) { Ex.shareAllow = on; }},
        {9, "Update check at game start (update window)", "UPDATES & DIAGNOSTICS", 5, false, "Checks for a new version when the game starts and shows the update window when there is one. OFF by default.", -1, [] { return Ex.updateStartup; }, [](bool on) { Ex.updateStartup = on; }},
        {10, "Star on the UPDATES button", "UPDATES & DIAGNOSTICS", 5, true, "The small star on the UPDATES & DIAGNOSTICS button while a newer version exists.", -1, [] { return Ex.updateBadge; }, [](bool on) { Ex.updateBadge = on; }},
        {11, "Message at game start when logs were left on", "UPDATES & DIAGNOSTICS", 5, true, "A short message when the game starts and logs from your last session are still running.", -1, [] { return Ex.lwNotice; }, [](bool on) { Ex.lwNotice = on; }},
    };
    return v;
}
struct PopCounts { int shown = 0, total = 0; unsigned hiddenMsgs = 0; };
static PopCounts PopCount() { PopCounts c; for (const PopItem& e : PopList()) { ++c.total; if (e.get()) ++c.shown; } for (int g = 0; g < kPopGroups; ++g) c.hiddenMsgs += popHiddenN[g].load(); return c; }
static void PopApplyAndSave() { ExtrasApplyRuntime(); SaveAllSettings(); }
static void PopAllTo(bool shown) { for (const PopItem& e : PopList()) e.set(shown); PopApplyAndSave(); }
static void PopDefaults() { for (const PopItem& e : PopList()) e.set(e.defOn); PopApplyAndSave(); }
static void PopQuiet() { for (int g = 0; g < kPopGroups; ++g) PopSetGroup(g, false); PopApplyAndSave(); }   // every group hidden; problems and the other switches stay as they are
static bool popMuted = false; static unsigned popMuteSaved = 0;
static void PopKeyMute() {
    if (!popMuted) { popMuteSaved = popHideMask.load(); popHideMask = 63u; Ex.popOff = 63; popMuted = true; SaveAllSettings(); Notify("POP-UP MESSAGES MUTED", "Only problems still show. Press the key again to bring them back.", 4); }
    else { popHideMask = popMuteSaved; Ex.popOff = static_cast<int>(popMuteSaved); popMuted = false; SaveAllSettings(); Notify("POP-UP MESSAGES BACK", "They show again.", 3); }
}
static void PopRow(const PopItem& e, bool inTable) {
    const bool on = e.get();
    ImGui::PushID(800 + e.id);
    { const ImVec2 p = ImGui::GetCursorScreenPos(); const float r = ImGui::GetFontSize() * 0.32f; ImDrawList* dl = ImGui::GetWindowDrawList(); const ImVec2 ctr(p.x + r + 2, p.y + ImGui::GetTextLineHeight() * 0.5f);
      if (on) LwDot(dl, ctr, r, LwCostU32(0)); else dl->AddCircle(ctr, r, IM_COL32(150, 150, 150, 200), 14, 1.4f);
      ImGui::Dummy(ImVec2(r * 2 + 4, ImGui::GetTextLineHeight())); Tip(on ? "Shown" : "Hidden"); }
    if (inTable) ImGui::TableSetColumnIndex(1); else ImGui::SameLine();
    ImGui::TextUnformatted(e.name); if (ImGui::IsItemHovered()) { const PwWhere* w = PwWhereOfPop(e.id); TipShow("%s\n%s%s%s%s", e.name, e.note, e.group >= 0 ? "\nProblems (a failed save, a game update, an update or setup offer) are never hidden." : "", w ? "\nWhere: " : "", w ? PwPath(e.where, *w).c_str() : ""); }
    if (inTable) ImGui::TableSetColumnIndex(2); else ImGui::SameLine();
    if (e.group >= 0) { const unsigned n = popHiddenN[e.group].load(); if (n) ImGui::TextDisabled("hidden %u", n); else ImGui::TextDisabled("-"); Tip("How many messages of this group were hidden since the game started."); } else ImGui::TextDisabled("own switch");
    if (inTable) { ImGui::TableSetColumnIndex(3); ImGui::TextUnformatted(e.where); ImGui::TableSetColumnIndex(4); } else ImGui::SameLine();
    if (e.group >= 0) { if (ImGui::SmallButton("Preview")) QueueNotification(kPopGroupSample[e.group], "This is how this kind of message looks.", 4.0); Tip("Shows a sample message of this group now, even when the group is hidden."); }
    else { if (ImGui::SmallButton("Go there")) { PwWalk(220 + e.id, e.page, PwWhereOfPop(e.id)); if (!inTable) ImGui::CloseCurrentPopup(); }
           const PwWhere* w = PwWhereOfPop(e.id); if (ImGui::IsItemHovered()) TipShow("Opens this switch's own tickbox and outlines it for a few seconds.\nWhere: %s", w ? PwPath(e.where, *w).c_str() : e.where); }
    ImGui::SameLine(); if (ImGui::SmallButton(on ? (e.group >= 0 ? "Hide" : "Turn off") : (e.group >= 0 ? "Show" : "Turn on"))) { e.set(!on); PopApplyAndSave(); }
    Tip(on ? "Stops this kind of message from showing." : "Shows this kind of message again.");
    ImGui::PopID();
}
static void PopBulkButtons() {
    if (ImGui::SmallButton("Back to defaults##popdef")) PopDefaults();
    Tip("Puts every pop-up message and pop-up switch in this list back to how it is when the mod is new: all message groups shown, the same switches on as before.");
    ImGui::SameLine(); if (ImGui::SmallButton("Show all##popon")) PopAllTo(true);
    Tip("Shows every group of messages and turns every switch in this list on.");
    ImGui::SameLine(); if (ImGui::SmallButton("Hide all##popoff")) PopAllTo(false);
    Tip("Hides every group of messages and turns every switch in this list off. Problems (a failed save, a game update, an update or setup offer) still show.");
    ImGui::SameLine(); if (ImGui::SmallButton("Only problems##popquiet")) PopQuiet();
    Tip("Hides all six groups of messages and leaves the other switches as they are. The quiet mode: you only see problems.");
    ImGui::SameLine(); if (ImGui::SmallButton(popMuted ? "Unmute##popmute" : "Mute##popmute")) PopKeyMute();
    Tip(popMuted ? "Brings the messages back to how they were before you muted." : "Hides every group now but remembers what was shown. Press again to bring it back. The same as the key below.");
}
static void PwBulkButtons() {
    if (ImGui::SmallButton("Back to defaults##pwdef")) PwDefaults();
    Tip("Puts every feature in this list back to how it is when the mod is new: Frame data, Matches & History recording and Text chat ON, the rest OFF. Your other settings are not touched.");
    ImGui::SameLine(); if (ImGui::SmallButton("Turn all off##pwoff")) PwAllTo(false);
    Tip("Switches every feature in this list off (their settings stay). Nothing here works in the background any more until you switch it on again.");
    ImGui::SameLine(); if (ImGui::SmallButton("Turn all on##pwon")) PwAllTo(true);
    Tip("Switches every feature in this list on, including the ones that change how the game looks (Graphics look, Hit effects, Single effects) and some that work on every frame. Check the colours afterwards, or use Back to defaults.");
    ImGui::SameLine(); if (ImGui::SmallButton("Heavier ones off##pwheavy")) PwHeavyOff();
    Tip("Switches off only the amber and red ones (the ones that work on every frame). The light ones stay as they are.");
    ImGui::SameLine(); if (ImGui::SmallButton(pwPausedAll ? "Resume##pwres" : "Pause all##pwpause")) PwKeyAll();
    Tip(pwPausedAll ? "Brings back what was on before you pressed Pause all." : "Switches everything off now, but remembers what was on. Press again (Resume) to bring it back. The same as the key below.");
}
static void PwOptions() {
    if (ImGui::Checkbox("Show the features and pop-ups icon in the overlay header##pwshow", &Ex.pwIcon)) SaveAllSettings();
    Tip("ON by default. A small icon next to the log icon at the top of the overlay. Grey while no background feature is on; coloured with a number while features work, by the heaviest one. A small white dot on it means some pop-up messages are hidden. Click it for the two lists. Switching it off keeps everything as it is; the same lists are in UPDATES & DIAGNOSTICS > Diagnostics.");
    HotkeyRow("Key: pause / resume all background features", 367, &Ex.procKey, "Unassigned by default. First press: switches everything in this list off and remembers what was on. Second press: brings it back. Works any time, also with the overlay closed.");
    HotkeyRow("Key: mute / unmute the pop-up messages", 369, &Ex.popKey, "Unassigned by default. First press: hides every group of pop-up messages (problems still show) and remembers what was shown. Second press: brings them back. Works any time, also with the overlay closed.");
    HotkeyRow("Key: pause / resume the heavier ones only", 368, &Ex.procHeavyKey, "Unassigned by default. The same, but only for the amber and red ones. Use it to get lag away quickly and keep the light ones running.");
}
static void PwRow(const PwItem& e, bool inTable) {
    const bool on = e.get();
    ImGui::PushID(500 + e.id);
    { const ImVec2 p = ImGui::GetCursorScreenPos(); const float r = ImGui::GetFontSize() * 0.32f; ImDrawList* dl = ImGui::GetWindowDrawList(); const ImVec2 ctr(p.x + r + 2, p.y + ImGui::GetTextLineHeight() * 0.5f);
      if (on) LwDot(dl, ctr, r, LwCostU32(e.cost)); else dl->AddCircle(ctr, r, IM_COL32(150, 150, 150, 200), 14, 1.4f);
      ImGui::Dummy(ImVec2(r * 2 + 4, ImGui::GetTextLineHeight())); Tip(on ? "Working now" : "Off"); }
    if (inTable) ImGui::TableSetColumnIndex(1); else ImGui::SameLine();
    ImGui::TextUnformatted(e.name); if (ImGui::IsItemHovered()) { const PwWhere* w = PwWhereOfFeature(e.id); TipShow("%s\nWhere: %s\n%s\n%s", e.name, w ? PwPath(e.chapter, *w).c_str() : e.chapter, e.note, kLwCostTip[e.cost]); }
    if (inTable) ImGui::TableSetColumnIndex(2); else ImGui::SameLine();
    ImGui::TextColored(LwCostCol(e.cost), "[%s]", kLwCostName[e.cost]); Tip(kLwCostTip[e.cost]);
    if (inTable) { ImGui::TableSetColumnIndex(3); ImGui::TextUnformatted(e.chapter); ImGui::TableSetColumnIndex(4); } else ImGui::SameLine();
    if (ImGui::SmallButton("Go there")) { PwGo(e); if (!inTable) ImGui::CloseCurrentPopup(); }
    if (ImGui::IsItemHovered()) { const PwWhere* w = PwWhereOfFeature(e.id); TipShow("Opens this feature's own tickbox and outlines it for a few seconds.\nWhere: %s", w ? PwPath(e.chapter, *w).c_str() : e.chapter); }
    ImGui::SameLine(); if (ImGui::SmallButton(on ? "Turn off" : "Turn on")) { e.set(!on); PwApplyAndSave(); }
    Tip(on ? "Switches this feature off. Its settings stay." : "Switches this feature on.");
    ImGui::PopID();
}
// ---- the small icon in the overlay header, left of the log icon
static void PwHeaderIcon(float x, float y, float h) {
    const PwCounts c = PwCount();
    ImGui::SameLine(x); ImGui::SetCursorPosY(y);
    const float w = h * 3.0f;
    ImGui::InvisibleButton("##pwicon", ImVec2(w, h));
    const bool hov = ImGui::IsItemHovered(); pwIconMin = ImGui::GetItemRectMin(); pwIconMax = ImGui::GetItemRectMax();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec4 v = c.on == 0 ? ImVec4(0.36f, 0.39f, 0.46f, 1) : ImGui::ColorConvertU32ToFloat4(LwCostU32(c.worst)); if (hov) { v.x = (std::min)(1.0f, v.x * 1.15f + 0.05f); v.y = (std::min)(1.0f, v.y * 1.15f + 0.05f); v.z = (std::min)(1.0f, v.z * 1.15f + 0.05f); }
    dl->AddRectFilled(pwIconMin, pwIconMax, ImGui::ColorConvertFloat4ToU32(v), h * 0.28f);
    const ImU32 ink = c.on == 0 ? IM_COL32(225, 228, 235, 255) : IM_COL32(25, 15, 0, 255);
    { const float tx = pwIconMin.x + h * 0.30f, ty = pwIconMin.y + h * 0.26f, th = h * 0.48f; dl->AddTriangleFilled(ImVec2(tx, ty), ImVec2(tx, ty + th), ImVec2(tx + th * 0.9f, ty + th * 0.5f), ink); }   // a small "play" triangle
    if (popHideMask.load() != 0) dl->AddCircleFilled(ImVec2(pwIconMax.x - h * 0.16f, pwIconMin.y + h * 0.16f), h * 0.11f, IM_COL32(255, 255, 255, 240));   // some pop-up messages are hidden
    char b[12]; if (c.on == 0) std::snprintf(b, sizeof b, "Live"); else std::snprintf(b, sizeof b, "%d", c.on);
    const ImVec2 ts = ImGui::CalcTextSize(b);
    dl->AddText(ImVec2(pwIconMax.x - h * 0.2f - ts.x, pwIconMin.y + (h - ts.y) * 0.5f), c.on == 0 ? IM_COL32(235, 238, 245, 255) : IM_COL32(25, 15, 0, 255), b);
    if (ImGui::IsItemClicked(0)) ImGui::OpenPopup("##pwpop");
    if (ImGui::IsItemClicked(1)) ImGui::OpenPopup("##pwctx");
    if (hov && !ImGui::IsPopupOpen("##pwpop")) {
        std::string t;
        if (c.on == 0) t = "No background feature is working.";
        else { t = std::to_string(c.on) + " of " + std::to_string(c.total) + " background feature(s) working"; int k = 0; std::string names; for (const PwItem& e : PwList()) if (e.get()) { if (k < 5) { if (!names.empty()) names += ", "; names += e.name; } ++k; } t += ": " + names + (k > 5 ? ", ..." : "") + ".\nHeaviest: " + kLwCostName[c.worst] + " (turquoise = light, amber = medium, red = heavy)."; }
        { const PopCounts pc = PopCount(); t += "\nPop-up messages: " + std::to_string(pc.shown) + " of " + std::to_string(pc.total) + " kinds shown" + (popHideMask.load() ? " (some are hidden)" : "") + "."; }
        t += "\nClick for the two lists: what works in the background, and the pop-up messages. Turn any on or off, back to defaults, pause all.\nRight-click: pause / resume all, mute pop-ups, hide this icon.";
        TipShow("%s", t.c_str());
    }
}
static void PwTabFeaturesList() {
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 28.0f);
    ImGui::TextDisabled("These are the things the mod does while you play. Each row is the same tickbox as in its own chapter. Turquoise = light, amber = medium, red = heavy (estimates). If the game lags, switch the amber and red ones off first.");
    ImGui::PopTextWrapPos();
    PwBulkButtons();
    ImGui::Separator();
    for (const PwItem& e : PwList()) PwRow(e, false);
}
static void PwTabPopupsList() {
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 28.0f);
    ImGui::TextDisabled("The messages that show on the game screen. Hide a whole kind of message, or use the switches of the other pop-ups. Problems (a failed save, a game update, an update or setup offer) always show. Messages that are hidden still count here.");
    ImGui::PopTextWrapPos();
    PopBulkButtons();
    ImGui::Separator();
    for (const PopItem& e : PopList()) PopRow(e, false);
}
static void PwPopupBody() {
    const PwCounts c = PwCount(); const PopCounts pc = PopCount();
    if (c.on == 0) ImGui::TextUnformatted("NOTHING WORKS IN THE BACKGROUND"); else ImGui::TextColored(LwCostCol(c.worst), "WORKING IN THE BACKGROUND: %d of %d", c.on, c.total);
    ImGui::SameLine(); ImGui::TextDisabled("   Pop-ups: %d of %d kinds shown%s", pc.shown, pc.total, pc.hiddenMsgs ? (" (" + std::to_string(pc.hiddenMsgs) + " messages hidden so far)").c_str() : "");
    if (ImGui::BeginTabBar("##pwtabs")) {
        if (ImGui::BeginTabItem("Working in the background")) { PwTabFeaturesList(); ImGui::EndTabItem(); }
        if (ImGui::BeginTabItem("Pop-up messages")) { PwTabPopupsList(); ImGui::EndTabItem(); }
        ImGui::EndTabBar();
    }
    ImGui::Separator();
    { const LwCounts lc = LwCount(); if (lc.on == 0) ImGui::TextDisabled("Logs: none running."); else ImGui::TextColored(LwCostCol(lc.worst), "Logs running: %d (see the log icon next to this one)", lc.on); }
    ImGui::Separator();
    PwOptions();
    if (ImGui::SmallButton("Open the Diagnostics list##pwdiag")) { lwGoId = 99; lwGoSection = 5; lwGoTabs[0] = "Diagnostics"; lwGoTabs[1] = lwGoTabs[2] = nullptr; lwGoHeader = "Background features and pop-ups: what is working"; lwGoUntil = GetTickCount64() + 4000; ImGui::CloseCurrentPopup(); }
    Tip("UPDATES & DIAGNOSTICS > Diagnostics > 'Background features and pop-ups': the same two lists as tables.");
    ImGui::SameLine(); if (ImGui::SmallButton("Close##pwclose")) ImGui::CloseCurrentPopup();
}
// drawn once per frame next to the log icon's pop-ups (closes with Esc, the Close button, a click elsewhere and when the overlay closes)
static void PwDrawPopups() {
    ImGui::SetNextWindowPos(ImVec2(pwIconMin.x, pwIconMax.y + 4.0f), ImGuiCond_Appearing);
    if (ImGui::BeginPopup("##pwpop")) { PwPopupBody(); ImGui::EndPopup(); }
    if (ImGui::BeginPopup("##pwctx")) {
        if (ImGui::MenuItem(pwPausedAll ? "Resume (bring back what was on)" : "Pause all background features")) PwKeyAll();
        if (ImGui::MenuItem(popMuted ? "Unmute the pop-up messages" : "Mute the pop-up messages")) PopKeyMute();
        if (ImGui::MenuItem("Hide this icon")) { Ex.pwIcon = false; SaveAllSettings(); Notify("FEATURES ICON HIDDEN", "Bring it back: UPDATES & DIAGNOSTICS > Diagnostics > Background features.", 6); }
        ImGui::EndPopup();
    }
}
// ---- Diagnostics tab section (two tabs, the same as the pop-up of the header icon)
static void DrawProcWatchSection() {
    const PwCounts c = PwCount(); const PopCounts pc = PopCount();
    ImGui::PushID("pwsec");
    const std::string title = std::string("Background features and pop-ups: what is working") + (c.on ? " (" + std::to_string(c.on) + ")" : std::string()) + "###pwhead";
    const bool open = ImGui::CollapsingHeader(title.c_str());
    if (lwGoId == 99 && lwGoHeader && LwSame("Background features and pop-ups: what is working", lwGoHeader)) { ImGui::SetScrollHereY(0.15f); lwGoId = -1; }
    if (c.on) { const ImVec2 mn = ImGui::GetItemRectMin(), mx = ImGui::GetItemRectMax(); const float fs = ImGui::GetFontSize(); LwDot(ImGui::GetWindowDrawList(), ImVec2(mx.x - fs * 1.2f, (mn.y + mx.y) * 0.5f), fs * 0.34f, LwCostU32(c.worst)); }
    Tip("Everything the mod does in the background while you play, and every pop-up message, in one place. Tab 1: what works now, how heavy it is (turquoise light, amber medium, red heavy) and buttons to turn them on or off. Tab 2: hide whole kinds of pop-up messages and use the other pop-up switches. Closed until you open it; the dot on this bar shows something works in the background. The same lists are behind the small icon in the overlay header.");
    if (!open) { ImGui::PopID(); return; }
    ImGui::PushTextWrapPos(0);
    ImGui::TextDisabled("Each row is the same tickbox as in its own chapter, so nothing here is a second setting. The load colours are estimates, not measurements. Logs have their own list just below.");
    ImGui::PopTextWrapPos();
    if (ImGui::BeginTabBar("##pwsectabs")) {
        if (ImGui::BeginTabItem("Working in the background")) {
            PwBulkButtons();
            if (ImGui::BeginTable("pwtable", 5, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_ScrollX)) {
                ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, ImGui::GetFontSize() * 1.6f);
                ImGui::TableSetupColumn("Feature"); ImGui::TableSetupColumn("Load"); ImGui::TableSetupColumn("Where"); ImGui::TableSetupColumn("");
                ImGui::TableHeadersRow();
                for (const PwItem& e : PwList()) { ImGui::TableNextRow(); ImGui::TableSetColumnIndex(0); PwRow(e, true); }
                ImGui::EndTable();
            }
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Pop-up messages")) {
            ImGui::TextDisabled("%d of %d kinds shown. Problems (a failed save, a game update, an update or setup offer) always show.", pc.shown, pc.total);
            PopBulkButtons();
            if (ImGui::BeginTable("poptable", 5, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_ScrollX)) {
                ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, ImGui::GetFontSize() * 1.6f);
                ImGui::TableSetupColumn("Message"); ImGui::TableSetupColumn("Hidden so far"); ImGui::TableSetupColumn("Where"); ImGui::TableSetupColumn("");
                ImGui::TableHeadersRow();
                for (const PopItem& e : PopList()) { ImGui::TableNextRow(); ImGui::TableSetColumnIndex(0); PopRow(e, true); }
                ImGui::EndTable();
            }
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
    PwOptions();
    ImGui::PopID();
}
static std::string PwSummaryText() {
    const PwCounts c = PwCount(); std::string names; for (const PwItem& e : PwList()) if (e.get()) { if (!names.empty()) names += ", "; names += e.name; }
    return std::string("Background features: ") + std::to_string(c.on) + " of " + std::to_string(c.total) + " working" + (c.on ? " (" + names + ")" : std::string()) + ", header icon " + (Ex.pwIcon ? "shown" : "hidden") + (pwPausedAll ? ", PAUSED by the key" : "") + ". Pop-up messages: " + [] { const PopCounts pc = PopCount(); std::string r = std::to_string(pc.shown) + " of " + std::to_string(pc.total) + " kinds shown"; for (int g = 0; g < kPopGroups; ++g) if (popHideMask.load() & (1u << g)) r += ", hidden: " + std::string(kPopGroupName[g]) + " (" + std::to_string(popHiddenN[g].load()) + " messages)"; if (popMuted) r += ", MUTED by the key"; return r; }();
}
