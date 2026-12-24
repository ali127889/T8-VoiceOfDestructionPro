#pragma once
// ---------------------------------------------------------------- GRAPHICS > "Info overlay": live numbers drawn on the game screen
// One box (an OvCfg like the scoreboard and the other boxes, so its hover toolbar, drag, stretch, pin and text style work the same way) with the rows the person ticked.
// The numbers come from the engine part (dll/Engine/EngineInfo.*) and from what the mod already knows (voice connection, settings). Nothing here changes the game.
// Cheap by design: the rows are rebuilt a few times a second (not every frame), the slow lookups run once on their own thread, and nothing is measured while the overlay is hidden.
// Included inside GfxUI.h after EngineUI.h. Settings: Ex.eov (ExtrasState.h), saved as x_gfx_ov_*.

struct EngRowDef { const char* name; const char* shortName; const char* tip; int group; bool def; };
static const char* const kEngGroupNames[] = {"Speed (frames)", "Picture and upscaler", "Game and match", "Your computer", "Versions and health"};
static const EngRowDef kEngRows[] = {
    // 0 Speed
    {"Frames per second", "FPS", "How many pictures the game draws each second (the average of the last second).", 0, true},
    {"Frame time", "Frame time", "How long one picture takes, in milliseconds. 16.7 ms = 60 fps, 8.3 ms = 120 fps.", 0, true},
    {"Slowest 1 % of frames", "1% low", "The frame rate of the slowest 1 % of the last few seconds. A low number here means stutter even when the average looks fine.", 0, true},
    {"Slowest 0.1 % of frames", "0.1% low", "The frame rate of the slowest 0.1 % of the last few seconds (the very worst hitches).", 0, false},
    {"Slowest single frame", "Worst frame", "The longest single frame in the last few seconds, in milliseconds. A big number means a freeze or hitch happened.", 0, false},
    {"Frame-time graph", "Graph", "A small line graph of the last 120 frames. A flat line = smooth. Spikes = hitches.", 0, false},
    {"Frame limit", "Limit", "The frame limit set in Engine & FPS: your number, or 'game default' when the unlock is off.", 0, false},
    {"Game steps per second", "Game steps", "How many times per second the game's own logic runs. 60 is normal for Tekken 8.", 0, false},
    {"Cost of this overlay", "Overlay cost", "How long this overlay takes to draw, in milliseconds per frame. Should stay far below 0.1.", 0, false},
    // 1 Picture
    {"Upscaler", "Upscaler", "Whether the FSR or DLSS upscaler of the Engine & FPS tab is on, which one, and its quality.", 1, false},
    {"Render size", "Render size", "How big the picture is drawn before it is scaled to your screen (the game's resolution scale in %, and the size that gives).", 1, false},
    {"Screen size", "Screen", "The size of the game window in pixels.", 1, false},
    {"DLSS (this game and your PC)", "DLSS", "Whether this game contains NVIDIA DLSS, whether your PC can use it, and the version of the DLSS file.", 1, false},
    {"FSR (AMD upscaler)", "FSR", "Which FSR is running, and whether the AMD file this mod needs for FSR 4 is present.", 1, false},
    {"Anti-aliasing", "Anti-aliasing", "The edge smoothing chosen in the Engine & FPS tab ('game default' when you have not changed it).", 1, false},
    {"Light and reflection quality", "Lighting", "The global illumination and reflection quality / method chosen in the Engine & FPS tab.", 1, false},
    {"Field of view and aspect ratio", "Camera", "The camera field of view and aspect ratio from the Engine & FPS tab (and what the game itself asks for).", 1, false},
    {"View mode and show flags", "View", "Lit or unlit view, and how many show flags (parts of the picture) you switched off or on.", 1, false},
    // 2 Game and match
    {"Match type", "Match", "Whether you are in an online match, offline, or in the menus, and whether a fight is running.", 2, false},
    {"Input delay lock", "Input delay", "The input delay lock of the Engine & FPS tab: offline and online settings, and which one is in use right now.", 2, false},
    {"Ping to the opponent", "Ping", "The round-trip time to your opponent in an online match (needs their voice mod, like the connection panel).", 2, false},
    {"Packet loss", "Loss", "How much of the connection test to your opponent is lost, in %.", 2, false},
    {"Jitter", "Jitter", "How much the ping jumps around, in milliseconds (the average change between readings).", 2, false},
    {"Matchmaking fix", "Matchmaking fix", "Whether the matchmaking fix is on and how many stuck searches it has restarted.", 2, false},
    {"Performance tweaks", "Tweaks", "Which performance tweaks of the Engine & FPS tab are on.", 2, false},
    {"Lights and HUD", "Lights / HUD", "Which light and HUD changes of the Engine & FPS tab are on.", 2, false},
    {"Smooth motion", "Smooth motion", "Whether the in-between pictures (interpolation) are on.", 2, false},
    // 3 Computer
    {"Game processor use", "CPU", "How much of your processor this game uses (all cores together).", 3, false},
    {"Game memory", "Memory", "How much memory this game uses.", 3, false},
    {"Video memory", "Video memory", "How much video memory this game uses, and how much Windows allows it.", 3, false},
    {"Graphics card", "Graphics card", "The name of your graphics card.", 3, false},
    {"Graphics driver", "Driver", "The version of your graphics driver.", 3, false},
    {"Clock", "Time", "The time of day on your PC. Handy on a stream or in a recording.", 3, false},
    // 4 Versions and health
    {"Mod version", "Mod", "The version of this mod and its build.", 4, false},
    {"Engine part status", "Engine", "Where the engine part (Engine & FPS) is: starting, ready, or a problem.", 4, false},
    {"Game functions found", "Functions found", "How many of the game's functions the engine part found. A game update can make some disappear.", 4, false},
    {"Game version", "Game file", "The version and date of the game's own file.", 4, false},
    {"Engine hooks in use", "Hooks", "Which parts of the game the engine part is attached to right now. 'none' means the game runs completely untouched.", 4, false},
    {"Latest engine message", "Last message", "The last thing the engine part reported.", 4, false},
};
static constexpr int kEngRowCount = static_cast<int>(sizeof(kEngRows) / sizeof(kEngRows[0]));
static bool EngRowOn(int id) { const std::string& r = Ex.eov.rows; return id < static_cast<int>(r.size()) ? r[static_cast<size_t>(id)] == '1' : kEngRows[id].def; }
static void EngRowSet(int id, bool on) {
    std::string& r = Ex.eov.rows;
    while (static_cast<int>(r.size()) < kEngRowCount) r.push_back(kEngRows[r.size()].def ? '1' : '0');
    r[static_cast<size_t>(id)] = on ? '1' : '0';
}
struct EngRowPreset { const char* name; const char* tip; std::vector<int> rows; };
static const std::vector<EngRowPreset>& EngRowPresets() {
    static const std::vector<EngRowPreset> p = {
        {"Standard: FPS, frame time, 1% low", "The usual three numbers.", {0, 1, 2}},
        {"Just the frame rate", "Only FPS and frame time.", {0, 1}},
        {"Frame times in detail", "FPS, frame time, 1% and 0.1% lows, the slowest frame, the graph and the game steps.", {0, 1, 2, 3, 4, 5, 7}},
        {"Upscaler check", "FPS plus everything about FSR / DLSS: which one, quality, render size, versions.", {0, 1, 9, 10, 11, 12, 13, 14}},
        {"Online match", "FPS, match type, input delay, ping, loss, jitter and the matchmaking fix.", {0, 1, 18, 19, 20, 21, 22, 23}},
        {"Computer load", "FPS, processor, memory, video memory, graphics card and driver.", {0, 1, 27, 28, 29, 30, 31}},
        {"Everything", "Every row. A long list: make the overlay smaller or use the one-line layout.", {}},
        {"Nothing", "No rows. Tick the ones you want below.", {}},
    };
    return p;
}

