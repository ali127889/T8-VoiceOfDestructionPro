#pragma once
// ---------------------------------------------------------------- LOG WATCHER (shared part, included early; no std headers here: it sits inside namespace menu)
// One list of every log file switch in the mod lives in LogWatchUI.h. This small part is used by the chapters themselves:
//   - a dot next to each log tickbox, on the section bar, on the tab and on the chapter button while a log runs there (colour = cost of the heaviest log there)
//   - "Go there": the list asks the left menu / tab / section to open and the tickbox to scroll into view
//   - the BLACK BOX: the last events kept in memory only (never on disk by itself), added to the diagnostics zip
// Nothing here touches the disk. Everything reads switches that already sit in memory; with no log running the dots cost nothing.
inline int lwGoId = -1;                      // the log the list is walking to (-1 = none)
inline uint64_t lwGoUntil = 0;               // give up looking for it at this time (GetTickCount64)
inline int lwGoSection = -1;                 // left-menu page to open (taken by the main menu code, then set back to -1)
inline const char* lwGoTabs[3] = {nullptr, nullptr, nullptr};   // tab names to select on the way, outer to inner
inline const char* lwGoHeader = nullptr;     // a fold-away section to open on the way
inline int lwFlashId = -1; inline uint64_t lwFlashUntil = 0;    // the tickbox that was just reached is outlined for a moment
inline int lwCurPage = -1;                   // the left-menu page that is showing (set by the main menu code every frame)
inline int lwRunN = 0;                       // how many logs run right now (refreshed once per frame by LwFrame)

// What the list knows about every log, copied here once so the chapters can ask "does a log run in this tab / section?" without seeing the list.
struct LwMeta { int page = -1; const char* tabs[3] = {nullptr, nullptr, nullptr}; const char* header = nullptr; int cost = 1; const char* name = ""; bool on = false; };
inline LwMeta lwMeta[32]; inline int lwMetaN = 0;
inline const char* const kLwCostName[3] = {"Light", "Medium", "Heavy"};
static ImVec4 LwCostCol(int c) { return c == 0 ? ImVec4(0.24f, 0.80f, 0.80f, 1) : c == 1 ? ImVec4(1.0f, 0.70f, 0.15f, 1) : ImVec4(0.94f, 0.30f, 0.25f, 1); }   // turquoise / amber / red (never green: green would say "all fine")
static ImU32 LwCostU32(int c) { return c == 0 ? IM_COL32(60, 205, 205, 255) : c == 1 ? IM_COL32(255, 178, 38, 255) : IM_COL32(240, 76, 64, 255); }

