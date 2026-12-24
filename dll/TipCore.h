// TipCore.h - hover tips for the whole overlay. Included at the top of ExtrasUI.h (INSIDE namespace menu, so no #include lines here).
#pragma once
//  - Every tip wraps to a fixed readable width and stays on the screen (TipShowText / TipShow replace ImGui::SetTooltip).
//  - A tip of kTipLongChars characters or more shows only its first sentence on hover. A small "?" is placed right after the control
//    as a real item in the layout (so a later ImGui::SameLine() button such as R or Assign simply continues after it and can never be
//    overlapped). Click it: a narrow panel lists the full text line by line. If there is no room on the row, or the control is inside
//    a pop-up, the full text is shown on hover instead (wrapped), so nothing is ever lost.
//  - The panel closes with Esc, its Close button, a click anywhere else, when the control it came from is no longer on the screen
//    (another chapter, tab or section, or scrolled away) and when the overlay is closed.
static const size_t kTipLongChars = 300;
static float TipWrapPx() { const float a = ImGui::GetFontSize() * 28.0f, b = ImGui::GetIO().DisplaySize.x * 0.42f; return a < b ? a : b; }
static void TipShowText(const char* text) {
    ImGui::BeginTooltip(); ImGui::PushTextWrapPos(TipWrapPx()); ImGui::TextUnformatted(text); ImGui::PopTextWrapPos(); ImGui::EndTooltip();
}
static void TipShow(const char* fmt, ...) {   // the printf-style one (replaces ImGui::SetTooltip)
    char buf[2048]; va_list a; va_start(a, fmt); vsnprintf(buf, sizeof buf, fmt, a); va_end(a); buf[sizeof buf - 1] = 0; TipShowText(buf);
}
struct TipPanelState { bool open = false; ImGuiID src = 0, closedSrc = 0; int seen = 0, openedAt = 0; unsigned long long closedMs = 0; std::string text; ImVec2 pos = ImVec2(0, 0); };
static TipPanelState tipPanel;
static ImGuiID TipPopupId() { static const ImGuiID id = ImHashStr("##tipq_panel"); return id; }
static std::string TipFirstSentence(const char* t) {   // the first sentence, at most about 150 characters, for the hover of a long tip
    std::string s(t); size_t cut = std::string::npos;
    for (size_t i = 0; i + 1 < s.size() && i < 150; ++i) if ((s[i] == '.' && s[i + 1] == ' ') || s[i] == '\n') { cut = i + (s[i] == '.' ? 1 : 0); break; }
    if (cut == std::string::npos) { cut = s.size() < 150 ? s.size() : 150; if (cut < s.size()) { const size_t sp = s.rfind(' ', cut); if (sp != std::string::npos && sp > 60) cut = sp; } }
    std::string r = s.substr(0, cut); if (r.size() < s.size()) r += (r.empty() || r.back() != '.') ? "..." : ""; return r;
}
// The yellow / amber / red log dot (LogWatchCore.h) and this "?" both sit right of a control: whichever is drawn first tells the other where it ended, so they never overlap.
static float tipQRightX = 0.0f, tipQItemX = 0.0f, tipDotRightX = 0.0f, tipDotItemX = 0.0f; static int tipQFrame = -1, tipDotFrame = -1;
static void TipLong(const char* text) {
    ImGuiContext& g = *ImGui::GetCurrentContext(); ImGuiWindow* w = g.CurrentWindow;
    const ImGuiLastItemData saved = g.LastItemData;
    const bool hovered = ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled);
    const float itemH = saved.Rect.GetHeight(), qw = ImGui::GetFontSize() * 0.95f, gap = ImGui::GetStyle().ItemInnerSpacing.x + 2.0f;
    const int frNow = ImGui::GetFrameCount();
    const float dotShift = (tipDotFrame == frNow && std::fabs(tipDotItemX - saved.Rect.Max.x) < 1.0f && tipDotRightX > saved.Rect.Max.x) ? (tipDotRightX - saved.Rect.Max.x) : 0.0f;   // a log dot is already there: the ? goes right of it
    const bool room = w && !w->SkipItems && g.BeginPopupStack.Size == 0 && itemH > 0.0f && saved.Rect.Max.x + dotShift + gap + qw <= w->WorkRect.Max.x && ImGui::IsRectVisible(saved.Rect.Min, saved.Rect.Max);
    if (!room) { if (hovered) TipShowText(text); return; }   // no room (or inside a pop-up): the whole text on hover, wrapped
    ImGui::SameLine(0.0f, gap + dotShift);
    ImGui::PushID(static_cast<int>(saved.ID)); ImGui::PushID(static_cast<const void*>(text));
    const ImVec2 p = ImGui::GetCursorScreenPos();
    ImGui::PushItemFlag(ImGuiItemFlags_Disabled, false);   // clickable also next to a greyed-out control
    const bool pressed = ImGui::InvisibleButton("##tq", ImVec2(qw, itemH));
    ImGui::PopItemFlag();
    tipQFrame = frNow; tipQItemX = saved.Rect.Max.x; tipQRightX = p.x + qw;
    const bool hq = ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled); const ImGuiID myId = ImGui::GetItemID();
    ImVec4 c = ImGui::GetStyle().Colors[ImGuiCol_CheckMark]; c.w *= hq ? 1.0f : 0.72f;
    { ImDrawList* dl = ImGui::GetWindowDrawList(); const ImVec2 ts = ImGui::CalcTextSize("?"); const ImVec2 tp(p.x + (qw - ts.x) * 0.5f, p.y + (itemH - ts.y) * 0.5f); const ImU32 col = ImGui::ColorConvertFloat4ToU32(c);
      dl->AddText(tp, col, "?"); dl->AddText(ImVec2(tp.x + 0.8f, tp.y), col, "?"); }
    if (hq) { ImGui::SetMouseCursor(ImGuiMouseCursor_Hand); TipShowText("Click for the full text."); }
    else if (hovered) { const std::string s = TipFirstSentence(text) + "\n(Click the ? next to it for the full text.)"; TipShowText(s.c_str()); }
    const int fr = ImGui::GetFrameCount();
    if (tipPanel.open && tipPanel.src == myId) tipPanel.seen = fr;
    if (pressed) {
        const unsigned long long now = GetTickCount64();
        if (tipPanel.closedSrc == myId && now - tipPanel.closedMs < 450) tipPanel.closedSrc = 0;   // that click just closed this panel: it stays closed (the ? works as a switch)
        else { tipPanel.open = true; tipPanel.src = myId; tipPanel.seen = tipPanel.openedAt = fr; tipPanel.text = text; tipPanel.pos = ImVec2(p.x, p.y + itemH + 4.0f); ImGui::OpenPopup(TipPopupId()); }
    }
    ImGui::PopID(); ImGui::PopID();
    g.LastItemData = saved;   // code after Tip() that asks about "the last item" still sees the control itself
}
static void Tip(const char* text) {
    if (!text || !*text) return;
    /* shorter than kTipLongChars? (looks at 300 characters at most) */ if (memchr(text, 0, kTipLongChars) != nullptr) { if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) TipShowText(text); return; }
    TipLong(text);
}
static bool TipIsAbbrev(const std::string& s, size_t dot) {   // "e.g." / "i.e." / "vs." / "etc." inside a sentence
    static const char* ab[] = {"e.g", "i.e", "vs", "etc", "approx"};
    for (const char* a : ab) { const size_t n = strlen(a); if (dot >= n && s.compare(dot - n, n, a) == 0) return true; }
    return false;
}
// Called once per frame, outside any other pop-up (next to DrawUpdatePrompt in menu.cpp).
static void TipPanelTick() {
    if (!tipPanel.open) return;
    const int fr = ImGui::GetFrameCount(); const ImGuiID id = TipPopupId();
    if (!ImGui::IsPopupOpen(id, ImGuiPopupFlags_None)) {   // closed by Esc, a click elsewhere, or the overlay closing
        if (fr > tipPanel.openedAt) { tipPanel.open = false; tipPanel.closedSrc = tipPanel.src; tipPanel.closedMs = GetTickCount64(); }
        return;
    }
    if (fr - tipPanel.seen > 2 && fr > tipPanel.openedAt + 2) { ImGui::ClosePopupToLevel(0, true); tipPanel.open = false; tipPanel.closedSrc = 0; return; }   // the control is no longer on the screen
    const ImGuiIO& io = ImGui::GetIO(); const float fs = ImGui::GetFontSize();
    ImGui::SetNextWindowPos(tipPanel.pos, ImGuiCond_Appearing);
    ImGui::SetNextWindowSizeConstraints(ImVec2(fs * 14.0f, 0.0f), ImVec2((std::min)(fs * 36.0f, io.DisplaySize.x * 0.6f), io.DisplaySize.y * 0.8f));
    if (!ImGui::BeginPopupEx(id, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoSavedSettings)) return;
    ImGui::PushTextWrapPos((std::min)(fs * 32.0f, io.DisplaySize.x * 0.55f));
    const std::string& t = tipPanel.text; size_t i = 0;
    while (i <= t.size()) {
        size_t e = t.find('\n', i); if (e == std::string::npos) e = t.size();
        const std::string ln = t.substr(i, e - i);
        if (ln.empty()) ImGui::Spacing();
        else if (ln.rfind("- ", 0) == 0) { ImGui::Bullet(); ImGui::SameLine(); ImGui::TextUnformatted(ln.c_str() + 2); }
        else {   // a plain paragraph: one sentence per line
            size_t s0 = 0;
            for (size_t k = 0; k < ln.size(); ++k) {
                const bool end = k + 1 == ln.size();
                if (end || (ln[k] == '.' && ln[k + 1] == ' ' && k + 2 < ln.size() && (isupper(static_cast<unsigned char>(ln[k + 2])) || isdigit(static_cast<unsigned char>(ln[k + 2]))) && !TipIsAbbrev(ln, k))) {
                    const std::string part = ln.substr(s0, k + 1 - s0); if (!part.empty()) ImGui::TextUnformatted(part.c_str()); s0 = k + 2; if (!end) ++k;
                }
            }
        }
        if (e >= t.size()) break; i = e + 1;
    }
    ImGui::PopTextWrapPos();
    ImGui::Separator();
    if (ImGui::SmallButton("Close")) ImGui::CloseCurrentPopup();
    ImGui::EndPopup();
}
