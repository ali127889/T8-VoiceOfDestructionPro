#include "stdafx.h"
#include "msdf_text.h"
#include <vector>
#include <deque>
#include <cmath>
#include <string>
#include <time.h>
#include <cstdlib>
#include <format>
#include <chrono>

namespace overlay {
    static double TimelineTime() {
        return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
    }
    struct TimedThrowTimeline {
        ThrowTimeline data;
        double resolved = -1;
    };
    std::array<TimedThrowTimeline, 2> throwTimelines;

    void UpdateThrowTimeline(int side, const ThrowTimeline& timeline) {
        if (!menu::frameAdvantageHints.master || fdOnlineBlocked) return;
        if (side < 0 || side >= 2) return;
        auto& timed = throwTimelines[side];
        if (!timeline.visible || !timed.data.visible || timeline.event_frame != timed.data.event_frame)
            timed.resolved = -1;
        if (timeline.visible && timeline.result != ThrowTimeline::Result::Pending && timed.resolved < 0)
            timed.resolved = TimelineTime();
        timed.data = timeline;
    }

    void ClearThrowTimelines() { throwTimelines = {}; }

    void DrawThrowTimelines(ImGuiIO& io, ImFont* font) {
        if (!menu::frameAdvantageHints.throwTimeline) return;
        auto* draw = ImGui::GetWindowDrawList();
        const auto& settings = menu::frameAdvantageHints;
        const int style = std::clamp(settings.throwCardStyle, 0, 2);
        const float logicalWidth = style == 0 ? 620.0f : style == 1 ? 460.0f : 360.0f;
        const float height = style == 0 ? 136.0f : style == 1 ? 106.0f : 68.0f;
        const float scale = std::min(std::clamp(io.DisplaySize.x / 1920.0f, 0.5f, 2.0f), io.DisplaySize.x / (logicalWidth + 24.0f));
        const float width = logicalWidth * scale;
        for (int side = 0; side < 2; ++side) {
            const auto& timed = throwTimelines[side];
            const auto& data = timed.data;
            const double age = timed.resolved < 0 ? 0 : TimelineTime() - timed.resolved;
            const float duration = std::clamp(settings.throwCardDuration, 1.0f, 15.0f);
            const float fade = std::clamp(settings.throwCardFade, 0.0f, duration);
            if (!data.visible || age >= duration) continue;
            const float alpha = fade > 0 ? static_cast<float>(std::clamp((duration - age) / fade, 0.0, 1.0)) : 1.0f;
            const auto color = [alpha](int r, int g, int b, int a = 255) {
                return IM_COL32(r, g, b, static_cast<int>(a * alpha));
            };
            const float x = (io.DisplaySize.x - width) * 0.5f;
            const float y = std::min(io.DisplaySize.y * 0.70f, io.DisplaySize.y - (2 * height + 22) * scale) + side * (height + 10) * scale;
            const auto accent = data.result == ThrowTimeline::Result::Broken ? color(122, 255, 213) :
                data.result == ThrowTimeline::Result::Failed ? color(255, 82, 122) : color(64, 222, 255);
            draw->AddRectFilled(ImVec2(x, y), ImVec2(x + width, y + height * scale), color(12, 17, 26, 225), 9 * scale);
            draw->AddRectFilled(ImVec2(x, y + 10 * scale), ImVec2(x + 3 * scale, y + (height - 10) * scale), accent, scale);
            const auto text = [&](float dx, float dy, const std::string& value, ImU32 tint, float size = 18.0f) {
                draw->AddText(font, size * scale, ImVec2(x + dx * scale, y + dy * scale), tint, value.c_str());
            };
            const bool reveal = data.result == ThrowTimeline::Result::Broken || data.result == ThrowTimeline::Result::Failed;
            const char* button = !reveal ? "--" : data.buttons == 1 ? "1" : data.buttons == 2 ? "2" :
                data.buttons == 4 ? "1+2" : data.buttons == 3 ? "1 OR 2" : "?";
            const char* result = data.result == ThrowTimeline::Result::Broken ? "BROKEN" :
                data.result == ThrowTimeline::Result::Failed ? "FAILED" :
                data.result == ThrowTimeline::Result::Pending ? "PENDING" : "UNCONFIRMED";
            const float titleSize = style == 0 ? 23.0f : 18.0f;
            const float resultFont = style == 0 ? 20.0f : 16.0f;
            text(16, 12, std::format("P{}  {} [{}]", side + 1, data.ground ? "GROUND" : data.windows.empty() ? "BREAK" : "TACKLE", button), color(245, 248, 255), titleSize);
            const auto resultSize = font->CalcTextSizeA(resultFont * scale, FLT_MAX, 0, result);
            draw->AddText(font, resultFont * scale, ImVec2(x + width - 16 * scale - resultSize.x, y + 14 * scale), accent, result);
            using Origin = ThrowTimeline::InputOrigin;
            const std::string input = data.ground ? (data.input_origin == Origin::Buffered ? "BUFFERED" :
                data.input_origin == Origin::Held ? "HELD" : data.input_origin == Origin::Carried ? "CARRIED" : "--") :
                data.held ? "HELD" : data.input_frame >= 0 ? std::format("+{}f", data.input_frame) : "--";
            std::string window = data.window_frames >= 0 ? std::format("{}f", data.window_frames) : "?";
            if (!data.windows.empty()) {
                window.clear();
                for (const auto& part : data.windows) {
                    if (!window.empty()) window += "/";
                    window += part.start >= 0 && part.end >= 0 ? std::format("{}f", part.end - part.start) : "?";
                }
            }
            if (style == 2) {
                text(16, 40, std::format("WINDOW {}   INPUT {}", window, input), color(175, 185, 203), 15);
                continue;
            }
            if (style == 0) {
            text(16, 44, std::format("STARTUP {}", data.startup > 0 ? std::format("{}f", data.startup) : "?"), color(175, 185, 203));
            text(235, 44, std::format("BREAK WINDOW {}", window), accent);
            } else {
                text(16, 38, std::format("STARTUP {}   WINDOW {}   INPUT {}",
                    data.startup > 0 ? std::format("{}f", data.startup) : "?", window, input), color(175, 185, 203), 15);
            }
            const float left = x + 16 * scale, right = x + width - 16 * scale;
            const float barY = y + (style == 0 ? 77 : 65) * scale;
            const int windowExtent = !data.windows.empty() ? data.windows.back().end : data.window_frames;
            const int span = std::max({ windowExtent > 0 ? windowExtent : data.observed_frames,
                data.break_frame + 1, data.input_frame + 1, 1 });
            const int startup = std::max(data.startup, 0);
            const float unit = (right - left) / static_cast<float>(std::max(startup + span, 1));
            const float boundary = left + startup * unit;
            draw->AddRectFilled(ImVec2(left, barY), ImVec2(boundary, barY + 8 * scale), color(116, 128, 150), 2 * scale);
            if (!data.windows.empty()) {
                draw->AddLine(ImVec2(boundary, barY + 4 * scale), ImVec2(right, barY + 4 * scale), color(116, 128, 150, 90), scale);
                for (const auto& part : data.windows) {
                    if (part.start < 0) continue;
                    const float from = boundary + part.start * unit;
                    const float to = boundary + (part.end >= 0 ? part.end : data.observed_frames) * unit;
                    draw->AddRectFilled(ImVec2(from, barY), ImVec2(to, barY + 8 * scale), color(64, 222, 255, 65), 2 * scale);
                    if (part.end >= 0)
                        draw->AddLine(ImVec2(to, barY - 5 * scale), ImVec2(to, barY + 13 * scale), accent, scale);
                }
            } else if (!data.ground) {
            const float windowEnd = data.window_frames > 0 ? boundary + data.window_frames * unit : right;
            draw->AddRectFilled(ImVec2(boundary, barY), ImVec2(windowEnd, barY + 8 * scale), color(64, 222, 255, 65), 2 * scale);
            if (data.window_frames > 0)
                draw->AddLine(ImVec2(windowEnd, barY - 5 * scale), ImVec2(windowEnd, barY + 13 * scale), accent, scale);
            else for (float tick = boundary; tick < right; tick += 12 * scale)
                draw->AddLine(ImVec2(tick, barY + 4 * scale), ImVec2(std::min(tick + 6 * scale, right), barY + 4 * scale), accent, 2 * scale);
            }
            draw->AddLine(ImVec2(boundary, barY - 5 * scale), ImVec2(boundary, barY + 13 * scale), color(240, 245, 255), scale);
            if (data.input_frame >= 0) {
                const float marker = boundary + data.input_frame * unit;
                draw->AddLine(ImVec2(marker, barY - 4 * scale), ImVec2(marker, barY + 12 * scale), color(255, 228, 92), 2 * scale);
            }
            if (data.break_frame >= 0) {
                const float marker = boundary + data.break_frame * unit;
                draw->AddTriangleFilled(ImVec2(marker, barY - 2 * scale), ImVec2(marker - 5 * scale, barY - 10 * scale),
                    ImVec2(marker + 5 * scale, barY - 10 * scale), accent);
            }
            if (style == 1) {
                text(16, 84, data.break_frame >= 0 ? std::format("ACCEPTED +{}f", data.break_frame) : "ACCEPTED --", accent, 14);
                text(245, 84, data.animation_frame >= 0 ? std::format("ANIMATION +{}f", data.animation_frame) : "ANIMATION --", color(175, 185, 203), 14);
                continue;
            }
            text(16, 100, std::format("INPUT {}", input), color(255, 228, 92), 16);
            text(180, 100, data.break_frame >= 0 ? std::format("BREAK ACCEPTED +{}f", data.break_frame) :
                "BREAK ACCEPTED --", accent, 16);
            text(450, 100, data.animation_frame >= 0 ? std::format("ANIMATION +{}f", data.animation_frame) :
                data.startup > 0 && windowExtent > 0 ? std::format("TOTAL {}f", data.startup + windowExtent) :
                "TOTAL ?", color(175, 185, 203), 13);
        }
    }

