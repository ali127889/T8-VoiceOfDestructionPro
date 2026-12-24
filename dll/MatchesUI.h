#pragma once
// MATCHES & HISTORY chapter (left menu). Included INSIDE namespace menu, after MovesetUI.h and before TourneyUI.h / DiagUI.h.
// A log of the matches you play (who, when, how long, which characters, win / loss you mark yourself, a note), a per-player summary
// that is tied to the PEOPLE list of the Extras tab (same notes, friends and blocks), and an optional label in the game.
// Everything is OFF by default. Nothing is sent anywhere; the files stay on this PC.
#include <map>
#include "ResultBus.h"
#include <functional>

// ---------------------------------------------------------------- shared: one on-screen box (used by this chapter and by TOURNAMENT & TOOLS)
static ImU32 OvPack(int rgb, int alpha100) { return IM_COL32((rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255, std::clamp(alpha100, 0, 100) * 255 / 100); }
struct OvLine { std::string text; int col = -1; float scale = 1.0f; std::shared_ptr<const VoiceChat::Avatar> picL, picR; bool split = false; std::string textR, sL, sR; float scoreScale = 1.0f; std::string auxL, auxR; float auxScale = 0.6f; int auxCol = 0x9FB4C8; };   // split: a scoreboard row with a clear middle (text / textR = the two names, sL / sR = the two scores); col -1 = the box's own text colour; picL / picR = a round picture left / right of the text (scoreboard)
struct OvPicStyle { bool border = true, thick = false; int borderCol = 0xFFFFFF, size = 100, alpha = 100, tint = 0, tintCol = 0x66FF99; };   // the look of those pictures: their own opacity, never the box's text colour
static OvPicStyle ovPic;
struct OvRun { float x0, y0, x1, y1; uint8_t r, g, b, a; };
struct OvPicEntry { std::shared_ptr<const VoiceChat::Avatar> av; int d = 0, tint = 0, tintCol = 0; std::vector<OvRun> runs; };
// A picture is turned into row runs inside a circle ONCE per (picture, size, tint); every frame only replays the cached rectangles.
static const std::vector<OvRun>& OvPicRuns(const std::shared_ptr<const VoiceChat::Avatar>& av, int d, int tint, int tintCol) {
    static std::vector<OvPicEntry> cache;
    for (const auto& e : cache) if (e.av == av && e.d == d && e.tint == tint && e.tintCol == tintCol) return e.runs;
    if (cache.size() >= 12) cache.erase(cache.begin());
    cache.emplace_back(); OvPicEntry& e = cache.back(); e.av = av; e.d = d; e.tint = tint; e.tintCol = tintCol;
    if (!av || av->resolution < 1 || av->rgba.size() < static_cast<size_t>(av->resolution) * av->resolution * 4) return e.runs;
    const int res = std::clamp((std::min)(av->resolution, static_cast<int>(d / 1.2f)), 8, 64), src = av->resolution; const float step = static_cast<float>(d) / res, rad = d * 0.5f;
    const auto px = [&](int x, int y) { return av->rgba.data() + (static_cast<size_t>(y * src / res) * src + static_cast<size_t>(x * src / res)) * 4; };
    const float tr = static_cast<float>((tintCol >> 16) & 255), tg = static_cast<float>((tintCol >> 8) & 255), tb = static_cast<float>(tintCol & 255), k = std::clamp(tint, 0, 100) / 100.0f;
    const auto mix = [&](const uint8_t* p, uint8_t* o) { o[0] = static_cast<uint8_t>(p[0] + (tr - p[0]) * k); o[1] = static_cast<uint8_t>(p[1] + (tg - p[1]) * k); o[2] = static_cast<uint8_t>(p[2] + (tb - p[2]) * k); o[3] = p[3]; };
    for (int y = 0; y < res; ++y) {
        const float cy = (y + 0.5f) * step - rad; const float hw2 = rad * rad - cy * cy; if (hw2 <= 0) continue; const float hw = std::sqrt(hw2), left = rad - hw, right = rad + hw;
        for (int x = 0; x < res;) {
            const uint8_t* p0 = px(x, y); int end = x + 1; while (end < res && !memcmp(p0, px(end, y), 4)) ++end;
            const float a = (std::max)(x * step, left), b = (std::min)(end * step, right);
            if (b > a + 0.01f) { OvRun r{a, y * step, b, (y + 1) * step, 0, 0, 0, 0}; uint8_t c[4]; mix(p0, c); r.r = c[0]; r.g = c[1]; r.b = c[2]; r.a = c[3]; e.runs.push_back(r); }
            x = end;
        }
    }
    return e.runs;
}
static void OvPicDraw(ImDrawList* dl, ImVec2 at, float d, const std::shared_ptr<const VoiceChat::Avatar>& av) {
    const OvPicStyle& st = ovPic; const int di = (std::max)(8, static_cast<int>(d + 0.5f)); const float al = std::clamp(st.alpha, 10, 100) / 100.0f;
    const auto& runs = OvPicRuns(av, di, st.tint, st.tintCol); const float sc = d / di;
    for (const auto& r : runs) dl->AddRectFilled(ImVec2(at.x + r.x0 * sc, at.y + r.y0 * sc), ImVec2(at.x + r.x1 * sc, at.y + r.y1 * sc), IM_COL32(r.r, r.g, r.b, static_cast<int>(r.a * al)));
    if (st.border) dl->AddCircle(ImVec2(at.x + d * 0.5f, at.y + d * 0.5f), d * 0.5f - 0.5f, OvPack(st.borderCol, st.alpha), 0, st.thick ? (std::max)(2.0f, d / 9.0f) : (std::max)(1.0f, d / 24.0f));
}
static bool ovDirty = false;
static void OvSaveTick() { if (ovDirty && !ImGui::IsMouseDown(0)) { ovDirty = false; SaveAllSettings(); } }   // sliders and colour pickers save once the mouse button is up, not on every frame of a drag
// Names from Steam can hold characters the overlay font does not have (full-width letters, special brackets, zero-width marks): they are turned into plain look-alikes first, so they do not show as ??????
static std::string OvFold(const std::string& s) {
    bool ascii = true; for (unsigned char c : s) if (c >= 0x80) { ascii = false; break; } if (ascii) return s;
    std::string out; out.reserve(s.size());
    for (size_t i = 0; i < s.size();) {
        const unsigned char c = static_cast<unsigned char>(s[i]); uint32_t cp = c; size_t n = 1;
        if (c >= 0xF0 && i + 3 < s.size()) { cp = ((c & 7u) << 18) | ((s[i + 1] & 63u) << 12) | ((s[i + 2] & 63u) << 6) | (s[i + 3] & 63u); n = 4; }
        else if (c >= 0xE0 && i + 2 < s.size()) { cp = ((c & 15u) << 12) | ((s[i + 1] & 63u) << 6) | (s[i + 2] & 63u); n = 3; }
        else if (c >= 0xC0 && i + 1 < s.size()) { cp = ((c & 31u) << 6) | (s[i + 1] & 63u); n = 2; }
        i += n;
        if ((cp >= 0x200B && cp <= 0x200F) || (cp >= 0x202A && cp <= 0x202E) || cp == 0x2060 || cp == 0xFEFF || cp == 0xAD) continue;   // invisible marks
        if (cp >= 0xFF01 && cp <= 0xFF5E) cp -= 0xFEE0; else if (cp == 0x3000) cp = ' ';   // full-width letters / digits / signs -> normal ones
        else if (cp == 0x3010 || cp == 0x3016 || cp == 0x301A) cp = '['; else if (cp == 0x3011 || cp == 0x3017 || cp == 0x301B) cp = ']';
        else if (cp == 0x3014) cp = '('; else if (cp == 0x3015) cp = ')'; else if (cp == 0x3008 || cp == 0x300A) cp = '<'; else if (cp == 0x3009 || cp == 0x300B) cp = '>';
        else if (cp >= 0x300C && cp <= 0x300F) cp = '"'; else if (cp == 0x2018 || cp == 0x2019) cp = '\''; else if (cp == 0x201C || cp == 0x201D) cp = '"'; else if (cp == 0x2013 || cp == 0x2014) cp = '-';
        if (cp < 0x80) out += static_cast<char>(cp);
        else if (cp < 0x800) { out += static_cast<char>(0xC0 | (cp >> 6)); out += static_cast<char>(0x80 | (cp & 63)); }
        else if (cp < 0x10000) { out += static_cast<char>(0xE0 | (cp >> 12)); out += static_cast<char>(0x80 | ((cp >> 6) & 63)); out += static_cast<char>(0x80 | (cp & 63)); }
        else { out += static_cast<char>(0xF0 | (cp >> 18)); out += static_cast<char>(0x80 | ((cp >> 12) & 63)); out += static_cast<char>(0x80 | ((cp >> 6) & 63)); out += static_cast<char>(0x80 | (cp & 63)); }
    }
    return out;
}
static size_t OvUtf8Count(const std::string& s) { size_t n = 0; for (unsigned char c : s) if ((c & 0xC0) != 0x80) ++n; return n; }
static std::string OvUtf8Cut(const std::string& s, size_t chars) { size_t n = 0, i = 0; for (; i < s.size(); ++i) { if ((static_cast<unsigned char>(s[i]) & 0xC0) != 0x80) { if (n == chars) break; ++n; } } return s.substr(0, i); }
// Draws the box on the game picture. 'preview' (or the box's own drag tick) lets it be moved with the mouse while the menu is open.
// Every box is independent: it is moved and stretched on its own (drag it, or pull its left / right edge), and has its own Pin (locks position and size). Colours, border and fonts are shared by the preset / editor.
struct OvExtra { const char* less; const char* more; int* v; int lo, hi, step; const char* const* names; const char* tip; };   // extra rows of the "Aa Text" list of ONE box (the scoreboard): "- / +" rows, or a row that goes to the next choice on every click
static const OvExtra* ovExtraP = nullptr; static int ovExtraN = 0; static const OvCfg* ovExtraFor = nullptr;
static void OvInteract(OvCfg& c, ImVec2 mn, ImVec2 mx, bool preview, float tbLeft = -1.0f) {   // tbLeft: where the toolbar sits when it should be on the left side of the right-hand box (-1 = automatic: left edge when the box is in the right half of the screen, else right edge)
    if (!((preview || c.drag) && (isOpen || ovLiveActive))) return;
    const ImGuiIO& io = ImGui::GetIO(); if (io.DisplaySize.x <= 0) return;
    struct LiveOk { LiveOk() { ovLiveOk = true; } ~LiveOk() { ovLiveOk = false; } } liveOk;
    ImDrawList* dl = ImGui::GetForegroundDrawList(); ImFont* font = ImGui::GetFont();
    static OvCfg* grip = nullptr;
    const bool free = !io.WantCaptureMouse;
    const float sc = 1.25f, rx = (std::min)(mx.x, io.DisplaySize.x - 6.0f), ty = (std::max)(mn.y, 4.0f);   // a stretched box: the buttons are pulled back onto the screen; slightly bigger so they are easy to read
    const bool inBox = free && io.MousePos.x >= mn.x && io.MousePos.x <= mx.x && io.MousePos.y >= mn.y && io.MousePos.y <= mx.y;
    const float gw = 9.0f, fs = 12.0f * sc;
    const bool onGrip = inBox && !c.pin && (io.MousePos.x <= mn.x + gw || io.MousePos.x >= mx.x - gw);
    static std::vector<const OvCfg*> ids; int bid = -1; for (size_t i = 0; i < ids.size(); ++i) if (ids[i] == &c) bid = static_cast<int>(i); if (bid < 0 && ids.size() < 30) { ids.push_back(&c); bid = static_cast<int>(ids.size()) - 1; }
    bool barHit = false; int act = 0;
    const float L = tbLeft >= 0.0f ? tbLeft : ((mn.x + mx.x) * 0.5f > io.DisplaySize.x * 0.5f ? mn.x : -1.0f), lx = (std::max)(L, 4.0f);   // L >= 0: toolbar on the left side of this box
    const ImVec2 f0 = L >= 0.0f ? ImVec2(lx + 4.0f * sc, ty + 30.0f * sc) : ImVec2(rx - 38.0f * sc, ty + 30.0f * sc), f1(f0.x + 33.0f * sc, f0.y + 20.0f * sc);   // the "Aa" button, under the toolbar
    const bool onAaRect = free && io.MousePos.x >= f0.x && io.MousePos.x <= f1.x && io.MousePos.y >= f0.y && io.MousePos.y <= f1.y;
    const bool overBox = inBox || onAaRect;   // the Aa button counts as part of the box, so it does not vanish when the box is only one line high
    if (grip != &c && bid >= 0) act = CamHoverBar(6 + bid, dl, font, mn, mx, sc, c.pin, barHit, L);   // the same hover toolbar as the camera windows: "..." opens Pin / - / + / Reset
    // the text button "Aa" (under the toolbar icon): text size, layout (one line / two lines) and text style / font of this box; shown only while the pointer is over the box
    static const OvCfg* fontOpen = nullptr; const int nEx = ovExtraFor == &c ? ovExtraN : 0; const float rowH = 21.0f, lw = nEx ? 360.0f : 215.0f; const int nRows = nEx + 4 + kChatStyleCount;
    const float ly0 = (std::max)(2.0f, (std::min)(f1.y + 2.0f, io.DisplaySize.y - rowH * nRows - 2.0f));   // the list stays on the screen
    const float lx0 = L >= 0.0f ? (std::min)(f0.x, io.DisplaySize.x - lw - 5.0f) : rx - lw - 5.0f;
    const ImVec2 l0(lx0, ly0), l1(lx0 + lw, ly0 + rowH * nRows);
    const bool inList = fontOpen == &c && io.MousePos.x >= l0.x && io.MousePos.x <= l1.x && io.MousePos.y >= l0.y && io.MousePos.y <= l1.y;
    const bool onAa = onAaRect && !barHit;
    if (fontOpen == &c) OvLiveRegister(l0, l1);
    static uint64_t fontSeen = 0; const uint64_t nowF = GetTickCount64(); if (overBox || inList) fontSeen = nowF;
    if (fontOpen == &c && !overBox && !inList && nowF - fontSeen > 2000) fontOpen = nullptr;   // the list stays about 2 s after the pointer left
    if (overBox || fontOpen == &c) {
        dl->AddRectFilled(f0, f1, fontOpen == &c ? IM_COL32(40, 120, 220, 250) : onAa ? IM_COL32(80, 80, 80, 252) : IM_COL32(18, 18, 18, 245), 4.0f * sc); dl->AddRect(f0, f1, IM_COL32(255, 255, 255, onAa ? 200 : 110), 4.0f * sc);
        dl->AddText(font, fs, ImVec2(f0.x + 6.0f * sc, f0.y + 3.0f * sc), IM_COL32(255, 255, 255, 255), "Aa Text");
        if (onAa) TipShow("Text size, layout (one line / two lines) and font of this box.\nThe same for you and your opponent: it is one setting of this box.");
        if (fontOpen == &c) {
            dl->AddRectFilled(l0, l1, IM_COL32(18, 18, 18, 250), 4.0f); dl->AddRect(l0, l1, IM_COL32(255, 255, 255, 110), 4.0f);
            static const char* const lay[] = {"Layout: automatic (by width)", "Layout: all on ONE line", "Layout: info on its own line"};
            for (int i = 0; i < nRows; ++i) {
                const ImVec2 a(l0.x, l0.y + rowH * i), b(l1.x, a.y + rowH); const bool h = io.MousePos.x >= a.x && io.MousePos.x <= b.x && io.MousePos.y >= a.y && io.MousePos.y < b.y;
                if (i < nEx) {   // the extra rows of this box (scoreboard): the same choices as its tab in the menu
                    const OvExtra& e = ovExtraP[i]; const float md = (a.x + b.x) * 0.5f;
                    if (h && e.tip) TipShow("%s", e.tip);
                    if (e.names) {
                        dl->AddRectFilled(a, b, h ? IM_COL32(70, 70, 70, 240) : IM_COL32(35, 35, 35, 240), 3.0f); dl->AddText(font, fs, ImVec2(a.x + 6.0f, a.y + 3.0f), IM_COL32(255, 255, 255, 255), e.names[std::clamp(*e.v, e.lo, e.hi)]);
                        if (h && ImGui::IsMouseClicked(0)) { *e.v = *e.v >= e.hi ? e.lo : *e.v + 1; SaveAllSettings(); return; }
                    } else {
                        const bool hl = h && io.MousePos.x < md, hr = h && io.MousePos.x >= md; char vb[32]; snprintf(vb, sizeof vb, "%d%%", *e.v);
                        dl->AddRectFilled(a, ImVec2(md, b.y), hl ? IM_COL32(70, 70, 70, 240) : IM_COL32(35, 35, 35, 240), 3.0f); dl->AddRectFilled(ImVec2(md, a.y), b, hr ? IM_COL32(70, 70, 70, 240) : IM_COL32(35, 35, 35, 240), 3.0f);
                        dl->AddText(font, fs, ImVec2(a.x + 6.0f, a.y + 3.0f), IM_COL32(255, 255, 255, 255), e.less); dl->AddText(font, fs, ImVec2(md + 6.0f, a.y + 3.0f), IM_COL32(255, 255, 255, 255), e.more);
                        const ImVec2 vz = font->CalcTextSizeA(fs, FLT_MAX, 0.0f, vb); dl->AddText(font, fs, ImVec2(b.x - vz.x - 6.0f, a.y + 3.0f), IM_COL32(170, 200, 255, 255), vb);
                        if (h && ImGui::IsMouseClicked(0)) { *e.v = std::clamp(*e.v + (hr ? e.step : -e.step), e.lo, e.hi); SaveAllSettings(); return; }
                    }
                    continue;
                }
                const int j = i - nEx;   // the usual rows: 0 text size, 1..3 layout, then the text styles
                const bool on = j == 0 ? false : j <= 3 ? c.layout == j - 1 : c.fstyle == j - 4;
                if (j == 0) {   // text size: "-" on the left half, "+" on the right half
                    const float mid = (a.x + b.x) * 0.5f; const bool hl = h && io.MousePos.x < mid, hr = h && io.MousePos.x >= mid;
                    dl->AddRectFilled(a, ImVec2(mid, b.y), hl ? IM_COL32(70, 70, 70, 240) : IM_COL32(35, 35, 35, 240), 3.0f); dl->AddRectFilled(ImVec2(mid, a.y), b, hr ? IM_COL32(70, 70, 70, 240) : IM_COL32(35, 35, 35, 240), 3.0f);
                    char sz[48]; snprintf(sz, sizeof sz, "Text smaller (%d%%)", c.size); dl->AddText(font, fs, ImVec2(a.x + 6.0f, a.y + 3.0f), IM_COL32(255, 255, 255, 255), sz); dl->AddText(font, fs, ImVec2(mid + 6.0f, a.y + 3.0f), IM_COL32(255, 255, 255, 255), "Text bigger");   // left half = smaller, right half = bigger
                    if (h && ImGui::IsMouseClicked(0)) { c.size = std::clamp(c.size + (hr ? 10 : -10), 50, 400); SaveAllSettings(); return; }
                    continue;
                }
                if (h || on) dl->AddRectFilled(a, b, on ? IM_COL32(40, 120, 220, 235) : IM_COL32(70, 70, 70, 240), 3.0f);
                dl->AddText(font, fs, ImVec2(a.x + 6.0f, a.y + 3.0f), IM_COL32(255, 255, 255, 255), j <= 3 ? lay[j - 1] : kChatStyleNames[j - 4]);
                if (h && ImGui::IsMouseClicked(0)) { if (j <= 3) c.layout = j - 1; else c.fstyle = j - 4; SaveAllSettings(); if (j > 3) fontOpen = nullptr; return; }
            }
        }
    }
    if ((onAa || inList) && ImGui::IsMouseClicked(0) && !inList) { fontOpen = fontOpen == &c ? nullptr : &c; return; }
    if (inList) return;
    const bool onPin = barHit || onAa;
    if (act == 1) { c.pin = !c.pin; SaveAllSettings(); }
    else if ((act == 2 || act == 3) && !c.pin) { c.size = std::clamp(c.size + (act == 3 ? 10 : -10), 50, 400); SaveAllSettings(); }
    else if (act == 4 && !c.pin) { c.x = 50; c.y = 4; c.w = 0; SaveAllSettings(); }
    if (grip == &c) {   // stretching: the box stays centred, the width follows the mouse
        ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
        if (ImGui::IsMouseDown(0)) c.w = std::clamp(static_cast<int>(std::lround(std::fabs(io.MousePos.x - io.DisplaySize.x * c.x / 100.0f) * 2.0f / io.DisplaySize.x * 100.0f)), 5, 100);
        else { grip = nullptr; SaveAllSettings(); }
        return;
    }
    if (overBox && !c.pin && !onPin) { dl->AddRectFilled(ImVec2(mn.x, mn.y), ImVec2(mn.x + 3.0f, mx.y), IM_COL32(255, 255, 255, 110)); dl->AddRectFilled(ImVec2(mx.x - 3.0f, mn.y), mx, IM_COL32(255, 255, 255, 110)); if (onGrip) TipShow("Pull to stretch this box wider or narrower."); }
    if (act) return;
    if (onGrip && !onPin) { ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW); if (ImGui::IsMouseClicked(0)) { grip = &c; return; } }
    if (c.pin || onGrip || onPin) return;
    PreviewDrag(mn, mx, c.x, c.y, 0);
}
struct OvSplitStyle { int mode = 0, fade = 50, border = 0, thick = 100, scoreNear = 0; };   // border: 0 separate boxes (default), 1 one big box, 2 outer edges only   // scoreboard background when the two sides are spaced apart: 0 dissolve towards the middle (default), 1 two separate boxes, 2 one box that gets longer
static OvSplitStyle ovSplit;
// A scoreboard row with a clear middle: [picture] name ........ score | gap | score ........ name [picture]. The middle stays free for the game's own round counter / lights.
static float OvDrawSplitImpl(OvCfg& c, const std::vector<OvLine>& rows, bool preview, int spacingPct, float* needW) {   // returns the bottom edge (0 = nothing drawn); needW: only measure the narrowest width this layout needs
    ImDrawList* dl = ImGui::GetForegroundDrawList(); ImFont* font = ChatFontFor(c.fstyle, ImGui::GetFont()); const ImVec2 ds = ImGui::GetIO().DisplaySize; if (ds.x <= 0 || ds.y <= 0 || rows.empty()) return 0.0f;
    const float base = ImGui::GetFontSize() * std::clamp(c.size, 50, 400) / 100.0f, pad = base * 0.45f, ref = base * 1.25f;   // the gap and the fade use the main row's size, so every row lines up
    const int a = std::clamp(c.alpha, 10, 100), mode = std::clamp(ovSplit.mode, 0, 2);
    struct R { std::string nL, nR; ImVec2 zl, zr, sl, sr, za, zb; float fs, fsS, th, d, pg, mid, rowH; const OvLine* l; }; std::vector<R> rs; rs.reserve(rows.size());
    float content = 0.0f, sumH = 0.0f;
    for (const OvLine& l : rows) {
        R r{}; r.l = &l; r.fs = base * l.scale; r.nL = OvFold(l.text); r.nR = OvFold(l.textR);
        r.zl = font->CalcTextSizeA(r.fs, FLT_MAX, 0.0f, r.nL.c_str()); r.zr = font->CalcTextSizeA(r.fs, FLT_MAX, 0.0f, r.nR.c_str()); r.fsS = r.fs * l.scoreScale; r.sl = font->CalcTextSizeA(r.fsS, FLT_MAX, 0.0f, l.sL.c_str()); r.sr = font->CalcTextSizeA(r.fsS, FLT_MAX, 0.0f, l.sR.c_str());
        r.th = (std::max)((std::max)(r.zl.y, r.zr.y), (std::max)(r.sl.y, r.sr.y)); r.za = l.auxL.empty() ? ImVec2(0, 0) : font->CalcTextSizeA(r.fs * l.auxScale, FLT_MAX, 0.0f, OvFold(l.auxL).c_str()); r.zb = l.auxR.empty() ? ImVec2(0, 0) : font->CalcTextSizeA(r.fs * l.auxScale, FLT_MAX, 0.0f, OvFold(l.auxR).c_str()); r.d = (l.picL || l.picR) ? r.th * 1.15f * std::clamp(ovPic.size, 50, 200) / 100.0f : 0.0f; r.pg = r.d * 0.25f; r.mid = r.th * 0.6f; r.rowH = (std::max)(r.th, r.d);
        const float gL = (l.picL ? r.d + r.pg : 0.0f) + r.zl.x + (r.za.x > 0 ? r.th * 0.5f + r.za.x : 0.0f) + (l.sL.empty() ? 0.0f : r.mid + r.sl.x), gR = (l.picR ? r.d + r.pg : 0.0f) + r.zr.x + (r.zb.x > 0 ? r.th * 0.5f + r.zb.x : 0.0f) + (l.sR.empty() ? 0.0f : r.mid + r.sr.x);
        content = (std::max)(content, (std::max)(gL, gR)); sumH += r.rowH; rs.push_back(r);
    }
    const float rowGap = pad * 0.5f, h = pad * 2 + sumH + rowGap * static_cast<float>(rs.size() - 1);
    const float fadeW = mode == 0 ? ref * std::clamp(ovSplit.fade, 0, 100) / 25.0f : 0.0f, halfBox = content + pad * 2 + fadeW;
    const float gapPx = (std::max)(0.0f, (std::min)(ref * 5.0f * std::clamp(spacingPct, 0, 3000) / 100.0f, ds.x - halfBox * 2));   // never wider than the screen
    if (needW) { *needW = halfBox * 2 + (std::max)(0.0f, (std::min)(ref * 5.0f * std::clamp(spacingPct, 0, 3000) / 100.0f, ds.x - halfBox * 2)); return 0.0f; }
    const float userW = c.w > 0 ? ds.x * c.w / 100.0f : 0.0f;   // stretched by the user: the extra width goes to the middle gap
    const float w = (std::max)(halfBox * 2 + gapPx, (std::min)(userW, ds.x));
    ImVec2 mn(ds.x * c.x / 100.0f - w * 0.5f, ds.y * c.y / 100.0f); mn.x = std::clamp(mn.x, 0.0f, (std::max)(0.0f, ds.x - w)); mn.y = std::clamp(mn.y, 0.0f, (std::max)(0.0f, ds.y - h)); const ImVec2 mx(mn.x + w, mn.y + h);
    OvBusyAdd(mn, mx);
    const float gl = mn.x + halfBox, gr = mx.x - halfBox, r0 = static_cast<float>(c.round) * base / 16.0f, bt = (std::max)(1.0f, base / 12.0f) * std::clamp(ovSplit.thick, 25, 400) / 100.0f;   // gl / gr: the inner edges of the two halves
    const ImU32 bg = OvPack(c.bg, c.bgAlpha * a / 100), bgClear = bg & 0x00FFFFFF, bc = OvPack(c.borderCol, a);
    if (c.bgAlpha > 0) {   // one background for the whole block, not one per row
        if (mode == 2) dl->AddRectFilled(mn, mx, bg, r0);
        else if (mode == 1) { dl->AddRectFilled(mn, ImVec2(gl, mx.y), bg, r0); dl->AddRectFilled(ImVec2(gr, mn.y), mx, bg, r0); }
        else {
            dl->AddRectFilled(mn, ImVec2(gl - fadeW, mx.y), bg, r0, ImDrawFlags_RoundCornersLeft); dl->AddRectFilledMultiColor(ImVec2(gl - fadeW, mn.y), ImVec2(gl, mx.y), bg, bgClear, bgClear, bg);
            dl->AddRectFilled(ImVec2(gr + fadeW, mn.y), mx, bg, r0, ImDrawFlags_RoundCornersRight); dl->AddRectFilledMultiColor(ImVec2(gr, mn.y), ImVec2(gr + fadeW, mx.y), bgClear, bg, bg, bgClear);
        }
    }
    if (c.border) {   // ONE border around the whole block (all rows together)
        const int bm = std::clamp(ovSplit.border, 0, 2);
        if (bm == 1) dl->AddRect(mn, mx, bc, r0, 0, bt);
        else if (bm == 0) { dl->AddRect(mn, ImVec2(gl, mx.y), bc, r0, 0, bt); dl->AddRect(ImVec2(gr, mn.y), mx, bc, r0, 0, bt); }
        else {   // only the outer edges: the inner ends stay open
            const float rr = (std::min)(r0, h * 0.5f); const float xl = gl - fadeW, xr = gr + fadeW;
            dl->PathClear(); dl->PathLineTo(ImVec2(xl, mn.y)); dl->PathLineTo(ImVec2(mn.x + rr, mn.y)); dl->PathArcTo(ImVec2(mn.x + rr, mn.y + rr), rr, IM_PI, IM_PI * 1.5f, 6); dl->PathLineTo(ImVec2(mn.x, mx.y - rr)); dl->PathArcTo(ImVec2(mn.x + rr, mx.y - rr), rr, IM_PI * 0.5f, IM_PI, 6); dl->PathLineTo(ImVec2(xl, mx.y)); dl->PathStroke(bc, 0, bt);
            dl->PathClear(); dl->PathLineTo(ImVec2(xr, mn.y)); dl->PathLineTo(ImVec2(mx.x - rr, mn.y)); dl->PathArcTo(ImVec2(mx.x - rr, mn.y + rr), rr, IM_PI * 1.5f, IM_PI * 2.0f, 6); dl->PathLineTo(ImVec2(mx.x, mx.y - rr)); dl->PathArcTo(ImVec2(mx.x - rr, mx.y - rr), rr, 0.0f, IM_PI * 0.5f, 6); dl->PathLineTo(ImVec2(xr, mx.y)); dl->PathStroke(bc, 0, bt);
        }
    }
    float y = mn.y + pad;
    for (const R& r : rs) {
        const OvLine& l = *r.l; const int col = l.col >= 0 ? l.col : c.col; const ImU32 tc = OvPack(col, a), sh = IM_COL32(0, 0, 0, 160 * a / 100);
        const auto text = [&](float x, float ty, const std::string& s, float sz) { dl->AddText(font, sz, ImVec2(x + 1, ty + 1), sh, s.c_str()); AddStyledText(dl, font, sz, ImVec2(x, ty), tc, s.c_str(), 0.0f, c.fstyle); };
        float x = mn.x + pad; if (l.picL) { OvPicDraw(dl, ImVec2(x, y + (r.rowH - r.d) * 0.5f), r.d, l.picL); x += r.d + r.pg; }
        text(x, y + (r.rowH - r.zl.y) * 0.5f, r.nL, r.fs);
        if (!l.auxL.empty()) { const float fa = r.fs * l.auxScale; const ImU32 ac = OvPack(l.auxCol, a); const std::string t = OvFold(l.auxL); const float ax = x + r.zl.x + r.th * 0.5f, ay = y + (r.rowH - r.za.y) * 0.5f; dl->AddText(font, fa, ImVec2(ax + 1, ay + 1), sh, t.c_str()); dl->AddText(font, fa, ImVec2(ax, ay), ac, t.c_str()); }
        const float nearK = std::clamp(ovSplit.scoreNear, 0, 100) / 100.0f;   // 0: each score at the middle edge of its side; 100: right next to its name (and the info after the name)
        if (!l.sL.empty()) { float sx = gl - pad - fadeW - r.sl.x; const float lim = x + r.zl.x + (r.za.x > 0 ? r.th * 0.5f + r.za.x : 0.0f) + r.th * 0.4f; if (nearK > 0.0f && lim < sx) sx += (lim - sx) * nearK; text(sx, y + (r.rowH - r.sl.y) * 0.5f, l.sL, r.fsS); }
        float xr2 = mx.x - pad; if (l.picR) { OvPicDraw(dl, ImVec2(xr2 - r.d, y + (r.rowH - r.d) * 0.5f), r.d, l.picR); xr2 -= r.d + r.pg; }
        if (!l.sR.empty()) { float sx = gr + pad + fadeW; const float lim = xr2 - r.zr.x - (r.zb.x > 0 ? r.th * 0.5f + r.zb.x : 0.0f) - r.th * 0.4f - r.sr.x; if (nearK > 0.0f && lim > sx) sx += (lim - sx) * nearK; text(sx, y + (r.rowH - r.sr.y) * 0.5f, l.sR, r.fsS); }
        text(xr2 - r.zr.x, y + (r.rowH - r.zr.y) * 0.5f, r.nR, r.fs);
        if (!l.auxR.empty()) { const float fa = r.fs * l.auxScale; const ImU32 ac = OvPack(l.auxCol, a); const std::string t = OvFold(l.auxR); const float ax = xr2 - r.zr.x - r.th * 0.5f - r.zb.x, ay = y + (r.rowH - r.zb.y) * 0.5f; dl->AddText(font, fa, ImVec2(ax + 1, ay + 1), sh, t.c_str()); dl->AddText(font, fa, ImVec2(ax, ay), ac, t.c_str()); }
        y += r.rowH + rowGap;
    }
    OvInteract(c, mn, mx, preview, gr);   // the split scoreboard: the toolbar sits at the left side of the right-hand box
    return mx.y;
}
// The scoreboard block. When the box is stretched wide enough, the info rows (round, series, game, rounds won) move up next to the names: [picture] name  info ... score | score ... info  name [picture]. Narrower: the info stays on its own line(s) below.
static float OvDrawSplitBlock(OvCfg& c, const std::vector<OvLine>& rows, bool preview, int spacingPct) {
    if ((c.w > 0 || c.layout == 1) && c.layout != 2 && rows.size() > 1) {
        std::vector<OvLine> m; m.push_back(rows[0]);
        for (size_t i = 1; i < rows.size(); ++i) {
            const OvLine& r = rows[i]; if (!r.split) { m.clear(); break; }
            const auto add = [](std::string& to, const std::string& t) { if (!t.empty()) to += (to.empty() ? "" : "  -  ") + t; };
            add(m[0].auxL, r.text); add(m[0].auxR, r.textR); m[0].auxCol = r.col >= 0 ? r.col : 0x9FB4C8;
        }
        if (!m.empty()) {
            float need = 0.0f; OvDrawSplitImpl(c, m, false, spacingPct, &need);
            if (need > 0.0f && (c.layout == 1 || need <= ImGui::GetIO().DisplaySize.x * c.w / 100.0f)) return OvDrawSplitImpl(c, m, preview, spacingPct, nullptr);
        }
    }
    return OvDrawSplitImpl(c, rows, preview, spacingPct, nullptr);
}
static void OvDraw(OvCfg& c, const std::vector<OvLine>& lines0, bool preview, const float* topY = nullptr) {
    if (lines0.empty()) return;
    std::vector<OvLine> one;   // layout 'all on ONE line': the rows are joined into one line (plain boxes)
    if (c.layout == 1 && lines0.size() > 1) { bool ok = true; for (const auto& l : lines0) if (l.split) ok = false; if (ok) { OvLine j = lines0[0]; j.picR = lines0.back().picR; for (size_t i = 1; i < lines0.size(); ++i) { if (lines0[i].text.empty() || lines0[i].text == " ") continue; j.text += "   " + lines0[i].text; } one.push_back(j); } }
    const std::vector<OvLine>& lines = one.empty() ? lines0 : one;
    ImDrawList* dl = ImGui::GetForegroundDrawList(); ImFont* font = ChatFontFor(c.fstyle, ImGui::GetFont()); const ImVec2 ds = ImGui::GetIO().DisplaySize;
    if (ds.x <= 0 || ds.y <= 0) return;
    const float base = ImGui::GetFontSize() * std::clamp(c.size, 50, 400) / 100.0f, pad = base * 0.45f;
    std::vector<std::string> txt; txt.reserve(lines.size()); for (const auto& l : lines) txt.push_back(OvFold(l.text));
    float w = 0, h = 0; std::vector<ImVec2> sz; std::vector<float> ex, rh, pd; sz.reserve(lines.size()); ex.reserve(lines.size()); rh.reserve(lines.size()); pd.reserve(lines.size());
    for (size_t li = 0; li < lines.size(); ++li) {
        const auto& l = lines[li]; const ImVec2 s = font->CalcTextSizeA(base * l.scale, FLT_MAX, 0.0f, txt[li].c_str()); sz.push_back(s);
        const float d = (l.picL || l.picR) ? s.y * 1.15f * std::clamp(ovPic.size, 50, 200) / 100.0f : 0.0f, gap = d * 0.25f;   // the picture scales with the box (it follows the text height)
        pd.push_back(d); ex.push_back((l.picL ? d + gap : 0.0f) + (l.picR ? d + gap : 0.0f)); rh.push_back((std::max)(s.y, d));
        w = (std::max)(w, s.x + ex.back()); h += rh.back() + base * 0.12f;
    }
    w += pad * 2; h += pad * 2 - base * 0.12f;
    if (c.w > 0) w = (std::max)(w, (std::min)(ds.x * c.w / 100.0f, ds.x));   // stretched by the user
    ImVec2 mn(ds.x * c.x / 100.0f - w * 0.5f, ds.y * c.y / 100.0f); mn.x = std::clamp(mn.x, 0.0f, (std::max)(0.0f, ds.x - w)); mn.y = std::clamp(topY ? *topY : mn.y, 0.0f, (std::max)(0.0f, ds.y - h));
    const ImVec2 mx(mn.x + w, mn.y + h);
    OvBusyAdd(mn, mx);
    const int a = std::clamp(c.alpha, 10, 100);
    if (c.bgAlpha > 0) dl->AddRectFilled(mn, mx, OvPack(c.bg, c.bgAlpha * a / 100), static_cast<float>(c.round) * base / 16.0f);
    if (c.border) dl->AddRect(mn, mx, OvPack(c.borderCol, a), static_cast<float>(c.round) * base / 16.0f, 0, (std::max)(1.0f, base / 12.0f));
    float y = mn.y + pad;
    for (size_t i = 0; i < lines.size(); ++i) {
        const float total = sz[i].x + ex[i], x0 = mn.x + (w - total) * 0.5f, d = pd[i], gap = d * 0.25f; float x = x0;
        if (lines[i].picL) { OvPicDraw(dl, ImVec2(x, y + (rh[i] - d) * 0.5f), d, lines[i].picL); x += d + gap; }
        const int col = lines[i].col >= 0 ? lines[i].col : c.col; const float ty = y + (rh[i] - sz[i].y) * 0.5f;
        dl->AddText(font, base * lines[i].scale, ImVec2(x + 1, ty + 1), IM_COL32(0, 0, 0, 160 * a / 100), txt[i].c_str());
        AddStyledText(dl, font, base * lines[i].scale, ImVec2(x, ty), OvPack(col, a), txt[i].c_str(), 0.0f, c.fstyle);
        x += sz[i].x; if (lines[i].picR) OvPicDraw(dl, ImVec2(x + gap, y + (rh[i] - d) * 0.5f), d, lines[i].picR);
        y += rh[i] + base * 0.12f;
    }
    OvInteract(c, mn, mx, preview);
}
static void OvColor(const char* label, int& rgb) {
    float v[3] = {((rgb >> 16) & 255) / 255.0f, ((rgb >> 8) & 255) / 255.0f, (rgb & 255) / 255.0f};
    if (ImGui::ColorEdit3(label, v, ImGuiColorEditFlags_NoInputs)) { rgb = (static_cast<int>(v[0] * 255 + 0.5f) << 16) | (static_cast<int>(v[1] * 255 + 0.5f) << 8) | static_cast<int>(v[2] * 255 + 0.5f); ovDirty = true; }
}
// The settings of one box: show, where, how big, colours, border, mouse dragging, reset.
struct OvPreset { const char* name; int x, y, size, alpha, col, bg, bgAlpha, round; bool border; int borderCol; };
static const OvPreset kOvPresets[] = {
    {"Default (clean dark)",   50, 4, 100, 100, 0xFFFFFF, 0x10161E, 70, 6,  false, 0x66FF99},
    {"Tekken Gold",            50, 4, 100, 100, 0xFFD34D, 0x1A1205, 80, 2,  true,  0xFFB000},
    {"Heihachi Red",           50, 4, 100, 100, 0xFFFFFF, 0x4A0A0A, 85, 0,  true,  0xFF2A2A},
    {"Kazuya Purple",          50, 4, 100, 100, 0xE6CCFF, 0x1E0A33, 85, 4,  true,  0xB04DFF},
    {"Electric Blue (Jin)",    50, 4, 100, 100, 0xBFF0FF, 0x061A2E, 80, 4,  true,  0x2EC8FF},
    {"Devil Flame",            50, 4, 100, 100, 0xFFE0B0, 0x2A0800, 85, 0,  true,  0xFF6A00},
    {"Rage Art Orange",        50, 4, 100, 100, 0x1A0A00, 0xFF9A1F, 90, 0,  true,  0xFFFFFF},
    {"Arcade Green",           50, 4, 100, 100, 0x66FF99, 0x031A0C, 80, 0,  true,  0x66FF99},
    {"Neon Pink",              50, 4, 100, 100, 0xFFFFFF, 0x2A0524, 80, 8,  true,  0xFF3DCB},
    {"Ice White",              50, 4, 100, 100, 0x10202E, 0xE8F4FF, 85, 6,  false, 0x66FF99},
    {"Blood Moon",             50, 4, 100, 100, 0xFFB0B0, 0x1A0000, 90, 0,  true,  0xB00000},
    {"Tournament Broadcast",   50, 4, 100, 100, 0xFFFFFF, 0x0B1F3A, 92, 0,  true,  0xFFD34D},
    {"Text only (no box)",     50, 4, 100, 100, 0xFFFFFF, 0x000000, 0,  0,  false, 0x66FF99},
};
static bool OvRSlider(const char* label, int* v, int lo, int hi, int def, const char* fmt = "%d") {   // a slider with a small R button that puts it back to its default
    ImGui::PushID(label); const bool atDef = *v == def; bool ch = false;
    ImGui::BeginDisabled(atDef); if (ImGui::SmallButton("R")) { *v = def; ch = true; } ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) { ImGui::BeginTooltip(); ImGui::Text("Back to the default (%d)", def); ImGui::EndTooltip(); }
    ImGui::SameLine(0, 4); ImGui::SetNextItemWidth(240); if (ImGui::SliderInt(label, v, lo, hi, fmt)) ch = true; ImGui::PopID(); return ch;
}
// prev: the chapter's "show a preview" timer for this box (nullptr = no preview button)
static void OvPreviewToggle(uint64_t* prev, uint64_t ms) {   // the preview buttons: press again to close; with "keep preview on" it stays until closed (it hides by itself when a real match starts)
    const uint64_t now = GetTickCount64(); if (*prev > now) *prev = 0; else *prev = Ex.tt.prevKeep ? UINT64_MAX : now + ms;
}
static void DrawOvEditor(const char* id, OvCfg& c, const OvCfg& def, const char* what, const char* onLabel = nullptr, const char* onTip = nullptr, uint64_t* prev = nullptr, int* key = nullptr, int keyId = 0, const char* prevName = nullptr, const char* keyLabel = nullptr) {
    ImGui::PushID(id);
    if (ImGui::Checkbox(onLabel ? onLabel : "Show it on the game screen", &c.on)) SaveAllSettings();
    Tip(onTip ? onTip : "Default OFF. Draws this box on top of the game.");
    if (prev) { ImGui::SameLine(); const bool on = *prev > GetTickCount64(); const std::string pbl = on ? std::string("Close preview") : std::string("Preview ") + (prevName ? std::string(prevName) + " " : std::string()) + (Ex.tt.prevKeep ? "(stays on)" : "(12 s)"); if (ImGui::SmallButton(pbl.c_str())) OvPreviewToggle(prev, 12000); Tip("Shows this box on the game screen with sample text, even when it is switched off. Press again to close it. It lasts 12 seconds, or stays until you close it when 'Keep the preview on' is ticked (Tournament > Overlays). A real match hides it.");}
    if (key) HotkeyRow(keyLabel ? keyLabel : "Key: show / hide this box", keyId, key, "Unassigned by default. Switches this box on or off in the game.");
    ImGui::SetNextItemWidth(240);
    if (ImGui::BeginCombo("Style preset", "choose a look...")) {
        for (const OvPreset& pr : kOvPresets) if (ImGui::Selectable(pr.name)) { c.col = pr.col; c.bg = pr.bg; c.bgAlpha = pr.bgAlpha; c.round = pr.round; c.border = pr.border; c.borderCol = pr.borderCol; c.alpha = pr.alpha; SaveAllSettings(); if (prev) *prev = GetTickCount64() + 8000; }
        ImGui::EndCombo();
    }
    Tip("Ready-made Tekken-style looks: colours, background, corners and border. Position and size are not changed. You can still change every colour afterwards; 'Reset this box' goes back to the default look.");
    if (OvRSlider("Left / right position", &c.x, 0, 100, def.x, "%d%%")) ovDirty = true; Tip("0 = left edge, 50 = middle, 100 = right edge of the screen. This is the middle of the box.");
    if (OvRSlider("Up / down position", &c.y, 0, 95, def.y, "%d%%")) ovDirty = true; Tip("0 = top of the screen, 95 = the bottom. This is the top of the box.");
    if (OvRSlider("Size", &c.size, 50, 400, def.size, "%d%%")) ovDirty = true; Tip("50% = half of the normal text size, 400% = four times.");
    if (OvRSlider("Opacity (everything)", &c.alpha, 10, 100, def.alpha, "%d%%")) ovDirty = true;
    if (OvRSlider("Background opacity", &c.bgAlpha, 0, 100, def.bgAlpha, "%d%%")) ovDirty = true; Tip("0 = no background box, only the text.");
    if (OvRSlider("Corner roundness", &c.round, 0, 30, def.round)) ovDirty = true;
    { ImGui::SetNextItemWidth(240); int fs2 = std::clamp(c.fstyle, 0, kChatStyleCount - 1); if (ImGui::Combo("Font / text style", &fs2, kChatStyleNames, kChatStyleCount)) { c.fstyle = fs2; SaveAllSettings(); }
      Tip("Default Verdana Bold (if your Windows has it, else the normal font). The same on the box's toolbar: point at the box and press 'Aa'. One setting per box, shared by you and your opponent.");
      static const char* lays[] = {"Automatic (by width)", "All on one line", "Info on its own line"}; ImGui::SetNextItemWidth(240); int l2 = std::clamp(c.layout, 0, 2); if (ImGui::Combo("Layout", &l2, lays, 3)) { c.layout = l2; SaveAllSettings(); }
      Tip("Automatic: when the box is stretched wide enough, the round / series / game info moves next to the names. All on one line: picture, name, info, scores, all in one row. Info on its own line: the info always stays below. Same on the box's toolbar ('Aa').");
    }
    OvColor("Text colour", c.col); ImGui::SameLine(); OvColor("Background colour", c.bg);
    if (ImGui::Checkbox("Border", &c.border)) SaveAllSettings(); ImGui::SameLine(); ImGui::BeginDisabled(!c.border); OvColor("Border colour", c.borderCol); ImGui::EndDisabled();
    if (ImGui::Checkbox("I can drag and stretch it with the mouse in the game (while this menu is open)", &c.drag)) SaveAllSettings();
    Tip("Default ON. Open the menu, put the mouse over the box on the game screen and drag it with the left button; pull its left or right edge to make it wider or narrower. It is saved when you let go. Every box moves and stretches on its own.\nPress the Preview button first if it is not showing.");
    if (ImGui::Checkbox("Pin (lock this box where it is)", &c.pin)) SaveAllSettings();
    Tip("Default OFF. A pinned box cannot be moved or stretched with the mouse. The Pin button also shows on the box itself when the mouse is over it.");
    if (OvRSlider("Width (0 = automatic)", &c.w, 0, 100, def.w, "%d%%")) ovDirty = true; Tip("0 = the box is only as wide as its text. A higher number makes it that wide (in % of the screen). On the scoreboard, a wide box puts the round / series / game info next to the names instead of on its own line.");
    if (ImGui::Button("Reset this box (position, size, colours)")) { const bool on = c.on; c = def; c.on = on; SaveAllSettings(); }
    Tip("Puts the position, size, colours and border back to the defaults. Whether it is shown is not changed.");
    ImGui::TextDisabled("%s", what);
    OvSaveTick(); ImGui::PopID();
}
static void OvBullet(const char* text) { ImGui::Bullet(); ImGui::SameLine(); ImGui::TextWrapped("%s", text); }   // a bullet whose text wraps instead of running off the page
static void OvNote(const char* text) { ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled)); ImGui::TextWrapped("%s", text); ImGui::PopStyleColor(); }
static std::string OvClean(std::string s) { for (char& ch : s) if (ch == '\t' || ch == '\r' || ch == '\n') ch = ' '; return s; }
static std::string OvStamp(long long t, bool withTime) { if (t <= 0) return "-"; std::time_t tt = static_cast<std::time_t>(t); std::tm tmv{}; localtime_s(&tmv, &tt); char b[40]; std::strftime(b, sizeof b, withTime ? "%d %b %Y %H:%M" : "%d %b %Y", &tmv); return b; }
static void OvParts(long long t, int& y, int& mo, int& d, int& h, int& mi) { std::time_t tt = static_cast<std::time_t>(t > 0 ? t : std::time(nullptr)); std::tm tmv{}; localtime_s(&tmv, &tt); y = tmv.tm_year + 1900; mo = tmv.tm_mon + 1; d = tmv.tm_mday; h = tmv.tm_hour; mi = tmv.tm_min; }
static long long OvMake(int y, int mo, int d, int h, int mi) { std::tm tmv{}; tmv.tm_year = std::clamp(y, 2000, 2100) - 1900; tmv.tm_mon = std::clamp(mo, 1, 12) - 1; tmv.tm_mday = std::clamp(d, 1, 31); tmv.tm_hour = std::clamp(h, 0, 23); tmv.tm_min = std::clamp(mi, 0, 59); tmv.tm_isdst = -1; const std::time_t t = std::mktime(&tmv); return t == static_cast<std::time_t>(-1) ? 0 : static_cast<long long>(t); }
// A date and time editor: five small number boxes. Returns true when one changed.
static bool OvDateEdit(const char* id, long long& t) {
    int y, mo, d, h, mi; OvParts(t, y, mo, d, h, mi); bool ch = false; ImGui::PushID(id); const float w = ImGui::GetFontSize() * 4.2f;
    ImGui::SetNextItemWidth(w * 1.3f); ch |= ImGui::InputInt("##y", &y, 0, 0); ImGui::SameLine(0, 2); ImGui::TextUnformatted("-"); ImGui::SameLine(0, 2); ImGui::SetNextItemWidth(w); ch |= ImGui::InputInt("##mo", &mo, 0, 0); ImGui::SameLine(0, 2); ImGui::TextUnformatted("-"); ImGui::SameLine(0, 2); ImGui::SetNextItemWidth(w); ch |= ImGui::InputInt("##d", &d, 0, 0);
    ImGui::SameLine(); ImGui::SetNextItemWidth(w); ch |= ImGui::InputInt("##h", &h, 0, 0); ImGui::SameLine(0, 2); ImGui::TextUnformatted(":"); ImGui::SameLine(0, 2); ImGui::SetNextItemWidth(w); ch |= ImGui::InputInt("##mi", &mi, 0, 0);
    ImGui::PopID(); if (ch) t = OvMake(y, mo, d, h, mi); return ch;
}
static std::string OvLen(long long secs) { if (secs < 0) secs = 0; char b[32]; if (secs >= 3600) snprintf(b, sizeof b, "%lldh %02lldm", secs / 3600, (secs / 60) % 60); else snprintf(b, sizeof b, "%lld:%02lld", secs / 60, secs % 60); return b; }
static std::string OvStampNow() { std::time_t t = std::time(nullptr); std::tm tmv{}; localtime_s(&tmv, &t); char b[32]; std::strftime(b, sizeof b, "%Y%m%d-%H%M%S", &tmv); return b; }
static std::wstring OvDirOf(const std::string& d) { return d.empty() ? SettingsDir().wstring() : WidenUtf8(d); }
static void OvOpenFolder(const std::filesystem::path& d) { std::error_code ec; std::filesystem::create_directories(d, ec); const std::wstring w = d.wstring(); ShellExecuteW(nullptr, L"open", w.c_str(), nullptr, nullptr, SW_SHOWNORMAL); }
static bool OvWriteFileAtomic(const std::filesystem::path& path, const std::string& data) {
    std::error_code ec; std::filesystem::create_directories(path.parent_path(), ec);
    const std::filesystem::path tmp = path.wstring() + L".tmp";
    { std::ofstream f(tmp, std::ios::binary | std::ios::trunc); if (!f) return false; f.write(data.data(), static_cast<std::streamsize>(data.size())); if (!f) return false; }
    std::filesystem::rename(tmp, path, ec); if (ec) { ec.clear(); std::filesystem::remove(path, ec); ec.clear(); std::filesystem::rename(tmp, path, ec); }
    if (ec) { std::filesystem::remove(tmp, ec); return false; }
    return true;
}

