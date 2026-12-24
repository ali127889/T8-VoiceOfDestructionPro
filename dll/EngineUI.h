#pragma once
// ---------------------------------------------------------------- GRAPHICS > "Engine & FPS" tab
// Switches that reach into the game itself (frame rate, field of view, quality, upscaling, lights, show flags, tweaks).
// The work is done by the engine part in dll/Engine (EngineCore.h); this file only draws the tab. Everything is OFF / "game default" until you change it.
// Included inside GfxUI.h (after DrawGfxLogBox, before DrawGraphicsPage). Settings are saved by ExtrasSave (keys x_gfx_en_*), so presets, Master save and the reset buttons already cover them.

static void EngOvLookSections();   // defined in EngineInfoUI.h
static void EngInfoTie(const char* id);
static bool engNew = false;   // the value a tickbox was just changed to (read right after EngTick returns true)
static bool EngTick(const char* label, bool cur, const char* tip) {
    bool v = cur; const bool hit = ImGui::Checkbox(label, &v); Tip(tip);
    if (hit) engNew = v;
    return hit;
}
static void EngOvLookSub(const char* id) {   // the info overlay look as a thin sub-section, a little to the right; the frame rate and upscaler sections show the same settings
    ImGui::Indent(ImGui::GetFontSize() * 1.5f);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(ImGui::GetStyle().FramePadding.x, 1.0f));
    const bool open = ImGui::CollapsingHeader((std::string("INFO OVERLAY LOOK: size, opacity, text, font, colours, position   (click to open and edit)###") + id).c_str());
    ImGui::PopStyleVar();
    if (open) { ImGui::TextDisabled("The same settings are in the FRAME RATE and UPSCALER sections."); EngOvLookSections(); }
    ImGui::Unindent(ImGui::GetFontSize() * 1.5f);
}
static bool EngSection(const char* title, const char* tip) {
    const bool open = ImGui::CollapsingHeader(title); Tip(tip);
    return open;
}
static void EngNote(const char* text) { ImGui::PushTextWrapPos(ImGui::GetFontSize() * 42.0f); ImGui::TextDisabled("%s", text); ImGui::PopTextWrapPos(); }
static void EngMissing(const char* what) {
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 42.0f);
    ImGui::TextColored(ImVec4(1.0f, 0.75f, 0.3f, 1.0f), "Not available: %s", what);
    ImGui::PopTextWrapPos();
}
// A drop-down list. Returns true when another entry was picked (index stored in engPick).
static int engPick = 0;
static bool EngCombo(const char* id, const char* label, int cur, const char* const* items, int n, const char* tip) {
    bool hit = false;
    ImGui::PushID(id);
    ImGui::SetNextItemWidth(220.0f);
    if (ImGui::BeginCombo("##c", items[std::clamp(cur, 0, n - 1)])) {
        for (int i = 0; i < n; ++i) if (ImGui::Selectable(items[i], i == cur)) { engPick = i; hit = true; }
        ImGui::EndCombo();
    }
    Tip(tip);
    ImGui::SameLine(); ImGui::TextUnformatted(label);
    ImGui::PopID();
    return hit;
}
static bool EngLowerHas(const char* text, const char* what) {   // case-insensitive "contains"; an empty search matches everything
    if (!what[0]) return true;
    const size_t n = strlen(what);
    for (const char* p = text; *p; ++p) {
        size_t k = 0;
        while (k < n && p[k] && std::tolower(static_cast<unsigned char>(p[k])) == std::tolower(static_cast<unsigned char>(what[k]))) ++k;
        if (k == n) return true;
    }
    return false;
}

static std::string EngDlssText(const t8e::Info::Versions& v) {   // shared with the Upscaler section of the Engine & FPS tab
    std::string t;
    if (!t8e::Dlss::PluginChecked()) t = "not checked yet (the game must be running a fight or menu)";
    else if (!t8e::Dlss::PluginPresent()) t = "this game has no DLSS plugin";
    else {
        const int r = t8e::Dlss::SupportReason();
        static const char* const why[] = {"supported by your PC", "not supported", "your graphics card can not do DLSS (needs an NVIDIA RTX card)", "not supported: graphics driver too old", "not supported: Windows too old", "not built into this game"};
        t = r >= 0 && r <= 5 ? why[r] : "support unknown";
    }
    if (!v.ready) t += ", file version: looking...";
    else if (v.dlssWhere == 0) t += ", no DLSS file found";
    else t += ", file version " + (v.dlssVersion.empty() ? std::string("unknown") : v.dlssVersion) + (v.dlssWhere == 1 ? " (in use)" : " (in the game files, not loaded now)");
    return t;
}
static void EngDrawStatus(t8e::Mods* m) {
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 42.0f);
    ImGui::Text("Status: %s", t8e::StatusLine().c_str());
    ImGui::PopTextWrapPos();
    Tip("Where the engine part is: it looks for the game's code once, when the game starts. 'Ready' means every switch below can be used.");
    {   // search again: the same byte-pattern search as at start, once more (reads only, low priority); the result is used after the next game start
        ImGui::BeginDisabled(t8e::SearchState() == 1);
        if (ImGui::SmallButton("Search again##engsearch")) t8e::SearchAgain();
        ImGui::EndDisabled();
        Tip("Searches the game for the functions the engine part needs, once more (reads only, low priority, a few seconds). Useful when something says NOT FOUND because the game was still unpacking at start. Anything it finds is used after the next game start. If the game was updated and the code really changed, a newer mod version is needed: no search can invent it.");
        const int ss = t8e::SearchState();
        if (ss == 1) { ImGui::SameLine(); ImGui::TextDisabled("Searching..."); }
        else if (ss == 2) {
            const auto nf = t8e::SearchNewlyFound(); ImGui::SameLine();
            if (!nf.empty()) { std::string t; for (const auto& n : nf) t += (t.empty() ? "" : ", ") + n; ImGui::TextColored(ImVec4(0.55f, 0.95f, 0.55f, 1), "Found now: %s. Restart the game to use them.", t.c_str()); }
            else if (t8e::SearchStillMissing() > 0) ImGui::TextColored(ImVec4(1.0f, 0.75f, 0.3f, 1), "Nothing new found; %d still not found (needs a newer mod version).", t8e::SearchStillMissing());
            else ImGui::TextColored(ImVec4(0.55f, 0.95f, 0.55f, 1), "Everything is found.");
        }
    }
    if (!m) return;
    if (ImGui::TreeNode("What the mod found in the game##engfound")) {
        EngNote("The engine part finds the game's code by its byte pattern. A line marked NOT FOUND means that feature can not work on this game version (a game update can move things).");
        for (const auto& a : t8e::AddressReport()) {
            if (a.second) ImGui::Text("found      %s", a.first.c_str());
            else ImGui::TextColored(ImVec4(1.0f, 0.75f, 0.3f, 1.0f), "NOT FOUND  %s", a.first.c_str());
        }
        const auto recent = t8e::LogRecent();
        if (!recent.empty()) {
            ImGui::Spacing(); ImGui::TextDisabled("Latest engine messages (newest last):");
            const size_t from = recent.size() > 10 ? recent.size() - 10 : 0;
            ImGui::PushTextWrapPos(ImGui::GetFontSize() * 42.0f);
            for (size_t i = from; i < recent.size(); ++i) ImGui::TextDisabled("%s", recent[i].c_str());
            ImGui::PopTextWrapPos();
        }
        ImGui::TreePop();
    }
}