static bool LwSame(const char* label, const char* want) {   // label up to a "##" id
    if (!label || !want) return false;
    size_t n = 0; while (label[n] && !(label[n] == '#' && label[n + 1] == '#')) ++n;
    return std::strlen(want) == n && std::strncmp(label, want, n) == 0;
}
static ImGuiTabItemFlags LwTabFlag(const char* label) {   // selects the tab while "Go there" is walking
    if (lwGoId < 0) return 0;
    for (const char* t : lwGoTabs) if (t && LwSame(label, t)) return ImGuiTabItemFlags_SetSelected;
    return 0;
}
static void LwHeader(const char* label) {   // call just before a CollapsingHeader / tree node: opens it while "Go there" is walking
    if (lwGoId >= 0 && lwGoHeader && LwSame(label, lwGoHeader)) ImGui::SetNextItemOpen(true, ImGuiCond_Always);
}
static void LwDot(ImDrawList* dl, ImVec2 c, float r, ImU32 col) {
    dl->AddCircleFilled(c, r, col, 14);
    dl->AddCircle(c, r, IM_COL32(0, 0, 0, 130), 14, 1.0f);
}
// Which logs run in a scope? page >= 0 limits to that left-menu page; tab / header (when given) must match the log's own tab / section. Returns the worst cost (-1 = none).
static int LwScope(int page, const char* tab, const char* header, std::string* names, int* count) {
    int worst = -1, n = 0;
    for (int i = 0; i < lwMetaN; ++i) {
        const LwMeta& m = lwMeta[i]; if (!m.on) continue;
        const bool alsoStage = page == 12 && m.page == 11 && std::strcmp(m.name, "Engine & FPS log") == 0;   // that log also covers the stage looks: it shows in the STAGE EDITOR chapter too (its LOG section)
        if (page >= 0 && m.page != page && !alsoStage) continue;
        if (tab) { bool hit = false; for (const char* t : m.tabs) if (t && LwSame(tab, t)) hit = true; if (!hit) continue; }
        if (header && !(m.header && LwSame(header, m.header)) && !(alsoStage && LwSame(header, "LOG"))) continue;
        ++n; if (m.cost > worst) worst = m.cost;
        if (names) { if (!names->empty()) *names += ", "; *names += m.name; }
    }
    if (count) *count = n; return worst;
}
// A small coloured dot at c with its hover text. Only called when something runs there.
static void LwBadge(ImVec2 c, float r, int page, const char* tab, const char* header, int worst, int n) {
    LwDot(ImGui::GetWindowDrawList(), c, r, LwCostU32(worst));
    if (ImGui::IsMouseHoveringRect(ImVec2(c.x - r - 2, c.y - r - 2), ImVec2(c.x + r + 2, c.y + r + 2)) && ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem | ImGuiHoveredFlags_ChildWindows)) {
        std::string names; LwScope(page, tab, header, &names, nullptr);
        TipShow("%d log(s) running here: %s.\nHeaviest: %s.\n(turquoise = light, amber = medium, red = heavy)\nClick the log icon at the top of the overlay for the list.", n, names.c_str(), kLwCostName[worst]);
    }
}
static void LwBarDot(const char* headerLabel) {   // right after a CollapsingHeader whose section holds a log (the LAST item drawn must be the header)
    if (lwRunN <= 0) return;
    int n = 0; const int w = LwScope(lwCurPage, nullptr, headerLabel, nullptr, &n); if (w < 0) return;
    const ImVec2 mn = ImGui::GetItemRectMin(), mx = ImGui::GetItemRectMax(); const float fs = ImGui::GetFontSize();
    LwBadge(ImVec2(mx.x - fs * 1.2f, (mn.y + mx.y) * 0.5f), fs * 0.34f, lwCurPage, nullptr, headerLabel, w, n);
}
static void LwTabDot(const char* label) {   // right after BeginTabItem (whatever it returned): a badge in the corner of the tab
    if (lwRunN <= 0) return;
    int n = 0; const int w = LwScope(lwCurPage, label, nullptr, nullptr, &n); if (w < 0) return;
    const ImVec2 mn = ImGui::GetItemRectMin(), mx = ImGui::GetItemRectMax(); const float fs = ImGui::GetFontSize(); const float r = fs * 0.24f;
    LwBadge(ImVec2(mx.x - r - 2.0f, mn.y + r + 2.0f), r, lwCurPage, label, nullptr, w, n);
}
static bool LwTabItem(const char* label, ImGuiTabItemFlags extra = 0) {   // BeginTabItem + "Go there" selection + the badge
    const bool open = ImGui::BeginTabItem(label, nullptr, extra | LwTabFlag(label)); LwTabDot(label); return open;
}
static void LwChapterDot(int section) {   // right after a left-menu chapter button
    if (lwRunN <= 0) return;
    int n = 0; const int w = LwScope(section, nullptr, nullptr, nullptr, &n); if (w < 0) return;
    const ImVec2 mn = ImGui::GetItemRectMin(), mx = ImGui::GetItemRectMax(); const float fs = ImGui::GetFontSize();
    LwBadge(ImVec2(mx.x - fs * 0.8f, mn.y + fs * 0.8f), fs * 0.32f, section, nullptr, nullptr, w, n);
}
// Call right after a log's tickbox (the LAST item drawn): id = the log's number in the list, on = is the log running.
static void LwHere(int id, bool on) {
    ImDrawList* dl = ImGui::GetWindowDrawList(); const ImVec2 mn = ImGui::GetItemRectMin(), mx = ImGui::GetItemRectMax(); const float fs = ImGui::GetFontSize();
    const int cost = (id >= 0 && id < lwMetaN) ? lwMeta[id].cost : 1;
    const float off = (tipQFrame == ImGui::GetFrameCount() && std::fabs(tipQItemX - mx.x) < 1.0f && tipQRightX > mx.x) ? (tipQRightX - mx.x) : 0.0f;   // the ? is already there: the dot goes right of it
    if (on) {
        LwDot(dl, ImVec2(mx.x + off + fs * 0.7f, (mn.y + mx.y) * 0.5f), fs * 0.3f, LwCostU32(cost));
        tipDotFrame = ImGui::GetFrameCount(); tipDotItemX = mx.x; tipDotRightX = mx.x + off + fs * 1.05f;   // a "?" drawn after the dot starts right of it
        if (ImGui::IsMouseHoveringRect(ImVec2(mx.x + off + fs * 0.2f, mn.y), ImVec2(mx.x + off + fs * 1.2f, mx.y)))
            TipShow("This log is running (%s: %s).\n(turquoise = light, amber = medium, red = heavy)\nThe log icon at the top of the overlay lists every log that is running.", kLwCostName[cost], cost == 0 ? "a few lines now and then" : cost == 1 ? "about a line a second" : "many lines or extra measuring; switch it off after your test");
    }
    const uint64_t now = GetTickCount64();
    if (lwGoId == id) {
        if (now < lwGoUntil) { ImGui::SetScrollHereY(0.3f); lwFlashId = id; lwFlashUntil = now + 3000; }
        lwGoId = -1;
    }
    if (lwFlashId == id) {
        if (now < lwFlashUntil) {
            const float k = 0.5f + 0.5f * std::sin(static_cast<float>(now % 1000) * 6.2831853f / 1000.0f);
            dl->AddRect(ImVec2(mn.x - 3, mn.y - 2), ImVec2(mx.x + 3, mx.y + 2), IM_COL32(255, 196, 40, static_cast<int>(120 + 135 * k)), 3.0f, 0, 2.0f);
        } else lwFlashId = -1;
    }
}