static void OvWriteFileAsync(const std::filesystem::path& path, const std::string& data) { AsyncWriteFile(path.wstring(), data, false); }   // the same, without making the game wait for the disk

// ---------------------------------------------------------------- the match log
inline gfx::LogCh logMh{L"t8matches.log", "MATCHES & HISTORY", "Matches log"};
inline gfx::LogCh logRs{L"t8research.log", "RESULTS RESEARCH", "Research log"};
struct MhMatch { uint64_t id = 0; long long start = 0, end = 0; uint64_t opp = 0; std::string name; int myChara = -1, oppChara = -1, result = 0; bool star = false, voice = false, cam = false, off = false; std::string note; };   // off: an offline fight   // result: 0 not marked, 1 win, 2 loss
static std::vector<MhMatch> mhList; static std::string mhStatus; static bool mhLoaded = false, mhSaveBlocked = false;   // mhSaveBlocked: the file exists but could not be read in full, so it is never overwritten static std::string mhStatus;
static std::filesystem::path MhDir() { return Ex.mh.dir.empty() ? SettingsDir() : std::filesystem::path(WidenUtf8(Ex.mh.dir)); }
static std::filesystem::path MhFile() { return MhDir() / "t8_matches.tsv"; }
static std::wstring MhLogDir() { return OvDirOf(Ex.mh.logDir); }
static bool MhSave() {
    SlowGuard sg("saving the match list (build)");
    if (mhSaveBlocked) { gfx::LogLine(logMh, "not saved: the match file could not be read in full, so it is left untouched"); return false; }
    std::string out = "#T8 matches v1\n";
    for (const auto& m : mhList) out += std::to_string(m.id) + "\t" + std::to_string(m.start) + "\t" + std::to_string(m.end) + "\t" + std::to_string(m.opp) + "\t" + std::to_string(m.myChara) + "\t" + std::to_string(m.oppChara) + "\t" + std::to_string(m.result) + "\t" + (m.star ? "1" : "0") + "\t" + (m.voice ? "1" : "0") + "\t" + (m.cam ? "1" : "0") + "\t" + OvClean(m.name) + "\t" + OvClean(m.note) + "\t" + (m.off ? "1" : "0") + "\n";
    OvWriteFileAsync(MhFile(), out); const bool ok = true;
    return ok;
}
static void MhLoad() {
    mhLoaded = true; mhList.clear(); mhSaveBlocked = false;
    std::ifstream in(MhFile(), std::ios::binary);
    if (!in) { std::error_code e0; if (std::filesystem::exists(MhFile(), e0)) { mhSaveBlocked = true; gfx::LogLine(logMh, "the match file exists but could not be opened (in use?): it will not be overwritten"); } return; }
    std::string line; int bad = 0;
    while (std::getline(in, line)) {
        if (mhList.size() >= 200000) { mhSaveBlocked = true; gfx::LogLine(logMh, "the match file has more than 200000 matches: only the first are shown and the file is left untouched"); break; }
        while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) line.pop_back();
        if (line.empty() || line[0] == '#') continue;
        std::vector<std::string> f; size_t a = 0; while (true) { const size_t b = line.find('\t', a); f.push_back(line.substr(a, b == std::string::npos ? std::string::npos : b - a)); if (b == std::string::npos) break; a = b + 1; }
        if (f.size() < 12) { ++bad; continue; }
        try {
            MhMatch m; m.id = std::stoull(f[0]); m.start = std::stoll(f[1]); m.end = std::stoll(f[2]); m.opp = std::stoull(f[3]); m.myChara = std::stoi(f[4]); m.oppChara = std::stoi(f[5]); m.result = std::clamp(std::stoi(f[6]), 0, 2);
            m.star = f[7] == "1"; m.voice = f[8] == "1"; m.cam = f[9] == "1"; m.name = f[10].substr(0, 64); m.note = f[11].substr(0, 200); m.off = f.size() > 12 && f[12] == "1"; mhList.push_back(m);
        } catch (...) { ++bad; }
    }
    if (bad) gfx::LogLine(logMh, "%d unreadable line(s) skipped in %s", bad, Utf8(MhFile().wstring()).c_str());
}
static void MhEnsure() { if (!mhLoaded) MhLoad(); }
static int MhTrim() {   // oldest first goes: too many, or older than the age limit. Starred matches are kept.
    MhEnsure(); int removed = 0; const long long now = static_cast<long long>(std::time(nullptr));
    { int ageN = 0, plain = 0; for (const auto& m : mhList) if (!m.star) { ++plain; if (Ex.mh.keepDays > 0 && now - m.start > static_cast<long long>(Ex.mh.keepDays) * 86400) ++ageN; }
      const int total = static_cast<int>(mhList.size()); const int excess = Ex.mh.keepNoLimit ? 0 : (std::max)(0, total - ageN - Ex.mh.keepMax); const int rm = ageN + (std::min)(excess, plain - ageN);
      if (rm > 1 && !TrimMayRun(1, "match history", total, Ex.mh.keepNoLimit ? total : Ex.mh.keepMax, rm, []() { MhTrim(); }, []() { return MhFile(); })) return 0; }
    if (Ex.mh.keepDays > 0) for (size_t i = 0; i < mhList.size();) { if (!mhList[i].star && now - mhList[i].start > static_cast<long long>(Ex.mh.keepDays) * 86400) { mhList.erase(mhList.begin() + i); ++removed; } else ++i; }
    while (!Ex.mh.keepNoLimit && static_cast<int>(mhList.size()) > Ex.mh.keepMax) { size_t k = 0; while (k < mhList.size() && mhList[k].star) ++k; if (k >= mhList.size()) break; mhList.erase(mhList.begin() + k); ++removed; }
    if (removed) { gfx::LogLine(logMh, "trimmed %d old match(es)", removed); MhSave(); }
    return removed;
}
static std::vector<std::pair<uint64_t, std::string>> MhPins() {
    std::vector<std::pair<uint64_t, std::string>> v; const std::string& s = Ex.mh.pins; size_t a = 0;
    while (a < s.size()) { size_t b = s.find('|', a); if (b == std::string::npos) b = s.size(); const std::string item = s.substr(a, b - a); a = b + 1; const size_t c = item.find(':'); if (c == std::string::npos) continue;
        try { v.emplace_back(std::stoull(item.substr(0, c)), item.substr(c + 1)); } catch (...) {} }
    return v;
}
static void MhPinsStore(const std::vector<std::pair<uint64_t, std::string>>& v) { std::string o; for (const auto& p : v) { std::string n = p.second; for (char& c : n) if (c == '|') c = ' '; o += std::to_string(p.first) + ":" + n + "|"; } Ex.mh.pins = o; SaveAllSettings(); }
static void MhPinAdd(uint64_t id, const std::string& name) { if (!id) return; auto v = MhPins(); for (auto& p : v) if (p.first == id) { if (!name.empty()) p.second = name; MhPinsStore(v); return; } if (v.size() >= 200) return; v.emplace_back(id, name); MhPinsStore(v); gfx::LogLine(logMh, "a player was added to the Players tab by hand"); }
static void MhPinRemove(uint64_t id) { auto v = MhPins(); v.erase(std::remove_if(v.begin(), v.end(), [&](const auto& p) { return p.first == id; }), v.end()); MhPinsStore(v); }
static char mhFindBuf[64] = {};   // the search box of the Match log tab (the player search can fill it: "Show their matches")
static bool mhInLink = false; static uint64_t mhAskId = 0, mhAskUntil = 0, mhAskPreviewUntil = 0;
static MhMatch mhCur; static bool mhOpen = false; static uint64_t mhCurSince = 0, mhCurStartTick = 0, mhLabPeekUntil = 0, mhLastId = 0;
// The other player's name on "automatic" (Match log, Players tab, scoreboard, sets): the source chosen in TOURNAMENT > Names and pictures first, then the others in a fixed order
// (Tekken name, Steam name / console account name, Tekken ID), if "show the next available name" is ticked. Empty = nothing known.
static std::string OppNameFor(bool consoleOpp, const std::string& acct, const std::string& tekkenName, const std::string& tekkenId) {
    const int pick = consoleOpp ? Ex.tt.oppNameCon : Ex.tt.oppNameSteam;   // 0 = in-game Tekken name, 1 = Steam name / console account name, 2 = Tekken ID
    const std::string* order[3];
    if (pick == 1) { order[0] = &acct; order[1] = &tekkenName; order[2] = &tekkenId; }
    else if (pick == 2) { order[0] = &tekkenId; order[1] = &tekkenName; order[2] = &acct; }
    else { order[0] = &tekkenName; order[1] = &acct; order[2] = &tekkenId; }
    if (!Ex.tt.oppNameFb) return *order[0];   // fallback off: only the chosen name
    for (const std::string* s : order) if (!s->empty()) return *s;
    return std::string();
}
static bool OppIsConsole(uint64_t key) { if (!key || (key >> 32) == 0x01100001ull) return false; HistRow h; return HistRead(key, h) && h.console; }   // Steam IDs are never console players: no look-up for them   // from the PEOPLE list (it remembers console players by their match key)
// The name to show for a key when the match / player row has no name of its own: what the PEOPLE list knows (console account name, Tekken ID), else "Player 12345".
static std::string OppKeyName(uint64_t key, const std::string& name) {
    if (!name.empty()) return name;
    if (!key) return "Opponent";
    HistRow h;
    if (HistRead(key, h)) {
        const std::string n = h.console ? OppNameFor(true, h.platId, std::string(), TekkenFmt(h.tekken)) : h.name;
        if (!n.empty()) return n;
    }
    return "Player " + std::to_string(key % 100000);
}
static std::string MhNameOf(const MhMatch& m) { return OppKeyName(m.opp, m.name); }
static std::string ClConsoleName(uint64_t key, const std::string& plat, const std::string& tekken12) {   // the chat log: the name of a console opponent (what the match history shows)
    if (mhOpen && mhCur.opp == key && !mhCur.name.empty()) return mhCur.name;
    const std::string tid = tekken12.size() == 12 ? tekken12.substr(0, 4) + "-" + tekken12.substr(4, 4) + "-" + tekken12.substr(8, 4) : std::string();
    std::string n = OppNameFor(true, plat, std::string(), tid); if (n.empty()) n = OppKeyName(key, std::string());
    return OvUtf8Cut(n, 64);
}
// The small picture in front of an opponent's name (the same pictures as the PEOPLE list): a game controller for console players, the Steam profile picture for Steam players.
// It is only drawn (and only asked for) when the row is on screen, so a long list costs nothing for the rows you cannot see. Hidden in streamer mode.
static void OppIcon(uint64_t key) {
    const float s = ImGui::GetTextLineHeight(); const ImVec2 at = ImGui::GetCursorScreenPos();
    if (key && ImGui::IsRectVisible(at, ImVec2(at.x + s, at.y + s))) {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        if ((key >> 32) == 0x01100001ull) { if (!Ex.streamer) { VoiceChat::WantHistAvatar(key); DrawAvatar(dl, at, s, VoiceChat::HistAvatar(key)); } }
        else if (OppIsConsole(key)) DrawConsoleIcon(dl, at, s);
    }
    ImGui::Dummy(ImVec2(s, s)); ImGui::SameLine(0, 4);   // always the same space, so the names line up
}
// ---------------------------------------------------------------- automatic results (EXPERIMENTAL) and the research log
// The game is read for each fighter's damage taken. Idea: the damage counters fall back when a new round starts, and the fighter who took LESS damage in the
// round won it. Nothing here is proven yet: every step is written to the research log so it can be checked, and anything unclear stays unmarked.
struct RsRound { int w; int a, b; };   // one counted round: who won (0 = me, 1 = them, -1 a draw) and the damage each took
struct RsAutoT { std::vector<RsRound> hist; int wins[2] = {0, 0}, rounds = 0, lastWinner = -1, draws = 0; int maxD[2] = {0, 0}, lastD[2] = {0, 0}; int lastFrame = -1; uint64_t lastBoundary = 0; bool seen = false; int played = 0; };   // played = frames the game really ran since this round started (a frozen counter = old warm-up values, not a round)
static bool mhOffAct = false;   // an offline fight (against the computer) is being counted
static RsAutoT rsAu; static uint64_t rsLastSerial = 0, rsNextLine = 0; static int rsLogFrame = -1, rsLogD[2] = {0, 0}; static bool rsLogValid = false; static int rsLastSideMem = -2, rsLastSideSnap = -2;
static void RcMatchReset(); static void RcTick(uint64_t now); static void RcRefine(uint64_t now); static std::string RcStatusText();   // the exact round score (defined in LabUI.h)
static void RsReset() { rsAu = RsAutoT{}; RcMatchReset(); }
// ONLINE rounds-needed, learned from finished online matches (the offline number above comes from offline fights, and an online lobby can have other rules). Only used to split a SET into its games:
// the number counts once the same value came out of two finished matches in a row (the first match after the rules were changed teaches the new number, so a changed rule can only be wrong for one match).
static int rsOnLearn = 0, rsOnStreak = 0;
static void RsOnlineLearn(const char* why) {   // called when a match really ended (the fighters were loaded again): the winner's rounds are the rounds needed
    if (rsAu.draws > 0 || rsAu.lastWinner < 0) return;
    const int best = (std::max)(rsAu.wins[0], rsAu.wins[1]);
    if (rsAu.wins[0] == rsAu.wins[1] || best < 1 || best > 5 || rsAu.wins[rsAu.lastWinner] != best) return;
    if (best == rsOnLearn) ++rsOnStreak; else { rsOnLearn = best; rsOnStreak = 1; }
    gfx::LogLine(logRs, "online rounds needed (%s): %d, seen %d match(es) in a row%s", why, rsOnLearn, rsOnStreak, rsOnStreak >= 2 ? " - sets are split with this number" : "");
}
static int RsSplitNeed() { return Ex.mh.roundsNeed > 0 ? Ex.mh.roundsNeed : (rsOnStreak >= 2 ? rsOnLearn : 0); }   // 0 = not sure: no split
// Is what just ended really a round? A round ends with a K.O. (the loser has taken a lot of damage) or a time-out (the round ran for a long time). A small amount of damage that is
// recovered a moment later (a jab, a grey bar healing) also makes the counters "fall back", but that is NOT a round: in the 09:05 / 09:08 logs of build 109 two such events were counted
// as rounds I had won, which turned a 2 - 3 loss into "4 - 3 WIN".
static bool RsRoundReal(uint64_t now) {
    const int big = (std::max)((std::max)(rsAu.lastD[0], rsAu.lastD[1]), (std::max)(rsAu.maxD[0], rsAu.maxD[1]));
    return big >= 100 || (rsAu.lastBoundary != 0 && now - rsAu.lastBoundary >= 25000);
}
// mode 0: the damage counters fell back (a draw counts for BOTH fighters, as in the game). mode 1: the frame counter went back (as before: no check, a tie is not counted). mode 2: the match ended (checked, a tie is not counted).
// Returns false when the event was NOT a round (nothing is counted and the round keeps running).
static bool RsCloseRound(const char* why, uint64_t now, int mode) {
    const size_t histBefore = rsAu.hist.size();
    struct RcAfter { size_t h0; uint64_t t; ~RcAfter() { if (rsAu.hist.size() > h0) { RcRefine(t); if (rsAu.lastWinner >= 0) hitfx::FireGlobal(rsAu.lastWinner == 0 ? 1 : 0, hitfx::EV_ROUND); } } } rcAfter{histBefore, now};   // when a round was counted: check it against the exact score (if that is on)
    int a = rsAu.lastD[0], b = rsAu.lastD[1];   // the damage at the END of the round (a timeout is decided by what is left, and some damage is recovered during a round); the highest value only breaks a tie
    if (mode != 1 && !RsRoundReal(now)) { gfx::LogLine(logRs, "NOT a round (%s): only %d / %d damage and %lld s since the last round started, probably damage that healed back", why, a, b, rsAu.lastBoundary ? static_cast<long long>((now - rsAu.lastBoundary) / 1000) : -1LL); return false; }
    if (a == b) { a = rsAu.maxD[0]; b = rsAu.maxD[1]; }
    if (a == b) {
        if (mode == 0) { ++rsAu.wins[0]; ++rsAu.wins[1]; ++rsAu.rounds; ++rsAu.draws; rsAu.lastWinner = -1; rsAu.hist.push_back({-1, a, b}); gfx::LogLine(logRs, "round counted (%s): a DRAW, both took %d damage, both fighters get a round | rounds so far %d - %d", why, a, rsAu.wins[0], rsAu.wins[1]); }
        else gfx::LogLine(logRs, "round NOT counted (%s): both took %d damage, nobody clearly won", why, a);
    }
    else { const int w = a < b ? 0 : 1; ++rsAu.wins[w]; ++rsAu.rounds; rsAu.lastWinner = w; rsAu.hist.push_back({w, a, b}); gfx::LogLine(logRs, "round counted (%s): player %d won (damage taken %d vs %d) | rounds so far %d - %d", why, w + 1, a, b, rsAu.wins[0], rsAu.wins[1]); }
    return true;
}
static void RsFeed(uint64_t now) {   // called every frame while a match is open and automatic results are chosen
    if (!resbus::valid.load()) return; RcTick(now); const uint64_t sr = resbus::serial.load(); if (sr == rsLastSerial) return; rsLastSerial = sr;
    const int fr = resbus::frame.load(), d0 = resbus::dmg[0].load(), d1 = resbus::dmg[1].load();
    if (!rsAu.seen) { rsAu.seen = true; rsAu.maxD[0] = rsAu.lastD[0] = d0; rsAu.maxD[1] = rsAu.lastD[1] = d1; rsAu.lastFrame = fr; rsAu.lastBoundary = now; gfx::LogLine(logRs, "automatic: first reading, damage %d / %d, frame %d", d0, d1, fr); return; }   // lastBoundary = when the round now running started (the first one: when the fight was first seen)
    const bool dropped = (d0 < rsAu.lastD[0] || d1 < rsAu.lastD[1]) && d0 <= 5 && d1 <= 5, rewound = fr >= 0 && rsAu.lastFrame >= 0 && fr + 120 < rsAu.lastFrame;
    if (fr > rsAu.lastFrame && fr - rsAu.lastFrame < 600) rsAu.played += fr - rsAu.lastFrame;   // the fight clock really ran
    if ((dropped || rewound) && rsAu.played < 300 && now - rsAu.lastBoundary > 2500) {   // the readings were frozen old values (the warm-up before the loading screen), now the real fight starts: not a round
        gfx::LogLine(logRs, "NOT a round (%s): the game clock did not run (%d frames) since this round started, these were old values from before the loading screen; the real fight starts now", dropped ? "damage counters fell back" : "frame counter went back", rsAu.played);
        rsAu.lastBoundary = now; rsAu.maxD[0] = d0; rsAu.maxD[1] = d1; rsAu.lastD[0] = d0; rsAu.lastD[1] = d1; rsAu.lastFrame = fr; rsAu.played = 0;
        return;
    }
    bool closed = false;
    if ((dropped || rewound) && now - rsAu.lastBoundary > 2500 && (rsAu.maxD[0] > 0 || rsAu.maxD[1] > 0)) closed = RsCloseRound(dropped ? "damage counters fell back" : "frame counter went back", now, dropped ? 0 : 1);
    if (closed) { rsAu.lastBoundary = now; rsAu.maxD[0] = d0; rsAu.maxD[1] = d1; rsAu.played = 0; }
    else { rsAu.maxD[0] = (std::max)(rsAu.maxD[0], d0); rsAu.maxD[1] = (std::max)(rsAu.maxD[1], d1); }
    rsAu.lastD[0] = d0; rsAu.lastD[1] = d1; rsAu.lastFrame = fr;
}
static void RsSampleLog(uint64_t now) {   // the research log: about 4 lines a second while the game is being read, plus events
    if (!logRs.on.load()) return;
    const int ms = resbus::memSlot.load(), ss = VoiceChat::snapshotLocalSlot.load();
    if (ms != rsLastSideMem || ss != rsLastSideSnap) { rsLastSideMem = ms; rsLastSideSnap = ss; const char* verdict = (ms >= 0 && ss >= 0 && ms != ss) ? "THE TWO METHODS DISAGREE" : "same or one unknown"; gfx::LogLine(logRs, "side: game memory says %d, match info says %d (0 = player 1, 1 = player 2, -1 unknown) | in use: %d (%s)", ms, ss, VoiceChat::localPlayerSlot.load(), verdict); if (ms >= 0 && ss >= 0 && ms != ss) gfx::LogLine(logMh, "the two side methods disagree: game memory %d, match info %d", ms, ss); }
    const bool v = resbus::valid.load(); if (v != rsLogValid) { rsLogValid = v; gfx::LogLine(logRs, "EVENT fighters %s", v ? "readable" : "NOT readable (menu, loading or a hidden overlay)"); }
    if (!v || now < rsNextLine) return; rsNextLine = now + 250;
    const int fr = resbus::frame.load(), d0 = resbus::dmg[0].load(), d1 = resbus::dmg[1].load();
    if (rsLogFrame >= 0 && fr + 30 < rsLogFrame) gfx::LogLine(logRs, "EVENT frame counter went back: %d -> %d", rsLogFrame, fr);
    if (d0 < rsLogD[0] || d1 < rsLogD[1]) gfx::LogLine(logRs, "EVENT damage taken fell: %d/%d -> %d/%d", rsLogD[0], rsLogD[1], d0, d1);
    rsLogFrame = fr; rsLogD[0] = d0; rsLogD[1] = d1;
    gfx::LogLine(logRs, "frame %d | P1 char %d move %d dmg %d | P2 char %d move %d dmg %d | match %s | I am slot %d", fr, resbus::ch[0].load(), resbus::mv[0].load(), d0, resbus::ch[1].load(), resbus::mv[1].load(), d1, mhOpen ? "OPEN" : "none", VoiceChat::localPlayerSlot.load());
}
static void MhApplyAuto(MhMatch& m);   // below: decides the result of a finished match from the rounds counted
static void MhFinish(bool keep) {
    if (!mhOpen) return; mhOpen = false; mhCur.end = static_cast<long long>(std::time(nullptr));
    const long long len = mhCur.end - mhCur.start;
    if (!keep || len < Ex.mh.minSecs) { gfx::LogLine(logMh, "match with %s ended after %lld s: not kept (shorter than %d s or recording turned off)", MhNameOf(mhCur).c_str(), len, Ex.mh.minSecs); return; }
    if (Ex.mh.autoRes == 1 && rsAu.seen && (rsAu.maxD[0] > 0 || rsAu.maxD[1] > 0)) RsCloseRound("match ended", GetTickCount64(), 2);
    MhEnsure(); mhList.push_back(mhCur); mhLastId = mhCur.id; MhTrim(); MhSave();
    if (Ex.mh.autoRes == 1) MhApplyAuto(mhList.back());
    if (Ex.mh.ask.on) { mhAskId = mhCur.id; mhAskUntil = GetTickCount64() + static_cast<uint64_t>(Ex.mh.askSecs) * 1000; }
    gfx::LogLine(logMh, "match saved: %s | %lld s | characters %d vs %d | %d match(es) in the file", MhNameOf(mhCur).c_str(), len, mhCur.myChara, mhCur.oppChara, static_cast<int>(mhList.size()));
}
static MhMatch* MhFind(uint64_t id) { for (auto& m : mhList) if (m.id == id) return &m; return nullptr; }
static void TtLinkFromResult(int result);
static void TtOfflinePoint(int side);
static bool LabNeedsBus(); static void LabToggleRecord(); static void LabMarkKey(); static void LabNarrowHot(int mode); static void LabApplySet(bool undo); static void LabRowKeyPoll(const std::function<bool(int)>& edge);   // LabUI.h: the research lab records the frame counter next to its watched values
static void TtSeriesStart(bool offline);   // TourneyUI.h: the 'series' scoreboard mode (the score starts again for each new opponent / offline match)
static void TtSeriesEnd(bool offline);   // TourneyUI.h: a point from an offline fight (game player 1 = scoreboard player 1)   // defined in TourneyUI.h: a result I marked also scores the set (only when that option is ticked)
static void MhResult(MhMatch* m, int result) {
    if (!m) return; const bool changed = m->result != result; m->result = result; if (m != &mhCur) MhSave();
    gfx::LogLine(logMh, "result for %s set to %s", MhNameOf(*m).c_str(), result == 1 ? "win" : result == 2 ? "loss" : "not marked");
    if (changed && result && Ex.tt.linkResult && !mhInLink && !m->off) { mhInLink = true; TtLinkFromResult(result); mhInLink = false; }
}
static void MhResultByKey(int result) {   // the two keys: they mark the match that is running, or the last one that ended
    MhEnsure(); MhMatch* m = mhOpen ? &mhCur : MhFind(mhLastId);
    if (!m) { Notify("NO MATCH TO MARK", "Turn on 'Record my matches' and play a match first.", 3); return; }
    MhResult(m, result); mhAskId = 0; Notify(result == 1 ? "MATCH MARKED: WIN" : "MATCH MARKED: LOSS", HideName(MhNameOf(*m)).c_str(), 2.5);
}
static void MhApplyAuto(MhMatch& mt) {   // only when it is clear: one fighter won clearly more rounds, and at least 2
    const int me = VoiceChat::localPlayerSlot.load(); const int id = static_cast<int>(rsAu.rounds);
    if (me < 0) { gfx::LogLine(logRs, "automatic result: NOT set, my side is unknown"); return; }
    const int mine = rsAu.wins[0], theirs = rsAu.wins[1];   // the fighter readings are already "me first" (the reader swaps them by my side): index 0 is ME. Using my slot here swapped them a second time
    const int need = Ex.mh.roundsNeed > 0 ? Ex.mh.roundsNeed : (Ex.mh.roundsLearned >= 2 && Ex.mh.roundsLearned <= 5 ? Ex.mh.roundsLearned : 0);   // 0 = not known yet (a learned number outside 2..5 is a wrong one and is ignored)
    if (id > 9 || (std::max)(mine, theirs) > 5) { gfx::LogLine(logRs, "automatic result: NOT set (rounds counted %d - %d, %d round(s)): too many rounds for one match, a round was counted wrongly", mine, theirs, id); return; }
    if (id == 0 || (std::max)(mine, theirs) < (std::max)(2, need)) { gfx::LogLine(logRs, "automatic result: NOT set (rounds counted %d - %d, %d round(s)): not clear enough, left unmarked for you", mine, theirs, id); return; }
    // First to N rounds: without a draw the winner of the LAST round is the winner of the match and has exactly N rounds (the loser fewer). If the count and the last round disagree, or the count does not fit
    // (for example 4 - 3 when 3 rounds win), a round was counted wrongly: then the last round decides.
    const bool countFits = mine != theirs && (rsAu.draws > 0 || need <= 0 || ((std::max)(mine, theirs) == need && (std::min)(mine, theirs) < need));
    const bool lastAgrees = rsAu.lastWinner < 0 || (rsAu.lastWinner == 0) == (mine > theirs);
    int result = 0; std::string how; int shownMine = mine, shownTheirs = theirs;
    if (countFits && lastAgrees) result = mine > theirs ? 1 : 2;
    else if (rsAu.lastWinner == 0 || rsAu.lastWinner == 1) {
        result = rsAu.lastWinner == 0 ? 1 : 2; how = ", decided by the last round because the count does not fit";
        // Repair the count. A first-to-N match is over the moment somebody has N rounds, so the real rounds must make a valid story: the winner of the LAST round has exactly N rounds, the other fighter fewer,
        // and nobody had N earlier. Rounds are judged by damage, and a round where both fighters took about the same damage is the likeliest mistake. So: try switching the rounds with the closest damage (at most 2),
        // for N = the known match length (or 3 and 2 when it is not known yet), and take the valid story that needs the least change. (Build 120: "2 - 3 although I won 3 - 2", and "1 - 2 WIN" for a match
        // the opponent won 3 - 0 because the last round, 198 vs 211, was a coin flip.)
        const int nr = static_cast<int>(rsAu.hist.size());
        if (rsAu.draws == 0 && nr >= 2 && nr <= 9) {
            const int nList[2] = {need > 0 ? need : 3, need > 0 ? 0 : 2};
            int bestCost = 0x7fffffff, bestMask = 0, bestN = 0, bestFlips = 99, bestW0 = 0, bestW1 = 0;
            for (int ni = 0; ni < 2; ++ni) {
                const int N = nList[ni]; if (N < 2) continue;
                for (int mask = 1; mask < (1 << nr); ++mask) {
                    int flips = 0, cost = 0; for (int i = 0; i < nr; ++i) if (mask & (1 << i)) { ++flips; cost += std::abs(rsAu.hist[i].a - rsAu.hist[i].b); }
                    if (flips > 2 || cost > 90) continue;
                    int w[2] = {0, 0}; bool ok = true; int lastW = -1;
                    for (int i = 0; i < nr && ok; ++i) { const int win = rsAu.hist[i].w ^ ((mask >> i) & 1); ++w[win]; lastW = win; if (i < nr - 1 && w[win] >= N) ok = false; }
                    if (!ok || w[lastW] != N || w[1 - lastW] >= N) continue;
                    if (cost < bestCost || (cost == bestCost && flips < bestFlips)) { bestCost = cost; bestMask = mask; bestN = N; bestFlips = flips; bestW0 = w[0]; bestW1 = w[1]; }
                }
            }
            if (bestN > 0) {
                std::string which; for (int i = 0; i < nr; ++i) if (bestMask & (1 << i)) { if (!which.empty()) which += ", "; which += std::to_string(i + 1); }
                shownMine = bestW0; shownTheirs = bestW1; result = bestW0 > bestW1 ? 1 : 2;
                how = ", count corrected: round " + which + " (damage too close to call) switched so the score fits a first-to-" + std::to_string(bestN) + " match";
                gfx::LogLine(logRs, "automatic: the count %d - %d does not make a valid first-to-N match; switching round(s) %s (closest damage, total %d) gives %d - %d for first-to-%d", mine, theirs, which.c_str(), bestCost, shownMine, shownTheirs, bestN);
            }
        }
    }
    if (!result) { gfx::LogLine(logRs, "automatic result: NOT set (rounds counted %d - %d do not fit a first-to-%d match and the last round was not clear)", mine, theirs, need); return; }
    mt.note += std::string(mt.note.empty() ? "" : " ") + "(automatic: rounds " + std::to_string(shownMine) + "-" + std::to_string(shownTheirs) + how + ")";
    gfx::LogLine(logRs, "automatic result: %s (rounds %d - %d%s)", result == 1 ? "WIN" : "LOSS", shownMine, shownTheirs, how.c_str()); MhResult(&mt, result); hitfx::FireGlobal(result == 1 ? 1 : 0, hitfx::EV_MATCH);
}
static void MhSetPointHook(int side, int delta) {   // a point added to the set also marks my last match (only when 'set -> match result' is ticked)
    if (!Ex.tt.master || !Ex.tt.linkSet || mhInLink || delta <= 0) return; MhEnsure(); MhMatch* m = mhOpen ? &mhCur : MhFind(mhLastId);
    if (!m || m->result != 0 || (!mhOpen && static_cast<long long>(std::time(nullptr)) - m->end > 900)) return;
    mhInLink = true; MhResult(m, side == Ex.tt.meSide ? 1 : 2); mhInLink = false; mhAskId = 0;
}
static void MhRecordKey(uint64_t key, int& wins, int& losses, int& plays, long long& last, uint64_t exceptId) { wins = losses = plays = 0; last = 0; MhEnsure(); for (const auto& m : mhList) if (m.opp == key && m.id != exceptId) { ++plays; if (m.result == 1) ++wins; else if (m.result == 2) ++losses; last = (std::max)(last, m.start); } }
static void MhAddManual(uint64_t key, const std::string& name) {   // a match you played away from the game (or before this mod): added by hand, shown with a note saying so
    MhEnsure(); MhMatch mm; mm.start = mm.end = static_cast<long long>(std::time(nullptr)); mm.id = static_cast<uint64_t>(mm.start) * 1000 + (GetTickCount64() % 1000); mm.opp = key; mm.name = name.substr(0, 64); mm.note = "(added by hand)";
    mhList.push_back(mm); MhSave(); gfx::LogLine(logMh, "a match was added by hand");
}
static void MhMarkNow() {   // the 'add a marker' key: stamps the current (or the last) match's note with the time, so a moment can be found again
    MhEnsure(); MhMatch* m = mhOpen ? &mhCur : MhFind(mhLastId); if (!Ex.mh.on || !m) { Notify("NO MATCH TO MARK", "Turn 'Record my matches' on and play a match first.", 3); return; }
    const long long t = static_cast<long long>(std::time(nullptr)); std::time_t tt = static_cast<std::time_t>(t); std::tm tmv{}; localtime_s(&tmv, &tt); char b[16]; std::strftime(b, sizeof b, "%H:%M:%S", &tmv);
    if (!m->note.empty()) m->note += "  "; m->note += std::string("[mark ") + b + "]"; if (m->note.size() > 190) m->note = m->note.substr(m->note.size() - 190);
    if (!mhOpen) MhSave(); gfx::LogLine(logMh, "marker added at %s", b); Notify("MARKER ADDED", (std::string("Saved in the note at ") + b).c_str(), 2.5);
}
struct MhRd { bool ok = false; long long chara = -1; };
static MhRd mhRead[2]; static std::atomic<bool> mhReadBusy{false}, mhReadReady{false}; static uint64_t mhNextRead = 0;
static void MhReadThread(std::wstring exe) {   // a quiet look at both fighters (no job box, no pop-up): which characters are on screen right now
    static std::atomic<bool> never{false}; const std::wstring cwd = std::filesystem::path(exe).parent_path().wstring(); MhRd r[2];
    for (int s = 0; s < 2; ++s) {
        const mvs::Outcome o = mvs::RunProcess(exe, {L"state-t8", std::to_wstring(s)}, 8000, cwd, never); mvs::Json j; const bool have = mvs::ParseText(o.text, j);
        bool ok = o.started && !o.timedOut && o.code == 0 && have; if (ok && j.k == mvs::Json::K::Obj && j.Get("ok") != nullptr) ok = j.Flag("ok");
        r[s].ok = ok; r[s].chara = ok ? j.Int("character", -1) : -1;
    }
    mhRead[0] = r[0]; mhRead[1] = r[1]; mhReadReady = true; mhReadBusy = false;
}
static void MhTick(uint64_t now) {
    if (!Ex.mh.on) { if (mhOpen) { MhFinish(false); TtSeriesEnd(false); } return; }
    bool present = false; uint64_t since = 0, remote = 0, remoteKey = 0; bool steam = false; std::string peerName; uint64_t peerId = 0; bool peerConn = false;
    static uint64_t nameNext = 0; const bool nameLook = mhOpen && Ex.mh.recName && now >= nameNext; std::string tekName, platName, tekId;   // the opponent's names are looked at twice a second while a match is open
    {
        std::unique_lock lock(VoiceChat::presentationMutex, std::try_to_lock); if (!lock.owns_lock()) return;   // the voice thread holds it: skip this tick instead of freezing the frame (the slow-step log showed freezes of up to 3.8 s here)
        const auto& mp = VoiceChat::matchVoicePair;
        present = mp.present; since = mp.since; remote = mp.remote; remoteKey = mp.remoteKey; steam = mp.steam;
        if (present && nameLook) {
            peerName = VoiceChat::peerView.name; peerId = VoiceChat::peerView.steamId;
            if (!steam) { platName = mp.remotePlat; }   // a console player: the account name (the Steam name does not exist)
            if (mp.remoteTekken.size() == 12) tekId = mp.remoteTekken.substr(0, 4) + "-" + mp.remoteTekken.substr(4, 4) + "-" + mp.remoteTekken.substr(8, 4);
            if (VoiceChat::peerView.steamId == mp.remote) tekName = VoiceChat::peerView.gameName;   // the in-game name, when the game has shown it
        }
        peerConn = present && steam && VoiceChat::peerView.connected && VoiceChat::peerView.steamId == remote;   // the opponent really is on this mod's voice chat right now
    }
    if (mhOpen && (!present || since != mhCurSince)) { MhFinish(true); TtSeriesEnd(false); }
    if (present && !mhOpen && since != 0 && since != mhCurSince) {
        mhOpen = true; mhCurSince = since; mhCurStartTick = now; mhNextRead = now + 4000; RsReset(); rsLastSerial = resbus::serial.load(); mhRead[0] = mhRead[1] = MhRd{}; mhReadReady = false; mhCur = MhMatch{}; mhCur.start = static_cast<long long>(std::time(nullptr)); mhCur.id = static_cast<uint64_t>(mhCur.start) * 1000 + (now % 1000);
        mhCur.opp = steam ? remote : remoteKey; mhCur.voice = false; mhCur.cam = false;   // filled in below while the match runs: only true when the opponent was really connected to this voice chat
        gfx::LogLine(logMh, "match started (opponent key %llu, %s)", static_cast<unsigned long long>(mhCur.opp), steam ? "Steam" : "console"); TtSeriesStart(false);
    }
    if (!mhOpen) return;
    if (peerConn) { mhCur.voice = true; if (VoiceChat::camMaster.load()) mhCur.cam = true; }   // V = voice chat with this opponent was connected, C = my camera was on while it was
    if (nameLook) {
        nameNext = now + 500;
        const auto good = [](const std::string& s) { return !s.empty() && s != "Opponent" && s != "You" && s != "[unknown]" && s != "[anonymous]"; };
        // Steam name: from the voice connection to this player when there is one, else asked from Steam directly (works for players without the mod too)
        std::string histName; if (steam && remote) { VoiceChat::WantHistAvatar(remote); histName = VoiceChat::HistName(remote); }
        const std::string acct = steam ? ((peerId == remote && good(peerName)) ? peerName : (good(histName) ? histName : std::string())) : (good(platName) ? platName : std::string());
        if (!good(tekName)) tekName.clear();
        const std::string cand = OvUtf8Cut(OppNameFor(!steam, acct, tekName, tekId), 64);
        if (!cand.empty() && cand != mhCur.name) { const bool first = mhCur.name.empty(); mhCur.name = cand; if (first) gfx::LogLine(logMh, "opponent name read (%s)", steam ? "Steam" : "console"); }
    }
    if (Ex.mh.recChars && now - mhCurStartTick > 2500) {   // characters: a fresh quiet look every 20 s (never the old reading of an earlier session), the last good one wins
        if (now >= mhNextRead && !mhReadBusy.load() && !MvsBusy() && !mvsPollBusy.load() && MvsExeOk()) { mhReadBusy = true; mhNextRead = now + 20000; std::thread(MhReadThread, MvsExe()).detach(); }
        if (mhReadReady.exchange(false)) {
            const int slotM = resbus::memSlot.load(), slotP = VoiceChat::localPlayerSlot.load(); const int slot = slotM >= 0 ? slotM : slotP; const int me = slot >= 0 ? slot : 0; const MhRd a = mhRead[me], b = mhRead[1 - me];   // raw fighter order: always my FIGHTER index from the game memory
            if (a.ok && a.chara >= 0) mhCur.myChara = static_cast<int>(a.chara); if (b.ok && b.chara >= 0) mhCur.oppChara = static_cast<int>(b.chara);
            gfx::LogLine(logMh, "characters read: my side %s (slot %d): %lld%s, their side: %lld%s | the game says player 1 = %lld, player 2 = %lld%s", slot >= 0 ? "known" : "NOT known, assumed player 1", me, a.ok ? a.chara : -1LL, a.ok ? "" : " (no answer)", b.ok ? b.chara : -1LL, b.ok ? "" : " (no answer)", mhRead[0].ok ? mhRead[0].chara : -1LL, mhRead[1].ok ? mhRead[1].chara : -1LL,
                (MvsOnlineNow() && !MvsChgName(me, true).empty()) ? (" | my online moveset pick: " + MvsChgName(me, true)).c_str() : "");
        }
    }
}
static std::vector<OvLine> MhLabelLines(bool preview) {
    std::vector<OvLine> L; const MhCfg& h = Ex.mh;
    if (preview) {
        L.push_back({HideName("Example Player"), -1, 1.0f}); if (h.labPlays) L.push_back({"Played 3 times  |  last 12 Oct 2026", 0x9FB4C8, 0.8f}); if (h.labRecord) L.push_back({"Your record: 2 wins, 1 loss", 0x7FE39A, 0.8f}); if (h.labNote) L.push_back({"Note: rushes down, likes low pokes", 0xFFD27F, 0.8f}); return L;
    }
    if (!mhOpen) return L;
    int w = 0, l = 0, p = 0; long long last = 0; MhRecordKey(mhCur.opp, w, l, p, last, mhCur.id);
    L.push_back({HideName(MhNameOf(mhCur)), -1, 1.0f});
    if (h.labPlays) L.push_back({p ? "Played " + std::to_string(p) + (p == 1 ? " time" : " times") + "  |  last " + OvStamp(last, false) : std::string("First time you meet"), 0x9FB4C8, 0.8f});
    if (h.labRecord && (w || l)) L.push_back({"Your record: " + std::to_string(w) + (w == 1 ? " win, " : " wins, ") + std::to_string(l) + (l == 1 ? " loss" : " losses"), 0x7FE39A, 0.8f});
    if (h.labNote) { const std::string note = PlayerNoteGet(mhCur.opp); if (!note.empty()) L.push_back({"Note: " + note, 0xFFD27F, 0.8f}); }
    return L;
}
static std::vector<OvLine> TtAskLines();   // the tournament part of the prompt, defined in TourneyUI.h
static std::vector<OvLine> MhAskLines(bool preview) {
    std::vector<OvLine> L; const MhCfg& h = Ex.mh; L.push_back({"MATCH OVER", 0xFFD27F, 0.8f});
    std::string who = "Example Player"; if (!preview) { MhEnsure(); if (MhMatch* p = MhFind(mhAskId)) who = MhNameOf(*p); }
    L.push_back({HideName(who), -1, 1.4f});
    const auto key = [](int k) { return k ? HotkeyName(k) : std::string("(no key yet)"); };
    L.push_back({"Did you win?   WIN: " + key(h.keyWin) + "     LOSS: " + key(h.keyLoss), 0x9FB4C8, 0.85f});
    for (auto& l : TtAskLines()) L.push_back(l);
    return L;
}
static bool mhPreview = false; static uint64_t mhPreviewUntil = 0;
static void MhFrame() {
    const uint64_t now = GetTickCount64(); VoiceChat::onlineMatchOpen = mhOpen;
    if (Ex.mh.log) gfx::LogSet(logMh, true, MhLogDir()); else gfx::LogSet(logMh, false, L"");
    resbus::wanted = Ex.mh.rsLog || Ex.mh.autoRes == 1 || Ex.mh.on || MvsIntroOn() || MvsChgAny() || LabNeedsBus();
    gfx::LogSet(logRs, Ex.mh.rsLog, Ex.mh.rsLog ? MhLogDir() : std::wstring());
    RsSampleLog(now); if (mhOpen && Ex.mh.autoRes == 1) RsFeed(now);
    { static bool lw = false; const bool w = mhOpen && Ex.mh.autoRes == 1; if (w != lw) { lw = w; if (const t8e::Mods* m = t8e::GetMods(); m && m->graphics) m->graphics->Hud().SetLightWatch(w); } }   // the round lights are only read (and logged) while an online match is recorded: they will tell us when a new game of a set starts
    {   // a rematch against the same opponent. The voice pair also drops out between ROUNDS, so that is no sign. The research log showed the real one: the game's frame counter restarts at 0-3 when the fighters are loaded again (match or rematch), but only at 32-45 for the next round.
        static int lastFr = -1;
        if (!mhOpen) lastFr = -1;
        else if (resbus::valid.load()) {
            const int fr = resbus::frame.load();
            if (lastFr > 60 && fr >= 0 && fr <= 25 && now - mhCurStartTick > 20000) {
                gfx::LogLine(logMh, "rematch with the same opponent: the fighters were loaded again (frame counter %d -> %d), so a new match starts", lastFr, fr);
                if (Ex.mh.autoRes == 1) RsOnlineLearn("fighters loaded again");
                const MhMatch prev = mhCur; MhFinish(Ex.mh.on);
                if (prev.opp) { HistRow hr; if (HistRead(prev.opp, hr)) { ++hr.count; hr.last = static_cast<long long>(std::time(nullptr)); HistWrite(hr); friendDirty = true; } }   // the list of players counts the rematch as one more game
                mhOpen = true; mhCur = MhMatch{}; mhCur.start = static_cast<long long>(std::time(nullptr)); mhCur.id = static_cast<uint64_t>(mhCur.start) * 1000 + (now % 1000); mhCur.opp = prev.opp; mhCur.name = prev.name; mhCur.voice = prev.voice; mhCur.cam = prev.cam;
                mhCurStartTick = now; mhNextRead = now + 4000; RsReset(); rsLastSerial = resbus::serial.load();
            }
            lastFr = fr;
        }
    }
    {   // a SET against the same opponent: when somebody has already won the match (reached the rounds needed) and yet another round is counted, that round belongs to the NEXT game.
        // The log of build 277 (17:16 - 17:20) showed 0-3, then 1-3, 1-4 in ONE record: the next game of a friendly set starts without the fighters being loaded again, so the rematch check above never fired
        // and the result came out as LOSS for a match I won. The old game is saved first (with its own, clear result), the round that was just counted starts the new one.
        static int prRounds = 0, prMax = 0;
        if (!mhOpen || mhOffAct || Ex.mh.autoRes != 1) { prRounds = 0; prMax = 0; }
        else {
            if (rsAu.rounds < prRounds) { prRounds = rsAu.rounds; prMax = 0; }
            const int need = RsSplitNeed();
            if (rsAu.rounds == prRounds + 1 && need >= 1 && prMax >= need && rsAu.draws == 0 && rsAu.hist.size() >= 2 && rsAu.hist.back().w >= 0 && now - mhCurStartTick > 20000) {
                const RsAutoT whole = rsAu; RsAutoT oldG = whole; const RsRound last = oldG.hist.back(); oldG.hist.pop_back();
                --oldG.wins[last.w]; --oldG.rounds; oldG.lastWinner = oldG.hist.empty() ? -1 : oldG.hist.back().w; oldG.maxD[0] = oldG.maxD[1] = 0;   // maxD 0: the match end must not count one more round
                gfx::LogLine(logMh, "set: a round was counted after somebody already had %d round(s) (%d - %d): the game before is saved on its own, the new game starts with that round", need, oldG.wins[0], oldG.wins[1]);
                rsAu = oldG; const MhMatch prev = mhCur; MhFinish(Ex.mh.on);
                if (prev.opp) { HistRow hr; if (HistRead(prev.opp, hr)) { ++hr.count; hr.last = static_cast<long long>(std::time(nullptr)); HistWrite(hr); friendDirty = true; } }
                mhOpen = true; mhCur = MhMatch{}; mhCur.start = static_cast<long long>(std::time(nullptr)); mhCur.id = static_cast<uint64_t>(mhCur.start) * 1000 + (now % 1000); mhCur.opp = prev.opp; mhCur.name = prev.name; mhCur.voice = prev.voice; mhCur.cam = prev.cam;
                mhCurStartTick = now; mhNextRead = now + 4000; RsReset(); rsLastSerial = resbus::serial.load();
                rsAu.hist.push_back(last); rsAu.wins[last.w] = 1; rsAu.rounds = 1; rsAu.lastWinner = last.w; rsAu.seen = whole.seen; rsAu.lastFrame = whole.lastFrame; rsAu.lastBoundary = whole.lastBoundary; rsAu.played = whole.played;
            }
            prRounds = rsAu.rounds; prMax = (std::max)(rsAu.wins[0], rsAu.wins[1]);
        }
    }
    {   // OFFLINE fights (against the computer): no voice pair exists, so the fight is followed from the game reading alone. The rounds are counted the same way as online; a result is kept only when it is clear.
        static uint64_t offInvalid = 0, offStartTick = 0; static int offLastFr = -1, offCh[2] = {-1, -1}; static long long offStartT = 0; static bool offNewSeries = true;   // offNewSeries: the next fight is the first after the menus (not a rematch)
        auto finishOff = [&](const char* why) {
            mhOffAct = false; const int rounds = rsAu.rounds;
            if (rounds < 2) { gfx::LogLine(logRs, "offline fight ended (%s): only %d round(s) counted, not kept", why, rounds); return; }
            const int me = std::clamp(Ex.mh.offMe, 0, 1); const int mine = rsAu.wins[me], theirs = rsAu.wins[1 - me];   // who "I" am offline cannot be read, so it is a setting (default player 1)
            MhEnsure(); MhMatch mm; mm.start = offStartT; mm.end = static_cast<long long>(std::time(nullptr)); mm.id = static_cast<uint64_t>(mm.start) * 1000 + (now % 1000); mm.opp = 0; mm.name = "Offline fight"; mm.voice = false; mm.cam = false; mm.off = true;
            mm.myChara = offCh[me]; mm.oppChara = offCh[1 - me];
            const int best = (std::max)(mine, theirs);
            if (Ex.mh.roundsNeed == 0 && std::strcmp(why, "fighters loaded again") == 0 && best >= 2 && best <= 5 && mine != theirs && best != Ex.mh.roundsLearned) { Ex.mh.roundsLearned = best; SaveAllSettings(); gfx::LogLine(logRs, "rounds needed to win a fight learned from a finished fight: %d", best); }   // a rematch is only offered after a finished match
            const int need = Ex.mh.roundsNeed > 0 ? Ex.mh.roundsNeed : (Ex.mh.roundsLearned >= 2 && Ex.mh.roundsLearned <= 5) ? Ex.mh.roundsLearned : 2;
            const bool complete = best >= need && best <= 5;   // (more than 5 rounds for one fighter is a miscount, e.g. practice-mode damage resets: no result) failsafe: a fight left early (pause menu, character select) is not a result, even when one side was ahead
            const bool clear = mine != theirs && complete;
            if (!complete) gfx::LogLine(logRs, "offline fight left early: best %d round(s), %d needed -> no result, no point", best, need);
            mm.note = std::string(complete ? "(automatic, offline: rounds " : "(left early, not counted: rounds ") + std::to_string(mine) + "-" + std::to_string(theirs) + ")"; mm.result = clear ? (mine > theirs ? 1 : 2) : 0;
            mhList.push_back(mm); mhLastId = mm.id; MhTrim(); MhSave();
            gfx::LogLine(logMh, "offline fight saved (%s): rounds %d - %d | result %s | characters %d vs %d", why, mine, theirs, mm.result == 1 ? "win" : mm.result == 2 ? "loss" : "not marked", mm.myChara, mm.oppChara);
            gfx::LogLine(logRs, "offline fight ended (%s): rounds %d - %d -> %s", why, mine, theirs, mm.result == 1 ? "WIN" : mm.result == 2 ? "LOSS" : "left unmarked");
            if (clear && Ex.mh.offLink && Ex.tt.linkResult) { const int winSlot = rsAu.wins[0] > rsAu.wins[1] ? 0 : 1; mhInLink = true; TtOfflinePoint(winSlot); mhInLink = false; }   // the set: scoreboard player 1 = game player 1
        };
        const bool want = Ex.mh.on && Ex.mh.autoRes == 1 && Ex.mh.offAuto && !mhOpen;
        if (!want) { if (mhOffAct) { mhOffAct = false; if (!mhOpen) TtSeriesEnd(true); offNewSeries = true; } offLastFr = -1; offInvalid = 0; }
        else if (!resbus::valid.load()) { if (mhOffAct) { if (!offInvalid) offInvalid = now; else if (now - offInvalid > 2500) { finishOff("left the fight"); TtSeriesEnd(true); offNewSeries = true; offInvalid = 0; } } offLastFr = -1; }
        else {
            offInvalid = 0; const int fr = resbus::frame.load();
            if (mhOffAct && offLastFr > 60 && fr >= 0 && fr <= 25) finishOff("fighters loaded again");   // a rematch without a loading screen
            if (!mhOffAct && fr >= 0 && fr <= 25) { mhOffAct = true; if (offNewSeries) { TtSeriesStart(true); offNewSeries = false; } RsReset(); rsLastSerial = 0; offStartTick = now; offStartT = static_cast<long long>(std::time(nullptr)); offCh[0] = offCh[1] = -1; gfx::LogLine(logRs, "offline fight: counting started (frame %d)", fr); }
            if (mhOffAct) { RsFeed(now); offCh[0] = resbus::ch[0].load(); offCh[1] = resbus::ch[1].load(); }
            offLastFr = fr;
        }
    }
    static uint64_t nextTick = 0; if (now >= nextTick) { nextTick = now + 250; MhTick(now); }
    if (Ex.mh.ask.on || now < mhAskPreviewUntil) {
        if (now < mhAskPreviewUntil) OvDraw(Ex.mh.ask, MhAskLines(true), true);
        else if (mhAskId && now < mhAskUntil) OvDraw(Ex.mh.ask, MhAskLines(false), false);
        else if (mhAskId && now >= mhAskUntil) mhAskId = 0;
    }
    if (!Ex.mh.lab.on && now >= mhPreviewUntil) return;
    const bool showPreview = now < mhPreviewUntil;
    if (showPreview) { OvDraw(Ex.mh.lab, MhLabelLines(true), true); return; }
    if (!mhOpen) return;
    const bool visible = Ex.mh.labShow == 1 || now - mhCurStartTick < static_cast<uint64_t>(Ex.mh.labSecs) * 1000 || now < mhLabPeekUntil;
    if (visible) OvDraw(Ex.mh.lab, MhLabelLines(false), false);
}

