// RESET SETTINGS TO DEFAULTS (v0.68_175): tick what to put back to the out-of-the-box state, live (no restart), with an undo.
// Shown on MASTER SAVE and on UPDATES & DIAGNOSTICS > Diagnostics (one set of variables, so both places always agree).
// How it works: every saved setting is one "VoiceChat.x_something" line. A group removes its lines and the normal loader then falls back to each line's built-in default.
// Never touched: the CONSOLE, match history, saved chats, logs, screenshots, movesets, browser logins, the blocked-players list and the update address.
// No std headers are included here (this file is included inside namespace menu).
static constexpr int kRsN = 18;
static const char* const kRsLabel[kRsN] = {
    "Hotkeys (every key I assigned)", "Log files: which logs are on or off", "Folders I picked (logs, history, screenshots, game data...)", "Overlay look, sizes and window layout",
    "Voice chat, microphone and input displays", "Text chat: box, word filter, saving options", "Camera settings", "Graphics effects settings", "Moveset selector settings",
    "Matches & history settings", "Tournament tools settings", "Network, Windows, Research Lab and other options", "Warnings and notices I already dismissed", "My saved presets and quick slots (also the Master save file)", "Training (frame data): look, numbers, hit rings, middle numbers",
    "Stage looks (my looks, learned stage numbers)",
    "Hit effects (the HIT EFFECTS chapter: switch, pictures, look)",
    "HUD elements (the HUD ELEMENTS chapter: switch, choices, your presets, free names)"
};
static const char* const kRsTip[kRsN] = {
    "Every hotkey you set anywhere: voice mute, text chat, camera, graphics, moveset, matches, tournament, logs, Research Lab. They go back to how a new user has them: unassigned, except the menu key (F1) and the chat key.",
    "Every log switch goes back to out of the box: the log files are OFF; the header log icon, the black box and the start-up notice are ON. Log files that were already written are not deleted.",
    "The folders you chose for logs, history, chats, screenshots, tournament data, moveset library and game data, and the Master save file location. They go back to the mod's own folder. Nothing inside those folders is moved or deleted.",
    "Colour scheme, menu size, transparency, pop-up corner and time, icon and box positions, remembered window size, table height and column choices, reopen-on-last-page memory, fonts, streamer mode.",
    "Voice on/off, mute, microphone gain, voice effects, equaliser, push to talk, latency options, the microphone and speaker you chose, speaking tiles, input display, opponent messages, lobby range. Still compatible with the original voice protocol.",
    "The live chat box (look, position, time), the word filter incl. your own words and per-player lists, and the chat saving options. Saved chats are NOT deleted.",
    "Everything on the Camera tab: cameras in use, look, limits, sharing, prompts, camera previews. Your camera preset files are NOT deleted.",
    "Every graphics effect and its sliders, guides, FPS display and screenshot options. Your screenshots are NOT deleted.",
    "Moveset selector options: character change choices, Mokujin pool, remember options, badge, timing. Your moveset library is NOT deleted.",
    "Matches & history options (overlays, results rules, Research Lab link, keep limits). Your match history list is NOT deleted.",
    "Tournament tools options: scoreboard look, names under the life bars, timer, series, notes box. Your tournament files are NOT deleted.",
    "Network tab, Windows chapter, Research Lab options and every other option that is not in a group above.",
    "'Don't warn me again', 'already told' and skipped-update memories. Tick this to see first-time warnings and notices again.",
    "Voice and diagnostic quick slots and named preset-bar entries. The Master save file in the mod's own folder is renamed to voice_master_save_before_reset.ini (kept, not deleted). A file you picked yourself is left alone. OFF by default.",
    "Everything on the TRAINING chapter: the frame data switch, the look of the flying numbers, hit rings, throw break timeline, the big numbers in the middle (and the detail list), the opponent options. Your hotkeys are not touched here (hotkeys are in their own group).",
    "Every look you made in the STAGE EDITOR chapter, the stage numbers the mod learned by playing, and the stage names you typed. The other STAGE EDITOR settings (switch, prompt, keys) are reset with the Graphics effects group. Tick this only if you really want to delete your looks.",
    "Everything on the HIT EFFECTS chapter: the master switch (back to OFF), the pictures for each event, size, place, movement, timing and the log tickbox. Your hotkeys are not touched here.",
    "Everything on the HUD ELEMENTS chapter: the switch, what is hidden for whom, your own presets and the names you typed. Nothing in the game is changed: the parts show again at once."
};