    struct FlyingText {
        uint64_t id;
        std::string text;
        ImVec2 position;
        bool centered;
        float alpha;
        float speed;
        float acceleration;
        float fontSize;
        ImColor color;
        float outlineThickness; // ��������� ������� �������
        ImColor outlineColor;   // � ���� �������
        int ringType = -1;
        bool worldLocked = false;
        std::optional<WorldPoint> worldOrigin;
        float worldRise = 0.0f;
        float age = 0.0f, startY = 0.0f, holdS = 0.0f, fadeS = 0.0f; bool legacy = true;   // time-based life of the newer looks
    };

    std::vector<FlyingText> flyingTexts;
    std::optional<CameraSnapshot> currentCamera;

    void SetCamera(const std::optional<CameraSnapshot>& camera) {
        currentCamera = camera;
    }
    float fontSize = 60.0f;
    ImColor defaultColor = ImColor(255, 255, 255, 255);
    ImVec2 screenSize;

    ImColor getColor(const std::string& text) {
        try {
            int i = std::stoi(text);
            if (i > 7) {
                return ImColor(
                    menu::frameAdvantageHints.colorLargePlus[0],
                    menu::frameAdvantageHints.colorLargePlus[1],
                    menu::frameAdvantageHints.colorLargePlus[2],
                    255.0
                );
            }
            if (i > 3) {
                return ImColor(
                    menu::frameAdvantageHints.colorMediumPlus[0],
                    menu::frameAdvantageHints.colorMediumPlus[1],
                    menu::frameAdvantageHints.colorMediumPlus[2],
                    255.0
                );
            }
            if (i > 0) {
                return ImColor(
                    menu::frameAdvantageHints.colorSmallPlus[0],
                    menu::frameAdvantageHints.colorSmallPlus[1],
                    menu::frameAdvantageHints.colorSmallPlus[2],
                    255.0
                );
            }
            if (i <= -15) {
                return ImColor(
                    menu::frameAdvantageHints.colorLargeMinus[0],
                    menu::frameAdvantageHints.colorLargeMinus[1],
                    menu::frameAdvantageHints.colorLargeMinus[2],
                    255.0
                );
            }
            if (i <= -10) {
                return ImColor(
                    menu::frameAdvantageHints.colorMediumMinus[0],
                    menu::frameAdvantageHints.colorMediumMinus[1],
                    menu::frameAdvantageHints.colorMediumMinus[2],
                    255.0
                );
            }
            if (i < 0) {
                return ImColor(
                    menu::frameAdvantageHints.colorSmallMinus[0],
                    menu::frameAdvantageHints.colorSmallMinus[1],
                    menu::frameAdvantageHints.colorSmallMinus[2],
                    255.0
                );
            }
        }
        catch (...) {

        }
        return ImColor(
            menu::frameAdvantageHints.color0[0],
            menu::frameAdvantageHints.color0[1],
            menu::frameAdvantageHints.color0[2],
            255.0
        );
    }