// ---------------------------------------------------------------- hotkeys of both new chapters (ids 54..64), plugged into the key system in ExtrasUI.h
static void HudKeyPoll(const std::function<bool(int)>& edge);   // defined in HudUI.h
static void TtKeyPoll(const std::function<bool(int)>& edge);   // defined in TourneyUI.h
static int* TtKeyPtr(int id);
static const char* TtKeyName(int id);
static int* NewKeyPtr(int id) { if (id == 84) return &Ex.eov.key; if (id == 85) return &Ex.enet.key; if (id == 54) return &Ex.mh.keyMark; if (id == 55) return &Ex.mh.keyLab; if (id == 66) return &Ex.mh.keyWin; if (id == 67) return &Ex.mh.keyLoss; if (id == 68) return &Ex.mh.keySwapTiles; if (id == 69) return &Ex.mh.keySideDetect; if (id == 72) return &Ex.mh.keyRec; if (id == 73) return &Ex.mh.keyAuto; if (id == 78) return &Ex.labKeyRec; if (id == 79) return &Ex.labKeyMark; if (id == 80) return &Ex.labKeyN1; if (id == 81) return &Ex.labKeyN2; if (id == 82) return &Ex.labKeyN3; if (id == 83) return &Ex.labKeyN4; if (id == 87) return &Ex.labKeyApply; if (id == 88) return &Ex.labKeyUndo; if (id == 89) return &Ex.labKeyLines; if (id == 90) return &Ex.keyBlockKM; if (id == 91) return &Ex.keyBlockPads; if (id == 92) return &Ex.keyStreamer; if (id == 93) return &Ex.keyFull; if (id == 94) return &Ex.keySizeUp; if (id == 95) return &Ex.keySizeDn; return TtKeyPtr(id); }
static const char* NewKeyName(int id) { if (id == 84) return "show / hide the info overlay (graphics)";  if (id == 85) return "sync engine settings with the opponent for this match (graphics)"; if (id == 80) return "research lab: narrow the search - changed"; if (id == 81) return "research lab: narrow the search - unchanged"; if (id == 82) return "research lab: narrow the search - went up"; if (id == 83) return "research lab: narrow the search - went down"; if (id == 78) return "research lab: start / stop recording"; if (id == 79) return "research lab: add a marker to the recording"; if (id == 87) return "research lab: write the ticked watch-list rows"; if (id == 88) return "research lab: restore the ticked watch-list rows"; if (id == 89) return "research lab: show / hide the action lines on the game screen"; if (id == 92) return "streamer mode: on / off"; if (id == 93) return "overlay full screen: on / off"; if (id == 94) return "menu size: one step bigger"; if (id == 95) return "menu size: one step smaller"; if (id == 90) return "block game keyboard + mouse while the overlay is open: on / off"; if (id == 91) return "block game controllers while the overlay is open: on / off"; if (id == 72) return "turn match recording on / off"; if (id == 73) return "switch automatic results on / off"; if (id == 68) return "swap my tile side"; if (id == 69) return "switch how my side is found (game memory / match info)"; if (id == 54) return "add a marker to the last match note"; if (id == 55) return "show the opponent label for a few seconds"; if (id == 66) return "mark the last match as a WIN"; if (id == 67) return "mark the last match as a LOSS"; return TtKeyName(id); }
static void MenuSizeStep(int d) {   // the menu size hotkeys: one preset up / down (Extra small .. Huge)
    const int cur = SnapMenuSize(globals::menuScalePercent); int i = 2; for (int k = 0; k < kMenuSizeCount; ++k) if (kMenuSizes[k].percent == cur) i = k;
    const int n = std::clamp(i + d, 0, kMenuSizeCount - 1);
    if (n != i) { globals::menuScalePercent = kMenuSizes[n].percent; SaveAllSettings(); }
    const std::string msg = ShortLabel(kMenuSizes[n].label); Notify("MENU SIZE", msg.c_str(), 1.5);
}
static void NewKeysPoll(const std::function<bool(int)>& edge) {
    if (edge(Ex.eov.key)) EngOvToggle();
    if (edge(Ex.enet.key)) EngNetOnceToggle();
    if (edge(Ex.stg.key)) StageKeyPress();
    if (edge(Ex.stg.keyNative)) StageKeyNative();
    if (edge(Ex.stg.keyRandom)) StageKeyRandom();
    if (edge(Ex.stg.keyOn)) StageToggleMaster();
    StagePadPoll();
    if (edge(Ex.keyBlockKM)) { Ex.blockKM = !Ex.blockKM; SaveAllSettings(); Notify(Ex.blockKM ? "BLOCK KEYBOARD + MOUSE: ON" : "BLOCK KEYBOARD + MOUSE: OFF", "Same switch as the tickbox at the top of the overlay.", 2); }
    if (edge(Ex.keyFull) && isOpen) menuFullToggle = true;
    if (edge(Ex.keySizeUp)) MenuSizeStep(+1);
    if (edge(Ex.keySizeDn)) MenuSizeStep(-1);
    if (edge(Ex.keyStreamer)) { Ex.streamer = !Ex.streamer; ExtrasApplyRuntime(); SaveAllSettings(); Notify(Ex.streamer ? "STREAMER MODE: ON" : "STREAMER MODE: OFF", "Same switch as the Streamer tickbox at the top of the overlay.", 2); }
    if (edge(Ex.keyBlockPads)) { Ex.blockPads = !Ex.blockPads; SaveAllSettings(); Notify(Ex.blockPads ? "BLOCK CONTROLLERS: ON" : "BLOCK CONTROLLERS: OFF", "Same switch as the tickbox at the top of the overlay.", 2); }
    if (edge(Ex.labKeyRec)) LabToggleRecord();
    if (edge(Ex.labKeyMark)) LabMarkKey();
    if (edge(Ex.labKeyApply)) LabApplySet(false);
    if (edge(Ex.labKeyUndo)) LabApplySet(true);
    if (edge(Ex.labKeyLines)) { Ex.labBox.on = !Ex.labBox.on; SaveAllSettings(); Notify(Ex.labBox.on ? "ACTION LINES ON" : "ACTION LINES OFF", "", 1.5); }
    LabRowKeyPoll(edge);
    if (edge(Ex.labKeyN1)) LabNarrowHot(1); if (edge(Ex.labKeyN2)) LabNarrowHot(2); if (edge(Ex.labKeyN3)) LabNarrowHot(3); if (edge(Ex.labKeyN4)) LabNarrowHot(4);
    if (edge(Ex.mh.keyMark)) MhMarkNow();
    if (edge(Ex.mh.keyWin)) MhResultByKey(1);
    if (edge(Ex.mh.keyLoss)) MhResultByKey(2);
    if (edge(Ex.mh.keyLab)) { mhLabPeekUntil = GetTickCount64() + 8000; if (!mhOpen && !Ex.mh.lab.on) Notify("OPPONENT LABEL", "Turn the label on in MATCHES & HISTORY > In-game label.", 3); }
    if (edge(Ex.mh.keySwapTiles)) { globals::swapTileSides = !globals::swapTileSides; SaveAllSettings(); Notify("TILE SIDE", globals::swapTileSides ? "Swapped: your tile is on the other side now." : "Normal: your tile is on your own side.", 3); }
    if (edge(Ex.mh.keySideDetect)) { globals::sideDetect = globals::sideDetect == 2 ? 0 : 2; SaveAllSettings(); Notify("FIND MY SIDE", globals::sideDetect != 2 ? "Automatic: the game memory, and the match info only while it is unknown." : "Using the game memory (default).", 3); }
    if (edge(Ex.mh.keyRec)) { Ex.mh.on = !Ex.mh.on; SaveAllSettings(); Notify(Ex.mh.on ? "MATCH RECORDING ON" : "MATCH RECORDING OFF", "", 2); }
    if (edge(Ex.mh.keyAuto)) { Ex.mh.autoRes = Ex.mh.autoRes ? 0 : 1; SaveAllSettings(); Notify(Ex.mh.autoRes ? "AUTOMATIC RESULTS ON" : "AUTOMATIC RESULTS OFF (manual)", "", 2); }
    { const char* nm[5] = {"HIT EFFECT PICTURES FOR ME", "HIT EFFECT PICTURES FOR MY OPPONENT", "HIT EFFECT SOUNDS", "HIT EFFECT SOUNDS FOR ME", "HIT EFFECT SOUNDS FOR MY OPPONENT"};
      for (int i = 0; i < 5; ++i) if (edge(hitfx::cfg.key[i])) { bool* sw = i == 0 ? &hitfx::cfg.sideOn[0] : i == 1 ? &hitfx::cfg.sideOn[1] : i == 2 ? &hitfx::cfg.sndOn : i == 3 ? &hitfx::cfg.sndSide[0] : &hitfx::cfg.sndSide[1]; *sw = !*sw; SaveAllSettings(); Notify((std::string(nm[i]) + (*sw ? ": ON" : ": OFF")).c_str(), "Same switch as in the HIT EFFECTS chapter.", 2); } }
    if (edge(vfx::cfg.key[0])) { vfx::cfg.on = !vfx::cfg.on; vfx::Touch(); SaveAllSettings(); Notify(vfx::cfg.on ? "SINGLE EFFECTS: ON" : "SINGLE EFFECTS: OFF", "Same switch as in the HIT EFFECTS chapter, VISUAL EFFECTS tab.", 2); }
    if (edge(vfx::cfg.key[2])) { if (t8e::Mods* em = t8e::GetMods()) { const bool v = !em->performance->m_disableEffects.load(); em->performance->m_disableEffects = v; SaveAllSettings(); Notify(v ? "ALL EFFECTS HIDDEN" : "EFFECTS SHOWN", "Same switch as 'Hide ALL particles and effects' in VISUAL EFFECTS (WHOLE GAME).", 2); } }
    if (edge(vfx::cfg.key[1])) { if (vfx::cfg.on) { vfx::markReq = true; Notify("MARKED", "The effects of the last 2 seconds are in the VISUAL EFFECTS list (and the log).", 2); } else Notify("VISUAL EFFECTS IS OFF", "Switch it on first (HIT EFFECTS chapter, VISUAL EFFECTS tab).", 2); }
    if (edge(Ex.fdn.keyEmoji)) { hitfx::cfg.on = !hitfx::cfg.on; SaveAllSettings(); Notify(hitfx::cfg.on ? "HIT EFFECTS: ON" : "HIT EFFECTS: OFF", "Same switch as 'Hit effects ON (master switch)' in the HIT EFFECTS chapter.", 2); }   // works in every package, also with frame data off
    if (!globals::voiceOnly) {
        auto& fh = menu::frameAdvantageHints;
        if (edge(Ex.fdn.keyMaster)) { fh.master = !fh.master; SaveAllSettings(); Notify(fh.master ? "FRAME DATA: ON" : "FRAME DATA: OFF", "Same switch as 'Frame data ON (master switch)' in TRAINING.", 2); }
        if (edge(Ex.fdn.keyCentre)) { fh.centre = !fh.centre; SaveAllSettings(); Notify(fh.centre ? "MIDDLE NUMBERS: ON" : "MIDDLE NUMBERS: OFF", "Same switch as 'Show the big numbers in the middle' in TRAINING.", 2); }
        if (edge(Ex.fdn.keyAllow)) { fh.allowOpp = !fh.allowOpp; SaveAllSettings(); Notify(fh.allowOpp ? "OPPONENT MAY USE TRAINING HELP: ON" : "OPPONENT MAY USE TRAINING HELP: OFF", fh.allowOpp ? "Your opponent may use frame data even while yours is off. It counts at the next loading screen or rematch, not in this match." : "Your opponent is no longer told they may use it. It counts at the next loading screen or rematch.", 3); }
        if (edge(Ex.fdn.keyDetail)) { fh.cDetail = !fh.cDetail; SaveAllSettings(); Notify(fh.cDetail ? "MIDDLE DETAIL LIST: ON" : "MIDDLE DETAIL LIST: OFF", "Same switch as 'More details in the middle' in TRAINING.", 2); }
    }
    TtKeyPoll(edge);
    HudKeyPoll(edge);
}

