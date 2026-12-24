// HIT EFFECTS chapter (v0.68_251): pictures and sounds for hits, blocks, counter hits, throws, combo hits, launchers, wall hits and more, with the user's own
// pictures and sounds. Its own master switches (OFF by default). It does not use the frame data switch, frame numbers or frame advantage.
// Included INSIDE namespace menu after the helpers it uses (Tip, OvRSlider, HotkeyRow, GfxResetButton, LwHere, LwBarDot) and after HitFxCore.h / HitFxSound.h / HitFxPics.h.
// No std headers are included here.
static bool hfKeep = false; static double hfNext = 0; static int hfStep = 0;   // the "keep showing previews" state: one set for the whole chapter (every tickbox of it is the same switch)
static const char* HfPickName(int v, const std::string& nm, char* buf, size_t n) {
    if (v == -2) return "None (no picture)"; if (v == -1) return "Random from the ticked ones";
    if (v == hitfx::kCustom) { std::snprintf(buf, n, "%s%s", nm.c_str(), hitfx::CustomIndex(nm) >= 0 ? "" : "  (file not found)"); return buf; }
    std::snprintf(buf, n, "%s", emoji::kInfo[std::clamp(v, 0, emoji::kCount - 1)].name); return buf;
}
static void HfEmojiIcon(int id, float h) {   // a small picture drawn next to a name
    const ImVec2 p = ImGui::GetCursorScreenPos(); ImGui::Dummy(ImVec2(h, h));
    if (id >= 0 && id < emoji::kCount) emoji::Draw(ImGui::GetWindowDrawList(), id, ImVec2(p.x + h * 0.5f, p.y + h * 0.5f), h * 0.46f, 1.0f);
}
static void HfThumb(int idx, float h) {   // one of the user's own pictures, small
    const ImVec2 p = ImGui::GetCursorScreenPos(); ImGui::Dummy(ImVec2(h, h));
    if (idx < 0 || idx >= static_cast<int>(hitfx::pics.size())) return; const auto& pi = hitfx::pics[idx];
    ImDrawList* dl = ImGui::GetWindowDrawList();
    if (!pi.ok || !hitfx::atlasId || pi.w < 1 || pi.h < 1) { dl->AddRect(p, ImVec2(p.x + h, p.y + h), IM_COL32(150, 150, 150, 160)); return; }
    const float mx = static_cast<float>((std::max)(pi.w, pi.h)), hw = h * 0.5f * pi.w / mx, hh = h * 0.5f * pi.h / mx;
    const float cx0 = static_cast<float>((idx % 8) * hitfx::kCell), cy0 = static_cast<float>((idx / 8) * hitfx::kCell), ox = (hitfx::kCell - pi.w) * 0.5f, oy = (hitfx::kCell - pi.h) * 0.5f;
    dl->AddImage(hitfx::atlasId, ImVec2(p.x + h * 0.5f - hw, p.y + h * 0.5f - hh), ImVec2(p.x + h * 0.5f + hw, p.y + h * 0.5f + hh), ImVec2((cx0 + ox) / hitfx::kAtlas, (cy0 + oy) / hitfx::kAtlas), ImVec2((cx0 + ox + pi.w) / hitfx::kAtlas, (cy0 + oy + pi.h) / hitfx::kAtlas));
}
static void HfKeepBox(const char* id) {   // the same "keep showing" switch everywhere it appears
    ImGui::Checkbox((std::string("Keep showing previews while this menu is open##hfk") + id).c_str(), &hfKeep);
    Tip("Shows one preview after the other (pictures, and sounds when the sounds are on) until you untick it or close the menu. It is the same switch in every part of this chapter.");
}
static int hfDelWhich = -1, hfDelMode = 0; static std::string hfDelName;   // the "move to the Recycle Bin?" question: which folder, one file / all / only the unusable ones
static int hfRenWhich = -1; static std::string hfRenOld; static char hfRenBuf[200];   // the "rename" window
static void HfForget(int which, const std::string& nm) {   // nothing may keep pointing at a file that is gone
    auto& c = hitfx::cfg; for (int t = 0; t < 2; ++t) for (int e = 0; e < hitfx::kEv; ++e) { if (which == 0 && c.pick[t][e] == hitfx::kCustom && c.pickName[t][e] == nm) { c.pick[t][e] = -1; c.pickName[t][e].clear(); } if (which == 1 && c.sndPick[t][e] == hitfx::kCustom && c.sndName[t][e] == nm) { c.sndPick[t][e] = hitfx::kSndDefault[e]; c.sndName[t][e].clear(); } }
    if (which == 0) c.picSet.erase(nm); else c.sndSet.erase(nm);
}
static void HfRenameRefs(int which, const std::string& o, const std::string& n) {   // a renamed file keeps its size, volume and event choices
    auto& c = hitfx::cfg; for (int t = 0; t < 2; ++t) for (int e = 0; e < hitfx::kEv; ++e) { if (which == 0 && c.pickName[t][e] == o) c.pickName[t][e] = n; if (which == 1 && c.sndName[t][e] == o) c.sndName[t][e] = n; }
    if (which == 0) { auto it = c.picSet.find(o); if (it != c.picSet.end()) { c.picSet[n] = it->second; c.picSet.erase(o); } } else { auto it = c.sndSet.find(o); if (it != c.sndSet.end()) { c.sndSet[n] = it->second; c.sndSet.erase(o); } }
}
static void HfFileMenuAsk(int which, int mode, const std::string& nm) { hfDelWhich = which; hfDelMode = mode; hfDelName = nm; }
static void HfFileDialogs() {   // drawn once per page: the delete question and the rename window (the files go to the Recycle Bin, so they can be taken back)
    if (hfDelWhich >= 0) { ImGui::OpenPopup("Delete?##hfdel"); }
    if (ImGui::BeginPopupModal("Delete?##hfdel", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        const int w = hfDelWhich < 0 ? 0 : hfDelWhich; const char* what = w ? "sound" : "picture"; std::vector<std::string> names;
        { std::lock_guard<std::mutex> lk(hitfx::dataMx); if (w) { for (const auto& x : hitfx::snds) if (hfDelMode == 0 ? x.name == hfDelName : hfDelMode == 1 || !x.ok) names.push_back(x.name); } else { for (const auto& x : hitfx::pics) if (hfDelMode == 0 ? x.name == hfDelName : hfDelMode == 1 || !x.ok) names.push_back(x.name); } }
        if (hfDelMode == 0 && names.size() == 1) ImGui::TextWrapped("Move this %s to the Recycle Bin?\n\n%s", what, names[0].c_str());
        else ImGui::TextWrapped("Move %d %s file(s) to the Recycle Bin?%s", static_cast<int>(names.size()), what, hfDelMode == 2 ? "  (only the ones that cannot be used)" : "");
        ImGui::TextDisabled("They are not erased for good: you can take them back from the Recycle Bin.");
        ImGui::Spacing();
        if (ImGui::Button("Yes, move to the Recycle Bin##hfdy") && !names.empty()) { int bad = 0; for (const auto& n : names) { if (HfDeleteFile(w, n)) HfForget(w, n); else ++bad; } hfRescan = true; hfWanted = true; SaveAllSettings(); hfNote = bad ? std::to_string(bad) + " file(s) could not be moved." : std::string(); hfDelWhich = -1; ImGui::CloseCurrentPopup(); }
        ImGui::SameLine(); if (ImGui::Button("No, keep it##hfdn") || ImGui::IsKeyPressed(ImGuiKey_Escape)) { hfDelWhich = -1; ImGui::CloseCurrentPopup(); }
        ImGui::EndPopup();
    }
    if (hfRenWhich >= 0) { ImGui::OpenPopup("Rename##hfren"); }
    if (ImGui::BeginPopupModal("Rename##hfren", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextWrapped("New name for:  %s", hfRenOld.c_str()); ImGui::TextDisabled("The ending (.png, .wav ...) stays. Its size, volume and events stay with it.");
        ImGui::SetNextItemWidth(ImGui::GetFontSize() * 24.0f); ImGui::InputText("##hfrenin", hfRenBuf, sizeof hfRenBuf);
        if (ImGui::Button("Rename##hfrenok")) { const int w = hfRenWhich; std::string nn = hfRenBuf; const std::filesystem::path ext = std::filesystem::path(WidenUtf8(hfRenOld)).extension(); const std::string e8 = Utf8(ext.wstring()); std::string full = nn; if (full.size() < e8.size() || HfLower(full.substr(full.size() - e8.size())) != HfLower(e8)) full += e8;
            if (HfRenameFile(w, hfRenOld, nn)) { HfRenameRefs(w, hfRenOld, full); hfRescan = true; hfWanted = true; SaveAllSettings(); hfNote = std::string(); } else hfNote = "Could not rename (the name is not allowed or already exists).";
            hfRenWhich = -1; ImGui::CloseCurrentPopup(); }
        ImGui::SameLine(); if (ImGui::Button("Cancel##hfrenno") || ImGui::IsKeyPressed(ImGuiKey_Escape)) { hfRenWhich = -1; ImGui::CloseCurrentPopup(); }
        ImGui::EndPopup();
    }
}
static void HfFileMenu(int which, const std::string& nm, bool ok) {   // the right-click menu of one file (items common to pictures and sounds)
    if (ImGui::MenuItem("Show it in the folder")) HfShowFile(which, nm);
    if (ImGui::MenuItem("Open the folder")) HfOpenFolder(which);
    if (ImGui::MenuItem("Copy the file name")) ImGui::SetClipboardText(nm.c_str());
    if (ImGui::MenuItem("Rename...")) { hfRenWhich = which; hfRenOld = nm; std::snprintf(hfRenBuf, sizeof hfRenBuf, "%s", Utf8(std::filesystem::path(WidenUtf8(nm)).stem().wstring()).c_str()); }
    ImGui::Separator();
    if (ImGui::MenuItem("Delete (to the Recycle Bin)...")) HfFileMenuAsk(which, 0, nm);
    (void)ok;
}
static void HfFolderBox(int which) {   // the folder, where it is, and what can be done with it
    auto& c = hitfx::cfg; const std::string w = std::to_string(which); const char* what = which ? "sounds" : "pictures";
    ImGui::TextDisabled("Folder for your own %s:", what);
    ImGui::TextWrapped("%s", Utf8(HfDir(which).wstring()).c_str());
    Tip(which ? "Put your own WAV sounds (16-bit, up to 5 seconds, up to 2 MB each, at most 32) in this folder, or use 'Add sounds'. They appear in the list below." : "Put your own pictures (PNG, JPG or BMP, at most 64) in this folder, or use 'Add pictures'. A PNG with a see-through background looks best. They appear in the list below.");
    if (ImGui::SmallButton(("Open folder##hfo" + w).c_str())) HfOpenFolder(which); Tip("Opens the folder in Windows Explorer (it is made if it does not exist yet).");
    ImGui::SameLine(); if (ImGui::SmallButton((std::string(which ? "Add sounds...##hfa" : "Add pictures...##hfa") + w).c_str())) HfStartAdd(which); Tip("Pick files in a normal window. They are COPIED into the folder; the originals stay where they are. Files with a name that is already there get a number added.");
    ImGui::SameLine(); if (ImGui::SmallButton(("Change folder...##hfc" + w).c_str())) HfStartBrowse(which, 0); Tip("Choose another folder to read from. Your files are not moved; the list shows what is in the new folder.");
    ImGui::SameLine(); if (ImGui::SmallButton(("Move my files...##hfm" + w).c_str())) HfStartBrowse(which, 1); Tip("Choose a new folder: the files are moved there (copied first, the old copies are removed only after the copy worked) and the mod reads from the new folder from now on. Files that already exist there are left alone.");
    ImGui::SameLine(); if (ImGui::SmallButton(("Rescan##hfr" + w).c_str())) { hfWanted = true; hfRescan = true; if (hfScanState.load() == 0) HfStartScan(); } Tip("Reads the folder again (after you added or removed files by hand).");
    ImGui::SameLine(); if (GfxResetButton(("R##hfd" + w).c_str(), "Back to the mod's own folder.")) { (which ? c.sndDir : c.picDir).clear(); hfRescan = true; SaveAllSettings(); }
    { const bool any = which ? !hitfx::snds.empty() : !hitfx::pics.empty(); bool anyBad = false;
      if (which) { for (const auto& x : hitfx::snds) if (!x.ok) anyBad = true; } else { for (const auto& x : hitfx::pics) if (!x.ok) anyBad = true; }
      ImGui::BeginDisabled(!any); if (ImGui::SmallButton((std::string("Delete all my ") + what + "...##hfda" + w).c_str())) HfFileMenuAsk(which, 1, std::string()); ImGui::EndDisabled();
      Tip("Moves every file of this folder that the mod lists to the Recycle Bin, after you confirm. Nothing is erased for good. You can also delete one file with a right-click on it.");
      ImGui::SameLine(); ImGui::BeginDisabled(!anyBad); if (ImGui::SmallButton((std::string("Delete the ones that cannot be used...##hfdb") + w).c_str())) HfFileMenuAsk(which, 2, std::string()); ImGui::EndDisabled();
      Tip("Moves only the files that the list marks as 'cannot be used' to the Recycle Bin, after you confirm."); }
    if (hfDlgBusy.load()) ImGui::TextDisabled("A window is open (it may be behind the game). Finish it there.");
    if (!hfNote.empty()) ImGui::TextDisabled("%s", hfNote.c_str());
}
static void HfPickCombo(int t, int e) {   // which picture one event shows
    auto& c = hitfx::cfg; char b[200]; ImGui::SetNextItemWidth(-1);
    if (ImGui::BeginCombo("##pick", HfPickName(c.pick[t][e], c.pickName[t][e], b, sizeof b))) {
        if (ImGui::Selectable("None (no picture)", c.pick[t][e] == -2)) { c.pick[t][e] = -2; SaveAllSettings(); }
        if (ImGui::Selectable("Random from the ticked ones", c.pick[t][e] == -1)) { c.pick[t][e] = -1; SaveAllSettings(); }
        for (int i = 0; i < emoji::kCount; ++i) { ImGui::PushID(i); HfEmojiIcon(i, ImGui::GetFontSize() * 1.2f); ImGui::SameLine(); if (ImGui::Selectable(emoji::kInfo[i].name, c.pick[t][e] == i)) { c.pick[t][e] = i; SaveAllSettings(); } ImGui::PopID(); }
        for (int i = 0; i < static_cast<int>(hitfx::pics.size()); ++i) { if (!hitfx::pics[i].ok) continue; ImGui::PushID(1000 + i); HfThumb(i, ImGui::GetFontSize() * 1.2f); ImGui::SameLine(); if (ImGui::Selectable(hitfx::pics[i].name.c_str(), c.pick[t][e] == hitfx::kCustom && c.pickName[t][e] == hitfx::pics[i].name)) { c.pick[t][e] = hitfx::kCustom; c.pickName[t][e] = hitfx::pics[i].name; SaveAllSettings(); } ImGui::PopID(); }
        ImGui::EndCombo();
    }
    Tip("Which picture this event shows: none, a random one from the ticked list, one fixed built-in picture, or one of your own pictures.");
}
static void HfSoundCombo(int t, int e) {   // which sound one event plays
    auto& c = hitfx::cfg; ImGui::SetNextItemWidth(-1); const int p = c.sndPick[t][e];
    char b[200]; const char* cur = p == hitfx::kCustom ? (std::snprintf(b, sizeof b, "%s", c.sndName[t][e].c_str()), b) : hitfx::kSndName[std::clamp(p, 0, hitfx::kBuiltinSnd - 1)];
    if (ImGui::BeginCombo("##snd", cur)) {
        for (int i = 0; i < hitfx::kBuiltinSnd; ++i) { ImGui::PushID(i); if (ImGui::Selectable(hitfx::kSndName[i], p == i)) { c.sndPick[t][e] = i; SaveAllSettings(); } ImGui::PopID(); }
        for (int i = 0; i < static_cast<int>(hitfx::snds.size()); ++i) { if (!hitfx::snds[i].ok) continue; ImGui::PushID(2000 + i); if (ImGui::Selectable(hitfx::snds[i].name.c_str(), p == hitfx::kCustom && c.sndName[t][e] == hitfx::snds[i].name)) { c.sndPick[t][e] = hitfx::kCustom; c.sndName[t][e] = hitfx::snds[i].name; SaveAllSettings(); } ImGui::PopID(); }
        ImGui::EndCombo();
    }
    Tip("Which sound this event plays: one of the ten built-in sounds or one of your own WAV files.");
}
static void HfPicturesTab(int t) {
    auto& c = hitfx::cfg; const std::string sx = std::to_string(t); const char* me = t == 0 ? "ME" : "OPPONENT", *other = t == 0 ? "OPPONENT" : "ME";
    if (ImGui::Checkbox(("Show pictures for this side##hfside" + sx).c_str(), &c.sideOn[t])) SaveAllSettings();
    Tip(t == 0 ? "ON: pictures for things that happen to YOU (you are hit, you block, you are thrown...). Untick for none on this tab." : "ON: pictures for things that happen to your OPPONENT (you hit them, they block, you throw them...). Untick for none on this tab.");
    ImGui::SameLine(0, 24); HotkeyRow(t == 0 ? "Key: pictures on / off for ME" : "Key: pictures on / off for my OPPONENT", 359 + t, &c.key[t], "Unassigned by default. Turns the pictures of this tab on or off at any time and shows a short note. Hold Ctrl, Alt or Shift while pressing the key to include it.");
    ImGui::BeginDisabled(!c.sideOn[t]);
    if (ImGui::SmallButton(("Try all##hftry" + sx).c_str())) { for (int e = 0; e < hitfx::kEv; ++e) hitfx::Sample(t, e); } Tip("Shows one picture for every event of this tab in the middle of the screen (left of the middle = you, right = your opponent).");
    ImGui::SameLine(); HfKeepBox(("t" + sx).c_str());
    if (ImGui::BeginTable(("##hfev" + sx).c_str(), 4, ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_BordersInnerH)) {
        ImGui::TableSetupColumn("On", ImGuiTableColumnFlags_WidthFixed, ImGui::GetFontSize() * 2.2f);
        ImGui::TableSetupColumn("What happens", ImGuiTableColumnFlags_WidthStretch, 1.5f);
        ImGui::TableSetupColumn("Picture", ImGuiTableColumnFlags_WidthStretch, 1.3f);
        ImGui::TableSetupColumn("Size / try it", ImGuiTableColumnFlags_WidthStretch, 2.0f);
        ImGui::TableHeadersRow();
        for (int e = 0; e < hitfx::kEv; ++e) {
            ImGui::TableNextRow(); ImGui::PushID(e);
            ImGui::TableSetColumnIndex(0); if (ImGui::Checkbox("##on", &c.evOn[t][e])) SaveAllSettings(); Tip("Tick: a picture is shown for this. Untick: no picture for this one.");
            ImGui::TableSetColumnIndex(1); ImGui::TextUnformatted(hitfx::kEvName[t][e]); Tip(hitfx::kEvTip[e]);
            ImGui::TableSetColumnIndex(2); ImGui::BeginDisabled(!c.evOn[t][e]); HfPickCombo(t, e); ImGui::EndDisabled();
            ImGui::TableSetColumnIndex(3); ImGui::BeginDisabled(!c.evOn[t][e]);
            if (OvRSlider("##evsz", &c.evSize[t][e], 30, 400, 100, "%d%%")) SaveAllSettings(); Tip("A bigger or smaller picture for this event only (on top of the general size in LOOK).");
            ImGui::SameLine(); if (ImGui::SmallButton("Try##try")) hitfx::Sample(t, e); Tip("Shows this picture once in the middle of the screen (left of the middle = you, right = your opponent).");
            ImGui::EndDisabled(); ImGui::PopID();
        }
        ImGui::EndTable();
    }
    ImGui::TextDisabled("The picture list (tick the ones a 'Random' pick may use). Your own pictures are ticked in YOUR OWN PICTURES.");
    if (ImGui::BeginChild(("##hflist" + sx).c_str(), ImVec2(0, ImGui::GetFontSize() * 11.0f), true, ImGuiWindowFlags_HorizontalScrollbar)) {
        const char* grp = ""; const float ih = ImGui::GetFontSize() * 1.6f;
        for (int i = 0; i < emoji::kCount; ++i) {
            if (std::strcmp(grp, emoji::kInfo[i].group) != 0) { grp = emoji::kInfo[i].group; ImGui::TextDisabled("%s", grp); }
            ImGui::PushID(i);
            bool on = (c.mask[t] >> i) & 1ull; if (ImGui::Checkbox("##ck", &on)) { if (on) c.mask[t] |= (1ull << i); else c.mask[t] &= ~(1ull << i); SaveAllSettings(); }
            ImGui::SameLine(); HfEmojiIcon(i, ih); ImGui::SameLine(); ImGui::TextUnformatted(emoji::kInfo[i].name);
            ImGui::PopID();
        }
    }
    ImGui::EndChild();
    if (ImGui::SmallButton(("All on##hfall" + sx).c_str())) { c.mask[t] = emoji::kAllMask; SaveAllSettings(); }
    ImGui::SameLine(); if (ImGui::SmallButton(("All off##hfnone" + sx).c_str())) { c.mask[t] = 0; SaveAllSettings(); }
    ImGui::SameLine(); if (ImGui::SmallButton(("Faces only##hfface" + sx).c_str())) { c.mask[t] = emoji::FaceMask(); SaveAllSettings(); }
    ImGui::SameLine(); if (ImGui::SmallButton(("Symbols and animals only##hfsym" + sx).c_str())) { c.mask[t] = emoji::kAllMask & ~emoji::FaceMask(); SaveAllSettings(); }
    ImGui::SameLine(); if (ImGui::SmallButton((std::string("Copy to the ") + other + " tab##hfcp" + sx).c_str())) { const int o = 1 - t; c.mask[o] = c.mask[t]; c.sideOn[o] = c.sideOn[t]; for (int e = 0; e < hitfx::kEv; ++e) { c.evOn[o][e] = c.evOn[t][e]; c.pick[o][e] = c.pick[t][e]; c.pickName[o][e] = c.pickName[t][e]; c.evSize[o][e] = c.evSize[t][e]; } SaveAllSettings(); }
    if (ImGui::IsItemHovered()) TipShow("Gives the 'Happens to my %s' tab the same choices as this 'Happens to %s' tab.", other, me);
    ImGui::SameLine(); if (ImGui::SmallButton(("Reset this tab##hfrt" + sx).c_str())) { const hitfx::Cfg d; c.sideOn[t] = d.sideOn[t]; c.mask[t] = d.mask[t]; for (int e = 0; e < hitfx::kEv; ++e) { c.evOn[t][e] = d.evOn[t][e]; c.pick[t][e] = d.pick[t][e]; c.evSize[t][e] = d.evSize[t][e]; c.pickName[t][e].clear(); } SaveAllSettings(); }
    if (ImGui::IsItemHovered()) TipShow("The 'Happens to %s' tab back to its default: all events on, random pictures from all, size 100%%.", me);
    ImGui::EndDisabled();
}
static void HfSoundsTab(int t) {
    auto& c = hitfx::cfg; const std::string sx = std::to_string(t); const char* me = t == 0 ? "ME" : "OPPONENT", *other = t == 0 ? "OPPONENT" : "ME";
    if (ImGui::Checkbox(("Play sounds for this side##hfsside" + sx).c_str(), &c.sndSide[t])) SaveAllSettings();
    Tip(t == 0 ? "ON: sounds for things that happen to YOU. Each event also needs its own tickbox below (all OFF by default)." : "ON: sounds for things that happen to your OPPONENT. Each event also needs its own tickbox below (all OFF by default).");
    ImGui::SameLine(0, 24); HotkeyRow(t == 0 ? "Key: sounds on / off for ME" : "Key: sounds on / off for my OPPONENT", 362 + t, &c.key[3 + t], "Unassigned by default. Turns the sounds of this tab on or off at any time and shows a short note. Hold Ctrl, Alt or Shift while pressing the key to include it.");
    ImGui::BeginDisabled(!c.sndSide[t]);
    if (ImGui::SmallButton(("Try all sounds##hfstry" + sx).c_str())) { hfsnd::PlayEvent(t, 0); hfStep = 0; } Tip("Plays the sound of the first event now. With 'Keep showing previews' ticked the previews then go through every event.");
    if (ImGui::BeginTable(("##hfsev" + sx).c_str(), 4, ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_BordersInnerH)) {
        ImGui::TableSetupColumn("On", ImGuiTableColumnFlags_WidthFixed, ImGui::GetFontSize() * 2.2f);
        ImGui::TableSetupColumn("What happens", ImGuiTableColumnFlags_WidthStretch, 1.5f);
        ImGui::TableSetupColumn("Sound", ImGuiTableColumnFlags_WidthStretch, 1.3f);
        ImGui::TableSetupColumn("Volume / try it", ImGuiTableColumnFlags_WidthStretch, 2.0f);
        ImGui::TableHeadersRow();
        for (int e = 0; e < hitfx::kEv; ++e) {
            ImGui::TableNextRow(); ImGui::PushID(e);
            ImGui::TableSetColumnIndex(0); if (ImGui::Checkbox("##on", &c.sndEv[t][e])) SaveAllSettings(); Tip("Tick: this event plays a sound. OFF by default.");
            ImGui::TableSetColumnIndex(1); ImGui::TextUnformatted(hitfx::kEvName[t][e]); Tip(hitfx::kEvTip[e]);
            ImGui::TableSetColumnIndex(2); ImGui::BeginDisabled(!c.sndEv[t][e]); HfSoundCombo(t, e); ImGui::EndDisabled();
            ImGui::TableSetColumnIndex(3);
            if (OvRSlider("##vol", &c.sndVol[t][e], 0, 400, 100, "%d%%")) SaveAllSettings(); Tip("The volume of this event's sound (on top of the general volume). 100% = as is, up to 400%.");
            ImGui::SameLine(); if (ImGui::SmallButton("Try##try")) hfsnd::PlayEvent(t, e); Tip("Plays this sound now (even if the tickbox is off, so you can listen before you decide).");
            ImGui::PopID();
        }
        ImGui::EndTable();
    }
    if (ImGui::SmallButton((std::string("Copy to the ") + other + " tab##hfscp" + sx).c_str())) { const int o = 1 - t; c.sndSide[o] = c.sndSide[t]; for (int e = 0; e < hitfx::kEv; ++e) { c.sndEv[o][e] = c.sndEv[t][e]; c.sndPick[o][e] = c.sndPick[t][e]; c.sndName[o][e] = c.sndName[t][e]; c.sndVol[o][e] = c.sndVol[t][e]; } SaveAllSettings(); }
    if (ImGui::IsItemHovered()) TipShow("Gives the 'Happens to my %s' sounds the same choices as this 'Happens to %s' tab.", other, me);
    ImGui::SameLine(); if (ImGui::SmallButton(("All events on##hfson" + sx).c_str())) { for (int e = 0; e < hitfx::kEv; ++e) c.sndEv[t][e] = true; SaveAllSettings(); }
    ImGui::SameLine(); if (ImGui::SmallButton(("All events off##hfsoff" + sx).c_str())) { for (int e = 0; e < hitfx::kEv; ++e) c.sndEv[t][e] = false; SaveAllSettings(); }
    ImGui::SameLine(); if (ImGui::SmallButton(("Reset this tab##hfsrt" + sx).c_str())) { const hitfx::Cfg d; c.sndSide[t] = d.sndSide[t]; for (int e = 0; e < hitfx::kEv; ++e) { c.sndEv[t][e] = d.sndEv[t][e]; c.sndPick[t][e] = d.sndPick[t][e]; c.sndVol[t][e] = d.sndVol[t][e]; c.sndName[t][e].clear(); } SaveAllSettings(); }
    if (ImGui::IsItemHovered()) TipShow("The 'Happens to %s' sounds back to their default: every event off, the default sound for each, volume 100%%.", me);
    ImGui::EndDisabled();
}

// "Use for...": which events one of the user's own pictures (kind 0) or sounds (kind 1) is used for, on which side (ME / OPPONENT / both).
// Assigning = that event's Picture / Sound choice becomes this file (one file per event and side; the newest assignment wins); un-ticking puts the event back to 'Random' / its default sound.
static bool HfUsed(int kind, int t, int e, const std::string& nm) { auto& c = hitfx::cfg; return kind == 0 ? (c.pick[t][e] == hitfx::kCustom && c.pickName[t][e] == nm) : (c.sndPick[t][e] == hitfx::kCustom && c.sndName[t][e] == nm); }
static void HfAssign(int kind, int t, int e, const std::string& nm, bool on) {
    auto& c = hitfx::cfg;
    if (kind == 0) { if (on) { c.pick[t][e] = hitfx::kCustom; c.pickName[t][e] = nm; c.evOn[t][e] = true; } else if (HfUsed(0, t, e, nm)) { c.pick[t][e] = -1; c.pickName[t][e].clear(); } }
    else { if (on) { c.sndPick[t][e] = hitfx::kCustom; c.sndName[t][e] = nm; c.sndEv[t][e] = true; } else if (HfUsed(1, t, e, nm)) { c.sndPick[t][e] = hitfx::kSndDefault[e]; c.sndName[t][e].clear(); } }
}
static std::string HfUsedText(int kind, const std::string& nm) {   // "ME: I got hit, I blocked.  OPPONENT: I hit them."
    std::string out;
    for (int t = 0; t < 2; ++t) { std::string part; for (int e = 0; e < hitfx::kEv; ++e) if (HfUsed(kind, t, e, nm)) { if (!part.empty()) part += ", "; part += hitfx::kEvName[t][e]; } if (!part.empty()) { if (!out.empty()) out += "   "; out += (t ? "OPPONENT tab: " : "ME tab: ") + part + "."; } }
    return out;
}
static void HfUseButton(int kind, const std::string& nm, int uid) {
    ImGui::PushID(uid); const char* what = kind ? "sound" : "picture";
    if (ImGui::SmallButton("Use for...  v")) ImGui::OpenPopup("##hfuse");
    if (ImGui::IsItemHovered()) TipShow("Choose which events use this %s, and on which side: the 'Happens to ME' tab, the 'Happens to my OPPONENT' tab, or both.", what);
    if (ImGui::BeginPopup("##hfuse")) {
        ImGui::TextDisabled("Where this %s is used", what);
        ImGui::TextDisabled("ME = things that happen to me.  OPPONENT = things that happen to my opponent.");
        if (ImGui::BeginTable("##hfusetbl", 4, ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_RowBg)) {
            ImGui::TableSetupColumn("What happens"); ImGui::TableSetupColumn("ME"); ImGui::TableSetupColumn("OPPONENT"); ImGui::TableSetupColumn("Both");
            ImGui::TableHeadersRow();
            for (int e = 0; e < hitfx::kEv; ++e) {
                ImGui::PushID(e); ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0); ImGui::TextUnformatted(hitfx::kEvName[0][e]); ImGui::SameLine(); ImGui::TextDisabled("(opp.: %s)", hitfx::kEvName[1][e]);
                for (int t = 0; t < 2; ++t) { ImGui::TableSetColumnIndex(1 + t); bool on = HfUsed(kind, t, e, nm); if (ImGui::Checkbox(t ? "##o" : "##m", &on)) { HfAssign(kind, t, e, nm, on); SaveAllSettings(); } }
                ImGui::TableSetColumnIndex(3); const bool both = HfUsed(kind, 0, e, nm) && HfUsed(kind, 1, e, nm); bool b = both; if (ImGui::Checkbox("##b", &b)) { HfAssign(kind, 0, e, nm, b); HfAssign(kind, 1, e, nm, b); SaveAllSettings(); }
                ImGui::PopID();
            }
            ImGui::EndTable();
        }
        if (ImGui::SmallButton("Use for every event, both sides")) { for (int e = 0; e < hitfx::kEv; ++e) { HfAssign(kind, 0, e, nm, true); HfAssign(kind, 1, e, nm, true); } SaveAllSettings(); }
        ImGui::SameLine(); if (ImGui::SmallButton("Use for nothing")) { for (int e = 0; e < hitfx::kEv; ++e) { HfAssign(kind, 0, e, nm, false); HfAssign(kind, 1, e, nm, false); } SaveAllSettings(); }
        ImGui::TextDisabled("Ticking sets that event's %s to this file%s.", what, kind ? " and ticks the event (the sounds master switch stays as you set it)" : "");
        ImGui::EndPopup();
    }
    ImGui::SameLine(); const std::string u = HfUsedText(kind, nm);
    if (u.empty()) ImGui::TextDisabled("Not used for any event yet."); else ImGui::TextWrapped("Used for:  %s", u.c_str());
    ImGui::PopID();
}
static void DrawHitFxMain() {
    auto& c = hitfx::cfg; ImGui::PushID("hitfxpage");
    hfWanted = true; HfTick(); HfDialogTick(); hitfx::picsWantedUntil = GetTickCount64() + 1500;   // the page is open: read the folders, keep the picture sheet ready for the thumbnails
    if (hfKeep && ImGui::GetTime() >= hfNext) {   // the previews, one after the other (the pictures, and the sounds of the same event when they are on)
        const int t = (hfStep / hitfx::kEv) & 1, e = hfStep % hitfx::kEv; hitfx::Sample(t, e); if (hitfx::cfg.sndOn && hitfx::cfg.sndEv[t][e]) hfsnd::PlayEvent(t, e); ++hfStep; hfNext = ImGui::GetTime() + 0.9;
    }
    HfFileDialogs();
    ImGui::TextWrapped("A small picture (a face, a symbol, an animal or one of your own pictures) and / or a sound happens when something happens in a fight: you hit them, you get hit, a block, a counter hit, a throw, a combo hit, a launcher, a wall hit and more. The built-in pictures and sounds are made by the mod itself, nothing is downloaded, and nothing is sent to anyone.");
    if (!globals::voiceOnly && !globals::hideOnlineCombatHints) ImGui::TextWrapped("How the pictures sit together with the flying frame data numbers is set in the section WITH THE FRAME DATA NUMBERS further down on this page.");
    ImGui::Spacing();
    if (ImGui::Checkbox("Hit effects ON (master switch for the pictures)##hfon", &c.on)) SaveAllSettings(); LwTarget(206);
    Tip("OFF by default. While it is OFF no pictures are shown. (The sounds have their own switch in SOUNDS.) The key for this switch is right under this tickbox.");
    HotkeyRow("Key: hit effects on / off", 358, &Ex.fdn.keyEmoji, "Unassigned by default. The same switch as the master tickbox above. Works at any time and shows a short note. Hold Ctrl, Alt or Shift while pressing the key to include it.");
    if (GfxResetButton("R##hfkeyr", "Removes this key. Nothing else is changed.")) { Ex.fdn.keyEmoji = 0; if (bindingExtra == 358) bindingExtra = 0; SaveAllSettings(); }
    ImGui::TextDisabled("Right now: pictures %s, sounds %s. %s", c.on ? "ON" : "OFF", c.sndOn ? "ON" : "OFF", (!c.on && !c.sndOn) ? "Switch one on to see or hear something in a fight." : hitfx::fighting ? "A fight is being read." : "Waiting for a fight (it only works in a fight).");
    if (ImGui::CollapsingHeader("EVENTS / What shows a picture, and which one##hfev", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::TextWrapped("Two tabs: the first is for things that happen to YOU, the second for things that happen to your OPPONENT. For every event you can switch it off, pick one fixed picture or let it pick at random from the ticked list, and make it bigger or smaller. When one hit fits several events, only the most special one shows (for example a counter hit instead of a plain hit).");
        if (ImGui::BeginTabBar("hftabs")) {
            if (ImGui::BeginTabItem("Happens to ME##hft0")) { HfPicturesTab(0); ImGui::EndTabItem(); }
            if (ImGui::BeginTabItem("Happens to my OPPONENT##hft1")) { HfPicturesTab(1); ImGui::EndTabItem(); }
            ImGui::EndTabBar();
        }
    }
    if (ImGui::CollapsingHeader("YOUR OWN PICTURES / Add your own##hfmy")) {
        ImGui::TextWrapped("Put your own pictures (PNG, JPG or BMP) in the folder below, or press 'Add pictures'. Each one gets its own size and its own up / down nudge; tick where it may be used by a 'Random' pick. The mod ships no pictures of its own: only use pictures you have the right to use. Pictures are small copies in memory, the files are never changed or deleted.");
        HfFolderBox(0);
        ImGui::Spacing();
        if (hitfx::pics.empty()) ImGui::TextDisabled("No pictures found yet.");
        else if (ImGui::BeginChild("##hfpiclist", ImVec2(0, ImGui::GetFontSize() * 14.0f), true, ImGuiWindowFlags_HorizontalScrollbar)) {
            const float ih = ImGui::GetFontSize() * 2.0f;
            for (int i = 0; i < static_cast<int>(hitfx::pics.size()); ++i) {
                auto& pi = hitfx::pics[i]; ImGui::PushID(3000 + i);
                HfThumb(i, ih); ImGui::SameLine();
                ImGui::BeginGroup(); ImGui::TextUnformatted(pi.name.c_str()); if (!pi.ok) { ImGui::SameLine(); ImGui::TextDisabled("(cannot be used: %s)", pi.why.empty() ? "unknown" : pi.why.c_str()); }
                ImGui::BeginDisabled(!pi.ok);
                bool a = pi.s.on[0], b = pi.s.on[1];
                if (ImGui::Checkbox("ME##a", &a)) { pi.s.on[0] = a; c.picSet[pi.name] = pi.s; SaveAllSettings(); } Tip("Tick: a 'Random' pick on the 'Happens to ME' tab may use this picture.");
                ImGui::SameLine(); if (ImGui::Checkbox("OPPONENT##b", &b)) { pi.s.on[1] = b; c.picSet[pi.name] = pi.s; SaveAllSettings(); } Tip("Tick: a 'Random' pick on the 'Happens to my OPPONENT' tab may use this picture.");
                ImGui::SameLine(); ImGui::TextDisabled("(random pool)");
                ImGui::SameLine(); if (OvRSlider("Size##s", &pi.s.size, 30, 400, 100, "%d%%")) { c.picSet[pi.name] = pi.s; SaveAllSettings(); } Tip("This picture's own size. The mod already scales every picture to match a built-in one; this is on top of that and of the general size.");
                ImGui::SameLine(); if (OvRSlider("Up / down##n", &pi.s.nudge, -100, 100, 0, "%d")) { c.picSet[pi.name] = pi.s; SaveAllSettings(); } Tip("Moves this picture up (minus) or down (plus), for pictures that sit off-centre. In pixels at 1080p.");
                ImGui::EndDisabled();
                HfUseButton(0, pi.name, 5000 + i);
                ImGui::EndGroup();
                if (ImGui::BeginPopupContextItem("##hfpicctx")) {
                    if (ImGui::MenuItem("Preview on the ME side", nullptr, false, pi.ok)) hitfx::SampleEm(0, hitfx::kCustom + i);
                    if (ImGui::MenuItem("Preview on the OPPONENT side", nullptr, false, pi.ok)) hitfx::SampleEm(1, hitfx::kCustom + i);
                    if (ImGui::MenuItem("Reset its size and nudge")) { pi.s = hitfx::PicSet(); c.picSet.erase(pi.name); SaveAllSettings(); }
                    HfFileMenu(0, pi.name, pi.ok);
                    ImGui::EndPopup();
                }
                if (ImGui::IsItemHovered()) TipShow("Right-click: preview, reset, show in the folder, rename, delete.");
                ImGui::Separator(); ImGui::PopID();
            }
        }
        if (!hitfx::pics.empty()) ImGui::EndChild();
        if (ImGui::SmallButton("Preview all my pictures##hfpvall")) { for (int i = 0; i < static_cast<int>(hitfx::pics.size()); ++i) if (hitfx::pics[i].ok) hitfx::SampleEm(i & 1, hitfx::kCustom + i); } Tip("Shows each of your own pictures once in the middle of the screen.");
        ImGui::SameLine(); HfKeepBox("pics");
    }
    if (ImGui::CollapsingHeader("SOUNDS / A sound for each event##hfsnd")) {
        ImGui::TextWrapped("The same events can play a sound. Sounds have their own master switch (OFF by default) and each event has its own tickbox (also OFF). There are ten built-in sounds that the mod makes itself, and you can add your own WAV files below.");
        if (ImGui::Checkbox("Sounds ON (master switch for the sounds)##hfsndon", &c.sndOn)) SaveAllSettings();
        Tip("OFF by default. Works on its own: you can have sounds without pictures or pictures without sounds.");
        HotkeyRow("Key: sounds on / off", 361, &c.key[2], "Unassigned by default. The same switch as the sounds master tickbox. Works at any time and shows a short note. Hold Ctrl, Alt or Shift while pressing the key to include it.");
        if (OvRSlider("General volume##hfsall", &c.sndAll, 0, 400, 100, "%d%%")) SaveAllSettings(); Tip("The volume of every hit effect sound together. 100% = as the sound is, up to 400% = four times louder (very loud peaks are cut at the limit and can sound rough). Each event and each file also has its own volume.");
        if (OvRSlider("Delay before a sound starts##hfsdel", &c.sndDelay, 0, 2000, 0, "%d ms")) SaveAllSettings(); Tip("0 = the sound starts at once (default). More = every hit effect sound starts this many milliseconds later, for example to line it up with what you see on your screen. Only the sound is delayed; the game is not slowed.");
        if (ImGui::Checkbox("Do not cut off a sound that is still playing##hfnocut", &c.sndNoCut)) SaveAllSettings(); Tip("OFF by default: a new sound cuts off the one that is still playing, so the newest hit is always heard. ON: a new sound is skipped while another one plays.");
        if (ImGui::BeginTabBar("hfstabs")) {
            if (ImGui::BeginTabItem("Happens to ME##hfst0")) { HfSoundsTab(0); ImGui::EndTabItem(); }
            if (ImGui::BeginTabItem("Happens to my OPPONENT##hfst1")) { HfSoundsTab(1); ImGui::EndTabItem(); }
            ImGui::EndTabBar();
        }
        ImGui::Spacing(); ImGui::Separator(); ImGui::TextUnformatted("YOUR OWN SOUNDS");
        ImGui::TextWrapped("Put your own WAV files (16-bit, up to 5 seconds, up to 2 MB each, at most 32) in the folder below, or press 'Add sounds'. For each file press 'Use for...' to choose which events play it, on which side (ME, OPPONENT or both). You can also pick it in the Sound list of any event above. MP3 and OGG are not supported in this version. Only use sounds you have the right to use.");
        HfFolderBox(1);
        if (hitfx::snds.empty()) ImGui::TextDisabled("No sounds found yet.");
        for (int i = 0; i < static_cast<int>(hitfx::snds.size()); ++i) {
            auto& sn = hitfx::snds[i]; ImGui::PushID(4000 + i);
            if (ImGui::SmallButton("Try")) hfsnd::PlayPick(hitfx::kCustom, sn.name, 100); ImGui::SameLine();
            ImGui::TextUnformatted(sn.name.c_str()); ImGui::SameLine();
            if (!sn.ok) ImGui::TextDisabled("(cannot be used: %s)", sn.why.c_str());
            else { ImGui::TextDisabled("%.1f s", sn.ms / 1000.0); ImGui::SameLine(); if (OvRSlider("Volume##v", &sn.s.vol, 0, 400, 100, "%d%%")) { c.sndSet[sn.name] = sn.s; SaveAllSettings(); } Tip("This file's own volume (on top of the event's and the general volume)."); HfUseButton(1, sn.name, 6000 + i); }
            if (ImGui::BeginPopupContextItem("##hfsndctx")) {
                if (ImGui::MenuItem("Try it", nullptr, false, sn.ok)) hfsnd::PlayPick(hitfx::kCustom, sn.name, 100);
                if (ImGui::MenuItem("Reset its volume", nullptr, false, sn.ok)) { sn.s = hitfx::SndSet(); c.sndSet.erase(sn.name); SaveAllSettings(); }
                HfFileMenu(1, sn.name, sn.ok);
                ImGui::EndPopup();
            }
            if (ImGui::IsItemHovered()) TipShow("Right-click: try, reset volume, show in the folder, rename, delete.");
            ImGui::Separator(); ImGui::PopID();
        }
        if (GfxResetButton("Reset all sound settings##hfsrall", "The sounds back to their default: master switch OFF, every event off, the default sound for each, volume 100%. Your own files and folders are kept.")) { hitfx::ResetSounds(); SaveAllSettings(); }
    }
    if (ImGui::CollapsingHeader("LOOK / Size, place, movement##hflook")) {
        { static int pv = 0; ImGui::TextDisabled("Preview (to see what the settings below do):"); ImGui::SetNextItemWidth(ImGui::GetFontSize() * 18.0f); ImGui::Combo("##hflpv", &pv, [](void*, int i, const char** o) { *o = hitfx::kEvName[0][i]; return true; }, nullptr, hitfx::kEv);
          ImGui::SameLine(); if (ImGui::SmallButton("On ME##hflpm")) hitfx::Sample(0, pv); Tip("Shows the picture of this event as if it happened to you, in the middle of the screen (left of the middle).");
          ImGui::SameLine(); if (ImGui::SmallButton("On my OPPONENT##hflpo")) hitfx::Sample(1, pv); Tip("Shows the picture of this event as if it happened to your opponent (right of the middle).");
          ImGui::SameLine(); if (ImGui::SmallButton("Both sides##hflpb")) { hitfx::Sample(0, pv); hitfx::Sample(1, pv); }
          ImGui::SameLine(); if (ImGui::SmallButton("All events##hflpa")) { for (int t = 0; t < 2; ++t) for (int e = 0; e < hitfx::kEv; ++e) hitfx::Sample(t, e); }
          HfKeepBox("look"); ImGui::Separator(); }
        if (OvRSlider("Size##hfsz", &c.size, 30, 400, 100, "%d%%")) SaveAllSettings(); Tip("The general size of every picture. Each event and each picture of your own can also be made bigger or smaller.");
        if (OvRSlider("Left / right##hfx", &c.offX, -600, 600, 0, "%d")) SaveAllSettings(); Tip("Moves every picture left (minus) or right (plus). In pixels at 1080p.");
        if (OvRSlider("Up / down##hfy", &c.offY, -600, 600, 0, "%d")) SaveAllSettings(); Tip("Moves every picture up (minus) or down (plus). In pixels at 1080p.");
        if (OvRSlider("Height above the fighter##hfh", &c.height, -100, 250, 80, "%d cm")) SaveAllSettings(); Tip("How high above the fighter's middle the picture starts. Higher = nearer the head. Only for pictures that sit on a fighter.");
        if (OvRSlider("Opacity##hfal", &c.alpha, 10, 100, 100, "%d%%")) SaveAllSettings();
        { ImGui::SetNextItemWidth(ImGui::GetFontSize() * 22.0f); if (ImGui::Combo("Movement##hffx", &c.fx, hitfx::kFxName, 7)) SaveAllSettings(); ImGui::SameLine(); if (GfxResetButton("R##hffxr", "Back to Pop.")) { c.fx = 1; SaveAllSettings(); } Tip("How the picture moves while it is shown."); }
        { ImGui::SetNextItemWidth(ImGui::GetFontSize() * 22.0f); if (ImGui::Combo("Where##hfwh", &c.where, hitfx::kWhere, 4)) SaveAllSettings(); ImGui::SameLine(); if (GfxResetButton("R##hfwhr", "Back to: on the fighter who was hit.")) { c.where = 0; SaveAllSettings(); } Tip("Where the picture appears in the fight. 'Fixed spot' puts it in the same place on the screen every time (left = you, right = your opponent)."); }
        if (OvRSlider("Pictures per event##hfcn", &c.count, 1, 5, 1, "%d")) SaveAllSettings(); Tip("1 = one picture. More = a small burst of pictures (each one picked on its own).");
        if (OvRSlider("Burst spread##hfsp", &c.spread, 0, 300, 100, "%d%%")) SaveAllSettings(); Tip("How far apart the pictures of a burst are. Only matters when 'Pictures per event' is 2 or more.");
        if (OvRSlider("Combo starts at hit number##hfcb", &c.comboAt, 2, 10, 3, "%d")) SaveAllSettings(); Tip("A hit counts as 'a combo hit' from this hit number on (hits within about a second of each other). 3 = the third hit.");
        if (OvRSlider("Big hit from this much damage##hfbg", &c.bigDmg, 5, 200, 25, "%d")) SaveAllSettings(); Tip("A single hit that takes at least this much counts as 'a big hit'.");
        if (ImGui::Checkbox("A soft dark disc behind each picture##hfbd", &c.backdrop)) SaveAllSettings(); Tip("OFF by default. Makes the pictures easier to see on a bright stage.");
        if (ImGui::Checkbox("A special event shows its own picture instead of the plain hit picture##hfsp2", &c.special)) SaveAllSettings(); Tip("ON (default): a counter hit, throw, combo hit, launcher and so on shows only its own picture. OFF: the plain hit picture is shown as well.");
        if (ImGui::Checkbox("Draw the pictures in front of this menu while it is open##hffront", &c.frontMenu)) SaveAllSettings(); Tip("ON (default): the preview pictures are drawn on top of the menu so you can see them. In a fight nothing changes.");
    }
    if (!globals::voiceOnly && !globals::hideOnlineCombatHints && ImGui::CollapsingHeader("WITH THE FRAME DATA NUMBERS / Layer and place##hffd")) {
        ImGui::TextWrapped("Here you choose where the pictures sit compared with the flying frame data numbers and rings. The pictures do not need frame data: with frame data OFF they simply appear on their own.");
        { static const char* lay[] = {"Behind the flying numbers and rings (default)", "In front of the flying numbers and rings"}; ImGui::SetNextItemWidth(ImGui::GetFontSize() * 24.0f); if (ImGui::Combo("Layer##hflay", &c.layer, lay, 2)) SaveAllSettings(); ImGui::SameLine(); if (GfxResetButton("R##hflayr", "Back to behind.")) { c.layer = 0; SaveAllSettings(); } Tip("Behind: the number and ring are drawn over the picture. In front: the picture covers them."); }
        { static const char* pl[] = {"On the spot (default)", "Left of the spot", "Right of the spot", "Above the spot", "Below the spot"}; ImGui::SetNextItemWidth(ImGui::GetFontSize() * 24.0f); if (ImGui::Combo("Place##hfpl", &c.place, pl, 5)) SaveAllSettings(); ImGui::SameLine(); if (GfxResetButton("R##hfplr", "Back to on the spot.")) { c.place = 0; SaveAllSettings(); } Tip("Moves the picture one step to the side, up or down from where the number appears. Fine tuning with Left / right and Up / down in LOOK."); }
        if (ImGui::Checkbox("Flip left / right for the opponent's side##hfmir", &c.mirror)) SaveAllSettings(); Tip("OFF by default. ON: 'Left' becomes 'right' (and the other way round) for pictures on the opponent's tab, so both sides open away from the middle or toward it.");
    }
    if (ImGui::CollapsingHeader("TIMING / How long, how often##hftim")) {
        if (OvRSlider("Shows for##hflf", &c.life, 300, 3000, 900, "%d ms")) SaveAllSettings(); Tip("How long a picture stays on the screen.");
        if (OvRSlider("Pause between two of the same event##hfcl", &c.cool, 0, 1500, 120, "%d ms")) SaveAllSettings(); Tip("A picture or sound of the same kind is not shown again for this long. Stops a flood in a long string of hits. 0 = every hit.");
    }
    if (ImGui::CollapsingHeader("WHO IS ME / Only if the sides are the wrong way round##hfwho")) {
        ImGui::SetNextItemWidth(ImGui::GetFontSize() * 22.0f); if (ImGui::Combo("I am##hfwho", &c.who, hitfx::kWho, 3)) SaveAllSettings(); ImGui::SameLine(); if (GfxResetButton("R##hfwhor", "Back to automatic.")) { c.who = 0; SaveAllSettings(); }
        Tip("Automatic uses the mod's own side detection. If the 'ME' and 'OPPONENT' tabs seem swapped in a fight, pick which player you are here.");
    }
    if (ImGui::CollapsingHeader("PRESETS / One click looks##hfpre")) {
        static int pre = 0; ImGui::SetNextItemWidth(ImGui::GetFontSize() * 30.0f); ImGui::Combo("Preset##hfpc", &pre, hitfx::kPresetName, 6);
        ImGui::SameLine(); if (ImGui::Button("Apply##hfpa")) { hitfx::ApplyPreset(pre); SaveAllSettings(); }
        Tip("Sets the look and the picture choices (size, movement, pictures, which events). The master switches, the sounds, the keys and the log are not touched. Press the R buttons to change anything afterwards.");
    }
    if (ImGui::CollapsingHeader("PREVIEW / Try it without a fight##hfprev")) {
        ImGui::TextWrapped("Shows the pictures in the middle of the screen (left of the middle = you, right = your opponent), so you can judge size, place and movement. The same buttons are in the tabs above.");
        for (int t = 0; t < 2; ++t) {
            ImGui::TextUnformatted(t ? "Happens to my OPPONENT:" : "Happens to ME:");
            for (int e = 0; e < hitfx::kEv; ++e) { if (e % 4 != 0) ImGui::SameLine(); if (ImGui::SmallButton((std::string(hitfx::kEvName[t][e]) + "##pv" + std::to_string(t) + "_" + std::to_string(e)).c_str())) hitfx::Sample(t, e); }
        }
        if (ImGui::SmallButton("Show all##hfpall")) { for (int t = 0; t < 2; ++t) for (int e = 0; e < hitfx::kEv; ++e) hitfx::Sample(t, e); }
        ImGui::SameLine(); HfKeepBox("prev");
    }
    const bool logOpen = ImGui::CollapsingHeader("HIT EFFECTS LOG"); LwBarDot("HIT EFFECTS LOG");
    Tip("The log file of this chapter: t8hiteffects.log in the mod's settings folder. OFF by default; nothing is written while it is off.");
    if (logOpen) {
        if (ImGui::Checkbox("Save a hit effects log (t8hiteffects.log)##hflog", &c.log)) SaveAllSettings(); LwHere(19, c.log);
        Tip("Default OFF. One line for every hit, block, counter hit, throw, combo hit, launcher and so on that was seen, and whether a picture or sound was used or why not (side switched off, event switched off, too soon after the last one). No frame numbers, no names. Use it if something does not show or play when you expect it.");
        ImGui::TextDisabled("Log file: %s", Utf8((SettingsDir() / L"t8hiteffects.log").wstring()).c_str());
        ImGui::TextDisabled("The other logs and the zip when the game closes are in UPDATES & DIAGNOSTICS.");
    }
    if (GfxResetButton("Reset all hit effects settings##hfrall", "Everything in this chapter back to its default: both switches OFF, all events on, random pictures, size 100%, movement Pop, sounds off. The keys you assigned, your folders, your files and the log tickbox are kept.")) { const bool lg = c.log; const std::string pd = c.picDir, sd = c.sndDir; const auto ps = c.picSet; const auto ss = c.sndSet; hitfx::ResetAll(); c.log = lg; c.picDir = pd; c.sndDir = sd; c.picSet = ps; c.sndSet = ss; SaveAllSettings(); }
    ImGui::PopID();
}