static bool RsTokLog(const std::string& t) { if (t == "log") return true; if (t.size() > 3 && t.compare(0, 3, "log") == 0) { for (size_t i = 3; i < t.size(); ++i) if (t[i] < '0' || t[i] > '9') return false; return true; } return false; }
static int RsGroupOf(const std::string& full) {   // -1 = never touched
    const auto dot = full.find('.'); if (dot == std::string::npos) return -1;
    { const std::string sec = full.substr(0, dot); if (sec == "FrameAdvantageHints" || sec == "HitRings") return 14; if (sec == "HitEffects") return 16; }   // the TRAINING chapter (its own group since v0.68_216)
    if (full.compare(0, dot, "VoiceChat") != 0) return -1;
    const std::string k = full.substr(dot + 1);
    const auto starts = [&](const char* p) { return k.rfind(p, 0) == 0; };
    if (k == "update_check_url" || k == "update_page_url" || k == "x_share_blocked" || k == "x_game_stamp" || starts("x_mh_rounds_") || starts("x_tt_live") || starts("x_mh_live") || k == "x_tt_over" || k == "x_tt_picks" || k == "microphone_test") return -1;
    std::vector<std::string> tok; { std::string cur; for (char c : k) { if (c == '_') { tok.push_back(cur); cur.clear(); } else cur += c; } tok.push_back(cur); }
    bool hot = false, lg = false; for (const auto& t : tok) { if (t == "key" || t == "hotkey" || t.rfind("pkey", 0) == 0) hot = true; if (RsTokLog(t)) lg = true; }
    if (hot) return 0;
    if ((k.size() > 4 && k.compare(k.size() - 4, 4, "_dir") == 0) || k == "x_master_file") return 2;
    if (lg || starts("x_lw_") || k == "x_bb_on" || k == "x_chatlog_on" || k == "x_chatlog_console" || k == "x_chatlog_diag" || k == "x_diag_slow" || k == "x_diag_input" || k == "x_mh_lab_record" || k == "debug_log") return 1;
    if (k == "x_off_warned" || k == "x_watch_warned" || k == "x_mvs_ack" || k == "x_update_skip") return 12;
    if (starts("voice_slot_") || starts("diag_slot_") || starts("x_mode_")) return 13;
    if (starts("x_hud_")) return 17;   // HUD ELEMENTS chapter (own group; its keys and log switch are in the groups above)
    if (starts("x_cam")) return 6;
    if (k == "x_stl_data" || k == "x_stl_map" || k == "x_stl_seen") return 15;   // my stage looks (own group)
    if (starts("x_stl")) return 7;
    if (starts("x_gfx")) return 7;
    if (starts("x_mvs")) return 8;
    if (starts("x_mh_")) return 9;
    if (starts("x_tt_")) return 10;
    if (starts("x_chat") || starts("x_cf_") || starts("x_text_")) return 5;
    static const char* const look[] = {"ui_theme_v2", "menu_scale_percent", "overlay_scale_percent", "menu_transparency_percent_v2", "notify_voice", "notify_corner", "notify_seconds", "notify_transparency_percent", "matchup_icon", "matchup_icon_x_percent",
        "matchup_icon_y_percent_v2", "early_icon_x_percent", "early_icon_y_percent", "preview_side", "swap_tile_sides_v3", "tile_x", "tile_y", "x_tbl_h", "x_pin_header", "x_save_notice", "x_master_zoom", "x_streamer"};
    for (const char* l : look) if (k == l) return 3;
    if (starts("x_win_") || starts("x_part_") || starts("x_ov_") || starts("x_last_") || starts("x_remember") || starts("x_live_") || starts("x_tile_")) return 3;
    if (k.rfind("x_", 0) != 0 || starts("x_voice_memory") || starts("x_opp_") || starts("x_input_") || starts("x_speak_") || starts("x_lounge_") || starts("x_mic_") || starts("x_lobby_")) return 4;
    return 11;
}