// ---- the numbers (rebuilt a few times a second) -----------------------------------------------------------------
struct EngLine { int group = 0; std::string label, value; int sev = 0; bool graph = false; float lw = 0, vw = 0; };   // sev: 0 normal, 1 amber, 2 red
static std::vector<EngLine> engLines;
static uint64_t engBuiltAt = 0, engPreviewUntil = 0, engSaveAt = 0;
static float engCostMs = 0;
static std::string EngFmt(const char* fmt, ...) { char b[256]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); return b; }
static const char* const kEngQuality[] = {"game default", "Low", "Medium", "High", "Epic", "Cinematic"};
static const char* const kEngAa[] = {"game default", "off", "FXAA", "TAA", "MSAA", "TSR", "FSR / DLSS"};
static const char* const kEngGiMethod[] = {"game default", "none", "Lumen", "SSGI"};
static const char* const kEngRefMethod[] = {"game default", "none", "Lumen", "SSR"};
static const char* const kEngUpQuality[] = {"native", "Quality", "Balanced", "Performance"};
static std::string EngYesNo(bool on) { return on ? "on" : "off"; }
static void EngBuildLines(const ImGuiIO& io) {
    engLines.clear();
    t8e::Mods* m = t8e::GetMods();
    const bool warn = Ex.eov.warn;
    const auto need = [](int id) { return EngRowOn(id); };
    t8e::Info::FrameStats fs;
    if (need(0) || need(1) || need(2) || need(3) || need(4) || need(7)) fs = t8e::Info::Frames();
    static t8e::Info::Computer comp; static uint64_t compAt = 0;
    const uint64_t now = GetTickCount64();
    if ((need(27) || need(28) || need(29)) && now - compAt >= 1000) { compAt = now; comp = t8e::Info::SampleComputer(); }
    t8e::Info::Versions ver;
    if (need(12) || need(13) || need(30) || need(31) || need(36)) ver = t8e::Info::GetVersions();
    VoiceChat::PeerView peer; bool havePeer = false;
    if (need(20) || need(21) || need(22)) { std::lock_guard lock(VoiceChat::presentationMutex); peer = VoiceChat::peerView; havePeer = peer.connected && peer.ping >= 0; }
    static std::deque<int> pings; static uint64_t pingAt = 0;
    if (need(22) && havePeer && now - pingAt >= 400) { pingAt = now; pings.push_back(peer.ping); while (pings.size() > 21) pings.pop_front(); }
    if (!havePeer && !pings.empty() && need(22)) pings.clear();
    const bool online = VoiceChat::onlineMatchOpen.load() || VoiceChat::matchVoicePair.present;
    const float target = m && m->fps->Enabled() ? static_cast<float>(m->fps->Fps()) : 0.0f;
    for (int id = 0; id < kEngRowCount; ++id) {
        if (!need(id)) continue;
        EngLine l; l.group = kEngRows[id].group; l.label = kEngRows[id].shortName; std::string& v = l.value;
        const auto engineOnly = [&]() { v = "engine part not ready"; };
        switch (id) {
        case 0: if (fs.valid) { v = EngFmt("%.0f", fs.fps); if (target > 0) l.sev = fs.fps < target * 0.6f ? 2 : fs.fps < target * 0.9f ? 1 : 0; else l.sev = fs.fps < 30 ? 2 : fs.fps < 45 ? 1 : 0; } else v = "..."; break;
        case 1: v = fs.valid ? EngFmt("%.1f ms", fs.ms) : "..."; break;
        case 2: if (fs.valid) { v = EngFmt("%.0f", fs.low1); l.sev = fs.low1 < fs.fps * 0.5f ? 1 : 0; } else v = "..."; break;
        case 3: v = fs.valid ? EngFmt("%.0f", fs.low01) : "..."; break;
        case 4: if (fs.valid) { v = EngFmt("%.1f ms", fs.worstMs); l.sev = fs.worstMs > 100 ? 2 : fs.worstMs > 50 ? 1 : 0; } else v = "..."; break;
        case 5: l.graph = true; break;
        case 6: if (!m) engineOnly(); else v = m->fps->Enabled() ? EngFmt("%d fps (%s)", m->fps->Fps(), m->fps->Precise() ? "precise limiter" : "game limiter") : "game default"; break;
        case 7: v = fs.valid ? EngFmt("%.0f / s", fs.ticksPerSec) : "..."; break;
        case 8: v = EngFmt("%.3f ms", engCostMs); break;
        case 9: if (!m) { engineOnly(); break; } else { auto& u = *m->upscaling; v = u.Enabled() ? std::string(u.UsesDlss() ? "DLSS " : "FSR ") + kEngUpQuality[std::clamp(u.Quality(), 0, 3)] : "off"; if (u.Enabled()) { const std::string st = u.StatusText(); if (st.rfind("Not running", 0) == 0 || st.find("not supported") != std::string::npos || st.find("missing") != std::string::npos) { v += " (not running)"; l.sev = 1; } } } break;
        case 10: { const float pct = t8e::Info::ScreenPercentage(); if (pct > 0.0f) v = EngFmt("%.0f %%  (about %.0f x %.0f)", pct, io.DisplaySize.x * pct / 100.0f, io.DisplaySize.y * pct / 100.0f); else v = "reading..."; } break;
        case 11: v = EngFmt("%.0f x %.0f", io.DisplaySize.x, io.DisplaySize.y); break;
        case 12: v = EngDlssText(ver); break;
        case 13: if (!m) { engineOnly(); break; } else { const int run = m->fsr->RunningMajorVersion(); v = run > 0 && m->upscaling->Enabled() && !m->upscaling->UsesDlss() ? EngFmt("FSR %d running", run) : m->upscaling->Enabled() && !m->upscaling->UsesDlss() ? "waiting for the game to use it" : "off"; v += ver.ready ? ", AMD file: " + ver.amdFile.substr(0, ver.amdFile.find(' ') == std::string::npos ? ver.amdFile.size() : ver.amdFile.find(',') == std::string::npos ? ver.amdFile.size() : ver.amdFile.find(',')) : ""; } break;
        case 14: v = m ? kEngAa[std::clamp(m->graphics->AntiAliasingChoice(), 0, 6)] : "engine part not ready"; break;
        case 15: if (!m) { engineOnly(); break; } else { auto& g = *m->graphics; v = EngFmt("light %s (%s), reflections %s (%s)", kEngQuality[std::clamp(g.GiQuality() + 1, 0, 5)], kEngGiMethod[std::clamp(g.GiMethod() + 1, 0, 3)], kEngQuality[std::clamp(g.ReflectionQuality() + 1, 0, 5)], kEngRefMethod[std::clamp(g.ReflectionMethod() + 1, 0, 3)]); } break;
        case 16: if (!m) { engineOnly(); break; } else { auto& f = *m->fov; const float want = f.m_wantedFOV.load(), game = f.m_gameFov.load(), ar = f.m_cameraAspectRatio.load(); if (f.m_enabled.load() && want > 0) v = EngFmt("%.0f degrees", want); else v = game > 0 ? EngFmt("%.0f degrees (game's own)", game) : "game's own"; if (f.m_enabled.load() && ar > 0) v += EngFmt(", ratio %.2f", ar); } break;
        case 17: if (!m) { engineOnly(); break; } else { int changed = 0; for (int i = 0; i < t8e::ShowFlags::FlagCount; ++i) if (m->flags->Changed(i)) ++changed; v = std::string(m->flags->ViewMode() == 2 ? "unlit" : "lit") + EngFmt(", %d flag%s changed", changed, changed == 1 ? "" : "s"); } break;
        case 18: v = online ? "online match" : "offline / menus"; if (m && m->gameplay->PlayersValidCached()) v += ", in a fight"; break;
        case 19: if (!m) { engineOnly(); break; } else { auto& n = *m->networkLag; const auto one = [&](int w) { return n.Enabled(w) ? EngFmt("%d frame%s", n.Frames(w), n.Frames(w) == 1 ? "" : "s") : std::string("off"); }; v = "offline " + one(0) + ", online " + one(1); const int used = t8e::NetworkLag::OnlineNow() ? 1 : 0; if (n.Enabled(used)) v += used ? " (online in use)" : " (offline in use)"; } break;
        case 20: v = havePeer ? EngFmt("%d ms", peer.ping) : "no opponent"; if (havePeer) l.sev = peer.ping > 150 ? 2 : peer.ping > 90 ? 1 : 0; break;
        case 21: if (havePeer && peer.qualityLocal >= 0) { const float loss = (1.0f - std::clamp(peer.qualityLocal, 0.0f, 1.0f)) * 100.0f; v = EngFmt("%.1f %%", loss); l.sev = loss > 5.0f ? 2 : loss > 1.0f ? 1 : 0; } else v = "no opponent"; break;
        case 22: if (havePeer && pings.size() > 1) { float s = 0; for (size_t i = 1; i < pings.size(); ++i) s += std::fabs(static_cast<float>(pings[i] - pings[i - 1])); const float j = s / static_cast<float>(pings.size() - 1); v = EngFmt("%.0f ms", j); l.sev = j > 30 ? 2 : j > 15 ? 1 : 0; } else v = havePeer ? "measuring..." : "no opponent"; break;
        case 23: if (!m) { engineOnly(); break; } else v = !m->matchmaking->Available() ? "not found in this game version" : m->matchmaking->Enabled() ? EngFmt("on, %d restart%s", m->matchmaking->Fixes(), m->matchmaking->Fixes() == 1 ? "" : "s") : "off"; break;
        case 24: if (!m) { engineOnly(); break; } else { auto& p = *m->performance; std::string t; const auto add = [&](bool on, const std::string& s) { if (on) t += (t.empty() ? "" : ", ") + s; }; add(p.m_defaultMaterials.load(), EngFmt("plain materials (%d)", p.m_replacedCount.load())); add(p.m_disableEffects.load(), "no effects"); add(p.m_simplifiedStage, "simple stage"); add(p.m_disableAllLights, "no lights"); add(p.m_disableClothPhysics, "no cloth"); add(p.m_disableCameraShakes, "no shake"); v = t.empty() ? "none" : t; } break;
        case 25: if (!m) { engineOnly(); break; } else { auto& g = *m->graphics; std::string t; const auto add = [&](bool on, const char* s) { if (on) t += (t.empty() ? "" : ", ") + std::string(s); }; add(g.CharacterLightsOff(), "fighter lights off"); add(g.WaterLightingOff(), "water lights off"); add(g.OtherLightsOff(), "other lights off"); add(g.CustomLightColour(), "own light colour"); add(g.HideHud(), "HUD hidden"); add(g.GlassFixOn(), "glass fix"); add(g.PostProcessingOff(), "post-processing off"); v = t.empty() ? "none" : t; } break;
        case 26: v = m ? EngYesNo(m->interpolation->Enabled()) : "engine part not ready"; break;
        case 27: if (comp.ok) { v = EngFmt("%.0f %%", comp.cpuPct); l.sev = comp.cpuPct > 90 ? 1 : 0; } else v = "..."; break;
        case 28: v = comp.memoryMb > 0 ? EngFmt("%.1f GB", comp.memoryMb / 1024.0f) : "..."; break;
        case 29: if (comp.vramOk) { v = EngFmt("%.1f / %.1f GB", comp.vramUsedMb / 1024.0f, comp.vramBudgetMb / 1024.0f); l.sev = comp.vramUsedMb > comp.vramBudgetMb * 0.95f ? 2 : comp.vramUsedMb > comp.vramBudgetMb * 0.85f ? 1 : 0; } else v = "..."; break;
        case 30: v = ver.ready ? (ver.gpu.empty() ? "unknown" : ver.gpu) : "looking..."; break;
        case 31: v = ver.ready ? (ver.driver.empty() ? "unknown" : ver.driver) : "looking..."; break;
        case 32: v = gfx::LogStamp(false); break;
        case 33: v = globals::appVersion + " (build " + std::string(kBuildTag) + ")"; break;
        case 34: v = t8e::StatusLine(); break;
        case 35: { const auto rep = t8e::AddressReport(); int ok = 0; for (const auto& a : rep) if (a.second) ++ok; v = EngFmt("%d of %d", ok, static_cast<int>(rep.size())); l.sev = ok < static_cast<int>(rep.size()) ? 1 : 0; } break;
        case 36: v = ver.ready ? ver.exe : "looking..."; break;
        case 37: if (!m) { engineOnly(); break; } else { std::string t; const auto add = [&](bool on, const char* s) { if (on) t += (t.empty() ? "" : ", ") + std::string(s); }; add(m->gameplay->Engaged(), "game steps"); add(m->fov->m_hook != nullptr, "camera"); add(m->networkLag->AnyEnabled(), "input delay"); add(m->matchmaking->Enabled(), "matchmaking"); add(m->interpolation->Enabled(), "smooth motion"); add(m->upscaling->Enabled(), "upscaler"); add(m->fps->Enabled(), "frame limit"); v = t.empty() ? "none (the game is untouched)" : t; } break;
        case 38: { const auto rec = t8e::LogRecent(); v = rec.empty() ? "nothing yet" : rec.back().substr(0, 70); } break;
        default: break;
        }
        engLines.push_back(std::move(l));
    }
    (void)warn;
}