static void EngInfoTie(const char* id) {   // the info overlay switch and its look (the same settings as Graphics > Info overlay)
    if (ImGui::Checkbox((std::string("Show these numbers in the info overlay on the game screen##engovtie") + id).c_str(), &Ex.eov.box.on)) SaveAllSettings();
    Tip("The same switch as 'Show the info overlay' on the Graphics > Info overlay tab and in the other sections here. OFF by default. Choose which numbers it shows on that tab.");
}

// ---- approximate delay numbers, in grey: what the switches cost in time (estimates from the settings, plus the measured picture rate)
static float EngPictureMs() { const float fr = ImGui::GetIO().Framerate; return fr > 1.0f ? 1000.0f / fr : 0.0f; }
static float EngSmoothMs(t8e::Mods* m) { return (m && m->interpolation && m->interpolation->Enabled()) ? 1000.0f / 60.0f : 0.0f; }   // blends between the last two 60 Hz game steps: the picture is up to one step behind
static float EngInputMs(t8e::Mods* m) { if (!m || !m->networkLag) return 0.0f; const int w = t8e::NetworkLag::OnlineNow() ? 1 : 0; return m->networkLag->Enabled(w) ? m->networkLag->Frames(w) * 1000.0f / 60.0f : 0.0f; }
// One grey line that is worked out at most once a second, and only while it is on screen (the overlay is open, its section is open and the line is not scrolled out of view).
// Outside that nothing is worked out: the last text is simply drawn again.
static const char* kEngLineNote = "\n\nThis number is only worked out while the overlay is open, this section is open and this line is on screen (not scrolled out of view), and at most once a second. At any other time nothing is measured or calculated.";
static void EngTimedLine(int slot, const std::function<std::string()>& make) {
    static std::string txt[4]; static uint64_t at[4] = {};
    if (slot < 0 || slot > 3) return;
    const uint64_t now = GetTickCount64();
    const bool onScreen = ImGui::IsRectVisible(ImVec2(ImGui::GetContentRegionAvail().x, ImGui::GetTextLineHeightWithSpacing()));
    if (onScreen && (txt[slot].empty() || now - at[slot] >= 1000)) { txt[slot] = make(); at[slot] = now; }
    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
    ImGui::TextWrapped("%s", txt[slot].empty() ? " " : txt[slot].c_str());
    ImGui::PopStyleColor();
}
static void EngDrawFps(t8e::Mods* m) {
    if (!EngSection("FRAME RATE (unlock and limit)", "Lets the game draw more than its own 60 frames a second, and limits it to the number you choose.")) return;
    auto& f = *m->fps;
    if (!f.Available()) { EngMissing("the game's frame rate value was not found on this game version."); return; }
    EngNote("The fighting itself keeps running in 60 steps a second; this changes how many pictures are drawn. Turn it off and the game goes back to its own limit.");
    { const bool on = f.Enabled();
      EngTimedLine(0, [on]() { char b[300]; const float fr = ImGui::GetIO().Framerate;
          std::snprintf(b, sizeof b, on ? "Right now: a picture about every %.1f ms (%.0f pictures a second, measured). At the game's own limit of 60 a second it would be 16.7 ms." : "Right now: a picture about every %.1f ms (%.0f pictures a second, measured, with the game's own limit). Unlocked to 120 it would be about 8.3 ms.", EngPictureMs(), fr); return std::string(b); });
      Tip((std::string("Measured from the pictures drawn right now, so it also shows what your graphics card manages. A shorter time between pictures means what you see is more up to date. The fighting itself always runs in 60 steps a second.") + kEngLineNote).c_str()); }
    if (EngTick("Unlock the frame rate##engfps", f.Enabled(), "ON: the game's 60 fps limit is lifted and your chosen limit is used instead. OFF: nothing is changed in the game.")) { f.SetEnabled(engNew); SaveAllSettings(); }
    ImGui::BeginDisabled(!f.Enabled());
    int fps = f.Fps();
    ImGui::SetNextItemWidth(260.0f);
    if (ImGui::SliderInt("##engfpsv", &fps, 30, 1000, "%d fps")) f.SetFps(fps);
    if (ImGui::IsItemDeactivatedAfterEdit()) SaveAllSettings();
    Tip("The highest number of pictures a second. Pick about what your screen can show (60, 120, 144, 240...). Higher costs more of your graphics card.");
    ImGui::SameLine(); if (ImGui::SmallButton("Reset##engfpsr")) { f.SetFps(144); SaveAllSettings(); }
    Tip("Puts this one number back to 144.");
    {   // quick choices: pick a range first, then a value in it (every 10 fps from 30 to 1000)
        static int rangeIx = 1; static int manual = 144; static bool manualInit = false; if (!manualInit) { manual = f.Fps(); manualInit = true; }
        static const char* ranges[] = {"30 to 100", "100 to 200", "200 to 300", "300 to 400", "400 to 500", "500 to 600", "600 to 700", "700 to 800", "800 to 900", "900 to 1000"};
        ImGui::AlignTextToFramePadding(); ImGui::TextUnformatted("Quick choice:");
        ImGui::SameLine(); ImGui::SetNextItemWidth(ImGui::GetFontSize() * 7.5f);
        if (ImGui::BeginCombo("##engfpsrange", ranges[rangeIx])) { for (int i = 0; i < 10; ++i) if (ImGui::Selectable(ranges[i], i == rangeIx)) rangeIx = i; ImGui::EndCombo(); }
        Tip("Which block of numbers the list on the right shows. The list always goes in steps of 10: 30 to 100, then 100 to 200, 200 to 300 ... up to 900 to 1000.");
        const int lo = rangeIx == 0 ? 30 : rangeIx * 100, hi = rangeIx == 0 ? 100 : (rangeIx + 1) * 100;
        char cur[24]; snprintf(cur, sizeof cur, "%d fps", f.Fps());
        ImGui::SameLine(); ImGui::SetNextItemWidth(ImGui::GetFontSize() * 7.0f);
        if (ImGui::BeginCombo("##engfpspick", cur)) { for (int v = lo; v <= hi; v += 10) { char b[24]; snprintf(b, sizeof b, "%d fps", v); if (ImGui::Selectable(b, v == f.Fps())) { f.SetFps(v); manual = v; SaveAllSettings(); } } ImGui::EndCombo(); }
        Tip("Pick a frame limit from the block chosen on the left. It is applied at once. Higher numbers cost more of your graphics card.");
        ImGui::SameLine(); if (ImGui::SmallButton("Reset##engfpsr2")) { f.SetFps(144); manual = 144; SaveAllSettings(); }
        Tip("Puts the frame limit back to 144.");
        ImGui::AlignTextToFramePadding(); ImGui::TextUnformatted("Your own number:");
        ImGui::SameLine(); ImGui::SetNextItemWidth(ImGui::GetFontSize() * 7.0f);
        ImGui::InputInt("##engfpsmanual", &manual, 0, 0);
        if (ImGui::IsItemDeactivatedAfterEdit()) { manual = std::clamp(manual, 30, 1000); f.SetFps(manual); SaveAllSettings(); }   // Enter, or clicking elsewhere
        Tip("Type any number and press Enter. The lowest allowed is 30 (a smaller number becomes 30) and the highest is 1000 (a bigger number becomes 1000).");
        ImGui::SameLine(); if (ImGui::SmallButton("Reset##engfpsr3")) { f.SetFps(144); manual = 144; SaveAllSettings(); }
        Tip("Puts your own number and the frame limit back to 144.");
    }
    if (EngTick("Precise frame limiter##engprec", f.Precise(), "ON: this mod waits exactly the right time between pictures, so the frame times are even. OFF: the game's own limit setting is used (can be a little uneven).")) { f.SetPrecise(engNew); SaveAllSettings(); }
    ImGui::EndDisabled();
    EngInfoTie("fps");
    EngOvLookSub("engovlookfps");
    Tip("The same settings as on the Graphics > Info overlay tab (LOOK and MOVE sections). You can also drag the overlay on the game screen.");
}