// ---------------------------------------------------------------- the page
static void DrawPeopleSections(const char* id);   // the shared PEOPLE list and the player search, defined in TourneyUI.h
static void MhResetSettings() { MhCfg d; d.dir = Ex.mh.dir; d.logDir = Ex.mh.logDir; d.log = Ex.mh.log; d.lab = Ex.mh.lab; d.keyMark = Ex.mh.keyMark; d.keyLab = Ex.mh.keyLab; d.keyWin = Ex.mh.keyWin; d.keyLoss = Ex.mh.keyLoss; d.ask.x = Ex.mh.ask.x; d.ask.y = Ex.mh.ask.y; d.pins = Ex.mh.pins; Ex.mh = d; SaveAllSettings(); }
static void MhResetLabel() { const MhCfg d; Ex.mh.lab = d.lab; Ex.mh.labShow = d.labShow; Ex.mh.labSecs = d.labSecs; Ex.mh.labPlays = d.labPlays; Ex.mh.labNote = d.labNote; Ex.mh.labRecord = d.labRecord; SaveAllSettings(); }
static std::string MhCsvQuote(const std::string& s) { std::string o = "\""; for (char c : s) { if (c == '"') o += "\"\""; else o += c; } return o + "\""; }
static std::string MhExportCsv() {
    MhEnsure(); std::string out = "start,end,seconds,opponent,opponent_key,my_character,opponent_character,result,starred,voice,camera,note\r\n";
    for (const auto& m : mhList) out += OvStamp(m.start, true) + "," + OvStamp(m.end, true) + "," + std::to_string((std::max)(0LL, m.end - m.start)) + "," + MhCsvQuote(m.name) + "," + std::to_string(m.opp) + "," + std::to_string(m.myChara) + "," + std::to_string(m.oppChara) + "," + (m.result == 1 ? "win" : m.result == 2 ? "loss" : "") + "," + (m.star ? "yes" : "") + "," + (m.voice ? "yes" : "") + "," + (m.cam ? "yes" : "") + "," + MhCsvQuote(m.note) + "\r\n";
    const std::filesystem::path p = MhDir() / ("t8_matches_export-" + OvStampNow() + ".csv");
    return OvWriteFileAtomic(p, out) ? "Exported " + std::to_string(mhList.size()) + " match(es) to " + Utf8(p.wstring()) : "Could not write the export file (is the folder writable?).";
}
static void MhFolderPicked() {
    const int st = pickState.load(); if ((st != 2 && st != 3) || (pickKind != 24 && pickKind != 25)) return;
    std::wstring chosen; { std::lock_guard lock(pickMutex); chosen = pickResult; } const int kind = pickKind; pickState = 0; if (st != 2 || chosen.empty()) return;
    if (kind == 24) { Ex.mh.dir = Utf8(chosen); mhLoaded = false; mhStatus = "Matches are now kept in: " + Utf8(chosen); } else { Ex.mh.logDir = Utf8(chosen); mhStatus = "The log file will now be written in: " + Utf8(chosen); }
    SaveAllSettings();
}