// ---- the drawing ------------------------------------------------------------------------------------------------
struct EngSlideState { ImVec2 cur{0, 0}, target{0, 0}, lastMn{-9, -9}, lastMx{-9, -9}; bool curInit = false, targetOk = false; };   // one per box that slides away from other overlays
static EngSlideState engInfoSlide;
static bool EngHit(ImVec2 a0, ImVec2 a1, ImVec2 b0, ImVec2 b1) { return a0.x < b1.x && a1.x > b0.x && a0.y < b1.y && a1.y > b0.y; }
// Where the box goes when other overlays are in the way: the nearest free place (or the chosen direction first). Returns the wanted top-left; 'base' when nothing is in the way.
static ImVec2 EngSlideTarget(EngSlideState& st, ImVec2 base, float w, float h, const ImGuiIO& io, int mode) {
    const float gap = 6.0f; const ImVec2 b1(base.x + w, base.y + h);
    std::vector<std::pair<ImVec2, ImVec2>> blockers; const auto isMe = [&](const std::pair<ImVec2, ImVec2>& r) { return std::fabs(r.first.x - st.lastMn.x) < 3.0f && std::fabs(r.first.y - st.lastMn.y) < 3.0f && std::fabs(r.second.x - st.lastMx.x) < 3.0f && std::fabs(r.second.y - st.lastMx.y) < 3.0f; };   // the box's own rectangle from the last frame is not an obstacle
    for (const auto& r : ovBusyPrev) if (!isMe(r) && EngHit(base, b1, r.first, r.second)) blockers.push_back(r);
    if (blockers.empty()) { st.targetOk = false; return base; }
    const auto free = [&](ImVec2 p) {
        if (p.x < 0 || p.y < 0 || p.x + w > io.DisplaySize.x || p.y + h > io.DisplaySize.y) return false;
        for (const auto& r : ovBusyPrev) if (!isMe(r) && EngHit(p, ImVec2(p.x + w, p.y + h), ImVec2(r.first.x - gap, r.first.y - gap), ImVec2(r.second.x + gap, r.second.y + gap))) return false;
        return true;
    };
    if (st.targetOk && free(st.target) && std::fabs(st.target.x - base.x) + std::fabs(st.target.y - base.y) < io.DisplaySize.x) return st.target;   // the last choice still works: keep it (no jumping around)
    struct Cand { ImVec2 p; int dir; };   // dir: 2 right, 3 left, 4 down, 5 up
    std::vector<Cand> cands;
    for (const auto& r : ovBusyPrev) {
        if (isMe(r)) continue;
        cands.push_back({ImVec2(r.second.x + gap, base.y), 2}); cands.push_back({ImVec2(r.first.x - w - gap, base.y), 3});
        cands.push_back({ImVec2(base.x, r.second.y + gap), 4}); cands.push_back({ImVec2(base.x, r.first.y - h - gap), 5});
    }
    const Cand* best = nullptr; float bestD = 1e9f; const Cand* bestPref = nullptr; float bestPrefD = 1e9f;
    for (const Cand& c : cands) {
        if (!free(c.p)) continue;
        const float d = std::fabs(c.p.x - base.x) + std::fabs(c.p.y - base.y);
        if (d < bestD) { bestD = d; best = &c; }
        if (c.dir == mode && d < bestPrefD) { bestPrefD = d; bestPref = &c; }
    }
    const Cand* pick = (mode >= 2 && bestPref) ? bestPref : best;
    if (!pick) { st.targetOk = false; return base; }   // no free place at all: stay where it is
    st.target = pick->p; st.targetOk = true;
    return pick->p;
}
static std::string EngCutToWidth(ImFont* font, float sz, const std::string& s, float maxW) {   // keeps a very long value inside the screen
    if (font->CalcTextSizeA(sz, FLT_MAX, 0.0f, s.c_str()).x <= maxW) return s;
    std::string t = s; while (t.size() > 4 && font->CalcTextSizeA(sz, FLT_MAX, 0.0f, (t + "...").c_str()).x > maxW) t.pop_back();
    return t + "...";
}
static void EngInfoDraw(const ImGuiIO& io, ImFont*) {
    EngOvCfg& e = Ex.eov; OvCfg& c = e.box;
    const uint64_t now = GetTickCount64();
    const bool preview = now < engPreviewUntil;
    if (!c.on && !preview) { t8e::Info::SetActive(false); engLines.clear(); engInfoSlide.curInit = false; return; }
    if (io.DisplaySize.x <= 0 || io.DisplaySize.y <= 0) return;
    const auto q0 = std::chrono::steady_clock::now();
    t8e::Info::SetActive(true);
    const int upd = std::clamp(e.upd, 100, 2000);
    static std::string lastRows; static int lastUpd = 0;
    if (engLines.empty() || now - engBuiltAt >= static_cast<uint64_t>(upd) || lastRows != e.rows) { engBuiltAt = now; lastRows = e.rows; lastUpd = upd; EngBuildLines(io); }
    ImDrawList* dl = ImGui::GetForegroundDrawList(); ImFont* font = ChatFontFor(c.fstyle, ImGui::GetFont());
    const float base = ImGui::GetFontSize() * std::clamp(c.size, 50, 400) / 100.0f, pad = base * 0.5f, rowGap = base * 0.18f, colGap = base * 1.0f;
    // what to draw: the rows, or a hint when nothing is ticked
    std::vector<EngLine> hint; const std::vector<EngLine>* L = &engLines;
    if (engLines.empty()) { EngLine h; h.label = "Info overlay"; h.value = "no rows ticked"; hint.push_back(h); L = &hint; }
    if (engLines.empty() && !isOpen && !preview) return;
    const bool oneLine = e.layout == 1;
    // measure
    const float graphH = base * 2.6f * std::clamp(e.graphH, 50, 300) / 100.0f;
    float labW = 0, valW = 0; bool anyGraph = false; std::string joined; std::vector<std::string> vals; vals.reserve(L->size());
    const float maxText = io.DisplaySize.x * 0.9f;
    for (const EngLine& l : *L) {
        vals.push_back(l.graph ? std::string() : EngCutToWidth(font, base, l.value, maxText * 0.7f));
        if (l.graph) { anyGraph = true; continue; }
        const float lw = e.labels ? font->CalcTextSizeA(base, FLT_MAX, 0.0f, l.label.c_str()).x : 0.0f, vw = font->CalcTextSizeA(base, FLT_MAX, 0.0f, vals.back().c_str()).x;
        labW = (std::max)(labW, lw); valW = (std::max)(valW, vw);
        if (oneLine) joined += (joined.empty() ? "" : "   |   ") + (e.labels ? l.label + " " : std::string()) + vals.back();
    }
    float w, h = pad * 2.0f; const float titleH = base * 0.75f;
    if (oneLine) { const float tw = font->CalcTextSizeA(base, FLT_MAX, 0.0f, joined.c_str()).x; w = (std::min)(tw + pad * 2.0f, io.DisplaySize.x - 4.0f); h = pad * 2.0f + base; }
    else {
        w = pad * 2.0f + labW + (e.labels && labW > 0 ? colGap : 0.0f) + valW; if (anyGraph) w = (std::max)(w, base * 13.0f);
        int lastGroup = -1; bool first = true;
        for (const EngLine& l : *L) { if (e.titles && l.group != lastGroup && !l.graph) { h += (first ? 0.0f : rowGap) + titleH; } lastGroup = l.group; h += (first ? 0.0f : rowGap) + (l.graph ? graphH : base); first = false; }
    }
    if (c.w > 0) w = (std::max)(w, (std::min)(io.DisplaySize.x * c.w / 100.0f, io.DisplaySize.x));
    ImVec2 mn(io.DisplaySize.x * c.x / 100.0f - w * 0.5f, io.DisplaySize.y * c.y / 100.0f);
    mn.x = std::clamp(mn.x, 0.0f, (std::max)(0.0f, io.DisplaySize.x - w)); mn.y = std::clamp(mn.y, 0.0f, (std::max)(0.0f, io.DisplaySize.y - h));
    // slide away from other overlays (only while the menu is closed and the pointer is not on the box)
    if (!engInfoSlide.curInit) { engInfoSlide.cur = mn; engInfoSlide.curInit = true; }
    const bool hover = ovLiveActive && io.MousePos.x >= engInfoSlide.cur.x && io.MousePos.x <= engInfoSlide.cur.x + w && io.MousePos.y >= engInfoSlide.cur.y && io.MousePos.y <= engInfoSlide.cur.y + h;
    ImVec2 want = mn;
    if (!isOpen && !hover && e.slide > 0 && !preview) want = EngSlideTarget(engInfoSlide, mn, w, h, io, e.slide == 1 ? 0 : e.slide);
    else engInfoSlide.targetOk = false;
    if (isOpen || hover || preview || e.slide == 0) engInfoSlide.cur = mn;
    else { const float k = std::clamp(io.DeltaTime * 12.0f, 0.0f, 1.0f); engInfoSlide.cur.x += (want.x - engInfoSlide.cur.x) * k; engInfoSlide.cur.y += (want.y - engInfoSlide.cur.y) * k; if (std::fabs(want.x - engInfoSlide.cur.x) < 0.5f && std::fabs(want.y - engInfoSlide.cur.y) < 0.5f) engInfoSlide.cur = want; }
    mn = ImVec2(std::round(engInfoSlide.cur.x), std::round(engInfoSlide.cur.y)); const ImVec2 mx(mn.x + w, mn.y + h);
    engInfoSlide.lastMn = mn; engInfoSlide.lastMx = mx;   // so the box knows its own rectangle from the last frame and does not treat it as something in the way (it then comes back when the camera window is gone)
    // background and border
    const int a = std::clamp(c.alpha, 10, 100); const float rad = static_cast<float>(c.round) * base / 16.0f;
    if (c.bgAlpha > 0) dl->AddRectFilled(mn, mx, OvPack(c.bg, c.bgAlpha * a / 100), rad);
    if (c.border) dl->AddRect(mn, mx, OvPack(c.borderCol, a), rad, 0, (std::max)(1.0f, base / 12.0f));
    const ImU32 txt = OvPack(c.col, a), dim = OvPack(c.col, a * 65 / 100), shadow = IM_COL32(0, 0, 0, 160 * a / 100);
    const ImU32 amber = IM_COL32(255, 190, 60, 255 * a / 100), red = IM_COL32(255, 90, 90, 255 * a / 100);
    const auto text = [&](ImVec2 p, const std::string& s, ImU32 col, float sz) { dl->AddText(font, sz, ImVec2(p.x + 1, p.y + 1), shadow, s.c_str()); AddStyledText(dl, font, sz, p, col, s.c_str(), 0.0f, c.fstyle); };
    if (oneLine) text(ImVec2(mn.x + pad, mn.y + pad), EngCutToWidth(font, base, joined, w - pad * 2.0f), txt, base);
    else {
        float y = mn.y + pad; int lastGroup = -1; bool first = true; size_t idx = 0;
        for (const EngLine& l : *L) {
            if (e.titles && l.group != lastGroup && !l.graph) { if (!first) y += rowGap; text(ImVec2(mn.x + pad, y), kEngGroupNames[std::clamp(l.group, 0, 4)], dim, base * 0.75f); y += titleH; first = false; }
            lastGroup = l.group;
            if (!first) y += (e.titles && idx > 0 && false) ? 0.0f : rowGap; first = false;
            if (l.graph) {
                float g[120]; const int n = t8e::Info::Graph(g, 120); const ImVec2 g0(mn.x + pad, y), g1(mx.x - pad, y + graphH);
                dl->AddRectFilled(g0, g1, IM_COL32(0, 0, 0, 70 * a / 100), base * 0.2f);
                float top = 20.0f; for (int i = 0; i < n; ++i) top = (std::max)(top, g[i]); top = std::ceil(top * 1.1f / 8.0f) * 8.0f;
                if (16.7f < top) { const float yy = g1.y - (g1.y - g0.y) * 16.7f / top; dl->AddLine(ImVec2(g0.x, yy), ImVec2(g1.x, yy), IM_COL32(255, 255, 255, 40 * a / 100), 1.0f); }
                if (n > 1) {
                    static ImVec2 pts[120]; for (int i = 0; i < n; ++i) pts[i] = ImVec2(g0.x + (g1.x - g0.x) * static_cast<float>(i) / static_cast<float>(n - 1), g1.y - (g1.y - g0.y) * (std::min)(g[i], top) / top);
                    dl->AddPolyline(pts, n, txt, ImDrawFlags_None, (std::max)(1.0f, base / 10.0f));
                    if (e.warn) for (int i = 1; i < n; ++i) if (g[i] > 33.4f) dl->AddLine(pts[i - 1], pts[i], g[i] > 50.0f ? red : amber, (std::max)(1.5f, base / 8.0f));
                }
                char mxl[24]; snprintf(mxl, sizeof mxl, "%.0f ms", top); text(ImVec2(g0.x + 3.0f, g0.y + 1.0f), mxl, dim, base * 0.6f);
                y += graphH; ++idx; continue;
            }
            const ImU32 vc = (e.warn && l.sev == 2) ? red : (e.warn && l.sev == 1) ? amber : txt;
            if (e.labels) text(ImVec2(mn.x + pad, y), l.label, dim, base);
            const float vw = font->CalcTextSizeA(base, FLT_MAX, 0.0f, vals[idx].c_str()).x;
            text(ImVec2(mx.x - pad - vw, y), vals[idx], vc, base);
            y += base; ++idx;
        }
    }
    // moving, stretching, pin and toolbar: only while the menu is open (or in the game when that is allowed and the live mouse is on)
    const bool canTouch = isOpen || (e.liveDrag && ovLiveActive);
    if (canTouch) {
        const bool over = io.MousePos.x >= mn.x && io.MousePos.x <= mx.x && io.MousePos.y >= mn.y && io.MousePos.y <= mx.y;
        if (over && !c.pin && !io.WantCaptureMouse && io.MouseWheel != 0.0f) {   // the mouse wheel (and a touchpad pinch, which Windows sends as Ctrl + wheel) makes the overlay bigger or smaller
            const int step = io.KeyCtrl ? 4 : 8; c.size = std::clamp(c.size + (io.MouseWheel > 0 ? step : -step), 50, 400); engSaveAt = now + 500;
        }
        OvInteract(c, mn, mx, preview);
    }
    if (engSaveAt && now >= engSaveAt && !ImGui::IsMouseDown(0)) { engSaveAt = 0; SaveAllSettings(); }
    const float ms = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - q0).count();
    engCostMs = engCostMs <= 0 ? ms : engCostMs * 0.95f + ms * 0.05f;
}
static void EngOvToggle() {
    Ex.eov.box.on = !Ex.eov.box.on; SaveAllSettings();
    Notify(Ex.eov.box.on ? "INFO OVERLAY ON" : "INFO OVERLAY OFF", "", 1.5);
}