static void EngDrawInterp(t8e::Mods* m) {
    if (!EngSection("SMOOTH MOTION (in-between pictures)", "Draws extra in-between positions of the camera and the fighters so motion looks smooth above 60 fps.")) return;
    auto& it = *m->interpolation;
    EngNote("Only useful together with the frame rate unlock above, set higher than 60. Without it the game has no extra pictures to fill.");
    { const bool on = m->interpolation->Enabled();
      EngTimedLine(1, [on]() { return std::string(on ? "Right now: smooth motion adds about 16.7 ms to what you see (an estimate: the picture shows a position between the last two game steps). Motion looks smoother than 60 steps a second."
                                                     : "Right now: it adds nothing (it is off). Switched on it would add about 16.7 ms to what you see (an estimate) and motion would look smoother."); });
      Tip((std::string("An estimate from how it works, not a measurement: the camera and fighters are drawn between the last two game steps, so the picture is up to one game step (1/60 s = 16.7 ms) behind the newest one. It does not change when your button presses count, only what you see.") + kEngLineNote).c_str()); }
    if (EngTick("Smooth the motion between game steps##enginterp", it.Enabled(), "ON: camera, fighter positions and bones are blended between two game steps. OFF: motion is exactly what the game gives (60 steps a second).")) { it.SetEnabled(engNew); SaveAllSettings(); }
    if (it.Enabled() && !m->fps->Enabled()) { ImGui::TextColored(ImVec4(1.0f, 0.75f, 0.3f, 1.0f), "The frame rate unlock is off, so there is nothing to smooth yet."); }
}