// ---------------------------------------------------------------- editing a match (every field can be changed later; "Add a match by hand" uses the same window)
static void DrawResultModeCombo(const char* id) {   // the same setting in the Matches and the Tournament chapter
    const char* modes[] = {"Manual: I mark results myself", "Automatic (default, experimental): fill in what it is sure of"};
    ImGui::PushID(id); ImGui::SetNextItemWidth(-1); if (ImGui::Combo("##resmode", &Ex.mh.autoRes, modes, 2)) SaveAllSettings(); ImGui::PopID();
    Tip("HOW ARE RESULTS RECORDED?  The same setting in MATCHES & HISTORY and TOURNAMENT TOOLS.\n"
        "MANUAL: you decide, with the Win / Loss keys, the 'Did you win?' box or a right-click. Nothing is guessed.\n"
        "AUTOMATIC (experimental): the mod watches the damage each fighter takes. When the damage counters fall back it counts a new round, and the fighter who took less damage won the round. When an online match ends and one side clearly won at least 2 rounds, the match is marked Win or Loss (and the set score follows if you ticked the link in the Set tab). If anything is unclear the match stays 'Not marked' for you to fix.\n"
        "Limits: it counts online matches and (if ticked) fights against the computer; it cannot see two other people playing. A draw, a double KO or a skipped round can fool it, and it is NOT proven yet. Turn on 'Results research log' in the Log file tab to see exactly what it saw. You can always change any result by hand afterwards.");
    if (Ex.mh.autoRes == 1) {
        if (ImGui::Checkbox("Also record offline fights", &Ex.mh.offAuto)) SaveAllSettings();
        Tip("Default ON. Offline fights (against the computer, or a friend on the same game) are followed from the game itself: rounds are counted, and a fight with a clear winner is added to the match history (Offline tab) with Win or Loss. A fight that ended early or is unclear is not kept. Needs 'Record my matches'.");
        ImGui::BeginDisabled(!Ex.mh.offAuto);
        ImGui::SetNextItemWidth(ImGui::GetFontSize() * 9); const char* me[] = {"Player 1", "Player 2"}; if (ImGui::Combo("In offline fights I am", &Ex.mh.offMe, me, 2)) SaveAllSettings();
        Tip("The mod cannot see which side you are on offline, so say it here. It decides what counts as your Win or Loss in the offline list.");
        { const char* rn[] = {"Automatic (learns from finished fights)", "1 round", "2 rounds", "3 rounds", "4 rounds", "5 rounds"}; int ri = std::clamp(Ex.mh.roundsNeed, 0, 5); ImGui::SetNextItemWidth(ImGui::GetFontSize() * 18); if (ImGui::Combo("Rounds needed to win a fight", &ri, rn, 6)) { Ex.mh.roundsNeed = ri; SaveAllSettings(); }
          if (Ex.mh.roundsLearned > 0) { ImGui::SameLine(); if (ImGui::SmallButton("Forget the learned number##rlf")) { Ex.mh.roundsLearned = 0; SaveAllSettings(); } Tip("Clears the number the mod learned from finished fights (it learns it again). Use it if results stay empty after a wrong count."); }
          Tip((std::string("Failsafe: a fight you leave early (pause menu, back to character select) is NOT counted as a win, even when you were ahead. Automatic learns the number from fights that end with a rematch (now: ") + (Ex.mh.roundsLearned > 0 ? std::to_string(Ex.mh.roundsLearned) : std::string("not learned yet, 2 is used")) + "). Set it by hand if your fights use another number of rounds.").c_str()); }
        if (ImGui::Checkbox("Offline fights also score the tournament set", &Ex.mh.offLink)) SaveAllSettings();
        Tip("Default ON, so you can try the scoreboard with the computer or with a second person on the same game. The winner of an offline fight gets the point: game player 1 = scoreboard player 1, game player 2 = scoreboard player 2 (use 'Swap players' on the Set tab if they are the other way round). Needs the tickbox 'When I mark a match Win / Loss, add the point to the set'. Untick it to keep offline fights out of your sets.");
        ImGui::EndDisabled();
        { const char* rm[] = {"Off: count rounds from damage (default, as before)", "Offline fights only", "Online matches only", "Offline and online"}; ImGui::SetNextItemWidth(ImGui::GetFontSize() * 24); if (ImGui::Combo("Use the game's own round score", &Ex.rcMode, rm, 4)) { Ex.rcMode = std::clamp(Ex.rcMode, 0, 3); SaveAllSettings(); }
          Tip("Default OFF = the old way: rounds are counted from the damage each fighter takes. A close round can fool that.\nTurn it on and the mod reads the game's own 'rounds won' score instead, so the round count in the match log is exact.\nHow it learns: in an OFFLINE fight against the computer, win about 3 rounds and the mod finds the score by itself. It only reads the game, never writes, and never searches during an online match.\nThe choices say where the exact score is used. If the score is not found yet, or ever looks wrong, the old damage way is used.\nNeeds 'Record my matches' ticked and results set to Automatic."); }
        { const std::string st = RcStatusText(); if (!st.empty()) ImGui::TextDisabled("%s", st.c_str()); }
    }
    if (Ex.mh.autoRes == 1 && !Ex.mh.on) { ImGui::TextColored(ImVec4(1, 0.8f, 0.3f, 1), "Automatic needs 'Record my matches' (it only sees matches that are recorded)."); ImGui::SameLine(); if (ImGui::SmallButton("Turn it on##autorec")) { Ex.mh.on = true; SaveAllSettings(); } }
    if (std::string(id) == "mhset") {   // the same two links as in the Tournament chapter, so a result found here also scores the set
        if (ImGui::Checkbox("A result also adds the point to the tournament set", &Ex.tt.linkResult)) SaveAllSettings();
        Tip("Default ON. The same tickbox as in TOURNAMENT TOOLS > Set. A match marked Win or Loss (by you or by Automatic) gives a point to your side or the other side of the scoreboard (1 - 0, 2 - 2 ...). Nothing happens while no set is running or the set is already finished.");
        if (ImGui::Checkbox("A point added in the set also marks my last match", &Ex.tt.linkSet)) SaveAllSettings();
        Tip("Default ON. The same tickbox as in TOURNAMENT TOOLS > Set. Adding a point on the scoreboard marks your last unmarked match (ended in the last 15 minutes).");
    }
    if (Ex.mh.autoRes == 1) OvNote("Automatic is switched on by default, but it is still EXPERIMENTAL. If a result or round count is ever wrong, or you would rather decide yourself, switch 'How are results recorded?' to Manual. It only works while 'Record my matches' is on (MATCHES & HISTORY) or a tournament set is running. It marks a match only when it is clear; everything else stays unmarked. To help check it, tick 'Results research log' on the Log file tab.");}