    bool fdPageOpen = false;
    bool fdOnlineBlocked = false; bool fdInFight = false; unsigned long long fdPreviewUntil = 0; void (*fdLogSink)(const std::string&) = nullptr;

    // ---- the big numbers in the middle (one box per side) -----------------------------------------------------------------------------------
    struct CentreBox { std::string fa, label; uint64_t id = 0; double born = -1.0; };
    CentreBox centreBox[2];
    std::deque<std::string> centreDetail;   // the latest moves, newest last
    bool centreDragging = false;
    void ClearCentre(bool detail, bool boxes) { if (detail) centreDetail.clear(); if (boxes) { centreBox[0] = CentreBox(); centreBox[1] = CentreBox(); } }

    static uint64_t NextVisualId() { static uint64_t nextId = 0; return ++nextId; }   // one id for the flying number and the middle box, so a later correction reaches both
    // The big numbers in the middle and the frame data log are fed from here, from the start of a visual and from every later correction of it.
    // oldId: the id this publication had before (an update can end in a new id when the first number was already gone): the box then keeps its place.
    static void FeedCentre(int side, uint64_t id, uint64_t oldId, const std::string& text, const std::string& label, const std::string& detail) {
        if (side < 0 || side > 1 || !id || text.empty() || text == "JGL" || text == "KND") return;
        static uint64_t loggedId[2] = {0, 0}; static std::string loggedText[2];
        if (fdLogSink && (loggedId[side] != id || loggedText[side] != text)) {
            loggedId[side] = id; loggedText[side] = text;
            fdLogSink(std::format("{} {} {}{}", side == 0 ? "p1" : "p2", text, label, detail.empty() ? "" : "  [" + detail + "]"));
        }
        if (!menu::frameAdvantageHints.centre) return;
        CentreBox& b = centreBox[side];
        if (b.id == id || (oldId && b.id == oldId)) {   // the same publication, corrected: the box and its detail line are updated, nothing is added
            b.id = id; b.fa = text; if (!label.empty()) b.label = label;
            if (!detail.empty() && !centreDetail.empty()) centreDetail.back() = detail;
        } else {
            b = { text, label, id, ImGui::GetTime() };
            if (!detail.empty()) { centreDetail.push_back(detail); while (centreDetail.size() > 5) centreDetail.pop_front(); }
        }
    }