// Call right after ANY tickbox that "Go there" can walk to (the LAST item drawn must be that tickbox): scrolls to it and outlines it, no dot.
static void LwTarget(int id) {
    if (lwGoId != id && lwFlashId != id) return;
    ImDrawList* dl = ImGui::GetWindowDrawList(); const ImVec2 mn = ImGui::GetItemRectMin(), mx = ImGui::GetItemRectMax(); const uint64_t now = GetTickCount64();
    if (lwGoId == id) {
        if (now < lwGoUntil) { ImGui::SetScrollHereY(0.3f); lwFlashId = id; lwFlashUntil = now + 3000; }
        lwGoId = -1;
    }
    if (lwFlashId == id) {
        if (now < lwFlashUntil) {
            const float k = 0.5f + 0.5f * std::sin(static_cast<float>(now % 1000) * 6.2831853f / 1000.0f);
            dl->AddRect(ImVec2(mn.x - 3, mn.y - 2), ImVec2(mx.x + 3, mx.y + 2), IM_COL32(255, 196, 40, static_cast<int>(120 + 135 * k)), 3.0f, 0, 2.0f);
        } else lwFlashId = -1;
    }
}

// ---------------------------------------------------------------- BLACK BOX: the last events, in memory only. Never blocks (a busy moment drops the event), never touches the disk by itself.
// No names, chat, addresses or IDs are ever put in. It is added to the diagnostics zip as t8_blackbox_log.txt, also when every log was off.
inline std::mutex bbMx; inline std::deque<std::string> bbQ; inline unsigned long long bbCount = 0;
static void BbAdd(const char* fmt, ...) {
    if (!Ex.bbOn) return;
    char b[220]; va_list ap; va_start(ap, fmt); std::vsnprintf(b, sizeof b, fmt, ap); va_end(ap);
    std::string line = gfx::LogStamp(false) + "  " + b;
    std::unique_lock<std::mutex> lk(bbMx, std::try_to_lock); if (!lk.owns_lock()) return;
    bbQ.push_back(std::move(line)); ++bbCount; while (bbQ.size() > 500) bbQ.pop_front();
}
static std::string BbText() {   // for the zip (called on the zip helper thread; a normal lock is fine there)
    std::string t = "T8-VoiceOfDestruction Pro - black box (kept in memory while the game runs; written only into this zip)\r\n";
    t += std::string("Black box is ") + (Ex.bbOn ? "ON" : "SWITCHED OFF") + ". Lines start with the time (hour:minute:second). No names, chat or addresses are ever kept.\r\n";
    std::lock_guard<std::mutex> lk(bbMx);
    t += "Events recorded since the game started: " + std::to_string(bbCount) + ", kept: the last " + std::to_string(bbQ.size()) + ".\r\n\r\n";
    for (const std::string& s : bbQ) t += s + "\r\n";
    return t;
}
static unsigned long long BbTotal() { std::unique_lock<std::mutex> lk(bbMx, std::try_to_lock); return lk.owns_lock() ? bbCount : 0; }

static int LwAllOffNow();   // switches every log off (defined in LogWatchUI.h); returns how many were on
static int LwApplyAll(int mode);   // mode 1: light + medium, 2: every log
static void LwMarkNow();   // "mark this moment": a MARK line into the black box and every running log
static void LwArm();   // starts the auto-off timer (when one is chosen)
static void DrawLogWatchSection();   // the "Logs: what is running" section of the Diagnostics tab
static void PwKeyAll(); static void PwKeyHeavy(); static void PopKeyMute(); static void DrawProcWatchSection(); static std::string PwSummaryText();   // ProcWatchUI.h: the background features list (keys, Diagnostics section, summary line)
static std::string LwSummaryText();   // one line for the Diagnostics text