static bool rsInit = false, rsAsk = false, rsPick[kRsN]{}, rsHaveUndo = false; static int rsCnt[kRsN]{}; static bool rsMasterFile = false; static uint64_t rsCountAt = 0, rsUndoAt = 0;
static std::string rsStatus; static std::vector<std::pair<std::string, std::string>> rsUndo;
static bool rsHov[kRsN]{}; static int rsListG = -1; static std::vector<std::pair<std::string, std::string>> rsListRows;   // the pop-up list behind "N saved setting(s)"
static void RsFillList(int g) {
    rsListG = g; rsListRows.clear();
    if (!kv::userSettings) return;
    for (const auto& key : kv::userSettings->GetKeys()) {
        if (RsGroupOf(key) != g || rsListRows.size() >= 800) continue;
        const auto dot = key.find('.'); std::string v = kv::userSettings->GetValue(key.substr(dot + 1), key.substr(0, dot));
        for (char& c : v) if (static_cast<unsigned char>(c) < 32) c = ' ';
        if (v.size() > 40) { v.resize(40); v += "..."; }
        rsListRows.emplace_back(key.substr(dot + 1), v);
    }
}
static std::filesystem::path RsUndoPath() { return SettingsDir() / "voice_reset_undo.txt"; }
static std::filesystem::path RsMasterDefault() { return SettingsDir() / "voice_master_save.ini"; }
static void RsCount() {
    for (int& c : rsCnt) c = 0;
    if (kv::userSettings) for (const auto& key : kv::userSettings->GetKeys()) { const int g = RsGroupOf(key); if (g >= 0) ++rsCnt[g]; }
    std::error_code ec; rsMasterFile = std::filesystem::exists(RsMasterDefault(), ec);
}
static std::string RsClean(std::string v) { for (char& c : v) if (c == '\t' || c == '\r' || c == '\n') c = ' '; return v; }
static void RsReloadEverything() { LoadSettings(); SaveAllSettings(); ExtrasApplyRuntime(); msDirty = true; rsCountAt = 0; }
static void RsDoReset() {
    if (!kv::userSettings) { rsStatus = "No settings file is loaded, nothing was changed."; return; }
    FlushSettings(); SaveSettings(false);   // the file and the list now hold exactly what is on screen, so the undo copy is exact
    std::vector<std::string> keys; std::vector<std::pair<std::string, std::string>> removed;
    for (const auto& key : kv::userSettings->GetKeys()) { const int g = RsGroupOf(key); if (g >= 0 && rsPick[g]) { keys.push_back(key); const auto dot = key.find('.'); removed.emplace_back(key, kv::userSettings->GetValue(key.substr(dot + 1), key.substr(0, dot))); } }
    int fileMoved = 0;
    if (rsPick[13] && !(!Ex.masterFile.empty() && !rsPick[2])) {   // only the default Master save file in the mod's own folder; a file you picked yourself stays (unless its location is reset too)
        std::error_code ec; const auto src = RsMasterDefault(), dst = SettingsDir() / "voice_master_save_before_reset.ini";
        if (std::filesystem::exists(src, ec)) { std::filesystem::remove(dst, ec); std::error_code e2; std::filesystem::rename(src, dst, e2); if (!e2) fileMoved = 1; }
    }
    if (keys.empty() && !fileMoved) { rsStatus = "Nothing to reset in the ticked groups."; return; }
    { std::string out; for (const auto& [k, v] : removed) out += k + "\t" + RsClean(v) + "\n"; std::ofstream f(RsUndoPath(), std::ios::binary); if (f) f.write(out.data(), static_cast<std::streamsize>(out.size())); }   // survives a restart
    rsUndo = removed;
    const size_t n = kv::userSettings->RemoveMany(keys);
    RsReloadEverything();
    rsHaveUndo = true; rsUndoAt = 0;
    rsStatus = "Done: " + std::to_string(n) + " setting(s) are back to their defaults, live" + (fileMoved ? "; the Master save file was renamed to voice_master_save_before_reset.ini" : "") + ". Press 'Undo last reset' to bring them back.";
    if (noSettingsSave.load()) rsStatus += " Saving is off this game session (you deleted the settings file), so nothing is written to disk until the next start.";
    Notify("SETTINGS RESET", "The ticked groups are back to their defaults.", 5);
    BbAdd("settings reset to defaults: %d setting(s)", static_cast<int>(n));
}
static void RsUndoNow() {
    std::vector<std::pair<std::string, std::string>> list = rsUndo;
    if (list.empty()) {
        std::error_code ec; const auto sz = std::filesystem::file_size(RsUndoPath(), ec);
        if (ec || sz > 3u * 1024 * 1024) { rsStatus = "There is nothing to undo."; return; }
        std::ifstream in(RsUndoPath(), std::ios::binary); std::string line;
        while (in && std::getline(in, line) && list.size() < 4000) { while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) line.pop_back(); const auto t = line.find('\t'); if (t == std::string::npos || t < 3) continue; list.emplace_back(line.substr(0, t), line.substr(t + 1)); }
    }
    int n = 0;
    for (const auto& [full, val] : list) { if (!MsKeyOk(full) || RsGroupOf(full) < 0) continue; const auto dot = full.find('.'); setKey(full.substr(0, dot), full.substr(dot + 1), val); ++n; }
    if (!n) { rsStatus = "There is nothing to undo."; return; }
    { std::error_code ec; const auto bak = SettingsDir() / "voice_master_save_before_reset.ini"; if (std::filesystem::exists(bak, ec) && !std::filesystem::exists(RsMasterDefault(), ec)) std::filesystem::rename(bak, RsMasterDefault(), ec); }
    RsReloadEverything();
    rsUndo.clear(); { std::error_code ec; std::filesystem::remove(RsUndoPath(), ec); } rsHaveUndo = false;
    rsStatus = "Undone: " + std::to_string(n) + " setting(s) are back as they were before the reset.";
    Notify("RESET UNDONE", "Your settings are back as they were.", 4);
    BbAdd("settings reset undone: %d setting(s)", n);
}
static void DrawResetSection() {
    if (!ImGui::CollapsingHeader("Reset settings to defaults (choose what)##rsdef")) return;
    Tip("Puts the ticked groups of settings back to how a brand-new user has them, right now (no restart). Your match history, saved chats, logs, screenshots and movesets are never touched. You can undo it.");
    if (!rsInit) { for (int i = 0; i < kRsN; ++i) rsPick[i] = (i != 13 && i != 15); rsInit = true; }
    const uint64_t now = GetTickCount64();
    if (now >= rsCountAt) { RsCount(); rsCountAt = now + 3000; }
    if (now >= rsUndoAt) { rsUndoAt = now + 2000; std::error_code ec; rsHaveUndo = !rsUndo.empty() || std::filesystem::exists(RsUndoPath(), ec); }
    ImGui::TextWrapped("Tick what to put back to its default. Then press the button. It happens straight away, so you can look at the overlay like a first-time user, and press 'Undo last reset' to go back to your own settings.");
    ImGui::TextDisabled("Never touched: match history, saved chats, logs, screenshots, movesets, browser logins, blocked players and the CONSOLE.");
    if (ImGui::Button("Tick all except my presets and stage looks##rsall")) { for (int i = 0; i < kRsN; ++i) rsPick[i] = (i != 13 && i != 15); }
    Tip("Ticks every group except 'My saved presets and quick slots'.");
    ImGui::SameLine(); if (ImGui::Button("Tick all##rsall2")) { for (bool& b : rsPick) b = true; }
    Tip("Ticks every group, including your saved presets and quick slots.");
    ImGui::SameLine(); if (ImGui::Button("Tick none##rsnone")) { for (bool& b : rsPick) b = false; }
    Tip("Unticks everything.");
    bool any = false;
    for (int g = 0; g < kRsN; ++g) {
        ImGui::Checkbox((std::string(kRsLabel[g]) + "##rsg" + std::to_string(g)).c_str(), &rsPick[g]);
        Tip(kRsTip[g]);
        ImGui::SameLine();
        if (rsCnt[g] == 0 && !(g == 13 && rsMasterFile)) ImGui::TextDisabled("nothing saved");
        else {   // grey text that brightens a little on hover; a click lists what would be removed (no box, no frame)
            const std::string txt = std::to_string(rsCnt[g]) + " saved setting(s)" + ((g == 13 && rsMasterFile) ? " + Master save file" : "");
            ImVec4 c = ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled); const ImVec4 t = ImGui::GetStyleColorVec4(ImGuiCol_Text);
            if (rsHov[g] || (rsListG == g && ImGui::IsPopupOpen("rslist"))) { c.x += (t.x - c.x) * 0.65f; c.y += (t.y - c.y) * 0.65f; c.z += (t.z - c.z) * 0.65f; }
            ImGui::PushStyleColor(ImGuiCol_Text, c); ImGui::TextUnformatted(txt.c_str()); ImGui::PopStyleColor();
            rsHov[g] = ImGui::IsItemHovered();
            if (rsHov[g]) { ImGui::SetMouseCursor(ImGuiMouseCursor_Hand); Tip("Click to see which saved settings this group would remove if you reset it. Nothing is changed by looking."); }
            if (ImGui::IsItemClicked(0)) { RsFillList(g); ImGui::OpenPopup("rslist"); }
        }
        if (rsPick[g]) any = true;
    }
    ImGui::BeginDisabled(!any);
    if (ImGui::Button("Reset the ticked groups to defaults...##rsgo")) rsAsk = true;
    ImGui::EndDisabled();
    Tip(any ? "Opens a window that lists what will be reset. Nothing changes until you say yes there." : "Tick at least one group first.");
    ImGui::SameLine();
    ImGui::BeginDisabled(!rsHaveUndo);
    if (ImGui::Button("Undo last reset##rsundo")) RsUndoNow();
    ImGui::EndDisabled();
    Tip("Puts back exactly the settings the last reset removed (it also works after a restart of the game). Settings you changed after the reset, in other places, stay as they are.");
    if (!rsStatus.empty()) ImGui::TextWrapped("%s", rsStatus.c_str());
    if (ImGui::BeginPopup("rslist")) {   // closes by clicking anywhere else, Esc, or the Close button
        const float fs = ImGui::GetFontSize();
        if (rsListG >= 0 && rsListG < kRsN) ImGui::TextUnformatted(kRsLabel[rsListG]);
        ImGui::TextDisabled("These %d saved setting(s) go back to their default if you reset this group. Shown as: file name = value now.", static_cast<int>(rsListRows.size()));
        ImGui::BeginChild("##rslistc", ImVec2(fs * 34.0f, fs * 14.0f), true);
        for (const auto& [name, val] : rsListRows) { ImGui::TextUnformatted(name.c_str()); ImGui::SameLine(); ImGui::TextDisabled("= %s", val.c_str()); }
        if (rsListRows.empty()) ImGui::TextDisabled("No saved settings in this group.");
        ImGui::EndChild();
        if (rsListG == 13 && rsMasterFile) ImGui::TextDisabled("Also: the Master save file (voice_master_save.ini) would be renamed and kept, not deleted.");
        if (ImGui::Button("Close##rslc")) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
    if (rsAsk) { ImGui::OpenPopup("Reset settings to defaults?##rsconfirm"); rsAsk = false; }
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    bool open = true;
    if (ImGui::BeginPopupModal("Reset settings to defaults?##rsconfirm", &open, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::PushTextWrapPos(ImGui::GetFontSize() * 32.0f);
        ImGui::TextUnformatted("These groups will go back to their defaults, right now:");
        for (int g = 0; g < kRsN; ++g) if (rsPick[g]) ImGui::BulletText("%s (%d)", kRsLabel[g], rsCnt[g]);
        ImGui::Spacing();
        ImGui::TextUnformatted("Match history, saved chats, logs, screenshots and movesets are not touched. You can press 'Undo last reset' afterwards.");
        ImGui::TextDisabled("Esc, the cross, Cancel and the overlay key all just close this window and change nothing.");
        ImGui::PopTextWrapPos();
        ImGui::Spacing();
        if (ImGui::Button("Yes, reset them now##rsy")) { RsDoReset(); ImGui::CloseCurrentPopup(); }
        ImGui::SameLine(); if (ImGui::Button("Cancel##rsc")) ImGui::CloseCurrentPopup();
        if (ImGui::IsKeyPressed(ImGuiKey_Escape)) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
}