static void EngDrawFov(t8e::Mods* m) {
    if (!EngSection("CAMERA: field of view and aspect ratio", "How wide the camera sees, and the shape of the picture. Useful for ultrawide screens and black bars.")) return;
    auto& v = *m->fov;
    if (!v.Available()) { EngMissing("the game's camera code was not found on this game version."); return; }
    EngNote("Applies to every camera in the game while the first tickbox is on. 'Game default' means the game keeps its own value.");
    if (EngTick("Change the camera##engfov", v.m_enabled.load(), "ON: the values below are used by the game's camera. OFF: the game's own field of view and aspect ratio are used.")) { v.SetEnabled(engNew); SaveAllSettings(); }
    ImGui::BeginDisabled(!v.m_enabled.load());
    float fov = v.m_wantedFOV.load(); const float gameFov = v.m_gameFov.load();
    float shown = fov > 0.0f ? fov : (gameFov > 0.0f ? gameFov : 60.0f);
    const float fovMax = Ex.fovUnlimited ? 500.0f : 200.0f;
    if (!Ex.fovUnlimited && fov > fovMax) { v.SetFov(fovMax); fov = fovMax; shown = fovMax; }   // unlimited was turned off: back under the limit
    ImGui::SetNextItemWidth(260.0f);
    if (ImGui::SliderFloat("##engfovv", &shown, 5.0f, fovMax, "%.0f degrees")) v.SetFov(shown);
    if (ImGui::IsItemDeactivatedAfterEdit()) SaveAllSettings();
    Tip("Field of view in degrees. Bigger = wider picture, more of the stage, smaller fighters. Until you move this, the game's own value is used.");
    ImGui::SameLine(); if (ImGui::SmallButton("Game default##engfovr")) { v.SetFov(-1.0f); SaveAllSettings(); }
    Tip("Stops changing the field of view; the game uses its own again.");
    { float ex = shown; ImGui::SetNextItemWidth(120.0f);
      ImGui::InputFloat("Exact number (degrees)##engfovex", &ex, 0.0f, 0.0f, "%.1f"); if (ImGui::IsItemDeactivatedAfterEdit()) { v.SetFov(std::clamp(ex, 5.0f, fovMax)); SaveAllSettings(); }
      Tip("Type the exact field of view and press Enter. Without 'Unlimited' the highest number you can use is 200; the slider uses the same limit."); }
    if (ImGui::Checkbox("Unlimited (no limit of 200 degrees, up to 500)##engfovunl", &Ex.fovUnlimited)) SaveAllSettings();
    Tip("OFF (default): the slider and the number box stop at 200 degrees. ON: they go up to 500. Very high numbers make the picture stretch badly and can freeze or crash the game. Turning this off puts a number above 200 back to 200.");
    if (Ex.fovUnlimited) ImGui::TextColored(ImVec4(1.0f, 0.65f, 0.25f, 1.0f), "Warning: very high numbers can crash the game.");
    if (gameFov > 0.0f) ImGui::TextDisabled("The game itself asks for %.0f degrees right now.", gameFov);
    float ar = v.m_cameraAspectRatio.load(); float arShown = ar > 0.0f ? ar : 1.7778f;
    ImGui::SetNextItemWidth(260.0f);
    if (ImGui::SliderFloat("##engarv", &arShown, 1.0f, 4.0f, "%.2f : 1")) v.SetAspectRatio(arShown);
    if (ImGui::IsItemDeactivatedAfterEdit()) SaveAllSettings();
    Tip("Shape of the camera picture: 1.78 = 16:9, 2.33 = 21:9, 3.56 = 32:9. Use the ratio of your screen to remove stretching on an ultrawide.");
    ImGui::SameLine(); if (ImGui::SmallButton("Game default##engarr")) { v.SetAspectRatio(-1.0f); SaveAllSettings(); }
    Tip("Stops changing the aspect ratio; the game uses its own again.");
    if (EngTick("Remove black bars (unlock the aspect ratio)##engunlock", v.m_unlockAspectRatio.load(), "ON: cameras stop forcing the 16:9 shape, so the picture fills an ultrawide screen. OFF: the game's own bars stay.")) { v.m_unlockAspectRatio = engNew; v.ApplyAspectRatioConstraint(); SaveAllSettings(); }
    if (EngTick("Keep the vertical field of view##engy", v.m_preserveYFOV, "ON: the height of the view stays the same on wider screens (you see more at the sides). OFF: the game's own way.")) { v.m_preserveYFOV = engNew; v.ApplyPreserveYFOV(); SaveAllSettings(); }
    ImGui::EndDisabled();
}

static void EngDrawQuality(t8e::Mods* m) {
    if (!EngSection("GRAPHICS QUALITY and ANTI-ALIASING", "The game's own light and reflection quality, and how edges are smoothed.")) return;
    auto& g = *m->graphics;
    EngNote("'Game default' = this mod does not touch that value. Changes are applied at once and again at the start of every fight. Setting them back to 'Game default' takes effect after the next game start.");
    static const char* const q[] = {"Game default", "Low", "Medium", "High", "Epic", "Cinematic"};
    if (EngCombo("giq", "Global illumination quality (light bouncing)", g.GiQuality() + 1, q, 6, "How good the bounced light looks. Higher = nicer and heavier on your graphics card.")) { g.SetGiQuality(engPick - 1); SaveAllSettings(); }
    if (EngCombo("rfq", "Reflection quality", g.ReflectionQuality() + 1, q, 6, "How good the reflections look (floor, water). Higher = nicer and heavier.")) { g.SetReflectionQuality(engPick - 1); SaveAllSettings(); }
    static const char* const gm[] = {"Game default", "None", "Lumen", "Screen space (SSGI)"};
    if (EngCombo("gim", "Global illumination method", g.GiMethod() + 1, gm, 4, "The way bounced light is made. None = off (fastest). Lumen = the full method (heaviest). SSGI = from what is on screen (in between).")) { g.SetGiMethod(engPick - 1); SaveAllSettings(); }
    static const char* const rm[] = {"Game default", "None", "Lumen", "Screen space (SSR)"};
    if (EngCombo("rfm", "Reflection method", g.ReflectionMethod() + 1, rm, 4, "The way reflections are made. None = off (fastest). Lumen = the full method. SSR = from what is on screen (in between).")) { g.SetReflectionMethod(engPick - 1); SaveAllSettings(); }
    static const char* const aa[] = {"Game default", "Off", "FXAA", "TAA", "MSAA", "TSR", "FSR / DLSS (upscaler below)"};
    if (EngCombo("aa", "Anti-aliasing (edge smoothing)", g.AntiAliasingChoice(), aa, 7, "How jagged edges are smoothed. Off = sharp but jagged. FXAA = quick and soft. TAA / TSR = smooth, a little blurry. MSAA = clean edges, heavy. The last entry is the upscaler below.")) { g.SetAntiAliasingChoice(engPick); SaveAllSettings(); }
    if (EngTick("Switch off the stage's post-processing volumes##engpp", g.PostProcessingOff(), "ON: the stage's own colour grading and effect volumes are turned off, so the picture is plainer and lighter. OFF: the stage looks as the game made it.")) { g.SetPostProcessingOff(engNew); SaveAllSettings(); }
}