// ---- the tab ----------------------------------------------------------------------------------------------------
static void EngOvReset() {
    const int key = Ex.eov.key; Ex.eov = EngOvCfg(); Ex.eov.key = key; engLines.clear(); engInfoSlide = EngSlideState(); SaveAllSettings();
}
// The LOOK and MOVE sections of the info overlay (size, opacity, text, font, colours, position, drag). Shown on the Info overlay tab and in FPS & ENGINE > Frame rate: one setting, two places.
static void EngOvLookSections() {
    EngOvCfg& e = Ex.eov; OvCfg& c = e.box; const EngOvCfg def;
    if (ImGui::CollapsingHeader("LOOK: layout, size, colours")) {
        static const char* const lay[] = {"List: names on the left, numbers on the right", "One line: everything in a single row"};
        ImGui::SetNextItemWidth(340.0f); int l2 = std::clamp(e.layout, 0, 1);
        if (ImGui::Combo("Layout##engovlay", &l2, lay, 2)) { e.layout = l2; SaveAllSettings(); }
        Tip("List: one row per number, names on the left and numbers lined up on the right (the frame-time graph only shows in this layout). One line: all numbers in a single row; best with only a few rows.");
        if (ImGui::Checkbox("Show the names in front of the numbers##engovlab", &e.labels)) SaveAllSettings();
        Tip("ON (default): 'FPS 144'. OFF: just the numbers, for a very small overlay.");
        if (ImGui::Checkbox("Show the group titles (list layout)##engovtit", &e.titles)) SaveAllSettings();
        Tip("OFF by default. Adds a small title above each group of rows: Speed, Picture and upscaler, Game and match, and so on.");
        if (ImGui::Checkbox("Turn bad numbers amber or red##engovwarn", &e.warn)) SaveAllSettings();
        Tip("OFF by default. A number turns amber (watch it) or red (a problem): a frame rate far under your limit, a high ping, packet loss, a nearly full video memory, a frozen frame.");
        static const int kUpd[] = {100, 250, 500, 1000, 2000}; static const char* const updNames[] = {"Very fast (100 ms)", "Fast (250 ms, default)", "Calm (500 ms)", "Slow (1 second)", "Very slow (2 seconds)"};
        int ui = 1; for (int i = 0; i < 5; ++i) if (kUpd[i] == e.upd) ui = i;
        ImGui::SetNextItemWidth(260.0f); if (ImGui::Combo("How often the numbers change##engovupd", &ui, updNames, 5)) { e.upd = kUpd[ui]; SaveAllSettings(); }
        Tip("How often the numbers are read and redrawn. A calmer setting is easier to read. The frame-time graph always moves every frame.");
        if (OvRSlider("Graph height##engovgr", &e.graphH, 50, 300, def.graphH, "%d%%")) SaveAllSettings(); Tip("How tall the frame-time graph is, if you ticked it.");
        ImGui::Spacing();
        ImGui::SetNextItemWidth(240);
        if (ImGui::BeginCombo("Style preset##engovstyle", "choose a look...")) {
            for (const OvPreset& pr : kOvPresets) if (ImGui::Selectable(pr.name)) { c.col = pr.col; c.bg = pr.bg; c.bgAlpha = pr.bgAlpha; c.round = pr.round; c.border = pr.border; c.borderCol = pr.borderCol; c.alpha = pr.alpha; SaveAllSettings(); }
            ImGui::EndCombo();
        }
        Tip("Ready-made Tekken-style looks: colours, background, corners and border. Position and size are not changed.");
        if (OvRSlider("Left / right position##engovx", &c.x, 0, 100, def.box.x, "%d%%")) SaveAllSettings(); Tip("0 = left edge, 50 = middle, 100 = right edge. This is the middle of the box. Dragging the box in the game changes the same number.");
        if (OvRSlider("Up / down position##engovy", &c.y, 0, 95, def.box.y, "%d%%")) SaveAllSettings(); Tip("0 = top of the screen. This is the top of the box. Dragging the box in the game changes the same number.");
        if (OvRSlider("Size##engovsz", &c.size, 50, 400, def.box.size, "%d%%")) SaveAllSettings(); Tip("Text size. The same as the - and + buttons on the box's toolbar and the mouse wheel.");
        if (OvRSlider("Opacity (everything)##engovop", &c.alpha, 10, 100, def.box.alpha, "%d%%")) SaveAllSettings();
        if (OvRSlider("Background opacity##engovbg", &c.bgAlpha, 0, 100, def.box.bgAlpha, "%d%%")) SaveAllSettings(); Tip("0 = no background, only the text.");
        if (OvRSlider("Corner roundness##engovrd", &c.round, 0, 30, def.box.round)) SaveAllSettings();
        { ImGui::SetNextItemWidth(240); int fs2 = std::clamp(c.fstyle, 0, kChatStyleCount - 1); if (ImGui::Combo("Font / text style##engovfont", &fs2, kChatStyleNames, kChatStyleCount)) { c.fstyle = fs2; SaveAllSettings(); }
          Tip("The font of the overlay. The same as 'Aa Text' on the box's toolbar."); }
        OvColor("Text colour##engovtc", c.col); ImGui::SameLine(); OvColor("Background colour##engovbc", c.bg); if (ovDirty) { ovDirty = false; SaveAllSettings(); }
        if (ImGui::Checkbox("Border##engovbd", &c.border)) SaveAllSettings(); ImGui::SameLine(); ImGui::BeginDisabled(!c.border); OvColor("Border colour##engovbdc", c.borderCol); ImGui::EndDisabled(); if (ovDirty) { ovDirty = false; SaveAllSettings(); }
    }
    if (ImGui::CollapsingHeader("MOVE, RESIZE, PIN and OVERLAPS")) {
        EngNote("Open the menu, point at the overlay on the game screen and drag it with the left mouse button. Pull its left or right edge to make it wider. Turn the mouse wheel over it (or pinch on a touchpad) to make it bigger or smaller. A small toolbar appears when you point at it (pin, smaller, bigger, reset, text style). All of this works the same here and on that toolbar.");
        if (ImGui::Checkbox("I can drag and stretch it with the mouse (while this menu is open)##engovdrag", &c.drag)) SaveAllSettings();
        Tip("Default ON. Same setting as on the overlay's toolbar. OFF: the overlay can only be moved with the sliders above.");
        if (ImGui::Checkbox("Pin (lock it where it is and how big it is)##engovpin", &c.pin)) SaveAllSettings();
        Tip("Locks the position and the size. Same as the Pin button on the overlay's toolbar.");
        ImGui::BeginDisabled(!c.drag);
        if (ImGui::Checkbox("Also let me move and resize it while the menu is closed##engovlive", &e.liveDrag)) SaveAllSettings();
        Tip("OFF by default. When ON you can also drag, stretch and resize the overlay in the game with the menu closed. It uses the 'Mouse on camera windows and overlay boxes' option of the Camera tab (it must be on its live setting); the game only loses the mouse while the pointer is over the overlay.");
        ImGui::EndDisabled();
        if (e.liveDrag && Ex.ovMouseMode != 1) { ImGui::TextColored(ImVec4(1.0f, 0.7f, 0.3f, 1.0f), "This needs the live mouse option."); ImGui::SameLine(); if (ImGui::SmallButton("Turn it on##engovlivemouse")) { Ex.ovMouseMode = 1; ExtrasApplyRuntime(); SaveAllSettings(); } Tip("Sets 'Mouse on camera windows and overlay boxes' (Camera tab) to its live setting."); }
        static const char* const slideNames[] = {"Stay where it is (may cover other overlays)", "Move to the nearest free place (default)", "Slide to the right first", "Slide to the left first", "Slide down first", "Slide up first"};
        ImGui::SetNextItemWidth(380.0f); int s2 = std::clamp(e.slide, 0, 5);
        if (ImGui::Combo("When another overlay is in the way##engovslide", &s2, slideNames, 6)) { e.slide = s2; SaveAllSettings(); }
        Tip("In the game, when the overlay would sit on top of another overlay (a camera window, the live chat, the scoreboard, notifications, the connection panel...), it slides away smoothly to a free place and comes back when the way is clear. Not while the menu is open, so you can place it. 'Stay' keeps it exactly where you put it.");
        if (ImGui::Button("Reset position and size##engovpos")) { c.x = def.box.x; c.y = def.box.y; c.size = def.box.size; c.w = 0; SaveAllSettings(); }
        Tip("Puts the overlay back to its default place and size. Rows, colours and the other options are kept.");
    }
}
static void DrawGraphicsInfoTab() {
    EngOvCfg& e = Ex.eov; OvCfg& c = e.box; const EngOvCfg def;
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 42.0f);
    ImGui::TextWrapped("Live numbers on the game screen: frame rate, the upscaler, the match, your computer and more. Pick the rows you want. It is OFF by default and only measures; it never changes the game.");
    ImGui::PopTextWrapPos();
    if (ImGui::CollapsingHeader("SHOW THE OVERLAY", ImGuiTreeNodeFlags_DefaultOpen)) {
        if (ImGui::Checkbox("Show the info overlay on the game screen##engov", &c.on)) SaveAllSettings();
        Tip("OFF by default. Draws the rows you ticked below on top of the game. While it is off nothing is measured. The same switch is at the top of the Engine & FPS tab.");
        ImGui::SameLine();
        { const bool on = engPreviewUntil > GetTickCount64(); if (ImGui::Button(on ? "Close preview##engovpv" : "Preview for 15 seconds##engovpv")) OvPreviewToggle(&engPreviewUntil, 15000); }
        Tip("Shows the overlay for 15 seconds even when the tickbox is off, so you can place it. Press again to close. You can drag it with the left mouse button while the menu is open.");
        HotkeyRow("Key: show / hide the overlay", 84, &e.key, "Unassigned by default. Switches the info overlay on or off in the game. The same switch as the tickbox above.");
        ImGui::SetNextItemWidth(300.0f);
        if (ImGui::BeginCombo("Quick choice of rows##engovpre", "pick a ready-made list...")) {
            const auto& ps = EngRowPresets();
            for (size_t i = 0; i < ps.size(); ++i) {
                if (ImGui::Selectable(ps[i].name)) {
                    std::string r(static_cast<size_t>(kEngRowCount), '0');
                    if (ps[i].name == std::string("Everything")) r.assign(static_cast<size_t>(kEngRowCount), '1'); else for (int id : ps[i].rows) r[static_cast<size_t>(id)] = '1';
                    e.rows = r; engLines.clear(); SaveAllSettings();
                }
                if (ImGui::IsItemHovered()) TipShow("%s", ps[i].tip);
            }
            ImGui::EndCombo();
        }
        Tip("Replaces the ticked rows below with a ready-made list. You can still tick or untick single rows afterwards.");
    }
    if (ImGui::CollapsingHeader("WHAT TO SHOW (tick the rows)")) {
        EngNote("Each group is a drop-down. Point at a row to read what it means. Rows that need the engine part (Engine & FPS) show 'engine part not ready' until the game has loaded.");
        for (int g = 0; g < 5; ++g) {
            int on = 0, total = 0; for (int id = 0; id < kEngRowCount; ++id) if (kEngRows[id].group == g) { ++total; if (EngRowOn(id)) ++on; }
            char hd[96]; snprintf(hd, sizeof hd, "%s  (%d of %d shown)###engovg%d", kEngGroupNames[g], on, total, g);
            if (!ImGui::CollapsingHeader(hd)) continue;
            ImGui::PushID(g);
            if (ImGui::SmallButton("All in this group")) { for (int id = 0; id < kEngRowCount; ++id) if (kEngRows[id].group == g) EngRowSet(id, true); engLines.clear(); SaveAllSettings(); }
            Tip("Ticks every row of this group.");
            ImGui::SameLine(); if (ImGui::SmallButton("None in this group")) { for (int id = 0; id < kEngRowCount; ++id) if (kEngRows[id].group == g) EngRowSet(id, false); engLines.clear(); SaveAllSettings(); }
            Tip("Unticks every row of this group.");
            for (int id = 0; id < kEngRowCount; ++id) {
                if (kEngRows[id].group != g) continue;
                bool v = EngRowOn(id); ImGui::PushID(id);
                if (ImGui::Checkbox(kEngRows[id].name, &v)) { EngRowSet(id, v); engLines.clear(); SaveAllSettings(); }
                Tip(kEngRows[id].tip);
                ImGui::PopID();
            }
            ImGui::PopID();
        }
    }
    EngOvLookSections();
    ImGui::Spacing();
    if (GfxResetButton("Reset the info overlay##engovreset", "Everything on this tab back to its default: overlay off, standard rows, default place, size and look. Your hotkey is kept. Other Graphics tabs are not touched.")) EngOvReset();
}