    static uint64_t StartFlyingText(const std::string& text, const std::optional<ScreenAnchor>& anchor,
        const std::string& hitType, const std::optional<WorldPoint>& worldOrigin, bool publication) {
        if (!menu::frameAdvantageHints.master || fdOnlineBlocked) return 0;
        const uint64_t id = NextVisualId();
        if (!menu::frameAdvantageHints.enabled) {
            return id;
        }

        const auto display = ImGui::GetIO().DisplaySize;
        if (display.x <= 0 || display.y <= 0) return 0;
        const bool locked = publication ? worldOrigin.has_value() : menu::frameAdvantageHints.lockToWorld;
        const bool spatial = publication || locked || menu::frameAdvantageHints.startPositionMode == 1;
        ImVec2 startPosition(display.x * 0.5f, display.y * 0.5f);
        int randomNumX = 0, randomNumY = 0;
        if (!spatial) {
            srand(static_cast<unsigned int>(time(0)));
            const int range = std::max(1, static_cast<int>(display.y * 0.2f));
            randomNumX = static_cast<int>((rand() % range) - range * 0.5f);
            randomNumY = static_cast<int>((rand() % range) - range * 0.5f);
            startPosition.x += randomNumX;
            startPosition.y += randomNumY;
        }
        else if (anchor) {
            const ImVec2 projected(startPosition.x + anchor->horizontal * display.x * 0.5f,
                startPosition.y - anchor->vertical * display.y * 0.5f);
            if (std::isfinite(projected.x) && std::isfinite(projected.y) &&
                projected.x >= 0 && projected.x <= display.x &&
                projected.y >= 0 && projected.y <= display.y) {
                startPosition = projected;
            }
        }
        if (menu::frameAdvantageHints.debugInfo) {
            console::AddLog(std::format("AddFlyingText startPosition {} {} randomNum {} {}", startPosition.x, startPosition.y, randomNumX, randomNumY));
        }
        ImColor color = text.empty() ? ImColor(255, 255, 255) : getColor(text);
        flyingTexts.push_back({
            id,
            text,
            startPosition,
            spatial,
            1.0f, // ��������� ������������
            menu::frameAdvantageHints.flySpeed, // �������� ��������
            1.05f, // ���������
            menu::frameAdvantageHints.fontSize,
            color,
            menu::frameAdvantageHints.fontShadow ? 1.5f : 0.0f, // ������� �������
            ImColor(0, 0, 0, 255) // ���� �������
            });
        flyingTexts.back().worldLocked = locked;
        { auto& ft = flyingTexts.back(); ft.legacy = menu::frameAdvantageHints.legacyFade; ft.holdS = menu::frameAdvantageHints.holdSeconds; ft.fadeS = (std::max)(0.05f, menu::frameAdvantageHints.fadeSeconds); ft.startY = ft.position.y; }
        flyingTexts.back().outlineThickness = menu::frameAdvantageHints.fontShadow
            ? menu::frameAdvantageHints.outlineThickness : 0.0f;
        const auto& outlineRgb = menu::frameAdvantageHints.outlineColor;
        flyingTexts.back().outlineColor = ImColor(outlineRgb[0], outlineRgb[1], outlineRgb[2], 1.0f);
        if (locked && worldOrigin && worldOrigin->valid()) flyingTexts.back().worldOrigin = worldOrigin;
        for (int i = 0; i < 5; ++i) {
            if (hitType == HitRingSettings::types[i] || (i == 2 && hitType == "MID_UNBLOCKABLE")) {
                flyingTexts.back().ringType = i;
                break;
            }
        }
        return id;
    }

    uint64_t AddFlyingText(const std::string& text, const std::optional<ScreenAnchor>& anchor,
        const std::string& hitType, const std::optional<WorldPoint>& worldOrigin, int side, const std::string& label, const std::string& detail) {
        const uint64_t id = StartFlyingText(text, anchor, hitType, worldOrigin, false);
        FeedCentre(side, id, 0, text, label, detail);
        return id;
    }