static void EngDrawUpscaler(t8e::Mods* m) {
    if (!EngSection("UPSCALER (FSR / DLSS)", "Draws the game at a lower size and scales it up, for more frames a second. FSR works on any card; DLSS only on NVIDIA RTX.")) return;
    auto& u = *m->upscaling;
    EngNote("FSR needs the AMD file 'amd_fidelityfx_upscaler_dx12.dll' in the folder T8FrameOfDestruction\\engine next to this mod (or next to the mod file). Do not use it together with the separate FSR2FSR3.asi mod.");
    if (EngTick("Use the upscaler##engup", u.Enabled(), "ON: the upscaler replaces the game's own anti-aliasing and the picture is drawn at a lower size first. OFF: nothing is changed; any change is undone.")) { u.SetEnabled(engNew); SaveAllSettings(); }
    static const char* const ql[] = {"Native (no scaling)", "Quality", "Balanced", "Performance"};
    ImGui::BeginDisabled(!u.Enabled());
    if (EngCombo("upq", "Upscaler quality", u.Quality(), ql, 4, "Native = best looking, no extra frames. Quality = slightly lower size. Balanced = in between. Performance = most extra frames, softest picture.")) { u.SetQuality(engPick); SaveAllSettings(); }
    int sh = static_cast<int>(u.Sharpness() * 100.0f + 0.5f);
    ImGui::SetNextItemWidth(260.0f);
    if (ImGui::SliderInt("##upsh", &sh, 0, 100, "%d %%")) u.SetSharpness(sh / 100.0f);
    if (ImGui::IsItemDeactivatedAfterEdit()) SaveAllSettings();
    Tip("How much the upscaled picture is sharpened. 0 = none.");
    ImGui::SameLine(); ImGui::TextUnformatted("Sharpness");
    ImGui::EndDisabled();
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 42.0f);
    ImGui::TextDisabled("Upscaler: %s", u.StatusText().c_str());
    ImGui::PopTextWrapPos();
    Tip("What the upscaler is doing right now, or why it can not start (for example the AMD file is missing).");
    // versions: what this game and this PC have (read once on a background thread)
    t8e::Info::SetActive(true);   // the info part is kept awake while this section is open; the overlay switches it off again when nothing needs it
    const t8e::Info::Versions v = t8e::Info::GetVersions();
    ImGui::Spacing(); ImGui::TextUnformatted("Versions on this PC");
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 42.0f);
    ImGui::Text("DLSS: %s", EngDlssText(v).c_str());
    Tip("Whether this game contains NVIDIA DLSS, whether your PC can use it, and the version of the DLSS file (nvngx_dlss.dll). Newer DLSS versions are made by NVIDIA, this mod does not add them.");
    const int run = m->fsr ? m->fsr->RunningMajorVersion() : 0;
    ImGui::Text("FSR: %s", run > 0 ? (std::string("FSR ") + std::to_string(run) + " is running").c_str() : "not running now");
    Tip("Which AMD FSR generation is doing the upscaling right now.");
    ImGui::Text("AMD file: %s", v.ready ? v.amdFile.c_str() : "looking...");
    Tip("The AMD file amd_fidelityfx_upscaler_dx12.dll that FSR 4 needs, and its version if it was found.");
    ImGui::Text("Graphics card: %s%s%s", v.ready ? v.gpu.c_str() : "looking...", v.ready && !v.driver.empty() ? ", driver " : "", v.ready ? v.driver.c_str() : "");
    Tip("Your graphics card and driver. DLSS needs an NVIDIA RTX card. FSR works on any card.");
    if (v.ready && !v.nvidia) ImGui::TextDisabled("This is not an NVIDIA card, so DLSS can not be used. Use FSR.");
    ImGui::PopTextWrapPos();
    ImGui::Spacing();
    EngInfoTie("up");
    EngOvLookSub("engovlookup");
    Tip("The same settings as in FPS & ENGINE > Frame rate and on the Graphics > Info overlay tab (LOOK and MOVE sections). You can also drag the overlay on the game screen.");
}

static void EngDrawLights(t8e::Mods* m) {
    if (!EngSection("LIGHTS and HUD", "Switch off or recolour the extra lights on the fighters, and hide the fight HUD (health bars, timer).")) return;
    auto& g = *m->graphics;
    EngNote("Lights are found in the stage while a fight is running. Everything here is undone when you untick it.");
    if (EngTick("Switch off the fighters' own lights##englc", g.CharacterLightsOff(), "ON: the extra lights that follow each fighter are hidden. OFF: as the game made it.")) { g.SetCharacterLightsOff(engNew); SaveAllSettings(); }
    if (EngTick("Switch off the fighters' lights on water and glass##englw", g.WaterLightingOff(), "ON: the fighters' lights stop shining on water and see-through surfaces. OFF: as the game made it.")) { g.SetWaterLightingOff(engNew); SaveAllSettings(); }
    if (EngTick("Switch off all other lights in the stage##engloth", g.OtherLightsOff(), "ON: every light that does not belong to a fighter is hidden. The stage gets dark. OFF: as the game made it.")) { g.SetOtherLightsOff(engNew); SaveAllSettings(); }
    if (EngTick("Give the fighters' lights a colour of your own##englcol", g.CustomLightColour(), "ON: the lights on the fighters use the colour below. OFF: the game's colours.")) { g.SetCustomLightColour(engNew); SaveAllSettings(); }
    if (g.CustomLightColour()) {
        float c[4] = {g.LightColour().R, g.LightColour().G, g.LightColour().B, g.LightColour().A};
        ImGui::SetNextItemWidth(260.0f);
        if (ImGui::ColorEdit4("##englcolv", c, ImGuiColorEditFlags_Float | ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_AlphaBar)) { g.LightColour().R = c[0]; g.LightColour().G = c[1]; g.LightColour().B = c[2]; g.LightColour().A = c[3]; g.LightColourChanged(); }
        if (ImGui::IsItemDeactivatedAfterEdit()) SaveAllSettings();
        Tip("Click the swatch to pick the colour. The last slider (A) is how strong the light is.");
    }
    ImGui::TextDisabled("Light controllers found in this fight: %d", g.LightControllers());
    Tip("How many fighter light controllers were found in the current fight. 0 outside a fight.");
    ImGui::Spacing();
    if (EngTick("Hide the fight HUD (bars, timer, names)##enghud", g.HideHud(), "ON: the health bars, timer and other fight HUD are made see-through. OFF: they are shown again at once.")) { g.SetHideHud(engNew); SaveAllSettings(); }
    if (EngTick("Tone down over-bright glass (Descent into Subconscious)##engglass", g.GlassFixOn(), "ON: during fights, stage glass whose tint is brighter than the screen can show (for example the second floor of Descent into Subconscious) is toned down to the brightest value that is allowed, keeping its colour. This stops the white glow, black squares or shimmering that FSR 4 and other anti-aliasing methods can show on that glass. Only the picture is changed, on your screen only. OFF: the game's own glass is put back at once. Default OFF. It looks at the stage a little at a time, only during fights, and only while this is ON.")) { g.SetGlassFix(engNew); SaveAllSettings(); }
    ImGui::SameLine(); if (ImGui::SmallButton("R##engglassr")) { g.SetGlassFix(false); SaveAllSettings(); } Tip("Back to the default: OFF.");
    if (g.GlassFixOn()) ImGui::TextDisabled("%s", g.GlassFixStatus().c_str());
}

