// Extras (Pro v0.2+): UI, overlays and per-frame logic for the optional features. Included INSIDE namespace menu in menu.cpp,
// after every helper it uses. Everything is off by default; nothing here changes the voice wire protocol.
#pragma once
#include "ResultBus.h"
#include <functional>
#include <ctime>

// ------------------------------------------------------------------ small helpers
static void HfTick();   // HitFxPics.h: the hit effects read the folders of the user's own pictures and sounds
#include "TipCore.h"   // Tip(), TipShow(), the "?" panel
static void SectionBar(const char* title) {   // a thick bar in the theme colour that sets one block of a page apart from the one above it (not a folding header)
    ImGuiWindow* w = ImGui::GetCurrentWindow(); if (!w || w->SkipItems) return;
    ImGui::Spacing();
    const ImVec2 p = ImGui::GetCursorScreenPos(); const float wd = ImGui::GetContentRegionAvail().x, h = ImGui::GetFrameHeight() * 1.2f;
    ImGui::Dummy(ImVec2(wd, h));
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(p, ImVec2(p.x + wd, p.y + h), ImGui::GetColorU32(ImGuiCol_Header), ImGui::GetStyle().FrameRounding);
    dl->AddRectFilled(p, ImVec2(p.x + 4.0f, p.y + h), ImGui::GetColorU32(ImGuiCol_CheckMark), ImGui::GetStyle().FrameRounding);
    dl->AddText(ImVec2(p.x + 14.0f, p.y + (h - ImGui::GetFontSize()) * 0.5f), ImGui::GetColorU32(ImGuiCol_Text), title);
    ImGui::Spacing();
}
#include "LogWatchCore.h"   // yellow dots next to log tickboxes and "Go there" (the list itself is in LogWatchUI.h)
static float menuGrowPx = 0.0f;   // how much taller the overlay window is than its normal size (set every frame by the overlay window); the lists grow by this much
static float TblHpx(float basePx) {   // table height: the "Table height" choice (0 normal, 1 tall = default, 2 very tall, 3 fill the window, 4 tall and fixed). 0..2 grow when the overlay is made bigger.
    const float m[3] = {1.0f, 1.8f, 3.0f}; const int k = std::clamp(Ex.tblH, 0, 4);
    if (k == 4) return basePx * m[1];
    if (k < 3) return basePx * m[k] + menuGrowPx;
    return (std::max)(basePx * 1.8f, ImGui::GetContentRegionAvail().y - 8.0f);
}
static void TblHCombo(const char* label = "Table height (all lists)##tblh", float widthEm = 11.0f, const char* shortTip = nullptr) {   // the same setting is also in the bar at the top of the overlay (shortTip given = short closed text + one-line hover)
    const char* t[] = {"Normal", "Tall (default)", "Very tall", "Fill the window", "Tall, fixed height"}; ImGui::SetNextItemWidth(ImGui::GetFontSize() * widthEm);
    const int cur = std::clamp(Ex.tblH, 0, 4); std::string pv = t[cur]; if (shortTip) { const size_t p = pv.find(" ("); if (p != std::string::npos) pv.resize(p); }
    if (ImGui::BeginCombo(label, pv.c_str())) { for (int i = 0; i < 5; ++i) if (ImGui::Selectable(t[i], i == cur)) { Ex.tblH = i; SaveAllSettings(); } ImGui::EndCombo(); }
    if (shortTip) { if (ImGui::IsItemHovered()) TipShow("%s", shortTip); }
    else if (ImGui::IsItemHovered()) { ImGui::BeginTooltip(); ImGui::TextUnformatted("How many rows the lists show at once (people, match history, sets, players). Normal / Tall / Very tall get taller when you make the overlay window bigger (drag its edge or use the full-screen button), 'Fill the window' fills the page, 'Tall, fixed height' never changes. Scroll up/down for more and left/right for the other columns; the names stay in place."); ImGui::EndTooltip(); }
}
static bool XCheck(const char* label, bool& value, const char* tip) {
    bool c = value; const bool changed = ImGui::Checkbox(label, &c);
    if (changed) { value = c; ExtrasApplyRuntime(); SaveAllSettings(); }
    Tip(tip); return changed;
}
static bool XCheckT(int target, const char* label, bool& value, const char* tip) {   // XCheck + the "Go there" outline (LwTarget)
    const bool r = XCheck(label, value, tip); LwTarget(target); return r;
}
// Under every streamer-mode tickbox: one short line, and a list of everything the switch hides (collapsed until the person opens it). One shared switch: Ex.streamer.
static const char* const kStreamerItems[] = {
            "Names of the other players: in the overlay, in pop-ups ('played before', 'friend in your lobby / match', 'match marked'), in the chat and in the voice player lists (shown as 'Player').",
            "Long Steam ID numbers in connection and status lines (shown as <hidden>).",
            "People list (Extras tab and the other tabs that show it): names, pictures, Steam IDs, Tekken IDs and their hover details.",
            "Shared-settings offers from other players: their name (shown as 'A player') and picture.",
            "Match history and Sets log: opponent names are shown as 'Player'.",
            "Text chat Logs tab: the player names in the list and above the messages (shown as 'Player'). The messages themselves are not changed.",
            "Tournament scoreboard: the OTHER player's name and picture (shown as 'Player' and a ? picture). Your own name and picture stay.",
            "Stream (OBS) files: the other player's name and picture (p2_name.txt, scoreboard.txt, winner.txt, the picture file).",
            "Last scores (cycling): the same rules as the live scoreboard.",
            "Camera tab: the opponent's camera picture, only when 'Streamer mode also hides my opponent's camera picture' is ticked."};
static void StreamerTooltip() {   // the header tickbox: what streamer mode does, as a list
    ImGui::BeginTooltip(); ImGui::PushTextWrapPos(ImGui::GetFontSize() * 34.0f);
    ImGui::TextUnformatted("Streamer mode (OFF by default)\nKeeps the other players' names, pictures and Steam numbers off your stream. The same switch as in the Extras, Tournament and Camera tabs.\n\nWhat it hides:");
    for (const char* it : kStreamerItems) ImGui::BulletText("%s", it);
    ImGui::Separator(); ImGui::Text("Hotkey: %s  (set it with the small key button next to this tickbox)", Ex.keyStreamer ? HotkeyName(Ex.keyStreamer).c_str() : "not assigned");
    ImGui::PopTextWrapPos(); ImGui::EndTooltip();
}
static void StreamerKeyRow(const char* id);   // defined after HotkeyRow
static void StreamerExplain(const char* id) {
    StreamerKeyRow(id);
    ImGui::PushID(id); ImGui::Indent(ImGui::GetFontSize() * 1.2f);
    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled)); ImGui::TextWrapped("Keeps the other players' names, pictures and Steam numbers off your stream. This is the same switch in every tab."); ImGui::PopStyleColor();
    if (ImGui::TreeNodeEx("Everything streamer mode hides (all tabs)##sxlist", ImGuiTreeNodeFlags_None)) {
        for (const char* it : kStreamerItems) ImGui::BulletText("%s", it);
        ImGui::TreePop();
    }
    ImGui::Unindent(ImGui::GetFontSize() * 1.2f); ImGui::PopID();
}
static void XSlider(const char* label, int& value, int lo, int hi, const char* fmt, const char* tip) {
    int t = value; if (ImGui::SliderInt(label, &t, lo, hi, fmt)) value = std::clamp(t, lo, hi);
    if (ImGui::IsItemDeactivatedAfterEdit()) { ExtrasApplyRuntime(); SaveAllSettings(); }
    Tip(tip);
}
static void XCombo(const char* label, int& value, const char* const* names, int count, const char* tip) {
    const int cur = std::clamp(value, 0, count - 1);
    if (ImGui::BeginCombo(label, names[cur])) {
        for (int i = 0; i < count; ++i) if (ImGui::Selectable(names[i], i == cur)) { value = i; ExtrasApplyRuntime(); SaveAllSettings(); }
        ImGui::EndCombo();
    }
    Tip(tip);
}
static void XColor(const char* label, int (&rgb)[3], const char* tip) {
    float f[3] = {rgb[0] / 255.0f, rgb[1] / 255.0f, rgb[2] / 255.0f};
    if (ImGui::ColorEdit3(label, f, ImGuiColorEditFlags_NoInputs)) for (int i = 0; i < 3; ++i) rgb[i] = std::clamp(static_cast<int>(f[i] * 255.0f + 0.5f), 0, 255);
    if (ImGui::IsItemDeactivatedAfterEdit()) SaveAllSettings();
    Tip(tip);
}
static ImU32 Rgb(const int (&c)[3], float alpha) { return IM_COL32(c[0], c[1], c[2], std::clamp(static_cast<int>(alpha * 255.0f), 0, 255)); }
static std::string HexEnc(const std::string& s) { static const char* d = "0123456789abcdef"; std::string o; for (unsigned char c : s) { o += d[c >> 4]; o += d[c & 15]; } return o; }
static std::string HexDec(const std::string& h) {
    std::string o; const auto v = [](char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1; };
    for (size_t i = 0; i + 1 < h.size(); i += 2) { const int a = v(h[i]), b = v(h[i + 1]); if (a < 0 || b < 0) break; o += static_cast<char>(a * 16 + b); }
    return o;
}
static std::filesystem::path SettingsDir() {
    if (!kv::userSettings) return {};
    return std::filesystem::path(kv::userSettings->GetPath()).parent_path();
}
static std::string PopName(uint32_t id) {
    std::string s;
    for (int shift : {24, 16, 8, 0}) { const char c = static_cast<char>((id >> shift) & 0xFF); if (c >= 33 && c < 127) s += c; }
    return s;
}

// ------------------------------------------------------------------ hotkeys
static void WebToggleLayout();   // defined in WebUI.h
static void MvsHotkeyApply(int slot);   // defined in MovesetUI.h
static void MvsPresetActivate(int sec, int idx);   // defined in MovesetUI.h
static void MvsRestoreNow();   // defined in MovesetUI.h
static void MvsPresetStep(int sec, int dir);   // defined in MovesetUI.h
static void MvsHotkeyOnPlay();   // defined in MovesetUI.h
static void MvsHotkeyRecord(bool start);   // defined in MovesetUI.h
static void EngOvToggle();
static void StageKeyPress(); static void StageKeyNative(); static void StageKeyRandom(); static void StagePadPoll(); static void StageToggleMaster();   // defined in StageUI.h
static void EngNetOnceToggle();   // defined in EngineUI.h (GfxUI.h)
static int* NewKeyPtr(int id); static const char* NewKeyName(int id); static void NewKeysPoll(const std::function<bool(int)>& edge);   // MATCHES & HISTORY / TOURNAMENT & TOOLS keys (ids 54..65), defined in MatchesUI.h
static int bindingExtra = 0;   // 1 mute my mic, 2 mute opponent, 3 open text chat, 4 mute other lobby players
static int* LabRowKeyPtr(int idx);   // LabUI.h: the hotkey of watch-list row idx (key ids 200..349)
static int* ExtraKeyPtr(int id) { return id == 1 ? &Ex.muteSelfKey : id == 2 ? &Ex.muteOppKey : id == 3 ? &Ex.chatKey : id == 4 ? &Ex.muteOthersKey : id == 5 ? &Ex.latencyKey : id == 6 ? &Ex.textMuteKey : id == 7 ? &Ex.camKey : id == 8 ? &Ex.camMineKey : id == 9 ? &Ex.camOppKey : id == 11 ? &Ex.camMarkKey : id == 12 ? &Ex.camQualDownKey : id == 13 ? &Ex.camQualUpKey : id == 14 ? &Ex.camQualPanicKey : id == 15 ? &Ex.textMineKey : id == 16 ? &Ex.textOthersKey : id == 17 ? &Ex.textOppKey : id == 18 ? &Ex.loungeKey : id == 19 ? &Ex.webKey : id == 20 ? &Ex.gfx.key : id == 21 ? &Ex.gfx.shotKey : id == 22 ? &Ex.gfx.peekKey : id == 23 ? &Ex.gfx.nextKey : id == 24 ? &Ex.mvs.keyP1 : id == 25 ? &Ex.mvs.keyP2 : id == 26 ? &Ex.mvs.keyRecGo : id == 27 ? &Ex.mvs.keyRecStop : id == 28 ? &Ex.mvs.keyOnPlay : (id >= 29 && id <= 48) ? &Ex.mvs.preKey[(id - 29) / 10][(id - 29) % 10] : id == 49 ? &Ex.mvs.keyRestore : (id >= 50 && id <= 53) ? &Ex.mvs.stepKey[(id - 50) / 2][(id - 50) % 2] : (id >= 54 && id <= 95) ? NewKeyPtr(id) : id == 96 ? &Ex.liveKey : id == 97 ? &Ex.logsOffKey : id == 98 ? &Ex.logsOnKey : id == 99 ? &Ex.markKey : (id >= 200 && id < 350) ? LabRowKeyPtr(id - 200) : id == 350 ? &Ex.fdn.keyMaster : id == 351 ? &Ex.fdn.keyCentre : id == 352 ? &Ex.fdn.keyDetail : id == 353 ? &Ex.fdn.keyAllow : id == 354 ? &Ex.stg.key : id == 355 ? &Ex.stg.keyNative : id == 356 ? &Ex.stg.keyRandom : id == 357 ? &Ex.stg.keyOn : id == 358 ? &Ex.fdn.keyEmoji : (id >= 359 && id <= 363) ? &hitfx::cfg.key[id - 359] : (id >= 364 && id <= 366) ? &vfx::cfg.key[id - 364] : id == 367 ? &Ex.procKey : id == 368 ? &Ex.procHeavyKey : id == 369 ? &Ex.popKey : id == 370 ? &Ex.hud.keyMaster : id == 371 ? &Ex.hud.keyCycle : id == 372 ? &Ex.hud.keyDump : nullptr; }
static void ClearKeyEverywhere(int key, int except) {   // one key = one action
    if (key <= 0) return;
    if (except != 1 && Ex.muteSelfKey == key) Ex.muteSelfKey = 0;
    if (except != 2 && Ex.muteOppKey == key) Ex.muteOppKey = 0;
    if (except != 3 && Ex.chatKey == key) Ex.chatKey = 0;
    if (except != 4 && Ex.muteOthersKey == key) Ex.muteOthersKey = 0;
    if (except != 5 && Ex.latencyKey == key) Ex.latencyKey = 0;
    if (except != 6 && Ex.textMuteKey == key) Ex.textMuteKey = 0;
    if (except != 7 && Ex.camKey == key) Ex.camKey = 0;
    if (except != 8 && Ex.camMineKey == key) Ex.camMineKey = 0;
    if (except != 9 && Ex.camOppKey == key) Ex.camOppKey = 0;
    if (except != 11 && Ex.camMarkKey == key) Ex.camMarkKey = 0;
    if (except != 12 && Ex.camQualDownKey == key) Ex.camQualDownKey = 0;
    if (except != 13 && Ex.camQualUpKey == key) Ex.camQualUpKey = 0;
    if (except != 14 && Ex.camQualPanicKey == key) Ex.camQualPanicKey = 0;
    if (except != 15 && Ex.textMineKey == key) Ex.textMineKey = 0;
    if (except != 16 && Ex.textOthersKey == key) Ex.textOthersKey = 0;
    if (except != 17 && Ex.textOppKey == key) Ex.textOppKey = 0;
    if (except != 18 && Ex.loungeKey == key) Ex.loungeKey = 0;
    if (except != 19 && Ex.webKey == key) Ex.webKey = 0;
    if (except != 20 && Ex.gfx.key == key) Ex.gfx.key = 0;
    if (except != 21 && Ex.gfx.shotKey == key) Ex.gfx.shotKey = 0;
    if (except != 22 && Ex.gfx.peekKey == key) Ex.gfx.peekKey = 0;
    if (except != 23 && Ex.gfx.nextKey == key) Ex.gfx.nextKey = 0;
    if (except != 24 && Ex.mvs.keyP1 == key) Ex.mvs.keyP1 = 0;
    if (except != 25 && Ex.mvs.keyP2 == key) Ex.mvs.keyP2 = 0;
    if (except != 26 && Ex.mvs.keyRecGo == key) Ex.mvs.keyRecGo = 0;
    if (except != 27 && Ex.mvs.keyRecStop == key) Ex.mvs.keyRecStop = 0;
    if (except != 28 && Ex.mvs.keyOnPlay == key) Ex.mvs.keyOnPlay = 0;
    for (int sc = 0; sc < 2; ++sc) for (int i = 0; i < 10; ++i) if (except != 29 + sc * 10 + i && Ex.mvs.preKey[sc][i] == key) Ex.mvs.preKey[sc][i] = 0;
    if (except != 49 && Ex.mvs.keyRestore == key) Ex.mvs.keyRestore = 0;
    for (int q = 0; q < 4; ++q) if (except != 50 + q && Ex.mvs.stepKey[q / 2][q % 2] == key) Ex.mvs.stepKey[q / 2][q % 2] = 0;
    if (except != 96 && Ex.liveKey == key) Ex.liveKey = 0;
    if (except != 97 && Ex.logsOffKey == key) Ex.logsOffKey = 0;
    if (except != 98 && Ex.logsOnKey == key) Ex.logsOnKey = 0;
    if (except != 99 && Ex.markKey == key) Ex.markKey = 0;
    if (except != 367 && Ex.procKey == key) Ex.procKey = 0;
    if (except != 368 && Ex.procHeavyKey == key) Ex.procHeavyKey = 0;
    if (except != 369 && Ex.popKey == key) Ex.popKey = 0;
    for (int id = 54; id <= 95; ++id) if (except != id) { if (int* p = NewKeyPtr(id)) if (*p == key) *p = 0; }
    for (int id = 200; id < 350; ++id) if (except != id) { if (int* p = LabRowKeyPtr(id - 200)) if (*p == key) *p = 0; }
    for (int id = 350; id <= 372; ++id) if (except != id) { if (int* p = ExtraKeyPtr(id)) if (*p == key) *p = 0; }
    if (except != 10 && VoiceChat::microphoneHotkey.load() == key) VoiceChat::microphoneHotkey = 0;
}
// ---- one key = one action. Assigning a key that is already used asks first; the overlay key can never be taken away.
static const char* KeyActionName(int id) {
    switch (id) {
    case 0: return "show / hide the overlay (menu key)";
    case 10: return "microphone mute / push-to-talk";
    case 1: return "mute / unmute my microphone";
    case 2: return "mute / unmute my opponent";
    case 3: return "open the text chat box";
    case 15: return "mute / unmute my text chat";
    case 16: return "mute / unmute everybody else's text chat";
    case 17: return "mute / unmute my opponent's text chat";
    case 4: return "mute / unmute other lobby players";
    case 5: return "cycle latency profile";
    case 6: return "mute / unmute text chat for everybody";
    case 7: return "turn all cameras on / off";
    case 8: return "turn my camera on / off";
    case 9: return "hide / show the opponent's camera";
    case 11: return "add a marker to the camera log";
    case 12: return "lower my camera quality one step";
    case 13: return "raise my camera quality one step";
    case 14: return "camera quality panic (smallest picture / back to normal)";
    case 18: return "turn the lobby voice distance limit on / off";
    case 19: return "turn the browser window layout on / off";
    case 20: return "turn the graphics effects on / off";
    case 21: return "take a clean screenshot";
    case 22: return "hold to see the untouched game";
    case 23: return "switch to the next graphics look";
    case 24: return "put the selected moveset on Player 1";
    case 25: return "put the selected moveset on Player 2";
    case 26: return "start recording the moves";
    case 27: return "stop recording the moves";
    case 28: return "turn 'play movesets online' on or off";
    case 49: return "put my normal moveset back";
    case 96: return "live chat box on / off";
    case 97: return "turn all logs off";
    case 98: return "turn on the light and medium logs";
    case 99: return "mark this moment in the logs";
    case 350: return "frame data on / off (master switch)";
    case 351: return "the big frame numbers in the middle: on / off";
    case 352: return "the detail list in the middle: on / off";
    case 354: return "stages: next look of the stage";
    case 355: return "stages: back to the native look";
    case 356: return "stages: a random look of the stage";
    case 357: return "stages: stage looks on / off";
    case 370: return "HUD elements: on / off (master switch)";
    case 371: return "HUD elements: next preset";
    case 372: return "HUD elements: write the list of what is visible";
    case 358: return "hit effects (pictures) on / off";
    case 359: return "hit effect pictures for me: on / off";
    case 360: return "hit effect pictures for my opponent: on / off";
    case 361: return "hit effect sounds: on / off";
    case 362: return "hit effect sounds for me: on / off";
    case 363: return "hit effect sounds for my opponent: on / off";
    case 364: return "visual effects: single effects on / off";
    case 365: return "visual effects: mark this moment";
    case 366: return "visual effects: hide ALL effects on / off";
    case 367: return "pause / resume all background features";
    case 368: return "pause / resume the heavier background features";
    case 369: return "mute / unmute the pop-up messages";
    case 353: return "allow my opponent training help (frame data) when mine is off: on / off";
    default: if (id >= 200 && id < 350) return "a watch-list action row"; if (id >= 54 && id <= 95) return NewKeyName(id); if (id >= 50 && id <= 53) return "step through the moveset presets"; if (id >= 29 && id <= 48) return "use a moveset preset"; return "another action";
    }
}
static int KeyOwnerId(int key, int exceptId) {   // -1 = free
    if (key <= 0) return -1;
    if (exceptId != 0 && globals::openMenuKey == key) return 0;
    if (exceptId != 10 && VoiceChat::microphoneHotkey.load() == key) return 10;
    for (int id = 1; id <= 99; ++id) if (id != exceptId && id != 10 && ExtraKeyPtr(id) && *ExtraKeyPtr(id) == key) return id;
    for (int id = 200; id < 367; ++id) if (id != exceptId && ExtraKeyPtr(id) && *ExtraKeyPtr(id) == key) return id;
    return -1;
}
static void StoreKey(int target, int key) {
    if (target == 0) { globals::openMenuKey = key; GetAsyncKeyState(hk::Vk(key)); }   // consume the press so the menu does not toggle right now
    else if (target == 10) VoiceChat::microphoneHotkey = key;
    else if (int* p = ExtraKeyPtr(target)) *p = key;
    SaveAllSettings();
}
static bool conflictOpen = false; static int conflictTarget = -1, conflictKey = 0, conflictOwner = -1;
// Returns true when the key was assigned right away; false when the "already used" window was opened instead.
static bool RequestAssignKey(int target, int key) {
    const int owner = KeyOwnerId(key, target);
    if (owner < 0) { StoreKey(target, key); return true; }
    conflictOpen = true; conflictTarget = target; conflictKey = key; conflictOwner = owner;
    bindingExtra = 0; bindingMicrophoneKey = false; bindingMenuKey = false;
    return false;
}
static void DrawKeyConflict(const ImGuiIO& io) {
    if (!conflictOpen) return;
    if (!isOpen) { conflictOpen = false; return; }
    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2((std::min)(460.0f, io.DisplaySize.x - 40.0f), 0));
    ImGui::SetNextWindowFocus();
    const ImGuiWindowFlags flags = ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_AlwaysAutoResize;
    static bool escPrev = false;
    const bool esc = (GetAsyncKeyState(VK_ESCAPE) & 0x8000) != 0, escEdge = esc && !escPrev; escPrev = esc;
    bool close = false;
    if (ImGui::Begin("Key already in use", nullptr, flags)) {
        const bool locked = conflictOwner == 0;
        ImGui::TextWrapped("The key %s is already used to %s.", HotkeyName(conflictKey).c_str(), KeyActionName(conflictOwner));
        if (locked) ImGui::TextWrapped("The overlay key cannot be overwritten. Choose another key for \"%s\".", KeyActionName(conflictTarget));
        else ImGui::TextWrapped("You can overwrite it (the other action then has no key), or choose another key for \"%s\".", KeyActionName(conflictTarget));
        ImGui::Spacing();
        ImGui::BeginDisabled(locked);
        if (ImGui::Button("Overwrite")) {
            if (conflictOwner == 10) VoiceChat::microphoneHotkey = 0;
            else if (conflictOwner == 0) {}
            else if (int* p = ExtraKeyPtr(conflictOwner)) *p = 0;
            StoreKey(conflictTarget, conflictKey); close = true;
        }
        ImGui::EndDisabled();
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) TipShow(locked ? "The overlay key can never be overwritten." : "Gives the key to the new action and removes it from the old one.");
        ImGui::SameLine();
        if (ImGui::Button("Choose another key")) {
            if (conflictTarget == 0) bindingMenuKey = true; else if (conflictTarget == 10) bindingMicrophoneKey = true; else bindingExtra = conflictTarget;
            close = true;
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel (Esc)") || escEdge) close = true;
    }
    ImGui::End();
    if (close) conflictOpen = false;
}
// ---- session mutes (the little mute boxes in the player list and the mute keys). Never saved; the block list always wins. See VoiceChat/Blocks.h.
static std::string MuteKindsText(int bits) {
    std::string t;
    if (bits & VoiceChat::BlockVoice) t += "voice";
    if (bits & VoiceChat::BlockText) t += std::string(t.empty() ? "" : ", ") + "text";
    if (bits & VoiceChat::BlockCamera) t += std::string(t.empty() ? "" : ", ") + "camera";
    return t;
}
static std::string MuteWhenText(uint64_t id) { return VoiceChat::TempMuteUntilRestart(id) ? "until you restart the game" : "until the next match loads"; }
static void SetPlayerMute(uint64_t id, int bit, bool on) {   // no pop-up here. A blocked kind stays blocked.
    if (!id || (on && (VoiceChat::BlockOf(id) & bit))) return;
    int bits = VoiceChat::TempMuteOf(id);
    bits = on ? (bits | bit) : (bits & ~bit);
    VoiceChat::TempMuteSetBits(id, bits);
    if (!on && (bit & VoiceChat::BlockVoice) && !(VoiceChat::BlockOf(id) & VoiceChat::BlockVoice)) {   // also clears an old saved voice mute (the old Mute box behaviour)
        auto stored = VoiceChat::peerPreferences.GetStored(id);
        if (stored.is_mute) { stored.is_mute = false; VoiceChat::peerPreferences.Set(id, stored); }
    }
}
static void TableSetMute(uint64_t id, const std::string& name, int bits, bool on) {   // from the player list: one or several kinds, one pop-up
    int changed = 0;
    for (int bit : {1, 2, 4}) if (bits & bit) { if (on && (VoiceChat::BlockOf(id) & bit)) continue; SetPlayerMute(id, bit, on); changed |= bit; }
    if (!changed) return;
    const std::string who = HideName(name.empty() ? std::string("Player") : name);
    Notify(on ? "MUTED" : "UNMUTED", (who + ": " + MuteKindsText(changed) + (on ? ", " + MuteWhenText(id) : std::string(" back on"))).c_str(), 3);
}
static void ToggleOpponentMute() {   // key: mute / unmute the opponent's VOICE (same as the Voice box in the player list)
    VoiceChat::PeerView peer;
    { std::lock_guard lock(VoiceChat::presentationMutex); peer = VoiceChat::peerView; }
    if (!peer.steamId) { Notify("OPPONENT MUTE", "No opponent is connected right now.", 3); return; }
    if (VoiceChat::BlockOf(peer.steamId) & VoiceChat::BlockVoice) { Notify("OPPONENT IS BLOCKED", "Their voice is blocked. Remove the block in the Extras tab > PEOPLE: FRIENDS, MATCH HISTORY, STREAMER MODE.", 4); return; }
    const bool muted = VoiceChat::peerPreferences.Get(peer.steamId).is_mute;
    TableSetMute(peer.steamId, peer.name.empty() || peer.name == "Opponent" ? peer.gameName : peer.name, VoiceChat::BlockVoice, !muted);
}
// Who "everybody else" is: in a lobby every other player there, in a match the opponent.
static std::vector<std::pair<uint64_t, std::string>> OthersNow(bool& lobby, bool voiceKeyExcludesOpponent) {
    std::vector<std::pair<uint64_t, std::string>> out;
    VoiceChat::LoungeView lounge; VoiceChat::MatchVoicePair pair; VoiceChat::PeerView peer;
    { std::lock_guard lock(VoiceChat::presentationMutex); lounge = VoiceChat::loungeView; pair = VoiceChat::matchVoicePair; peer = VoiceChat::peerView; }
    lobby = VoiceChat::FreshLounge(lounge, GetTickCount64());
    if (lobby) {
        for (const auto& m : lounge.members) {
            if (m.self || !m.peer.steamId) continue;
            if (voiceKeyExcludesOpponent && pair.present && m.peer.steamId == pair.remote) continue;
            out.emplace_back(m.peer.steamId, m.peer.gameName.empty() ? m.peer.name : m.peer.gameName);
        }
    } else if (peer.steamId) out.emplace_back(peer.steamId, peer.name.empty() || peer.name == "Opponent" ? peer.gameName : peer.name);
    return out;
}
static void ToggleOthersMute() {   // key: mute / unmute the VOICE of everybody else in the lobby (not the opponent of the current match)
    bool lobby = false; const auto others = OthersNow(lobby, true);
    if (!lobby) { Notify("MUTE OTHERS", "You are not in a lobby right now.", 3); return; }
    bool anyOpen = false;
    for (const auto& [id, name] : others) if (!VoiceChat::peerPreferences.Get(id).is_mute) anyOpen = true;
    int count = 0;
    for (const auto& [id, name] : others) {
        const bool tempMuted = (VoiceChat::TempMuteOf(id) & VoiceChat::BlockVoice) != 0;
        if (anyOpen ? !VoiceChat::peerPreferences.Get(id).is_mute : tempMuted) { SetPlayerMute(id, VoiceChat::BlockVoice, anyOpen); ++count; }
    }
    if (anyOpen) Notify("MUTE OTHERS", count ? (std::to_string(count) + " other lobby player(s) muted (voice), until the next match loads").c_str() : "Nobody else to mute", 3);
    else Notify("MUTE OTHERS", count ? "Other lobby players unmuted (voice)" : "Nothing to unmute from here (they are blocked or muted in your saved settings)", 3);
}
static void ToggleOppTextMute() {   // key: mute / unmute the TEXT of the player I am in a match with (not the lobby)
    VoiceChat::PeerView peer;
    { std::lock_guard lock(VoiceChat::presentationMutex); peer = VoiceChat::peerView; }
    if (!peer.steamId) { Notify("OPPONENT'S TEXT", "No opponent is connected right now (this key only works in a match).", 3); return; }
    if (VoiceChat::BlockOf(peer.steamId) & VoiceChat::BlockText) { Notify("OPPONENT IS BLOCKED", "Their text is blocked. Remove the block in the Extras tab > PEOPLE: FRIENDS, MATCH HISTORY, STREAMER MODE.", 4); return; }
    const bool muted = (VoiceChat::TempMuteOf(peer.steamId) & VoiceChat::BlockText) != 0;
    TableSetMute(peer.steamId, peer.name.empty() || peer.name == "Opponent" ? peer.gameName : peer.name, VoiceChat::BlockText, !muted);
}
static void ToggleOthersTextMute() {   // key: mute / unmute the TEXT of the opponent (match) or of everybody else (lobby)
    bool lobby = false; const auto others = OthersNow(lobby, false);
    if (others.empty()) { Notify("MUTE TEXT", "Nobody to mute right now.", 3); return; }
    bool anyOpen = false;
    for (const auto& [id, name] : others) if (!(VoiceChat::MuteOf(id) & VoiceChat::BlockText)) anyOpen = true;
    int count = 0;
    for (const auto& [id, name] : others) {
        if (anyOpen) { if (!(VoiceChat::MuteOf(id) & VoiceChat::BlockText)) { SetPlayerMute(id, VoiceChat::BlockText, true); ++count; } }
        else if (VoiceChat::TempMuteOf(id) & VoiceChat::BlockText) { SetPlayerMute(id, VoiceChat::BlockText, false); ++count; }
    }
    const char* title = lobby ? "EVERYBODY ELSE'S TEXT" : "OPPONENT'S TEXT";
    if (anyOpen) Notify(title, count ? (lobby ? std::to_string(count) + " player(s) muted (text), until the next match loads" : std::string("Muted (text), until the next match loads")).c_str() : "Nothing to mute", 3);
    else Notify(title, count ? "Unmuted (text)" : "Nothing to unmute from here (they are blocked in your block list)", 3);
}
// Per frame: a new match is loading -> session mutes without "until restart" are dropped.
static void MuteTick() {
    static uint64_t lastSince = 0;
    uint64_t since = 0; bool present = false;
    { std::lock_guard lock(VoiceChat::presentationMutex); since = VoiceChat::matchVoicePair.since; present = VoiceChat::matchVoicePair.present; }
    if (present && since && since != lastSince) { lastSince = since; VoiceChat::TempMuteMatchChanged(); if (Ex.micTestAutoOff) VoiceChat::microphoneTest = false; }   // "Turn the mic test off when a match begins" tickbox (Voice tab)
}
static bool IsTextKey(int k) { if (hk::Mods(k)) return false; return (k >= 0x30 && k <= 0x5A) || k == VK_SPACE || (k >= 0xBA && k <= 0xE2); }
static void OpenChat(); static void CloseChat(); static void ToggleChatMute(); static void SetMyTextMute(bool on); static void ToggleMyTextMute(); static void DrawPeopleList(bool fromCamera);
static void GfxToggle(); static void GfxShot(); static void GfxNextLook();   // defined in GfxUI.h
static void ToggleCamMaster(); static void ToggleMyCam(); static void ToggleOppCam(); static void CamLogMark(); static void CamQualityStep(int dir); static void CamQualityPanic();
static void PollExtraKeys(const ImGuiIO& io) {
    static std::array<bool, 256> prev{}; static std::array<bool, 256> edgeNow{}; static std::array<uint32_t, 256> edgeStamp{}; static uint32_t frameNo = 0;
    DWORD process = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &process);
    const bool focused = process == GetCurrentProcessId();
    if (!isOpen || !focused) bindingExtra = 0;
    if (bindingExtra) {
        for (int key = 8; key < 255; ++key) {
            const bool down = (GetAsyncKeyState(key) & 0x8000) != 0;
            const bool edge = down && !prev[key];
            prev[key] = down;
            if (!edge || !focused) continue;
            if (key == VK_ESCAPE) { bindingExtra = 0; break; }
            int* target = ExtraKeyPtr(bindingExtra);
            if (key == VK_BACK) { if (target) *target = 0; bindingExtra = 0; SaveAllSettings(); break; }
            if (!IsUsableMenuKey(key) && key != hk::Vk(globals::openMenuKey)) continue;
            const int combo = key | hk::HeldMods();   // Ctrl / Alt / Shift that are held while the key goes down become part of the hotkey
            if (hk::Forbidden(combo)) continue;
            RequestAssignKey(bindingExtra, combo);
            bindingExtra = 0; break;
        }
        return;
    }
    ++frameNo;
    const auto edge = [&](int key) {   // true once when the key goes down while exactly its modifiers are held; the key's own state is read once per frame, however many actions use that key (F7, Ctrl + F7 ...)
        if (!hk::Valid(key)) return false;
        const int vk = hk::Vk(key);
        if (edgeStamp[vk] != frameNo) { edgeStamp[vk] = frameNo; const bool down = (GetAsyncKeyState(vk) & 0x8000) != 0; edgeNow[vk] = down && !prev[vk]; prev[vk] = down; }
        return edgeNow[vk] && hk::ModsExact(key);
    };
    const bool lvk = edge(Ex.liveKey);   // live chat box on / off
    const bool pwa = edge(Ex.procKey), pwh = edge(Ex.procHeavyKey), pwp = edge(Ex.popKey);   // pause / resume all background features, or only the heavier ones
    const bool lwk = edge(Ex.logsOffKey), lok = edge(Ex.logsOnKey), mkk = edge(Ex.markKey);   // turn all logs off / light+medium on / mark this moment
    const bool a = edge(Ex.muteSelfKey), b = edge(Ex.muteOppKey), c = edge(Ex.chatKey), d = edge(Ex.muteOthersKey), e = edge(Ex.latencyKey), f = edge(Ex.textMuteKey), tm = edge(Ex.textMineKey), to = edge(Ex.textOthersKey), tp = edge(Ex.textOppKey);
    const bool g = edge(Ex.camKey), h = edge(Ex.camMineKey), j = edge(Ex.camOppKey), k = edge(Ex.camMarkKey), qd = edge(Ex.camQualDownKey), qu = edge(Ex.camQualUpKey), qp = edge(Ex.camQualPanicKey), lk = edge(Ex.loungeKey), wk = edge(Ex.webKey), gk = edge(Ex.gfx.key), gs = edge(Ex.gfx.shotKey), gn = edge(Ex.gfx.nextKey), m1 = edge(Ex.mvs.keyP1), m2 = edge(Ex.mvs.keyP2), r1 = edge(Ex.mvs.keyRecGo), r2 = edge(Ex.mvs.keyRecStop), op = edge(Ex.mvs.keyOnPlay);
    if (!focused) return;
    // The chat key toggles the box: press again to close it (unless it is a letter / number key, which you may want to type).
    if (chatOpen) { if (c && !IsTextKey(Ex.chatKey)) CloseChat(); return; }
    if (io.WantTextInput) return;
    if (wk) WebToggleLayout();
    if (gk) GfxToggle();
    if (gs) GfxShot();
    if (gn) GfxNextLook();
    if (m1) MvsHotkeyApply(0);
    if (m2) MvsHotkeyApply(1);
    if (r1) MvsHotkeyRecord(true);
    if (r2) MvsHotkeyRecord(false);
    if (op) MvsHotkeyOnPlay();
    if (edge(Ex.mvs.keyRestore)) MvsRestoreNow();
    NewKeysPoll(edge);
    for (int q = 0; q < 4; ++q) if (Ex.mvs.stepKey[q / 2][q % 2] && edge(Ex.mvs.stepKey[q / 2][q % 2])) MvsPresetStep(q / 2, (q % 2) ? 1 : -1);
    for (int sc = 0; sc < 2; ++sc) for (int i = 0; i < 10; ++i) if (Ex.mvs.preKey[sc][i] && edge(Ex.mvs.preKey[sc][i])) MvsPresetActivate(sc, i);
    if (lk) { Ex.loungeLimit = !Ex.loungeLimit; ExtrasApplyRuntime(); SaveAllSettings(); Notify(Ex.loungeLimit ? "LOBBY DISTANCE ON" : "LOBBY DISTANCE OFF", Ex.loungeLimit ? "You only hear players within your distance." : "You hear everybody in the lobby.", 3); }
    if (g) ToggleCamMaster();
    if (h) ToggleMyCam();
    if (j) ToggleOppCam();
    if (k) CamLogMark();
    if (qd) CamQualityStep(-1);
    if (qu) CamQualityStep(1);
    if (qp) CamQualityPanic();
    if (lok) { const int n = LwApplyAll(1); LwArm(); Notify("LOGS ON", n ? (std::to_string(n) + " light / medium log(s) switched on. Turn them off when you are done.").c_str() : "The light and medium logs were already on.", 4); }
    if (mkk) LwMarkNow();
    if (pwa) PwKeyAll(); if (pwh) PwKeyHeavy(); if (pwp) PopKeyMute();
    if (lwk) { const int n = LwAllOffNow(); Notify("ALL LOGS OFF", n ? (std::to_string(n) + " log(s) switched off. The files stay where they are.").c_str() : "No log was running.", 3); }
    if (lvk) { Ex.liveChat = !Ex.liveChat; SaveAllSettings(); Notify(Ex.liveChat ? "LIVE CHAT BOX ON" : "LIVE CHAT BOX OFF", Ex.liveChat ? "Messages show in the live chat box." : "Messages show as normal chat lines again.", 3); }
    if (a) SetMicrophoneMuted(!VoiceChat::microphoneMuted.load());
    if (b) ToggleOpponentMute();
    if (d) ToggleOthersMute();
    if (e) CycleLatencyProfile();
    if (f) ToggleChatMute();
    if (tm) ToggleMyTextMute();
    if (to) ToggleOthersTextMute();
    if (tp) ToggleOppTextMute();
    if (c && Ex.chat) {
        if (chatMuted) { if (Ex.textMuteReminder) Notify("TEXT CHAT IS OFF", ("You turned text chat off. Turn it back on with " + (Ex.textMuteKey ? HotkeyName(Ex.textMuteKey) : std::string("the Voice, Effects & Text tab (Text chat)")) + ".").c_str(), 4); }
        else if (VoiceChat::chatSendMuted.load()) { if (Ex.textMuteReminder) Notify("YOU MUTED YOUR TEXT", ("Your messages are not sent. Unmute: " + (Ex.textMineKey ? HotkeyName(Ex.textMineKey) + " or the" : std::string("the")) + " Text box on your row (Voice, Effects & Text tab).").c_str(), 4); }
        else OpenChat();
    }
}
static std::vector<VoiceChat::ChatLine> chatLines;
// ---- the live chat box: at most 15 lines in memory, this match only (cleared when a match starts or ends), nothing is saved or sent from here
struct LiveLine { std::string from, text; uint64_t at = 0; bool mine = false; };
static std::vector<LiveLine> liveBuf; static int liveTabFrame = -100;   // liveTabFrame: the frame in which TEXT CHAT > General was drawn (the live box shows its move-frame and sample only then)
static void LiveAdd(const std::string& from, const std::string& text, bool mine, uint64_t now) { if (!Ex.liveChat) return; liveBuf.push_back({from, text, now, mine}); while (liveBuf.size() > 15) liveBuf.erase(liveBuf.begin()); }
static void ToggleChatMute() {
    chatMuted = !chatMuted;
    if (chatMuted) { chatLines.clear(); CloseChat(); }
    ExtrasApplyRuntime();
    if (!chatMuted && VoiceChat::chatSendMuted.load()) {
        Notify("TEXT CHAT ON - YOUR TEXT IS MUTED", "You see messages again, but your own messages are still not sent. To unmute: Voice, Effects & Text tab > Participants list > your row > untick the Text box (or your 'Mute / unmute MY text chat' key).", 6);
        return;
    }
    Notify(chatMuted ? "TEXT CHAT MUTED" : "TEXT CHAT ON", chatMuted ? "You will not see or send text messages. Pro opponents see that chat is off." : "Text chat is back on.", 3);
}
static void SetMyTextMute(bool on) {   // "mute my text": my messages are not sent (session only); opponents see that my chat is off
    VoiceChat::chatSendMuted = on;
    if (on) CloseChat();
    ExtrasApplyRuntime();
    Notify(on ? "MY TEXT MUTED" : "MY TEXT ON", on ? ("Your messages are not sent and Pro opponents see your chat is off. Unmute: " + (Ex.textMineKey ? HotkeyName(Ex.textMineKey) + " or the" : std::string("the")) + " Text box on your row.").c_str() : "Your messages are sent again.", 4);
}
static void ToggleMyTextMute() { SetMyTextMute(!VoiceChat::chatSendMuted.load()); }
// a slider with a small reset button in front of it ("R": back to the default value). Call SetNextItemWidth first as for any slider.
static bool RSlider(const char* label, int* v, int lo, int hi, int def, const char* fmt = "%d") {
    ImGui::PushID(label); const bool atDef = *v == def; bool ch = false;
    ImGui::BeginDisabled(atDef); if (ImGui::SmallButton("R")) { *v = def; ch = true; } ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) { ImGui::BeginTooltip(); ImGui::Text("Back to the default (%d)", def); ImGui::EndTooltip(); }
    ImGui::SameLine(0, 4); if (ImGui::SliderInt(label, v, lo, hi, fmt)) ch = true; ImGui::PopID(); return ch;
}
static void HotkeyRow(const char* label, int id, int* key, const char* tip) {
    ImGui::PushID(id + 100);
    ImGui::Text("%s: %s", label, HotkeyName(*key).c_str());
    Tip(tip);
    ImGui::SameLine();
    if (ImGui::Button(bindingExtra == id ? "Press a key, or hold Ctrl / Alt / Shift and press a key (Esc cancels, Backspace clears)" : "Assign")) { bindingExtra = id; bindingMicrophoneKey = false; bindingMenuKey = false; }
    ImGui::SameLine();
    if (ImGui::Button("Clear")) { *key = 0; if (bindingExtra == id) bindingExtra = 0; SaveAllSettings(); }
    ImGui::PopID();
}

static void OverlayKeysUI() {   // the three overlay-window hotkeys, shown in VOICE CHAT > Latency & Diagnostics > OVERLAY WINDOW. Not assigned by default.
    HotkeyRow("Full screen key", 93, &Ex.keyFull, "Key that switches the overlay between full screen and its previous size (same as the full-screen button in the header). Only works while the overlay is open.");
    HotkeyRow("Bigger menu size key", 94, &Ex.keySizeUp, "Each press makes the menu one size bigger (Extra small, Small, Medium, Large, Extra large, Huge). Works any time.");
    HotkeyRow("Smaller menu size key", 95, &Ex.keySizeDn, "Each press makes the menu one size smaller. Works any time.");
}
// The streamer-mode hotkey (id 92): shown under every Streamer mode tickbox (Extras, Tournament, Camera) and in the header of the overlay. One key, one setting. Not assigned by default.
static void StreamerKeyRow(const char* id) {
    ImGui::PushID(id); ImGui::Indent(ImGui::GetFontSize() * 1.2f);
    ImGui::TextDisabled("Streamer mode key: %s", Ex.keyStreamer ? HotkeyName(Ex.keyStreamer).c_str() : "not assigned");
    Tip("Hotkey that switches streamer mode on / off (the same switch everywhere, including the Streamer tickbox in the header). Not assigned by default. A short on-screen message tells you the new state.");
    ImGui::SameLine();
    if (ImGui::SmallButton(bindingExtra == 92 ? "Press a key, or hold Ctrl / Alt / Shift and press a key (Esc cancels)##skey" : "Assign key##skey")) { bindingExtra = 92; bindingMicrophoneKey = false; bindingMenuKey = false; }
    Tip("Click, then press the key (Ctrl / Alt / Shift combinations work, for example Ctrl + F9). If the key is already used you are asked first.");
    ImGui::SameLine();
    ImGui::BeginDisabled(Ex.keyStreamer == 0 && bindingExtra != 92);
    if (ImGui::SmallButton("Reset key##skey")) { Ex.keyStreamer = 0; if (bindingExtra == 92) bindingExtra = 0; SaveAllSettings(); }
    ImGui::EndDisabled(); Tip("Removes the streamer-mode hotkey (back to not assigned).");
    ImGui::Unindent(ImGui::GetFontSize() * 1.2f); ImGui::PopID();
}

// ------------------------------------------------------------------ text chat
#include "ChatLogCore.h"   // the word filter and the saved chat log (no drawing)
static char chatBuf[201];
static int chatFrames = 0;
static bool chatActive = false;
static bool chatEscPrev = false, chatMousePrev = false;
static uint64_t chatPreviewUntil = 0, chatActivityAt = 0;
static char chatPrev[201];
static void OpenChat() {
    if (Ex.chatBlockMode >= 1) mousehooks::EnsureKeyboardHooks();
    if (Ex.chatBlockMode >= 2) mousehooks::EnsurePadHooks();
    chatOpen = true; chatBuf[0] = 0; chatPrev[0] = 0; chatFrames = 0; chatActive = false; chatActivityAt = GetTickCount64();
    // Start from a clean input state: ImGui only sees window messages while the menu or chat is open, so after a while
    // it can hold stale key / focus state (this made the box close the instant it opened).
    ImGuiIO& io = ImGui::GetIO();
    io.AddFocusEvent(true); io.ClearInputKeys(); io.ClearInputMouse();
    chatEscPrev = (GetAsyncKeyState(VK_ESCAPE) & 0x8000) != 0;
    chatMousePrev = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
}
static void CloseChat() { chatOpen = false; chatBuf[0] = 0; }
static std::string ClConsoleName(uint64_t key, const std::string& plat, const std::string& tekken12);   // MatchesUI.h: the name of a console opponent
// A copy of what the chat needs to know about the match and the lobby. It is refreshed without waiting (try-lock): the voice thread can hold the lock for a long time, and the chat must never make the game's frame wait for it.
struct ChatCtx { VoiceChat::PeerView peer; VoiceChat::LoungeView lounge; bool pairPresent = false, pairSteam = false; uint64_t pairRemote = 0, pairKey = 0, pairSince = 0, at = 0; std::string pairPlat, pairTekken; };
static ChatCtx chatCtx;
static bool ChatCtxRefresh(uint64_t now, bool force) {
    if (!force && now - chatCtx.at < 250) return true;
    std::unique_lock<std::mutex> lock(VoiceChat::presentationMutex, std::try_to_lock); if (!lock.owns_lock()) return false;   // busy: the last copy is used
    chatCtx.peer = VoiceChat::peerView; chatCtx.lounge = VoiceChat::loungeView; const auto& mp = VoiceChat::matchVoicePair;
    chatCtx.pairPresent = mp.present; chatCtx.pairSteam = mp.steam; chatCtx.pairRemote = mp.remote; chatCtx.pairKey = mp.remoteKey; chatCtx.pairSince = mp.since; chatCtx.pairPlat = mp.remotePlat; chatCtx.pairTekken = mp.remoteTekken; chatCtx.at = now;
    return true;
}
static void SendChat() {
    std::string text = chatBuf;
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.back()))) text.pop_back();
    size_t start = 0; while (start < text.size() && std::isspace(static_cast<unsigned char>(text[start]))) ++start;
    text = text.substr(start);
    CloseChat();
    if (text.empty()) return;
    const auto now = GetTickCount64(); ChatCtxRefresh(now, true);
    const VoiceChat::PeerView& peer = chatCtx.peer;
    if (Ex.cfMine) text = ChatFilter(text, true);   // "also clean what I send": the filtered text is what leaves and what is shown / saved
    { std::lock_guard lock(VoiceChat::chatMutex); if (VoiceChat::chatOutbox.size() < 8) VoiceChat::chatOutbox.push_back(text); }
    {   // whose chat is my message part of? the opponent's (a Steam player or a console player); with nobody connected: a lobby (id 1) or myself (id 2, "talking to yourself")
        const VoiceChat::LoungeView& lg = chatCtx.lounge;
        std::string myName; for (const auto& m : lg.members) if (m.self) { myName = !m.peer.gameName.empty() ? m.peer.gameName : (m.peer.name != "Opponent" ? m.peer.name : std::string()); break; }
        const bool inLg = VoiceChat::FreshLounge(lg, now); int others = 0; for (const auto& m : lg.members) if (!m.self) ++others;
        const long long unixNow = static_cast<long long>(std::time(nullptr));
        // 1 = in a match (the opponent is connected), 2 = in a lobby with other players, 3 = alone in a lobby, 4 = nobody connected (menus, warm-up). Counts only; written to t8chatlog.log when that log is on, so the guess can be checked.
        uint64_t oppId = peer.steamId; bool oppConsole = false;   // the match information first (it knows console opponents too), then the voice connection
        if (chatCtx.pairPresent) { if (chatCtx.pairSteam && chatCtx.pairRemote) oppId = chatCtx.pairRemote; else if (!chatCtx.pairSteam && chatCtx.pairKey) { oppId = chatCtx.pairKey; oppConsole = true; } }
        const int situation = oppConsole ? 5 : oppId ? 1 : (inLg && others > 0) ? 2 : inLg ? 3 : 4;
        ClLog("my message: situation %lld (1 match with a Steam player, 2 lobby with others, 3 alone in a lobby, 4 nobody connected, 5 match with a console player), other players in the lobby list: %lld", situation, others);
        if (situation == 5) { if (Ex.clConsole) ClAdd(oppId, ClConsoleName(oppId, chatCtx.pairPlat, chatCtx.pairTekken), true, text, unixNow); }   // a console opponent: only when that tickbox is ticked (never into the chat with myself)
        else if (situation == 1) ClAdd(oppId, oppId == peer.steamId ? ((!peer.name.empty() && peer.name != "Opponent") ? peer.name : peer.gameName) : VoiceChat::HistName(oppId), true, text, unixNow);
        else if (situation == 2) ClAdd(1, std::string(), true, text, unixNow, 0, myName);   // the shared Lobby chat
        else ClAdd(2, myName, true, text, unixNow);   // talking to myself (only kept when that tickbox is ticked)
    }
    chatLines.push_back({"You", text, now, true}); LiveAdd("You", text, true, now);
    if (!peer.steamId) chatLines.push_back({"", "(no opponent is connected - only you can see this)", now, true});   // (a console opponent counts as not connected: the text chat only travels between Pro mods)
    if (chatLines.size() > 6) chatLines.erase(chatLines.begin());
}
// Chat text styles: 0 normal, 1 bold, 2 italic, 3 bold italic, 4 extra bold, 5 outlined, 6 shadow, 7-10 other Windows fonts (Impact, Arial Black, Segoe UI Bold, Verdana Bold).
static const char* const kChatStyleNames[] = {"Normal", "Bold", "Italic", "Bold italic", "Extra bold", "Outlined", "Shadow", "Impact", "Arial Black", "Segoe UI Bold", "Verdana Bold"};
constexpr int kChatStyleCount = 11;
static ImFont* ChatFontFor(int style, ImFont* fallback) {
    if (style >= 7 && style <= 10 && chatExtraFonts[style - 7]) return chatExtraFonts[style - 7];
    return fallback;
}
static void AddStyledText(ImDrawList* draw, ImFont* font, float size, ImVec2 pos, ImU32 col, const char* text, float wrap, int style) {
    const bool bold = style == 1 || style == 3, italic = style == 2 || style == 3;
    const int v0 = draw->VtxBuffer.Size;
    const ImU32 dark = IM_COL32(0, 0, 0, (col >> IM_COL32_A_SHIFT) & 0xFF);
    if (style == 5) { const float o = size * 0.05f; for (const ImVec2 d : {ImVec2(-o, 0), ImVec2(o, 0), ImVec2(0, -o), ImVec2(0, o)}) draw->AddText(font, size, ImVec2(pos.x + d.x, pos.y + d.y), dark, text, nullptr, wrap); }
    if (style == 6) draw->AddText(font, size, ImVec2(pos.x + size * 0.07f, pos.y + size * 0.07f), dark, text, nullptr, wrap);
    const int v1 = draw->VtxBuffer.Size; (void)v1;
    draw->AddText(font, size, pos, col, text, nullptr, wrap);
    if (style == 4) { draw->AddText(font, size, ImVec2(pos.x + size * 0.05f, pos.y), col, text, nullptr, wrap); draw->AddText(font, size, ImVec2(pos.x + size * 0.10f, pos.y), col, text, nullptr, wrap); }
    if (bold) draw->AddText(font, size, ImVec2(pos.x + size * 0.045f, pos.y), col, text, nullptr, wrap);
    if (italic) for (int i = v0; i < draw->VtxBuffer.Size; ++i) { auto& v = draw->VtxBuffer[i]; v.pos.x += (pos.y + size - v.pos.y) * 0.22f; }
}
static std::string TrimName(const std::string& s, size_t keep = 7) {   // first few letters of a (UTF-8) name
    size_t i = 0, n = 0;
    while (i < s.size() && n < keep) { const unsigned char c = static_cast<unsigned char>(s[i]); i += c < 0x80 ? 1 : (c >> 5) == 6 ? 2 : (c >> 4) == 14 ? 3 : 4; ++n; }
    return s.substr(0, (std::min)(i, s.size()));
}
// Steam name of a chat sender (lobby member or match opponent). Unknown names become "Opponent" (match) or "Player N" (lobby).
static std::string ChatNameFor(uint64_t id, const VoiceChat::PeerView& peer, const VoiceChat::LoungeView& lounge, bool inLounge) {
    static std::map<uint64_t, int> numbers;
    const auto pick = [](const VoiceChat::PeerView& p) { return (!p.name.empty() && p.name != "Opponent") ? p.name : p.gameName; };
    std::string name;
    if (id && id == peer.steamId) name = pick(peer);
    if (name.empty() && inLounge) for (const auto& m : lounge.members) if (m.peer.steamId == id) { name = pick(m.peer); break; }
    if (name.empty()) {
        if (!inLounge) return "Opponent";
        auto it = numbers.find(id);
        if (it == numbers.end()) it = numbers.emplace(id, static_cast<int>(numbers.size()) + 2).first;
        return "Player " + std::to_string(it->second);
    }
    return TrimName(HideName(name));
}
// The sender's real (untrimmed, not hidden) name for the saved log; empty when it is not known yet.
static std::string ChatRealNameFor(uint64_t id, const VoiceChat::PeerView& peer, const VoiceChat::LoungeView& lounge, bool inLounge) {
    const auto pick = [](const VoiceChat::PeerView& p) { return (!p.name.empty() && p.name != "Opponent") ? p.name : p.gameName; };
    std::string name; if (id && id == peer.steamId) name = pick(peer);
    if (name.empty() && inLounge) for (const auto& m : lounge.members) if (m.peer.steamId == id) { name = pick(m.peer); break; }
    if (name.empty() && id) name = VoiceChat::HistName(id);
    return name;
}
static void DrawLiveChat(const ImGuiIO& io, ImFont* font, uint64_t now) {
    if (io.DisplaySize.x <= 0 || io.DisplaySize.y <= 0) return;
    { static uint64_t since = 0; static bool present = false;   // this match only: empty when a match starts, gone when it ends
      if (chatCtx.pairPresent && chatCtx.pairSince != since) { since = chatCtx.pairSince; liveBuf.clear(); }
      if (present && !chatCtx.pairPresent) liveBuf.clear();
      present = chatCtx.pairPresent; }
    static const int kSecs[] = {5, 8, 15, 30, 0};
    const uint64_t lifeMs = static_cast<uint64_t>(kSecs[std::clamp(Ex.liveFade, 0, 4)]) * 1000; const bool always = lifeMs == 0;
    while (static_cast<int>(liveBuf.size()) > Ex.liveMax) liveBuf.erase(liveBuf.begin());
    if (!always) std::erase_if(liveBuf, [&](const LiveLine& l) { return now - l.at > lifeMs; });
    const bool preview = now < chatPreviewUntil;
    std::vector<LiveLine> shown;
    if (preview) { shown = {{"You", "good luck, have fun!", now, true}, {"Opponent", "you too, ready?", now, false}, {"Player 2", "me too, I am in!", now, false}, {"You", "first to three?", now, true}, {"Opponent", "sure, let's go", now, false}}; while (static_cast<int>(shown.size()) > Ex.liveMax) shown.erase(shown.begin()); }
    else shown = liveBuf;
    const bool onTab = isOpen && ImGui::GetFrameCount() - liveTabFrame <= 2;   // the menu is open on TEXT CHAT > General: only there the box shows its frame and can be moved
    const bool dragOk = Ex.liveDrag == 0 && (onTab || (!isOpen && Ex.liveDragGame && ovLiveActive));   // locked = never; otherwise on that page, or with the menu closed when that tickbox is ticked (needs the live mouse)
    const bool hint = shown.empty() && onTab && Ex.liveDrag == 0;   // an empty box would be impossible to grab: a small sample shows on that page
    if (shown.empty() && !hint) return;
    if (hint) shown.push_back({"Live chat", "drag me where you want the chat", now, false});
    if (!font) font = ImGui::GetFont();
    font = ChatFontFor(Ex.chatStyle, font);
    const float scale = std::clamp(io.DisplaySize.y / 1080.0f, .75f, 1.5f) * std::clamp(Ex.liveFont, 50, 250) / 100.0f;
    const float fs = 18.0f * scale, pad = 8.0f * scale, gap = 3.0f * scale;
    const float W = std::clamp(io.DisplaySize.x * Ex.liveW / 100.0f, 120.0f, io.DisplaySize.x - 8.0f);
    struct Row { std::string name; float nameW = 0, h = 0, a = 1; };
    std::vector<Row> rows; rows.reserve(shown.size()); float total = pad * 2.0f - gap, maxA = 0;
    for (const auto& l : shown) {
        Row r; if (Ex.liveNames && !l.from.empty()) r.name = l.from + ": ";
        r.nameW = r.name.empty() ? 0.0f : font->CalcTextSizeA(fs, (std::numeric_limits<float>::max)(), 0.0f, r.name.c_str()).x;
        const ImVec2 ts = font->CalcTextSizeA(fs, (std::numeric_limits<float>::max)(), (std::max)(40.0f, W - pad * 2.0f - r.nameW), l.text.c_str());
        r.h = (std::max)(ts.y, fs);
        const float age = static_cast<float>(now - l.at) / 1000.0f;
        r.a = (preview || hint || always) ? 1.0f : std::clamp((static_cast<float>(lifeMs) / 1000.0f - age) / 0.6f, 0.0f, 1.0f);
        if (!preview && !hint) r.a = (std::min)(r.a, std::clamp(age / 0.15f + 0.01f, 0.0f, 1.0f));   // a short fade-in (the samples are fully visible at once)
        total += r.h + gap; maxA = (std::max)(maxA, r.a); rows.push_back(std::move(r));
    }
    const float anchor = io.DisplaySize.y * Ex.liveY / 100.0f;
    const float top = std::clamp(Ex.liveDir == 0 ? anchor - total : anchor, 2.0f, (std::max)(2.0f, io.DisplaySize.y - total - 2.0f));
    const float x0 = std::clamp(io.DisplaySize.x * Ex.liveX / 100.0f - W * 0.5f, 0.0f, (std::max)(0.0f, io.DisplaySize.x - W));
    const ImVec2 mn(std::round(x0), std::round(top)), mx(mn.x + W, mn.y + total);
    auto* draw = ImGui::GetForegroundDrawList();
    if (Ex.liveBg > 0) draw->AddRectFilled(mn, mx, IM_COL32(0, 0, 0, static_cast<int>(Ex.liveBg / 100.0f * 255.0f * maxA)), 6.0f * scale);
    OvBusyAdd(mn, mx);
    if (dragOk) draw->AddRect(mn, mx, IM_COL32(255, 255, 255, isOpen ? 110 : 70), 6.0f * scale, 0, 1.0f);   // a thin frame shows that it can be moved (only on the TEXT CHAT > General page, or in game when moving with the menu closed is allowed)
    const float off = (std::max)(1.0f, fs * 0.06f);
    const auto text = [&](ImVec2 p, const char* t, ImU32 col, float wrap, float a) {
        if (Ex.liveOutline) { const ImU32 dk = IM_COL32(0, 0, 0, static_cast<int>(210.0f * a)); for (const ImVec2 d : {ImVec2(-off, 0), ImVec2(off, 0), ImVec2(0, -off), ImVec2(0, off)}) draw->AddText(font, fs, ImVec2(p.x + d.x, p.y + d.y), dk, t, nullptr, wrap); }
        AddStyledText(draw, font, fs, p, col, t, wrap, Ex.chatStyle);
    };
    float y = mn.y + pad;
    for (size_t k = 0; k < shown.size(); ++k) {
        const size_t i = Ex.liveDir == 0 ? k : shown.size() - 1 - k;   // newest at the bottom: oldest first; newest at the top: newest first
        const LiveLine& l = shown[i]; const Row& r = rows[i];
        const int* side = l.mine ? Ex.liveMeCol : Ex.liveOppCol; const int* tc = Ex.liveNames ? Ex.liveTextCol : side;
        const auto col = [&](const int* c) { return IM_COL32(c[0], c[1], c[2], static_cast<int>(255.0f * r.a)); };
        if (!r.name.empty()) text(ImVec2(mn.x + pad, y), r.name.c_str(), col(side), 0.0f, r.a);
        text(ImVec2(mn.x + pad + r.nameW, y), l.text.c_str(), col(tc), (std::max)(40.0f, W - pad * 2.0f - r.nameW), r.a);
        y += r.h + gap;
    }
    if (dragOk) {
        if (!isOpen) OvLiveRegister(mn, mx);   // the game gives the mouse up while the pointer is over the box
        static bool dragging = false;
        const bool over = io.MousePos.x >= mn.x && io.MousePos.x <= mx.x && io.MousePos.y >= mn.y && io.MousePos.y <= mx.y;
        if (!dragging && !sideMenuOpen && over && ImGui::IsMouseClicked(0) && !io.WantCaptureMouse) dragging = true;
        if (dragging) {
            if (ImGui::IsMouseDown(0)) { Ex.liveX = std::clamp(static_cast<int>(std::lround(io.MousePos.x / io.DisplaySize.x * 100.0f)), 0, 100); Ex.liveY = std::clamp(static_cast<int>(std::lround((io.MousePos.y + (Ex.liveDir == 0 ? 0.5f : -0.5f) * total) / io.DisplaySize.y * 100.0f)), 5, 100); }
            else { dragging = false; SaveAllSettings(); }
        }
    }
}
static void DrawChat(const ImGuiIO& io, ImFont* font) {
    ClTick(GetTickCount64());   // saves a finished chat in the background (see ChatLogCore.h)
    if (!Ex.chat) { chatLines.clear(); return; }
    const auto now = GetTickCount64();
    if (chatOpen) ChatCtxRefresh(now, false);   // while typing, the match / lobby copy is kept fresh (4 times a second) so pressing Enter never has to wait
    {
        std::vector<VoiceChat::ChatLine> in;
        { std::lock_guard lock(VoiceChat::chatMutex); in.swap(VoiceChat::chatInbox); }
        if (!in.empty()) {
            ChatCtxRefresh(now, true); const VoiceChat::PeerView& peer = chatCtx.peer; const VoiceChat::LoungeView& lounge = chatCtx.lounge;   // (no waiting for the voice thread: the last copy is used when it is busy)
            const bool inLounge = VoiceChat::FreshLounge(lounge, now);
            for (auto& line : in) {
                std::string liveName;
                { const std::string real = ChatRealNameFor(line.id, peer, lounge, inLounge); liveName = real; const long long unixNow = static_cast<long long>(std::time(nullptr));
                  const std::string& keep = line.noSave ? std::string(kClNoSave) : line.text;   // the sender asked not to be saved: only a note is kept
                  ClAdd(line.id, real, false, keep, unixNow);   // the log keeps the real text; the filter only changes what is shown
                  if (inLounge && line.id != peer.steamId) ClAdd(1, std::string(), false, keep, unixNow, line.id, real); }   // in a lobby: also in the shared Lobby chat, with the sender's name
                line.from = ChatNameFor(line.id, peer, lounge, inLounge);
                line.text = ChatFilterFor(line.id, line.text, Ex.cfScreen);
                LiveAdd(liveName.empty() ? line.from : TrimName(HideName(liveName), 14), line.text, false, now);
                chatLines.push_back(std::move(line));
            }
            while (chatLines.size() > 30) chatLines.erase(chatLines.begin());
        }
    }
    const uint64_t life = static_cast<uint64_t>(std::clamp(Ex.chatSeconds, 2, 30)) * 1000;
    std::erase_if(chatLines, [&](const VoiceChat::ChatLine& l) { return now - l.at > life; });
    if (chatPreviewUntil == UINT64_MAX) { ChatCtxRefresh(now, false); if (chatCtx.pairPresent) chatPreviewUntil = 0; }   // a preview that stays on hides by itself when a real match starts
    if (!Ex.liveChat) liveBuf.clear();   // the live box starts empty when it is switched on
    else { ChatCtxRefresh(now, false); DrawLiveChat(io, font, now); return; }   // the live chat box replaces the plain chat lines
    const bool preview = now < chatPreviewUntil;
    std::vector<VoiceChat::ChatLine> shown = chatLines;
    if (preview) {   // 12 s: first half a 1v1 exchange, second half a lobby conversation
        shown.clear();
        if (chatPreviewUntil == UINT64_MAX ? ((now / 6000) % 2 == 0) : (chatPreviewUntil - now > 6000)) {   // (a preview that stays on alternates every 6 s)
            shown.push_back({"You", "sending a test message", now, true});
            shown.push_back({TrimName("SteamName"), "this is their reply", now, false});
        } else {
            shown.push_back({"You", "anyone up for a match?", now, true});
            shown.push_back({"Steam 1", "yes, I am in!", now, false});
            shown.push_back({"Steam 2", "me too", now, false});
        }
    }
    if (shown.empty() || io.DisplaySize.x <= 0 || io.DisplaySize.y <= 0) return;
    if (!font) font = ImGui::GetFont();
    font = ChatFontFor(Ex.chatStyle, font);
    const float scale = std::clamp(io.DisplaySize.y / 1080.0f, .75f, 1.5f) * std::clamp(Ex.chatFont, 50, 250) / 100.0f;
    const float textSize = 18 * scale, pad = 8 * scale, maxWidth = io.DisplaySize.x * 0.4f;
    const float bgAlpha = std::clamp(1.0f - Ex.chatTransparency / 100.0f, 0.0f, 1.0f);
    auto* draw = ImGui::GetForegroundDrawList();
    // First message at the chosen height, the next ones underneath it in the order they were sent. When the bottom of the
    // screen is reached, the remaining messages continue from the top of the screen (never over the first ones).
    const float startY = io.DisplaySize.y * Ex.chatY / 100.0f, topY = io.DisplaySize.y * 0.02f, bottomY = io.DisplaySize.y * 0.97f;
    float y = startY; bool wrapped = false, first = true;
    for (const auto& line : shown) {
        const std::string text = line.from.empty() ? line.text : line.from + ": " + line.text;
        const ImVec2 size = font->CalcTextSizeA(textSize, (std::numeric_limits<float>::max)(), maxWidth, text.c_str());
        const float age = static_cast<float>(now - line.at) / 1000.0f, fade = preview ? 1.0f : std::clamp((static_cast<float>(life) / 1000.0f - age) / 0.6f, 0.0f, 1.0f);
        const float w = size.x + pad * 2, h = size.y + pad * 2;
        if (y + h > bottomY) { if (wrapped) break; wrapped = true; y = topY; }
        if (wrapped && y + h > startY) break;
        const float x = std::clamp(io.DisplaySize.x * Ex.chatX / 100.0f - w * 0.5f, 0.0f, (std::max)(0.0f, io.DisplaySize.x - w));
        const ImVec2 mn(std::round(x), std::round(y)), mx(mn.x + w, mn.y + h);
        draw->AddRectFilled(mn, mx, Rgb(Ex.chatBg, bgAlpha * fade), 4 * scale);
        if (Ex.chatBorder) draw->AddRect(mn, mx, Rgb(Ex.chatBorderCol, fade), 4 * scale, 0, 1.0f);
        AddStyledText(draw, font, textSize, ImVec2(mn.x + pad, mn.y + pad), Rgb(Ex.chatTextCol, fade), text.c_str(), maxWidth, Ex.chatStyle);
        if (preview && first) PreviewDrag(mn, mx, Ex.chatX, Ex.chatY, 0);
        first = false;
        y += h + 6 * scale;
    }
}
static void DrawChatInput(const ImGuiIO& io) {
    if (!chatOpen) return;
    if (!Ex.chat || io.DisplaySize.x <= 0) { CloseChat(); return; }
    const float scale = std::clamp(io.DisplaySize.y / 1080.0f, .75f, 1.5f);
    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.66f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    const float boxScale = std::clamp(Ex.chatBoxSize, 10, 400) / 100.0f;   // "Chat box size" slider next to the chat key
    ImGui::SetNextWindowSize(ImVec2((std::min)(560.0f * scale * boxScale, io.DisplaySize.x - 40.0f), 0));
    if (chatFrames < 30 || !chatActive) ImGui::SetNextWindowFocus();
    const ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
        ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_AlwaysAutoResize;
    bool sent = false, active = true, hovered = true;
    if (ImGui::Begin("##t8chatinput", nullptr, flags)) {
        ImGui::SetWindowFontScale(boxScale);
        ImGui::TextDisabled("Chat to opponent (Pro build only)   Enter = send   Esc = cancel   Backspace = delete");
        if (Ex.chatBlockMode == 1) ImGui::TextDisabled("Game keyboard is paused while you chat");
        else if (Ex.chatBlockMode == 2) ImGui::TextDisabled("Game keyboard and controllers are paused while you chat");
        if (chatFrames < 3) chatBuf[0] = 0;
        if (chatFrames < 30 || !chatActive) ImGui::SetKeyboardFocusHere();
        ImGui::SetNextItemWidth(-1);
        sent = ImGui::InputText("##t8chatmsg", chatBuf, sizeof(chatBuf), ImGuiInputTextFlags_EnterReturnsTrue);
        // Only a real Enter key press counts (ignore a stale Enter state inside ImGui).
        if (sent && (chatFrames < 4 || !((GetAsyncKeyState(VK_RETURN) & 0x8000)))) sent = false;
        active = ImGui::IsItemActive();
        chatActive = active;
        hovered = ImGui::IsWindowHovered(ImGuiHoveredFlags_RootAndChildWindows);
    }
    ImGui::End();
    ++chatFrames;
    {   // closes by itself after a while with no typing (adjustable, or never)
        const auto now = GetTickCount64();
        if (strcmp(chatBuf, chatPrev) != 0) { memcpy(chatPrev, chatBuf, sizeof(chatBuf)); chatActivityAt = now; }
        if (!Ex.chatNever && !sent && now - chatActivityAt > static_cast<uint64_t>(std::clamp(Ex.chatIdle, 5, 120)) * 1000) { CloseChat(); return; }
    }
    if (sent) SendChat();
    else {
        // Real key / mouse state from Windows, with edge detection that starts from the state at the moment the box opened.
        const bool esc = (GetAsyncKeyState(VK_ESCAPE) & 0x8000) != 0, mouse = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
        const bool escEdge = esc && !chatEscPrev, mouseEdge = mouse && !chatMousePrev;
        chatEscPrev = esc; chatMousePrev = mouse;
        if (chatFrames > 5 && (escEdge || (mouseEdge && !hovered))) CloseChat();
    }
}
static void ResetLiveChat() {   // every live chat box option back to its default (off)
    const ExtrasCfg d;
    Ex.liveChat = d.liveChat; Ex.liveNames = d.liveNames; Ex.liveOutline = d.liveOutline; Ex.liveDragGame = d.liveDragGame; Ex.liveMax = d.liveMax; Ex.liveFade = d.liveFade; Ex.liveDir = d.liveDir; Ex.liveW = d.liveW; Ex.liveFont = d.liveFont;
    Ex.liveBg = d.liveBg; Ex.liveDrag = d.liveDrag; Ex.liveX = d.liveX; Ex.liveY = d.liveY; Ex.liveKey = d.liveKey;
    for (int i = 0; i < 3; ++i) { Ex.liveMeCol[i] = d.liveMeCol[i]; Ex.liveOppCol[i] = d.liveOppCol[i]; Ex.liveTextCol[i] = d.liveTextCol[i]; }
    liveBuf.clear(); SaveAllSettings();
}
static void ResetChat() {
    const ExtrasCfg d;
    Ex.chat = d.chat; Ex.chatX = d.chatX; Ex.chatY = d.chatY; Ex.chatFont = d.chatFont; Ex.chatStyle = d.chatStyle;
    Ex.chatTransparency = d.chatTransparency; Ex.chatSeconds = d.chatSeconds; Ex.chatBlockMode = d.chatBlockMode; Ex.chatIdle = d.chatIdle; Ex.chatNever = d.chatNever; Ex.chatPrompt = d.chatPrompt; Ex.textMuteKey = d.textMuteKey; Ex.textMineKey = d.textMineKey; Ex.textOthersKey = d.textOthersKey; Ex.textOppKey = d.textOppKey; Ex.textMuteReminder = d.textMuteReminder; VoiceChat::chatSendMuted = false; Ex.tileAlways = d.tileAlways; chatMuted = false; Ex.chatBorder = d.chatBorder; Ex.chatKey = d.chatKey;
    for (int i = 0; i < 3; ++i) { Ex.chatBg[i] = d.chatBg[i]; Ex.chatBorderCol[i] = d.chatBorderCol[i]; Ex.chatTextCol[i] = d.chatTextCol[i]; }
    ResetLiveChat();
    CloseChat(); ExtrasApplyRuntime(); SaveAllSettings();
}

// ------------------------------------------------------------------ connection quality (panel, history, pre-match warning)
struct NetSample { uint64_t t; int ping; float loss; };
static std::deque<NetSample> netSamples;
static uint64_t netPreviewUntil = 0, warnPreviewUntil = 0, netGradePvUntil = 0;   // netGradePvUntil: the grade row is shown in the panel preview even when the grade box is not ticked
// ---- optional connection log file (off by default). Lines are collected in memory and written in the background every few seconds, so the game never waits for the disk.
static std::filesystem::path NetLogDir() { if (!Ex.netLogDir.empty()) return std::filesystem::path(WidenUtf8(Ex.netLogDir)); return SettingsDir(); }
static std::filesystem::path NetLogPath() { return NetLogDir() / "voice_network_log.txt"; }
static std::vector<std::string> netLogQueue; static std::atomic<bool> netLogBusy{false}; static uint64_t netLogLineAt = 0, netLogFlushAt = 0, netLogOpp = 0; static std::string netLogStatus;
static float NetJitter();
static std::string RelayText(const VoiceChat::PeerView& peer);
static void NetLogFlush(uint64_t now, bool force) {
    if (netLogQueue.empty() || netLogBusy.load() || (!force && now < netLogFlushAt)) return;
    netLogFlushAt = now + 5000;
    std::vector<std::string> lines; lines.swap(netLogQueue);
    const auto dir = NetLogDir(), path = NetLogPath();
    netLogBusy = true;
    std::thread([lines = std::move(lines), dir, path]() {
        std::error_code ec; std::filesystem::create_directories(dir, ec);
        if (std::filesystem::exists(path, ec) && std::filesystem::file_size(path, ec) > 6u * 1024 * 1024) {   // keep the file small: the old one becomes .old
            std::filesystem::rename(path, dir / "voice_network_log.old.txt", ec);
            if (ec) std::filesystem::remove(path, ec);
        }
        std::ofstream out(path, std::ios::app | std::ios::binary);
        if (out) for (const auto& l : lines) out << l << "\n";
        netLogBusy = false;
    }).detach();
    netLogStatus = "Writing to the log file.";
}
static void NetLogLine(uint64_t now, const VoiceChat::PeerView& peer, float loss) {
    if (now < netLogLineAt) return;
    netLogLineAt = now + 1000;   // one line a second
    if (netLogQueue.size() > 400) return;   // the disk is not keeping up: drop lines instead of growing
    const std::time_t t = std::time(nullptr); std::tm tm{}; localtime_s(&tm, &t); char clock[24]; strftime(clock, sizeof clock, "%Y-%m-%d %H:%M:%S", &tm);
    if (netLogOpp != peer.steamId) {
        netLogOpp = peer.steamId;
        netLogQueue.push_back(std::string("=== ") + clock + "  connection to: " + (peer.gameName.empty() ? peer.name : peer.gameName) + "  route: " + RelayText(peer) + " ===");
        netLogQueue.push_back("time                 ping_ms jitter_ms loss_in% loss_out% out_KB/s in_KB/s pending_B sent_pkts recv_pkts failed");
    }
    const float lossOut = peer.qualityRemote >= 0 ? (1.0f - std::clamp(peer.qualityRemote, 0.0f, 1.0f)) * 100.0f : -1.0f;
    char line[220];
    snprintf(line, sizeof line, "%s %7d %9.0f %8.1f %9.1f %8.1f %7.1f %9d %9llu %9llu %6llu", clock, peer.ping, NetJitter(), loss < 0 ? 0.0f : loss, lossOut < 0 ? 0.0f : lossOut,
        peer.outgoing / 1024.0f, peer.incoming / 1024.0f, peer.pendingBytes, static_cast<unsigned long long>(peer.sent), static_cast<unsigned long long>(peer.received), static_cast<unsigned long long>(peer.failed));
    netLogQueue.push_back(line);
    NetLogFlush(now, false);
}
// Grade: the worst of ping / jitter / loss decides.
static int NetGradeOf(int ping, float jitter, float loss) {   // 0 excellent, 1 good, 2 fair, 3 poor
    const float l = loss < 0 ? 0.0f : loss;
    if (ping < 60 && jitter < 6 && l < 0.5f) return 0;
    if (ping < 100 && jitter < 12 && l < 1.5f) return 1;
    if (ping < 150 && jitter < 25 && l < 4.0f) return 2;
    return 3;
}
static const char* NetGradeName(int g) { static const char* n[4] = {"EXCELLENT", "GOOD", "FAIR", "POOR"}; return n[std::clamp(g, 0, 3)]; }
// Match summary + bad-connection note (both optional, off by default). Uses the readings NetTick already collects: no extra network use.
struct NetSummaryState { int n = 0; double pingSum = 0, lossSum = 0, jitSum = 0; int pingMax = 0; float jitMax = 0, lossMax = 0; int bad = 0; uint64_t badAt = 0; bool inBad = false; std::string name; };
static NetSummaryState netSum;
static float NetJitter();
static void NetNotes(uint64_t now, const VoiceChat::PeerView& peer, float loss) {
    const float jit = NetJitter();
    if (Ex.netSummary) {
        netSum.n++; netSum.pingSum += peer.ping; netSum.jitSum += jit; netSum.lossSum += loss < 0 ? 0 : loss;
        netSum.pingMax = (std::max)(netSum.pingMax, peer.ping); netSum.jitMax = (std::max)(netSum.jitMax, jit); netSum.lossMax = (std::max)(netSum.lossMax, loss);
        if (netSum.name.empty()) netSum.name = peer.gameName.empty() ? peer.name : peer.gameName;
    }
    if (Ex.netBadPopup) {
        const bool bad = peer.ping > Ex.warnPing || loss > static_cast<float>(Ex.warnLoss);
        netSum.bad = bad ? netSum.bad + 1 : 0;
        if (netSum.bad >= 4 && !netSum.inBad && now - netSum.badAt > 30000) {   // 2 seconds of trouble, at most one note every 30 seconds
            netSum.inBad = true; netSum.badAt = now;
            char text[96]; snprintf(text, sizeof text, "Ping %d ms, loss %.1f %%. Your thresholds: %d ms / %d %%.", peer.ping, loss < 0 ? 0.0f : loss, Ex.warnPing, Ex.warnLoss);
            Notify("BAD CONNECTION", text, 4);
        } else if (!bad) netSum.inBad = false;
    }
}
static void NetNotesEnd(uint64_t now) {   // the opponent connection ended: one short summary
    (void)now;
    if (Ex.netSummary && netSum.n >= 20) {
        char text[160]; snprintf(text, sizeof text, "Ping avg %.0f / worst %d ms. Jitter avg %.0f / worst %.0f ms. Loss avg %.1f / worst %.1f %%.", netSum.pingSum / netSum.n, netSum.pingMax, netSum.jitSum / netSum.n, netSum.jitMax, netSum.lossSum / netSum.n, netSum.lossMax);
        Notify("MATCH CONNECTION", text, 8);
        if (Ex.netLog) netLogQueue.push_back(std::string("SUMMARY ") + (netSum.name.empty() ? "opponent" : netSum.name) + ": " + text);
    }
    netSum = NetSummaryState{};
}
static void NetTick(uint64_t now) {
    static uint64_t next = 0;
    if (!Ex.netHistory && !Ex.netMode && !Ex.netLog && !Ex.netBadPopup && !Ex.netSummary) { if (!netSamples.empty()) netSamples.clear(); return; }   // nothing is collected unless asked for
    if (now < next) return;
    next = now + 500;
    VoiceChat::PeerView peer;
    { std::lock_guard lock(VoiceChat::presentationMutex); peer = VoiceChat::peerView; }
    if (peer.connected && peer.ping >= 0) {   // a voice test: needs the opponent's voice mod (original or Pro)
        const float loss = peer.qualityLocal >= 0 ? (1.0f - std::clamp(peer.qualityLocal, 0.0f, 1.0f)) * 100.0f : -1.0f;
        netSamples.push_back({now, peer.ping, loss});
        while (netSamples.size() > 240) netSamples.pop_front();
        if (Ex.netLog) NetLogLine(now, peer, loss);
        if (Ex.netBadPopup || Ex.netSummary) NetNotes(now, peer, loss);
    } else if (!netSamples.empty() && now - netSamples.back().t > 6000) { netSamples.clear(); NetNotesEnd(now); }
    if (Ex.netLog) NetLogFlush(now, false); else if (!netLogQueue.empty()) NetLogFlush(now, true);   // flush what is left when the log is switched off
    if (!peer.connected) netLogOpp = 0;
}
static float NetJitter() {
    if (netSamples.size() < 2) return 0;
    const size_t n = (std::min<size_t>)(netSamples.size(), 21);
    float sum = 0;
    for (size_t i = netSamples.size() - n + 1; i < netSamples.size(); ++i) sum += std::fabs(static_cast<float>(netSamples[i].ping - netSamples[i - 1].ping));
    return sum / static_cast<float>(n - 1);
}
static std::string RelayText(const VoiceChat::PeerView& peer) {
    if (peer.relayState == 1) { const auto pop = PopName(peer.popRelay); return pop.empty() ? "VIA STEAM RELAY" : "VIA STEAM RELAY (" + pop + ")"; }
    if (peer.relayState == 0) return "DIRECT (PEER-TO-PEER)";
    return "";
}
// Small "Preview" button at the right end of the row of the checkbox just drawn (shows a sample, changes no setting).
template <class F> static void NetPreviewButton(const char* id, F action, const char* tip) {
    const std::string label = std::string("Preview") + id;
    const float w = ImGui::CalcTextSize("Preview").x + ImGui::GetStyle().FramePadding.x * 2 + 4;
    ImGui::SameLine(ImGui::GetContentRegionMax().x - w);
    if (ImGui::SmallButton(label.c_str())) action();
    Tip(tip);
}
static void DrawNetPanel(const ImGuiIO& io, ImFont* font) {
    const auto now = GetTickCount64();
    const bool preview = now < netPreviewUntil;
    if (!preview && !Ex.netMode) return;   // nothing to draw: skip the lock and the copies (this runs every frame)
    VoiceChat::MatchVoicePair pair; VoiceChat::PeerView peer;
    {
        std::lock_guard lock(VoiceChat::presentationMutex);
        if (!preview && VoiceChat::FreshLounge(VoiceChat::loungeView, now)) return;
        pair = VoiceChat::matchVoicePair; peer = VoiceChat::peerView;
    }
    bool show = preview;
    if (!preview && Ex.netMode) {
        const bool fresh = pair.present && now >= pair.presentAt && now - pair.presentAt <= 500;
        show = fresh && (Ex.netMode == 2 || now - pair.since < static_cast<uint64_t>(Ex.netSeconds) * 1000);
    }
    if (!show || io.DisplaySize.x <= 0 || io.DisplaySize.y <= 0) return;
    if (!font) font = ImGui::GetFont();
    struct Row { std::string text; ImU32 color; };
    std::vector<Row> rows;
    const ImU32 green = IM_COL32(70, 255, 130, 255), orange = IM_COL32(255, 170, 40, 255), red = IM_COL32(255, 75, 85, 255), grey = IM_COL32(190, 195, 205, 255);
    char buf[96];
    if (preview) {
        rows.push_back({"PING  42 ms", green}); rows.push_back({"JITTER  3 ms", green}); rows.push_back({"LOSS  0.4 %", green});
        if (Ex.netGrade || now < netGradePvUntil) rows.push_back({"CONNECTION  EXCELLENT", green});
        if (Ex.relayInfo) rows.push_back({"DIRECT (PEER-TO-PEER)", grey});
    } else {
        if (netSamples.empty()) {
            const char* why = !peer.steamId ? "NO OPPONENT YET" :
                !peer.connected ? (now - pair.since < 6000 ? "CHECKING VOICE LINK..." : "NO VOICE MOD ON OPPONENT") : "MEASURING...";
            rows.push_back({why, grey});
        }
        else {
            const auto& last = netSamples.back();
            const float jitter = NetJitter();
            snprintf(buf, sizeof(buf), "PING  %d ms", last.ping); rows.push_back({buf, last.ping < 80 ? green : last.ping < 140 ? orange : red});
            snprintf(buf, sizeof(buf), "JITTER  %.0f ms", jitter); rows.push_back({buf, jitter < 8 ? green : jitter < 20 ? orange : red});
            if (last.loss >= 0) { snprintf(buf, sizeof(buf), "LOSS  %.1f %%", last.loss); rows.push_back({buf, last.loss < 1 ? green : last.loss < 4 ? orange : red}); }
            if (Ex.netGrade) { const int g = NetGradeOf(last.ping, jitter, last.loss); snprintf(buf, sizeof(buf), "CONNECTION  %s", NetGradeName(g)); rows.push_back({buf, g <= 1 ? green : g == 2 ? orange : red}); }
        }
        if (Ex.relayInfo) { const auto text = RelayText(peer); if (!text.empty()) rows.push_back({text, grey}); }
    }
    const float scale = std::clamp(io.DisplaySize.y / 1080.0f, .75f, 1.5f) * OverlayScale();
    const float textSize = 16 * scale, pad = 10 * scale, rowH = textSize + 5 * scale;
    float textWidth = 0;
    for (const auto& r : rows) textWidth = (std::max)(textWidth, font->CalcTextSizeA(textSize, (std::numeric_limits<float>::max)(), 0.0f, r.text.c_str()).x);
    const float width = textWidth + pad * 2, height = rowH * rows.size() + pad * 2 - 5 * scale;
    const ImVec2 mn(std::round(std::clamp(io.DisplaySize.x * Ex.netX / 100.0f - width * .5f, 0.0f, (std::max)(0.0f, io.DisplaySize.x - width))), std::round(io.DisplaySize.y * Ex.netY / 100.0f));
    const ImVec2 mx(mn.x + width, mn.y + height);
    auto* draw = ImGui::GetForegroundDrawList();
    OvBusyAdd(mn, mx);
    draw->AddRectFilled(mn, mx, IM_COL32(15, 16, 23, 215), 6 * scale);
    draw->AddRect(mn, mx, IM_COL32(120, 125, 140, 200), 6 * scale, 0, 1.2f * scale);
    for (size_t i = 0; i < rows.size(); ++i)
        draw->AddText(font, textSize, ImVec2(mn.x + pad, mn.y + pad + rowH * i), rows[i].color, rows[i].text.c_str());
    if (preview) PreviewDrag(mn, mx, Ex.netX, Ex.netY, 5);
}
static void DrawPreWarn(const ImGuiIO& io, ImFont* font) {
    const auto now = GetTickCount64();
    const bool preview = now < warnPreviewUntil;
    std::vector<std::string> lines;
    if (preview) { lines.push_back("HIGH PING: 185 ms"); lines.push_back("PACKET LOSS: 7 %"); }
    else if (Ex.preWarn && VoiceChat::researchScanEnabled.load()) {
        VoiceChat::EarlyVoiceView e;
        { std::lock_guard lock(VoiceChat::presentationMutex); e = VoiceChat::earlyVoice; }
        if (!e.active || !e.heardAt || now < e.updatedAt || now - e.updatedAt > 1500) return;
        char buf[64];
        if (e.ping >= Ex.warnPing) { snprintf(buf, sizeof(buf), "HIGH PING: %d ms", e.ping); lines.push_back(buf); }
        if (e.quality >= 0 && (1.0f - e.quality) * 100.0f >= Ex.warnLoss) { snprintf(buf, sizeof(buf), "PACKET LOSS: %.0f %%", (1.0f - e.quality) * 100.0f); lines.push_back(buf); }
    }
    if (lines.empty() || io.DisplaySize.x <= 0 || io.DisplaySize.y <= 0) return;
    if (!font) font = ImGui::GetFont();
    const float scale = std::clamp(io.DisplaySize.y / 1080.0f, .75f, 1.5f) * OverlayScale();
    const float textSize = 17 * scale, pad = 10 * scale, rowH = textSize + 5 * scale;
    float textWidth = 0;
    for (const auto& l : lines) textWidth = (std::max)(textWidth, font->CalcTextSizeA(textSize, (std::numeric_limits<float>::max)(), 0.0f, l.c_str()).x);
    const float width = textWidth + pad * 2, height = rowH * lines.size() + pad * 2 - 5 * scale;
    const int yPct = std::clamp(globals::earlyIconYPercent + 11, 5, 95);
    const ImVec2 mn(std::round(std::clamp(io.DisplaySize.x * globals::earlyIconXPercent / 100.0f - width * .5f, 0.0f, (std::max)(0.0f, io.DisplaySize.x - width))), std::round(io.DisplaySize.y * yPct / 100.0f));
    auto* draw = ImGui::GetForegroundDrawList();
    const ImU32 color = IM_COL32(255, 170, 40, 255);
    draw->AddRectFilled(mn, ImVec2(mn.x + width, mn.y + height), IM_COL32(15, 16, 23, 225), 6 * scale);
    draw->AddRect(mn, ImVec2(mn.x + width, mn.y + height), color, 6 * scale, 0, 1.5f * scale);
    for (size_t i = 0; i < lines.size(); ++i) draw->AddText(font, textSize, ImVec2(mn.x + pad, mn.y + pad + rowH * i), color, lines[i].c_str());
}

// ------------------------------------------------------------------ per-mode voice presets
static bool ModeApplyNamed(const std::string& name);   // defined with the preset bar
static void ModeTick(uint64_t now) {
    static int current = -1, candidate = -2; static uint64_t candidateSince = 0;
    if (!Ex.modePresets) { current = -1; candidate = -2; return; }
    int mode = 2;
    {
        std::lock_guard lock(VoiceChat::presentationMutex);
        if (VoiceChat::FreshLounge(VoiceChat::loungeView, now)) mode = 1;
        else if (VoiceChat::matchVoicePair.present && now >= VoiceChat::matchVoicePair.presentAt && now - VoiceChat::matchVoicePair.presentAt <= 500) mode = 0;
    }
    if (mode != candidate) { candidate = mode; candidateSince = now; return; }
    if (candidate == current || now - candidateSince < 1500) return;
    current = candidate;
    if (!Ex.modeName[current].empty()) {
        static const char* names[] = {"online match", "lobby / custom room", "other"};
        if (ModeApplyNamed(Ex.modeName[current])) Notify("VOICE PRESET", (std::string("\"") + Ex.modeName[current] + "\" loaded for " + names[current]).c_str(), 3);
        return;
    }
    const int slot = Ex.modeSlot[current];
    if (slot >= 1 && slot <= 3 && !voiceSlots[slot - 1].empty() && ApplyVoiceTabText(voiceSlots[slot - 1])) {
        SaveSettings(false);
        static const char* names[] = {"online match", "lobby / custom room", "other"};
        Notify("VOICE PRESET", (std::string("Preset ") + std::to_string(slot) + " loaded for " + names[current]).c_str(), 3);
    }
}

// ------------------------------------------------------------------ people: history, friends, previously played
struct HistRow { uint64_t id = 0; std::string name, note; int count = 0; long long last = 0; bool isFriend = false;
    bool console = false; int platform = -1; std::string platId, tekken;
    bool blockVoice = false, blockText = false, blockCam = false;   // my block list: mute their voice / drop their text / never request, show or send camera
    bool AnyBlock() const { return blockVoice || blockText || blockCam; } };   // console: id is the Tekken lobby (cosmos) ID; no Steam profile
// Match history. Kept in memory (loaded once) and saved as a small text file: voice_history.ini in the chosen folder
// (default: next to the settings file, user_settings.ini). Console players have no Steam ID and are not recorded.
static std::wstring HistDir() {
    if (!Ex.histDir.empty()) return WidenUtf8(Ex.histDir);
    const auto dir = SettingsDir(); return dir.empty() ? std::wstring() : dir.wstring();
}
static std::wstring HistPath() { const auto d = HistDir(); return d.empty() ? std::wstring() : d + L"\\voice_history.ini"; }
static std::wstring Widen(const std::string& s) { return std::wstring(s.begin(), s.end()); }
static std::map<uint64_t, HistRow> histMap; static bool histLoaded = false; static std::wstring histLoadedPath; static std::string histStatus;
static void BlocksPublish() {   // hands the block list to the voice, chat and camera code (one small map, replaced as a whole)
    std::unordered_map<uint64_t, int> next;
    for (const auto& [id, r] : histMap) { const int v = (r.blockVoice ? VoiceChat::BlockVoice : 0) | (r.blockText ? VoiceChat::BlockText : 0) | (r.blockCam ? VoiceChat::BlockCamera : 0); if (v) next[id] = v; }
    VoiceChat::BlockReplace(std::move(next));
}
static std::string PeopleWho(const HistRow& r) {
    std::string who = !r.name.empty() ? r.name : !r.platId.empty() ? r.platId : !r.tekken.empty() ? (r.tekken.size() == 12 ? r.tekken.substr(0, 4) + "-" + r.tekken.substr(4, 4) + "-" + r.tekken.substr(8, 4) : r.tekken) : std::string("unnamed");
    return who + (r.console ? " (console record " : " (Steam ID ") + std::to_string(r.id) + ")";
}
static void PeopleLog(const std::string& text) { VoiceChat::CamLog("BLOCK  " + text); }   // goes to the camera log file when that log is on
static void HistEnsureLoaded() {
    const std::wstring path = HistPath();
    if (histLoaded && path == histLoadedPath) return;
    histMap.clear(); histLoaded = true; histLoadedPath = path;
    if (path.empty()) { BlocksPublish(); return; }
    std::ifstream in{std::filesystem::path(path)};
    std::string line; HistRow cur; bool have = false;
    const auto flush = [&] { if (have && cur.id) histMap[cur.id] = cur; cur = {}; have = false; };
    while (std::getline(in, line)) {
        while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) line.pop_back();
        if (line.size() > 2 && line.front() == '[' && line.back() == ']') {
            flush();
            try { cur.id = std::stoull(line.substr(1, line.size() - 2)); have = cur.id != 0; } catch (...) { cur.id = 0; have = false; }
        } else if (have) {
            const auto eq = line.find('='); if (eq == std::string::npos) continue;
            const std::string key = line.substr(0, eq), val = line.substr(eq + 1);
            if (key == "name") cur.name = HexDec(val); else if (key == "note") cur.note = HexDec(val);
            else if (key == "count") cur.count = std::atoi(val.c_str()); else if (key == "last") cur.last = std::atoll(val.c_str());
            else if (key == "friend") cur.isFriend = val == "1";
            else if (key == "blockv") cur.blockVoice = val == "1"; else if (key == "blockt") cur.blockText = val == "1"; else if (key == "blockc") cur.blockCam = val == "1";
            else if (key == "console") cur.console = val == "1"; else if (key == "platform") cur.platform = std::atoi(val.c_str()); else if (key == "platid") cur.platId = HexDec(val); else if (key == "tekken") cur.tekken = val.substr(0, 12);
        }
    }
    flush();
    BlocksPublish();
}
// ---- saving files without stopping the game: the data is handed to a small background thread (the game's frame thread never waits for the disk)
inline gfx::LogCh logSlow{L"t8slow.log", "SLOW STEPS", "Slow-step log"};
inline gfx::LogCh logInput{L"t8input.log", "MOUSE AND CONTROLLER", "Mouse and controller log"};
inline gfx::LogCh logHud{L"t8hud.log", "HUD ELEMENTS", "HUD elements log"};   // the HUD ELEMENTS chapter log
inline gfx::LogCh logHf{L"t8hiteffects.log", "HIT EFFECTS", "Hit effects log"};   // the hit effects log (every package)
inline gfx::LogCh logVf{L"t8visualeffects.log", "VISUAL EFFECTS", "Visual effects log"};   // the visual effects (game effects) log, a tab of the HIT EFFECTS chapter
inline gfx::LogCh logFd{L"t8framedata.log", "TRAINING", "Frame data log"};   // our own frame data log (frame data builds only)
inline gfx::LogCh logCon{L"t8console.log", "CONSOLE", "Console log"};   // our own copy of the CONSOLE text; the original mod writes no file and none of its files is touched
struct SlowGuard {   // logs a step of the mod that took 20 ms or more (UPDATES & DIAGNOSTICS > "Log slow steps")
    const char* name; std::chrono::steady_clock::time_point t0;
    explicit SlowGuard(const char* n) : name(n), t0(std::chrono::steady_clock::now()) {}
    ~SlowGuard() { if (!logSlow.on.load()) return; const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count(); if (ms >= 20.0) gfx::LogLine(logSlow, "%s took %.0f ms", name, ms); }
};
static std::mutex asyncWMutex; static std::condition_variable asyncWCv; static std::map<std::wstring, std::pair<std::string, bool>> asyncWQueue; static bool asyncWStarted = false;
static void AsyncWriteWorker() {
    for (;;) {
        std::wstring path; std::string data; bool through = false;
        { std::unique_lock<std::mutex> lock(asyncWMutex); asyncWCv.wait(lock, [] { return !asyncWQueue.empty(); }); auto it = asyncWQueue.begin(); path = it->first; data = std::move(it->second.first); through = it->second.second; asyncWQueue.erase(it); }
        std::error_code ec; std::filesystem::create_directories(std::filesystem::path(path).parent_path(), ec);
        const std::wstring tmp = path + L".tmp";
        { std::ofstream f(std::filesystem::path(tmp), std::ios::binary | std::ios::trunc); if (!f) continue; f.write(data.data(), static_cast<std::streamsize>(data.size())); if (!f) continue; }
        if (!MoveFileExW(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | (through ? MOVEFILE_WRITE_THROUGH : 0))) { std::error_code e2; std::filesystem::remove(tmp, e2); }
    }
}
static void AsyncWriteFile(const std::wstring& path, std::string data, bool through) {   // the newest content for a path wins; written in the background
    { std::lock_guard<std::mutex> lock(asyncWMutex); asyncWQueue[path] = {std::move(data), through}; if (!asyncWStarted) { asyncWStarted = true; std::thread(AsyncWriteWorker).detach(); } }
    asyncWCv.notify_one();
}
static bool HistSaveAll() {
    SlowGuard sg("saving the people list (build)");
    const std::wstring path = HistPath();
    if (path.empty()) return false;
    std::ostringstream out;
    {
        for (const auto& [id, r] : histMap)
            out << '[' << id << "]\nname=" << HexEnc(r.name) << "\nnote=" << HexEnc(r.note.substr(0, 120)) << "\ncount=" << r.count << "\nlast=" << r.last << "\nfriend=" << (r.isFriend ? 1 : 0) << "\nconsole=" << (r.console ? 1 : 0) << "\nplatform=" << r.platform << "\nplatid=" << HexEnc(r.platId) << "\ntekken=" << r.tekken << "\nblockv=" << (r.blockVoice ? 1 : 0) << "\nblockt=" << (r.blockText ? 1 : 0) << "\nblockc=" << (r.blockCam ? 1 : 0) << "\n\n";
    }
    AsyncWriteFile(path, out.str(), true);
    return true;
}
static bool HistRead(uint64_t id, HistRow& row) {
    if (!id) return false;
    HistEnsureLoaded();
    const auto it = histMap.find(id); if (it == histMap.end()) return false;
    row = it->second; return true;
}
static void HistWrite(const HistRow& row) {
    if (!row.id) return;
    HistEnsureLoaded();
    histMap[row.id] = row; histMap[row.id].note = row.note.substr(0, 120);
    HistSaveAll(); BlocksPublish();
}
static std::vector<HistRow> HistList() {
    HistEnsureLoaded();
    std::vector<HistRow> rows; rows.reserve(histMap.size());
    for (const auto& [id, r] : histMap) rows.push_back(r);
    std::sort(rows.begin(), rows.end(), [](const HistRow& a, const HistRow& b) { return a.last > b.last; });
    return rows;
}
// ---- "too many entries" gate shared by the people list, the match history and the sets log
struct TrimAsk { bool pending = false, ok = false, shown = false, snooze = false; int have = 0, limit = 0, remove = 0; uint64_t since = 0, lastDraw = 0; std::string what; std::function<void()> run; std::function<std::filesystem::path()> file; };
static TrimAsk trimAsk[3]; static std::mutex trimMx;   // 0 people, 1 matches, 2 sets (trims can be asked from a worker thread, the box is drawn on the render thread)
static bool TrimMayRun(int id, const char* what, int have, int limit, int remove, std::function<void()> run, std::function<std::filesystem::path()> file) {
    if (remove <= 1) return true;   // normal growth: one goes out as one comes in
    std::lock_guard<std::mutex> lk(trimMx); TrimAsk& a = trimAsk[id]; if (a.ok) return true; if (a.snooze) return false;
    a.have = have; a.limit = limit; a.remove = remove; a.what = what; a.run = std::move(run); a.file = std::move(file);
    if (!a.pending) { a.pending = true; a.shown = false; a.since = GetTickCount64(); }
    return false;
}
static void TrimBackup(const std::filesystem::path& f) {   // a copy next to the file; only the newest 3 copies are kept
    std::error_code ec; if (f.empty() || !std::filesystem::exists(f, ec)) return;
    char st[32]; const std::time_t t = std::time(nullptr); std::tm tmv{}; localtime_s(&tmv, &t); std::strftime(st, sizeof st, "%Y%m%d-%H%M%S", &tmv);
    std::filesystem::copy_file(f, f.string() + ".backup-" + st, std::filesystem::copy_options::overwrite_existing, ec);
    std::vector<std::filesystem::path> old; const std::string pre = f.filename().string() + ".backup-";
    for (const auto& e : std::filesystem::directory_iterator(f.parent_path(), ec)) { const std::string n = e.path().filename().string(); if (n.rfind(pre, 0) == 0) old.push_back(e.path()); }
    std::sort(old.begin(), old.end()); while (old.size() > 3) { std::filesystem::remove(old.front(), ec); old.erase(old.begin()); }
}
static void TrimResolve(int id, bool doIt) {
    std::function<void()> run; std::function<std::filesystem::path()> file;
    { std::lock_guard<std::mutex> lk(trimMx); TrimAsk& a = trimAsk[id]; if (!a.pending) return; a.pending = false; a.shown = false; if (!doIt) { a.snooze = true; return; } run = a.run; file = a.file; a.ok = true; }
    if (file) TrimBackup(file()); if (run) run();   // outside the lock: the trim asks the gate again and is let through (ok)
    { std::lock_guard<std::mutex> lk(trimMx); trimAsk[id].ok = false; }
}
static void TrimAsksTick() {   // nobody answered (menu closed, or never opened): the default is to go ahead, with the backup copy
    const uint64_t now = GetTickCount64(); bool go[3] = {false, false, false};
    { std::lock_guard<std::mutex> lk(trimMx); for (int i = 0; i < 3; ++i) { const TrimAsk& a = trimAsk[i]; if (a.pending && ((a.shown && now - a.lastDraw > 1500) || (!a.shown && now - a.since > 30000))) go[i] = true; } }
    for (int i = 0; i < 3; ++i) if (go[i]) TrimResolve(i, true);
}
static void TrimAsksDraw() {
    for (int i = 0; i < 3; ++i) {
        std::string what; int have = 0, limit = 0, remove = 0; bool open1 = false;
        { std::lock_guard<std::mutex> lk(trimMx); TrimAsk& a = trimAsk[i]; if (!a.pending) continue; what = a.what; have = a.have; limit = a.limit; remove = a.remove; open1 = !a.shown; a.shown = true; a.lastDraw = GetTickCount64(); }
        char id[48]; std::snprintf(id, sizeof id, "Too many entries##trim%d", i);
        if (open1) ImGui::OpenPopup(id);
        bool open = true; ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
        if (ImGui::BeginPopupModal(id, &open, ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::PushTextWrapPos(ImGui::GetFontSize() * 30);
            ImGui::TextWrapped("Your %s list has %d entries, but the limit is %d.", what.c_str(), have, limit);
            ImGui::TextWrapped("The oldest %d will be removed. Starred, friend and blocked entries are kept where that applies. A backup copy of the file is saved first.", remove);
            ImGui::TextDisabled("Closing this box, Esc, or closing the overlay also goes ahead with the trim.");
            ImGui::PopTextWrapPos();
            if (ImGui::Button("Trim now (backup first)")) { ImGui::CloseCurrentPopup(); ImGui::EndPopup(); TrimResolve(i, true); return; }
            ImGui::SameLine(); if (ImGui::Button("Keep them for now")) { ImGui::CloseCurrentPopup(); ImGui::EndPopup(); TrimResolve(i, false); return; }
            if (ImGui::IsKeyPressed(ImGuiKey_Escape)) open = false;
            ImGui::EndPopup();
        }
        if (!open) { TrimResolve(i, true); return; }
    }
}
// New entries go on top; when the list is longer than the limit the OLDEST entries (not friends) are removed.
static int HistTrim() {
    HistEnsureLoaded();
    if (Ex.histNoLimit) return 0;
    const size_t limit = static_cast<size_t>(std::clamp(Ex.histMax, 10, 10000));
    if (static_cast<int>(histMap.size()) <= static_cast<int>(limit)) return 0;
    { int cand = 0; for (const auto& kv : histMap) if (!kv.second.isFriend && !kv.second.AnyBlock()) ++cand; const int over = static_cast<int>(histMap.size()) - static_cast<int>(limit); const int rm = (std::min)(over, cand);
      if (rm > 1 && !TrimMayRun(0, "people", static_cast<int>(histMap.size()), static_cast<int>(limit), rm, []() { HistTrim(); }, []() { return std::filesystem::path(HistPath()); })) return 0; }
    int removed = 0;
    {
        std::vector<std::pair<uint64_t, uint64_t>> cands;   // (last seen, id) of the entries that may go
        for (const auto& kv : histMap) if (!kv.second.isFriend && !kv.second.AnyBlock()) cands.emplace_back(static_cast<uint64_t>(kv.second.last), kv.first);
        const size_t over = histMap.size() - limit; const size_t n = (std::min)(over, cands.size());
        if (n < cands.size()) std::nth_element(cands.begin(), cands.begin() + n, cands.end());
        for (size_t i = 0; i < n; ++i) { histMap.erase(cands[i].second); ++removed; }
    }
    if (removed) HistSaveAll();
    return removed;
}
static void HistDelete(uint64_t id) { HistEnsureLoaded(); if (histMap.erase(id)) { HistSaveAll(); BlocksPublish(); } }
static void HistDeleteAll() { HistEnsureLoaded(); histMap.clear(); HistSaveAll(); BlocksPublish(); }
static int PeopleBlockedCount() { HistEnsureLoaded(); int n = 0; for (const auto& [id, r] : histMap) if (r.AnyBlock()) ++n; return n; }
static int PeopleUnblockAll() {   // removes every voice / text / camera block (friends, notes and history stay)
    HistEnsureLoaded(); int n = 0;
    for (auto& [id, r] : histMap) if (r.AnyBlock()) { r.blockVoice = r.blockText = r.blockCam = false; ++n; }
    if (n) { HistSaveAll(); BlocksPublish(); }
    PeopleLog("UNBLOCK ALL  " + std::to_string(n) + " player(s) unblocked (voice, text and camera)");
    return n;
}
// CSV for export / import (opens in a spreadsheet): steam_id,name,played,last_played_unix,last_played_date,friend,note
static std::string CsvQuote(const std::string& s) { std::string o = "\""; for (char c : s) { if (c == '"') o += '"'; o += (c == '\r' || c == '\n') ? ' ' : c; } return o + "\""; }
static std::string HistDateIso(long long t) {
    if (t <= 0) return "";
    std::time_t tt = static_cast<std::time_t>(t); std::tm tmv{}; localtime_s(&tmv, &tt);
    char buf[32]; std::strftime(buf, sizeof(buf), "%Y-%m-%d", &tmv); return buf;
}
static bool HistExportCsv(const std::wstring& path) {
    HistEnsureLoaded();
    std::ofstream out{std::filesystem::path(path), std::ios::trunc};
    if (!out) return false;
    out << "id,name,played,last_played_unix,last_played_date,friend,note,type,platform_code,platform_id,tekken_id,block_voice,block_text,block_camera\n";
    for (const auto& r : HistList())
        out << r.id << ',' << CsvQuote(r.name) << ',' << r.count << ',' << r.last << ',' << HistDateIso(r.last) << ',' << (r.isFriend ? 1 : 0) << ',' << CsvQuote(r.note) << ',' << (r.console ? "console" : "steam") << ',' << r.platform << ',' << CsvQuote(r.platId) << ',' << r.tekken << ',' << (r.blockVoice ? 1 : 0) << ',' << (r.blockText ? 1 : 0) << ',' << (r.blockCam ? 1 : 0) << '\n';
    return static_cast<bool>(out);
}
static std::vector<std::string> CsvSplit(const std::string& line) {
    std::vector<std::string> f; std::string cur; bool quoted = false;
    for (size_t i = 0; i < line.size(); ++i) {
        const char c = line[i];
        if (quoted) { if (c == '"') { if (i + 1 < line.size() && line[i + 1] == '"') { cur += '"'; ++i; } else quoted = false; } else cur += c; }
        else if (c == '"') quoted = true; else if (c == ',') { f.push_back(cur); cur.clear(); } else cur += c;
    }
    f.push_back(cur); return f;
}
// Merges into the current list: new players are added; for players already in the list the larger "played" count and the newer date win.
static int HistImportCsv(const std::wstring& path, int& updated) {
    HistEnsureLoaded();
    std::ifstream in{std::filesystem::path(path)};
    if (!in) return -1;
    std::string line; int added = 0; updated = 0; bool first = true;
    while (std::getline(in, line)) {
        while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) line.pop_back();
        if (first) { first = false; if (line.rfind("\xEF\xBB\xBF", 0) == 0) line.erase(0, 3); if (line.rfind("steam_id", 0) == 0 || line.rfind("id,", 0) == 0) continue; }
        const auto f = CsvSplit(line);
        if (f.size() < 4) continue;
        uint64_t id = 0; try { id = std::stoull(f[0]); } catch (...) { continue; }
        const bool isConsole = f.size() > 7 && f[7] == "console";
        if (!isConsole && id >> 32 != 0x01100001ull) continue;   // otherwise Steam players only
        HistRow r; r.id = id; r.name = f[1].substr(0, 64); r.console = isConsole;
        if (isConsole) { r.platform = f.size() > 8 ? std::atoi(f[8].c_str()) : -1; r.platId = f.size() > 9 ? f[9].substr(0, 64) : ""; }
        r.count = (std::max)(0, (std::min)(std::atoi(f[2].c_str()), 1000000)); r.last = std::atoll(f[3].c_str());
        r.isFriend = f.size() > 5 && f[5] == "1"; r.note = f.size() > 6 ? f[6].substr(0, 120) : "";
        if (f.size() > 10) r.tekken = f[10].substr(0, 12);
        if (f.size() > 13) { r.blockVoice = f[11] == "1"; r.blockText = f[12] == "1"; r.blockCam = f[13] == "1"; }
        const auto it = histMap.find(id);
        if (it == histMap.end()) { histMap[id] = r; ++added; }
        else {
            auto& e = it->second; e.count = (std::max)(e.count, r.count); e.last = (std::max)(e.last, r.last); e.isFriend = e.isFriend || r.isFriend; e.blockVoice = e.blockVoice || r.blockVoice; e.blockText = e.blockText || r.blockText; e.blockCam = e.blockCam || r.blockCam;
            if (e.name.empty()) e.name = r.name; if (e.note.empty()) e.note = r.note; if (e.tekken.empty()) e.tekken = r.tekken; ++updated;
        }
    }
    HistSaveAll(); BlocksPublish();
    PeopleLog("IMPORT  " + std::to_string(added) + " new, " + std::to_string(updated) + " merged (blocks in the file are added to mine)");
    return added;
}
// File / folder choosers run on their own short-lived thread so the game never waits for them.
static std::mutex pickMutex; static std::wstring pickResult; static std::atomic<int> pickState{0}; static std::wstring pickDefaultName; static int pickKind = 0;   // state: 0 idle, 1 open, 2 chosen, 3 cancelled
static void PickAsync(int kind, std::wstring startDir) {   // kind 1 export (save as), 2 import (open), 3 history folder, 4 camera log folder, 5 picture, 6 camera preset to import, 7 camera preset to export (file name from pickDefaultName)
    { int expect = 0; if (!pickState.compare_exchange_strong(expect, 1)) return; }
    pickKind = kind;
    std::thread([kind, startDir, defName = pickDefaultName] {
        const HRESULT init = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
        int result = 3; std::wstring chosen;
        if (kind == 3 || kind == 4 || kind == 40 || kind == 11 || kind == 12 || kind == 15 || kind == 16 || kind == 17 || kind == 18 || kind == 21 || kind == 22 || kind == 23 || (kind >= 24 && kind <= 27)) {
            BROWSEINFOW info{}; wchar_t name[MAX_PATH]{};
            info.pszDisplayName = name; info.lpszTitle = kind == 40 ? L"Choose the folder for the saved text chats" : kind == 24 ? L"Choose the folder for the matches file" : kind == 25 ? L"Choose the folder for the matches log file" : kind == 26 ? L"Choose the folder for the tournament files" : kind == 27 ? L"Choose the folder for the tournament log file" : kind == 23 ? L"Choose the folder that holds tkdata.bin (TEKKEN 8\\Polaris\\Content\\Binary\\pak)" : kind == 22 ? L"Choose the folder for the moveset selector log file" : kind == 21 ? L"Choose the folder for your moveset files" : (kind >= 16 && kind <= 18) ? L"Choose the folder for the Graphics log file" : kind == 15 ? L"Choose the folder for screenshots" : kind == 12 ? L"Choose the folder for the browser windows log file" : kind == 11 ? L"Choose the folder for the network log file" : kind == 4 ? L"Choose the folder for the camera log file" : L"Choose the folder for the match history file"; info.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
            if (PIDLIST_ABSOLUTE item = SHBrowseForFolderW(&info)) {
                wchar_t path[MAX_PATH]{}; if (SHGetPathFromIDListW(item, path)) { chosen = path; result = 2; }
                CoTaskMemFree(item);
            }
        } else {
            wchar_t file[MAX_PATH]{}; if (kind == 1) wcscpy_s(file, L"voice_history_export.csv"); else if ((kind == 7 || kind == 9 || kind == 10 || kind == 41 || kind == 43) && !defName.empty() && defName.size() < MAX_PATH) wcscpy_s(file, defName.c_str());
            const bool image = kind == 5 || kind == 28, preset = kind >= 6 && kind <= 10, program = kind == 13, cube = kind == 14, tkm = kind == 19, tkexe = kind == 20;
            const bool saveDlg = kind == 1 || kind == 7 || kind == 9 || kind == 10 || kind == 41 || kind == 43;
            OPENFILENAMEW ofn{}; ofn.lStructSize = sizeof(ofn);
            ofn.lpstrFilter = (kind == 41 || kind == 42) ? L"Saved text chats (*.t8chats;*.t8chat)\0*.t8chats;*.t8chat\0All files\0*.*\0" : kind == 43 ? L"Text file (*.txt)\0*.txt\0All files\0*.*\0" : tkm ? L"Moveset files (*.tkmvst)\0*.tkmvst\0All files\0*.*\0" : tkexe ? L"Engine (MovesetEngine.exe)\0MovesetEngine.exe\0Programs (*.exe)\0*.exe\0" : cube ? L"Colour grading tables (*.cube)\0*.cube\0All files\0*.*\0" : program ? L"Programs (*.exe)\0*.exe\0All files\0*.*\0" : image ? L"Pictures (*.png;*.jpg;*.jpeg;*.bmp)\0*.png;*.jpg;*.jpeg;*.bmp\0All files\0*.*\0" : preset ? L"Preset files (*.ini)\0*.ini\0All files\0*.*\0" : L"Match history (*.csv)\0*.csv\0All files\0*.*\0"; ofn.lpstrFile = file; ofn.nMaxFile = MAX_PATH;
            ofn.lpstrInitialDir = startDir.empty() ? nullptr : startDir.c_str(); ofn.lpstrDefExt = kind == 41 ? L"t8chats" : kind == 43 ? L"txt" : (image || program || cube || tkm || tkexe || kind == 42) ? nullptr : preset ? L"ini" : L"csv";
            ofn.lpstrTitle = kind == 41 ? L"Export the saved text chats (backup file)" : kind == 42 ? L"Import saved text chats" : kind == 43 ? L"Export the saved text chats as readable text" : tkm ? L"Choose a moveset file to add to your library" : tkexe ? L"Choose the engine file" : cube ? L"Choose a colour grading table (.cube)" : program ? L"Choose a program to show in a window" : kind == 8 ? L"Import saved presets (Master save)" : kind == 9 ? L"Export saved presets (Master save)" : kind == 10 ? L"Choose the Master save file" : image ? (kind == 28 ? L"Choose a picture for the scoreboard" : L"Choose a screenshot for the camera scene preview") : kind == 6 ? L"Import a camera preset" : kind == 7 ? L"Export a camera preset" : kind == 1 ? L"Export match history" : L"Import match history";
            ofn.Flags = OFN_NOCHANGEDIR | OFN_PATHMUSTEXIST | ((kind == 10) ? 0 : (kind == 1 || kind == 7 || kind == 9 || kind == 41 || kind == 43) ? OFN_OVERWRITEPROMPT : OFN_FILEMUSTEXIST);
            if ((saveDlg ? GetSaveFileNameW(&ofn) : GetOpenFileNameW(&ofn)) != 0) { chosen = file; result = 2; }
        }
        if (SUCCEEDED(init)) CoUninitialize();
        { std::lock_guard lock(pickMutex); pickResult = chosen; }
        pickState = result;
    }).detach();
}
#include "ChatLogStore.h"   // the text chat folder / export / import / error block (needs the file chooser above)
static std::set<uint64_t> friendCache; static uint64_t friendCacheAt = 0; static bool friendDirty = true;
static bool IsFriend(uint64_t id) {
    const auto now = GetTickCount64();
    if (friendDirty || now - friendCacheAt > 15000) {
        friendCache.clear();
        HistEnsureLoaded();
        for (const auto& [rid, r] : histMap) if (r.isFriend) friendCache.insert(rid);
        friendCacheAt = now; friendDirty = false;
    }
    return friendCache.count(id) != 0;
}
static bool LobbyIsFriend(uint64_t key) { return IsFriend(key); }
static void LobbySetFriend(uint64_t key, bool console, int platform, const std::string& name, const std::string& platId, bool friendOn) {
    if (!key) return;
    HistRow r; const bool known = HistRead(key, r);
    r.id = key; r.isFriend = friendOn;
    if (!known) { r.console = console; r.platform = platform; r.count = 0; r.last = static_cast<long long>(std::time(nullptr)); }
    if (!name.empty() && name != "Opponent" && (r.name.empty() || !console)) r.name = name.substr(0, 64);
    if (console && !platId.empty() && r.platId.empty()) r.platId = platId.substr(0, 64);
    HistWrite(r); if (!known) HistTrim();
    friendDirty = true;
    Notify(friendOn ? "FRIEND ADDED" : "FRIEND REMOVED", HideName(r.name.empty() ? std::to_string(key) : r.name).c_str(), 3);
}
// The player-list "Note" column: the SAME note as in the PEOPLE list (Extras tab), stored in the match history file.
static std::string PlayerNoteGet(uint64_t key) { HistRow r; return (key && HistRead(key, r)) ? r.note : std::string(); }
static void PlayerNoteSet(uint64_t key, bool console, int platform, const std::string& name, const std::string& platId, const std::string& note) {
    if (!key) return;
    HistRow r; const bool known = HistRead(key, r);
    r.id = key; r.note = note.substr(0, 120);
    if (!known) { r.console = console; r.platform = platform; r.count = 0; r.last = static_cast<long long>(std::time(nullptr)); }
    if (!name.empty() && name != "Opponent" && (r.name.empty() || !console)) r.name = name.substr(0, 64);
    if (console && !platId.empty() && r.platId.empty()) r.platId = platId.substr(0, 64);
    HistWrite(r); if (!known) HistTrim();
    friendDirty = true;
    Notify(note.empty() ? "NOTE DELETED" : "NOTE SAVED", HideName(r.name.empty() ? std::to_string(key) : r.name).c_str(), 3);
}
static std::string TekkenFmt(const std::string& t) { return t.size() == 12 ? t.substr(0, 4) + "-" + t.substr(4, 4) + "-" + t.substr(8, 4) : t; }   // as shown in game
static std::string PeopleShown(const HistRow& r) { return !r.name.empty() ? r.name : !r.platId.empty() ? r.platId : TekkenFmt(r.tekken); }   // the name a PEOPLE-list row is shown with (console players have no typed name: their account name, else their Tekken ID)
static bool LooksTekken(const std::string& t) { if (t.size() != 12) return false; for (unsigned char c : t) if (!std::isalnum(c)) return false; return true; }
static std::string DateText(long long t) {
    if (t <= 0) return "unknown";
    std::time_t tt = static_cast<std::time_t>(t); std::tm tmv{};
    localtime_s(&tmv, &tt);
    char buf[32]; std::strftime(buf, sizeof(buf), "%d %b %Y", &tmv); return buf;
}
static std::string LobbyHistoryTip(uint64_t key) {
    HistRow hr;
    if (key && HistRead(key, hr) && hr.count > 0)
        return "\n\nLast played: " + DateText(hr.last) + "\n" + ((hr.console && hr.tekken.empty()) ? "Met in a lobby " : "Played against ") + std::to_string(hr.count) + (hr.count == 1 ? " time" : " times");
    return Ex.history ? "\n\nNot in your match history yet." : "\n\nMatch history is off (Extras tab > PEOPLE > Remember players I meet).";
}
static void PeopleTick(uint64_t now) {
    static uint64_t handledSince = 0, nextFriendScan = 0;
    static std::set<uint64_t> seenInLounge;
    if (!Ex.history && !Ex.friends) { seenInLounge.clear(); return; }
    VoiceChat::MatchVoicePair pair; VoiceChat::PeerView peer;
    std::vector<VoiceChat::LoungeMemberView> members; bool lounge = false;
    {
        std::lock_guard lock(VoiceChat::presentationMutex);
        const auto& mp = VoiceChat::matchVoicePair;   // copied (with the opponent) only while a NEW match still has to be handled: this runs every frame
        if (mp.present && mp.since != handledSince && now >= mp.presentAt && now - mp.presentAt <= 500) { pair = mp; peer = VoiceChat::peerView; }
        lounge = VoiceChat::FreshLounge(VoiceChat::loungeView, now);
        if (lounge && now >= nextFriendScan) members = VoiceChat::loungeView.members;
    }
    if (lounge && (Ex.friends || Ex.history) && now >= nextFriendScan) {   // friends in the lobby; console players seen in the lobby
        nextFriendScan = now + 1500;
        std::set<uint64_t> current;
        for (const auto& m : members) {
            if (m.self) continue;
            const uint64_t key = m.peer.steamId ? m.peer.steamId : m.cosmosId;
            if (!key) continue;
            current.insert(key);
            const bool isNew = !seenInLounge.count(key);
            if (!m.peer.steamId && Ex.history && isNew && m.platform != 0) {   // console player: no Steam profile, so keep what the game tells us
                HistRow row; const bool known = HistRead(key, row);
                row.id = key; row.console = true; row.platform = m.platform;
                if (!m.peer.gameName.empty()) row.name = m.peer.gameName.substr(0, 64);
                if (!m.platformId.empty()) row.platId = m.platformId.substr(0, 64);
                if (LooksTekken(m.userId)) row.tekken = m.userId;
                row.count = known ? row.count + 1 : 1; row.last = static_cast<long long>(std::time(nullptr));
                HistWrite(row);
                if (!known) HistTrim();
                friendDirty = true;
            }
            if (Ex.friends && isNew && IsFriend(key))
                Notify("FRIEND IN LOBBY", (HideName(m.peer.steamId ? m.peer.name : m.peer.gameName) + " is here.").c_str(), 6, m.peer.avatar);
        }
        seenInLounge = current;
    } else if (!lounge) seenInLounge.clear();
    const bool fresh = pair.present && now >= pair.presentAt && now - pair.presentAt <= 500;
    const uint64_t key = pair.steam ? pair.remote : pair.remoteKey;   // console opponents: their record number
    if (!fresh || (!Ex.history && !Ex.friends) || pair.since == handledSince || !key) return;
    const bool consoleOpp = !pair.steam;
    const bool named = consoleOpp || (peer.steamId == pair.remote && !peer.name.empty() && peer.name != "Opponent");
    if (!named && now - pair.since < 4000) return;   // wait (briefly) for the Steam name after the match was accepted
    handledSince = pair.since;
    HistRow row; const bool known = HistRead(key, row);
    const std::string who = !row.name.empty() ? row.name : !row.tekken.empty() ? TekkenFmt(row.tekken) : std::string("Opponent");
    const auto oppAvatar = !consoleOpp && peer.steamId == pair.remote ? peer.avatar : std::shared_ptr<const VoiceChat::Avatar>{};
    if (known && Ex.history && Ex.historyPopup) {   // 'played before' pop-up; a friend is simply added to it (no second pop-up)
        std::string detail = HideName(who) + "\nPlayed " + std::to_string(row.count) + " time(s), last " + DateText(row.last);
        if (row.isFriend) detail += "\nFriend";
        if (!row.note.empty()) detail += "\nNote: " + row.note;
        Notify("PLAYED BEFORE", detail.c_str(), 8, oppAvatar);
    } else if (Ex.friends && known && row.isFriend) {
        Notify("FRIEND IN YOUR MATCH", (HideName(who) + " is your opponent.").c_str(), 8, oppAvatar);
    }
    if (!Ex.history) return;   // only the friend alert was wanted: nothing is recorded
    row.id = key; row.console = consoleOpp;
    if (named && !consoleOpp) row.name = peer.name;
    if (!pair.remoteTekken.empty()) row.tekken = pair.remoteTekken;
    if (consoleOpp && !pair.remotePlat.empty()) row.platId = pair.remotePlat;
    row.count = known ? row.count + 1 : 1; row.last = static_cast<long long>(std::time(nullptr));
    HistWrite(row);
    if (!known) HistTrim();   // over the limit: the oldest entries are removed
    friendDirty = true;
}
static void ResetPeople() {
    const ExtrasCfg d;
    Ex.friends = d.friends; Ex.history = d.history; Ex.historyPopup = d.historyPopup; Ex.streamer = d.streamer;
    Ex.histMax = d.histMax; Ex.histNoLimit = d.histNoLimit;
    ExtrasApplyRuntime(); SaveAllSettings();
}

// ------------------------------------------------------------------ controller input display (XInput gamepads only)
struct XGamepadState { WORD wButtons; BYTE bLeftTrigger; BYTE bRightTrigger; SHORT sThumbLX, sThumbLY, sThumbRX, sThumbRY; };
struct XStateRec { DWORD dwPacketNumber; XGamepadState Gamepad; };
using XInputGetStateFn = DWORD(WINAPI*)(DWORD, XStateRec*);
constexpr WORD kXUp = 0x0001, kXDown = 0x0002, kXLeft = 0x0004, kXRight = 0x0008, kXLb = 0x0100, kXRb = 0x0200, kXA = 0x1000, kXB = 0x2000, kXX = 0x4000, kXY = 0x8000;
static uint64_t inputPreviewUntil = 0;
struct InputPanel { int kind = 0; int dx = 0, dy = 0; bool on[8]{}; std::vector<std::string> keys; };   // kind 0 XInput, 1 other controller, 2 keyboard
// Look presets for the controller panels: colours only (nothing extra is drawn or computed), 0 = the original look.
struct InputStyleDef { const char* name; int pressed[3], idle[3], bg[4], ring[3], txt[3], txtOn[3], stick[3]; };
static const InputStyleDef kInputStyles[7] = {
    {"Default (green)",        {70, 255, 130}, {55, 58, 70},   {15, 16, 23, 200}, {120, 125, 140}, {220, 225, 235}, {10, 20, 15},  {190, 195, 205}},
    {"Red",                    {255, 90, 80},  {55, 58, 70},   {15, 16, 23, 200}, {140, 110, 110}, {220, 225, 235}, {30, 10, 10},  {200, 190, 190}},
    {"Blue",                   {90, 170, 255}, {50, 56, 74},   {14, 18, 30, 200}, {110, 125, 160}, {220, 228, 240}, {8, 16, 30},   {190, 198, 215}},
    {"Gold",                   {255, 200, 60}, {62, 58, 48},   {22, 18, 10, 200}, {150, 130, 90},  {235, 228, 210}, {30, 22, 4},   {210, 200, 175}},
    {"Minimal (see-through)",  {70, 255, 130}, {55, 58, 70},   {15, 16, 23, 70},  {120, 125, 140}, {220, 225, 235}, {10, 20, 15},  {190, 195, 205}},
    {"High contrast",          {255, 255, 60}, {25, 25, 25},   {0, 0, 0, 255},    {255, 255, 255}, {255, 255, 255}, {0, 0, 0},     {255, 255, 255}},
    {"Light",                  {30, 170, 90},  {200, 205, 215},{235, 238, 245, 220},{110, 115, 130},{40, 45, 60},   {245, 255, 248},{90, 95, 110}},
};
static void PeopleExtraMenu(const HistRow& r); static int PeopleSeenIn(const HistRow& r); static void PeopleExtraModals();   // extra right-click commands and "where else is this player" for the PEOPLE list, defined in TourneyUI.h

static void DrawInputPanel(ImDrawList* draw, ImFont* font, ImVec2 mn, float s, float alpha, const InputPanel& p, const char* caption, int styleIndex = 0) {
    const InputStyleDef& st = kInputStyles[std::clamp(styleIndex, 0, 6)];
    const float w = 250 * s, h = 90 * s;
    const auto col = [alpha](int r, int g, int bl, int a = 255) { return IM_COL32(r, g, bl, static_cast<int>(a * alpha)); };
    const auto text = [&](const char* t, ImVec2 c, float size, ImU32 color) {
        const ImVec2 ts = font->CalcTextSizeA(size, (std::numeric_limits<float>::max)(), 0.0f, t);
        draw->AddText(font, size, ImVec2(c.x - ts.x * .5f, c.y - ts.y * .5f), color, t);
    };
    draw->AddRectFilled(mn, ImVec2(mn.x + w, mn.y + h), col(st.bg[0], st.bg[1], st.bg[2], st.bg[3]), 8 * s);
    const ImVec2 c(mn.x + 45 * s, mn.y + h * 0.5f);
    const ImU32 onCol = col(st.pressed[0], st.pressed[1], st.pressed[2]), offCol = col(st.idle[0], st.idle[1], st.idle[2]), ringCol = col(st.ring[0], st.ring[1], st.ring[2]),
        txtCol = col(st.txt[0], st.txt[1], st.txt[2]), txtOnCol = col(st.txtOn[0], st.txtOn[1], st.txtOn[2]);
    const auto button = [&](const char* label, ImVec2 q, bool on, float r = 15) {
        draw->AddCircleFilled(q, r * s, on ? onCol : offCol, 20);
        draw->AddCircle(q, r * s, ringCol, 20, 1.5f * s);
        text(label, q, (r > 14 ? 16 : 13) * s, on ? txtOnCol : txtCol);
    };
    if (p.kind == 2) {   // keyboard: arrow-key cross + the other keys being held
        const auto cap = [&](const char* label, ImVec2 centre, float cw, float ch, bool on) {
            const ImVec2 a(centre.x - cw * .5f, centre.y - ch * .5f), b(centre.x + cw * .5f, centre.y + ch * .5f);
            draw->AddRectFilled(a, b, on ? onCol : offCol, 4 * s);
            draw->AddRect(a, b, ringCol, 4 * s, 0, 1.2f * s);
            text(label, centre, 13 * s, on ? txtOnCol : txtCol);
        };
        cap("^", ImVec2(c.x, c.y - 24 * s), 22 * s, 20 * s, p.dy < 0); cap("v", ImVec2(c.x, c.y + 24 * s), 22 * s, 20 * s, p.dy > 0);
        cap("<", ImVec2(c.x - 24 * s, c.y + 0 * s), 22 * s, 20 * s, p.dx < 0); cap(">", ImVec2(c.x + 24 * s, c.y), 22 * s, 20 * s, p.dx > 0);
        for (size_t i = 0; i < p.keys.size() && i < 6; ++i)
            cap(p.keys[i].c_str(), ImVec2(mn.x + (120 + 42 * (i % 3)) * s, mn.y + (30 + 34 * (i / 3)) * s), 38 * s, 28 * s, true);
        if (p.keys.empty()) text("keys appear while held", ImVec2(mn.x + 168 * s, mn.y + 48 * s), 12 * s, col(130, 135, 150));
    } else {
        draw->AddCircle(c, 30 * s, ringCol, 24, 2 * s);
        draw->AddCircleFilled(ImVec2(c.x + p.dx * 18 * s, c.y + p.dy * 18 * s), 11 * s, (p.dx || p.dy) ? onCol : col(st.stick[0], st.stick[1], st.stick[2]), 16);
        if (p.kind == 0) {
            button("1", ImVec2(mn.x + 120 * s, mn.y + 32 * s), p.on[0]); button("2", ImVec2(mn.x + 156 * s, mn.y + 32 * s), p.on[1]);
            button("3", ImVec2(mn.x + 120 * s, mn.y + 66 * s), p.on[2]); button("4", ImVec2(mn.x + 156 * s, mn.y + 66 * s), p.on[3]);
            button("LB", ImVec2(mn.x + 198 * s, mn.y + 24 * s), p.on[4]); button("RB", ImVec2(mn.x + 228 * s, mn.y + 24 * s), p.on[5]);
            button("LT", ImVec2(mn.x + 198 * s, mn.y + 62 * s), p.on[6]); button("RT", ImVec2(mn.x + 228 * s, mn.y + 62 * s), p.on[7]);
        } else {
            static const char* names[] = {"1", "2", "3", "4", "5", "6", "7", "8"};
            for (int i = 0; i < 8; ++i) button(names[i], ImVec2(mn.x + (112 + 38 * (i % 4)) * s, mn.y + (30 + 34 * (i / 4)) * s), p.on[i], 13);
        }
    }
    if (caption) draw->AddText(font, 12 * s, ImVec2(mn.x + 8 * s, mn.y + h - 17 * s), col(150, 155, 170), caption);
}
// ---- device list for the "Controller to show" choice (scanned at start and by the Scan button)
struct InputDev { int code; std::string label; };
static std::vector<InputDev> inputDevs; static bool inputScanned = false;
static XInputGetStateFn GetXInputFn() {
    static XInputGetStateFn fn = nullptr; static bool tried = false;
    if (!tried) { tried = true; if (HMODULE m = LoadLibraryW(L"xinput1_4.dll")) fn = reinterpret_cast<XInputGetStateFn>(GetProcAddress(m, "XInputGetState")); }
    return fn;
}
static void ScanInputDevices() {
    inputDevs.clear(); inputScanned = true;
    bool anyX = false;
    if (const auto getState = GetXInputFn())
        for (int i = 0; i < 4; ++i) { XStateRec st{}; if (getState(static_cast<DWORD>(i), &st) == ERROR_SUCCESS) { inputDevs.push_back({1 + i, "Xbox-style controller (XInput #" + std::to_string(i + 1) + ")"}); anyX = true; } }
    const UINT joyCount = (std::min)(joyGetNumDevs(), 16u);
    for (UINT i = 0; i < joyCount; ++i) {
        JOYINFOEX info{}; info.dwSize = sizeof(info); info.dwFlags = JOY_RETURNALL;
        if (joyGetPosEx(i, &info) != JOYERR_NOERROR) continue;
        JOYCAPSW caps{}; std::string name = "Game controller " + std::to_string(i + 1);
        if (joyGetDevCapsW(i, &caps, sizeof(caps)) == JOYERR_NOERROR && caps.szPname[0]) name = Utf8(caps.szPname);
        std::string lower = name; for (auto& c : lower) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        if (anyX && (lower.find("xbox") != std::string::npos || lower.find("xinput") != std::string::npos)) continue;   // same pad as the XInput entry
        inputDevs.push_back({10 + static_cast<int>(i), "Game controller / arcade stick: " + name});
    }
    inputDevs.push_back({5, "Keyboard"});
}
static bool ReadChosenDevice(int code, InputPanel& out) {
    InputPanel p;
    if (code >= 1 && code <= 4) {
        const auto getState = GetXInputFn(); XStateRec st{};
        if (!getState || getState(static_cast<DWORD>(code - 1), &st) != ERROR_SUCCESS) return false;
        const WORD b = st.Gamepad.wButtons; p.kind = 0;
        if (b & kXLeft) p.dx = -1; if (b & kXRight) p.dx = 1;
        if (b & kXUp) p.dy = -1; if (b & kXDown) p.dy = 1;
        if (!p.dx && !p.dy) {
            if (st.Gamepad.sThumbLX < -12000) p.dx = -1; else if (st.Gamepad.sThumbLX > 12000) p.dx = 1;
            if (st.Gamepad.sThumbLY > 12000) p.dy = -1; else if (st.Gamepad.sThumbLY < -12000) p.dy = 1;
        }
        p.on[0] = (b & kXX) != 0; p.on[1] = (b & kXY) != 0; p.on[2] = (b & kXA) != 0; p.on[3] = (b & kXB) != 0;
        p.on[4] = (b & kXLb) != 0; p.on[5] = (b & kXRb) != 0; p.on[6] = st.Gamepad.bLeftTrigger > 100; p.on[7] = st.Gamepad.bRightTrigger > 100;
    } else if (code >= 10 && code <= 25) {
        JOYINFOEX info{}; info.dwSize = sizeof(info); info.dwFlags = JOY_RETURNALL;
        if (joyGetPosEx(static_cast<UINT>(code - 10), &info) != JOYERR_NOERROR) return false;
        p.kind = 1; const DWORD pov = info.dwPOV & 0xFFFF;
        if (pov != 0xFFFF) {
            if (pov >= 4500 && pov <= 13500) p.dx = 1; else if (pov >= 22500 && pov <= 31500) p.dx = -1;
            if (pov >= 31500 || pov <= 4500) p.dy = -1; else if (pov >= 13500 && pov <= 22500) p.dy = 1;
        } else {
            if (info.dwXpos < 16000) p.dx = -1; else if (info.dwXpos > 49000) p.dx = 1;
            if (info.dwYpos < 16000) p.dy = -1; else if (info.dwYpos > 49000) p.dy = 1;
        }
        for (int i = 0; i < 8; ++i) p.on[i] = (info.dwButtons & (1u << i)) != 0;
    } else if (code == 5) {
        p.kind = 2;
        DWORD process = 0; GetWindowThreadProcessId(GetForegroundWindow(), &process);
        if (process == GetCurrentProcessId() && !chatOpen) {
            const auto down = [](int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; };
            if (down(VK_LEFT) || down('A')) p.dx = -1; if (down(VK_RIGHT) || down('D')) p.dx = 1;
            if (down(VK_UP) || down('W')) p.dy = -1; if (down(VK_DOWN) || down('S')) p.dy = 1;
            for (int vk = 8; vk < 255 && p.keys.size() < 6; ++vk) {
                if (vk == VK_LEFT || vk == VK_RIGHT || vk == VK_UP || vk == VK_DOWN || vk == 'A' || vk == 'D' || vk == 'W' || vk == 'S' || vk == hk::Vk(globals::openMenuKey)) continue;
                if (!down(vk)) continue;
                std::string label = (vk >= '0' && vk <= '9') || (vk >= 'A' && vk <= 'Z') ? std::string(1, static_cast<char>(vk)) : HotkeyName(vk);
                if (label.size() > 4) label.resize(4);
                p.keys.push_back(label);
            }
        }
    } else return false;
    out = p; return true;
}
// Reads the local controller / keyboard. Returns false when nothing is to be shown. other = also look at non-XInput pads and the keyboard.
static bool GatherLocalInput(uint64_t now, bool other, InputPanel& out) {
    if (Ex.inputDevice != 0) {   // the player picked a device: use exactly that one (also what the opponent sees); falls back to Auto if it is unplugged
        static uint64_t retryAt = 0;
        if (!inputScanned) ScanInputDevices();
        bool listed = false; for (const auto& d : inputDevs) if (d.code == Ex.inputDevice) listed = true;
        if (listed && now >= retryAt) {
            if (ReadChosenDevice(Ex.inputDevice, out)) return true;
            retryAt = now + 2000;   // unplugged: do not poll it every frame
        }
    }
    static XInputGetStateFn getState = nullptr; static bool tried = false;
    if (!tried) {
        tried = true;
        if (HMODULE m = LoadLibraryW(L"xinput1_4.dll")) getState = reinterpret_cast<XInputGetStateFn>(GetProcAddress(m, "XInputGetState"));
    }
        static int pad = -1; static uint64_t nextScan = 0;
        XStateRec st{}; bool have = false;
        if (getState) {
            if (pad >= 0 && getState(static_cast<DWORD>(pad), &st) == ERROR_SUCCESS) have = true;
            else if (now >= nextScan) {   // only look for a pad every 2 s: polling empty slots can stall
                nextScan = now + static_cast<uint64_t>(std::clamp(Ex.scanSeconds, 1, 30)) * 1000; pad = -1;
                for (int i = 0; i < 4; ++i) if (getState(static_cast<DWORD>(i), &st) == ERROR_SUCCESS) { pad = i; have = true; break; }
            }
        }
        if (have) {
            const WORD b = st.Gamepad.wButtons;
            InputPanel p; p.kind = 0;
            if (b & kXLeft) p.dx = -1; if (b & kXRight) p.dx = 1;
            if (b & kXUp) p.dy = -1; if (b & kXDown) p.dy = 1;
            if (!p.dx && !p.dy) {
                if (st.Gamepad.sThumbLX < -12000) p.dx = -1; else if (st.Gamepad.sThumbLX > 12000) p.dx = 1;
                if (st.Gamepad.sThumbLY > 12000) p.dy = -1; else if (st.Gamepad.sThumbLY < -12000) p.dy = 1;
            }
            p.on[0] = (b & kXX) != 0; p.on[1] = (b & kXY) != 0; p.on[2] = (b & kXA) != 0; p.on[3] = (b & kXB) != 0;
            p.on[4] = (b & kXLb) != 0; p.on[5] = (b & kXRb) != 0; p.on[6] = st.Gamepad.bLeftTrigger > 100; p.on[7] = st.Gamepad.bRightTrigger > 100;
            out = p; return true;
        } else if (other) {
            // Not an Xbox-style pad: try other game controllers (Windows joystick API), else show the keyboard.
            static int joy = -1; static uint64_t nextJoyScan = 0;
            JOYINFOEX info{}; bool haveJoy = false;
            info.dwSize = sizeof(info); info.dwFlags = JOY_RETURNALL;
            if (joy >= 0 && joyGetPosEx(static_cast<UINT>(joy), &info) == JOYERR_NOERROR) haveJoy = true;
            else if (now >= nextJoyScan) {
                nextJoyScan = now + static_cast<uint64_t>(std::clamp(Ex.scanSeconds, 1, 30)) * 1000; joy = -1;
                for (int i = 0; i < 8 && !haveJoy; ++i) { info = {}; info.dwSize = sizeof(info); info.dwFlags = JOY_RETURNALL; if (joyGetPosEx(static_cast<UINT>(i), &info) == JOYERR_NOERROR) { joy = i; haveJoy = true; } }
            }
            InputPanel p;
            if (haveJoy) {
                p.kind = 1;
                const DWORD pov = info.dwPOV & 0xFFFF;
                if (pov != 0xFFFF) {
                    if (pov >= 4500 && pov <= 13500) p.dx = 1; else if (pov >= 22500 && pov <= 31500) p.dx = -1;
                    if (pov >= 31500 || pov <= 4500) p.dy = -1; else if (pov >= 13500 && pov <= 22500) p.dy = 1;
                } else {
                    if (info.dwXpos < 16000) p.dx = -1; else if (info.dwXpos > 49000) p.dx = 1;
                    if (info.dwYpos < 16000) p.dy = -1; else if (info.dwYpos > 49000) p.dy = 1;
                }
                for (int i = 0; i < 8; ++i) p.on[i] = (info.dwButtons & (1u << i)) != 0;
            } else {
                p.kind = 2;
                DWORD process = 0; GetWindowThreadProcessId(GetForegroundWindow(), &process);
                if (process == GetCurrentProcessId() && !chatOpen) {
                    const auto down = [](int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; };
                    if (down(VK_LEFT) || down('A')) p.dx = -1; if (down(VK_RIGHT) || down('D')) p.dx = 1;
                    if (down(VK_UP) || down('W')) p.dy = -1; if (down(VK_DOWN) || down('S')) p.dy = 1;
                    for (int vk = 8; vk < 255 && p.keys.size() < 6; ++vk) {
                        if (vk == VK_LEFT || vk == VK_RIGHT || vk == VK_UP || vk == VK_DOWN || vk == 'A' || vk == 'D' || vk == 'W' || vk == 'S' || vk == hk::Vk(globals::openMenuKey)) continue;
                        if (!down(vk)) continue;
                        std::string label = (vk >= '0' && vk <= '9') || (vk >= 'A' && vk <= 'Z') ? std::string(1, static_cast<char>(vk)) : HotkeyName(vk);
                        if (label.size() > 4) label.resize(4);
                        p.keys.push_back(label);
                    }
                }
            }
            out = p; return true;
        }
    return false;
}
static void InputShareTick(uint64_t now) {   // only while the opponent is watching (and we allow it): one cheap sample per frame
    if (VoiceChat::inputServeUntil.load() <= now || !VoiceChat::inputAllow.load()) return;
    InputPanel p; if (!GatherLocalInput(now, true, p)) return;
    VoiceChat::InputShare sh; sh.kind = p.kind; sh.dx = p.dx; sh.dy = p.dy; sh.at = now;
    for (int i = 0; i < 8; ++i) if (p.on[i]) sh.on |= static_cast<uint8_t>(1u << i);
    for (size_t i = 0; i < p.keys.size() && i < 6; ++i) { memcpy(sh.keys[i], p.keys[i].c_str(), (std::min<size_t>)(3, p.keys[i].size())); ++sh.nKeys; }
    std::lock_guard lock(VoiceChat::inputMutex); VoiceChat::localInputShare = sh;
}
static void DrawInputDisplay(const ImGuiIO& io, ImFont* font) {
    const auto now = GetTickCount64();
    const bool preview = now < inputPreviewUntil;
    if (!Ex.inputDisplay && !preview) return;
    if (io.DisplaySize.x <= 0 || io.DisplaySize.y <= 0) return;
    std::vector<std::pair<InputPanel, const char*>> panels;
    if (preview) {   // how each kind of input device looks
        InputPanel a; a.kind = 0; a.dx = 1; a.on[0] = a.on[2] = true;
        InputPanel b; b.kind = 1; b.dx = -1; b.dy = 1; b.on[0] = b.on[3] = b.on[5] = true;
        InputPanel k; k.kind = 2; k.dx = 1; k.keys = {"J", "K"};
        panels.push_back({a, "Xbox-style controller (XInput)"});
        panels.push_back({b, "Other controller / arcade stick"});
        panels.push_back({k, "Keyboard"});
    } else {
        InputPanel p;
        if (GatherLocalInput(now, Ex.inputOther, p) && (p.kind == 0 || Ex.inputOther || Ex.inputDevice != 0)) panels.push_back({p, nullptr});
    }
    if (panels.empty()) return;
    if (!font) font = ImGui::GetFont();
    const float s = std::clamp(io.DisplaySize.y / 1080.0f, .75f, 1.5f) * std::clamp(Ex.inputSize, 50, 250) / 100.0f;
    const float alpha = std::clamp(Ex.inputAlpha, 10, 100) / 100.0f;
    const float w = 250 * s, h = 90 * s, gap = 8 * s, total = h * panels.size() + gap * (panels.size() - 1);
    ImVec2 mn(std::round(std::clamp(io.DisplaySize.x * Ex.inputX / 100.0f, 0.0f, (std::max)(0.0f, io.DisplaySize.x - w))), std::round(std::clamp(io.DisplaySize.y * Ex.inputY / 100.0f, 0.0f, (std::max)(0.0f, io.DisplaySize.y - total))));
    const bool mirCtrl = SideFor(kSideCtrl, preview ? globals::previewSide : -1) == 1;   // me on the right: the panel is mirrored on the screen (the saved numbers stay as they are)
    if (mirCtrl) mn.x = std::round(io.DisplaySize.x - mn.x - w);
    auto* draw = ImGui::GetForegroundDrawList();
    OvBusyAdd(mn, ImVec2(mn.x + w, mn.y + total));
    for (size_t i = 0; i < panels.size(); ++i)
        DrawInputPanel(draw, font, ImVec2(mn.x, mn.y + (h + gap) * static_cast<float>(i)), s, alpha, panels[i].first, panels[i].second, Ex.inputStyle);
    if (preview || isOpen) PreviewDrag(mn, ImVec2(mn.x + w, mn.y + total), Ex.inputX, Ex.inputY, 0, mirCtrl ? w : 0.0f);   // while the menu is open the panel can be dragged (the same position as the sliders)
    SideHoverIcon(kSideCtrl, "ctrl_me", mn, ImVec2(mn.x + w, mn.y + total));
}

// ------------------------------------------------------------------ opponent controller display (Pro build on both sides)
static uint64_t oppPreviewUntil = 0, oppMsgPreviewUntil = 0;
static void DrawOpponentMessage(ImDrawList* draw, ImFont* font, ImVec2 mn, float s, float alpha, const char* text) {
    const float w = 250 * s, h = 90 * s;
    draw->AddRectFilled(mn, ImVec2(mn.x + w, mn.y + h), IM_COL32(15, 16, 23, static_cast<int>(200 * alpha)), 8 * s);
    draw->AddRect(mn, ImVec2(mn.x + w, mn.y + h), IM_COL32(255, 170, 70, static_cast<int>(200 * alpha)), 8 * s, 0, 1.5f * s);
    const float size = 14 * s, wrap = w - 20 * s, headSize = 12 * s;
    const ImVec2 ts = font->CalcTextSizeA(size, (std::numeric_limits<float>::max)(), wrap, text);
    const float top = mn.y + (h - (ts.y + headSize + 4 * s)) * .5f;   // header line + message, centred together
    draw->AddText(font, headSize, ImVec2(mn.x + 10 * s, top), IM_COL32(255, 170, 70, static_cast<int>(255 * alpha)), "CONTROLLER MESSAGE");
    draw->AddText(font, size, ImVec2(mn.x + 10 * s, top + headSize + 4 * s), IM_COL32(255, 200, 120, static_cast<int>(255 * alpha)), text, nullptr, wrap);
}
static void DrawOpponentInput(const ImGuiIO& io, ImFont* font) {
    const auto now = GetTickCount64();
    const bool preview = now < oppPreviewUntil, msgPreview = now < oppMsgPreviewUntil;
    if (!Ex.oppInput && !preview && !msgPreview) return;
    if (io.DisplaySize.x <= 0 || io.DisplaySize.y <= 0) return;
    VoiceChat::MatchVoicePair pair; VoiceChat::PeerView peer; bool lounge;
    { std::lock_guard lock(VoiceChat::presentationMutex); pair = VoiceChat::matchVoicePair; peer = VoiceChat::peerView; lounge = VoiceChat::FreshLounge(VoiceChat::loungeView, now); }
    const bool inMatch = pair.present && !lounge && now >= pair.presentAt && now - pair.presentAt <= 500;
    const char* message = nullptr; InputPanel panel; bool havePanel = false;
    static uint64_t msgSince = 0, msgForMatch = 0;
    if (preview) havePanel = true;   // the preview draws every kind of device (XInput, other controller, keyboard), see below
    else if (msgPreview) message = "Opponent's controller display is OFF, or they have no Pro build.";
    else {
        if (!inMatch) { msgSince = 0; return; }
        static uint64_t haltMatch = 0, haltAt = 0, resumeAt = 0; static const char* haltText = nullptr;   // once refused / no Pro build is found, all asking for this match stops
        if (haltMatch != pair.since) { haltText = nullptr; resumeAt = 0; }
        else if (haltText && Ex.oppRecheck && now - haltAt >= 10000) { haltText = nullptr; resumeAt = now; }   // ask again (one tiny packet) in case they switched it on
        if (!haltText) VoiceChat::inputWantUntil = now + 1500;   // keeps the (about once a second) request going; nothing is sent when this is off
        VoiceChat::InputShare sh; { std::lock_guard lock(VoiceChat::inputMutex); sh = VoiceChat::remoteInputShare; }
        if (sh.at && now - sh.at < 600) {
            panel.kind = sh.kind; panel.dx = sh.dx; panel.dy = sh.dy;
            for (int i = 0; i < 8; ++i) panel.on[i] = (sh.on >> i) & 1;
            for (int i = 0; i < sh.nKeys && i < 6; ++i) panel.keys.push_back(sh.keys[i]);
            havePanel = Ex.oppOther || sh.kind == 0;   // the XInput pad is always shown; a keyboard / other controller only with the tickbox
            msgSince = 0;
        } else {
            const auto denied = VoiceChat::inputDeniedAt.load();
            const bool deniedNow = denied && now - denied < 3000 && denied >= pair.since;
            const bool noMod = now - pair.since > 4000 && peer.flags < 0;
            const bool silent = now - (std::max)(pair.since, resumeAt) > 6000;
            if (deniedNow) haltText = "Opponent has their controller display OFF: they do not allow you to see it.";
            else if (noMod) haltText = "Opponent has no Pro build, so their controller cannot be shown.";
            else if (silent) haltText = "Opponent's controller display is OFF, or they have no Pro build.";
            if (haltText) { haltMatch = pair.since; haltAt = now; VoiceChat::inputWantUntil = 0; }
            message = haltText;
            if (message) {
                if (msgForMatch != pair.since || !msgSince) { msgForMatch = pair.since; if (!msgSince) msgSince = now; }
                if (now - msgSince > static_cast<uint64_t>(std::clamp(Ex.oppMsgSeconds, 2, 30)) * 1000) message = nullptr;   // shown for a short, adjustable time only
            }
        }
    }
    if (!havePanel && !message) return;
    if (!font) font = ImGui::GetFont();
    const float s = std::clamp(io.DisplaySize.y / 1080.0f, .75f, 1.5f) * std::clamp(Ex.oppSize, 50, 250) / 100.0f;
    const float alpha = std::clamp(Ex.oppAlpha, 10, 100) / 100.0f;
    const float w = 250 * s, h = 90 * s;
    ImVec2 mn(std::round(std::clamp(io.DisplaySize.x * Ex.oppX / 100.0f, 0.0f, (std::max)(0.0f, io.DisplaySize.x - w))), std::round(std::clamp(io.DisplaySize.y * Ex.oppY / 100.0f, 0.0f, (std::max)(0.0f, io.DisplaySize.y - h))));
    const bool mirOpp = SideFor(kSideCtrl, (preview || msgPreview) ? globals::previewSide : -1) == 1;   // the opponent is on the other side: mirrored too when I am on the right
    if (mirOpp) mn.x = std::round(io.DisplaySize.x - mn.x - w);
    auto* draw = ImGui::GetForegroundDrawList();
    float totalH = h;
    if (preview) {   // all device kinds, stacked like the preview of your own controller (only the XInput one when the tickbox is off)
        InputPanel a; a.kind = 0; a.dx = -1; a.on[1] = a.on[5] = true;
        InputPanel b; b.kind = 1; b.dx = 1; b.dy = -1; b.on[0] = b.on[3] = b.on[4] = true;
        InputPanel k; k.kind = 2; k.dx = -1; k.keys = {"J", "L"};
        const float gap = 8 * s;
        DrawInputPanel(draw, font, mn, s, alpha, a, "OPPONENT: Xbox-style controller (XInput)", Ex.oppStyle);
        if (Ex.oppOther) {
            DrawInputPanel(draw, font, ImVec2(mn.x, mn.y + (h + gap)), s, alpha, b, "OPPONENT: other controller / arcade stick", Ex.oppStyle);
            DrawInputPanel(draw, font, ImVec2(mn.x, mn.y + (h + gap) * 2), s, alpha, k, "OPPONENT: keyboard", Ex.oppStyle);
            totalH = h * 3 + gap * 2;
        }
    } else if (havePanel) DrawInputPanel(draw, font, mn, s, alpha, panel, "OPPONENT", Ex.oppStyle);
    else DrawOpponentMessage(draw, font, mn, s, alpha, message);
    if (preview || msgPreview || isOpen) PreviewDrag(mn, ImVec2(mn.x + w, mn.y + totalH), Ex.oppX, Ex.oppY, 0, mirOpp ? w : 0.0f);
    SideHoverIcon(kSideCtrl, "ctrl_opp", mn, ImVec2(mn.x + w, mn.y + totalH));
}

// ------------------------------------------------------------------ keys a shared setup never contains (devices, hotkeys, update address, folders)
static bool SkipProfileKey(const std::string& key) {
    return key == "x_diag_slow" || key == "x_diag_input" || key == "x_mvs_key_p1" || key == "x_mvs_key_rec" || key == "x_mvs_key_recstop" || key == "x_mvs_key_onplay" || key == "x_mvs_key_restore" || key.rfind("x_mvs_pkey", 0) == 0 || key == "x_mvs_key_p2" || key == "x_gfx_key" || key == "x_gfx_shot_key" || key == "x_gfx_peek_key" || key == "x_gfx_next_key" || key == "microphone_name" || key == "speaker_name" || key == "update_check_url" || key == "update_page_url" || key == "menu_key" ||
           key.rfind("x_cam_prev_", 0) == 0 || key == "x_cam_log_on" || key == "x_cam_log_dir" || key == "x_cam_device" || key == "x_cam_on" || key == "x_cam_share" || key == "microphone_hotkey" || key == "x_update_skip" || key == "x_hist_dir" || key == "x_chatlog_dir" || key == "x_master_file" || key == "x_net_log_dir" || key.rfind("x_share_", 0) == 0 || key == "x_net_log" || key.rfind("x_mh_key", 0) == 0 || key.rfind("x_tt_key", 0) == 0 || key.rfind("x_mh_log", 0) == 0 || key.rfind("x_tt_log", 0) == 0 || key.rfind("x_tt_live", 0) == 0 || key.rfind("x_mh_live", 0) == 0 || key.rfind("x_gfx_log", 0) == 0 || key.rfind("x_mvs_log", 0) == 0 || key == "x_mvs_ack" || key.rfind("x_key_", 0) == 0 || key == "microphone_muted" || key == "debug_log";
}
// ------------------------------------------------------------------ MASTER SAVE (v0.28): named saved setups, kept in one file you can move, share and import
// A file holds up to 50 presets. Two kinds: "voice" (voice chat setup only: the VoiceChat settings without camera, devices and hotkeys) and "all"
// (every overlay setting incl. hotkeys, devices and folders, plus copies of your camera preset files). Loading always makes an undo copy first.
struct MsPreset { std::string name, kind, date, from;   // kind: voice, all, or t0/t2/t3/t4 = one tab; from = who shared it (shown as "Shared by")
    std::vector<std::pair<std::string, std::string>> kv; std::vector<std::pair<std::string, std::vector<std::string>>> files; };
static constexpr size_t kMsMaxPresets = 100;   // per kind (voice / text / camera setups, and whole-mod setups)
static constexpr size_t kMsMaxTotal = 11 * kMsMaxPresets;   // voice + all + nine per-tab kinds
static std::vector<MsPreset> msList; static std::string msStatus; static bool msDirty = true; static std::string msPendingName; static bool msPendingAll = false; static std::string msPendingKind; static std::filesystem::path msImportSrc;
static std::filesystem::path MsPath() { return Ex.masterFile.empty() ? SettingsDir() / "voice_master_save.ini" : std::filesystem::path(WidenUtf8(Ex.masterFile)); }
static std::filesystem::path MsUndoPath() { return SettingsDir() / "voice_master_undo.ini"; }
static std::string MsCleanName(const std::string& raw) {
    std::string n; for (char c : raw) if (std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '-' || c == ' ') n += c;
    while (!n.empty() && n.back() == ' ') n.pop_back(); while (!n.empty() && n.front() == ' ') n.erase(n.begin());
    if (n.size() > 32) n.resize(32);
    return n;
}
static bool MsKeyOk(const std::string& k) {   // "Section.key", letters digits _ . only
    if (k.size() < 3 || k.size() > 80 || k.find('.') == std::string::npos || k.front() == '.' || k.back() == '.') return false;
    for (char c : k) if (!(std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '.')) return false;
    return true;
}
static bool MsNeverApply(const std::string& k) {   // a shared file can never change these
    return k == "VoiceChat.update_check_url" || k == "VoiceChat.update_page_url" || k == "VoiceChat.x_master_file" || k.find("update_check_url") != std::string::npos || k.find("update_page_url") != std::string::npos;
}
static bool MsSafeFileName(const std::string& f) { return f.rfind("voice_camera_", 0) == 0 && f.size() > 17 && f.size() < 80 && f.substr(f.size() - 4) == ".ini" && f.find_first_of("/\\:") == std::string::npos && f.find("..") == std::string::npos; }
static std::string MsClean(std::string v) { for (char& c : v) if (c == '\t' || c == '\r' || c == '\n') c = ' '; return v; }
static std::string MsToday() { const std::time_t t = std::time(nullptr); std::tm tm{}; localtime_s(&tm, &t); char b[16]; strftime(b, sizeof b, "%Y-%m-%d", &tm); return b; }
static std::string MsWrite(const std::vector<MsPreset>& list) {
    std::string o = "[T8MasterSave v1]\n";
    for (const auto& p : list) {
        o += "P\t" + p.name + "\t" + p.kind + "\t" + p.date + (p.from.empty() ? "" : "\t" + MsClean(p.from)) + "\n";
        for (const auto& [k, v] : p.kv) o += "K\t" + k + "\t" + MsClean(v) + "\n";
        for (const auto& [f, lines] : p.files) for (const auto& l : lines) o += "L\t" + f + "\t" + MsClean(l) + "\n";
    }
    return o;
}
static bool MsSaveFile(const std::filesystem::path& path, const std::vector<MsPreset>& list) {
    const std::string text = MsWrite(list);
    const auto tmp = std::filesystem::path(path.wstring() + L".tmp");
    { std::ofstream out(tmp, std::ios::binary); if (!out) return false; out << text; out.flush(); if (!out) return false; }
    std::error_code ec; std::filesystem::rename(tmp, path, ec);
    if (ec) { std::filesystem::remove(path, ec); ec.clear(); std::filesystem::rename(tmp, path, ec); }
    if (ec) { std::filesystem::remove(tmp, ec); return false; }
    return true;
}
// Reads a master save file, or an old voice_profile_*.ini (becomes one "voice" preset named after the file).
static bool MsLoadFile(const std::filesystem::path& path, std::vector<MsPreset>& out, std::string& why) {
    std::error_code ec; const auto size = std::filesystem::file_size(path, ec);
    if (ec) { why = "Could not open the file."; return false; }
    if (size > 3u * 1024 * 1024) { why = "That file is too big to be a preset file."; return false; }
    std::ifstream in(path, std::ios::binary); if (!in) { why = "Could not open the file."; return false; }
    std::string line; bool header = false, profile = false; MsPreset* cur = nullptr; int bad = 0;
    out.clear();
    while (std::getline(in, line)) {
        while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) line.pop_back();
        if (line == "[T8MasterSave v1]") { header = true; continue; }
        if (line == "[T8VoiceProfile]") { profile = true; out.push_back(MsPreset{}); out.back().kind = "voice"; cur = &out.back(); continue; }
        if (profile && cur) {
            const auto eq = line.find('='); if (eq == std::string::npos || eq == 0 || line[0] == ';' || line[0] == '[') continue;
            const std::string key = "VoiceChat." + line.substr(0, eq), val = line.substr(eq + 1);
            if (MsKeyOk(key) && val.size() <= 400 && cur->kv.size() < 600) cur->kv.emplace_back(key, val); else ++bad;
            continue;
        }
        if (!header || line.size() < 3 || line[1] != '\t') continue;
        const auto t2 = line.find('\t', 2);
        if (line[0] == 'P') {
            if (out.size() >= kMsMaxTotal) break;
            std::vector<std::string> f; size_t a = 2; while (true) { const auto b = line.find('\t', a); f.push_back(line.substr(a, b == std::string::npos ? std::string::npos : b - a)); if (b == std::string::npos) break; a = b + 1; }
            out.push_back(MsPreset{}); cur = &out.back(); cur->name = MsCleanName(f[0]); cur->kind = (f.size() > 1 && (f[1] == "all" || f[1] == "t0" || f[1] == "t1" || f[1] == "t2" || f[1] == "t3" || f[1] == "t4" || f[1] == "t5" || f[1] == "t6" || f[1] == "t7" || f[1] == "t8" || f[1] == "t9" || f[1] == "t:")) ? f[1] : "voice"; cur->date = f.size() > 2 ? f[2].substr(0, 10) : "";
            if (f.size() > 3) { for (char& c : f[3]) if (static_cast<unsigned char>(c) < 32) c = ' '; cur->from = f[3].substr(0, 40); }
            if (cur->name.empty()) { out.pop_back(); cur = nullptr; }
        } else if (cur && t2 != std::string::npos) {
            const std::string a = line.substr(2, t2 - 2), b = line.substr(t2 + 1);
            if (line[0] == 'K') { if (MsKeyOk(a) && b.size() <= 400 && cur->kv.size() < 1500) cur->kv.emplace_back(a, b); else ++bad; }
            else if (line[0] == 'L' && MsSafeFileName(a) && b.size() <= 600) {
                if (cur->files.empty() || cur->files.back().first != a) { if (cur->files.size() >= 60) continue; cur->files.push_back({a, {}}); }
                if (cur->files.back().second.size() < 400) cur->files.back().second.push_back(b);
            } else ++bad;
        }
    }
    if (!header && !profile) { why = "That file is not a Voice of Destruction preset file."; return false; }
    if (profile) { std::string n = path.stem().string(); if (n.rfind("voice_profile_", 0) == 0) n = n.substr(14); for (auto& p : out) { p.name = MsCleanName(n); if (p.name.empty()) p.name = "Imported"; p.date = ""; } }
    if (bad) why = std::to_string(bad) + " unreadable line(s) were skipped.";
    return true;
}
static void MsReload() { msList.clear(); std::string why; std::error_code ec; if (std::filesystem::exists(MsPath(), ec)) { if (!MsLoadFile(MsPath(), msList, why)) { msStatus = "The Master save file could not be read: " + why; msList.clear(); } } msDirty = false; }
static MsPreset MsCapture(const std::string& name, bool all) {
    SaveSettings(false);
    MsPreset p; p.name = name; p.kind = all ? "all" : "voice"; p.date = MsToday();
    if (all) { for (const auto& full : kv::userSettings->GetKeys()) if (MsKeyOk(full) && !MsNeverApply(full)) { const auto dot = full.find('.'); p.kv.emplace_back(full, kv::userSettings->GetValue(full.substr(dot + 1), full.substr(0, dot))); } }
    else for (const auto& key : kv::userSettings->GetKeysInSection("VoiceChat")) {
        if (SkipProfileKey(key) || key.rfind("x_master", 0) == 0 || key.rfind("x_remember", 0) == 0 || key.rfind("x_last_", 0) == 0 || key.rfind("x_share_", 0) == 0 || key.rfind("x_gfx", 0) == 0 || key.rfind("x_mvs", 0) == 0 || key.rfind("x_mh_", 0) == 0 || key.rfind("x_tt_", 0) == 0) continue;   // the whole voice chat topic incl. its Camera tab; never hotkeys, device names, folders, update addresses or the page-memory / sharing choices
        p.kv.emplace_back("VoiceChat." + key, kv::userSettings->GetValue(key, "VoiceChat"));
    }
    if (all) {   // copies of the camera preset files
        std::error_code ec;
        for (const auto& entry : std::filesystem::directory_iterator(SettingsDir(), ec)) {
            const auto fn = entry.path().filename().string();
            if (!MsSafeFileName(fn) || p.files.size() >= 40) continue;
            std::ifstream in(entry.path(), std::ios::binary); if (!in) continue;
            std::vector<std::string> lines; std::string l; while (std::getline(in, l) && lines.size() < 300) { while (!l.empty() && (l.back() == '\r' || l.back() == '\n')) l.pop_back(); if (l.size() <= 600) lines.push_back(l); }
            p.files.push_back({fn, std::move(lines)});
        }
    }
    return p;
}
static bool MsIndexOfK(const std::string& name, const std::string& kind, size_t& at) { for (size_t i = 0; i < msList.size(); ++i) if (msList[i].kind == kind && _stricmp(msList[i].name.c_str(), name.c_str()) == 0) { at = i; return true; } return false; }
static size_t MsCountK(const std::string& kind) { size_t n = 0; for (const auto& p : msList) if (p.kind == kind) ++n; return n; }
static bool MsIndexOf(const std::string& name, bool all, size_t& at) { return MsIndexOfK(name, all ? "all" : "voice", at); }
static size_t MsCount(bool all) { return MsCountK(all ? "all" : "voice"); }
// Which settings belong to which tab (hotkeys, devices, folders and update addresses are never part of any preset).
static bool MsTabKey(int tab, const std::string& key) {
    if (tab == 6) return key == "x_update_startup" || key == "x_update_badge";   // UPDATES page (never the update address or the skipped version)
    if (SkipProfileKey(key) || key.rfind("x_master", 0) == 0 || key.rfind("x_last_", 0) == 0 || key.rfind("x_remember", 0) == 0 || key.rfind("x_update", 0) == 0 || key.rfind("x_share_", 0) == 0) return false;
    const bool x = key.rfind("x_", 0) == 0;
    const bool net = key.rfind("x_net", 0) == 0 || key == "x_relay_info" || key == "x_pre_warn" || key.rfind("x_warn_", 0) == 0;
    const bool cam = key.rfind("x_cam", 0) == 0;
    const bool web = key.rfind("x_web", 0) == 0;   // WINDOWS page (the two overlay-wide "block game keyboard / controllers" boxes stay with the Extras tab)
    const bool gfxKey = key.rfind("x_gfx", 0) == 0;                                                // GRAPHICS page
    const bool mvsKey = key.rfind("x_mvs", 0) == 0;                                                // MOVESET SELECTOR page
    const bool mhKey = key.rfind("x_mh_", 0) == 0 && key.rfind("x_mh_live", 0) != 0, ttKey = key.rfind("x_tt_", 0) == 0 && key.rfind("x_tt_live", 0) != 0;   // MATCHES & HISTORY / TOURNAMENT & TOOLS (the live names and scores are never part of a preset)
    if (key.rfind("voice_slot_", 0) == 0 || key.rfind("diag_slot_", 0) == 0 || (key.size() > 4 && key.compare(key.size() - 4, 4, "_dir") == 0)) return false;   // old slots and folder choices are never part of a preset
    if (tab == 5) return web;
    if (tab == 7) return gfxKey;
    if (tab == 8) return mvsKey;
    if (tab == 9) return mhKey;
    if (tab == 10) return ttKey;
    static const char* lat[] = {"jitter_start_delay_ms_v2", "jitter_stale_timeout_ms_v2", "identity_poll_interval_ms", "overlay_scale_percent", "menu_scale_percent", "ui_theme_v2", "menu_transparency_percent_v2", "notify_transparency_percent",
        "notify_voice", "notify_corner", "notify_seconds", "matchup_icon", "matchup_icon_y_percent_v2", "matchup_icon_x_percent", "early_icon_x_percent", "early_icon_y_percent", "preview_side", "swap_tile_sides_v3", "pre_accept_check"};
    bool latency = false; for (const char* l : lat) if (key == l) { latency = true; break; }
    switch (tab) { case 0: return !x && !latency; case 1: return latency; case 2: return x && !net && !cam && !web && !gfxKey && !mvsKey && !mhKey && key.rfind("x_tt_", 0) != 0; case 3: return cam; case 4: return net; default: return false; }
}
static MsPreset MsCaptureTab(const std::string& name, int tab) {
    FlushSettings();
    SaveSettings(false);
    MsPreset p; p.name = name; p.kind = "t" + std::to_string(tab); p.date = MsToday();
    for (const auto& key : kv::userSettings->GetKeysInSection("VoiceChat")) if (MsTabKey(tab, key)) p.kv.emplace_back("VoiceChat." + key, kv::userSettings->GetValue(key, "VoiceChat"));
    return p;
}
static void MsSaveCurrent(const std::string& rawName, bool all) {
    const std::string name = MsCleanName(rawName);
    if (name.empty()) { msStatus = "Type a name first (letters, numbers, spaces, - or _; up to 32)."; return; }
    if (msDirty) MsReload();
    size_t at = 0; const bool exists = MsIndexOf(name, all, at);
    if (!exists && MsCount(all) >= kMsMaxPresets) { msStatus = std::string("You already have ") + std::to_string(kMsMaxPresets) + " saved " + (all ? "ALL" : "voice chat") + " setups. Delete one first."; return; }
    MsPreset p = MsCapture(name, all);
    if (exists) msList[at] = p; else msList.push_back(p);
    msStatus = MsSaveFile(MsPath(), msList) ? std::string(exists ? "Replaced '" : "Saved '") + name + "' (" + std::to_string(p.kv.size()) + " settings) in " + Utf8(MsPath().wstring()) : "Could not write the Master save file (is the folder writable?). Nothing was changed.";
    if (msStatus.rfind("Could not", 0) == 0) msDirty = true;
}
static void MsApply(const MsPreset& p, bool makeUndo = true) {
    FlushSettings();
    if (makeUndo) { std::vector<MsPreset> undo{MsCapture("undo", true)}; MsSaveFile(MsUndoPath(), undo); }
    int applied = 0, skipped = 0;
    const int tabKind = (p.kind.size() == 2 && p.kind[0] == 't') ? p.kind[1] - '0' : -1;
    for (const auto& [full, val] : p.kv) {
        if (!MsKeyOk(full) || MsNeverApply(full)) { ++skipped; continue; }
        if (tabKind >= 0 && (full.rfind("VoiceChat.", 0) != 0 || !MsTabKey(tabKind, full.substr(10)))) { ++skipped; continue; }   // a tab preset can only touch its own tab
        const auto dot = full.find('.'); setKey(full.substr(0, dot), full.substr(dot + 1), val); ++applied;
    }
    int files = 0;
    for (const auto& [fn, lines] : p.files) {
        if (!MsSafeFileName(fn)) continue;
        const auto target = SettingsDir() / fn; std::error_code ec; if (std::filesystem::exists(target, ec)) continue;   // never overwrites a camera preset you already have
        std::ofstream out(target, std::ios::binary); if (!out) continue; for (const auto& l : lines) out << l << "\n"; ++files;
    }
    LoadSettings(); SaveAllSettings(); ExtrasApplyRuntime();
    msStatus = "Loaded '" + p.name + "': " + std::to_string(applied) + " settings applied" + (skipped ? ", " + std::to_string(skipped) + " skipped (not allowed)" : "") + (files ? ", " + std::to_string(files) + " camera preset file(s) restored" : "") + ". An undo copy was made.";
}
static void MsImportFrom(const std::filesystem::path& src) {
    std::vector<MsPreset> in; std::string why;
    if (!MsLoadFile(src, in, why)) { msStatus = why; return; }
    if (msDirty) MsReload();
    int added = 0, skipped = 0;
    for (auto& p : in) {
        if (MsCountK(p.kind) >= kMsMaxPresets) { ++skipped; continue; }
        std::string name = p.name; int n = 2; size_t at = 0;
        while (MsIndexOfK(name, p.kind, at)) { name = MsCleanName(p.name.substr(0, 28)) + " (" + std::to_string(n++) + ")"; if (n > 60) break; }
        if (MsIndexOfK(name, p.kind, at)) { ++skipped; continue; }
        p.name = name; if (p.date.empty()) p.date = MsToday(); msList.push_back(p); ++added;
    }
    if (added && !MsSaveFile(MsPath(), msList)) { msStatus = "Could not write the Master save file. Nothing was imported."; msDirty = true; return; }
    msStatus = "Imported " + std::to_string(added) + " preset(s)" + (skipped ? ", " + std::to_string(skipped) + " skipped (50 presets is the limit or the name clashed)" : "") + (why.empty() ? "" : ". " + why);
}
static void MsPickTick() {   // finished file dialogs (kinds 8 import, 9 export, 10 choose file); runs while the Master save window is open
    const int st = pickState.load();
    if ((st != 2 && st != 3) || (pickKind != 8 && pickKind != 9 && pickKind != 10)) return;
    std::wstring chosen; { std::lock_guard lock(pickMutex); chosen = pickResult; }
    if (st == 2 && !chosen.empty()) {
        const std::filesystem::path path(chosen);
        if (pickKind == 8) MsImportFrom(path);
        else if (pickKind == 9) {
            if (msDirty) MsReload();
            std::vector<MsPreset> one; size_t at = 0;
            if (!msPendingName.empty() && MsIndexOfK(msPendingName, msPendingKind.empty() ? (msPendingAll ? "all" : "voice") : msPendingKind, at)) one.push_back(msList[at]); else one = msList;
            msStatus = MsSaveFile(path, one) ? "Exported " + std::to_string(one.size()) + " preset(s) to " + Utf8(chosen) : "Could not write there.";
        } else {
            std::vector<MsPreset> existing; std::string why; std::error_code ec;
            if (std::filesystem::exists(path, ec) && !MsLoadFile(path, existing, why)) msStatus = "That file exists but is not a Master save file, so it was not used.";
            else { Ex.masterFile = Utf8(chosen); SaveAllSettings(); msDirty = true; msStatus = "Master save file: " + Utf8(chosen) + (std::filesystem::exists(path, ec) ? "" : " (will be created with your first save)"); }
        }
    }
    pickState = 0;
}
static bool msOpen = false;
// Small preset bar for one tab (0 Voice/Effects/Text, 2 Extras, 3 Camera, 4 Network). Saves only that tab's settings into the same Master save file.
// ---- Sharing a setup with another Pro user over Steam (offer -> they accept -> small pieces). Nothing is ever applied automatically.
static bool shareOpenReq = false; static std::string shareSendKind, shareSendName;
static char ShareKindChar(const std::string& kind) { return kind == "voice" ? 'v' : (kind.size() == 2 && kind[0] == 't' && kind[1] >= '0' && kind[1] <= '4') ? kind[1] : 0; }   // Windows / Updates / Graphics presets (t5-t7) are personal: never sent or received
static std::string ShareKindText(char k) { switch (k) { case 'v': return "Voice chat setup"; case '0': return "Voice, Effects & Text tab"; case '1': return "Latency & Diagnostics tab"; case '2': return "Extras tab"; case '3': return "Camera tab"; case '4': return "Network tab"; default: return "Setup"; } }
static void ShareSyncBlocked() { ExtrasApplyRuntime(); }
static void ShareSyncFriends() {   // my Friend ticks, copied for the Steam thread (which decides who may send me files when "friends only" is on)
    HistEnsureLoaded(); std::set<uint64_t> ids; for (const auto& [rid, r] : histMap) if (r.isFriend) ids.insert(rid);
    std::lock_guard lock(VoiceChat::shareMutex); VoiceChat::shareFriends = std::move(ids);
}
static bool ShareIsBlocked(uint64_t id) {
    if ((VoiceChat::BlockOf(id) & 7) == 7) return true;
    std::lock_guard lock(VoiceChat::shareMutex); return VoiceChat::shareBlocked.count(id) != 0;
}
static void ShareBlockId(uint64_t id) { if (!id) return; if (!Ex.shareBlocked.empty()) Ex.shareBlocked += ","; Ex.shareBlocked += std::to_string(id); ShareSyncBlocked(); SaveAllSettings(); }
struct ShareWho { uint64_t id; std::string name; int flags; };
static std::vector<ShareWho> SharePeople(uint64_t now) {   // the opponent of a match, or the members of a lobby; console players have id 0
    std::vector<ShareWho> people;
    std::lock_guard lock(VoiceChat::presentationMutex);
    if (VoiceChat::peerView.steamId && VoiceChat::peerView.connected) people.push_back({VoiceChat::peerView.steamId, VoiceChat::peerView.name, VoiceChat::peerView.flags});
    if (VoiceChat::FreshLounge(VoiceChat::loungeView, now)) for (const auto& m : VoiceChat::loungeView.members) {
        if (m.self) continue; bool seen = false; for (const auto& w : people) if (m.peer.steamId && w.id == m.peer.steamId) seen = true;
        if (!seen && people.size() < 40) people.push_back({m.peer.steamId, m.peer.name.empty() ? std::string("Console player") : m.peer.name, m.peer.flags});
    }
    return people;
}
static void ShareAskToSend(const MsPreset& p) {
    if (!ShareKindChar(p.kind)) return;
    if (!VoiceChat::shareAllow.load()) { Notify("SHARING IS OFF", "Tick 'Allow sharing setups with other Pro users' on the Master save page first.", 4); return; }
    if (SharePeople(GetTickCount64()).empty()) { Notify("NOBODY TO SEND TO", "Sharing only works with players in your match or lobby. Offline or in menus there is no one connected.", 4.5); return; }
    shareSendKind = p.kind; shareSendName = p.name; shareOpenReq = true;
}
// "<name> sent you a file" notice on the presets button of the tab the file is for. One at a time (the first one wins, others are ignored, no queue); it stays until OK is pressed or the presets button is clicked.
static int tabNoticeTab = -1; static std::string tabNoticeWho;
static int tabNoticePreviewTab = -1; static uint64_t tabNoticePreviewUntil = 0;
static void ShareImportText(const std::string& text, uint64_t from) {   // a finished download: becomes an ordinary preset marked "Shared by <Steam name>"
    const std::filesystem::path tmp = SettingsDir() / "voice_share_in.tmp";
    { std::ofstream out(tmp, std::ios::binary); if (!out) return; out << text; }
    std::vector<MsPreset> in; std::string why; const bool ok = MsLoadFile(tmp, in, why); std::error_code ec; std::filesystem::remove(tmp, ec);
    if (!ok || in.empty()) { std::lock_guard lock(VoiceChat::shareMutex); VoiceChat::shareStatus = "A received setup could not be read and was dropped."; return; }
    if (msDirty) MsReload();
    std::string who = VoiceChat::HistName(from); if (who.empty()) who = "a Steam player"; for (char& c : who) if (c == '\t' || c == '\r' || c == '\n') c = ' '; who = who.substr(0, 32);
    int added = 0;
    for (auto& p : in) {
        if (p.kind == "all" || !ShareKindChar(p.kind) || MsCountK(p.kind) >= kMsMaxPresets) continue;
        const int tab = p.kind == "voice" ? -1 : p.kind[1] - '0';
        std::vector<std::pair<std::string, std::string>> keep;
        for (const auto& kvp : p.kv) {   // only settings that belong in that kind of setup: never hotkeys, devices, folders or addresses
            if (kvp.first.rfind("VoiceChat.", 0) != 0) continue; const std::string key = kvp.first.substr(10);
            const bool okKey = tab < 0 ? (!SkipProfileKey(key) && key.rfind("x_cam", 0) != 0 && key.rfind("x_master", 0) != 0 && key.rfind("x_share_", 0) != 0 && key.rfind("x_gfx", 0) != 0 && key.rfind("x_mvs", 0) != 0 && key.rfind("x_mh_", 0) != 0 && key.rfind("x_tt_", 0) != 0) : MsTabKey(tab, key);
            if (okKey && !MsNeverApply(kvp.first)) keep.push_back(kvp);
        }
        p.kv = std::move(keep); p.files.clear(); p.from = who; if (p.date.empty()) p.date = MsToday();
        std::string name = p.name; int n = 2; size_t at = 0;
        while (MsIndexOfK(name, p.kind, at) && n < 60) name = MsCleanName(p.name.substr(0, 28)) + " (" + std::to_string(n++) + ")";
        if (MsIndexOfK(name, p.kind, at)) continue;
        p.name = name; msList.push_back(p); ++added;
        if (tab >= 0 && tab <= 4 && tabNoticeTab < 0) { tabNoticeTab = tab; tabNoticeWho = who; }   // only when no notice is showing
    }
    if (added && MsSaveFile(MsPath(), msList)) { Notify("SETUP RECEIVED", ("From " + who + ". Find it in the presets list (marked 'Shared by'). It is not applied until you press Load.").c_str(), 7); std::lock_guard lock(VoiceChat::shareMutex); VoiceChat::shareStatus = "Received a setup from " + who + "."; }
    else { msDirty = true; std::lock_guard lock(VoiceChat::shareMutex); VoiceChat::shareStatus = "A received setup could not be saved."; }
}
static uint64_t sharePreviewUntil = 0, sharePreviewNext = 0; static int sharePreviewIdx = 0;
static void SharePreviewTick(uint64_t now) {   // 10 s preview: cycles the sharing prompts in the top-right stack. Never pushes a real prompt out (waits while 3 are showing).
    if (now >= sharePreviewUntil || now < sharePreviewNext || notifications.size() >= 3) return;
    static const char* t[8] = {"SETUP OFFERED", "NOT YOUR FRIEND", "SETUP RECEIVED", "SENDING", "CANNOT SEND", "CANNOT SEND", "CANNOT SEND", "NO ANSWER"};
    static const char* d[8] = {"Example Player wants to send you a setup. Open the overlay to answer.", "Be cautious: this player is not on your friends list. Only accept setups from people you trust.", "From Example Player. It is in your presets list marked 'Shared by'. Nothing is applied until you press Load.",
        "Offer sent. Waiting for them to answer...", "That player has no voice mod.", "That player has the original mod only (no Pro build), so it cannot be received.", "Console players cannot receive setups.", "No answer. They may not use the Pro build, or have sharing off."};
    Notify(t[sharePreviewIdx % 8], d[sharePreviewIdx % 8], 2.2); ++sharePreviewIdx; sharePreviewNext = now + 1250;
}
static void DrawSharePopups() {
    const uint64_t now = GetTickCount64();
    SharePreviewTick(now);
    { static uint64_t nextFriendSync = 0; if (now >= nextFriendSync) { nextFriendSync = now + 2000; ShareSyncFriends(); } }
    {   // every sharing result also shows as a top-right message (not only on the Master save page)
        static std::string lastStatus; std::string st; { std::lock_guard lock(VoiceChat::shareMutex); st = VoiceChat::shareStatus; }
        if (st != lastStatus) { lastStatus = st; if (!st.empty() && st.rfind("Received a setup", 0) != 0 && st != "Sending offer...") Notify("SHARING", st.c_str(), 4); }
    }
    { std::string text; uint64_t from = 0; { std::lock_guard lock(VoiceChat::shareMutex); if (VoiceChat::shareInReady) { text = std::move(VoiceChat::shareInText); from = VoiceChat::shareInFrom; VoiceChat::shareInReady = false; } } if (!text.empty()) ShareImportText(text, from); }
    VoiceChat::ShareInOffer offer; { std::lock_guard lock(VoiceChat::shareMutex); offer = VoiceChat::shareIn; }
    static uint16_t notedId = 0; static uint64_t notedFrom = 0; static bool openIt = false;
    if (offer.state == 1) {
        VoiceChat::WantHistAvatar(offer.from);
        if (offer.id != notedId || offer.from != notedFrom) { notedId = offer.id; notedFrom = offer.from; openIt = true; std::string who = VoiceChat::HistName(offer.from); Notify("SETUP OFFERED", ((who.empty() ? std::string("A player") : who) + " wants to send you a setup. Open the overlay to answer.").c_str(), 8); }
    } else if (offer.state == 0) notedId = 0;
    if (offer.state == 1 && openIt && !ImGui::IsPopupOpen("Setup offered##shin")) { ImGui::OpenPopup("Setup offered##shin"); openIt = false; }
    if (ImGui::BeginPopupModal("Setup offered##shin", nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoCollapse)) {
        if (offer.state != 1) ImGui::CloseCurrentPopup();
        else {
            std::string who = VoiceChat::HistName(offer.from); if (who.empty()) who = "A Steam player";
            const bool friendOk = IsFriend(offer.from);
            const auto avatar = Ex.streamer ? std::shared_ptr<const VoiceChat::Avatar>{} : VoiceChat::HistAvatar(offer.from);
            DrawAvatar(ImGui::GetWindowDrawList(), ImGui::GetCursorScreenPos(), 40.0f, avatar); ImGui::Dummy(ImVec2(46, 40)); ImGui::SameLine();
            ImGui::BeginGroup(); ImGui::Text("%s", Ex.streamer ? "A player" : who.c_str());
            ImGui::TextDisabled("%s", friendOk ? "Steam friend" : "Not on your Steam friends list"); ImGui::EndGroup();
            Tip(("Steam name: " + (Ex.streamer ? std::string("(hidden: streamer mode)") : who) + "\nWhat it is: " + ShareKindText(offer.kind) + " named '" + offer.name + "'\nSettings in it: " + std::to_string(offer.settings) + "\nSize: " + std::to_string((offer.total + 1023) / 1024) + " KB\n"
                "The name comes from Steam, not from the file, so it cannot be faked by the file.").c_str());
            ImGui::Separator();
            ImGui::Text("wants to send you a saved setup:"); ImGui::Text("'%s'  (%s, %d settings)", offer.name.c_str(), ShareKindText(offer.kind).c_str(), offer.settings);
            if (!friendOk) ImGui::TextColored(ImVec4(.95f, .65f, .2f, 1), "This player is not your friend. Be cautious: only accept setups from people you trust.");
            ImGui::TextWrapped("Nothing is applied. If you accept, it is added to your presets list marked 'Shared by', and you choose later whether to load it. It can never change your microphone, speakers, hotkeys, folders or update address.");
            if (ImGui::Button("Accept")) { VoiceChat::shareAnswer = 1; ImGui::CloseCurrentPopup(); }
            Tip("Download it (a few small pieces, paused if your connection is struggling). It only goes into your presets list.");
            ImGui::SameLine(); if (ImGui::Button("Decline")) { VoiceChat::shareAnswer = 2; ImGui::CloseCurrentPopup(); }
            ImGui::SameLine(); if (ImGui::Button("Decline and block this player")) { ShareBlockId(offer.from); VoiceChat::shareAnswer = 2; ImGui::CloseCurrentPopup(); }
            Tip("Declines and ignores every future offer from this player. You can unblock them in the Master save window.");
        }
        ImGui::EndPopup();
    }
    // ---- choose who to send to
    if (shareOpenReq) { ImGui::OpenPopup("Send a setup##shsend"); shareOpenReq = false; }
    if (ImGui::BeginPopupModal("Send a setup##shsend", nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoCollapse)) {
        ImGui::Text("Send '%s' to:", shareSendName.c_str());
        Tip("Works with anyone in your match or lobby who runs the Pro build. They get a prompt and choose whether to accept; nothing is applied for them. Players with the original mod simply never see it.");
        const std::vector<ShareWho> people = SharePeople(now);
        if (!VoiceChat::shareAllow.load()) ImGui::TextColored(ImVec4(.9f, .35f, .3f, 1), "Sharing is switched off (tickbox in the Master save window).");
        if (people.empty()) ImGui::TextDisabled("Nobody to send to right now (you need to be in a match or a lobby).");
        for (const auto& w : people) {
            ImGui::PushID(static_cast<int>(w.id & 0x7FFFFFFF));
            ImGui::Text("%s", Ex.streamer ? "(hidden)" : w.name.c_str()); ImGui::SameLine();
            const bool console = w.id == 0;
            if (console) { ImGui::TextDisabled("Console player: cannot receive setups."); ImGui::PopID(); continue; }
            if (w.flags < 0) { ImGui::TextColored(ImVec4(.95f, .65f, .2f, 1), "(no Pro mod seen)"); Tip("This player has the original mod or no voice mod, as far as the mod can tell. Only the Pro build can receive setups, so this may get no answer."); ImGui::SameLine(); }
            if (ImGui::SmallButton("Send")) {
                if (ShareIsBlocked(w.id)) { Notify("CANNOT SEND", "You blocked this player, so nothing was sent. Unblock them first (Extras tab > PEOPLE: FRIENDS, MATCH HISTORY, STREAMER MODE).", 5); ImGui::PopID(); continue; }
                if (msDirty) MsReload(); size_t at = 0;
                if (w.flags < 0) Notify("NO PRO MOD SEEN", "This player may have the original mod or no mod, so the offer may get no answer.", 4);
                if (MsIndexOfK(shareSendName, shareSendKind, at)) {
                    std::vector<MsPreset> one{msList[at]}; one[0].from.clear(); one[0].files.clear();
                    std::lock_guard lock(VoiceChat::shareMutex); VoiceChat::shareOutReq = {w.id, one[0].name, MsWrite(one), ShareKindChar(one[0].kind), static_cast<int>(one[0].kv.size())}; VoiceChat::shareOutValid = true; VoiceChat::shareStatus = "Sending offer...";
                    ImGui::CloseCurrentPopup();
                }
            }
            ImGui::PopID();
        }
        if (ImGui::Button("Cancel") || ImGui::IsKeyPressed(ImGuiKey_Escape, false)) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
}
static void DrawShareSection() {   // inside the Master save window
    ImGui::BeginDisabled(Ex.shareFriendsOnly);   // "friends only" overrides this box while it is ticked
    XCheckT(228, "Allow sharing setups with everyone (all Pro users)", Ex.shareAllow,
        "Default ON. Lets you send and receive saved setups (voice chat and per-tab presets only) with players in your match or lobby who run the Pro build. Nothing is applied automatically: the other player always gets a prompt.\n"
        "Blocked players (the sharing block list, or fully blocked in the Players list) can never send you files and you cannot send to them.\n"
        "WARNING: this uses the network a little, also during fights and lobbies. It is small and slow on purpose and pauses when your connection shows trouble, but if you want zero extra traffic in a fight, switch this off.");
    ImGui::EndDisabled();
    XCheck("Allow sharing setups with friends only", Ex.shareFriendsOnly,
        "Default OFF. When ticked, only players you ticked 'Friend' in the Players list can send you files; anyone else is told \"This player only accepts files from friends.\" and you get nothing from them.\n"
        "You can still SEND to anyone whose own box allows it (their 'everyone' box, or their friends-only box if you are their friend). The box above is greyed while this one is ticked.\n"
        "With both boxes unticked, sharing is off completely.");
    std::string status; int prog = VoiceChat::shareProgress.load(); { std::lock_guard lock(VoiceChat::shareMutex); status = VoiceChat::shareStatus; }
    if (!status.empty()) { ImGui::TextWrapped("%s%s", status.c_str(), prog >= 0 ? (" (" + std::to_string(prog) + "%)").c_str() : ""); }
    if (ImGui::SmallButton("Preview prompts (10 s)")) { sharePreviewUntil = GetTickCount64() + 10000; sharePreviewNext = 0; sharePreviewIdx = 0; }
    Tip("Shows, for 10 seconds, the pop-ups the sharing feature can show in the top-right corner, one after another: a setup offered to you, the 'not your friend' warning, a setup received, sending, and the 'cannot send' cases (no voice mod, original mod only, console player, no answer). They stack with other messages and never replace a real one.");
    if (!Ex.shareBlocked.empty() && ImGui::SmallButton("Unblock everyone who sent offers I blocked")) { Ex.shareBlocked.clear(); ShareSyncBlocked(); SaveAllSettings(); }
    Tip("Players you chose 'Decline and block' for can send offers again.");
}
static bool ModeApplyNamed(const std::string& name) {
    if (msDirty) MsReload(); size_t at = 0;
    if (!MsIndexOfK(name, "t0", at)) return false;
    MsApply(msList[at], false);   // automatic switch: no undo copy, so your own undo copy is never overwritten
    return true;
}
static void DrawTabPresets(int tab) {
    static int sel[11] = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}; static char nameBuf[11][40] = {};
    const std::string kind = std::string("t") + static_cast<char>('0' + tab);   // tab 10 is written ':' so every kind stays two characters
    if (msDirty) MsReload();
    std::vector<int> idx; for (int i = 0; i < static_cast<int>(msList.size()); ++i) if (msList[i].kind == kind) idx.push_back(i);
    if (sel[tab] >= static_cast<int>(idx.size())) sel[tab] = -1;
    ImGui::PushID(1500 + tab);
    static const char* tabNames[11] = {"Voice, Effects & Text", "Latency & Diagnostics", "Extras", "Camera", "Network", "Windows", "Updates", "Graphics", "Moveset selector", "Matches & History", "Tournament & Tools"};
    {   // a small button on the left (not a bar across the overlay): "> Presets for Camera tab". Closed by default; each tab remembers whether it was left open.
        const std::string title = std::string("Presets for ") + tabNames[std::clamp(tab, 0, 10)] + (tab >= 5 ? " page" : " tab");
        const bool open = (Ex.presetOpen >> tab & 1) != 0;
        const ImGuiStyle& st = ImGui::GetStyle();
        const float arrowW = ImGui::GetFontSize();
        const ImVec2 textSize = ImGui::CalcTextSize(title.c_str());
        const ImVec2 size(textSize.x + arrowW + st.FramePadding.x * 3.0f, textSize.y + st.FramePadding.y * 2.0f);
        const ImVec2 p = ImGui::GetCursorScreenPos();
        const bool clicked = ImGui::InvisibleButton("##presetsToggle", size);
        const bool held = ImGui::IsItemActive(), hovered = ImGui::IsItemHovered();
        ImDrawList* draw = ImGui::GetWindowDrawList();
        draw->AddRectFilled(p, ImVec2(p.x + size.x, p.y + size.y), ImGui::GetColorU32(held ? ImGuiCol_ButtonActive : hovered ? ImGuiCol_ButtonHovered : ImGuiCol_Button), st.FrameRounding);
        ImGui::RenderArrow(draw, ImVec2(p.x + st.FramePadding.x, p.y + st.FramePadding.y), ImGui::GetColorU32(ImGuiCol_Text), open ? ImGuiDir_Down : ImGuiDir_Right, 1.0f);
        draw->AddText(ImVec2(p.x + st.FramePadding.x * 2.0f + arrowW, p.y + st.FramePadding.y), ImGui::GetColorU32(ImGuiCol_Text), title.c_str());
        Tip("Save this tab's settings under a name and switch between them in one click. Only the settings on THIS tab are saved or loaded: hotkeys, microphone/speaker names, folders and update addresses are never part of a preset.\n"
            "Presets live in the Master save file (same place as the MASTER SAVE page), up to 100 per tab. Loading makes an undo copy first (MASTER SAVE > Undo last load).\n"
            "Click to open or close. Each tab remembers whether its presets are open.");
        if (clicked) { Ex.presetOpen ^= (1 << tab); SaveAllSettings(); if (tabNoticeTab == tab) tabNoticeTab = -1; if (tabNoticePreviewTab == tab) tabNoticePreviewUntil = 0; }   // opening or closing also ends the notice
        const uint64_t nowMs = GetTickCount64();
        const bool realNotice = tabNoticeTab == tab, previewNotice = !realNotice && tabNoticePreviewTab == tab && nowMs < tabNoticePreviewUntil;
        if (realNotice || previewNotice) {   // bright line under the button (visible while the presets are closed), with a clear OK
            ImGui::TextColored(ImVec4(1.0f, 0.86f, 0.25f, 1.0f), "%s sent you a file for this tab.", realNotice ? tabNoticeWho.c_str() : "Example Player");
            if (ImGui::SmallButton("OK##tabnotice")) { if (realNotice) tabNoticeTab = -1; else tabNoticePreviewUntil = 0; }
            Tip(realNotice ? "Dismisses this notice. The file is in the presets list below, marked 'Shared by'. It is not applied until you press Load. Opening or closing the presets button also dismisses it." : "Preview of the notice you get when someone sends you a file for this tab. OK (or opening / closing the presets button) ends it.");
        }
        if (!open) { ImGui::PopID(); ImGui::Spacing(); return; }
    }
    ImGui::Indent(14.0f);
    char prev[96]; if (sel[tab] >= 0) snprintf(prev, sizeof prev, "%s", msList[idx[sel[tab]]].name.c_str()); else snprintf(prev, sizeof prev, "Choose (%d saved)", static_cast<int>(idx.size()));
    ImGui::SetNextItemWidth(280);
    if (ImGui::BeginCombo("##tpsel", prev)) {
        for (int k = 0; k < static_cast<int>(idx.size()); ++k) {
            const auto& p = msList[idx[k]]; std::string label = p.name; if (!p.from.empty()) label += "   (Shared by " + p.from + (p.date.empty() ? "" : ", " + p.date) + ")";
            if (ImGui::Selectable((label + "##" + std::to_string(k)).c_str(), sel[tab] == k)) sel[tab] = k;
        }
        if (idx.empty()) ImGui::TextDisabled("Nothing saved for this tab yet.");
        ImGui::EndCombo();
    }
    Tip("Your saved presets for this tab. 'Shared by' shows who sent it to you.");
    ImGui::SameLine();
    if (ImGui::SmallButton("Load") && sel[tab] >= 0) MsApply(msList[idx[sel[tab]]]);
    Tip("Applies the chosen preset to this tab now. A copy of your current setup is kept first.");
    ImGui::SameLine();
    if (ImGui::SmallButton("Delete") && sel[tab] >= 0) { msList.erase(msList.begin() + idx[sel[tab]]); sel[tab] = -1; if (!MsSaveFile(MsPath(), msList)) { msDirty = true; msStatus = "Could not update the Master save file."; } else msStatus = "Deleted."; }
    Tip("Removes the chosen preset from the list. Your live settings are not changed.");
    ImGui::SameLine();
    if (ImGui::SmallButton("Export...") && sel[tab] >= 0) { const auto& p = msList[idx[sel[tab]]]; msPendingName = p.name; msPendingKind = kind; pickDefaultName = WidenUtf8(p.name + ".ini"); PickAsync(9, SettingsDir().wstring()); }
    Tip("Writes the chosen preset to a file you pick (a download/share folder) so you can send it to someone.");
    ImGui::SameLine();
    ImGui::BeginDisabled(tab >= 5);
    if (ImGui::SmallButton("Send...")) { if (sel[tab] >= 0) ShareAskToSend(msList[idx[sel[tab]]]); else Notify("CHOOSE A PRESET", "Pick a preset in the list first, then press Send.", 3.5); }
    ImGui::EndDisabled();
    Tip(tab >= 5 ? "Windows, Updates and Graphics presets are personal to your PC and cannot be sent to other players. Use Export... to give a friend a file." : "Sends the chosen preset to another Pro user in your match or lobby. They get a prompt and choose whether to accept.");
    ImGui::SameLine();
    if (ImGui::SmallButton("Import...")) PickAsync(8, SettingsDir().wstring());
    Tip("Adds presets from a preset file (yours or one a friend sent). Nothing is applied until you press Load.");
    ImGui::SetNextItemWidth(280);
    ImGui::InputTextWithHint("##tpname", "Name for a new preset", nameBuf[tab], sizeof nameBuf[tab]);
    ImGui::SameLine();
    if (ImGui::SmallButton("Save current")) {
        const std::string name = MsCleanName(nameBuf[tab]);
        if (name.empty()) msStatus = "Type a name first (letters, numbers, spaces, - or _; up to 32).";
        else {
            size_t at = 0; const bool exists = MsIndexOfK(name, kind, at);
            if (!exists && MsCountK(kind) >= kMsMaxPresets) msStatus = "You already have 100 presets for this tab. Delete one first.";
            else { MsPreset p = MsCaptureTab(name, tab); if (exists) msList[at] = p; else msList.push_back(p); msStatus = MsSaveFile(MsPath(), msList) ? std::string(exists ? "Replaced '" : "Saved '") + name + "' (" + std::to_string(p.kv.size()) + " settings)." : "Could not write the Master save file. Nothing was changed."; if (msStatus[0] == 'C') msDirty = true; nameBuf[tab][0] = 0; }
        }
    }
    Tip("Saves this tab's current settings under the name you typed (same name = replaced). Saved in the Master save file.");
    ImGui::SameLine();
    if (ImGui::SmallButton("Preview messages (10 s)")) { sharePreviewUntil = GetTickCount64() + 10000; sharePreviewNext = 0; sharePreviewIdx = 0; }
    Tip("Shows, for 10 seconds, the top-right messages sending and receiving setups can show: setup offered, not your friend, received, sending, and the 'cannot send' cases (no voice mod, original mod only, console player, no answer). They stack with other messages and never replace a real one.");
    if (ImGui::SmallButton("Preview tab notice (10 s)")) { tabNoticePreviewTab = tab; tabNoticePreviewUntil = GetTickCount64() + 10000; }
    Tip("Shows, for 10 seconds, the notice this tab gets when someone sends you a file for it: a bright line under the presets button with an OK button. It stays until OK is pressed, or you open or close the presets button. Only one notice at a time.");
    if (!msStatus.empty()) ImGui::TextDisabled("%s", msStatus.c_str());
    {   // where the presets live (one file for every tab): shown greyed, with go-to-folder and change-folder buttons
        const std::string where = Utf8(MsPath().wstring());
        ImGui::TextDisabled("Folder: %s", Utf8(MsPath().parent_path().wstring()).c_str());
        Tip(("All presets of every tab are kept in this file: " + where + "\nDefault: voice_master_save.ini next to your settings file.").c_str());
        if (ImGui::SmallButton("Go to folder")) { const auto d = MsPath().parent_path(); if (!d.empty()) { const std::wstring w = d.wstring(); ShellExecuteW(nullptr, L"open", w.c_str(), nullptr, nullptr, SW_SHOWNORMAL); } }
        Tip("Opens the folder that holds your preset file in Windows Explorer.");
        ImGui::SameLine();
        if (ImGui::SmallButton("Change folder...") && pickState.load() != 1) { pickDefaultName = L"voice_master_save.ini"; PickAsync(10, SettingsDir().wstring()); }
        Tip("Pick another place for the preset file (for example another drive or a cloud folder). The same file is used by every tab and by the Master save page. Pick a file that already holds presets to use those.");
        ImGui::SameLine();
        if (ImGui::SmallButton("Default folder")) { Ex.masterFile.clear(); SaveAllSettings(); msDirty = true; msStatus = "Using the default file again."; }
        Tip("Back to voice_master_save.ini next to your settings file.");
    }
    ImGui::Unindent(14.0f);
    ImGui::PopID();
    ImGui::Separator();
}
static void MsDrawList(bool all) {   // one section: its saved setups with Load / Export / Delete
    int removeAt = -1;
    for (int i = 0; i < static_cast<int>(msList.size()); ++i) {
        const auto& p = msList[i];
        if (p.kind != (all ? "all" : "voice")) continue;
        ImGui::PushID(i + (all ? 1000 : 0));
        ImGui::Text("%s", p.name.c_str()); ImGui::SameLine();
        ImGui::TextDisabled("%d settings%s%s", static_cast<int>(p.kv.size()), p.date.empty() ? "" : "  saved ", p.date.c_str());
        if (ImGui::SmallButton("Load")) MsApply(p);
        Tip(all ? "Applies this full setup now (every chapter: settings, hotkeys, devices, folders). A copy of your current setup is kept first: use 'Undo last load'." : "Applies this setup now (all tabs of the VOICE, TEXT, CAMERA chapter, including Camera and Latency & Diagnostics). Your devices, hotkeys and the TRAINING (frame data) chapter stay as they are. A copy of your current setup is kept first.");
        ImGui::SameLine();
        if (ImGui::SmallButton("Export...")) { msPendingName = p.name; msPendingAll = all; msPendingKind.clear(); pickDefaultName = WidenUtf8(p.name + ".ini"); PickAsync(9, SettingsDir().wstring()); }
        Tip("Writes just this setup to a file you can send to a friend.");
        ImGui::SameLine();
        if (!all) { if (ImGui::SmallButton("Send...")) ShareAskToSend(p); Tip("Sends this setup to another Pro user in your match or lobby. They get a prompt and choose whether to accept. Only voice chat setups can be shared, never ALL setups."); ImGui::SameLine(); }
        if (ImGui::SmallButton("Delete")) removeAt = i;
        Tip("Removes this setup from the list (your live settings are not changed).");
        ImGui::PopID();
        ImGui::Separator();
    }
    if (MsCount(all) == 0) ImGui::TextDisabled("Nothing saved here yet.");
    if (removeAt >= 0 && removeAt < static_cast<int>(msList.size())) {
        msList.erase(msList.begin() + removeAt);
        msStatus = MsSaveFile(MsPath(), msList) ? "Deleted." : "Could not update the Master save file.";
        if (msStatus != "Deleted.") msDirty = true;
    }
}
// Master save is its own page in the left menu (section 3), no longer a pop-up. MsPickTick runs every frame from MasterSaveTick so a file dialog finished while another page is open is never lost.
static void MasterSaveTick() { MsPickTick(); }
static void DrawResetSection();   // defined in ResetUI.h (included by DiagUI.h)
static void DrawDeleteDataSection();   // defined in DiagUI.h (the same block is shown on UPDATES & DIAGNOSTICS > Diagnostics)
static void DrawMasterSavePage() {
    const float zoom = 1.0f;
    MsPickTick();
    if (msDirty) MsReload();
    ImGui::TextWrapped("Save your settings under a name, switch between setups in one click, and share setups with friends. Up to %d setups of each kind.", static_cast<int>(kMsMaxPresets));
    ImGui::TextDisabled("SAVE EVERYTHING below keeps the settings of every chapter: training, voice / text chat / camera, matches, tournament, hit effects, graphics, FPS & engine, stage editor, windows, movesets and updates. SAVE VOICE, TEXT AND CAMERA keeps only that one chapter. Each page also has its own small 'Presets' button at the top.");
    ImGui::TextDisabled("File: %s", Utf8(MsPath().wstring()).c_str());
    Tip("Where your saved setups are kept. By default a file called voice_master_save.ini next to your settings (separate from the live settings file, so a bad save can never damage your live settings).");
    const bool picking = pickState.load() == 1;
    ImGui::BeginDisabled(picking);
    if (ImGui::SmallButton("Choose another file...")) { pickDefaultName = L"voice_master_save.ini"; PickAsync(10, SettingsDir().wstring()); }
    Tip("Pick a different file to keep your saved setups in (for example on another drive or a cloud folder). Pick a file that already holds saved setups to use those; a new name creates a new file.");
    ImGui::SameLine();
    if (ImGui::SmallButton("Use the default file")) { Ex.masterFile.clear(); SaveAllSettings(); msDirty = true; msStatus = "Using the default file again."; }
    ImGui::SameLine();
    if (ImGui::SmallButton("Import setups from a file...")) PickAsync(8, SettingsDir().wstring());
    Tip("Adds the setups from a file a friend sent you (a Master save file or an old voice_profile_*.ini). They are added to your list, never overwrite yours, and a shared file can never change your update address or your save file location.");
    ImGui::EndDisabled();
    if (!msStatus.empty()) ImGui::TextWrapped("%s", msStatus.c_str());
    DrawShareSection();
    ImGui::Separator();
    const float footer = ImGui::GetFrameHeightWithSpacing() * 1.6f + 6;
    const float avail = (std::max)(80.0f, ImGui::GetContentRegionAvail().y - footer);
    static char voiceName[40]{}, allName[40]{};
    ImGui::BeginChild("##msvoice", ImVec2(0, (std::max)(230.0f, avail * 0.5f - 3)), true);
    ImGui::TextUnformatted("SAVE VOICE, TEXT AND CAMERA");
    ImGui::SameLine(); ImGui::TextDisabled("(%d / %d)", static_cast<int>(MsCount(false)), static_cast<int>(kMsMaxPresets));
    Tip("Setups of the VOICE, TEXT, CAMERA chapter only: every setting on all its tabs (Voice, Effects & Text, Latency & Diagnostics, Extras, Camera, Network). Not the other chapters, and never hotkeys, microphone / speaker / camera device names, folders or update addresses, so they are safe to share and to load on another PC.");
    { static bool showV = false; ImGui::SameLine(); if (ImGui::SmallButton(showV ? "Hide the list##msvl" : "What is saved?##msvl")) showV = !showV;
      Tip("Shows what this kind of setup keeps and what it leaves out.");
      if (showV) { ImGui::TextUnformatted("Saved:"); ImGui::BulletText("Voice: volumes, microphone settings, mute options, notifications, sounds."); ImGui::BulletText("HUD elements: the switch, what is hidden for whom, your own presets, the names you typed and the hotkeys."); ImGui::BulletText("Overlay sides: where my tile, camera windows, controller panels and scoreboard go (Auto, left or right)."); ImGui::BulletText("Effects & Text: voice effects and the text chat (live box, logs, streamer mode)."); ImGui::BulletText("Latency & Diagnostics, Extras, Camera and Network tab settings."); ImGui::TextUnformatted("Not saved:"); ImGui::BulletText("The other chapters (use SAVE EVERYTHING for those)."); ImGui::BulletText("Hotkeys, device names, folders, update addresses."); ImGui::BulletText("Your chats, match history and log files: they are files of their own, not settings."); } }
    ImGui::SetNextItemWidth(220 * zoom);
    ImGui::InputTextWithHint("##msvname", "Name for this setup", voiceName, sizeof voiceName);
    ImGui::SameLine();
    if (ImGui::Button("Save voice, text and camera")) MsSaveCurrent(voiceName, false);
    Tip("Saves the settings of the VOICE, TEXT, CAMERA chapter under this name. A name that already exists is replaced.");
    ImGui::Separator();
    MsDrawList(false);
    ImGui::EndChild();
    ImGui::BeginChild("##msall", ImVec2(0, (std::max)(230.0f, avail * 0.5f - 3)), true);
    ImGui::TextUnformatted("SAVE EVERYTHING");
    ImGui::SameLine(); ImGui::TextDisabled("(%d / %d)", static_cast<int>(MsCount(true)), static_cast<int>(kMsMaxPresets));
    Tip("Setups of the WHOLE mod: the settings of every chapter, plus hotkeys, devices, folders and copies of your camera presets. A full backup of this PC's setup (never the update address). Loading one on another PC also loads those hotkeys, devices and folders.");
    { static bool showA = false; ImGui::SameLine(); if (ImGui::SmallButton(showA ? "Hide the list##msal" : "What is saved?##msal")) showA = !showA;
      Tip("Shows what this kind of setup keeps and what it leaves out.");
      if (showA) { ImGui::TextUnformatted("Saved:"); ImGui::BulletText("Every chapter's settings: TRAINING, VOICE / TEXT / CAMERA, MATCHES & HISTORY, TOURNAMENT TOOLS, HIT EFFECTS, GRAPHICS, FPS & ENGINE, STAGE EDITOR, WINDOWS, MOVESETS, UPDATES."); ImGui::BulletText("Hotkeys, device choices and folders."); ImGui::BulletText("Copies of your camera preset files."); ImGui::TextUnformatted("Not saved:"); ImGui::BulletText("The update address and the skipped version."); ImGui::BulletText("Your chats, match history, set logs, moveset files and log files: they are files of their own, not settings."); } }
    ImGui::SetNextItemWidth(220 * zoom);
    ImGui::InputTextWithHint("##msaname", "Name for this setup", allName, sizeof allName);
    ImGui::SameLine();
    if (ImGui::Button("Save everything")) MsSaveCurrent(allName, true);
    Tip("Saves everything under this name. A name that already exists is replaced.");
    ImGui::Separator();
    MsDrawList(true);
    ImGui::EndChild();
    static bool haveUndo = false; static uint64_t undoCheckAt = 0; { const uint64_t t = GetTickCount64(); if (t >= undoCheckAt) { std::error_code ec; haveUndo = std::filesystem::exists(MsUndoPath(), ec); undoCheckAt = t + 1000; } }   // not every frame
    ImGui::BeginDisabled(!haveUndo);
    if (ImGui::Button("Undo last load")) { std::vector<MsPreset> u; std::string why; if (MsLoadFile(MsUndoPath(), u, why) && !u.empty()) { MsApply(u[0], false); msStatus = "Went back to how things were before the last load."; } else msStatus = "No undo copy found."; }
    Tip("Puts your settings back to how they were just before you last pressed Load.");
    ImGui::EndDisabled();
    ImGui::Spacing(); DrawResetSection(); ImGui::Spacing(); DrawDeleteDataSection();
}

// ------------------------------------------------------------------ update notifier (optional, startup check)
static bool updatePromptPending = false, updatePromptOpen = false, updatePromptPreview = false;
// Optional "out of range" notes for the lobby distance limit (off by default; nothing is read while it is off).
static void LoungeRangeTick(uint64_t now) {
    static uint64_t at = 0, lastNote = 0; static std::unordered_map<uint64_t, bool> inRange;
    if (!Ex.loungeRangePopup || !Ex.loungeLimit) { if (!inRange.empty()) inRange.clear(); return; }
    if (now < at) return;
    at = now + 500;
    VoiceChat::LoungeView view; { std::lock_guard lock(VoiceChat::presentationMutex); view = VoiceChat::loungeView; }
    if (!VoiceChat::FreshLounge(view, now)) { inRange.clear(); return; }
    const double radius = std::clamp(Ex.loungeRadius, 200, 10000);
    for (const auto& m : view.members) {
        if (m.self) continue;
        const uint64_t id = m.peer.steamId ? m.peer.steamId : m.cosmosId; if (!id) continue;
        const bool in = m.distance <= radius || (Ex.loungeFriends && IsFriend(id));
        const auto it = inRange.find(id);
        if (it != inRange.end() && it->second != in && now - lastNote > 4000) {
            lastNote = now;
            const std::string name = HideName(m.peer.gameName.empty() ? m.peer.name : m.peer.gameName);
            Notify(in ? "IN RANGE" : "OUT OF RANGE", (name + (in ? " is now in range." : " is now out of range.")).c_str(), 3);
        }
        inRange[id] = in;
    }
    if (inRange.size() > 300) inRange.clear();
}
static void UpdateNotifierTick(uint64_t now) {
    LoungeRangeTick(now);
    static bool started = false, shown = false;
    {   // lobby "friends are always in range": hand the friend list to the voice code every few seconds (nothing happens while the option is off)
        static uint64_t friendSyncAt = 0;
        if (now >= friendSyncAt) {
            friendSyncAt = now + 5000;
            if (Ex.loungeFriends) { IsFriend(0); std::lock_guard lock(VoiceChat::loungeFriendMutex); VoiceChat::loungeFriendIds.clear(); for (const auto id : friendCache) VoiceChat::loungeFriendIds.insert(id); }
        }
    }
    if (!Ex.updateStartup && !Ex.updateBadge) return;   // both off: nothing is ever requested from the network
    if (!started && now > 20000) { started = true; StartUpdateCheck(); }   // one quiet check shortly after the game starts (never repeated while playing)
    if (started && !shown && updateState.load() == 3) {
        shown = true;
        if (!Ex.updateStartup) return;   // only the small star: no pop-up
        std::string latest, notes; { std::lock_guard lock(updateMutex); latest = updateLatest; notes = updateNotes; }
        if (!latest.empty() && latest == Ex.updateSkip) return;   // the user chose to skip this version
        std::string detail = latest + " is available. Open the menu to see what to do.";
        if (!notes.empty()) detail += "\n" + notes;
        Notify("UPDATE AVAILABLE", detail.c_str(), 14);
        updatePromptPending = true;   // the window with the buttons opens the next time the menu is open (the buttons need the mouse)
    }
}
static void OpenLink(const char* url) { ShellExecuteA(nullptr, "open", url, nullptr, nullptr, SW_SHOWNORMAL); }
static const char* const kVcRedistUrl = "https://aka.ms/vc14/vc_redist.x64.exe";
static const char* const kWebView2Url = "https://go.microsoft.com/fwlink/p/?LinkId=2124703";
// How to install / update, requirements and fixes. Shared by the update window and the UPDATES page.
static void DrawUpdateGuide(bool openAll) {
    const auto head = [&](const char* title) { if (openAll) ImGui::SetNextItemOpen(true, ImGuiCond_Appearing); return ImGui::CollapsingHeader(title); };
    if (head("HOW TO INSTALL (first time)")) {
        ImGui::TextWrapped("1. Install the Microsoft Visual C++ Redistributable x64 (button below).\n"
            "2. Close the game. Extract the archive contents into:\n   <TEKKEN 8 folder>\\Polaris\\Binaries\\Win64\\\n   (the folder that contains Polaris-Win64-Shipping.exe).\n"
            "   Steam example: C:\\Program Files (x86)\\Steam\\steamapps\\common\\TEKKEN 8\\Polaris\\Binaries\\Win64\\\n"
            "3. dinput8.dll and the plugins folder must sit next to Polaris-Win64-Shipping.exe. Keep the archive's folder structure.\n"
            "4. Start the game through Steam. The mod loads by itself; %s opens this menu (change it in VOICE, TEXT, CAMERA).", HotkeyName(globals::openMenuKey).c_str());
        if (ImGui::Button("Open: Visual C++ Redistributable##vc")) OpenLink(kVcRedistUrl);
        Tip("Opens Microsoft's download for the Visual C++ Redistributable x64 in your web browser.");
    }
    if (head("HOW TO UPDATE")) {
        ImGui::TextWrapped("1. Close Tekken 8 completely (the mod cannot be replaced while the game is running).\n"
            "2. Download the new version from the update page and unzip it.\n"
            "3. Copy the plugins folder and dinput8.dll into the Tekken 8 Win64 folder (next to the game's exe). Say yes to replace.\n"
            "4. Start the game. Your settings and saved setups stay where they are.");
    }
    if (head("REQUIREMENTS")) {
        ImGui::TextWrapped("- Windows 10 or 11 (64-bit) and Tekken 8 on Steam, started through Steam with Steam running.\n"
            "- Microsoft Visual C++ Redistributable x64 (required).\n"
            "- Microsoft Edge WebView2 Runtime, only for the browser windows. Already on most Windows 10 / 11 PCs.\n"
            "- Voice chat only: a microphone and speakers or headphones set up in Windows.\n"
            "- An internet connection (voice and text chat, browser windows, update check).\n"
            "- Windows \"N\" editions only: the Media Feature Pack, or the camera cannot start (camera chapter only).\n"
            "- Voice chat: the other player needs this mod or the original voice mod (a compatible version). Text chat and the Pro extras need this mod on both sides. Frame data, hit effects, overlays and everything else work on your own.");
        if (ImGui::Button("Open: WebView2 Runtime##wv2")) OpenLink(kWebView2Url);
        Tip("Opens Microsoft's WebView2 Runtime download. Only needed if the browser windows do not open.");
    }
    if (head("IF SOMETHING DOES NOT WORK")) {
        ImGui::TextWrapped("- Menu does not open: check that dinput8.dll and the plugins folder are next to Polaris-Win64-Shipping.exe and that the Visual C++ Redistributable is installed. Antivirus sometimes removes dinput8.dll or the plugin file: add an exclusion for the game folder and copy the files again.\n"
            "- Browser windows do not open: install the WebView2 Runtime and restart the game.\n"
            "- Camera does not start: on Windows N editions install the Media Feature Pack; close other programs that use the camera.\n"
            "- \"Waiting for opponent\" never changes: start through Steam, allow the game through your firewall, and make sure the other player has the mod.\n"
            "- Settings and browser logins are in %%LOCALAPPDATA%%\\T8-FrameOfDestruction.");
    }
}
// The update window: the new version, the release notes, how to install / update, and buttons. It never downloads or installs anything by itself.
static void DrawUpdatePrompt() {
    if (updatePromptPending && menu::isOpen) { updatePromptOpen = true; updatePromptPending = false; }
    if (updatePromptOpen) { ImGui::OpenPopup("Update available##upd"); updatePromptOpen = false; }
    if (updatePromptPreview && !ImGui::IsPopupOpen("Update available##upd")) updatePromptPreview = false;   // closed by Esc, a click outside or the overlay closing: the preview ends
    const ImGuiIO& io = ImGui::GetIO();
    ImGui::SetNextWindowSize(ImVec2((std::min)(ImGui::GetFontSize() * 44.0f, io.DisplaySize.x * 0.92f), (std::min)(ImGui::GetFontSize() * 38.0f, io.DisplaySize.y * 0.88f)), ImGuiCond_Appearing);   // sized from the text size (a big text size no longer squeezes it); drag the edge to resize
    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.45f), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    bool keepOpen = true;   // the cross in the title bar
    if (!ImGui::BeginPopupModal("Update available##upd", &keepOpen, ImGuiWindowFlags_NoCollapse)) return;
    std::string latest, notes; { std::lock_guard lock(updateMutex); latest = updateLatest; notes = updateNotes; }
    const bool preview = updatePromptPreview;
    if (preview) { latest = "v9.99 (preview)"; notes = "Sample release notes: this is how the update window looks."; }
    ImGui::TextWrapped("A new version is available: %s", latest.empty() ? "(unknown)" : latest.c_str());
    if (preview) ImGui::TextDisabled("This is only a preview. Nothing is checked or downloaded.");
    ImGui::BeginChild("##updscroll", ImVec2(0, -(ImGui::GetFrameHeightWithSpacing() + 10)), true);   // scrolls when the text is long
    if (!notes.empty()) { ImGui::TextDisabled("What's new"); ImGui::TextWrapped("%s", notes.c_str()); ImGui::Separator(); }
    DrawUpdateGuide(false);
    ImGui::EndChild();
    const std::string page = globals::updatePageUrl;
    const bool canOpen = page.rfind("https://", 0) == 0;
    ImGui::BeginDisabled(!canOpen);
    if (ImGui::Button("Open the update page")) OpenLink(page.c_str());
    ImGui::EndDisabled();
    Tip(canOpen ? "Opens the update page in your default web browser, so you can download the new version yourself." : "No update page is set (update_page_url in your settings file), so there is no page to open yet.");
    ImGui::SameLine();
    bool close = !keepOpen;
    if (ImGui::Button("Remind me later")) close = true;
    Tip("Closes this window. You will be told again next time the game starts.");
    ImGui::SameLine();
    if (ImGui::Button("Skip this version")) { if (!preview) { Ex.updateSkip = latest; SaveAllSettings(); } close = true; }
    Tip("Does not tell you about this version again (you will still hear about newer ones).");
    ImGui::SameLine();
    if (ImGui::Button("Close")) close = true;
    if (ImGui::IsKeyPressed(ImGuiKey_Escape, false)) close = true;   // Esc closes; the menu key (F1) closes every pop-up too
    if (close) { updatePromptPreview = false; ImGui::CloseCurrentPopup(); }
    ImGui::EndPopup();
}
// The UPDATES page: check now, the two start-up options, the previews, install / update help.
static void DrawUpdatesPage() {
    DrawTabPresets(6);
    const int state = updateState.load();
    std::string latest, when; { std::lock_guard lock(updateMutex); latest = updateLatest; when = updateWhen; }
    ImGui::Text("You have: %s", globals::appVersion.c_str());
    ImGui::TextDisabled("build %s  (for reference only: updates follow the version above)", kBuildTag);
    switch (state) {
    case 1: ImGui::TextDisabled("Checking..."); break;
    case 2: ImGui::TextColored(ImVec4(0.45f, 0.9f, 0.55f, 1), "You are up to date.%s%s", when.empty() ? "" : "  (checked at ", when.empty() ? "" : (when + ")").c_str()); break;
    case 3: ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.3f, 1), "A newer version is available: %s%s%s", latest.c_str(), when.empty() ? "" : "  (checked at ", when.empty() ? "" : (when + ")").c_str()); break;
    case 4: ImGui::TextColored(ImVec4(1, 0.6f, 0.3f, 1), "Could not check. Check your internet connection and try again later."); break;
    case 5: ImGui::TextColored(ImVec4(1, 0.6f, 0.3f, 1), "No update address is set (update_check_url in user_settings.ini)."); break;
    default: ImGui::TextDisabled("Not checked yet in this session."); break;
    }
    if (ImGui::Button("Check for updates now")) StartUpdateCheck();
    Tip("Asks the update address once whether a newer version exists. Nothing is downloaded or installed.");
    const std::string page = globals::updatePageUrl; const bool canOpen = page.rfind("https://", 0) == 0;
    ImGui::SameLine(); ImGui::BeginDisabled(!canOpen);
    if (ImGui::Button(state == 3 ? "Download the new version" : "Open the download page")) OpenLink(page.c_str());
    ImGui::EndDisabled();
    Tip(canOpen ? "Opens the download page in your web browser. You download and install it yourself (see HOW TO UPDATE below)." : "No download page is set (update_page_url in user_settings.ini).");
    if (state == 3) { ImGui::SameLine(); if (ImGui::Button("Show the update window")) { updatePromptPreview = false; updatePromptOpen = true; } Tip("Opens the window with the release notes and the install steps."); }
    ImGui::Separator();
    ImGui::TextUnformatted("ONLY WHEN THE GAME STARTS"); ImGui::SameLine(); ImGui::TextDisabled("(nothing is checked while you play)");
    XCheckT(229, "Tell me about updates when the game starts", Ex.updateStartup,
        "Default OFF. About 20 seconds after Tekken starts, the mod asks the update address once. If a newer version exists you get one pop-up with the version and the release notes.\n"
        "It only uses the network for that one request. It never downloads or installs anything by itself.");
    ImGui::SameLine(); if (ImGui::SmallButton("Reset##updstart")) { Ex.updateStartup = false; SaveAllSettings(); } Tip("Back to the default (off).");
    XCheckT(230, "Show a small star on the UPDATES & DIAGNOSTICS button", Ex.updateBadge,
        "Default ON. The same single quiet check at game start; if a newer version exists a small star appears on the UPDATES & DIAGNOSTICS button. No pop-up, no sound, nothing in the way.\n"
        "Untick it (and the box above) and the mod never contacts the update address by itself.");
    ImGui::SameLine(); if (ImGui::SmallButton("Reset##updbadge")) { Ex.updateBadge = true; SaveAllSettings(); } Tip("Back to the default (on).");
    if (ImGui::Button("Preview the star (10 s)##updbp")) updateBadgeUntil = GetTickCount64() + 10000;
    Tip("Shows the star on the UPDATES & DIAGNOSTICS button (left menu) for 10 seconds, so you can see what it looks like. Nothing is checked.");
    ImGui::SameLine();
    if (ImGui::Button("Preview the update window##upd")) { updatePromptPreview = true; updatePromptOpen = true; }
    Tip("Shows the update window with sample text, so you can see what players will see. Nothing is checked or downloaded.");
    if (!Ex.updateSkip.empty()) {
        ImGui::TextDisabled("You chose to skip: %s", Ex.updateSkip.c_str()); ImGui::SameLine();
        if (ImGui::SmallButton("Forget##updskip")) { Ex.updateSkip.clear(); SaveAllSettings(); }
        Tip("You will be told about that version again.");
    }
    ImGui::Separator();
    DrawUpdateGuide(true);
    ImGui::Spacing();
    if (ImGui::Button("Reset this tab to defaults##updtab")) { Ex.updateStartup = false; Ex.updateBadge = true; Ex.updateSkip.clear(); updateBadgeUntil = 0; SaveAllSettings(); }
    Tip("Start-up pop-up off, star on, skipped version forgotten.");
}

// ------------------------------------------------------------------ lobby: who is speaking, and the loading-screen note
static uint64_t speakPreviewUntil = 0;
static void DrawSpeakingTiles(const ImGuiIO& io, ImFont* font) {
    const auto now = GetTickCount64();
    const bool preview = now < speakPreviewUntil;
    if ((!Ex.speakTiles && !preview) || io.DisplaySize.x <= 0 || io.DisplaySize.y <= 0) return;
    struct Item { VoiceChat::PeerView peer; bool self = false; };
    std::vector<Item> items;
    if (preview) {
        for (int i = 0; i < 3; ++i) {   // each sample cycles through the text-chat states: on, off (mic muted), no Pro build
            Item it; it.peer.connected = true; it.peer.flagsAt = now;
            const int state = static_cast<int>((now / 2500 + i) % 3);
            it.peer.flags = state == 0 ? 8 : state == 1 ? 4 : -1;
            items.push_back(it);
        }
    } else {
        std::lock_guard lock(VoiceChat::presentationMutex);
        if (!VoiceChat::FreshLounge(VoiceChat::loungeView, now)) return;   // lobby / custom room only; a 1v1 match has its own tile
        const auto& fight = VoiceChat::matchVoicePair;
        const bool fighting = fight.present && now >= fight.presentAt && now - fight.presentAt <= 500;   // in a fight: you and the opponent already have their own tiles
        for (const auto& m : VoiceChat::loungeView.members) {
            if (!m.peer.steamId) continue;
            if (fighting && (m.self || m.peer.steamId == fight.remote)) continue;
            if (m.self) {
                if (Ex.speakSelf && !VoiceChat::microphoneMuted.load() && now - VoiceChat::localSpokeAt.load() < 250) items.push_back({m.peer, true});
                continue;
            }
            const auto pref = VoiceChat::peerPreferences.Get(m.peer.steamId);
            if (!m.peer.connected || pref.is_mute || pref.volume == 0 || !m.peer.spokeAt || now < m.peer.spokeAt || now - m.peer.spokeAt > 300) continue;
            items.push_back({m.peer, false});
            if (items.size() >= 12) break;
        }
        std::stable_sort(items.begin(), items.end(), [](const Item& a, const Item& b) { return a.peer.steamId < b.peer.steamId; });
    }
    if (items.empty()) return;
    if (!font) font = ImGui::GetFont();
    const float scale = std::clamp(io.DisplaySize.y / 1080.0f, .75f, 1.5f);
    const float gap = 8 * scale, n = static_cast<float>(items.size());
    float size = 48 * scale * std::clamp(Ex.speakSize, 50, 250) / 100.0f;
    size = (std::min)(size, (io.DisplaySize.x * 0.9f - gap * (n - 1)) / n);
    const float total = size * n + gap * (n - 1);
    float x = std::clamp(io.DisplaySize.x * Ex.speakX / 100.0f - total * 0.5f, 0.0f, (std::max)(0.0f, io.DisplaySize.x - total));
    const float y = std::clamp(io.DisplaySize.y * Ex.speakY / 100.0f, 0.0f, io.DisplaySize.y - size);
    auto* draw = ImGui::GetForegroundDrawList();
    for (const auto& it : items) {
        const auto badges = BadgesFor(it.self, it.peer, now);
        DrawVoiceTile(draw, ImVec2(std::round(x), std::round(y)), size, font, it.peer, true, badges.flagsKnown && badges.micMuted, false, !(badges.flagsKnown && badges.micMuted), false, badges);
        x += size + gap;
    }
    if (preview) PreviewDrag(ImVec2(io.DisplaySize.x * Ex.speakX / 100.0f - total * 0.5f, y), ImVec2(io.DisplaySize.x * Ex.speakX / 100.0f + total * 0.5f, y + size), Ex.speakX, Ex.speakY, 0);
}
static void DrawSpeakingTilesSettings() {
    ImGui::Separator();
    ImGui::TextUnformatted("LOBBY SPEAKING TILES");
    XCheck("Show who is speaking in a lobby", Ex.speakTiles,
        "In a lobby or custom room, shows the Steam picture of every player while they speak and removes it when they stop.\n"
        "Several speakers are placed side by side around the middle. Players you muted are not shown. On by default.\n"
        "During a fight, you and your opponent keep the usual tiles with the green glow; this bottom row then shows only the OTHER lobby members who speak.");
    ImGui::BeginDisabled(!Ex.speakTiles);
    XCheck("Also show me when I speak", Ex.speakSelf, "Adds your own picture while your microphone is sending (in the lobby). On by default.");
    ImGui::EndDisabled();
    XSlider("Speaking tiles left / right", Ex.speakX, 0, 100, "%d%%", "Horizontal centre of the speaking tiles (50%% = middle of the screen).");
    XSlider("Speaking tiles up / down", Ex.speakY, 0, 95, "%d%%", "Vertical position of the speaking tiles (top = 0%%). Default 88%% = bottom middle.");
    XSlider("Speaking tiles size", Ex.speakSize, 50, 250, "%d%%", "Size of each tile. 100%% is the default.");
    if (ImGui::Button("Preview speaking tiles")) speakPreviewUntil = GetTickCount64() + 10000;
    Tip("Shows three sample speakers for 10 seconds (the middle one has a muted microphone). You can drag them with the left mouse button.");
    ImGui::SameLine();
    if (ImGui::Button("Reset##speak")) { const ExtrasCfg d; Ex.speakTiles = d.speakTiles; Ex.speakSelf = d.speakSelf; Ex.speakX = d.speakX; Ex.speakY = d.speakY; Ex.speakSize = d.speakSize; SaveAllSettings(); }
    Tip("Speaking tiles on (others and me), bottom middle, normal size.");
}
// After a match is accepted from a lobby: one short note if other players in that lobby have the voice mod.
static void LobbyPopupTick(uint64_t now) {
    static uint64_t lastLoungeAt = 0, handledSince = 0; static std::set<uint64_t> others;
    VoiceChat::MatchVoicePair pair;
    {
        std::lock_guard lock(VoiceChat::presentationMutex);
        pair = VoiceChat::matchVoicePair;
        if (VoiceChat::FreshLounge(VoiceChat::loungeView, now)) {
            lastLoungeAt = now; others.clear();
            for (const auto& m : VoiceChat::loungeView.members) if (!m.self && m.peer.steamId && m.peer.connected) others.insert(m.peer.steamId);
        }
    }
    if (!Ex.lobbyPopup || !pair.present || !pair.since || pair.since == handledSince) return;
    if (!lastLoungeAt || now - lastLoungeAt > 20000) { handledSince = pair.since; return; }   // not a lobby match
    if (now - pair.since < 1500) return;   // let the loading-screen voice check settle first
    handledSince = pair.since;
    size_t count = 0; for (const auto id : others) if (id != pair.remote) ++count;
    if (count) Notify("VOICE CHECK", "Other players in the lobby have the voice mod", 5);
}

// The people list (friends, notes, block list): ONE list, drawn in two places (Extras tab and Camera tab). Same data, same buttons, same log.
static void DrawPeopleList(bool fromCamera) {
    ImGui::PushID(fromCamera ? "peopleCam" : "peopleExtras");
    if (fromCamera) {
        XCheck("Keep a list of players I meet (needed to block them)", Ex.history,
            "The same switch as 'Match history' in the Extras tab. Every opponent (with or without a voice, text or camera mod) is added to the list after the match starts, so you can block them later.\n"
            "ON by default. Blocks you already set keep working even when this is off. Stored only on your computer.");
        XCheck("Alert me when a friend is in my lobby or match", Ex.friends, "The same switch as in the Extras tab.\nON: you get a pop-up when a friend (a player you ticked 'Friend' in the player list) is in your lobby, and another on the loading screen when your opponent is a friend.\nIf 'Show a played before pop-up' is also on, the friend is simply added to that pop-up instead of showing a second one; a player who is not a friend shows the same details without the friend line.\nOFF (default): no friend alerts. You can still tick 'Friend' on players in the list (saved, never trimmed, 'Friends only' filter). Stored only on your computer.");
    }
    {
            static std::vector<HistRow> rows, view; static uint64_t refreshAt = 0; static char addId[32]{}, search[64]{}; static std::string lastSearch; static int viewMode = 0, lastViewMode = 0;
            static uint64_t deleteOne = 0; static bool askDeleteAll = false, askUnblockAll = false;
            const auto now = GetTickCount64();
            // ---- finished file / folder choosers
            if (const int st = pickState.load(); (st == 2 || st == 3) && pickKind != 4 && pickKind != 5 && pickKind != 6 && pickKind != 7 && pickKind != 8 && pickKind != 9 && pickKind != 10 && pickKind != 11 && pickKind != 12 && pickKind != 13 && pickKind != 14 && pickKind != 15 && pickKind != 16 && pickKind != 17 && pickKind != 18 && pickKind != 19 && pickKind != 20 && pickKind != 21 && pickKind != 22 && pickKind != 23 && (pickKind < 24 || pickKind > 27) && (pickKind < 40 || pickKind > 43)) {
                std::wstring chosen; { std::lock_guard lock(pickMutex); chosen = pickResult; }
                if (st == 2 && !chosen.empty()) {
                    if (pickKind == 1) { histStatus = HistExportCsv(chosen) ? "Exported to " + Utf8(chosen) : "Export FAILED (cannot write there)."; PeopleLog("EXPORT  " + histStatus); }
                    else if (pickKind == 2) {
                        int updated = 0; const int added = HistImportCsv(chosen, updated);
                        if (added < 0) histStatus = "Import FAILED (cannot read that file).";
                        else { const int removed = HistTrim(); histStatus = "Imported " + std::to_string(added) + " new, " + std::to_string(updated) + " merged" + (removed ? ", " + std::to_string(removed) + " oldest removed (over the limit)." : "."); }
                    } else if (pickKind == 3) {
                        const std::wstring oldPath = HistPath();
                        Ex.histDir = Utf8(chosen); SaveAllSettings();
                        const std::wstring newPath = HistPath();
                        std::error_code ec;
                        if (!std::filesystem::exists(std::filesystem::path(newPath), ec) && std::filesystem::exists(std::filesystem::path(oldPath), ec))
                            std::filesystem::copy_file(std::filesystem::path(oldPath), std::filesystem::path(newPath), ec);   // keep the existing history
                        histLoaded = false; histStatus = "History file is now in: " + Utf8(chosen);
                    }
                    refreshAt = 0; friendDirty = true;
                }
                pickState = 0;
            }
            const bool picking = pickState.load() == 1;
            ImGui::Separator();
            ImGui::TextDisabled("History file: %s", Utf8(HistPath()).c_str());
            Tip("Where the match history is saved. By default this is next to your overlay settings (user_settings.ini).\n"
                "Use 'Choose folder' to keep it somewhere else (for example a synced folder). It is saved automatically after every match.");
            ImGui::BeginDisabled(picking);
            if (ImGui::Button("Choose folder...")) PickAsync(3, HistDir());
            Tip("Pick another folder for the history file. If that folder has no history yet, your current one is copied there.");
            ImGui::SameLine();
            ImGui::BeginDisabled(Ex.histDir.empty());
            if (ImGui::Button("Use default folder")) { Ex.histDir.clear(); SaveAllSettings(); histLoaded = false; refreshAt = 0; friendDirty = true; histStatus = "History file is back in the default folder."; }
            Tip("Go back to the default location, next to the overlay settings.");
            ImGui::EndDisabled();
            ImGui::SameLine();
            if (ImGui::Button("Open folder")) { const auto d = HistDir(); if (!d.empty()) ShellExecuteW(nullptr, L"open", d.c_str(), nullptr, nullptr, SW_SHOWNORMAL); }
            Tip("Opens the history folder in Windows Explorer.");
            if (ImGui::Button("Export...")) PickAsync(1, HistDir());
            Tip("Saves your whole history as a .csv file you can open in a spreadsheet, back up or move to another computer.");
            ImGui::SameLine();
            if (ImGui::Button("Import...")) PickAsync(2, HistDir());
            Tip("Reads a .csv exported by this mod and MERGES it into your history: new players are added, for players you already have\n"
                "the larger 'played' count and the newer date are kept. Nothing is deleted.");
            ImGui::EndDisabled();
            ImGui::SameLine();
            if (ImGui::Button("Delete all...")) askDeleteAll = true;
            Tip("Deletes your whole match history, including friends and blocks (asks first).");
            ImGui::SameLine();
            ImGui::BeginDisabled(PeopleBlockedCount() == 0);
            if (ImGui::Button("Unblock all...")) askUnblockAll = true;
            Tip("Removes EVERY voice, text and camera block at once (asks first). Friends, notes and the history itself stay.");
            ImGui::EndDisabled();
            if (!histStatus.empty()) ImGui::TextDisabled("%s", histStatus.c_str());
            // ---- size limit
            {
                ImGui::BeginDisabled(Ex.histNoLimit);
                int tens = std::clamp(Ex.histMax, 10, 10000) / 10;
                ImGui::SetNextItemWidth(220);
                if (ImGui::SliderInt("Maximum history size", &tens, 1, 1000, "%d0 players")) { Ex.histMax = tens * 10; }
                if (ImGui::IsItemDeactivatedAfterEdit()) { ExtrasApplyRuntime(); SaveAllSettings(); trimAsk[0].snooze = false; HistTrim(); }
                ImGui::EndDisabled();
                Tip("How many players are kept (10 to 10000, in steps of 10). Default 500. Newest on top; when the list is full the OLDEST players are\n"
                    "removed (friends are never removed automatically). Trimming happens when a new player is added or after an import.");
                ImGui::SameLine();
                { const bool was = Ex.histNoLimit; XCheck("No limit", Ex.histNoLimit, "Never remove old players. The list keeps growing (very large lists make the overlay slightly slower to scroll). If you switch it off again and the list is longer than the limit, you are asked before anything is removed (a backup copy is saved first)."); if (was != Ex.histNoLimit) { trimAsk[0].snooze = false; HistTrim(); } }
                ImGui::SameLine();
                if (ImGui::SmallButton("Reset##histmax")) { Ex.histMax = 500; Ex.histNoLimit = false; ExtrasApplyRuntime(); SaveAllSettings(); trimAsk[0].snooze = false; HistTrim(); }
                Tip("Back to 500 players, limit on.");
                ImGui::SameLine(); TblHCombo();
            }
            ImGui::TextDisabled("%d player(s) saved, %d blocked. Console players have a gamepad icon (no picture is available for them).", static_cast<int>(rows.size()), PeopleBlockedCount());
            ImGui::TextDisabled("Block voice = they are muted for you.  Block text = their chat messages are dropped.  Block camera = their camera is never requested, shown or sent.");
            Tip("Blocks work the same for every opponent, with or without a voice / camera mod, and apply the moment you tick them (also in a match that is running).\n"
                "Console players have no Steam voice, text or camera, so for them a block is only a record in the list.\n"
                "They are never told that you blocked them (a muted player can see 'muted you', as with the normal mute).");
            ImGui::SetNextItemWidth(220);
            ImGui::InputTextWithHint("##addfriend", "Steam ID number (friend or block)", addId, sizeof(addId), ImGuiInputTextFlags_CharsDecimal);
            ImGui::SameLine();
            if (ImGui::Button("Add friend")) {
                try { HistRow r; const uint64_t id = std::stoull(addId); if (id >> 32 == 0x01100001ull) { HistRead(id, r); r.id = id; r.isFriend = true; HistWrite(r); friendDirty = true; refreshAt = 0; addId[0] = 0; } } catch (...) {}
            }
            Tip("Paste a 17-digit Steam ID (starts with 7656119...).");
            ImGui::SameLine();
            if (ImGui::Button("Block this ID")) {
                try { HistRow r; const uint64_t id = std::stoull(addId); if (id >> 32 == 0x01100001ull) { HistRead(id, r); r.id = id; r.blockVoice = r.blockText = r.blockCam = true; HistWrite(r); PeopleLog("BLOCKED  " + PeopleWho(r) + ": voice, text, camera (added by ID)"); friendDirty = true; refreshAt = 0; addId[0] = 0; } } catch (...) {}
            }
            Tip("Adds this Steam ID to the list with voice, text and camera all blocked. You can untick any of them in the list afterwards.");
            ImGui::SetNextItemWidth(220);
            ImGui::InputTextWithHint("##peoplesearch", "Search name, ID or note", search, sizeof(search));
            ImGui::SameLine();
            ImGui::SetNextItemWidth(150);
            { static const char* modes[] = {"Show everyone", "Friends only", "Blocked only", "In my match log", "In my finished sets", "My saved tournament players"}; ImGui::Combo("##peoplemode", &viewMode, modes, 6); }
            Tip("Filter the list. Nothing is removed, this only changes what you see. The last three show only players who also appear in your Match log, your finished sets, or your saved tournament players (MATCHES & HISTORY and TOURNAMENT TOOLS chapters).\nThe search box looks at name, note, Tekken ID, Steam ID and platform account.");
            if (now >= refreshAt || lastSearch != search || lastViewMode != viewMode) {
                if (now >= refreshAt) { rows = HistList(); refreshAt = now + 2000; }
                lastSearch = search; lastViewMode = viewMode; view.clear();
                std::string needle = search; for (auto& c : needle) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
                for (const auto& r : rows) {
                    if (viewMode == 1 && !r.isFriend) continue;
                    if (viewMode == 2 && !r.AnyBlock()) continue;
                    if (viewMode >= 3 && !(PeopleSeenIn(r) & (1 << (viewMode - 3)))) continue;
                    if (!needle.empty()) {
                        std::string hay = r.name + " " + r.note + " " + r.tekken + " " + std::to_string(r.id) + " " + r.platId;
                        for (auto& c : hay) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
                        if (hay.find(needle) == std::string::npos) continue;
                    }
                    view.push_back(r);
                }
            }
            const auto blockBox = [&](HistRow& r, int bit, const char* id) {
                bool v = bit == 1 ? r.blockVoice : bit == 2 ? r.blockText : r.blockCam;
                if (ImGui::Checkbox(id, &v)) {
                    (bit == 1 ? r.blockVoice : bit == 2 ? r.blockText : r.blockCam) = v;
                    HistWrite(r); friendDirty = true; refreshAt = 0;
                    PeopleLog(std::string(v ? "BLOCKED  " : "UNBLOCKED  ") + PeopleWho(r) + ": " + (bit == 1 ? "voice" : bit == 2 ? "text" : "camera"));
                }
                if (ImGui::IsItemHovered()) TipShow(bit == 1 ? "Block voice: this player is muted for you." : bit == 2 ? "Block text: their chat messages are dropped." : "Block camera: their camera is never requested, shown or sent, and mine is never sent to them.");
            };
            if (ImGui::BeginTable("##history", 12, ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollX | ImGuiTableFlags_ScrollY | ImGuiTableFlags_Resizable | ImGuiTableFlags_SizingFixedFit, ImVec2(0, TblHpx(270.0f)))) {
                // Fixed column widths: when the overlay is narrower than the table, a scroll bar appears at the bottom (left / right).
                ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, 40.0f); ImGui::TableSetupColumn("Player", ImGuiTableColumnFlags_WidthFixed, 190.0f);
                ImGui::TableSetupColumn("Tekken ID", ImGuiTableColumnFlags_WidthFixed, 125.0f); ImGui::TableSetupColumn("Steam ID", ImGuiTableColumnFlags_WidthFixed, 70.0f); ImGui::TableSetupColumn("Played", ImGuiTableColumnFlags_WidthFixed, 60.0f); ImGui::TableSetupColumn("Last", ImGuiTableColumnFlags_WidthFixed, 95.0f);
                ImGui::TableSetupColumn("Friend", ImGuiTableColumnFlags_WidthFixed, 55.0f); ImGui::TableSetupColumn("Block voice", ImGuiTableColumnFlags_WidthFixed, 85.0f); ImGui::TableSetupColumn("Block text", ImGuiTableColumnFlags_WidthFixed, 80.0f); ImGui::TableSetupColumn("Block camera", ImGuiTableColumnFlags_WidthFixed, 95.0f); ImGui::TableSetupColumn("Note", ImGuiTableColumnFlags_WidthFixed, 240.0f);
                ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, 28.0f);
                ImGui::TableSetupScrollFreeze(2, 1);
                ImGui::TableHeadersRow();
                ImGuiListClipper clipper; clipper.Begin(static_cast<int>(view.size()), 40.0f);
                while (clipper.Step()) for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i) {
                    auto& r = view[i];
                    ImGui::TableNextRow(ImGuiTableRowFlags_None, 36.0f); ImGui::PushID(static_cast<int>(r.id & 0x7FFFFFFF));
                    ImGui::TableSetColumnIndex(0);
                    if (r.console) {   // console player: no Steam picture or profile page exists, so a gamepad icon (not clickable)
                        DrawConsoleIcon(ImGui::GetWindowDrawList(), ImGui::GetCursorScreenPos(), 32.0f);
                        ImGui::Dummy(ImVec2(32, 32));
                        if (ImGui::IsItemHovered()) {
                            TipShow("CONSOLE PLAYER (platform code %d)\n"
                                "Console players have no Steam profile, so there is no picture and nothing to click.\n"
                                "Saved for them: their Tekken ID (xxxx-xxxx-xxxx, as in game), the name shown in the lobby (if you met in a lobby),\n"
                                "their platform account string, how many times you met, the last date, your note and the friend mark.\n"
                                "If they are marked as friend you get a pop-up when they are in your lobby.\n"
                                "They cannot have the voice mod, so no voice or chat status is shown for them.\n"
                                "Right-click to copy their ID or name.", r.platform);
                        }
                        if (ImGui::BeginPopupContextItem("ConsoleCopy")) {
                            if (!r.tekken.empty() && ImGui::MenuItem("Copy Tekken ID")) ImGui::SetClipboardText(TekkenFmt(r.tekken).c_str());
                            if (ImGui::MenuItem("Copy record number")) ImGui::SetClipboardText(std::to_string(r.id).c_str());
                            if (ImGui::MenuItem("Copy name")) ImGui::SetClipboardText(r.name.c_str());
                            if (!r.platId.empty() && ImGui::MenuItem("Copy platform account name")) ImGui::SetClipboardText(r.platId.c_str());
                            ImGui::EndPopup();
                        }
                    } else {
                        VoiceChat::WantHistAvatar(r.id);
                        DrawAvatar(ImGui::GetWindowDrawList(), ImGui::GetCursorScreenPos(), 32.0f, Ex.streamer ? std::shared_ptr<const VoiceChat::Avatar>{} : VoiceChat::HistAvatar(r.id));
                        if (ImGui::InvisibleButton("##pic", ImVec2(32, 32))) VoiceChat::openProfileRequest = r.id;
                        if (ImGui::IsItemHovered()) { ImGui::SetMouseCursor(ImGuiMouseCursor_Hand); TipShow("Open Steam profile"); }
                        if (ImGui::BeginPopupContextItem("Profile")) {
                            if (ImGui::MenuItem("Open Steam profile")) VoiceChat::openProfileRequest = r.id;
                            if (ImGui::MenuItem("Copy profile link")) ImGui::SetClipboardText(("https://steamcommunity.com/profiles/" + std::to_string(r.id)).c_str());
                            if (!r.tekken.empty() && ImGui::MenuItem("Copy Tekken ID")) ImGui::SetClipboardText(TekkenFmt(r.tekken).c_str());
                            ImGui::EndPopup();
                        }
                    }
                    ImGui::TableSetColumnIndex(1);
                    std::string shown = r.name; if (shown.empty() && !r.console) shown = VoiceChat::HistName(r.id); if (shown.empty()) shown = r.platId; if (shown.empty()) shown = TekkenFmt(r.tekken); if (shown.empty()) shown = r.console ? std::string("Console player") : std::to_string(r.id);
                    ImGui::TextUnformatted(HideName(shown).c_str());
                    if (ImGui::BeginPopupContextItem("PlayerBlock")) {
                        if (ImGui::MenuItem("Block voice, text and camera")) { r.blockVoice = r.blockText = r.blockCam = true; HistWrite(r); friendDirty = true; refreshAt = 0; PeopleLog("BLOCKED  " + PeopleWho(r) + ": voice, text, camera"); }
                        if (ImGui::MenuItem("Unblock everything", nullptr, false, r.AnyBlock())) { r.blockVoice = r.blockText = r.blockCam = false; HistWrite(r); friendDirty = true; refreshAt = 0; PeopleLog("UNBLOCKED  " + PeopleWho(r) + ": voice, text, camera"); }
                        ImGui::Separator(); PeopleExtraMenu(r);
                        ImGui::EndPopup();
                    }
                    if (ImGui::IsItemHovered() && !Ex.streamer) {
                        if (r.console) TipShow("Console player\nTekken ID %s\nPlatform account: %s", r.tekken.empty() ? "not seen yet" : TekkenFmt(r.tekken).c_str(), r.platId.empty() ? "unknown" : r.platId.c_str());
                        else TipShow("Steam ID %llu", static_cast<unsigned long long>(r.id));
                    }
                    ImGui::TableSetColumnIndex(2);
                    if (r.tekken.empty()) ImGui::TextDisabled("-");
                    else {
                        ImGui::TextUnformatted(HideName(TekkenFmt(r.tekken)).c_str());
                        if (ImGui::IsItemHovered()) TipShow("Tekken ID (the one shown under the name in game).\nClick to copy.");
                        if (ImGui::IsItemClicked()) ImGui::SetClipboardText(TekkenFmt(r.tekken).c_str());
                    }
                    ImGui::TableSetColumnIndex(3);
                    if (r.console) ImGui::TextDisabled("-");
                    else {
                        const std::string sid = std::to_string(r.id);
                        ImGui::TextUnformatted(HideIds(sid).c_str());   // narrow on purpose: drag the column border to widen it
                        if (ImGui::IsItemHovered() && !Ex.streamer) TipShow("Steam ID (the long number of this Steam account)\n%s\nClick to copy. Drag the column border in the header to make this column wider.", sid.c_str());
                        if (ImGui::IsItemClicked()) ImGui::SetClipboardText(sid.c_str());
                    }
                    ImGui::TableSetColumnIndex(4); ImGui::Text("%d", r.count);
                    if (ImGui::IsItemHovered()) TipShow(r.console && r.tekken.empty() ? "Times met in a lobby" : "Times played");
                    ImGui::TableSetColumnIndex(5); ImGui::TextUnformatted(DateText(r.last).c_str());
                    ImGui::TableSetColumnIndex(6);
                    bool fr = r.isFriend;
                    if (ImGui::Checkbox("##fr", &fr)) { r.isFriend = fr; HistWrite(r); friendDirty = true; PeopleLog(std::string(fr ? "FRIEND  " : "UNFRIEND  ") + PeopleWho(r)); }
                    ImGui::TableSetColumnIndex(7); blockBox(r, 1, "##bv");
                    ImGui::TableSetColumnIndex(8); blockBox(r, 2, "##bt");
                    ImGui::TableSetColumnIndex(9); blockBox(r, 4, "##bc");
                    ImGui::TableSetColumnIndex(10);
                    char note[121]; snprintf(note, sizeof(note), "%s", r.note.c_str());
                    ImGui::SetNextItemWidth(-1);
                    if (ImGui::InputText("##note", note, sizeof(note))) r.note = note;
                    if (ImGui::IsItemDeactivatedAfterEdit()) HistWrite(r);
                    ImGui::TableSetColumnIndex(11);
                    if (ImGui::SmallButton("x")) deleteOne = r.id;
                    Tip("Remove this player from the history.");
                    ImGui::PopID();
                }
                ImGui::EndTable();
            }
            // ---- "are you sure" pop-ups
            if (deleteOne) { ImGui::OpenPopup("Delete player?"); }
            if (ImGui::BeginPopupModal("Delete player?", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
                HistRow r; HistRead(deleteOne, r);
                ImGui::Text("Remove %s from your match history?%s", HideName(r.name.empty() ? std::to_string(deleteOne) : r.name).c_str(), r.AnyBlock() ? "\nThis also removes their block." : "");
                if (ImGui::Button("Yes, remove")) { PeopleLog("REMOVED  " + PeopleWho(r) + " from the list" + (r.AnyBlock() ? " (their block is gone too)" : "")); HistDelete(deleteOne); deleteOne = 0; friendDirty = true; refreshAt = 0; ImGui::CloseCurrentPopup(); }
                ImGui::SameLine();
                if (ImGui::Button("Cancel")) { deleteOne = 0; ImGui::CloseCurrentPopup(); }
                ImGui::EndPopup();
            }
            if (askDeleteAll) { ImGui::OpenPopup("Delete all history?"); askDeleteAll = false; }
            if (ImGui::BeginPopupModal("Delete all history?", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
                ImGui::Text("Are you sure? This deletes ALL %d players, notes, friends and BLOCKS\nfrom your match history. This cannot be undone.", static_cast<int>(rows.size()));
                ImGui::TextDisabled("Tip: use Export... first if you want a backup.");
                if (ImGui::Button("Yes, delete everything")) { PeopleLog("DELETED ALL  the whole list (" + std::to_string(rows.size()) + " players, blocks included)"); HistDeleteAll(); friendDirty = true; refreshAt = 0; histStatus = "History deleted."; ImGui::CloseCurrentPopup(); }
                ImGui::SameLine();
                if (ImGui::Button("Cancel")) ImGui::CloseCurrentPopup();
                ImGui::EndPopup();
            }
            if (askUnblockAll) { ImGui::OpenPopup("Unblock everyone?"); askUnblockAll = false; }
            if (ImGui::BeginPopupModal("Unblock everyone?", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
                ImGui::Text("Are you sure? This removes ALL voice, text and camera blocks\n(%d player(s)). Friends, notes and your history stay.", PeopleBlockedCount());
                if (ImGui::Button("Yes, unblock everyone")) { const int n = PeopleUnblockAll(); friendDirty = true; refreshAt = 0; histStatus = "Unblocked " + std::to_string(n) + " player(s)."; ImGui::CloseCurrentPopup(); }
                ImGui::SameLine();
                if (ImGui::Button("Cancel")) ImGui::CloseCurrentPopup();
                ImGui::EndPopup();
            }
            PeopleExtraModals();
    }
    ImGui::PopID();
}

#include "CamUI.h"

// Mouse and controller log (t8input.log, OFF by default): what the mod is doing to the game's mouse / controller input, and what Windows reports, written when something changes (and every 5 s).
// Cost when off: nothing (one flag). When on: a few Windows calls twice a second.
static int LwApplyAll(int mode);   // LogWatchUI.h
// "When the game starts: bring back ..." (FPS & ENGINE): once the engine is ready the saved values are read again from the settings file (a second pass 6 s later checks the frame rate
// really came back and repeats it if not), and the result is written to t8engine.log. One check per start, nothing afterwards.
static void EngineRestoreTick(uint64_t now) {
    static int stage = 0; static uint64_t readyAt = 0;
    if (stage >= 2 || Ex.engStart == 0) return;
    t8e::Mods* m = t8e::GetMods(); if (!m) return;
    if (!readyAt) readyAt = now;
    if (stage == 0 && now - readyAt >= 1500) {
        stage = 1; EngineLoadSettings();
        LOG_F(INFO, "start-up restore (mode %d): the saved engine settings were read again from your settings file", Ex.engStart);
    } else if (stage == 1 && now - readyAt >= 6000) {
        stage = 2;
        const bool savedOn = getValue("VoiceChat", "x_gfx_en_fps_IsEnabled", "false") == "true";
        if (savedOn && !m->fps->Enabled()) { EngineLoadSettings(); LOG_F(INFO, "start-up restore: the frame rate was still off after the first pass, so it was applied again"); }
        else LOG_F(INFO, "start-up restore check: frame rate saved %s, running %s (%d fps)", savedOn ? "on" : "off", m->fps->Enabled() ? "on" : "off", m->fps->Fps());
    }
}
static void VfxTick();   // VfxUI.h: the timer of the visual effects master switch
static void InputLogTick(uint64_t now) {
    EngineRestoreTick(now);
    VfxTick();
    gfx::LogSet(logFd, Ex.fdn.log && !globals::voiceOnly, SettingsDir().wstring());
    gfx::LogSet(logHf, hitfx::cfg.log, SettingsDir().wstring());
    gfx::LogSet(logHud, Ex.hud.log, SettingsDir().wstring());
    gfx::LogSet(logVf, vfx::cfg.log, SettingsDir().wstring());
    vfx::DrainLog([](const std::string& s) { gfx::LogLine(logVf, "%s", s.c_str()); });   // lines the game thread queued
    HfTick();   // the hit effects: read the folders of the user's own pictures and sounds when needed, pick up a finished scan
    { static bool hfSink = false; if (hitfx::cfg.log && !hfSink) { hitfx::logSink = [](const std::string& s) { gfx::LogLine(logHf, "%s", s.c_str()); }; hfSink = true; } else if (!hitfx::cfg.log && hfSink) { hitfx::logSink = nullptr; hfSink = false; } }
    { static bool sinkOn = false; const bool want = Ex.fdn.log && !globals::voiceOnly;
      if (want && !sinkOn) { overlay::fdLogSink = [](const std::string& s) { gfx::LogLine(logFd, "%s", s.c_str()); }; sinkOn = true; }
      else if (!want && sinkOn) { overlay::fdLogSink = nullptr; sinkOn = false; } }
    console::collect = Ex.conOn;
    gfx::LogSet(logCon, Ex.conOn && Ex.conLog, SettingsDir().wstring());
    if (!console::fileSink) console::fileSink = [](const std::string& s) { if (Ex.conLog) gfx::LogLine(logCon, "%s", s.c_str()); };
    { static bool allDone = false; static const uint64_t t0 = GetTickCount64(); if (!allDone && Ex.logsAuto > 0 && GetTickCount64() - t0 > 6000) { allDone = true; LwApplyAll(Ex.logsAuto); } }   // "switch every log on while I play"
    gfx::LogSet(logInput, Ex.diagInput, SettingsDir().wstring());
    if (!logInput.on.load()) return;
    static uint64_t next = 0, beat = 0, padScan = 0; static std::string lastKey; static bool padOk[4] = {false, false, false, false};
    static int lastMasked = 0, lastFrozen = 0, lastSet = 0, lastClip = 0;
    if (now < next) return; next = now + 500;
    CURSORINFO ci{}; ci.cbSize = sizeof(ci); const bool haveCi = GetCursorInfo(&ci) != 0;
    RECT clip{}; GetClipCursor(&clip); POINT pt{}; GetCursorPos(&pt);   // this module's own calls are never changed by the hooks
    HWND gw = static_cast<HWND>(globals::mainWindow); RECT wr{}; if (gw) GetWindowRect(gw, &wr);
    HMONITOR mon = gw ? MonitorFromWindow(gw, MONITOR_DEFAULTTONEAREST) : nullptr; MONITORINFO mi{}; mi.cbSize = sizeof(mi); if (mon) GetMonitorInfo(mon, &mi);
    HMONITOR monPt = MonitorFromPoint(pt, MONITOR_DEFAULTTONEAREST); const bool sameMon = monPt == mon;
    const bool fg = gw && GetForegroundWindow() == gw;
    std::string pads;
    struct XS { DWORD pk; WORD b; BYTE lt, rt; SHORT lx, ly, rx, ry; };
    using XGet = DWORD (WINAPI*)(DWORD, XS*);
    static XGet xget = nullptr; static bool xTried = false;
    if (!xget) { if (HMODULE xm = GetModuleHandleW(L"xinput1_4.dll")) xget = reinterpret_cast<XGet>(GetProcAddress(xm, "XInputGetState")); xTried = true; }
    if (xget) for (int i = 0; i < 4; ++i) {
        if (!padOk[i] && now < padScan) continue;   // pads that were not connected are only asked about every 10 s (asking is slow)
        XS xs{}; const DWORD r = xget(static_cast<DWORD>(i), &xs); padOk[i] = r == 0;
        if (r == 0) { char t[96]; snprintf(t, sizeof t, " pad%d[buttons %04X, stick L %d,%d R %d,%d, triggers %d,%d]", i, xs.b, xs.lx >> 12, xs.ly >> 12, xs.rx >> 12, xs.ry >> 12, xs.lt >> 5, xs.rt >> 5); pads += t; }
    }
    if (now >= padScan) padScan = now + 10000;
    char st[900];
    snprintf(st, sizeof st, "overlay %s | chat %s | block flags: keys %d mouse %d pads %d | cursor %s%s | clip %ld,%ld-%ld,%ld | game window %ld,%ld-%ld,%ld on monitor %ld,%ld-%ld,%ld, in front %d | pointer on game's monitor %d | monitors %d |%s",
        isOpen ? "OPEN" : "closed", chatOpen ? "open" : "closed", webBlockKeys ? 1 : 0, webBlockMouse ? 1 : 0, webBlockPads ? 1 : 0,
        haveCi ? ((ci.flags & CURSOR_SHOWING) ? "shown" : "HIDDEN") : "?", haveCi && !ci.hCursor ? " (no cursor picture)" : "",
        clip.left, clip.top, clip.right, clip.bottom, wr.left, wr.top, wr.right, wr.bottom, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right, mi.rcMonitor.bottom,
        fg ? 1 : 0, sameMon ? 1 : 0, GetSystemMetrics(SM_CMONITORS), pads.empty() ? " no pad answered" : pads.c_str());
    const std::string key = st; const int mk = mousehooks::maskedOffscreen.load(), fz = mousehooks::frozenCalls.load(), sc = mousehooks::swallowedSetCursor.load(), sl = mousehooks::swallowedClip.load();
    const bool beatNow = now >= beat;
    if (key != lastKey || beatNow) {
        gfx::LogLine(logInput, "%s | hook activity since last line: pointer hidden from game %d, pointer frozen %d, SetCursorPos swallowed %d, ClipCursor swallowed %d", st, mk - lastMasked, fz - lastFrozen, sc - lastSet, sl - lastClip);
        lastKey = key; beat = now + 5000; lastMasked = mk; lastFrozen = fz; lastSet = sc; lastClip = sl;
    }
}

// ------------------------------------------------------------------ per-frame entry (called from Init)
static void GuideAutoRefresh(uint64_t now);   // defined in GuideUI.h: fills the docs folder once per game start, only after an update or when a file is missing
static void ExtrasFrame(const ImGuiIO& io, ImFont* font, const std::function<void()>& drawPrompts, const std::function<void()>& drawPopups) {
    SlowGuard sgExtras("ExtrasFrame (voice, text, camera, people)");
    gfx::LogSet(logSlow, Ex.diagSlow, SettingsDir().wstring());
    const auto now = GetTickCount64();
    { SlowGuard sg_InputLogTick("  part: InputLogTick"); InputLogTick(now); }
    { SlowGuard sg_GuideAutoRefresh("  part: GuideAutoRefresh"); GuideAutoRefresh(now); }
    { SlowGuard sg_PollExtraKeys("  part: PollExtraKeys"); PollExtraKeys(io); }
    { SlowGuard sg_CamInit("  part: CamInit"); CamInit(); }
    { SlowGuard sg_NetTick("  part: NetTick"); NetTick(now); }
    { SlowGuard sg_ModeTick("  part: ModeTick"); ModeTick(now); }
    { static uint64_t blockCheckAt = 0; if (now >= blockCheckAt) { blockCheckAt = now + 1000; SlowGuard sg_Hist("  part: HistEnsureLoaded"); HistEnsureLoaded(); } }   // loads the saved list (and so the block list) at start, and again if the folder changes
    { SlowGuard sg_PeopleTick("  part: PeopleTick"); PeopleTick(now); }
    { SlowGuard sg_MuteTick("  part: MuteTick"); MuteTick(); }
    { SlowGuard sg_UpdateNotifierTick("  part: UpdateNotifierTick"); UpdateNotifierTick(now); }
    // Draw order (later = in front). Everything that is drawn before the camera is 'behind' it, everything after is 'in front' of it.
    // Each of the voice tiles, the loading-screen prompts and the pop-ups goes before or after the camera, as chosen in the Windows section.
    const std::function<void()> drawTiles = [&] { { SlowGuard sg_VoiceHud("  part: DrawVoiceHUD (tiles)"); DrawVoiceHUD(io, font); } DrawSpeakingTiles(io, font); };
    const std::function<void()> drawRest = [&] {
        { SlowGuard sg_DrawChat("  part: DrawChat"); DrawChat(io, font); }
        { SlowGuard sg_DrawChatInput("  part: DrawChatInput"); DrawChatInput(io); }
        { SlowGuard sg_DrawKeyConflict("  part: DrawKeyConflict"); DrawKeyConflict(io); }
        { SlowGuard sg_LobbyPopupTick("  part: LobbyPopupTick"); LobbyPopupTick(now); }
        { SlowGuard sg_DrawNetPanel("  part: DrawNetPanel"); DrawNetPanel(io, font); }
        { SlowGuard sg_DrawPreWarn("  part: DrawPreWarn"); DrawPreWarn(io, font); }
        { SlowGuard sg_InputShareTick("  part: InputShareTick"); InputShareTick(GetTickCount64()); }
        { SlowGuard sg_DrawInputDisplay("  part: DrawInputDisplay"); DrawInputDisplay(io, font); }
        { SlowGuard sg_DrawOpponentInput("  part: DrawOpponentInput"); DrawOpponentInput(io, font); }
    };
    std::array<const std::function<void()>*, 4> behindCamera{}, aheadOfCamera{};   // fixed arrays: no heap allocation per frame
    size_t nBehind = 0, nAhead = 0;
    (Ex.camLayerPrompts == 0 ? behindCamera[nBehind++] : aheadOfCamera[nAhead++]) = &drawPrompts;
    (Ex.camLayerTiles == 0 ? behindCamera[nBehind++] : aheadOfCamera[nAhead++]) = &drawTiles;
    behindCamera[nBehind++] = &drawRest;
    (Ex.camLayerPopups == 0 ? behindCamera[nBehind++] : aheadOfCamera[nAhead++]) = &drawPopups;
    for (size_t i = 0; i < nBehind; ++i) if (*behindCamera[i]) (*behindCamera[i])();
    { SlowGuard sg_CamPromptTick("  part: CamPromptTick"); CamPromptTick(now); }
    { SlowGuard sg_DrawCameraWindows("  part: DrawCameraWindows"); DrawCameraWindows(io, font, now); }
    for (size_t i = 0; i < nAhead; ++i) if (*aheadOfCamera[i]) (*aheadOfCamera[i])();
    { SlowGuard sg_DrawCameraScene("  part: DrawCameraScene"); DrawCameraScene(io, font, now); }
    { SlowGuard sg_CamLogTick("  part: CamLogTick"); CamLogTick(io, now); }
    { SlowGuard sg_CamMemTick("  part: CamMemTick"); CamMemTick(now); }
}

// ------------------------------------------------------------------ tabs
#include "ChatLogUI.h"   // the Logs and Settings tabs of the text chat section
static void DrawChatSection() {
    ClPickDone();   // an answer from the folder / export / import window of the Settings tab, even when another tab is showing
    LwHeader("TEXT CHAT  (click to open)");
    const bool tcOpen = ImGui::CollapsingHeader("TEXT CHAT  (click to open)###textchatsec"); LwBarDot("TEXT CHAT  (click to open)");
    if (tcOpen) {
      if (ImGui::BeginTabBar("##textchattabs")) {
       if (ImGui::BeginTabItem("General", nullptr, LwTabFlag("General"))) {
        liveTabFrame = ImGui::GetFrameCount();
        XCheckT(202, "Enable text chat", Ex.chat,
            "Type a short message with the keyboard and send it to your opponent during a match, or to everybody in your lobby.\n\n"
            "IMPORTANT: other players only receive it if THEY ALSO RUN THIS PRO BUILD with text chat turned on.\n"
            "Opponents with the original mod or no mod simply never see it. You can still use it to test: your own message always\n"
            "shows on your screen. Messages are plain text, up to 200 characters, one per second at most.\n"
            "On by default (F2). If you turn it off, Pro opponents can see that you disabled it (shown only if they use the loading-screen chat status option).");
        XCheck("Remind me when the chat key is pressed while my text is muted", Ex.textMuteReminder, "ON by default. When you press the chat key (F2 by default) while your text is muted or text chat is off, a short pop-up says so and how to turn it back on, instead of nothing happening.");
        HotkeyRow("Open chat box", 3, &Ex.chatKey, "Press this key in game to open the chat box, press it again to close it (not for letter / number keys, which you type).\nEnter sends, Esc cancels, Backspace deletes. While the box is open, keys go to the box, not the game.");
        ImGui::Indent(18);
        ImGui::AlignTextToFramePadding(); ImGui::TextUnformatted("Chat box size"); ImGui::SameLine();
        ImGui::SetNextItemWidth(ImGui::GetFontSize() * 9);
        if (ImGui::SliderInt("##chatboxsize", &Ex.chatBoxSize, 10, 400, "%d%%")) ExtrasApplyRuntime();
        if (ImGui::IsItemDeactivatedAfterEdit()) SaveAllSettings();
        Tip("Size of the chat box that opens when you press the chat key (width and text). Default 120%, 10% to 400%. Only changes the box you type in; the messages on screen use the 'Text size' slider below.");
        ImGui::SameLine();
        if (ImGui::SmallButton("Reset##chatboxsize")) { Ex.chatBoxSize = 120; ExtrasApplyRuntime(); SaveAllSettings(); }
        Tip("Back to the default, 120%");
        ImGui::Unindent(18);
        XCheck("Show text-chat status (loading screen and player icons)", Ex.chatPrompt,
            "Adds a line under the voice icons on the loading screen (after the match is accepted):\n"
            "TEXT CHAT ACTIVE - your opponent runs the Pro build with text chat on.\n"
            "OPPONENT DISABLED TEXT CHAT - they have the Pro build but turned chat off.\n"
            "NO TEXT CHAT (ORIGINAL MOD) - under their mic status: they have the original voice mod, which has no text chat.\n"
            "NO VOICE AND CHAT MOD - they have no mod at all.\n"
            "The same small speech-bubble icon is also drawn on player pictures (green = chat on, orange crossed = turned off, grey crossed = no Pro build).\n"
            "Nothing is shown before you accept the match. On by default.");
        XCheck("Show my tile even if my opponent has no mod", Ex.tileAlways,
            "PREVIEW TILE ONLY. In a 1v1 fight your own tile is normally shown only when your opponent also has a voice mod.\n"
            "With this ON a dummy of your own tile is shown anyway when your opponent has no voice mod or has voice turned off: same size, position and side as the real tile, with the same states (green glow when you speak, crossed mic when muted, voice off, chat icon).\n"
            "It is NOT a voice connection: nothing is recorded, sent or played, and no audio stream is opened. The glow is read from the level meter Windows already keeps for your microphone, which on some PCs reports nothing (then the glow stays off). Other sources for it are in Latency & Diagnostics > AUDIO STATE, but they muffled the game audio in testing.\n"
            "It appears only after the loading-screen voice check has finished. When your opponent has the original or Pro mod the REAL tile takes over and the dummy disappears (the option stays ticked).\n"
            "Same setting as in the Latency & Diagnostics tab (IN-BATTLE TILE POSITION). Off by default.");
        { const std::string ts = TileStatusText(); if (!ts.empty()) ImGui::TextDisabled("%s", ts.c_str()); }
        XCheck("Swap my tile side", globals::swapTileSides,
            "In a fight your tile should be on your own side (Player 1 = left, Player 2 = right). If it shows on the opposite side, tick this.\n"
            "Same setting as in the Latency & Diagnostics tab. It only affects what you see on your own screen.");
        HotkeyRow("Key: swap my tile side", 68, &Ex.mh.keySwapTiles, "Unassigned by default. Flips the tile side while you play, the same as ticking 'Swap my tile side'. The same key is shown on the Latency & Diagnostics tab.");
        {
            int detect = globals::sideDetect; const char* detectNames[] = {"Automatic (default): game memory, match info only while it is unknown", "Match info at the loading screen only", "Game memory only"};
            if (ImGui::Combo("Find my side using##chat", &detect, detectNames, 3)) { globals::sideDetect = detect; SaveAllSettings(); }
            Tip("How the mod decides whether you are Player 1 or Player 2.\nGame memory: as always. Match info: also checks the match information when the loading screen starts.\nIf your tile is still on the wrong side, tick \"Swap my tile side\". Same setting as in the Latency & Diagnostics tab.");
            { const auto sn = [](int v) { return v == 0 ? "player 1" : v == 1 ? "player 2" : "unknown"; }; ImGui::TextDisabled("Side now: game memory says %s | match info says %s | in use: %s", sn(resbus::memSlot.load()), sn(VoiceChat::snapshotLocalSlot.load()), sn(VoiceChat::localPlayerSlot.load())); }
            HotkeyRow("Key: switch how my side is found", 69, &Ex.mh.keySideDetect, "Unassigned by default. Switches between 'Game memory' and 'Match info at the loading screen' while you play. The same key is shown on the Latency & Diagnostics tab.");
        }
        if (ImGui::Button("Preview player icons##chatprev")) { VoiceChat::avatarPreviewUntil = GetTickCount64() + 10000; speakPreviewUntil = GetTickCount64() + 10000; }
        Tip("Shows sample player pictures for 10 seconds (in-battle tiles and lobby speaking tiles). The small speech bubble in the corner cycles through:\n"
            "green = text chat on, orange crossed = turned off, grey crossed = no Pro build.");
        ImGui::SameLine();
        if (ImGui::Button("Preview loading screen##chatprev")) VoiceChat::matchupPreviewUntil = GetTickCount64() + 12500;
        Tip("Shows the loading-screen icons for about 12 seconds, including the text-chat line, cycling through the different cases.");
        ImGui::TextDisabled("To move them: open the \"Latency & Diagnostics\" tab.");
        Tip("Loading-screen icons: use the \"Loading-screen icon height\" and \"left / right\" sliders under \"Show voice status on loading screen\".\n"
            "In-battle player tiles: \"IN-BATTLE TILE POSITION\" sliders.\n"
            "Lobby speaking tiles: \"LOBBY SPEAKING TILES\" sliders.\n"
            "While a preview is showing you can also drag it with the left mouse button.");
        HotkeyRow("Text chat on / off (me and everyone)", 6, &Ex.textMuteKey, "Press this key to switch text chat off in both directions: you stop seeing and sending messages, and Pro opponents see that your chat is off. Press again to turn it back on. Lasts until you restart the game. Unassigned by default.");
        HotkeyRow("Mute / unmute MY text chat", 15, &Ex.textMineKey, "Your messages are not sent (you still see theirs). Pro opponents see that your chat is off. Same as the Text box on your own row in the player list; the two always match. Lasts until you restart the game. Unassigned by default.");
        HotkeyRow("Mute / unmute my opponent's text chat", 17, &Ex.textOppKey, "Mutes or unmutes the text of the ONE player you are in a match with (found at the loading screen), not the rest of the lobby: you stop seeing their messages. Same as the Text box on their row in the player list. Lasts until the next match loads. Blocked players stay blocked. Unassigned by default.");
        HotkeyRow("Mute / unmute everybody else's text chat", 16, &Ex.textOthersKey, "In a match: mutes your opponent's text (you stop seeing their messages). In a lobby: mutes every other player's text. Same as the Text boxes on their rows in the player list. Lasts until the next match loads. Blocked players stay blocked. Unassigned by default.");
        static const char* blockNames[] = {"Off - the game still sees everything", "Keyboard only (default)", "Keyboard and controllers"};
        XCombo("While chatting, pause the game's", Ex.chatBlockMode, blockNames, 3,
            "What the GAME stops seeing while the chat box is open, so typing never moves your character or presses buttons.\n"
            "Keyboard only (default): your keyboard is paused. Controllers, arcade sticks and the mouse keep working in the game.\n"
            "Keyboard and controllers: Xbox-style pads and other game controllers are paused too (centered, no buttons).\n"
            "Off: nothing is paused. The chat box itself, your hotkeys and this menu always keep working.\n"
            "Best effort: it covers the normal Windows keyboard and controller reading. If a device still gets through (some arcade sticks use other routes), tell me which.");
        XCheck("Never close the chat box automatically", Ex.chatNever,
            "OFF (default): an open chat box with no typing closes itself after the time below.\nON: it stays open until you press Enter, Esc or click outside it.");
        ImGui::BeginDisabled(Ex.chatNever);
        XSlider("Close chat when idle after", Ex.chatIdle, 5, 120, "%d s", "How long an open chat box can sit with no typing before it closes by itself. Default 20 seconds.");
        ImGui::EndDisabled();
        ImGui::BeginDisabled(!Ex.chat);
        XSlider("Height on screen", Ex.chatY, 0, 95, "%d%%", "Vertical position of messages (top = 0%%). Default 80%% (lower middle).");
        XSlider("Left / right", Ex.chatX, 0, 100, "%d%%", "Horizontal centre of messages (50%% = middle).");
        XSlider("Text size", Ex.chatFont, 50, 250, "%d%%", "Size of the message text. 120%% is the default (100%% is the old size).");
        XCombo("Text style", Ex.chatStyle, kChatStyleNames, kChatStyleCount, "Normal, bold, italic, extra bold, outlined, shadow, or a heavier Windows font (Impact, Arial Black, Segoe UI Bold, Verdana Bold; a font that is missing on this PC looks like Normal).");
        XSlider("Transparency", Ex.chatTransparency, 0, 100, "%d%%", "0%% = solid box, 100%% = invisible box (text only). Default 10%%.");
        XSlider("Seconds on screen", Ex.chatSeconds, 2, 30, "%d s", "How long a message stays before fading out. Default 6 seconds.");
        if (ImGui::SmallButton("Reset sliders##chatsliders")) {
            const ExtrasCfg d; Ex.chatIdle = d.chatIdle; Ex.chatY = d.chatY; Ex.chatX = d.chatX; Ex.chatFont = d.chatFont; Ex.chatStyle = d.chatStyle;
            Ex.chatTransparency = d.chatTransparency; Ex.chatSeconds = d.chatSeconds; SaveAllSettings();
        }
        Tip("Puts the sliders above (idle time, height, left / right, text size, text style, transparency, seconds on screen) back to their defaults. Colours and checkboxes are not touched.");
        XCheck("Thin border", Ex.chatBorder, "Draws a thin border around each message box.");
        XColor("Background colour", Ex.chatBg, "Default white.");
        ImGui::SameLine(); XColor("Border colour", Ex.chatBorderCol, "Default black.");
        ImGui::SameLine(); XColor("Text colour", Ex.chatTextCol, "Default black.");
        if (ImGui::SmallButton("Reset colours##chatcolours")) {
            const ExtrasCfg d; for (int i = 0; i < 3; ++i) { Ex.chatBg[i] = d.chatBg[i]; Ex.chatBorderCol[i] = d.chatBorderCol[i]; Ex.chatTextCol[i] = d.chatTextCol[i]; }
            SaveAllSettings();
        }
        Tip("Puts the background, border and text colours back to default (white background, black border, black text).");
        {   // a green bar like the other sections (it was a thin line that was easy to miss); open by default
            const std::string lh = std::string("LIVE CHAT BOX (this match)  -  ") + (Ex.liveChat ? "ON" : "OFF") + "###livechathdr";
            LwHeader(lh.c_str());
            const bool lhOpen = ImGui::CollapsingHeader(lh.c_str(), ImGuiTreeNodeFlags_DefaultOpen);
            Tip("The chat shown as one small box like a Twitch chat, for this match only. OFF by default. Click the bar to fold the section away.");
            if (lhOpen) {
        XCheckT(203, "Show as a live chat box", Ex.liveChat,
            "OFF by default (the normal chat lines above stay as they are).\n"
            "ON: the chat is shown as one small box like a Twitch chat: your messages and your opponent's (or the lobby's) in time order, newest at the bottom, old lines fade away.\n"
            "It is for this match only: it starts empty when a match starts and is gone when it ends. The Logs tab keeps the history as usual, and the box saves nothing itself.\n"
            "F2 still opens the typing box. The word filter, per-player filters and blocks work the same. While it is ON the plain chat lines above are not shown. Press the key below to switch it on or off in game.\n"
            "'Ask other players not to save my messages' only affects what THEY save; your message still shows in their live box.");
        ImGui::BeginDisabled(!Ex.liveChat);
        XSlider("Messages shown##live", Ex.liveMax, 2, 15, "%d", "How many messages the box shows at most (the oldest go first). Default 6.");
        { static const char* fadeNames[] = {"5 seconds", "8 seconds (default)", "15 seconds", "30 seconds", "Always on (until the match ends)"}; XCombo("Messages fade after##live", Ex.liveFade, fadeNames, 5, "How long a message stays before it fades out, like Twitch. 'Always on' keeps the last messages on screen until the match ends."); }
        XCheck("Show player names##live", Ex.liveNames, "Puts the sender's name in front of each message. Names follow streamer mode. ON by default.");
        { static const char* dirNames[] = {"The bottom (like Twitch, default)", "The top"}; XCombo("Newest message at##live", Ex.liveDir, dirNames, 2, "Where new messages appear. Bottom: new lines push the old ones up, the box's bottom edge stays where you put it. Top: new lines are added at the top and the box grows downwards."); }
        XSlider("Box width##live", Ex.liveW, 15, 70, "%d%%", "Width of the box as a part of the screen width. Long messages wrap. Default 32%.");
        XSlider("Live box text size##live", Ex.liveFont, 50, 250, "%d%%", "Size of the text in the live box. Default 110%.");
        XSlider("Background##live", Ex.liveBg, 0, 100, "%d%%", "0% = no box at all, only text (default: transparent). Higher values draw a dark box behind the messages.");
        XCheck("Text outline##live", Ex.liveOutline, "A thin dark outline around the letters so they stay readable on bright backgrounds. ON by default.");
        XColor("My name colour##live", Ex.liveMeCol, "Colour of your own name (or of your lines when names are hidden). Default light green.");
        ImGui::SameLine(); XColor("Their name colour##live", Ex.liveOppCol, "Colour of the other players' names (or of their lines when names are hidden). Default light blue.");
        ImGui::SameLine(); XColor("Message colour##live", Ex.liveTextCol, "Colour of the message text. Default white.");
        XSlider("Live box: height on screen##live", Ex.liveY, 5, 100, "%d%%", "Where the anchor edge of the box is: its bottom edge when the newest message is at the bottom, its top edge otherwise. You can also drag the box.");
        XSlider("Live box: left / right##live", Ex.liveX, 0, 100, "%d%%", "Horizontal centre of the box (50% = middle of the screen). You can also drag the box.");
        { static const char* dragNames[] = {"Drag it with the mouse while the menu is open (default)", "Locked (cannot be moved by the mouse)"}; XCombo("Moving the live box##live", Ex.liveDrag, dragNames, 2, "Default: open the menu and drag the box with the left mouse button (a thin white frame shows that it can be moved; with no messages a small sample appears while the menu is open). Locked: only the sliders move it."); }
        ImGui::BeginDisabled(Ex.liveDrag != 0);
        XCheck("Also let me drag it while the menu is closed##live", Ex.liveDragGame, "OFF by default. When ON you can also drag the box in game with the menu closed. It uses the 'Mouse on camera windows and overlay boxes' option of the Camera tab (it must be on its live setting); the game only loses the mouse while the pointer is over the box.");
        if (Ex.liveDragGame && Ex.ovMouseMode != 1) { ImGui::TextColored(ImVec4(1.0f, 0.7f, 0.3f, 1.0f), "This needs the live mouse option."); ImGui::SameLine(); if (ImGui::SmallButton("Turn it on##livemouse")) { Ex.ovMouseMode = 1; ExtrasApplyRuntime(); SaveAllSettings(); } Tip("Sets 'Mouse on camera windows and overlay boxes' (Camera tab) to its live setting."); }
        ImGui::EndDisabled();
        HotkeyRow("Key: live chat box on / off", 96, &Ex.liveKey, "Unassigned by default. Switches the live chat box on or off while you play. Off = the normal F2 chat lines come back.");
        if (ImGui::SmallButton("Reset live chat box##live")) ResetLiveChat();
        Tip("Puts every live chat box option back to its default (the box is OFF).");
        ImGui::EndDisabled();
            }
        }
        ImGui::Spacing();
        { const uint64_t nowP = GetTickCount64(); const bool onP = chatPreviewUntil > nowP;
          if (ImGui::Button(onP ? "Close preview##chatprev" : (Ex.chatPrevKeep ? "Preview chat (stays on)##chatprev" : "Preview chat (12 s)##chatprev"))) chatPreviewUntil = onP ? 0 : (Ex.chatPrevKeep ? UINT64_MAX : nowP + 12000);
          Tip("Shows sample messages with your current colours, text size, font, transparency and (when it is ticked) your live chat box settings: you sending a test message, your opponent answering, then a lobby player. Press again to close it.\nLong Steam names are cut to their first 7 letters in the plain chat lines.\nWhile it is showing you can drag it with the left mouse button (the live box: on this page).\nIt hides by itself when a real match starts.");
          ImGui::SameLine();
          if (ImGui::Checkbox("Keep the preview on until I close it##chatprevkeep", &Ex.chatPrevKeep)) { SaveAllSettings(); if (!Ex.chatPrevKeep && chatPreviewUntil == UINT64_MAX) chatPreviewUntil = GetTickCount64() + 12000; }
          Tip("OFF by default: a preview closes by itself after 12 seconds. ON: it stays until you press 'Close preview', so you have time to adjust the settings. This tickbox belongs to the text chat preview only; the other previews have their own. It hides by itself when a real match starts."); }
        ImGui::SameLine();
        ImGui::EndDisabled();
        if (ImGui::Button("Reset##chat")) ResetChat();
        Tip("Text chat back to default: on, F2, game keys ignored while chatting, closes after 20 s idle, lower-middle, 10%% transparent white box, thin black border, black text, 6 seconds.");
        ImGui::EndTabItem();
       }
       if (ImGui::BeginTabItem("Logs", nullptr, LwTabFlag("Logs"))) { DrawChatLogTab(); ImGui::EndTabItem(); }
       if (LwTabItem("Settings")) { DrawChatSettingsTab(); ImGui::EndTabItem(); }
       ImGui::EndTabBar();
      }
    }
}
static void DrawExtrasTab() {
    DrawTabPresets(2);
    ImGui::TextWrapped("Optional extras. Everything on this tab is OFF by default and only affects you. Hover any option for details.");
    ImGui::Spacing();
    if (ImGui::CollapsingHeader("VOICE MEMORY")) {
        XCheck("Remember each player's volume and mute", Ex.voiceMemory,
            "When ON, the volume and mute you set for a player are saved by their Steam ID and come back next time you meet them\n"
            "(a player you muted last week stays muted). When OFF, your choices only last until you close the game.\n"
            "Saved in voice_peers.ini. Only on your computer; the opponent is never told.");
        if (ImGui::Button("Reset##memory")) { Ex.voiceMemory = false; ExtrasApplyRuntime(); SaveAllSettings(); }
        Tip("Turns voice memory off. Saved entries are kept in voice_peers.ini but are not used while this is off.");
    }
    if (ImGui::CollapsingHeader("PER-MODE VOICE PRESETS")) {
        XCheck("Switch voice preset automatically", Ex.modePresets,
            "Loads one of your saved Voice, Effects & Text tab presets automatically when the game mode changes:\n"
            "online match, lobby / custom room, or everything else (practice, menus).\n"
            "Changes only YOUR voice settings. Off by default. (Per-character presets are not possible: the mod cannot see which character you play.)");
        ImGui::BeginDisabled(!Ex.modePresets);
        static const char* what[3] = {"Online match", "Lobby / custom room", "Everything else"};
        static const char* tips[3] = {"Voice preset used while you are in an online match.", "Voice preset used in lobbies and custom rooms.", "Voice preset used in practice and menus."};
        if (msDirty) MsReload();
        for (int m = 0; m < 3; ++m) {
            ImGui::PushID(m);
            std::string cur = !Ex.modeName[m].empty() ? Ex.modeName[m] : Ex.modeSlot[m] > 0 ? "Old preset " + std::to_string(Ex.modeSlot[m]) : "None (leave as is)";
            ImGui::SetNextItemWidth(260);
            if (ImGui::BeginCombo(what[m], cur.c_str())) {
                if (ImGui::Selectable("None (leave as is)", cur == "None (leave as is)")) { Ex.modeName[m].clear(); Ex.modeSlot[m] = 0; SaveAllSettings(); }
                for (int o = 1; o <= 3; ++o) if (!voiceSlots[o - 1].empty() && ImGui::Selectable(("Old preset " + std::to_string(o)).c_str(), Ex.modeName[m].empty() && Ex.modeSlot[m] == o)) { Ex.modeName[m].clear(); Ex.modeSlot[m] = o; SaveAllSettings(); }
                for (const auto& p : msList) if (p.kind == "t0" && ImGui::Selectable((p.name + "##n").c_str(), Ex.modeName[m] == p.name)) { Ex.modeName[m] = p.name; Ex.modeSlot[m] = 0; SaveAllSettings(); }
                ImGui::EndCombo();
            }
            Tip(tips[m]);
            ImGui::PopID();
        }
        ImGui::TextDisabled("The list shows the presets saved on the Voice, Effects & Text tab (preset bar at the top of that tab).");
        ImGui::EndDisabled();
        if (ImGui::Button("Reset##mode")) { Ex.modePresets = false; for (int& s : Ex.modeSlot) s = 0; for (auto& nm : Ex.modeName) nm.clear(); SaveAllSettings(); }
        Tip("Turns it off and clears the three choices.");
    }
    if (ImGui::CollapsingHeader("PEOPLE: FRIENDS, MATCH HISTORY, STREAMER MODE")) {
        XCheck("Remember players I meet (match history)", Ex.history,
            "Keeps a private list on your computer of opponents you played (Steam name, how often, last date) and lets you add a note.\n"
            "Recorded only AFTER a match is accepted. Nothing about the opponent is looked up or shown before you accept. On by default (needed for blocking players you meet); stored only on your computer.");
        ImGui::BeginDisabled(!Ex.history);
        XCheck("Show a 'played before' pop-up", Ex.historyPopup,
            "When a player you have met appears on the loading screen, shows their Steam name and picture, how many times you played,\n"
            "the last date and your note. It cannot show the character or location (the mod cannot read those). Never shown before you accept.");
        ImGui::EndDisabled();
        if (ImGui::Button("Preview 'played before' pop-up")) {
            Notify("PLAYED BEFORE", (HideName("Example Player") + "\nPlayed 3 time(s), last " + DateText(static_cast<long long>(std::time(nullptr))) + "\nNote: example note").c_str(), 8);
        }
        Tip("Shows a sample of the pop-up now (with made-up data), so you can see how it looks. Works even if the switch above is off.");
        XCheck("Alert me when a friend is in my lobby or match", Ex.friends,
            "ON: you get a pop-up when a friend (a player you ticked 'Friend' in the player list) is in your lobby, and another on the loading screen when your opponent is a friend.\nIf 'Show a played before pop-up' is also on, the friend is simply added to that pop-up instead of showing a second one; a player who is not a friend shows the same details without the friend line.\nOFF (default): no friend alerts. You can still tick 'Friend' on players in the list (saved, never trimmed, 'Friends only' filter). Stored only on your computer.");
        XCheck("Streamer mode", Ex.streamer,
            "OFF by default. Hides other players' names, pictures and Steam numbers so they do not show on stream. Same switch in the Tournament and Camera tabs.");
        StreamerExplain("extras");
        if (ImGui::Button("Reset##people")) ResetPeople();
        Tip("Puts the switches above back to default (match history on, the rest off) and resets the size limit. The saved list and its folder are not changed.");
        if (Ex.history || Ex.friends || VoiceChat::blockCount.load() > 0) DrawPeopleList(false);
    }
    if (ImGui::CollapsingHeader("CONTROLLER INPUT DISPLAY")) {
        XCheck("Show my controller inputs on screen", Ex.inputDisplay,
            "Draws a small panel showing the direction and buttons 1 2 3 4 / LB RB / LT RT of an XInput (Xbox-style) controller.\n"
            "Useful for streams and reviewing your play. Read-only: it never sends or changes any input.\n"
            "Button numbers assume the default layout (X=1, Y=2, A=3, B=4). Keyboards and other controllers are shown only if you also tick the option below. Off by default.");
        ImGui::SameLine();
        {
            ImGui::SetNextItemWidth(ImGui::GetFontSize() * 11);
            const char* styleNames[7] = {kInputStyles[0].name, kInputStyles[1].name, kInputStyles[2].name, kInputStyles[3].name, kInputStyles[4].name, kInputStyles[5].name, kInputStyles[6].name};
            Ex.inputStyle = std::clamp(Ex.inputStyle, 0, 6);
            XCombo("Look##inputstyle", Ex.inputStyle, styleNames, 7, "Colour presets for your controller panel (colours only, no extra work for the game). The first one is the default look. Reset below puts it back.");
        }
        ImGui::BeginDisabled(!Ex.inputDisplay);
        XCheck("Also show keyboard and other (non-XInput) controllers", Ex.inputOther,
            "When no Xbox-style controller is connected, shows your arcade stick / other game controller (direction and buttons 1-8),\n"
            "or, if there is none, your keyboard (arrow keys or WASD plus the other keys you hold). While the chat box is open nothing is shown.\n"
            "Does not apply if you choose a specific device in the list below. Read-only. Off by default.");
        ImGui::EndDisabled();
        {
            if (!inputScanned) ScanInputDevices();
            std::string cur = "Auto (recommended)";
            if (Ex.inputDevice) { cur = "Chosen device (not found - using Auto)"; for (const auto& d : inputDevs) if (d.code == Ex.inputDevice) cur = d.label; }
            ImGui::SetNextItemWidth(380);
            if (ImGui::BeginCombo("Controller to show##dev", cur.c_str())) {
                if (ImGui::Selectable("Auto (recommended)", Ex.inputDevice == 0)) { Ex.inputDevice = 0; ExtrasApplyRuntime(); SaveAllSettings(); }
                for (const auto& d : inputDevs) if (ImGui::Selectable(d.label.c_str(), Ex.inputDevice == d.code)) { Ex.inputDevice = d.code; ExtrasApplyRuntime(); SaveAllSettings(); }
                ImGui::EndCombo();
            }
            Tip("Which device is drawn on your screen AND sent to your opponent (if you allow them to see your controller).\n"
                "AUTO (default): an Xbox-style controller first, then another game controller / arcade stick, then the keyboard (the keyboard and\n"
                "other controllers only if the tick-box above is on). Choose a specific device here if you have several plugged in\n"
                "(for example keyboard AND Xbox pad, but you play on the keyboard). If the chosen device is unplugged, Auto is used again.");
            ImGui::SameLine();
            if (ImGui::Button("Scan##dev")) ScanInputDevices();
            Tip("Looks for controllers again - use it after plugging something in while the game is running. Devices found when the game started are already in the list.\n"
                "A quick one-time check; it does not affect the game.");
            if (ImGui::SmallButton("Reset##dev")) { Ex.inputDevice = 0; SaveAllSettings(); }
            Tip("Back to Auto.");
        }
        ImGui::AlignTextToFramePadding(); ImGui::TextUnformatted("Controller panels: my side"); ImGui::SameLine(ImGui::GetFontSize() * 17.0f);
        SideKindCombo(kSideCtrl, ImGui::GetFontSize() * 9.0f, 3);   // the same setting as the Sides drop-down in the header, the VOICE tab and the icon on the panels (yours and your opponent's: the opponent's goes on the other side)
        ImGui::TextDisabled("The positions below are for 'me on the left'. When I am on the right they are mirrored on the screen only.");
        ImGui::BeginDisabled(!Ex.inputDisplay);
        XSlider("Height on screen", Ex.inputY, 0, 100, "%d%%", "Vertical position (top = 0%%). You can also drag the panel with the mouse while this menu is open.");
        XSlider("Left / right", Ex.inputX, 0, 100, "%d%%", "Horizontal position (left = 0%%) for 'me on the left'. When you are on the right, the panel is mirrored. You can also drag the panel with the mouse while this menu is open.");
        XSlider("Size", Ex.inputSize, 50, 250, "%d%%", "Panel size.");
        XSlider("Opacity", Ex.inputAlpha, 10, 100, "%d%%", "How solid the panel is.");
        ImGui::EndDisabled();
        XSlider("Controller scan every##scan", Ex.scanSeconds, 1, 30, "%d s",
            "How often the mod looks for a newly plugged-in controller / arcade stick while none is found (Xbox-style pads and other game controllers).\n"
            "Once a device is found it is read directly and this does not matter. Each look is a few quick Windows calls, so a short time is fine; a longer time\n"
            "only means a controller plugged in mid-session takes that long to appear. Recommended 3 s (1 s = fastest to appear, 30 s = least background checking).");
        ImGui::BeginDisabled(!Ex.inputDisplay);
        ImGui::EndDisabled();
        if (ImGui::Button("Preview##input")) inputPreviewUntil = GetTickCount64() + 8000;
        Tip("Shows, for 8 seconds, how each kind of device looks: an Xbox-style (XInput) controller, another controller / arcade stick, and the keyboard.\nYou can drag the panels with the left mouse button.");
        ImGui::SameLine();
        if (ImGui::Button("Reset##input")) { const ExtrasCfg d; Ex.inputDisplay = false; Ex.inputStyle = 0; Ex.inputOther = false; Ex.inputDevice = 0; Ex.inputX = d.inputX; Ex.inputY = d.inputY; Ex.inputSize = d.inputSize; Ex.inputAlpha = d.inputAlpha; Ex.scanSeconds = d.scanSeconds; SaveAllSettings(); }
        Tip("Off, bottom-left, 100%% size, 80%% opacity.");
        ImGui::Separator();
        ImGui::TextUnformatted("OPPONENT'S CONTROLLER");
        XCheck("Show my opponent's controller", Ex.oppInput,
            "Shows your opponent's inputs in a panel like yours. Needs the Pro build on BOTH sides, and your opponent must allow it\n"
            "(see the box below, which protects everybody by default). Opponents with the original mod cannot show anything.\n"
            "Adds no delay: a tiny request goes out about once a second and the answer is a very small packet, only while this is on. Off by default.");
        ImGui::SameLine();
        {
            ImGui::SetNextItemWidth(ImGui::GetFontSize() * 11);
            const char* styleNames[7] = {kInputStyles[0].name, kInputStyles[1].name, kInputStyles[2].name, kInputStyles[3].name, kInputStyles[4].name, kInputStyles[5].name, kInputStyles[6].name};
            Ex.oppStyle = std::clamp(Ex.oppStyle, 0, 6);
            XCombo("Look##oppstyle", Ex.oppStyle, styleNames, 7, "Colour presets for your opponent's controller panel (colours only). The first one is the default look. 'Reset opponent display' below puts it back.");
        }
        XCheck("Also show my opponent's keyboard and other (non-XInput) controllers", Ex.oppOther,
            "On (default): whatever your opponent plays on is shown: an Xbox-style pad, an arcade stick / other controller, or a keyboard.\n"
            "Off: only an Xbox-style (XInput) pad is shown; a keyboard or other controller is hidden.\n"
            "If your opponent uses an Xbox-style pad it is shown either way. Only changes what you see; nothing is sent.");
        XCheck("I do not allow my opponent to see my inputs", Ex.oppBlock,
            "On (default): nobody can see your controller or keyboard. Your opponent just gets a short message instead.\n"
            "Off: a Pro-build opponent who turned on the opponent display can see your direction and buttons (never anything else) during your matches.\n"
            "Nothing is ever sent while this is on.");
        XCheck("Keep checking during the match", Ex.oppRecheck,
            "When your opponent refuses (or has no Pro build), the mod stops asking. With this ON (default) it asks once more every 10 seconds, so if they\n"
            "switch their sharing on in the middle of a match their controller appears by itself. Each check is one 6-byte packet, so there is no noticeable cost.\n"
            "OFF: it asks only at the start of each match and stops for the rest of that match once refused.");
        ImGui::BeginDisabled(!Ex.oppInput);
        XSlider("Height on screen##opp", Ex.oppY, 0, 100, "%d%%", "Vertical position of the opponent's panel (top = 0%%). Default: the opposite side from yours.");
        XSlider("Left / right##opp", Ex.oppX, 0, 100, "%d%%", "Horizontal position of the opponent's panel (left = 0%%).");
        XSlider("Size##opp", Ex.oppSize, 50, 250, "%d%%", "Opponent panel size.");
        XSlider("Opacity##opp", Ex.oppAlpha, 10, 100, "%d%%", "How solid the opponent panel is.");
        XSlider("Message time##opp", Ex.oppMsgSeconds, 2, 30, "%d s", "How long the 'they do not allow it / they do not have the mod' message stays on screen before it disappears.");
        ImGui::EndDisabled();
        if (ImGui::Button("Swap sides##opp")) { std::swap(Ex.inputX, Ex.oppX); std::swap(Ex.inputY, Ex.oppY); SaveAllSettings(); }
        Tip("Swaps the places of your panel and your opponent's panel.");
        ImGui::SameLine();
        if (ImGui::Button("Preview opponent##opp")) oppPreviewUntil = GetTickCount64() + 8000;
        Tip("Shows the opponent panel for 8 seconds so you can place it. You can drag it with the left mouse button.");
        ImGui::SameLine();
        if (ImGui::Button("Preview message##opp")) oppMsgPreviewUntil = GetTickCount64() + (std::clamp(Ex.oppMsgSeconds, 2, 30)) * 1000ull;
        Tip("Shows the message you get when the opponent does not allow it or does not have the mod. You can drag it.");
        if (ImGui::Button("Reset opponent display##opp")) { const ExtrasCfg d; Ex.oppInput = d.oppInput; Ex.oppOther = d.oppOther; Ex.oppStyle = d.oppStyle; Ex.oppBlock = d.oppBlock; Ex.oppX = d.oppX; Ex.oppY = d.oppY; Ex.oppSize = d.oppSize; Ex.oppAlpha = d.oppAlpha; Ex.oppMsgSeconds = d.oppMsgSeconds; Ex.oppRecheck = d.oppRecheck; ExtrasApplyRuntime(); SaveAllSettings(); }
        Tip("Off, blocked (protected), keep checking on, opposite side from your panel, 100%% size, 80%% opacity, 6 s message.");
    }
    if (ImGui::CollapsingHeader("LOBBY VOICE DISTANCE")) {
        XCheck("Limit lobby voice by distance", Ex.loungeLimit,
            "In lobbies, only hear (and send voice to) players within the distance below. Off (default) = everyone in the room, as before.\n"
            "Distance is in game units. Players with the original mod keep using their own setting.");
        ImGui::BeginDisabled(!Ex.loungeLimit);
        XSlider("Distance", Ex.loungeRadius, 200, 10000, "%d", "Larger = hear players further away. Default 3000. The most the voice code accepts is 10000 (a higher value used to silence the lobby voice completely).");
        {
            ImGui::TextUnformatted("Quick distance:"); ImGui::SameLine();
            struct D { const char* n; int v; const char* tip; };
            static const D presets[4] = {{"Near", 1500, "Only players close to you (1500)."}, {"Medium", 3000, "The default distance (3000)."}, {"Far", 6000, "Players quite far away (6000)."}, {"Whole lobby", 10000, "The largest distance (10000): almost everyone in the lounge."}};
            for (int i = 0; i < 4; ++i) { if (i) ImGui::SameLine(); if (ImGui::SmallButton(presets[i].n)) { Ex.loungeRadius = presets[i].v; ExtrasApplyRuntime(); SaveAllSettings(); } Tip(presets[i].tip); }
        }
        XSlider("Full-volume zone", Ex.loungeFade, 10, 90, "%d%%",
            "How much of the distance is at full volume before voices start to fade out. Default 25%%. Higher = people stay loud for longer and then drop off faster near the edge; lower = a smoother, longer fade.\nOnly changes how loud they are for you.");
        XSlider("Quietest volume at the edge", Ex.loungeEdge, 0, 80, "%d%%",
            "Default 0%% (silent at the edge, as before). Raise it so far-away players stay faintly audible instead of cutting off.\nOnly changes how loud they are for you; it is not sent to anyone.");
        XCheck("Friends are always in range", Ex.loungeFriends,
            "Default OFF. Players you marked as friends (People list) are always heard at full volume, however far away they are.\n"
            "It only affects distance. A player you muted (voice, mute all, muted till...) or blocked stays muted: mutes always win.");
        ImGui::EndDisabled();
        XCheck("Show each player's distance in the player list", Ex.loungeShowDist,
            "Default OFF. Shows a small distance number under each lobby player's ping in the player list (Voice, Effects & Text tab); red when they are outside your distance limit.");
        XCheck("Tell me when a player goes out of / comes into range", Ex.loungeRangePopup,
            "Default OFF. A short top-right note when a lobby player crosses your distance limit (at most one every few seconds). Only while the distance limit is on.");
        HotkeyRow("Turn the distance limit on / off", 18, &Ex.loungeKey, "Unassigned by default. Press to switch 'Limit lobby voice by distance' on or off while you are in the lobby, without opening the menu.");
        if (ImGui::TreeNode("Range preview (who is near me)##lrp")) {
            VoiceChat::LoungeView view; { std::lock_guard lock(VoiceChat::presentationMutex); view = VoiceChat::loungeView; }
            if (!VoiceChat::FreshLounge(view, GetTickCount64())) ImGui::TextDisabled("Only available while you are in the lobby.");
            else {
                const float size = 200 * ImGui::GetFontSize() / 16.0f;
                const ImVec2 p0 = ImGui::GetCursorScreenPos(), c(p0.x + size * .5f, p0.y + size * .5f);
                ImDrawList* dl = ImGui::GetWindowDrawList();
                const double radius = Ex.loungeLimit ? std::clamp(Ex.loungeRadius, 200, 10000) : 10000.0, scaleR = (size * .5f - 6) / radius;
                dl->AddRectFilled(p0, ImVec2(p0.x + size, p0.y + size), IM_COL32(20, 22, 26, 200), 6);
                dl->AddCircle(c, static_cast<float>(radius * scaleR), IM_COL32(120, 200, 150, 200), 48, 1.5f);
                dl->AddCircle(c, static_cast<float>(radius * scaleR * std::clamp(Ex.loungeFade, 10, 90) / 100.0), IM_COL32(120, 200, 150, 80), 48, 1.0f);
                dl->AddCircleFilled(c, 4, IM_COL32(255, 255, 255, 255));
                const VoiceChat::LoungeMemberView* me = nullptr; for (const auto& m : view.members) if (m.self) me = &m;
                for (const auto& m : view.members) {
                    if (m.self || !(m.distance >= 0) || m.distance > radius * 1.4) continue;
                    double dx = me ? m.position.x - me->position.x : 1, dz = me ? m.position.z - me->position.z : 0;
                    const double ang = std::atan2(dz, dx), r = (std::min)(m.distance, radius * 1.4) * scaleR;
                    const ImVec2 q(c.x + static_cast<float>(std::cos(ang) * r), c.y + static_cast<float>(std::sin(ang) * r));
                    dl->AddCircleFilled(q, 4, m.distance <= radius ? IM_COL32(70, 255, 130, 255) : IM_COL32(255, 110, 100, 255));
                }
                ImGui::Dummy(ImVec2(size, size));
                ImGui::TextDisabled("White = you, green = in range, red = out of range. Inner ring = full-volume zone. The direction is approximate; the distance is exact.");
            }
            ImGui::TreePop();
        }
        if (ImGui::Button("Reset##lounge")) { Ex.loungeLimit = false; Ex.loungeRadius = 3000; Ex.loungeFade = 25; Ex.loungeEdge = 0; Ex.loungeFriends = false; Ex.loungeShowDist = false; Ex.loungeRangePopup = false; Ex.loungeKey = 0; ExtrasApplyRuntime(); SaveAllSettings(); }
        Tip("Unlimited lobby voice, default distance and fade settings.");
        ImGui::TextDisabled("Per-player volume, mute and the speaking meter are in the player list on the Voice & Effects tab.");
    }
    if (ImGui::CollapsingHeader("LOBBY VOICE CHECK")) {
        XCheck("Note when other lobby players have the voice mod", Ex.lobbyPopup,
            "After you accept a match from a lobby, shows one short pop-up on the loading screen if other players in that lobby have a voice mod.\n"
            "Their individual states are in the player list (Voice & Effects tab). Nothing is shown for matches outside a lobby. On by default.");
        if (ImGui::Button("Preview##lobbypopup")) Notify("VOICE CHECK", "Other players in the lobby have the voice mod", 5);
        Tip("Shows the pop-up as it appears on the loading screen.");
        ImGui::SameLine();
        if (ImGui::Button("Reset##lobbypopup")) { Ex.lobbyPopup = true; SaveAllSettings(); }
        Tip("Back to the default (on).");
    }
    ImGui::Separator();
    if (ImGui::Button("Reset this tab to defaults##extrastab")) {
        const ExtrasCfg keep = Ex;   // hotkeys on the Voice & Effects tab and the speaking-tile settings (Latency & Diagnostics tab) are not part of this tab
        Ex = ExtrasCfg{};
        Ex.chat = keep.chat; Ex.chatKey = keep.chatKey; Ex.chatX = keep.chatX; Ex.chatY = keep.chatY; Ex.chatFont = keep.chatFont; Ex.chatStyle = keep.chatStyle;
        Ex.chatTransparency = keep.chatTransparency; Ex.chatSeconds = keep.chatSeconds; Ex.chatBorder = keep.chatBorder;
        for (int i = 0; i < 3; ++i) { Ex.chatBg[i] = keep.chatBg[i]; Ex.chatBorderCol[i] = keep.chatBorderCol[i]; Ex.chatTextCol[i] = keep.chatTextCol[i]; }
        Ex.muteSelfKey = keep.muteSelfKey; Ex.muteOppKey = keep.muteOppKey; Ex.muteOthersKey = keep.muteOthersKey; Ex.latencyKey = keep.latencyKey; Ex.textMuteKey = keep.textMuteKey; Ex.textMineKey = keep.textMineKey; Ex.textOthersKey = keep.textOthersKey; Ex.textOppKey = keep.textOppKey; Ex.textMuteReminder = keep.textMuteReminder;
        Ex.chatIdle = keep.chatIdle; Ex.chatNever = keep.chatNever; Ex.chatPrompt = keep.chatPrompt; Ex.chatBlockMode = keep.chatBlockMode; Ex.tileAlways = keep.tileAlways;
        Ex.speakTiles = keep.speakTiles; Ex.speakSelf = keep.speakSelf; Ex.speakX = keep.speakX; Ex.speakY = keep.speakY; Ex.speakSize = keep.speakSize; Ex.lobbyPopup = keep.lobbyPopup;
        CamCopy(Ex, keep);   // camera settings live on the Camera tab
        Ex.gfx = keep.gfx;   // the Graphics page has its own reset buttons
        Ex.mvs = keep.mvs; Ex.mh = keep.mh; Ex.tt = keep.tt;   // the MOVESETS chapter (it was being reset here by mistake), MATCHES & HISTORY and TOURNAMENT & TOOLS have their own reset buttons
        Ex.webMax = keep.webMax; Ex.webRes = keep.webRes; Ex.webFps = keep.webFps; Ex.webSizePct = keep.webSizePct; Ex.webKey = keep.webKey; Ex.blockKM = keep.blockKM; Ex.blockPads = keep.blockPads; Ex.pinHeader = keep.pinHeader; Ex.keyBlockKM = keep.keyBlockKM; Ex.keyBlockPads = keep.keyBlockPads; Ex.keyStreamer = keep.keyStreamer; Ex.keyFull = keep.keyFull; Ex.keySizeUp = keep.keySizeUp; Ex.keySizeDn = keep.keySizeDn; Ex.rememberWin = keep.rememberWin; Ex.winW = keep.winW; Ex.winH = keep.winH; Ex.winX = keep.winX; Ex.winY = keep.winY;   // windows, overlay and update settings have their own reset buttons
        Ex.webHoverKeys = keep.webHoverKeys; Ex.webHoverPads = keep.webHoverPads; Ex.webAutoStart = keep.webAutoStart; Ex.webLayout = keep.webLayout; Ex.webLog = keep.webLog; Ex.webLogDir = keep.webLogDir; Ex.webLayer = keep.webLayer;
        Ex.webProgMode = keep.webProgMode; Ex.progMax = keep.progMax; Ex.webRemember = keep.webRemember; Ex.webLive = keep.webLive; Ex.webKeys = keep.webKeys; Ex.webBar = keep.webBar; Ex.webResize = keep.webResize; Ex.webLogin = keep.webLogin; Ex.webKeyPreset = keep.webKeyPreset; Ex.webBarHold = keep.webBarHold; Ex.webPos = keep.webPos;
        Ex.rememberPage = keep.rememberPage; Ex.rememberSession = keep.rememberSession; Ex.lastPage = keep.lastPage; Ex.lastTab = keep.lastTab; Ex.masterFile = keep.masterFile; Ex.masterZoom = keep.masterZoom;
        Ex.shareAllow = keep.shareAllow; Ex.shareFriendsOnly = keep.shareFriendsOnly; Ex.shareBlocked = keep.shareBlocked; Ex.histDir = keep.histDir; Ex.chatBoxSize = keep.chatBoxSize; Ex.presetOpen = keep.presetOpen; Ex.partGreyMuted = keep.partGreyMuted; Ex.partFit = keep.partFit; Ex.partHidden = keep.partHidden; Ex.updateStartup = keep.updateStartup; Ex.updateBadge = keep.updateBadge; Ex.updateSkip = keep.updateSkip;
        bindingExtra = 0; CloseChat(); ExtrasApplyRuntime(); SaveAllSettings();
    }
    Tip("Puts every option on this tab back to its default (everything off, chat style defaults, hotkey for chat cleared).\nYour saved match history and friends list are not deleted.");
}

static void DrawNetworkTab() {
    DrawTabPresets(4);
    ImGui::TextWrapped("Connection quality tools. All are OFF by default. They test the VOICE link to your opponent (needs the original or Pro voice mod on their side); no addresses are ever shown.");
    ImGui::Spacing();
    if (ImGui::CollapsingHeader("CONNECTION QUALITY PANEL")) {
        static const char* modes[] = {"Off", "Loading screen only", "Whole match"};
        XCombo("Show panel", Ex.netMode, modes, 3,
            "A test of the VOICE connection: ping, jitter and packet loss to your opponent (from Steam's statistics for the voice link).\n"
            "It only works when the opponent has a voice mod (the original or this Pro build); otherwise it says so. It is not a game-netcode test.\n"
            "Off (default): nothing shown. Loading screen only: appears after you accept and disappears after the seconds below,\n"
            "so it does not stay in the way. Whole match: stays on screen, small, for the entire match.\n"
            "Loss is an estimate. Jitter is how much the ping moves between readings.");
        ImGui::BeginDisabled(!Ex.netMode);
        XSlider("Seconds shown (loading screen mode)", Ex.netSeconds, 3, 60, "%d s", "How long the panel stays after you accept. Default 12 seconds.");
        XSlider("Height on screen", Ex.netY, 5, 90, "%d%%", "Vertical position (top = 0%%). Default 14%%, just under the voice icon.");
        XSlider("Left / right", Ex.netX, 0, 100, "%d%%", "Horizontal centre. Default 50%% (middle).");
        ImGui::EndDisabled();
        ImGui::Separator();
        ImGui::TextDisabled("Extra line and notes (all off by default; the small Preview buttons show a sample and change nothing)");
        XCheck("Show a connection grade on the panel", Ex.netGrade,
            "Default OFF. Adds one line to the connection quality panel: EXCELLENT, GOOD, FAIR or POOR, worked out from ping, jitter and loss (the worst of the three decides).\n"
            "Excellent: ping under 60 ms, jitter under 6 ms, loss under 0.5 %. Good: under 100 / 12 / 1.5. Fair: under 150 / 25 / 4. Otherwise Poor. Uses numbers the panel already has.");
        NetPreviewButton("##pvgrade", [] { const auto t = GetTickCount64(); netPreviewUntil = t + 8000; netGradePvUntil = t + 8000; }, "Shows the connection panel with sample values and the grade line for a few seconds, even if the box is not ticked.");
        XCheck("Tell me when the connection gets bad during a match", Ex.netBadPopup,
            "Default OFF. A short top-right note when your opponent's ping or loss stays above the limits of the PRE-MATCH CONNECTION WARNING (below) for about 2 seconds. At most one note every 30 seconds.\n"
            "Needs an opponent with a voice mod (original or Pro). Adds nothing to the network.");
        NetPreviewButton("##pvbad", [] { Notify("BAD CONNECTION", ("Ping 180 ms, loss 7.5 %. Your thresholds: " + std::to_string(Ex.warnPing) + " ms / " + std::to_string(Ex.warnLoss) + " %.").c_str(), 4); }, "Shows the bad-connection note with sample numbers (it uses your thresholds), even if the box is not ticked.");
        XCheck("Show a short summary after each match", Ex.netSummary,
            "Default OFF. When the connection to your opponent ends, one note with the average and worst ping, jitter and loss of that match (and the same line in the network log if it is on).");
        NetPreviewButton("##pvsum", [] { Notify("MATCH CONNECTION", "Ping avg 48 / worst 96 ms. Jitter avg 4 / worst 14 ms. Loss avg 0.3 / worst 1.8 %.", 8); }, "Shows the end-of-match summary with sample numbers, even if the box is not ticked.");
        ImGui::Separator();
        if (ImGui::Button("Preview panel")) netPreviewUntil = GetTickCount64() + 8000;
        Tip("Shows sample values for a few seconds. You can drag it with the left mouse button.");
        ImGui::SameLine();
        if (ImGui::Button("Reset##net")) { const ExtrasCfg d; Ex.netMode = 0; Ex.netSeconds = d.netSeconds; Ex.netX = d.netX; Ex.netY = d.netY; Ex.netGrade = false; Ex.netBadPopup = false; Ex.netSummary = false; SaveAllSettings(); }
        Tip("Panel off, 12 seconds, top-middle, and the grade line, bad-connection note and match summary off.");
    }
    if (ImGui::CollapsingHeader("RELAY / DIRECT INFO")) {
        XCheck("Show whether the connection is direct or relayed", Ex.relayInfo,
            "Adds a line to the panel and the live readout: DIRECT (peer-to-peer) or VIA STEAM RELAY with the relay's data-centre code.\n"
            "The code is Steam's relay location, not your opponent's home. Off by default.");
        if (ImGui::Button("Reset##relay")) { Ex.relayInfo = false; SaveAllSettings(); }
        Tip("Relay line off.");
    }
    LwHeader("PRE-MATCH CONNECTION WARNING (Pro opponents only)");
    if (ImGui::CollapsingHeader("PRE-MATCH CONNECTION WARNING (Pro opponents only)")) {
        XCheckT(227, "Warn about a bad connection before I accept", Ex.preWarn,
            "On the 'Opponent found!' screen, shows a warning under the voice icon if the connection to the opponent looks poor.\n"
            "It uses the same early voice check as the icons, so it ONLY works if the opponent also runs this Pro build with\n"
            "'Show voice status on Opponent found screen' on. Nothing is shown if the connection looks fine. Off by default.");
        ImGui::BeginDisabled(!Ex.preWarn);
        XSlider("Warn above this ping", Ex.warnPing, 40, 400, "%d ms", "Default 120 ms.");
        XSlider("Warn above this packet loss", Ex.warnLoss, 1, 50, "%d %%", "Default 5 %%.");
        ImGui::EndDisabled();
        if (ImGui::Button("Preview warning")) warnPreviewUntil = GetTickCount64() + 6000;
        Tip("Shows a sample warning for a few seconds.");
        ImGui::SameLine();
        if (ImGui::Button("Reset##warn")) { const ExtrasCfg d; Ex.preWarn = false; Ex.warnPing = d.warnPing; Ex.warnLoss = d.warnLoss; SaveAllSettings(); }
        Tip("Warning off, 120 ms, 5 %%.");
    }
    LwHeader("HISTORY GRAPH");
    const bool hgOpen = ImGui::CollapsingHeader("HISTORY GRAPH"); LwBarDot("HISTORY GRAPH");
    if (hgOpen) {
        XCheck("Record ping / jitter / loss history", Ex.netHistory,
            "Keeps the last 2 minutes of readings for the current opponent in memory and draws them below.\n"
            "Nothing is written to disk. Off by default; nothing is collected while it is off.");
        if (ImGui::Button("Clear history")) netSamples.clear();
        Tip("Forgets the readings collected so far.");
        {   // optional log file
            if (const int st = pickState.load(); (st == 2 || st == 3) && pickKind == 11) {
                std::wstring chosen; { std::lock_guard lock(pickMutex); chosen = pickResult; }
                if (st == 2 && !chosen.empty()) { Ex.netLogDir = Utf8(chosen); SaveAllSettings(); netLogStatus = "The network log is now in: " + Utf8(chosen); }
                pickState = 0;
            }
            XCheck("Save a log file of the connection (ping, jitter, loss)", Ex.netLog,
                "Default OFF. Writes one line a second while you are connected to an opponent: ping, jitter, loss in and out, speed, queued bytes and packet counts, plus the route (direct or relay, never an address).\n"
                "Lines are collected in memory and written in the background every few seconds, so the game never waits for the disk. The file is kept to about 6 MB (the old part becomes voice_network_log.old.txt).\n"
                "Nothing is sent over the network by this. Useful to send me when you report lag.");
            LwHere(9, Ex.netLog);
            ImGui::TextDisabled("Small disk write every few seconds, done in the background. Safe on any normal drive; on a very slow or full drive it could cause a brief hitch, so turn it off if you notice one.");
            ImGui::TextDisabled("Log file: %s", Utf8(NetLogPath().wstring()).c_str());
            const bool picking = pickState.load() == 1;
            ImGui::BeginDisabled(picking);
            if (ImGui::Button("Choose folder...##netlog")) PickAsync(11, NetLogDir().wstring());
            ImGui::EndDisabled();
            Tip("Choose the folder the network log file is written to.");
            ImGui::SameLine();
            ImGui::BeginDisabled(Ex.netLogDir.empty());
            if (ImGui::Button("Use default folder##netlog")) { Ex.netLogDir.clear(); SaveAllSettings(); netLogStatus = "The log file is back next to the settings."; }
            ImGui::EndDisabled();
            Tip("Puts the log file back next to your settings file.");
            ImGui::SameLine();
            if (ImGui::Button("Open folder##netlog")) { const auto d = NetLogDir().wstring(); if (!d.empty()) ShellExecuteW(nullptr, L"open", d.c_str(), nullptr, nullptr, SW_SHOWNORMAL); }
            Tip("Opens the folder in Windows Explorer.");
            ImGui::SameLine();
            if (ImGui::Button("Delete log##netlog")) { std::error_code ec; std::filesystem::remove(NetLogPath(), ec); std::filesystem::remove(NetLogDir() / "voice_network_log.old.txt", ec); netLogStatus = "Log files deleted."; }
            Tip("Deletes the log file and its old copy.");
            if (!netLogStatus.empty()) ImGui::TextDisabled("%s", netLogStatus.c_str());
        }
        if (Ex.netHistory) {
            if (netSamples.size() < 2) ImGui::TextDisabled("Waiting for an opponent connection...");
            else {
                std::vector<float> ping, loss, jit;
                for (size_t i = 0; i < netSamples.size(); ++i) {
                    ping.push_back(static_cast<float>(netSamples[i].ping));
                    loss.push_back((std::max)(0.0f, netSamples[i].loss));
                    jit.push_back(i ? std::fabs(static_cast<float>(netSamples[i].ping - netSamples[i - 1].ping)) : 0.0f);
                }
                char overlay[64];
                snprintf(overlay, sizeof(overlay), "Ping %d ms", netSamples.back().ping);
                ImGui::PlotLines("##pg", ping.data(), static_cast<int>(ping.size()), 0, overlay, 0.0f, FLT_MAX, ImVec2(-1, 70));
                snprintf(overlay, sizeof(overlay), "Jitter %.0f ms", NetJitter());
                ImGui::PlotLines("##jg", jit.data(), static_cast<int>(jit.size()), 0, overlay, 0.0f, FLT_MAX, ImVec2(-1, 50));
                snprintf(overlay, sizeof(overlay), "Loss %.1f %%", netSamples.back().loss < 0 ? 0.0f : netSamples.back().loss);
                ImGui::PlotLines("##lg", loss.data(), static_cast<int>(loss.size()), 0, overlay, 0.0f, 100.0f, ImVec2(-1, 50));
            }
        }
        if (Ex.relayInfo) {
            VoiceChat::PeerView peer;
            { std::lock_guard lock(VoiceChat::presentationMutex); peer = VoiceChat::peerView; }
            const auto text = RelayText(peer);
            ImGui::Text("Route: %s", text.empty() ? "unknown (no opponent connected)" : text.c_str());
        }
    }
    ImGui::Separator();
    if (ImGui::Button("Reset this tab to defaults##nettab")) {
        const ExtrasCfg d;
        Ex.netMode = d.netMode; Ex.netSeconds = d.netSeconds; Ex.netX = d.netX; Ex.netY = d.netY;
        Ex.netHistory = d.netHistory; Ex.netLog = d.netLog; Ex.netLogDir = d.netLogDir; Ex.relayInfo = d.relayInfo; Ex.preWarn = d.preWarn; Ex.warnPing = d.warnPing; Ex.warnLoss = d.warnLoss;
        netSamples.clear(); SaveAllSettings();
    }
    Tip("Puts every option on this tab back to its default (everything off).");
}

static void DrawVoiceHotkeys() {
    if (!ImGui::CollapsingHeader("HOTKEYS##voicehk", ImGuiTreeNodeFlags_DefaultOpen)) return;   // a section of its own, open by default, the user can close it
    ImGui::Indent(8.0f);
    ImGui::Text("Menu key: %s", HotkeyName(globals::openMenuKey).c_str());
    Tip("Opens and closes this menu. Default F1.");
    ImGui::SameLine();
    if (ImGui::Button(bindingMenuKey ? "Press a key or Ctrl / Alt / Shift + key (Esc cancels)##hkmenu" : "Change##hkmenu")) { bindingMenuKey = true; bindingMicrophoneKey = false; bindingExtra = 0; }
    ImGui::SameLine();
    if (ImGui::Button("Reset##hkmenu")) { globals::openMenuKey = VK_F1; bindingMenuKey = false; SaveAllSettings(); }
    HotkeyRow("Mute / unmute my microphone", 1, &Ex.muteSelfKey, "Always toggles your microphone mute, even when push-to-talk is on. Not assigned by default. Backspace while assigning clears it.");
    HotkeyRow("Mute / unmute my opponent", 2, &Ex.muteOppKey, "Mutes the current opponent for you (they are not told). Not assigned by default. Backspace while assigning clears it.");
    HotkeyRow("Mute / unmute other lobby players", 4, &Ex.muteOthersKey, "In a lobby or custom room: mutes everybody else for you in one press, press again to unmute them.\nIt never mutes the opponent of the match you are about to play, and players you had already muted stay muted.\nNobody is told. Not assigned by default. Backspace while assigning clears it.");
    ImGui::Unindent(8.0f);
    ImGui::Spacing();
}