    uint64_t AddPublishedFlyingText(const std::string& text, const std::optional<ScreenAnchor>& anchor,
        const std::optional<WorldPoint>& origin, int side, uint64_t oldId, const std::string& label, const std::string& detail) {
        const uint64_t id = (anchor && origin && std::abs(anchor->horizontal) <= 1 && std::abs(anchor->vertical) <= 1)
            ? StartFlyingText(text, anchor, "", origin, true) : StartFlyingText(text, std::nullopt, "", std::nullopt, true);
        FeedCentre(side, id, oldId, text, label, detail);
        return id;
    }

    uint64_t UpdateFlyingText(uint64_t id, const std::string& value,
        const std::optional<ScreenAnchor>& anchor, const std::optional<WorldPoint>& origin,
        int side, const std::string& label, const std::string& detail) {
        if (!id) return 0;
        if (!menu::frameAdvantageHints.master || fdOnlineBlocked) return id;
        const bool numeric = !value.empty() && value != "JGL" && value != "KND";
        for (auto it = flyingTexts.begin(); it != flyingTexts.end(); ++it) {
            if (it->id != id) continue;
            const auto display = ImGui::GetIO().DisplaySize;
            bool onScreen = it->position.x >= 0 && it->position.x <= display.x &&
                it->position.y >= 0 && it->position.y <= display.y;
            // Without a camera sample, keep the last known screen position.
            if (it->worldLocked && it->worldOrigin && currentCamera) {
                auto point = *it->worldOrigin;
                point.y += it->worldRise;
                auto projected = currentCamera->project(point);
                onScreen = projected && std::abs(projected->horizontal) <= 1 && std::abs(projected->vertical) <= 1;
            }
            constexpr float minReadableAlpha = 0.25f;
            if (numeric && (!onScreen || it->alpha < minReadableAlpha)) {
                flyingTexts.erase(it);
                break;
            }
            // The original look lives a fixed number of frames. The new engine starts a visual as an empty ring and the number arrives later,
            // so by then the life of the original look could be spent: the life starts again when the number first shows up.
            if (it->legacy && numeric && it->text.empty()) { it->alpha = 1.0f; it->speed = menu::frameAdvantageHints.flySpeed; it->worldRise = 0.0f; it->startY = it->position.y; }
            it->text = value;
            it->color = getColor(value);
            it->color.Value.w = it->alpha;
            FeedCentre(side, id, id, value, label, detail);
            return id;
        }
        // Expired or no longer readable. Start at the current fighter midpoint,
        // not at the original impact; a correction is not a second hit ring.
        if (numeric) return AddPublishedFlyingText(value, anchor, origin, side, id, label, detail);
        FeedCentre(side, id, id, value, label, detail);
        return id;
    }

    void DrawTextWithOutline(ImDrawList* drawList, ImFont* font, const FlyingText& text) {
        if (text.text.empty() || text.text == "JGL" || text.text == "KND") return;
        ImVec4 outline = text.outlineColor.Value;
        outline.w = text.alpha;
        if (const float bold = menu::frameAdvantageHints.boldness; bold > 0.01f && !menu::frameAdvantageHints.legacyFade) {   // heavier strokes: the number is drawn again a hair to each side
            const float o = bold * text.fontSize * 0.012f; ImVec4 col = text.color.Value; col.w = text.alpha;
            for (const ImVec2 d : { ImVec2(-o, 0), ImVec2(o, 0), ImVec2(0, -o * 0.6f), ImVec2(0, o * 0.6f) })
                msdftext::AddText(text.text, ImVec2(text.position.x + d.x, text.position.y + d.y), text.fontSize, text.centered, col, outline, text.outlineThickness);
        }
        if (msdftext::AddText(text.text, text.position, text.fontSize, text.centered,
            text.color.Value, outline, text.outlineThickness)) return;
        const ImVec2 textSize = font->CalcTextSizeA(text.fontSize, FLT_MAX, 0.0f, text.text.c_str());
        ImVec2 position = text.position;
        if (text.centered) {
            position.x -= textSize.x * 0.5f;
            position.y -= textSize.y * 0.5f;
        }
        if (text.outlineThickness > 0.0f) {
            const float outlineFontSize = text.fontSize + text.outlineThickness * 2.0f;
            ImVec2 outlineTextSize = font->CalcTextSizeA(outlineFontSize, FLT_MAX, 0.0f, text.text.c_str());
            ImVec2 outlinePos = ImVec2(
                position.x - (outlineTextSize.x - textSize.x) * 0.5f,
                position.y - (outlineTextSize.y - textSize.y) * 0.5f
            );

            ImColor outlineColor = text.outlineColor;
            outlineColor.Value.w = text.alpha; // ��������� ������������

            drawList->AddText(font, outlineFontSize, outlinePos, outlineColor, text.text.c_str());
        }

        // �������� �����
        drawList->AddText(font, text.fontSize, position, text.color, text.text.c_str());
    }