static void EngDrawFlags(t8e::Mods* m) {
    if (!EngSection("SHOW FLAGS and VIEW MODE", "Turn single parts of the picture on or off (shadows, fog, particles...) and switch between lit and unlit view.")) return;
    auto& s = *m->flags;
    if (!s.Available()) { EngMissing("the game is not far enough (open this tab again once a fight or the menu is shown)."); return; }
    EngNote("Each name is a part the game draws. Tick = drawn, untick = hidden. Only the ones you change are remembered; all the others stay as the game made them.");
    ImGui::TextUnformatted("View mode:"); ImGui::SameLine();
    if (ImGui::RadioButton("Lit (normal)##engvm3", s.ViewMode() == 3)) { s.SetViewMode(3); SaveAllSettings(); }
    Tip("The normal picture with all lighting.");
    ImGui::SameLine();
    if (ImGui::RadioButton("Unlit (flat colours)##engvm2", s.ViewMode() == 2)) { s.SetViewMode(2); SaveAllSettings(); }
    Tip("No lighting at all: flat colours. Very light on the graphics card.");
    static char find[48] = "";
    ImGui::SetNextItemWidth(220.0f);
    ImGui::InputTextWithHint("##engflagfind", "Search a name...", find, sizeof find);
    Tip("Type part of a name to show only the matching flags, for example 'shadow' or 'fog'.");
    ImGui::SameLine();
    if (ImGui::Button("Put all flags back to the game's values##engflagrst")) { s.RestoreDefaults(); SaveAllSettings(); }
    Tip("Every flag and the view mode go back to what the game had. Nothing else on this tab changes.");
    if (ImGui::BeginChild("##engflags", ImVec2(0.0f, ImGui::GetTextLineHeightWithSpacing() * 12.0f), true)) {
        for (int i = 0; i < t8e::ShowFlags::FlagCount; ++i) {
            const char* name = t8e::ShowFlags::NameOf(i);
            if (!name || !EngLowerHas(name, find)) continue;
            bool on = s.Value(i);
            ImGui::PushID(i);
            if (ImGui::Checkbox(name, &on)) { s.SetFlag(i, on); SaveAllSettings(); }
            Tip("Tick = this part is drawn. Untick = hidden.");
            if (s.Changed(i)) { ImGui::SameLine(); ImGui::TextDisabled("(changed by you)"); }
            ImGui::PopID();
        }
    }
    ImGui::EndChild();
}

static void EngDrawPerf(t8e::Mods* m) {
    if (!EngSection("PERFORMANCE TWEAKS", "Make the game lighter by dropping effects, materials and physics. Meant for slow PCs or clean practice.")) return;
    auto& p = *m->performance;
    EngNote("Ticks marked 'next fight' are applied when the next fight starts. The others work at once during a fight and are undone when you untick them.");
    if (EngTick("Plain materials on everything##engpm", p.m_defaultMaterials.load(), "ON: every surface in the fight uses one plain material (grey, no detail). Big speed-up, the game looks bare. OFF: the real materials come back at once.")) { p.m_defaultMaterials = engNew; SaveAllSettings(); }
    if (EngTick("Hide all particles and effects##engpe", p.m_disableEffects.load(), "ON: hits, sparks, smoke and other particles are not drawn during a fight. OFF: drawn again at once.")) { p.m_disableEffects = engNew; SaveAllSettings(); }
    if (EngTick("Simplified stage (next fight)##engps", p.m_simplifiedStage, "ON: the next fight starts with the stage cut down to the basics. OFF: the full stage.")) { p.m_simplifiedStage = engNew; SaveAllSettings(); }
    if (EngTick("Switch off all lights (next fight)##engpl", p.m_disableAllLights, "ON: the next fight starts with every light removed. OFF: normal lights.")) { p.m_disableAllLights = engNew; SaveAllSettings(); }
    if (EngTick("Switch off cloth physics (next fight)##engpc", p.m_disableClothPhysics, "ON: clothes and hair stop swinging in the next fight. Lighter on the CPU. OFF: normal.")) { p.m_disableClothPhysics = engNew; SaveAllSettings(); }
    if (EngTick("Switch off camera shake (next fight)##engpk", p.m_disableCameraShakes, "ON: the camera does not shake on heavy hits in the next fight. OFF: normal.")) { p.m_disableCameraShakes = engNew; SaveAllSettings(); }
    ImGui::TextDisabled("Surfaces replaced right now: %d", p.m_replacedCount.load());
    Tip("How many surfaces use the plain material at this moment.");
}