static bool MhCharCombo(const char* label, int& id) {
    bool ch = false; ImGui::SetNextItemWidth(ImGui::GetFontSize() * 14);
    if (mvs::roster.empty()) { ch = ImGui::InputInt(label, &id, 0, 0); if (id < -1) id = -1; Tip("The character number the game uses (-1 = not recorded). The list of names appears once the moveset engine is set up."); return ch; }
    if (ImGui::BeginCombo(label, id < 0 ? "(not recorded)" : MvsCharText(id).c_str())) {
        if (ImGui::Selectable("(not recorded)", id < 0)) { id = -1; ch = true; }
        std::vector<int> seen; for (const auto& f : mvs::roster) { const int rid = f.runtime >= 0 ? f.runtime : f.id; if (std::find(seen.begin(), seen.end(), rid) != seen.end()) continue; seen.push_back(rid); if (ImGui::Selectable((f.name + " (" + std::to_string(rid) + ")").c_str(), id == rid)) { id = rid; ch = true; } }
        ImGui::EndCombo();
    }
    return ch;
}
static MhMatch mhEdit; static bool mhEditNew = false, mhOpenEditor = false; static int mhEditLenMin = 0, mhEditLenSec = 0; static char mhEditName[70], mhEditNote[200], mhEditKey[24];
static void MhOpenEditor(const MhMatch* src) {
    mhEditNew = src == nullptr; mhEdit = src ? *src : MhMatch{}; if (!src) { mhEdit.start = mhEdit.end = static_cast<long long>(std::time(nullptr)); mhEdit.id = static_cast<uint64_t>(mhEdit.start) * 1000 + (GetTickCount64() % 1000); mhEdit.note = "(added by hand)"; }
    const long long len = (std::max)(0LL, mhEdit.end - mhEdit.start); mhEditLenMin = static_cast<int>(len / 60); mhEditLenSec = static_cast<int>(len % 60);
    snprintf(mhEditName, sizeof mhEditName, "%s", mhEdit.name.c_str()); snprintf(mhEditNote, sizeof mhEditNote, "%s", mhEdit.note.c_str()); snprintf(mhEditKey, sizeof mhEditKey, "%llu", static_cast<unsigned long long>(mhEdit.opp)); mhOpenEditor = true;
}
static void DrawMhEditor() {
    if (mhOpenEditor) { ImGui::OpenPopup("Edit match##mhedit"); mhOpenEditor = false; }
    if (!ImGui::BeginPopupModal("Edit match##mhedit", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) return;
    ImGui::TextDisabled(mhEditNew ? "A new match, added by hand. Every field can be changed later too." : "Change anything about this match and press Save.");
    ImGui::SetNextItemWidth(ImGui::GetFontSize() * 16); ImGui::InputText("Opponent name", mhEditName, sizeof mhEditName);
    ImGui::SetNextItemWidth(ImGui::GetFontSize() * 16); ImGui::InputText("Opponent Steam ID (optional)", mhEditKey, sizeof mhEditKey, ImGuiInputTextFlags_CharsDecimal);
    Tip("Fill this in to tie the match to a player of the PEOPLE list (so notes, friend and blocks, and the Players tab, line up). Leave it 0 or empty for somebody without an ID.");
    ImGui::TextUnformatted("Started (year - month - day  hour : minute)"); OvDateEdit("start", mhEdit.start);
    ImGui::SetNextItemWidth(ImGui::GetFontSize() * 5); ImGui::InputInt("Length: minutes", &mhEditLenMin, 0, 0); ImGui::SameLine(); ImGui::SetNextItemWidth(ImGui::GetFontSize() * 5); ImGui::InputInt("seconds", &mhEditLenSec, 0, 0);
    MhCharCombo("My character", mhEdit.myChara); MhCharCombo("Their character", mhEdit.oppChara);
    const char* res[] = {"Not marked", "Win", "Loss"}; ImGui::SetNextItemWidth(ImGui::GetFontSize() * 10); ImGui::Combo("Result", &mhEdit.result, res, 3);
    ImGui::Checkbox("Starred", &mhEdit.star); ImGui::SameLine(); ImGui::Checkbox("Voice was on", &mhEdit.voice); ImGui::SameLine(); ImGui::Checkbox("My camera was on", &mhEdit.cam); ImGui::SameLine(); ImGui::Checkbox("Offline fight", &mhEdit.off);
    ImGui::SetNextItemWidth(ImGui::GetFontSize() * 28); ImGui::InputText("Note", mhEditNote, sizeof mhEditNote);
    if (ImGui::Button("Save")) {
        MhEnsure(); mhEdit.name = OvClean(mhEditName); mhEdit.note = OvClean(mhEditNote); try { mhEdit.opp = mhEditKey[0] ? std::stoull(mhEditKey) : 0; } catch (...) { mhEdit.opp = 0; }
        mhEdit.end = mhEdit.start + static_cast<long long>((std::max)(0, mhEditLenMin)) * 60 + std::clamp(mhEditLenSec, 0, 59);
        if (MhMatch* p = MhFind(mhEdit.id)) *p = mhEdit; else mhList.push_back(mhEdit);
        std::stable_sort(mhList.begin(), mhList.end(), [](const MhMatch& a, const MhMatch& b) { return a.start < b.start; });
        MhSave(); gfx::LogLine(logMh, "match %s by hand", mhEditNew ? "added" : "edited"); ImGui::CloseCurrentPopup();
    }
    ImGui::SameLine(); if (ImGui::Button("Cancel")) ImGui::CloseCurrentPopup();
    ImGui::EndPopup();
}
static void MhRecordSwitch() {   // 'Record my matches' + its key: shown on the Match log tab AND the Settings tab (the same setting, the same key)
    MhCfg& h = Ex.mh;
    if (ImGui::Checkbox("Record my matches", &h.on)) { SaveAllSettings(); if (!h.on && mhOpen) MhFinish(false); } LwTarget(201);
    Tip("Default ON. When ticked, every match is added to the Match log (who won, who lost, when it started, how long it lasted, the opponent and the characters). Untick it and no list is made. A choice you saved earlier is kept. It uses the same match detection as the 'played before' pop-up. The same switch is on the Settings tab.");
    HotkeyRow("Key: recording on / off", 72, &h.keyRec, "Unassigned by default. The same switch as the tick above.");
}
static void DrawMhLogTab() {
    MhEnsure(); char* find = mhFindBuf; static int resultFilter = 0; static bool starOnly = false, newestFirst = true; static uint64_t editId = 0; static char noteBuf[200] = {}; static bool openEdit = false; static bool confirmAll = false;
    MhRecordSwitch(); ImGui::Separator();
    if (!Ex.mh.on) { ImGui::TextColored(ImVec4(1, 0.8f, 0.3f, 1), "Recording is OFF. Tick 'Record my matches' above to start filling this list."); }
    ImGui::TextColored(ImVec4(0.6f, 0.85f, 1, 1), "WINS AND LOSSES NEED A LITTLE SET-UP");
    OvNote("The game does not tell this mod who won. Choose how you want to record it (all OFF by default): on the Settings tab > RESULTS, tick 'Ask me who won' and give the Win and Loss keys a key, or just right-click a match below. Every match, result, note and name can be edited later, and you can add matches by hand.");
    static bool viewOff = false;   // the Online / Offline tabs: online is shown first
    if (ImGui::BeginTabBar("mhview")) { if (ImGui::BeginTabItem("Online matches")) { viewOff = false; ImGui::EndTabItem(); } if (ImGui::BeginTabItem("Offline fights")) { viewOff = true; ImGui::EndTabItem(); } ImGui::EndTabBar(); }
    int wins = 0, losses = 0; long long secs = 0; int shown = 0; for (const auto& m : mhList) { if (m.off != viewOff) continue; ++shown; if (m.result == 1) ++wins; else if (m.result == 2) ++losses; secs += (std::max)(0LL, m.end - m.start); }
    ImGui::TextDisabled("%d %s saved  |  marked: %d win(s), %d loss(es)  |  time played: %s", shown, viewOff ? "offline fight(s)" : "online match(es)", wins, losses, OvLen(secs).c_str());
    ImGui::SetNextItemWidth(200); ImGui::InputTextWithHint("##mhfind", "Search name or note", find, sizeof mhFindBuf);
    ImGui::SameLine(); ImGui::SetNextItemWidth(150); const char* rf[] = {"All results", "Wins", "Losses", "Not marked"}; ImGui::Combo("##mhrf", &resultFilter, rf, 4);
    ImGui::SameLine(); ImGui::Checkbox("Starred only", &starOnly); ImGui::SameLine(); ImGui::Checkbox("Newest first", &newestFirst);
    if (ImGui::Button("Add a match by hand...")) MhOpenEditor(nullptr);
    Tip("For a match played away from the game, or before this mod. Opens the same window as 'Edit this match'.");
    ImGui::SameLine(); if (ImGui::Button("Rescan file")) { mhLoaded = false; MhEnsure(); mhStatus = "Read the file again."; }
    Tip("Reads the matches file again from disk (for example after you moved or replaced it).");
    ImGui::SameLine(); if (ImGui::Button("Open the folder")) OvOpenFolder(MhDir());
    ImGui::SameLine(); if (ImGui::Button("Export to a CSV file")) mhStatus = MhExportCsv();
    Tip("Writes all the matches as a spreadsheet file (.csv) into the matches folder. Nothing is sent anywhere.");
    if (!mhStatus.empty()) OvNote(mhStatus.c_str());
    ImGui::BeginChild("mhrows", ImVec2(0, TblHpx(ImGui::GetTextLineHeightWithSpacing() * 13)), true);
    if (ImGui::BeginTable("mhtbl", 9, ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable | ImGuiTableFlags_ScrollX | ImGuiTableFlags_ScrollY | ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_BordersInnerV)) {
        const float f = ImGui::GetFontSize() / 16.0f;
        ImGui::TableSetupScrollFreeze(3, 1);   // star, date and opponent stay put while the rest scrolls sideways
        ImGui::TableSetupColumn("*", ImGuiTableColumnFlags_WidthFixed, 24 * f); ImGui::TableSetupColumn("When", ImGuiTableColumnFlags_WidthFixed, 130 * f); ImGui::TableSetupColumn("Opponent", ImGuiTableColumnFlags_WidthFixed, 150 * f);
        ImGui::TableSetupColumn("Me", ImGuiTableColumnFlags_WidthFixed, 110 * f); ImGui::TableSetupColumn("Them", ImGuiTableColumnFlags_WidthFixed, 110 * f); ImGui::TableSetupColumn("Result", ImGuiTableColumnFlags_WidthFixed, 60 * f);
        ImGui::TableSetupColumn("Length", ImGuiTableColumnFlags_WidthFixed, 60 * f); ImGui::TableSetupColumn("Voice/Cam", ImGuiTableColumnFlags_WidthFixed, 70 * f); ImGui::TableSetupColumn("Note", ImGuiTableColumnFlags_WidthFixed, 320 * f);
        ImGui::TableHeadersRow();
        std::string needle = find; for (char& c : needle) c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
        const int n = static_cast<int>(mhList.size()); uint64_t del = 0;
        for (int k = 0; k < n; ++k) {
            MhMatch& m = mhList[newestFirst ? n - 1 - k : k];
            if (m.off != viewOff) continue; if (starOnly && !m.star) continue; if (resultFilter == 1 && m.result != 1) continue; if (resultFilter == 2 && m.result != 2) continue; if (resultFilter == 3 && m.result != 0) continue;
            if (!needle.empty()) { std::string hay = MhNameOf(m) + " " + m.note; for (char& c : hay) c = static_cast<char>(tolower(static_cast<unsigned char>(c))); if (hay.find(needle) == std::string::npos) continue; }
            ImGui::TableNextRow(); ImGui::PushID(static_cast<int>(m.id % 1000000007ULL));
            ImGui::TableSetColumnIndex(0); ImGui::TextUnformatted(m.star ? "*" : " ");
            ImGui::TableSetColumnIndex(1); const bool sel = ImGui::Selectable(OvStamp(m.start, true).c_str(), false, ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowOverlap);
            if (sel) { m.star = !m.star; MhSave(); }
            Tip("Click = star or un-star. Right-click for more.");
            if (ImGui::BeginPopupContextItem("##mhctx")) {
                if (ImGui::MenuItem("Mark as a WIN", nullptr, m.result == 1)) MhResult(&m, 1);
                if (ImGui::MenuItem("Mark as a LOSS", nullptr, m.result == 2)) MhResult(&m, 2);
                if (ImGui::MenuItem("Clear the result", nullptr, false, m.result != 0)) MhResult(&m, 0);
                ImGui::Separator();
                if (ImGui::MenuItem("Edit this match...")) MhOpenEditor(&m);
                if (ImGui::MenuItem(m.off ? "Move to the Online list" : "Move to the Offline list")) { m.off = !m.off; MhSave(); }
                if (ImGui::MenuItem("Edit the note...")) { editId = m.id; snprintf(noteBuf, sizeof noteBuf, "%s", m.note.c_str()); openEdit = true; }
                if (ImGui::MenuItem(m.star ? "Remove the star" : "Star this match")) { m.star = !m.star; MhSave(); }
                if (ImGui::MenuItem("Copy the opponent's name")) ImGui::SetClipboardText(MhNameOf(m).c_str());
                if (m.opp && ImGui::MenuItem("Add to the Players tab (pin)")) MhPinAdd(m.opp, m.name);
                if (m.opp && ImGui::MenuItem("Make them a friend (PEOPLE list)", nullptr, IsFriend(m.opp))) LobbySetFriend(m.opp, false, -1, m.name, "", !IsFriend(m.opp));
                if (m.opp && ImGui::MenuItem("Open their Steam profile")) OpenLink(("https://steamcommunity.com/profiles/" + std::to_string(m.opp)).c_str());
                ImGui::Separator();
                if (ImGui::MenuItem("Delete this match")) del = m.id;
                ImGui::EndPopup();
            }
            ImGui::TableSetColumnIndex(2);
            OppIcon(m.opp);   // a game controller for console players, the Steam picture for Steam players
            ImGui::TextUnformatted(HideName(MhNameOf(m)).c_str());
            if (ImGui::IsItemHovered() && m.opp && !Ex.streamer) { HistRow th; if (HistRead(m.opp, th) && th.console) TipShow("Console player\nTekken ID %s\nPlatform account: %s", th.tekken.empty() ? "not seen yet" : TekkenFmt(th.tekken).c_str(), th.platId.empty() ? "unknown" : th.platId.c_str()); }
            ImGui::TableSetColumnIndex(3); ImGui::TextUnformatted(m.myChara >= 0 ? MvsCharText(m.myChara).c_str() : "-");
            ImGui::TableSetColumnIndex(4); ImGui::TextUnformatted(m.oppChara >= 0 ? MvsCharText(m.oppChara).c_str() : "-");
            ImGui::TableSetColumnIndex(5); if (m.result == 1) ImGui::TextColored(ImVec4(0.45f, 0.9f, 0.55f, 1), "WIN"); else if (m.result == 2) ImGui::TextColored(ImVec4(1, 0.5f, 0.45f, 1), "LOSS"); else ImGui::TextDisabled("-");
            ImGui::TableSetColumnIndex(6); ImGui::TextUnformatted(OvLen(m.end - m.start).c_str());
            ImGui::TableSetColumnIndex(7); ImGui::Text("%s %s", m.voice ? "V" : "-", m.cam ? "C" : "-");
            ImGui::TableSetColumnIndex(8); ImGui::TextUnformatted(m.note.c_str());
            ImGui::PopID();
        }
        if (del) { mhList.erase(std::remove_if(mhList.begin(), mhList.end(), [&](const MhMatch& m) { return m.id == del; }), mhList.end()); MhSave(); gfx::LogLine(logMh, "one match deleted"); }
        ImGui::EndTable();
    }
    ImGui::EndChild();
    DrawMhEditor();
    if (openEdit) { ImGui::OpenPopup("Edit the note##mhnote"); openEdit = false; }
    if (ImGui::BeginPopupModal("Edit the note##mhnote", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::SetNextItemWidth(380); ImGui::InputText("##mhnotebuf", noteBuf, sizeof noteBuf);
        if (ImGui::Button("Save")) { if (MhMatch* m = MhFind(editId)) { m->note = OvClean(noteBuf); MhSave(); } ImGui::CloseCurrentPopup(); }
        ImGui::SameLine(); if (ImGui::Button("Cancel")) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
    ImGui::Checkbox("I am sure##mhsure", &confirmAll); ImGui::SameLine();
    ImGui::BeginDisabled(!confirmAll || mhList.empty());
    if (ImGui::Button("Delete ALL matches")) { mhList.clear(); MhSave(); confirmAll = false; mhStatus = "All matches deleted."; gfx::LogLine(logMh, "all matches deleted by the user"); }
    ImGui::EndDisabled();
    Tip("Empties the list and the file. Notes in the PEOPLE list (Extras tab) are not touched.");
    ImGui::Spacing(); DrawPeopleSections("mhlog");
}
static int MhRenamePlayer(uint64_t key, const std::string& nn) {   // changes the name on every match of this player, on the pin, and in the PEOPLE list
    MhEnsure(); int n = 0; for (auto& mm : mhList) if (mm.opp == key) { mm.name = nn; ++n; } if (n) MhSave();
    auto pins = MhPins(); for (auto& p : pins) if (p.first == key) p.second = nn; MhPinsStore(pins);
    { HistRow h; if (key && HistRead(key, h)) { h.name = nn.substr(0, 64); HistWrite(h); friendDirty = true; } }
    gfx::LogLine(logMh, "a player was renamed (%d match(es) changed)", n); return n;
}
static MhMatch* MhLastWith(uint64_t key) { MhEnsure(); MhMatch* best = nullptr; for (auto& mm : mhList) if (mm.opp == key && (!best || mm.start >= best->start)) best = &mm; return best; }
static void DrawMhPlayersTab() {
    MhEnsure(); static uint64_t renKey = 0; static char renBuf[70] = {}; static bool openRen = false; static uint64_t editKey = 0; static char noteBuf[130] = {}; static bool openEdit = false; static int sortBy = 0; static char find[64] = {};
    struct Agg { uint64_t key = 0; std::string name; int plays = 0, wins = 0, losses = 0; long long secs = 0, last = 0; };
    std::map<uint64_t, Agg> agg;
    for (const auto& p : MhPins()) { Agg& a = agg[p.first]; a.key = p.first; if (a.name.empty()) a.name = p.second; }
    for (const auto& m : mhList) { Agg& a = agg[m.opp]; a.key = m.opp; if (!m.name.empty()) a.name = m.name; ++a.plays; if (m.result == 1) ++a.wins; if (m.result == 2) ++a.losses; a.secs += (std::max)(0LL, m.end - m.start); a.last = (std::max)(a.last, m.start); }
    std::vector<Agg> v; for (auto& kv : agg) v.push_back(kv.second);
    std::sort(v.begin(), v.end(), [&](const Agg& a, const Agg& b) { return sortBy == 0 ? a.last > b.last : sortBy == 1 ? a.plays > b.plays : a.name < b.name; });
    OvNote("Everybody you have played in the match log, plus players you added by hand (right-click a name in the lists below > 'Add to the Players tab'). The Note, Friend and Blocked columns are the SAME as in the PEOPLE list on the Extras tab and the 'Block list and friends' on the Camera tab: a note you write here shows there, and the other way round.");
    ImGui::SetNextItemWidth(200); ImGui::InputTextWithHint("##mhpfind", "Search name", find, sizeof find); ImGui::SameLine(); ImGui::SetNextItemWidth(170); const char* so[] = {"Last played first", "Most played first", "Name"}; ImGui::Combo("##mhpsort", &sortBy, so, 3);
    std::string needle = find; for (char& c : needle) c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
    ImGui::BeginChild("mhplayers", ImVec2(0, TblHpx(ImGui::GetTextLineHeightWithSpacing() * 12)), true);
    if (ImGui::BeginTable("mhptbl", 8, ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable | ImGuiTableFlags_ScrollX | ImGuiTableFlags_ScrollY | ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_BordersInnerV)) {
        const float f = ImGui::GetFontSize() / 16.0f; ImGui::TableSetupScrollFreeze(1, 1);   // the player name stays put
        ImGui::TableSetupColumn("Player", ImGuiTableColumnFlags_WidthFixed, 160 * f); ImGui::TableSetupColumn("Played", ImGuiTableColumnFlags_WidthFixed, 50 * f); ImGui::TableSetupColumn("W - L", ImGuiTableColumnFlags_WidthFixed, 60 * f); ImGui::TableSetupColumn("Time", ImGuiTableColumnFlags_WidthFixed, 70 * f);
        ImGui::TableSetupColumn("Last", ImGuiTableColumnFlags_WidthFixed, 100 * f); ImGui::TableSetupColumn("Friend", ImGuiTableColumnFlags_WidthFixed, 50 * f); ImGui::TableSetupColumn("Blocked", ImGuiTableColumnFlags_WidthFixed, 60 * f); ImGui::TableSetupColumn("Note", ImGuiTableColumnFlags_WidthFixed, 300 * f);
        ImGui::TableHeadersRow();
        for (const auto& a : v) {
            const std::string nm = OppKeyName(a.key, a.name);
            if (!needle.empty()) { std::string hay = nm; for (char& c : hay) c = static_cast<char>(tolower(static_cast<unsigned char>(c))); if (hay.find(needle) == std::string::npos) continue; }
            HistRow hr; const bool inPeople = a.key && HistRead(a.key, hr);
            ImGui::TableNextRow(); ImGui::PushID(static_cast<int>(a.key % 1000000007ULL));
            ImGui::TableSetColumnIndex(0);
            OppIcon(a.key);
            ImGui::Selectable(HideName(nm).c_str(), false, ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowOverlap);
            if (ImGui::BeginPopupContextItem("##mhpctx")) {
                if (ImGui::MenuItem("Edit the note...")) { editKey = a.key; snprintf(noteBuf, sizeof noteBuf, "%s", inPeople ? hr.note.c_str() : ""); openEdit = true; }
                if (ImGui::MenuItem("Rename this player...")) { renKey = a.key; snprintf(renBuf, sizeof renBuf, "%s", a.name.c_str()); openRen = true; }
                if (ImGui::MenuItem("Copy the name")) ImGui::SetClipboardText(nm.c_str());
                if (a.key && ImGui::MenuItem("Make them a friend (PEOPLE list)", nullptr, IsFriend(a.key))) LobbySetFriend(a.key, false, -1, a.name, "", !IsFriend(a.key));
                if (a.key && ImGui::MenuItem("Add a match to the Match log by hand")) MhAddManual(a.key, a.name);
                { bool pinned = false; for (const auto& p : MhPins()) if (p.first == a.key) pinned = true; if (pinned && ImGui::MenuItem("Remove from this list (pinned)", nullptr, false, a.plays == 0)) MhPinRemove(a.key); }
                if (a.key && ImGui::MenuItem("Open their Steam profile")) OpenLink(("https://steamcommunity.com/profiles/" + std::to_string(a.key)).c_str());
                ImGui::EndPopup();
            }
            ImGui::TableSetColumnIndex(1); ImGui::Text("%d", a.plays); ImGui::TableSetColumnIndex(2); ImGui::Text("%d - %d", a.wins, a.losses); ImGui::TableSetColumnIndex(3); ImGui::TextUnformatted(OvLen(a.secs).c_str());
            ImGui::TableSetColumnIndex(4); ImGui::TextUnformatted(OvStamp(a.last, false).c_str());
            ImGui::TableSetColumnIndex(5); if (inPeople && hr.isFriend) ImGui::TextColored(ImVec4(0.45f, 0.9f, 0.55f, 1), "yes"); else ImGui::TextDisabled("-");
            ImGui::TableSetColumnIndex(6); if (inPeople && hr.AnyBlock()) ImGui::TextColored(ImVec4(1, 0.6f, 0.3f, 1), "%s%s%s", hr.blockVoice ? "V" : "", hr.blockText ? "T" : "", hr.blockCam ? "C" : ""); else ImGui::TextDisabled("-");
            ImGui::TableSetColumnIndex(7); ImGui::TextUnformatted(inPeople ? hr.note.c_str() : "");
            ImGui::PopID();
        }
        ImGui::EndTable();
    }
    ImGui::EndChild();
    ImGui::Spacing(); DrawPeopleSections("mhplayers");
    if (openRen) { ImGui::OpenPopup("Rename player##mhren"); openRen = false; }
    if (ImGui::BeginPopupModal("Rename player##mhren", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        OvNote("Changes the name on every match of this player, on the pin, and in the PEOPLE list (so it changes on the Extras and Camera tabs too).");
        ImGui::SetNextItemWidth(380); ImGui::InputText("##renbuf", renBuf, sizeof renBuf);
        if (ImGui::Button("Save")) {
            MhRenamePlayer(renKey, OvClean(renBuf)); ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine(); if (ImGui::Button("Cancel")) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
    if (openEdit) { ImGui::OpenPopup("Edit the note##mhpnote"); openEdit = false; }
    if (ImGui::BeginPopupModal("Edit the note##mhpnote", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::SetNextItemWidth(380); ImGui::InputText("##mhpnotebuf", noteBuf, sizeof noteBuf);
        if (ImGui::Button("Save")) { std::string nm; for (const auto& m : mhList) if (m.opp == editKey && !m.name.empty()) nm = m.name; PlayerNoteSet(editKey, false, -1, nm, "", OvClean(noteBuf)); ImGui::CloseCurrentPopup(); }
        ImGui::SameLine(); if (ImGui::Button("Cancel")) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
}
static void DrawMhLabelTab() {
    OvNote("A small label with your opponent's name, how often you met, your record against them and your note about them. Default OFF.");
    MhCfg& h = Ex.mh;
    ImGui::SetNextItemWidth(260); const char* when[] = {"Only at the start of a match", "All through the match"}; if (ImGui::Combo("When it is shown", &h.labShow, when, 2)) SaveAllSettings();
    ImGui::BeginDisabled(h.labShow == 1); ImGui::SetNextItemWidth(240); if (ImGui::SliderInt("Seconds at the start", &h.labSecs, 3, 60)) ovDirty = true; ImGui::EndDisabled();
    if (ImGui::Checkbox("Show how many times we played", &h.labPlays)) SaveAllSettings(); if (ImGui::Checkbox("Show my record against them (from the wins and losses you marked)", &h.labRecord)) SaveAllSettings();
    if (ImGui::Checkbox("Show my note about them (from the PEOPLE list)", &h.labNote)) SaveAllSettings();
    Tip("The note comes from the PEOPLE list: the one on the Extras tab (VOICE, TEXT, CAMERA chapter), the 'Block list and friends' on the Camera tab, and the lists on the Players and Match log tabs here. It is ONE list: write a note in any of them and it shows in all of them, and here in the label. Right-click a player in the Players tab > Edit the note.");
    ImGui::Separator();
    if (ImGui::Button("Preview on the game screen (10 s)")) mhPreviewUntil = GetTickCount64() + 10000;
    Tip("Shows a sample label for 10 seconds, even with the label turned off, so you can place it. You can drag it with the left mouse button.");
    ImGui::SetNextItemWidth(ImGui::GetFontSize() * 9); if (ImGui::SliderInt("##mhprevsize", &h.lab.size, 50, 400, "Size %d%%")) ovDirty = true;
    Tip("Makes the label (and its preview) bigger or smaller. It is the same 'Size' as in the box settings further down. Default 160%.");
    ImGui::SameLine(); if (ImGui::SmallButton("Reset##mhprevsize")) { h.lab.size = MhCfg().lab.size; SaveAllSettings(); }
    Tip("Back to the default size.");
    HotkeyRow("Key to show it for a moment", 55, &h.keyLab, "Unassigned by default. Shows the label for 8 seconds during a match, wherever it is set to hide.");
    ImGui::Separator();
    DrawOvEditor("mhlab", h.lab, MhCfg().lab, "Tip: with 'Background opacity' at 0 only the text is drawn.", nullptr, nullptr, &mhPreviewUntil);
    if (ImGui::Button("Reset this tab to defaults##mhlabreset")) MhResetLabel();
    Tip("Puts everything on this tab back to the defaults (label off).");
}
static void DrawMhSettingsTab() {
    MhCfg& h = Ex.mh;
    MhRecordSwitch();
    HotkeyRow("Key: automatic results on / off", 73, &h.keyAuto, "Unassigned by default. Switches between Automatic and Manual result recording.");
    ImGui::BeginDisabled(!h.on);
    ImGui::Indent(14);
    if (ImGui::Checkbox("Remember the opponent's name", &h.recName)) SaveAllSettings(); Tip("Needed for the Players tab to show names. Names are hidden on screen when Streamer mode (Extras tab) is on.");
    if (ImGui::Checkbox("Remember the characters", &h.recChars)) SaveAllSettings(); Tip("Reads both characters from the game about 2 seconds into the match (the same reading the moveset chapter uses). Nothing is changed in the game.");
    if (ImGui::Checkbox("Remember whether voice and my cameras were on", &h.recVoice)) SaveAllSettings();
    ImGui::SetNextItemWidth(220); if (ImGui::SliderInt("Ignore matches shorter than (seconds)", &h.minSecs, 0, 300)) SaveAllSettings(); Tip("A match that ends sooner than this is not kept (for example a lobby that never really started). 0 keeps everything.");
    ImGui::Unindent(14);
    ImGui::EndDisabled();
    ImGui::Separator(); ImGui::TextUnformatted("RESULTS (WIN / LOSS)  -  needs a little set-up, all OFF by default");
    ImGui::TextUnformatted("How are results recorded?"); DrawResultModeCombo("mhset");
    OvNote("The mod cannot see who won, so you tell it. Pick any of these: (1) tick 'Ask me who won' and the Win / Loss keys below to be asked when a match ends; (2) just press the Win or Loss key any time to mark the last match; (3) right-click a match in the Match log. Results can be changed later.");
    if (ImGui::Checkbox("Ask me who won when a match ends", &h.ask.on)) SaveAllSettings();
    Tip("Default OFF. When a kept match ends, a small box asks 'Did you win?' for a few seconds. Press your Win or Loss key (below). If you do nothing the result stays 'Not marked'. The box has its own position, size and colours (button below).");
    ImGui::SetNextItemWidth(220); if (ImGui::SliderInt("Keep the question for (seconds)", &h.askSecs, 3, 120)) SaveAllSettings();
    HotkeyRow("Win", 66, &h.keyWin, "Unassigned by default. Marks the match that just ended (or the one running) as a WIN. Works any time, with or without the question box.");
    HotkeyRow("Loss", 67, &h.keyLoss, "Unassigned by default. Marks the match as a LOSS.");
    if (ImGui::Button("Preview the question box (10 s)")) mhAskPreviewUntil = GetTickCount64() + 10000;
    Tip("Shows it on the game screen for 10 seconds so you can place it. Drag it with the left mouse button.");
    if (ImGui::CollapsingHeader("Question box: position, size, colours")) DrawOvEditor("mhask", h.ask, MhCfg().ask, "The tick above ('Ask me who won') is the on / off switch for this box.", "Ask me who won when a match ends", "Default OFF. Same switch as the one above.", &mhAskPreviewUntil);
    ImGui::TextDisabled("To also add the point to a tournament set, see TOURNAMENT TOOLS > Set > SCORE FROM MATCHES.");
    ImGui::Separator(); ImGui::TextUnformatted("HOW MUCH TO KEEP");
    ImGui::BeginDisabled(h.keepNoLimit); ImGui::SetNextItemWidth(220); if (ImGui::SliderInt("Keep at most (matches)", &h.keepMax, 20, 10000)) SaveAllSettings(); if (ImGui::IsItemDeactivatedAfterEdit()) { trimAsk[1].snooze = false; MhTrim(); } ImGui::EndDisabled(); Tip("Default 500. When there are more, the oldest ones are removed. Starred matches are never removed by this. If you lower the number and there are more than that, you are asked before anything is removed (a backup copy is saved first).");
    ImGui::SameLine(); if (ImGui::Checkbox("Unlimited##mhkeep", &h.keepNoLimit)) { SaveAllSettings(); trimAsk[1].snooze = false; MhTrim(); } Tip("Default OFF. Never remove old matches because of their number (very long lists can be slower to scroll). The age limit below still applies if you set one.");
    TblHCombo();
    ImGui::SetNextItemWidth(220); if (ImGui::SliderInt("Remove matches older than (days, 0 = never)", &h.keepDays, 0, 3650)) SaveAllSettings();
    if (ImGui::Button("Clean up now")) { const int r = MhTrim(); mhStatus = r ? "Removed " + std::to_string(r) + " old match(es)." : "Nothing to remove."; }
    ImGui::SameLine(); OvNote(mhStatus.c_str());
    ImGui::Separator(); ImGui::TextUnformatted("WHERE THE MATCHES ARE KEPT");
    ImGui::TextDisabled("File: %s", Utf8(MhFile().wstring()).c_str());
    const bool picking = pickState.load() == 1; ImGui::BeginDisabled(picking);
    if (ImGui::Button("Choose folder...##mhdir")) PickAsync(24, MhDir().wstring()); ImGui::EndDisabled();
    Tip("Pick the folder for t8_matches.tsv (for example a cloud folder). The file in the old folder is not moved.");
    ImGui::SameLine(); ImGui::BeginDisabled(h.dir.empty()); if (ImGui::Button("Use default folder##mhdir")) { h.dir.clear(); mhLoaded = false; SaveAllSettings(); } ImGui::EndDisabled();
    ImGui::SameLine(); if (ImGui::Button("Open folder##mhdir")) OvOpenFolder(MhDir());
    ImGui::Separator(); ImGui::TextUnformatted("KEY");
    HotkeyRow("Add a marker to the last match note", 54, &h.keyMark, "Unassigned by default. Adds [mark 21:04:09] to the note of the current (or last) match, so you can find that moment in a recording later.");
    ImGui::Dummy(ImVec2(0, ImGui::GetTextLineHeight()));
    if (ImGui::Button("Reset this tab to defaults##mhsetreset")) MhResetSettings();
    Tip("Puts the options on this tab back to the defaults (recording off). Your matches, folders and keys are kept.");
}
static void DrawMhLogFileTab() {
    MhCfg& h = Ex.mh;
    if (ImGui::Checkbox("Save a log file for troubleshooting (matches)", &h.log)) SaveAllSettings(); LwHere(0, h.log);
    Tip("Default OFF. Writes t8matches.log: when a match was seen, when it ended, whether it was kept, which opponent key and characters were read, and any file problem. It also goes into the zip made on UPDATES & DIAGNOSTICS. No names are written.");
    OvNote("Use it when matches are missing from the list, the characters stay empty, or the label shows the wrong player.");
    const std::filesystem::path file = std::filesystem::path(MhLogDir()) / logMh.name; ImGui::TextDisabled("Log file: %s", Utf8(file.wstring()).c_str());
    if (h.log && !logMh.on.load()) ImGui::TextColored(ImVec4(1, 0.6f, 0.3f, 1), "The log file could not be created in this folder. Choose another folder.");
    const bool picking = pickState.load() == 1; ImGui::BeginDisabled(picking); if (ImGui::Button("Choose folder...##mhlog")) PickAsync(25, MhLogDir()); ImGui::EndDisabled();
    ImGui::SameLine(); ImGui::BeginDisabled(h.logDir.empty()); if (ImGui::Button("Use default folder##mhlog")) { h.logDir.clear(); SaveAllSettings(); } ImGui::EndDisabled();
    ImGui::SameLine(); if (ImGui::Button("Open folder##mhlog")) OvOpenFolder(MhLogDir());
    ImGui::SameLine(); if (ImGui::Button("Delete the log##mhlog")) { std::error_code ec; std::filesystem::remove(file, ec); mhStatus = "Log file deleted."; }
    ImGui::Separator();
    if (ImGui::Checkbox("Results research log (rounds, damage, side)", &h.rsLog)) SaveAllSettings(); LwHere(1, h.rsLog);
    Tip("Default OFF. Writes t8research.log in the same folder: about four lines a second while the fighters are readable (frame counter, each fighter's character, move and damage taken), events when the damage or the frame counter jumps back, which side each method found, and every step the automatic results took. Use it while testing and send it in the diagnostics zip. It stops by itself at 2 MB. No names are written.");
    OvNote("To help me build automatic results: tick this and the moveset log (MOVESETS), play a few rounds (a knockout, a time-out, a rematch), write down who won each one and send the zip from UPDATES & DIAGNOSTICS.");
    ImGui::Dummy(ImVec2(0, ImGui::GetTextLineHeight()));
    if (ImGui::Button("Reset this tab to defaults##mhlogreset")) { h.log = false; h.rsLog = false; h.logDir.clear(); SaveAllSettings(); }
    Tip("Turns the log off and puts it back next to the settings.");
}
static void DrawMhHelpTab() {
    OvNote("WHAT THIS CHAPTER DOES");
    OvBullet("Match log: every online match, when it was, how long, the characters, a note, and a win or loss you mark yourself (right-click a row). The game does not tell this mod who won, so results are marked by hand.");
    OvBullet("Players: one row per opponent with how often you played, your record, and the note / friend / block flags from the PEOPLE list on the Extras tab (the same data).");
    OvBullet("In-game label: shows the opponent, times played, your record and your note while a match starts. Position, size, colours and mouse dragging can all be set.");
    OvBullet("Everything is saved on this PC only (t8_matches.tsv) and is ON by default (untick 'Record my matches' to stop the list).");
    ImGui::Spacing(); OvNote("PRESETS, MASTER SAVE AND DIAGNOSTICS");
    OvBullet("The 'Presets for Matches & History page' button at the top saves these settings under a name. MASTER SAVE > SAVE EVERYTHING also keeps them.");
    OvBullet("t8matches.log (if ticked) and t8_matches.tsv can be ticked into the zip on UPDATES & DIAGNOSTICS.");
}
static void DrawMatchesPage() {
    MhFolderPicked();
    DrawTabPresets(9);
    if (ImGui::BeginTabBar("MhTabs")) {
        if (ImGui::BeginTabItem("Match log", nullptr, LwTabFlag("Match log"))) { DrawMhLogTab(); ImGui::EndTabItem(); }
        if (ImGui::BeginTabItem("Players")) { DrawMhPlayersTab(); ImGui::EndTabItem(); }
        if (ImGui::BeginTabItem("In-game label")) { DrawMhLabelTab(); ImGui::EndTabItem(); }
        if (ImGui::BeginTabItem("Settings")) { DrawMhSettingsTab(); ImGui::EndTabItem(); }
        if (LwTabItem("Log file")) { DrawMhLogFileTab(); ImGui::EndTabItem(); }
        if (ImGui::BeginTabItem("Setup & help")) { DrawMhHelpTab(); ImGui::EndTabItem(); }
        ImGui::EndTabBar();
    }
}
