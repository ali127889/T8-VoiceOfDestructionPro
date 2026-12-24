// VISUAL EFFECTS tab of the HIT EFFECTS chapter (v0.68_254): list the game's own effects that start in a fight and change the ones you choose (hide, size, a colour or a number).
// Included INSIDE namespace menu after HitFxUI.h (which holds DrawHitFxMain). No std headers are included here. The engine part is Engine/mods/EffectControl.cpp; the data is in VfxCore.h.
static std::string VfxAgo(uint64_t ms) { const uint64_t now = vfx::NowMs(); const double s = now > ms ? (now - ms) / 1000.0 : 0.0; char b[32]; std::snprintf(b, sizeof b, "%.1f s ago", s); return b; }
static std::string VfxGameStamp();   // defined in UpdWarnUI.h (the game build now, "?" when it is not read yet)
static int UpdCount(int section);    // defined in UpdWarnUI.h
static char vfxAddBuf[120] = "", vfxFilter[80] = "", vfxNameBuf[100] = "", vfxMoveAdd[120] = "";
static const char* kVfxDefColour = "User.Color,Color,Tint,Colour,BaseColor,MainColor,EmissiveColor";
static const char* kVfxDefNumber = "User.Intensity,Intensity,Brightness,Opacity,Alpha";
static bool VfxIsStage(const std::string& n) { return n.size() >= 8 && (n[0] == 'N' || n[0] == 'n') && (n[1] == 'S' || n[1] == 's') && n[2] == '_' && (n[3] == 'E' || n[3] == 'e') && (n[4] == 'F' || n[4] == 'f') && n[5] == '_' && (n[6] == 'E' || n[6] == 'e') && (n[7] == 'N' || n[7] == 'n') && n.size() > 8 && (n[8] == 'V' || n[8] == 'v'); }   // NS_EF_ENV...: the stage's own effects
static vfx::Rule VfxNewRule() { vfx::Rule r; r.colParam = kVfxDefColour; r.numParam = kVfxDefNumber; return r; }
static void VfxAddRule(const std::string& name) {
    if (!vfx::GoodName(name)) return; { std::lock_guard<std::mutex> lk(vfx::mx); if (vfx::cfg.rules.size() >= 200) return; if (!vfx::cfg.rules.count(name)) vfx::cfg.rules[name] = VfxNewRule(); } vfx::Touch(); SaveAllSettings();
}
static bool VfxHasRule(const std::string& name) { std::lock_guard<std::mutex> lk(vfx::mx); return vfx::cfg.rules.count(name) > 0; }
static void VfxEffectButtons(const std::string& name, int uid) {   // Change / copy / details, for one effect in a list
    ImGui::PushID(uid);
    const bool has = VfxHasRule(name);
    ImGui::BeginDisabled(has); if (ImGui::SmallButton(has ? "Already in MY CHANGES" : "Change this one")) VfxAddRule(name); ImGui::EndDisabled();
    Tip("Adds this effect to MY CHANGES below, where you can hide it, stop it, make it bigger or smaller, or give it a colour. To keep it with a move, use 'Make a move from the last mark' in MY MOVES.");
    ImGui::SameLine(); if (ImGui::SmallButton("Copy name")) ImGui::SetClipboardText(name.c_str()); Tip("Copies the effect's name (to send me, or to paste into 'Add by name').");
    ImGui::SameLine(); if (ImGui::SmallButton("Details to log")) { std::lock_guard<std::mutex> lk(vfx::mx); vfx::describeReq = name; } Tip("Writes what the game says about this effect (its type and its settings) to the visual effects log, if the log is ON. Used to find out which colour and number settings it has.");
    ImGui::PopID();
}
// One effect's change line (used by MY CHANGES and inside a move). Returns true when something was edited; 'remove' is set when the user asks to delete the line.
static bool VfxRuleEdit(const std::string& nm, vfx::Rule& r, bool& remove, bool inMove) {
    const vfx::Rule o = r; ImGui::Separator();
    ImGui::Checkbox("##on", &r.on); Tip("This change is active. Untick to switch it off without losing the settings."); ImGui::SameLine(); ImGui::TextUnformatted(nm.c_str());
    Tip("Right-click for more: copy the name, details to the log, switch off, default settings, remove.");
    if (ImGui::BeginPopupContextItem("##vfxrow")) {   // right-click on the name
        if (ImGui::MenuItem("Copy name")) ImGui::SetClipboardText(nm.c_str());
        if (ImGui::MenuItem("Details to log")) { std::lock_guard<std::mutex> lk(vfx::mx); vfx::describeReq = nm; }
        if (ImGui::MenuItem(r.on ? "Switch this change off" : "Switch this change on")) r.on = !r.on;
        if (ImGui::MenuItem("Put its settings back to default (keep the line)")) { const bool was = r.on; r = VfxNewRule(); r.on = was; }
        ImGui::Separator();
        if (ImGui::MenuItem(inMove ? "Remove from this move" : "Remove this line")) remove = true;
        ImGui::EndPopup();
    }
    ImGui::SameLine(); if (ImGui::SmallButton("Remove")) remove = true; Tip(inMove ? "Takes this effect out of the move (it goes back to normal at once)." : "Deletes this line (the effect goes back to normal at once).");
    ImGui::BeginDisabled(!r.on);
    ImGui::Checkbox("Hide it", &r.hide); Tip("The effect is not drawn. If the game draws it again by itself this does not help: use 'Stop it'.");
    ImGui::SameLine(); ImGui::Checkbox("Stop it", &r.kill); Tip("Ends the effect the moment it starts (stronger than 'Hide it'; it starts again the next time the game starts it). Use it for sparks and flashes. Do not use it on effects the game needs to keep (a stage's own effects).");
    ImGui::SameLine(); OvRSlider("Size##sz", &r.scale, 10, 400, 100, "%d%%"); Tip("Makes the effect bigger or smaller. 100% = as the game draws it.");
    ImGui::SameLine(); ImGui::SetNextItemWidth(ImGui::GetFontSize() * 14.0f); { static const char* sd[] = {"For both fighters", "Only fighter 1", "Only fighter 2"}; ImGui::Combo("##side", &r.side, sd, 3); } Tip("Only works when the game ties the effect to a fighter (the lists show '(fighter 1 / 2)' when it does). Most hit sparks belong to the world, not to a fighter: choose 'For both fighters' for them.");
    ImGui::Checkbox("Colour##col", &r.col); Tip("Gives the effect a colour through one of its own colour settings. Every effect names its settings differently and the game does not say which names exist: the names below are tried one after the other (the ones that do not exist do nothing).");
    ImGui::SameLine(); ImGui::ColorEdit4("##colv", r.color, ImGuiColorEditFlags_Float | ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_AlphaBar);
    { char b[200]; std::snprintf(b, sizeof b, "%s", r.colParam.c_str()); ImGui::SameLine(); ImGui::SetNextItemWidth(ImGui::GetFontSize() * 14.0f); if (ImGui::InputText("Colour setting names##cp", b, sizeof b)) r.colParam = b; Tip("One or more names for the effect's colour, separated by commas (up to 12). The list is filled with the usual guesses. When you know the real name (from 'Details to log'), put it first."); }
    ImGui::SameLine(); if (ImGui::SmallButton("R##cpr")) r.colParam = kVfxDefColour; Tip("Puts the list of names back to the usual guesses.");
    ImGui::Checkbox("Number##num", &r.num); Tip("Sets one of the effect's own number settings (strength, brightness, speed ...) to a percentage / 100.");
    { char b[200]; std::snprintf(b, sizeof b, "%s", r.numParam.c_str()); ImGui::SameLine(); ImGui::SetNextItemWidth(ImGui::GetFontSize() * 14.0f); if (ImGui::InputText("Number setting names##np", b, sizeof b)) r.numParam = b; Tip("One or more names for the number, separated by commas (up to 12), for example Intensity, Brightness."); }
    ImGui::SameLine(); OvRSlider("Value##nv", &r.numVal, 0, 1000, 100, "%d%%");
    ImGui::EndDisabled();
    return !(r == o);
}
static std::vector<std::string> VfxLastMarkNames() {   // the effects between the last two marks (when they are at most 15 s apart), otherwise of the 2 seconds before the newest mark (stage effects left out when that tickbox is on), each once
    std::vector<vfx::Ev> ev; { std::lock_guard<std::mutex> lk(vfx::mx); ev.assign(vfx::events.begin(), vfx::events.end()); }
    std::vector<std::string> out; int mark = -1;
    for (int i = static_cast<int>(ev.size()) - 1; i >= 0; --i) if (ev[static_cast<size_t>(i)].name == "---- mark ----") { mark = i; break; }
    if (mark < 0) return out;
    const uint64_t at = ev[static_cast<size_t>(mark)].ms; uint64_t from = at > 2000 ? at - 2000 : 0;   // one mark: the 2 seconds before it
    for (int i = mark - 1; i >= 0; --i) if (ev[static_cast<size_t>(i)].name == "---- mark ----") { if (at - ev[static_cast<size_t>(i)].ms <= 15000) from = ev[static_cast<size_t>(i)].ms; break; }   // two marks at most 15 s apart (mark, do the move, mark again): everything between them
    for (int i = mark - 1; i >= 0; --i) {
        const auto& e = ev[static_cast<size_t>(i)]; if (e.name == "---- mark ----") { if (e.ms <= from) break; continue; } if (e.ms < from) break;
        if (vfx::cfg.hideStage && VfxIsStage(e.name)) continue; if (!vfx::GoodName(e.name)) continue;
        if (std::find(out.begin(), out.end(), e.name) == out.end()) out.push_back(e.name);
    }
    std::reverse(out.begin(), out.end()); return out;
}
static std::string VfxUniqueMoveName(const std::string& want) {   // caller holds mx
    std::string base = vfx::CleanText(want); if (base.empty() || base.find_first_not_of(' ') == std::string::npos) base = "Move"; std::string n = base;
    for (int k = 2;; ++k) { bool used = false; for (const auto& m : vfx::cfg.moves) if (m.name == n) used = true; if (!used) break; n = base + " " + std::to_string(k); }
    return n;
}
// A move needs checking when it was saved for another game build, unless you ignored that for this build or every effect of it was seen running again since the update.
static int VfxMovesNeedCheck(std::vector<std::string>* names) {
    const std::string st = VfxGameStamp(); if (st == "?") return 0; int n = 0; bool changed = false;
    {
        std::lock_guard<std::mutex> lk(vfx::mx);
        for (auto& m : vfx::cfg.moves) {
            if (m.stamp.empty() || m.stamp == "?") { m.stamp = st; changed = true; continue; }
            if (m.stamp == st) continue;
            bool all = !m.rules.empty();
            for (const auto& [en, r] : m.rules) { bool seen = false; for (const auto& [sn, sv] : vfx::stats) { if (sv.starts <= 0) continue; if (en[0] == '*' ? sn.find(en.substr(1)) != std::string::npos : sn == en) { seen = true; break; } } if (!seen) { all = false; break; } }
            if (all) { m.stamp = st; changed = true; continue; }   // every effect of it was seen running again after the update
            if (UpdIgnored("vfxmv:" + m.name + ":" + st)) continue;
            ++n; if (names) names->push_back(m.name);
        }
    }
    if (changed) SaveAllSettings();
    return n;
}
static std::string VfxStampNow() { return VfxGameStamp(); }
static int vfxMoveDelete = -1, vfxMoveRename = -1; static bool vfxOpenName = false, vfxOpenDel = false, vfxOpenRen = false;
static void VfxWholeTick(uint64_t now) {   // the WHOLE GAME switches (hide ALL effects, effect amount): reset at game start unless told to stay, and the timer; looked at about 3 times a second
    static uint64_t next = 0; if (now < next) return; next = now + 300;
    auto& c = vfx::cfg; t8e::Mods* em = t8e::GetMods(); if (!em) return;
    static bool startDone = false, wasActive = false, sawFight = false; static uint64_t since = 0;
    if (!startDone) {   // once, when the engine part has read the saved settings
        if (t8e::LoadsPending()) return;
        startDone = true;
        if (c.wholeAuto != 1 && (em->performance->m_disableEffects.load() || em->graphics->EffectsQuality() >= 0)) { em->performance->m_disableEffects = false; em->graphics->SetEffectsQuality(-1); SaveAllSettings(); }
        return;
    }
    const bool active = em->performance->m_disableEffects.load() || em->graphics->EffectsQuality() >= 0;
    if (active && !wasActive) { since = now; sawFight = false; }
    wasActive = active; if (!active) return;
    if (vfx::FightNow()) sawFight = true;
    const int idx = std::clamp(c.wholeAuto, 0, vfx::kAutoCount - 1); bool off = false;
    if (vfx::kAutoMin[idx] > 0 && now - since > static_cast<uint64_t>(vfx::kAutoMin[idx]) * 60000ull) off = true;
    if (idx == 2 && sawFight && !vfx::FightNow()) off = true;
    if (off) { em->performance->m_disableEffects = false; em->graphics->SetEffectsQuality(-1); wasActive = false; SaveAllSettings(); Notify("EFFECTS", "The whole-game effect switches turned themselves off (your timer).", 4.0); }
}
static void VfxTick() {   // every frame (from the log tick): the timer of the Single effects switch
    auto& c = vfx::cfg; static bool was = false; static bool sawFight = false; static uint64_t lastKeyOn = 0; (void)lastKeyOn;
    VfxWholeTick(vfx::NowMs());
    if (c.on && !was) { vfx::onSince = vfx::NowMs(); sawFight = false; }
    was = c.on; if (!c.on) return;
    if (vfx::FightNow()) sawFight = true;
    const int idx = std::clamp(c.autoOff, 0, vfx::kAutoCount - 1); bool off = false;
    if (vfx::kAutoMin[idx] > 0 && vfx::NowMs() - vfx::onSince.load() > static_cast<uint64_t>(vfx::kAutoMin[idx]) * 60000ull) off = true;
    if (idx == 2 && sawFight && !vfx::FightNow()) off = true;
    if (off) { c.on = false; was = false; vfx::Touch(); SaveAllSettings(); Notify("VISUAL EFFECTS", "Switched off by itself (your timer). Everything was put back.", 4.0); }
}
static void DrawVfxTab() {
    auto& c = vfx::cfg; ImGui::PushID("vfxtab");
    ImGui::TextWrapped("This tab has two separate tools. 1) SINGLE EFFECTS (the tickbox just below, and the sections WATCH, MY MOVES and MY CHANGES): it lists the effects that start while you fight, so you can see their names, then lets you hide, stop, resize or recolour one at a time. It only runs while its tickbox is ON. 2) WHOLE GAME (the bar below the tickbox): hides ALL effects, or sets how rich they are, using the game's own settings, set once, with nothing running. It works with the tickbox OFF. Neither adds anything new to the game.");
    ImGui::Spacing();
    if (ImGui::Checkbox("Single effects ON: watch and change one effect at a time##vfxon", &c.on)) { vfx::Touch(); SaveAllSettings(); } LwTarget(207);
    Tip("Starts the watching and the single-effect changes (WATCH, MY MOVES, MY CHANGES). While it is OFF (the default) nothing is read from or changed in the game by those sections: no background work at all. While it is ON it works in a fight and in warm-up, and everything is put back when you switch it off or the fight ends. The WHOLE GAME bar does not need this tickbox.");
    ImGui::SameLine(); ImGui::SetNextItemWidth(ImGui::GetFontSize() * 21.0f);
    if (ImGui::BeginCombo("##vfxauto", (std::string(vfx::kAutoLabel[std::clamp(c.autoOff, 0, vfx::kAutoCount - 1)]) + (c.autoOff == 0 ? " (default)" : "")).c_str())) {
        for (int i = 0; i < vfx::kAutoCount; ++i) if (ImGui::Selectable((std::string(vfx::kAutoLabel[i]) + (i == 0 ? " (default)" : "")).c_str(), i == c.autoOff)) { c.autoOff = i; vfx::onSince = vfx::NowMs(); SaveAllSettings(); }
        ImGui::EndCombo(); }
    Tip("When the Single effects switch turns itself off.\n- Turn off when the game restarts (default): it always starts OFF with the game.\n- Stay on, also after a restart: it comes back ON by itself.\n- Turn off when this fight or warm-up ends.\n- Turn off after 2 minutes ... 4 hours: counted from the moment you switch it on.\nYour saved moves and changes are never deleted by this; only the switch goes off.");
    ImGui::SameLine(); if (GfxResetButton("R##vfxautor", "Back to the default: turn off when the game restarts.")) { c.autoOff = 0; SaveAllSettings(); }
    HotkeyRow("Key: single effects on / off", 364, &c.key[0], "Unassigned by default. The same switch as the tickbox above. Works at any time and shows a short note. Hold Ctrl, Alt or Shift while pressing the key to include it.");
    { std::string st; { std::lock_guard<std::mutex> lk(vfx::mx); st = vfx::status; }
      ImGui::TextDisabled("Right now: %s. %s", c.on ? "ON" : "OFF", c.on ? st.c_str() : "Tick the box to start.");
      if (c.on) {
          const int idx = std::clamp(c.autoOff, 0, vfx::kAutoCount - 1);
          if (vfx::kAutoMin[idx] > 0) { const uint64_t el = (vfx::NowMs() - vfx::onSince.load()) / 1000, tot = static_cast<uint64_t>(vfx::kAutoMin[idx]) * 60; const uint64_t left = tot > el ? tot - el : 0; ImGui::TextDisabled("Switches itself off in %llu min %02llu s.", static_cast<unsigned long long>(left / 60), static_cast<unsigned long long>(left % 60)); }
          const double ms = vfx::costUs100.load() / 100000.0;
          ImGui::TextDisabled("Cost while it works: about %.2f ms per frame (measured now; it adds no input delay, it only asks the game about its effects). OFF costs nothing.", ms);
          Tip("The log file itself costs almost nothing (one short text line per effect start, it stops at 2 MB). What costs a little is the watching: a few hundred small questions per frame. 'List the effects I see' OFF makes it cheaper when you only want your changes to work.");
      } }
    if (c.on && !vfx::engineOk.load()) ImGui::TextColored(ImVec4(1.0f, 0.75f, 0.3f, 1.0f), "The game's engine part is not ready yet (it starts with the game; see FPS & ENGINE > the status line). Nothing happens until it is.");
    ImGui::TextDisabled("Not for the main menu: it works while a fight or the warm-up is running.");
    ImGui::Spacing();
    {   // saved moves that were made for an older game build: closed by default, amber
        std::vector<std::string> need; const int nn = VfxMovesNeedCheck(&need);
        if (nn > 0) {
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.75f, 0.3f, 1.0f));
            const std::string hdr = "! MOVES THAT NEED CHECKING (" + std::to_string(nn) + ") - the game was updated###vfxneed";
            const bool open = ImGui::CollapsingHeader(hdr.c_str()); ImGui::PopStyleColor();
            Tip("These saved moves were made for an older game version. An update can rename or change effects. Play the move once with the Single effects switch on: when every effect of it shows up again, the warning goes away by itself. Or press 'It is fine' / 'Ignore'.");
            if (open) {
                const std::string st = VfxStampNow();
                for (size_t i = 0; i < need.size(); ++i) {
                    ImGui::PushID(static_cast<int>(i) + 900000); ImGui::TextColored(ImVec4(1.0f, 0.75f, 0.3f, 1.0f), "%s", need[i].c_str());
                    ImGui::SameLine(); if (ImGui::SmallButton("It is fine")) { std::lock_guard<std::mutex> lk(vfx::mx); for (auto& m : c.moves) if (m.name == need[i]) m.stamp = st; SaveAllSettings(); }
                    Tip("You checked it: it is marked as made for this game version.");
                    ImGui::SameLine(); if (ImGui::SmallButton("Ignore for this game version")) { UpdIgnore("vfxmv:" + need[i] + ":" + st); SaveAllSettings(); }
                    Tip("Hides the warning for this move until the next game update. Nothing is changed.");
                    ImGui::SameLine(); if (ImGui::SmallButton("Switch it off")) { { std::lock_guard<std::mutex> lk(vfx::mx); for (auto& m : c.moves) if (m.name == need[i]) m.on = false; } vfx::Touch(); SaveAllSettings(); }
                    Tip("Keeps the move but stops it from changing anything.");
                    ImGui::SameLine(); if (ImGui::SmallButton("Delete")) { for (size_t k = 0; k < c.moves.size(); ++k) if (c.moves[k].name == need[i]) vfxMoveDelete = static_cast<int>(k); vfxOpenDel = true; }
                    Tip("Deletes the move (you are asked first).");
                    ImGui::PopID();
                }
            }
        }
    }
    { const bool hdrOpen = ImGui::CollapsingHeader("WHOLE GAME / Hide or reduce ALL effects (nothing runs in the background)##vfxwhole"); Tip("Two blunt settings that act on ALL effects at once: hide them all, or make them richer or poorer. They use the game's own settings, set once, so nothing runs while you fight. They do not need the Single effects tickbox.");
    if (hdrOpen) {
        t8e::Mods* em = t8e::GetMods();
        if (!em) ImGui::TextDisabled("The engine part is not ready yet.");
        else {
            ImGui::TextWrapped("These two use the game's own settings. They are set once, so they cost nothing during a match, and they work without the Single effects switch above.");
            auto& p = *em->performance; auto& g = *em->graphics;
            bool hideAll = p.m_disableEffects.load();
            if (ImGui::Checkbox("Hide ALL particles and effects##vfxhideall", &hideAll)) { p.m_disableEffects = hideAll; SaveAllSettings(); }
            Tip("ON: hits, sparks, smoke and other particles are not drawn during a fight. OFF: drawn again at once. The same switch as 'Hide all particles and effects' in FPS & ENGINE > PERFORMANCE TWEAKS. Default OFF.");
            ImGui::SameLine(); if (GfxResetButton("R##vfxhideallr", "Back to OFF.")) { p.m_disableEffects = false; SaveAllSettings(); }
            static const char* const q[] = {"Game default", "Low", "Medium", "High", "Epic", "Cinematic"};
            int cur = g.EffectsQuality() + 1; ImGui::SetNextItemWidth(ImGui::GetFontSize() * 14.0f);
            if (ImGui::BeginCombo("Effect amount (the game's effect quality)##vfxq", q[std::clamp(cur, 0, 5)])) { for (int i = 0; i < 6; ++i) if (ImGui::Selectable(q[i], i == cur)) { g.SetEffectsQuality(i - 1); SaveAllSettings(); } ImGui::EndCombo(); }
            Tip("How rich the game's effects are drawn: Low = fewer, simpler particles, up to Cinematic = the most. It is the game's own effect quality level, set once and again at every fight start. New effects use it; one that is already running keeps what it had. How much changes depends on each effect, some may look the same. 'Game default' = this mod does not touch it (going back to it takes effect after the next game start). Default: Game default.");
            ImGui::SameLine(); if (GfxResetButton("R##vfxqr", "Back to 'Game default' (takes effect after the next game start).")) { g.SetEffectsQuality(-1); SaveAllSettings(); }
            ImGui::SetNextItemWidth(ImGui::GetFontSize() * 21.0f);
            if (ImGui::BeginCombo("How long these two stay on##vfxwholeauto", (std::string(vfx::kAutoLabel[std::clamp(c.wholeAuto, 0, vfx::kAutoCount - 1)]) + (c.wholeAuto == 1 ? " (default)" : "")).c_str())) {
                for (int i = 0; i < vfx::kAutoCount; ++i) if (ImGui::Selectable((std::string(vfx::kAutoLabel[i]) + (i == 1 ? " (default)" : "")).c_str(), i == c.wholeAuto)) { c.wholeAuto = i; SaveAllSettings(); }
                ImGui::EndCombo(); }
            Tip("When 'Hide ALL particles and effects' and 'Effect amount' turn themselves back off.\n- Turn off when the game restarts: they are off again the next time the game starts.\n- Stay on, also after a restart (default): they keep what you chose.\n- Turn off when this fight or warm-up ends.\n- Turn off after 2 minutes ... 4 hours: counted from the moment one of them is switched on.\nChecked a few times a second, nothing else runs.");
            ImGui::SameLine(); if (GfxResetButton("R##vfxwholeautor", "Back to the default: stay on, also after a restart.")) { c.wholeAuto = 1; SaveAllSettings(); }
            HotkeyRow("Key: hide ALL effects on / off", 366, &c.key[2], "Unassigned by default. The same switch as 'Hide ALL particles and effects'. Works at any time and shows a short note. Hold Ctrl, Alt or Shift while pressing the key to include it.");
            ImGui::TextWrapped("QUICK LOOKS for the hit sparks (these need the Single effects switch above to be ON; they add lines to MY CHANGES that you can edit or remove):");
            struct Look { const char* label; int scale; bool hide; const char* tip; };
            static const Look looks[] = {
                {"Hit sparks x2", 200, false, "Makes the hit sparks twice as big."}, {"Hit sparks x4 (huge)", 400, false, "Makes the hit sparks four times as big, the largest size there is."},
                {"Hit sparks small (x0.4)", 40, false, "Makes the hit sparks much smaller."}, {"Hide hit sparks", 100, true, "Hides the hit sparks and flashes."} };
            static const char* const family[] = { "*cmnhit", "*critical", "*wallhit", "*guardsp", "*zonehit", "*tornadohit", "*downblast" };
            for (size_t li = 0; li < 4; ++li) {
                if (li) ImGui::SameLine();
                if (ImGui::SmallButton((std::string(looks[li].label) + "##vfxlook" + std::to_string(li)).c_str())) {
                    { std::lock_guard<std::mutex> lk(vfx::mx); for (const char* f : family) { vfx::Rule r = VfxNewRule(); r.scale = looks[li].scale; r.hide = looks[li].hide; c.rules[f] = r; } }
                    vfx::Touch(); SaveAllSettings(); }
                Tip((std::string(looks[li].tip) + " It covers the hit, counter-hit, wall, guard, zone and tornado hit effects by name. It writes " + std::to_string(sizeof family / sizeof family[0]) + " lines into MY CHANGES.").c_str());
            }
            ImGui::SameLine(); if (ImGui::SmallButton("Hit sparks normal again##vfxlooknorm")) { { std::lock_guard<std::mutex> lk(vfx::mx); for (const char* f : family) c.rules.erase(f); } vfx::Touch(); SaveAllSettings(); }
            Tip("Removes those lines from MY CHANGES, so the hit sparks are drawn as the game draws them.");
        }
    } }
    { const bool hdrOpen = ImGui::CollapsingHeader("WATCH / Which effects start, and when##vfxwatch", ImGuiTreeNodeFlags_DefaultOpen); Tip("Finding the NAME of an effect. While the Single effects tickbox is ON, every effect that starts in a fight is listed here with the time it started. Mark a moment before and after a move to see which effects belong to that move.");
    if (hdrOpen) {
        if (ImGui::Checkbox("List the effects I see##vfxdisc", &c.discover)) { vfx::Touch(); SaveAllSettings(); }
        Tip("ON (default, but only while the Single effects switch is on): every effect that starts is written into the lists below. It asks the game a few hundred small questions per frame, so turn it OFF when you only want your changes to work.");
        ImGui::SameLine(); if (ImGui::Checkbox("Leave out the stage's own effects##vfxstage", &c.hideStage)) SaveAllSettings();
        Tip("ON (default): effects whose name starts with NS_EF_ENV (fire, smoke and confetti that belong to the stage) are not shown in the lists and not used for 'Make a move'. They are still counted and still written to the log.");
        ImGui::TextWrapped("How to find the name of an effect:");
        ImGui::TextWrapped("Best way (the move is cut out on its own):\n1. Tick 'Visual effects ON' above and start a fight or the warm-up.\n2. Press 'Mark this moment' (or its key) BEFORE the move. It puts one line '---- you marked here ----' in the list. It does not keep running: the time next to it only says how long ago you pressed it.\n3. Do the move (for example an electric wavedash).\n4. Press 'Mark this moment' again right after it.\n5. Open this menu: the effects between the two marks are the ones of your move. Press 'Change this one' on the likely names, or press 'Make a move from the last mark' in MY MOVES to keep all of them together (it uses everything between the two marks, when they are at most 15 seconds apart).\nWith only ONE mark (pressed right after a move) the effects of the 2 seconds before it are used.");
        if (ImGui::Button("Mark this moment##vfxmark")) { if (c.on) vfx::markReq = true; }
        Tip("One press = one bookmark. It puts a line in the list and the log, with the effects that started in the last 2 seconds. Only works while the Single effects switch is ON. Press it again after the next move for a new bookmark.");
        ImGui::SameLine(); HotkeyRow("Key: mark this moment", 365, &c.key[1], "Unassigned by default. Press it right after the move; you do not need to open the menu. Hold Ctrl, Alt or Shift while pressing the key to include it.");
        ImGui::SameLine(); if (ImGui::SmallButton("Survey other effect types (to log)##vfxsurvey")) { if (c.on) vfx::surveyReq = true; }
        Tip("Writes to the log how many effect objects of other kinds exist right now (old-style particle systems, decals, interface effects, post-process) with a few names. Use it when changing an effect from the list shows nothing on screen: it shows whether the effect you see is made in another way. Needs the Single effects switch ON, the log ON and a fight or warm-up running. It looks through the game's objects once, so there can be one short stutter when you press it.");
        bool hasTest; { std::lock_guard<std::mutex> lk(vfx::mx); hasTest = c.rules.count("*ef_") > 0; }
        if (!hasTest) {
            ImGui::SameLine(); if (ImGui::SmallButton("Test: hide every effect##vfxtestall")) { if (vfx::GoodName("*ef_")) { { std::lock_guard<std::mutex> lk(vfx::mx); vfx::Rule r = VfxNewRule(); r.hide = true; c.rules["*ef_"] = r; } vfx::Touch(); SaveAllSettings(); } }
            Tip("Adds one line to MY CHANGES, '*ef_', which hides EVERY effect whose name contains 'ef_' (nearly all of the game's own). A quick test: if the spark you want still shows with everything hidden, it is not one of the effects in this list. This button then turns into 'Undo the test: show every effect'. Stage fire and smoke disappear while it is on.");
        } else {
            ImGui::SameLine(); if (ImGui::SmallButton("Undo the test: show every effect##vfxtestundo")) { { std::lock_guard<std::mutex> lk(vfx::mx); c.rules.erase("*ef_"); } vfx::Touch(); SaveAllSettings(); }
            Tip("Removes the '*ef_' line from MY CHANGES, so every effect is drawn again at once. Your other changes are not touched.");
        }
        ImGui::SameLine(); if (ImGui::SmallButton("Show everything again##vfxshowwatch")) { { std::lock_guard<std::mutex> lk(vfx::mx); c.rules.erase("*ef_"); for (auto& kv : c.rules) { kv.second.hide = false; kv.second.kill = false; } } vfx::Touch(); SaveAllSettings(); }
        Tip("Brings back every effect you hid or stopped with the loose lines in MY CHANGES (the lines stay, colours and sizes are kept; the test line is removed). Saved moves have 'Show all its effects again' in their right-click menu.");
        ImGui::SameLine(); if (ImGui::SmallButton("Clear the lists##vfxclr")) { std::lock_guard<std::mutex> lk(vfx::mx); vfx::stats.clear(); vfx::events.clear(); } Tip("Empties the two lists (your changes and moves are kept). Do it before a test so that only the new effects show.");
        ImGui::Spacing(); ImGui::TextUnformatted("LATEST EFFECTS (newest first)");
        std::vector<vfx::Ev> ev; { std::lock_guard<std::mutex> lk(vfx::mx); ev.assign(vfx::events.begin(), vfx::events.end()); }
        struct Row { vfx::Ev e; int n = 1; }; std::vector<Row> rows;
        for (int i = static_cast<int>(ev.size()) - 1; i >= 0 && rows.size() < 60; --i) {
            const auto& e = ev[static_cast<size_t>(i)]; if (e.name != "---- mark ----" && c.hideStage && VfxIsStage(e.name)) continue;
            if (!rows.empty() && rows.back().e.name == e.name && e.name != "---- mark ----" && rows.back().e.ms - e.ms < 500) { ++rows.back().n; continue; }   // the same effect several times at once: one line with a count
            rows.push_back({ e, 1 });
        }
        if (rows.empty()) ImGui::TextDisabled("Nothing yet.");
        else if (ImGui::BeginChild("##vfxlatest", ImVec2(0, ImGui::GetFontSize() * 13.0f), true, ImGuiWindowFlags_HorizontalScrollbar)) {
            for (size_t i = 0; i < rows.size(); ++i) {
                const auto& e = rows[i].e; ImGui::PushID(static_cast<int>(i));
                if (e.name == "---- mark ----") { ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f), "---- you marked here ---- (pressed %s)", VfxAgo(e.ms).c_str()); ImGui::PopID(); continue; }
                ImGui::TextDisabled("%s", VfxAgo(e.ms).c_str()); ImGui::SameLine(); ImGui::TextUnformatted(e.name.c_str());
                if (rows[i].n > 1) { ImGui::SameLine(); ImGui::TextDisabled("x%d", rows[i].n); }
                if (e.side >= 0) { ImGui::SameLine(); ImGui::TextDisabled("(fighter %d)", e.side + 1); }
                ImGui::SameLine(); VfxEffectButtons(e.name, 100000 + static_cast<int>(i));
                ImGui::PopID();
            }
        }
        if (!rows.empty()) ImGui::EndChild();
        ImGui::Spacing(); ImGui::TextUnformatted("ALL EFFECTS SEEN (most often first)");
        ImGui::SetNextItemWidth(ImGui::GetFontSize() * 18.0f); ImGui::InputText("Search##vfxfil", vfxFilter, sizeof vfxFilter); Tip("Shows only the effects whose name contains these letters.");
        std::vector<std::pair<std::string, vfx::Stat>> all; { std::lock_guard<std::mutex> lk(vfx::mx); all.assign(vfx::stats.begin(), vfx::stats.end()); }
        std::sort(all.begin(), all.end(), [](const auto& a, const auto& b) { return a.second.starts != b.second.starts ? a.second.starts > b.second.starts : a.first < b.first; });
        std::string flt = vfxFilter; std::transform(flt.begin(), flt.end(), flt.begin(), [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
        if (all.empty()) ImGui::TextDisabled("Nothing yet.");
        else if (ImGui::BeginChild("##vfxall", ImVec2(0, ImGui::GetFontSize() * 14.0f), true, ImGuiWindowFlags_HorizontalScrollbar)) {
            int shown = 0;
            for (size_t i = 0; i < all.size() && shown < 300; ++i) {
                if (c.hideStage && VfxIsStage(all[i].first)) continue;
                std::string low = all[i].first; std::transform(low.begin(), low.end(), low.begin(), [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
                if (!flt.empty() && low.find(flt) == std::string::npos) continue; ++shown;
                const auto& st = all[i].second; ImGui::PushID(static_cast<int>(i) + 200000);
                ImGui::TextUnformatted(all[i].first.c_str()); ImGui::SameLine(); ImGui::TextDisabled("started %d x, running now %d, %d part(s), last %s", st.starts, st.active, st.total, st.lastMs ? VfxAgo(st.lastMs).c_str() : "never");
                ImGui::SameLine(); VfxEffectButtons(all[i].first, static_cast<int>(i) + 300000);
                ImGui::PopID();
            }
        }
        if (!all.empty()) ImGui::EndChild();
        ImGui::TextDisabled("Effects need to start once before they are listed.");
    } }
    { const bool hdrOpen = ImGui::CollapsingHeader("MY MOVES / Saved moves, each with its own effect changes##vfxmoves", ImGuiTreeNodeFlags_DefaultOpen); Tip("Saved moves. A move keeps together the effects of one thing you did (for example one kick) with the change you chose for each, so you can switch the whole move on or off. Right-click a move for more choices.");
    if (hdrOpen) {
        ImGui::TextWrapped("A move keeps together the effects of one thing you did (for example 'Reina f,df4'), with the changes you chose for each. Saved with your settings, so it is still there next time. A move works whenever its tickbox is on and the Single effects switch is on. If the game gets an update, moves made for the old version are shown in amber at the top, so you know to check them. Right-click a move for more options.");
        const std::vector<std::string> mk = VfxLastMarkNames();
        ImGui::BeginDisabled(mk.empty());
        if (ImGui::Button("Make a move from the last mark##vfxmkmove")) { std::snprintf(vfxNameBuf, sizeof vfxNameBuf, "Move %d", static_cast<int>(c.moves.size()) + 1); vfxOpenName = true; }
        ImGui::EndDisabled();
        Tip(mk.empty() ? "First press 'Mark this moment' right after a move (the effects of the last 2 seconds before the mark are used)." : "Takes the effects of the 2 seconds before your newest mark and saves them as a move. You can then choose what happens to each of them, and remove the ones you do not want.");
        ImGui::SameLine(); ImGui::BeginDisabled(c.moves.size() >= 60);
        if (ImGui::Button("New empty move##vfxnewmove")) { std::snprintf(vfxNameBuf, sizeof vfxNameBuf, "Move %d", static_cast<int>(c.moves.size()) + 1); vfxOpenName = true; vfxMoveRename = -2; }
        ImGui::EndDisabled(); Tip("Makes a move with no effects in it; add effects by name inside it.");
        if (!mk.empty()) ImGui::TextDisabled("The last mark has %d effect(s) (stage effects left out when that tickbox is on).", static_cast<int>(mk.size()));
        if (c.moves.empty()) ImGui::TextDisabled("No saved moves yet.");
        std::string flagged; { std::vector<std::string> nd; VfxMovesNeedCheck(&nd); for (auto& n : nd) flagged += "|" + n + "|"; }
        std::string stamp = VfxStampNow(); int removeMove = -1;
        for (size_t mi = 0; mi < c.moves.size(); ++mi) {
            vfx::Move mv; { std::lock_guard<std::mutex> lk(vfx::mx); if (mi >= c.moves.size()) break; mv = c.moves[mi]; }
            const bool oldMv = flagged.find("|" + mv.name + "|") != std::string::npos;
            ImGui::PushID(static_cast<int>(mi) + 700000); bool onv = mv.on; bool edited = false;
            if (ImGui::Checkbox("##mon", &onv)) { mv.on = onv; edited = true; } Tip("This move is active. Untick to switch all its changes off without losing them.");
            ImGui::SameLine();
            if (oldMv) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.75f, 0.3f, 1.0f));
            const std::string label = std::string(oldMv ? "! " : "") + mv.name + "  (" + std::to_string(mv.rules.size()) + " effect" + (mv.rules.size() == 1 ? "" : "s") + ")###mv" + std::to_string(mi);
            const bool open = ImGui::TreeNodeEx(label.c_str(), ImGuiTreeNodeFlags_SpanAvailWidth);
            if (oldMv) ImGui::PopStyleColor();
            Tip("Click to open. Right-click for: rename, switch off, duplicate, add the last mark's effects, copy names, mark as checked, ignore the update warning, delete.");
            if (ImGui::BeginPopupContextItem("##mvctx")) {
                if (ImGui::MenuItem("Rename...")) { std::snprintf(vfxNameBuf, sizeof vfxNameBuf, "%s", mv.name.c_str()); vfxMoveRename = static_cast<int>(mi); vfxOpenRen = true; }
                if (ImGui::MenuItem(mv.on ? "Switch it off" : "Switch it on")) { mv.on = !mv.on; edited = true; }
                if (ImGui::MenuItem("Duplicate")) { std::lock_guard<std::mutex> lk(vfx::mx); if (c.moves.size() < 60) { vfx::Move d = mv; d.name = VfxUniqueMoveName(mv.name + " copy"); c.moves.push_back(d); } }
                ImGui::BeginDisabled(mk.empty()); if (ImGui::MenuItem("Add the effects of the last mark")) { for (const auto& n : mk) if (!mv.rules.count(n) && mv.rules.size() < 60) mv.rules[n] = VfxNewRule(); edited = true; } ImGui::EndDisabled();
                if (ImGui::MenuItem("Show all its effects again")) { for (auto& kv : mv.rules) { kv.second.hide = false; kv.second.kill = false; } edited = true; }
                if (ImGui::MenuItem("Copy the effect names")) { std::string t; for (const auto& kv : mv.rules) t += kv.first + "\n"; ImGui::SetClipboardText(t.c_str()); }
                if (ImGui::MenuItem("Mark as checked for this game version")) { mv.stamp = stamp; edited = true; }
                ImGui::BeginDisabled(!oldMv); if (ImGui::MenuItem("Ignore the update warning for this version")) { UpdIgnore("vfxmv:" + mv.name + ":" + stamp); SaveAllSettings(); } ImGui::EndDisabled();
                ImGui::Separator();
                if (ImGui::MenuItem("Delete...")) { vfxMoveDelete = static_cast<int>(mi); vfxOpenDel = true; }
                ImGui::EndPopup();
            }
            if (oldMv) { ImGui::SameLine(); ImGui::TextColored(ImVec4(1.0f, 0.75f, 0.3f, 1.0f), "made for an older game version"); }
            if (open) {
                { char nb[100]; std::snprintf(nb, sizeof nb, "%s", mv.note.c_str()); ImGui::SetNextItemWidth(ImGui::GetFontSize() * 26.0f); if (ImGui::InputText("Note##mnote", nb, sizeof nb)) { mv.note = vfx::CleanText(nb); edited = true; } Tip("A note for yourself (for example the character and the buttons)."); }
                ImGui::TextDisabled("Made for game version: %s", mv.stamp.empty() ? "?" : mv.stamp.c_str());
                std::string rem;
                for (auto it = mv.rules.begin(); it != mv.rules.end(); ++it) {
                    bool rm = false; vfx::Rule r = it->second; ImGui::PushID(it->first.c_str());
                    if (VfxRuleEdit(it->first, r, rm, true)) { it->second = r; edited = true; }
                    if (rm) rem = it->first; ImGui::PopID();
                }
                if (!rem.empty()) { mv.rules.erase(rem); edited = true; }
                ImGui::SetNextItemWidth(ImGui::GetFontSize() * 22.0f); ImGui::InputText("##mvadd", vfxMoveAdd, sizeof vfxMoveAdd); ImGui::SameLine();
                if (ImGui::SmallButton("Add effect by name##mvaddb")) { const std::string n = vfxMoveAdd; if (vfx::GoodName(n) && mv.rules.size() < 60 && !mv.rules.count(n)) { mv.rules[n] = VfxNewRule(); edited = true; } vfxMoveAdd[0] = 0; }
                Tip("Type an effect's name exactly as in the lists, or start with * to match every effect that contains the rest.");
                ImGui::TreePop();
            }
            if (edited) { { std::lock_guard<std::mutex> lk(vfx::mx); if (mi < c.moves.size()) c.moves[mi] = mv; } vfx::Touch(); SaveAllSettings(); }
            ImGui::PopID();
        }
        (void)removeMove;
    } }
    { const bool hdrOpen = ImGui::CollapsingHeader("MY CHANGES / Loose changes, not part of a move##vfxmy", ImGuiTreeNodeFlags_DefaultOpen); Tip("Loose changes that are not part of a move: one line per effect, where you tick what should happen to it (hide it, stop it, resize it, recolour it). Everything is put back when you untick it, remove the line or turn the Single effects tickbox off.");
    if (hdrOpen) {
        ImGui::TextWrapped("Each line is one effect (by its name). Tick what should happen to it. Everything is put back by itself when you untick it, remove the line or turn the Single effects switch off. To change a whole family at once, start the name with a star: *Spark changes every effect that has 'Spark' in its name. Right-click a name for more.");
        ImGui::SetNextItemWidth(ImGui::GetFontSize() * 24.0f); ImGui::InputText("##vfxadd", vfxAddBuf, sizeof vfxAddBuf); ImGui::SameLine();
        if (ImGui::SmallButton("Add by name##vfxaddb")) { VfxAddRule(vfxAddBuf); vfxAddBuf[0] = 0; } Tip("Type the effect's name exactly as it is in the lists (use 'Copy name' there), or start with * to match every effect that contains the rest.");
        std::vector<std::string> names; { std::lock_guard<std::mutex> lk(vfx::mx); for (const auto& kv : vfx::cfg.rules) names.push_back(kv.first); }
        if (names.empty()) ImGui::TextDisabled("No changes yet. Press 'Change this one' on an effect in the lists above.");
        std::string removeName;
        for (size_t i = 0; i < names.size(); ++i) {
            const std::string& nm = names[i]; vfx::Rule r; { std::lock_guard<std::mutex> lk(vfx::mx); auto it = vfx::cfg.rules.find(nm); if (it == vfx::cfg.rules.end()) continue; r = it->second; }
            ImGui::PushID(static_cast<int>(i) + 400000); bool rm = false;
            if (VfxRuleEdit(nm, r, rm, false)) { { std::lock_guard<std::mutex> lk(vfx::mx); auto it = vfx::cfg.rules.find(nm); if (it != vfx::cfg.rules.end()) it->second = r; } vfx::Touch(); SaveAllSettings(); }
            if (rm) removeName = nm;
            ImGui::PopID();
        }
        if (!removeName.empty()) { { std::lock_guard<std::mutex> lk(vfx::mx); vfx::cfg.rules.erase(removeName); } vfx::Touch(); SaveAllSettings(); }
        if (!names.empty()) { ImGui::Separator(); if (ImGui::SmallButton("Show everything again##vfxshowagain")) { { std::lock_guard<std::mutex> lk(vfx::mx); for (auto& kv : vfx::cfg.rules) { kv.second.hide = false; kv.second.kill = false; } } vfx::Touch(); SaveAllSettings(); } Tip("Unticks 'Hide it' and 'Stop it' on every loose line at once, so all the effects are drawn again. The lines stay (so you can tick them again later), colours and sizes are not touched. For a saved move, use the right-click menu of the move."); ImGui::SameLine(); if (GfxResetButton("Remove all my changes##vfxrmall", "Deletes every loose line above (the moves are not touched). The effects go back to normal.")) { vfx::ResetRules(); SaveAllSettings(); } }
    } }
    // the name / rename / delete pop-ups of the moves
    if (vfxOpenName) { ImGui::OpenPopup("Name the move##vfxnm"); vfxOpenName = false; }
    if (vfxOpenRen) { ImGui::OpenPopup("Rename the move##vfxrn"); vfxOpenRen = false; }
    if (vfxOpenDel) { ImGui::OpenPopup("Delete the move?##vfxdl"); vfxOpenDel = false; }
    if (ImGui::BeginPopupModal("Name the move##vfxnm", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextUnformatted("A name for this move, for example: Reina f,df4");
        ImGui::SetNextItemWidth(ImGui::GetFontSize() * 24.0f); ImGui::InputText("##mvn", vfxNameBuf, sizeof vfxNameBuf);
        if (ImGui::Button("Save##mvnok")) {
            const bool fromMark = vfxMoveRename != -2; const std::vector<std::string> mk = VfxLastMarkNames();
            { std::lock_guard<std::mutex> lk(vfx::mx);
              if (c.moves.size() < 60) { vfx::Move m; m.name = VfxUniqueMoveName(vfxNameBuf); m.stamp = VfxStampNow(); if (fromMark) for (const auto& n : mk) if (m.rules.size() < 60) m.rules[n] = VfxNewRule(); c.moves.push_back(m); } }
            vfxMoveRename = -1; vfx::Touch(); SaveAllSettings(); ImGui::CloseCurrentPopup(); }
        ImGui::SameLine(); if (ImGui::Button("Cancel##mvnc")) { vfxMoveRename = -1; ImGui::CloseCurrentPopup(); }
        ImGui::EndPopup();
    }
    if (ImGui::BeginPopupModal("Rename the move##vfxrn", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::SetNextItemWidth(ImGui::GetFontSize() * 24.0f); ImGui::InputText("##mvr", vfxNameBuf, sizeof vfxNameBuf);
        if (ImGui::Button("OK##mvrok")) { if (vfxMoveRename >= 0) { std::lock_guard<std::mutex> lk(vfx::mx); if (vfxMoveRename < static_cast<int>(c.moves.size())) { c.moves[static_cast<size_t>(vfxMoveRename)].name = "\x01"; c.moves[static_cast<size_t>(vfxMoveRename)].name = VfxUniqueMoveName(vfxNameBuf); } } vfxMoveRename = -1; SaveAllSettings(); ImGui::CloseCurrentPopup(); }
        ImGui::SameLine(); if (ImGui::Button("Cancel##mvrc")) { vfxMoveRename = -1; ImGui::CloseCurrentPopup(); }
        ImGui::EndPopup();
    }
    if (ImGui::BeginPopupModal("Delete the move?##vfxdl", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        const bool ok = vfxMoveDelete >= 0 && vfxMoveDelete < static_cast<int>(c.moves.size());
        ImGui::Text("Delete the move '%s' with all its changes? This cannot be undone.", ok ? c.moves[static_cast<size_t>(vfxMoveDelete)].name.c_str() : "");
        if (ImGui::Button("Delete##mvdok")) { if (ok) { std::lock_guard<std::mutex> lk(vfx::mx); c.moves.erase(c.moves.begin() + vfxMoveDelete); } vfxMoveDelete = -1; vfx::Touch(); SaveAllSettings(); ImGui::CloseCurrentPopup(); }
        ImGui::SameLine(); if (ImGui::Button("Keep it##mvdc")) { vfxMoveDelete = -1; ImGui::CloseCurrentPopup(); }
        ImGui::EndPopup();
    }
    const bool logOpen = ImGui::CollapsingHeader("VISUAL EFFECTS LOG"); LwBarDot("VISUAL EFFECTS LOG");
    Tip("The log file of this tab: t8visualeffects.log in the mod's settings folder. OFF by default; nothing is written while it is off.");
    if (logOpen) {
        if (ImGui::Checkbox("Save a visual effects log (t8visualeffects.log)##vfxlog", &c.log)) SaveAllSettings(); LwHere(20, c.log);
        Tip("Default OFF. One line for every effect that starts (name, what it belongs to, which fighter), every 'mark this moment' with the effects of the 2 seconds before it, what a change did to an effect, and the details you ask for. It costs almost nothing and stops by itself at 2 MB.");
        ImGui::TextDisabled("Log file: %s", Utf8((SettingsDir() / L"t8visualeffects.log").wstring()).c_str());
    }
    if (GfxResetButton("Reset all visual effects settings##vfxall", "Single effects switch OFF (turn-off choice back to its default: turn off when the game restarts), list ON, all your changes AND saved moves removed, the lists emptied. The keys you assigned and the log tickbox are kept.")) { vfx::ResetAll(); if (t8e::Mods* em = t8e::GetMods()) { em->performance->m_disableEffects = false; em->graphics->SetEffectsQuality(-1); } SaveAllSettings(); }
    ImGui::PopID();
}
static void DrawHitFxPage() {   // the chapter: two tabs
    if (ImGui::BeginTabBar("hfchtabs")) {
        if (ImGui::BeginTabItem("HIT PICTURES & SOUNDS##hfch0", nullptr, LwTabFlag("HIT PICTURES & SOUNDS##hfch0"))) { DrawHitFxMain(); ImGui::EndTabItem(); }
        const bool bang = UpdCount(13) > 0;
        if (bang) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.75f, 0.3f, 1.0f));
        const bool tabOpen = LwTabItem("VISUAL EFFECTS");
        if (bang) { ImGui::PopStyleColor(); ImGui::SetItemTooltip("A saved move was made for an older game version. Open the tab: the amber bar at the top says which."); const ImVec2 mn = ImGui::GetItemRectMin(), mx = ImGui::GetItemRectMax(); const float fs = ImGui::GetFontSize(); ImGui::GetWindowDrawList()->AddText(ImVec2(mx.x - fs * 0.9f, mx.y - fs * 1.25f), IM_COL32(255, 190, 70, 255), "!"); (void)mn; }
        if (tabOpen) { DrawVfxTab(); ImGui::EndTabItem(); }
        ImGui::EndTabBar();
    }
}