static char engCmdBuf[1024] = "";
static bool engCmdActive = false;   // the text box had the keyboard last frame: do not overwrite what is being typed
static void EngDrawCommands(t8e::Mods* m) {
    if (!EngSection("CONSOLE and OWN COMMANDS", "Bring back the game's built-in '~' command console, and run your own console lines at the start of every fight.")) return;
    auto& c = *m->console; auto& g = *m->graphics;
    EngNote("The console is a text line inside the game where you type commands. Wrong commands can crash the game or make it look broken. Leave this alone unless you know the command.");
    if (EngTick("Bring back the game's '~' console##engcon", c.m_enabled, "ON: the key left of '1' (~) opens the game's own console. OFF: it stays closed, as in the normal game.")) { c.SetEnabled(engNew); SaveAllSettings(); }
    ImGui::Spacing();
    ImGui::TextUnformatted("Your own console lines (one per line), run at the start of every fight:");
    if (!engCmdActive && g.ConsoleCommands() != engCmdBuf) snprintf(engCmdBuf, sizeof engCmdBuf, "%s", g.ConsoleCommands().c_str());   // the mod's text is the truth (it may just have been loaded)
    if (ImGui::InputTextMultiline("##engcmds", engCmdBuf, sizeof engCmdBuf, ImVec2(420.0f, ImGui::GetTextLineHeight() * 5.0f))) g.SetConsoleCommands(engCmdBuf);
    engCmdActive = ImGui::IsItemActive();
    if (ImGui::IsItemDeactivatedAfterEdit()) SaveAllSettings();
    Tip("Example: r.ScreenPercentage 80  (one command per line). They are run at every fight start, and when you press the button below.");
    if (ImGui::Button("Run these lines now##engcmdrun")) g.RunConsoleCommandsNow();
    Tip("Runs the lines above once, right now. Nothing is run while this box is empty.");
}

static void EngDrawNetLag(t8e::Mods* m) {
    if (!EngSection("INPUT DELAY LOCK (offline and online, each on its own)", "Replaces the game's input delay with a number of frames you choose. One setting for offline fights and a separate one for online matches. Both are OFF by default.")) return;
    auto& n = *m->networkLag;
    if (!n.Available()) { EngMissing("the game's input delay code was not found on this game version."); return; }
    EngNote("The game normally decides how long it waits before it uses your button presses. Here you can fix that to a number of frames (1 frame = 1/60 of a second, 0 = no delay). The offline and the online setting are separate: the mod uses the one that fits the match you are in right now.");
    const char* ids[2] = {"off", "on"};
    const char* titles[2] = {"Fix the input delay in OFFLINE fights##engnl0", "Fix the input delay in ONLINE matches##engnl1"};
    const char* tickTips[2] = {
        "ON: in offline fights (training, versus, practice) the game's own input delay is replaced by the number below. OFF: the game decides, as normal.",
        "ON: in online matches the game's own input delay is replaced by the number below. This can cause desync, rollback problems or a different feel than your opponent has. OFF: the game decides, as normal."};
    const char* sliderTips[2] = {
        "How many frames of input delay in offline fights. 0 = no delay.",
        "How many frames of input delay in online matches. 0 = no delay. A fixed value that does not fit the connection can cause desync or stutter."};
    for (int w = 0; w < 2; ++w) {
        ImGui::PushID(ids[w]);
        if (EngTick(titles[w], n.Enabled(w), tickTips[w])) { n.SetEnabled(w, engNew); SaveAllSettings(); }
        ImGui::BeginDisabled(!n.Enabled(w));
        int fr = n.Frames(w);
        ImGui::SetNextItemWidth(260.0f);
        if (ImGui::SliderInt("##engnlv", &fr, 0, 20, "%d frames")) n.SetFrames(w, fr);
        if (ImGui::IsItemDeactivatedAfterEdit()) SaveAllSettings();
        Tip(sliderTips[w]);
        ImGui::SameLine(); if (ImGui::SmallButton("Reset##engnlr")) { n.SetFrames(w, 0); SaveAllSettings(); }
        Tip("Puts this number back to 0 frames.");
        ImGui::EndDisabled();
        ImGui::PopID();
        if (w == 0) ImGui::Spacing();
    }
    ImGui::TextDisabled("Right now the mod sees: %s", t8e::NetworkLag::OnlineNow() ? "an ONLINE match (the online setting is used)" : "no online match (the offline setting is used)");
    { const int w = t8e::NetworkLag::OnlineNow() ? 1 : 0; const bool on = n.Enabled(w); const int fr = n.Frames(w);
      EngTimedLine(2, [on, fr]() { char b[300];
          if (!on) std::snprintf(b, sizeof b, "Right now: this lock is off, so the game decides the input delay itself (the mod does not read that value).");
          else if (fr <= 0) std::snprintf(b, sizeof b, "Right now: the lock is on and set to 0 frames, so the game's input delay is replaced by none: 0 ms.");
          else std::snprintf(b, sizeof b, "Right now: the lock is on and set to %d frame%s, so the game waits about %.1f ms before it uses your buttons (1 frame = 16.7 ms).", fr, fr == 1 ? "" : "s", fr * 1000.0f / 60.0f);
          return std::string(b); });
      Tip((std::string("The number of frames you chose, turned into milliseconds. When the lock is off the game uses its own value, which the mod does not read.") + kEngLineNote).c_str()); }
}

static void EngDrawMatchmaking(t8e::Mods* m) {
    if (!EngSection("ONLINE MATCHMAKING FIX", "Gets matchmaking going again when the game gets stuck after a failed connection.")) return;
    auto& mm = *m->matchmaking;
    if (!mm.Available()) { EngMissing("the game's matchmaking code was not found on this game version."); return; }
    EngNote("Sometimes a connection to an opponent fails and the game then waits forever on 'tearing down the session', so it never searches again. This fix waits 8 seconds and then lets the game carry on, so the search restarts. It does nothing in normal play.");
    if (EngTick("Fix matchmaking getting stuck after a failed connection##engmm", mm.Enabled(), "ON: if matchmaking hangs after a failed connection, the mod gives the game the missing 'session ended' signal so it searches again. It changes the game's matchmaking memory, so on a different game version it could behave differently. OFF: the game is not touched.")) { mm.SetEnabled(engNew); SaveAllSettings(); }
    if (mm.Enabled()) ImGui::TextDisabled("Searches restarted by this fix since the game started: %d", mm.Fixes());
}