    void UpdateAndDraw(ImGuiIO& io, ImFont* font) {
        ImDrawList* drawList = ImGui::GetWindowDrawList();

        // ��������� � ������ ��� �������� ������
        for (auto it = flyingTexts.begin(); it != flyingTexts.end(); ) {
            auto& text = *it;

            // ��������� ��������� � ������������
            bool visible = true;
            float rise = 0.0f;
            const float k60 = (std::min)((std::max)(io.DeltaTime * 60.0f, 0.25f), 4.0f);   // the original look counts frames: scaled so it lasts the same time at 60, 144 or 240 fps
            if (text.legacy) text.speed *= std::pow(text.acceleration, k60);
            else {   // the newer looks: time-based (the same on a 60 or a 240 fps screen), stays readable first, then rises faster as it fades
                text.age += (std::min)(io.DeltaTime, 0.1f);
                const float total = (std::max)(0.1f, text.holdS + text.fadeS), p = (std::min)(text.age / total, 1.0f), k = 3.27f;
                rise = 508.0f * text.speed * (std::exp(k * p) - 1.0f) / (std::exp(k) - 1.0f);
            }
            if (text.worldLocked && text.worldOrigin) {
                if (text.legacy) text.worldRise += text.speed * k60; else text.worldRise = rise;
                WorldPoint point = *text.worldOrigin;
                point.y += text.worldRise; // Tekken world Y is vertical (game units).
                const auto anchor = currentCamera ? currentCamera->project(point) : std::nullopt;
                visible = anchor && std::abs(anchor->horizontal) <= 1.0f && std::abs(anchor->vertical) <= 1.0f;
                if (visible) {
                    text.position = ImVec2((1.0f + anchor->horizontal) * io.DisplaySize.x * 0.5f,
                        (1.0f - anchor->vertical) * io.DisplaySize.y * 0.5f);
                }
            }
            else {
                // TEST/missing world data uses the ordinary screen-space flight.
                if (text.legacy) text.position.y -= text.speed * k60; else text.position.y = text.startY - rise;
            }
            if (text.legacy) text.alpha -= menu::frameAdvantageHints.fadeSpeed * k60;
            else text.alpha = text.age < text.holdS ? 1.0f : 1.0f - (text.age - text.holdS) / text.fadeS;
            text.color.Value.w = (std::max)(0.0f, text.alpha);

            const auto& ring = menu::frameAdvantageHints.hitRing;
            if (visible && ring.enabled && text.ringType >= 0 && text.alpha > 0.0f) {
                const ImVec2 size = text.text.empty() ? ImVec2(text.fontSize, text.fontSize) :
                    font->CalcTextSizeA(text.fontSize, FLT_MAX, 0.0f, text.text.c_str());
                ImVec2 center = text.position;
                if (!text.centered) {
                    center.x += size.x * 0.5f;
                    center.y += size.y * 0.5f;
                }
                const float progress = std::clamp(1.0f - text.alpha, 0.0f, 1.0f);
                const float radius = std::sqrt(size.x * size.x + size.y * size.y) * 0.5f
                    + text.fontSize * (0.1f + progress * 0.75f);
                const auto& rgb = ring.colors[text.ringType];
                drawList->AddCircle(center, radius, ImColor(rgb[0], rgb[1], rgb[2], text.alpha),
                    0, ring.thickness);
            }

            // ������ ����� � ��������
            if (visible && text.alpha > 0.0f) DrawTextWithOutline(drawList, font, text);

            // ������� ����� ���� �� ���� ��������� ����������
            if (text.alpha <= 0.0f) {
                it = flyingTexts.erase(it);
            }
            else {
                ++it;
            }
        }
    }


