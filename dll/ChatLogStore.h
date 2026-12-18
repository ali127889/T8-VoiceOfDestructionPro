// Text chat: where the chats are saved, "Save now", backup (export / import) and the problem list. Included from ExtrasUI.h after the file chooser (PickAsync).
// Everything slow (reading, writing, copying) runs on helper threads; the buttons here only start them.
static void ClPickDone() {   // the answer of the folder / export / import window
    const int st = pickState.load(); if ((st != 2 && st != 3) || pickKind < 40 || pickKind > 43) return;
    std::wstring chosen; { std::lock_guard lock(pickMutex); chosen = pickResult; } const int kind = pickKind; pickState = 0; if (st != 2 || chosen.empty()) return;
    if (kind == 40) {
        std::string why; if (ClSwitchDir(Utf8(chosen), why)) { SaveAllSettings(); ClIoSay("The chats are now saved in the new folder. Your old chat files stay in the old folder as a backup (delete them yourself when you like)."); } else ClIoSay(why);
    } else if (kind == 41 || kind == 43) {
        if (!clIoBusy.exchange(true)) { ClIoSay("Exporting..."); std::thread(ClExportThread, chosen, kind == 43).detach(); } else ClIoSay("Wait until the other export or import has finished.");
    } else if (kind == 42) {
        if (!clIoBusy.exchange(true)) { ClIoSay("Importing..."); std::thread(ClImportThread, chosen).detach(); } else ClIoSay("Wait until the other export or import has finished.");
    }
}
static void ClStorageBlock() {
    ImGui::PushID("clstore");
    const std::string shownPath = Ex.streamer ? std::string("(hidden while streamer mode is on)") : Utf8(ClDir());
    ImGui::TextWrapped("Chat folder: %s", shownPath.c_str());
    Tip("Where your saved text chats are kept: one small file per player (.t8chat). By default this is the 'chatlogs' folder next to your match history.\n"
        "Use 'Choose folder' to keep them somewhere else (for example a synced or backed-up folder).");
    const bool busy = clIoBusy.load() || pickState.load() == 1;
    ImGui::BeginDisabled(busy);
    if (ImGui::Button("Choose folder...")) PickAsync(40, ClDir());
    Tip("Pick another folder for the saved chats. Every chat is written there again (a few per frame, in the background), chats already in that folder are added without doubling, and your old files stay where they were as a backup.");
    ImGui::SameLine();
    ImGui::BeginDisabled(Ex.clDir.empty());
    if (ImGui::Button("Use default folder")) { std::string why; if (ClSwitchDir(std::string(), why)) { SaveAllSettings(); ClIoSay("The chats are back in the default folder. The files in your own folder stay there as a backup."); } else ClIoSay(why); }
    Tip("Go back to the default folder (next to the match history). Same safe copy as 'Choose folder'.");
    ImGui::EndDisabled();
    ImGui::SameLine();
    if (ImGui::Button("Open folder")) { const std::wstring d = ClDir(); if (!d.empty()) { std::error_code ec; std::filesystem::create_directories(std::filesystem::path(d), ec); ShellExecuteW(nullptr, L"open", d.c_str(), nullptr, nullptr, SW_SHOWNORMAL); } }
    Tip("Opens the chat folder in Windows Explorer.");
    ImGui::SameLine(); if (ImGui::Button("Save now")) clForce = true;
    Tip("Writes every chat that is waiting to the files right now (in the background; the game does not wait). This normally happens by itself a few seconds after the talk stops, and when the game closes.");
    if (ImGui::Button("Export all chats...")) { pickDefaultName = L"t8_text_chats_backup.t8chats"; PickAsync(41, ClDir()); }
    Tip("Saves ALL your chats into one backup file (.t8chats). Use it to back up or move your chats to another computer. 'Import chats' reads it again.");
    ImGui::SameLine(); if (ImGui::Button("Export as readable text...")) { pickDefaultName = L"t8_text_chats.txt"; PickAsync(43, ClDir()); }
    Tip("Writes all chats as a plain text file you can open in Notepad: one block per player, one line per message, with the date and time. It uses the real names (also in streamer mode), so check before you share it. It cannot be imported again.");
    ImGui::SameLine(); if (ImGui::Button("Import chats...")) PickAsync(42, ClDir());
    Tip("Reads a backup (.t8chats) made by this mod, or one chat file (.t8chat), and ADDS it to your chats. Messages you already have are skipped, so importing the same file twice changes nothing. Your limits (words per player, players kept) still apply.");
    ImGui::EndDisabled();
    if (clLastSavedUnix) ImGui::TextDisabled("Last saved at %s%s.", ClStampText(clLastSavedUnix).c_str() + 11, ClQueueIdle() ? "" : " (writing now...)"); else ImGui::TextDisabled("Nothing saved yet in this game session.");
    { const std::string st = ClIoGet(); if (!st.empty()) ImGui::TextWrapped("%s", st.c_str()); }
    const int errs = clErrCount.load();
    if (errs > 0) {
        ImGui::TextColored(ImVec4(1.0f, 0.7f, 0.3f, 1.0f), "%d problem(s) while saving, reading, exporting or importing chats. Last: %s", errs, ClErrLast().c_str());
        if (ImGui::SmallButton("Open the problem log")) { const std::wstring f = (SettingsDir() / L"t8chat_errors.log").wstring(); ShellExecuteW(nullptr, L"open", f.c_str(), nullptr, nullptr, SW_SHOWNORMAL); }
        Tip("Opens t8chat_errors.log. It only holds short messages about what failed (never names or messages) and is part of the diagnostics zip.");
        ImGui::SameLine(); if (ImGui::SmallButton("Clear this warning")) { clErrCount = 0; std::lock_guard<std::mutex> lk(clErrMx); clErrLast.clear(); }
        Tip("Hides this warning. The problem log file keeps its lines.");
    } else ImGui::TextDisabled("No saving problems in this game session.");
    ImGui::PopID();
}