static void EngDrawStageResearch() {
    if (!EngSection("STAGE RESEARCH (a test tool for the custom stages project)", "A tool to find out how the game's stage select screen works. It only reads the game, changes nothing, and is OFF every time the game starts.")) return;
    EngNote("What it does: while it runs, it looks for game objects with 'stage' in their name and writes what it finds, and every change of their numbers, into the engine log (t8engine.log). I read that file to find out where the stage list and the highlighted stage are kept.");
    if (!Ex.gfx.logEng) ImGui::TextColored(ImVec4(1.0f, 0.75f, 0.3f, 1.0f), "First tick 'Save a log file of the engine part' in the log box below, or nothing is written.");
    const bool running = t8e::StageProbe::Running();
    if (!running) {
        if (ImGui::Button("Start stage research##stgr")) t8e::StageProbe::Start();
        Tip("Starts watching. Then close this menu, open the stage select screen and move the cursor over the stages one by one, left to right, then confirm one. Come back here and press Stop. It stops by itself after 10 minutes.");
    } else {
        if (ImGui::Button("Stop stage research##stgr")) t8e::StageProbe::Stop();
        Tip("Stops watching and writes the last line to the log.");
    }
    ImGui::SameLine();
    if (ImGui::SmallButton("Write one report now##stgd")) t8e::StageProbe::DumpNow();
    Tip("Writes one full list of the stage objects, their properties and their numbers right now, without watching. Use it while the stage select screen is open.");
    ImGui::TextDisabled("%s", t8e::StageProbe::Status().c_str());
}

static void EngDrawLog() {
    if (!ImGui::CollapsingHeader("LOG FILE FOR TROUBLESHOOTING (engine & FPS)")) return;
    DrawGfxLogBox(3, "Save a log file of the engine part",
        "ON: one line is written to t8engine.log when the engine part starts, finds or misses a game function, switches something, or fails. OFF: no file.",
        "Use it for one test and send the file if something on this tab does not work.");
    ImGui::PushID("engcnt");
    if (ImGui::Checkbox("Also write frame-rate counters every 5 seconds", &Ex.gfx.logEngCnt)) SaveAllSettings();
    Tip("ON (and the log tickbox above on): a few extra lines every 5 seconds with frame counts and timings, to find out why the frame rate is not what you set. A tiny bit of extra measuring while on.");
    ImGui::PopID();
}

static void EngDrawOnlineSection();   // defined in EngineNetUI.h (needs helpers that come later)
static void DrawGraphicsEngineTab() {
    t8e::Mods* m = t8e::GetMods();
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 42.0f);
    ImGui::TextWrapped("Switches that change the game itself, not only the picture: frame rate, camera, quality, upscaler, lights, show flags and tweaks. Everything is OFF until you tick it.");
    ImGui::PopTextWrapPos();
    ImGui::TextColored(ImVec4(1.0f, 0.75f, 0.3f, 1.0f), "These reach into the game's code. Some of them can cause problems online (for example a desync).");
    Tip("Everything here is OFF by default. Where a switch can matter online, its hover text says so. Turn things on one at a time so you can tell which one caused a problem.");
    EngDrawStatus(m);
    if (m && t8e::LoadsPending()) { ImGui::TextColored(ImVec4(1.0f, 0.75f, 0.3f, 1.0f), "Some saved switches below are still waiting: the game only accepts them once a warm-up or match is running."); Tip("The frame rate, smooth motion, matchmaking fix and input delay are brought back at once. The rest (camera, quality, upscaler, lights, show flags, tweaks) are applied by the game itself, and it only does that while a warm-up or a match is running. Until then the boxes below may look off even though your settings are saved."); }
    {   // what comes back when the game starts
        static const char* modes[] = {"Start with everything OFF (default)", "Bring back everything as I left it", "Bring back only frame rate and smooth motion"};
        ImGui::AlignTextToFramePadding(); ImGui::TextUnformatted("When the game starts:");
        ImGui::SameLine(); ImGui::SetNextItemWidth(ImGui::GetFontSize() * 24.0f);
        if (ImGui::BeginCombo("##engstart", modes[std::clamp(Ex.engStart, 0, 2)])) { for (int i = 0; i < 3; ++i) if (ImGui::Selectable(modes[i], i == Ex.engStart)) { Ex.engStart = i; SaveAllSettings(); } ImGui::EndCombo(); }
        Tip("What the switches on this page do the next time the game starts.\n"
            "- Start with everything OFF (default): every switch starts off and the game runs exactly as it normally does. Turn on what you want each time.\n"
            "- Bring back everything as I left it: every switch and number you had when you closed the game is switched on again by itself, quietly, while the game starts. Nothing to open, nothing to confirm. Some switches can cause problems online, so only use this once you know your settings are safe.\n"
            "- Bring back only frame rate and smooth motion: just the frame rate unlock, its number and the smooth-motion switch come back; the rest start off.\n"
            "Your settings are kept in your settings file as before; this choice only decides what is switched on at start.");
    }
    ImGui::Separator();
    if (m) {
        { t8e::Mods* mm = m;
          EngTimedLine(3, [mm]() { char b[300]; std::snprintf(b, sizeof b, "Delay overview (approximate): a picture every %.1f ms  |  smooth motion adds %.1f ms  |  input delay lock %.1f ms", EngPictureMs(), EngSmoothMs(mm), EngInputMs(mm)); return std::string(b); });
          Tip((std::string("The three numbers that these switches change, in milliseconds. The first is measured, the other two are worked out from your settings. Smaller is better for how fast the game answers you. 'Input delay lock' shows 0 when it is off (the game then uses its own value).") + kEngLineNote).c_str()); }
        EngDrawFps(m); EngDrawInterp(m); EngDrawNetLag(m); EngDrawFov(m); EngDrawQuality(m); EngDrawUpscaler(m); EngDrawLights(m);   // the three that decide how fast the game feels come first
        EngDrawFlags(m); EngDrawPerf(m); EngDrawCommands(m); EngDrawMatchmaking(m);
    } else if (!t8e::Failed()) {
        ImGui::TextDisabled("The switches appear here once the game has loaded far enough (usually a few seconds after the main menu).");
    }
    EngDrawOnlineSection();
    EngDrawLog();
    ImGui::Spacing();
    if (GfxResetButton("Reset this tab##engreset", "Every switch on this tab back to OFF / game default, and the engine log turned off. Other Graphics tabs are not touched.")) {
        t8e::StageProbe::Stop(); t8e::ResetToDefaults(); { const int k = Ex.enet.key; Ex.enet = EngNetCfg(); Ex.enet.key = k; } Ex.gfx.logEng = false; Ex.gfx.logEngCnt = false; Ex.gfx.logEngDir.clear(); engCmdBuf[0] = 0;
        SaveAllSettings();
    }
}