    // The big numbers below the life bars: one box per side with the frame advantage of that side's latest move and, under it, the height of the attack.
    // Optional detail list between the two boxes (the boxes then move apart by themselves). Colours default to the colours of the flying numbers.
    static std::vector<std::string> SplitBar(const std::string& s) { std::vector<std::string> v; size_t a = 0; for (;;) { const size_t b = s.find('|', a); v.push_back(s.substr(a, b == std::string::npos ? b : b - a)); if (b == std::string::npos) break; a = b + 1; } return v; }
    void DrawCentre(ImGuiIO& io, ImFont* font) {
        auto& h = menu::frameAdvantageHints;
        if (!h.master || fdOnlineBlocked || io.DisplaySize.y <= 0) return;
        const double now = ImGui::GetTime();
        const unsigned long long tick = GetTickCount64();
        const bool real = h.centre && fdInFight;
        const bool pv = !fdInFight && (tick < fdPreviewUntil || h.previewKeep || (menu::isOpen && h.centre && fdPageOpen));   // a sample: the 10 s button, "keep the preview on", or the menu is open with the numbers switched on; a real fight replaces it
        if (!real && !pv) return;
        struct Item { std::string fa, label; float a = 0; } it[2];
        bool any = false;
        if (real) {
            for (int i = 0; i < 2; ++i) {
                const auto& b = centreBox[i]; float a = 0.0f;
                if (b.born >= 0.0 && !b.fa.empty()) { const double age = now - b.born; if (h.cBoxMode >= 1 || age < h.cHold) a = 1.0f; else if (age < h.cHold + 0.6) a = static_cast<float>(1.0 - (age - h.cHold) / 0.6); }
                if (a > 0.0f) { it[i] = { b.fa, b.label, a }; any = true; }
                else if (h.cFromStart) { it[i] = { "-", "", 0.55f }; }
            }
            if (!any && !h.cFromStart) return;
            if (!any && h.cFromStart) any = true;
        }
        std::vector<std::vector<std::string>> rows;
        if (h.cDetail) for (const auto& d : centreDetail) rows.push_back(SplitBar(d));
        if (!any) {   // a sample: the place, size and colours can be chosen with it
            it[0] = { "+8", "HIGH", 1.0f }; it[1] = { "-12", "MID", 1.0f };
            if (h.cDetail) rows = { { "p1 #1562", "REINA", "HIGH", "15", "BLOCK", "+8" }, { "p2 #1566", "KAZUYA", "MID", "17", "HIT", "-12" }, { "p1 #1570", "REINA", "LOW", "13", "BLOCK", "-4" } };
        }
        ImFont* f = (h.cFont >= 1 && h.cFont <= 4 && menu::chatExtraFonts[h.cFont - 1]) ? menu::chatExtraFonts[h.cFont - 1] : font;
        if (!f) f = ImGui::GetFont();
        const float s = (std::clamp)(h.cscale, 0.3f, 4.0f) * io.DisplaySize.y / 1080.0f;
        const float bw = 130 * s, bh = 76 * s, lw = 100 * s, lh = 26 * s;
        // the detail list: columns, widths from the text
        static const char* const kHead[6] = { "move", "character", "type", "startup", "state", "frames" };
        float colW[6] = {0, 0, 0, 0, 0, 0}; const float tfs = 15 * s, rowH = tfs + 4 * s, colGap = 12 * s;
        int nCols = 0; bool useCol[6]; for (int c = 0; c < 6; ++c) { useCol[c] = (h.cCols >> c) & 1; if (useCol[c]) ++nCols; }
        float tableW = 0.0f, tableH = 0.0f;
        if (h.cDetail && nCols > 0 && !rows.empty()) {
            for (int c = 0; c < 6; ++c) if (useCol[c]) { colW[c] = f->CalcTextSizeA(tfs, FLT_MAX, 0.0f, kHead[c]).x; for (const auto& r : rows) if (c < (int)r.size()) colW[c] = (std::max)(colW[c], f->CalcTextSizeA(tfs, FLT_MAX, 0.0f, r[c].c_str()).x); tableW += colW[c] + colGap; }
            tableW += 12 * s; tableH = rowH * (rows.size() + 1) + 10 * s;
        }
        const float gap = tableW > 0 ? tableW + 24 * s : 30 * s, total = bw * 2 + gap;
        const float x0 = h.cx * io.DisplaySize.x - total * 0.5f, y0 = h.cy * io.DisplaySize.y;
        const ImVec2 rmin(x0, y0), rmax(x0 + total, y0 + (std::max)(bh + lh + 2 * s, tableH));
        bool hover = false;
        if (h.cDrag && menu::isOpen) {   // drag with the left mouse button (only while the menu is open)
            const ImVec2 m = io.MousePos; hover = m.x >= rmin.x && m.x <= rmax.x && m.y >= rmin.y && m.y <= rmax.y;
            if (!centreDragging && hover && ImGui::IsMouseClicked(0) && !io.WantCaptureMouse) centreDragging = true;
            if (centreDragging) {
                if (ImGui::IsMouseDown(0)) { h.cx = (std::clamp)(h.cx + io.MouseDelta.x / io.DisplaySize.x, 0.05f, 0.95f); h.cy = (std::clamp)(h.cy + io.MouseDelta.y / io.DisplaySize.y, 0.02f, 0.95f); }
                else { centreDragging = false; menu::SaveAllSettings(); }
            }
        }
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const auto col = [&](const float* c, float a) { return IM_COL32(int(c[0] * 255), int(c[1] * 255), int(c[2] * 255), int((std::clamp)(a, 0.0f, 1.0f) * 255)); };
        const auto ic = [&](ImColor c, float a) { return IM_COL32(int(c.Value.x * 255), int(c.Value.y * 255), int(c.Value.z * 255), int((std::clamp)(a, 0.0f, 1.0f) * 255)); };
        for (int i = 0; i < 2; ++i) {
            if (it[i].a <= 0.0f) continue;
            const float x = x0 + i * (bw + gap), a = it[i].a;
            std::string lab = it[i].label; for (char& c : lab) if (c == '_') c = ' ';
            ImU32 numCol = col(h.cText, a), labCol = col(h.cText, a), edge = col(h.cLabelFill, a);
            if (h.cSame) {   // like the flying numbers: the number takes the colour of its value, the label the colour of its hit ring
                numCol = ic(getColor(it[i].fa), a); edge = numCol;
                int ring = -1; for (int r = 0; r < 5; ++r) if (lab == HitRingSettings::types[r]) ring = r;
                labCol = ring >= 0 ? col(h.hitRing.colors[ring], a) : col(h.cText, a);
            }
            dl->AddRectFilled(ImVec2(x, y0), ImVec2(x + bw, y0 + bh), col(h.cFill, h.cBg * a), 3 * s);
            dl->AddRect(ImVec2(x, y0), ImVec2(x + bw, y0 + bh), (h.cSame ? (edge & 0x00FFFFFF) | (ImU32(150 * a) << 24) : edge), 3 * s, 0, 2 * s);
            const float nfs = 56 * s; const ImVec2 ns = f->CalcTextSizeA(nfs, FLT_MAX, 0.0f, it[i].fa.c_str());
            const ImVec2 np(x + (bw - ns.x) * 0.5f, y0 + (bh - ns.y) * 0.5f);
            dl->AddText(f, nfs, ImVec2(np.x + 1.5f * s, np.y + 1.5f * s), IM_COL32(0, 0, 0, int(160 * a)), it[i].fa.c_str());
            dl->AddText(f, nfs, np, numCol, it[i].fa.c_str());
            if (!lab.empty()) {
                const float lx = x + (bw - lw) * 0.5f, ly = y0 + bh + 2 * s;
                dl->AddRectFilled(ImVec2(lx, ly), ImVec2(lx + lw, ly + lh), col(h.cLabelFill, h.cBg * a), 3 * s);
                float lfs = 17 * s; ImVec2 ls = f->CalcTextSizeA(lfs, FLT_MAX, 0.0f, lab.c_str());
                if (ls.x > lw - 6 * s) { lfs *= (lw - 6 * s) / ls.x; ls = f->CalcTextSizeA(lfs, FLT_MAX, 0.0f, lab.c_str()); }
                dl->AddText(f, lfs, ImVec2(lx + (lw - ls.x) * 0.5f, ly + (lh - ls.y) * 0.5f), labCol, lab.c_str());
            }
        }
        if (tableW > 0.0f) {   // the detail list between the two boxes
            const float tx = x0 + bw + 12 * s;
            dl->AddRectFilled(ImVec2(tx, y0), ImVec2(tx + tableW, y0 + tableH), IM_COL32(6, 12, 22, int(210 * (std::min)(1.0f, h.cBg + 0.1f))), 3 * s);
            float cx0 = tx + 8 * s;
            for (int c = 0; c < 6; ++c) if (useCol[c]) { dl->AddText(f, tfs, ImVec2(cx0, y0 + 4 * s), IM_COL32(150, 200, 255, 230), kHead[c]); cx0 += colW[c] + colGap; }
            float ty = y0 + 4 * s + rowH;
            for (const auto& r : rows) {
                cx0 = tx + 8 * s;
                for (int c = 0; c < 6; ++c) if (useCol[c]) {
                    const std::string& v = c < (int)r.size() ? r[c] : std::string();
                    const ImU32 cc = (c == 5 && !v.empty()) ? ic(getColor(v), 1.0f) : col(h.cText, 1.0f);
                    dl->AddText(f, tfs, ImVec2(cx0, ty), cc, v.c_str()); cx0 += colW[c] + colGap;
                }
                ty += rowH;
            }
        }
        if (hover || centreDragging) dl->AddRect(ImVec2(rmin.x - 4, rmin.y - 4), ImVec2(rmax.x + 4, rmax.y + 4), IM_COL32(255, 255, 255, 200), 4.0f, 0, 2.0f);
    }

    void Init(ImGuiIO& io, ImFont* font, bool hideCombatHints) {
        msdftext::BeginFrame();
        if (hideCombatHints) {
            flyingTexts.clear();
            centreBox[0] = CentreBox(); centreBox[1] = CentreBox(); centreDetail.clear();
            ClearThrowTimelines();
            return;
        }
        screenSize = io.DisplaySize;
        fontSize = menu::frameAdvantageHints.fontSize;

        // ��������� ���� �������
        ImGui::SetNextWindowPos(ImVec2(0, 0), ImGuiCond_Always);
        ImGui::SetNextWindowSize(io.DisplaySize, ImGuiCond_Always);
        ImGui::Begin("Overlay", nullptr,
            ImGuiWindowFlags_NoTitleBar |
            ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoScrollbar |
            ImGuiWindowFlags_NoSavedSettings |
            ImGuiWindowFlags_NoInputs |
            ImGuiWindowFlags_NoBackground);

        // ��������� � ������ ��� ������
        UpdateAndDraw(io, font);
        DrawCentre(io, font);
        DrawThrowTimelines(io, font);

        ImGui::End();
    }
}
