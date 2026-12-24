#pragma once
// The mod's own emoji set: every picture is drawn from simple shapes (circles, triangles, lines) at any size.
// Nothing is loaded from a file, so there is nothing to copy, nothing to go missing, and no cost beyond a few shapes per picture.
#include "imgui/imgui.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace emoji {

constexpr int kCount = 64;   // 30 first, 34 added in v0.68_252
struct Info { const char* name; const char* group; };
static const Info kInfo[kCount] = {
    {"Smile", "Faces"}, {"Grin", "Faces"}, {"Laughing", "Faces"}, {"Wink", "Faces"}, {"Cool", "Faces"}, {"Heart eyes", "Faces"}, {"Angry", "Faces"}, {"Shocked", "Faces"},
    {"Sad", "Faces"}, {"Crying", "Faces"}, {"Sleepy", "Faces"}, {"Dizzy", "Faces"}, {"Devil", "Faces"}, {"Skull", "Faces"}, {"Ghost", "Faces"},
    {"Heart", "Symbols"}, {"Broken heart", "Symbols"}, {"Star", "Symbols"}, {"Fire", "Symbols"}, {"Lightning", "Symbols"}, {"Sparkle", "Symbols"}, {"Crown", "Symbols"},
    {"Cat", "Animals"}, {"Dog", "Animals"}, {"Bear", "Animals"}, {"Panda", "Animals"}, {"Frog", "Animals"}, {"Pig", "Animals"}, {"Chick", "Animals"}, {"Fox", "Animals"},
    {"Tongue out", "More faces"}, {"Kiss", "More faces"}, {"Nerd", "More faces"}, {"Nervous sweat", "More faces"}, {"Sick", "More faces"}, {"Freezing", "More faces"}, {"Hot", "More faces"}, {"Smirk", "More faces"}, {"Grimace", "More faces"}, {"Robot", "More faces"}, {"Alien", "More faces"}, {"Clown", "More faces"},
    {"Gem", "More symbols"}, {"Check mark", "More symbols"}, {"Cross", "More symbols"}, {"Exclamation", "More symbols"}, {"Question", "More symbols"}, {"Bomb", "More symbols"}, {"Sun", "More symbols"}, {"Cloud", "More symbols"}, {"Snowflake", "More symbols"}, {"Water drop", "More symbols"}, {"Music note", "More symbols"}, {"Target", "More symbols"}, {"Shield", "More symbols"}, {"Trophy", "More symbols"},
    {"Rabbit", "More animals"}, {"Mouse", "More animals"}, {"Monkey", "More animals"}, {"Lion", "More animals"}, {"Owl", "More animals"}, {"Penguin", "More animals"}, {"Bee", "More animals"}, {"Tiger", "More animals"} };
static const uint64_t kAllMask = kCount >= 64 ? ~0ull : ((1ull << kCount) - 1);
static const uint64_t kOldMask = (1ull << 30) - 1;   // the first 30 pictures (the ones saved before v0.68_252)
static inline bool IsFace(int i) { return i >= 0 && i < kCount && std::strstr(kInfo[i].group, "aces") != nullptr; }   // "Faces" and "More faces"
static inline uint64_t FaceMask() { uint64_t m = 0; for (int i = 0; i < kCount; ++i) if (IsFace(i)) m |= 1ull << i; return m; }

static inline ImU32 Col(int r, int g, int b, float a) { return IM_COL32(r, g, b, static_cast<int>(std::clamp(a, 0.0f, 1.0f) * 255.0f)); }

static inline void Heart(ImDrawList* d, ImVec2 c, float r, ImU32 col) {   // two round tops and a point
    d->AddCircleFilled(ImVec2(c.x - 0.5f * r, c.y - 0.25f * r), 0.5f * r, col, 20);
    d->AddCircleFilled(ImVec2(c.x + 0.5f * r, c.y - 0.25f * r), 0.5f * r, col, 20);
    d->AddTriangleFilled(ImVec2(c.x - 0.97f * r, c.y - 0.05f * r), ImVec2(c.x + 0.97f * r, c.y - 0.05f * r), ImVec2(c.x, c.y + 0.95f * r), col);
    d->AddTriangleFilled(ImVec2(c.x - 0.6f * r, c.y - 0.5f * r), ImVec2(c.x + 0.6f * r, c.y - 0.5f * r), ImVec2(c.x, c.y + 0.3f * r), col);
}
static inline void Star5(ImDrawList* d, ImVec2 c, float r, ImU32 col) {   // a five-point star from one pentagon and five triangles
    ImVec2 o[5], in[5];
    for (int i = 0; i < 5; ++i) { const float a = -1.5707963f + i * 1.2566371f, b = a + 0.6283185f; o[i] = ImVec2(c.x + std::cos(a) * r, c.y + std::sin(a) * r); in[i] = ImVec2(c.x + std::cos(b) * r * 0.42f, c.y + std::sin(b) * r * 0.42f); }
    ImVec2 pent[5]; for (int i = 0; i < 5; ++i) pent[i] = in[(i + 4) % 5];
    d->AddConvexPolyFilled(pent, 5, col);
    for (int i = 0; i < 5; ++i) d->AddTriangleFilled(in[(i + 4) % 5], in[i], o[i], col);
}

// c = middle, r = radius (half the size), a = opacity 0..1
static inline void Draw(ImDrawList* d, int id, ImVec2 c, float r, float a) {
    if (!d || id < 0 || id >= kCount || r < 1.0f || a <= 0.0f) return;
    const auto P = [&](float x, float y) { return ImVec2(c.x + x * r, c.y + y * r); };
    const auto dot = [&](float x, float y, float rr, ImU32 col) { d->AddCircleFilled(P(x, y), rr * r, col, 16); };
    const auto arc = [&](float x, float y, float rad, float a0, float a1, ImU32 col, float th) { d->PathArcTo(P(x, y), rad * r, a0, a1, 14); d->PathStroke(col, 0, th * r); };
    const auto line = [&](float x0, float y0, float x1, float y1, ImU32 col, float th) { d->AddLine(P(x0, y0), P(x1, y1), col, th * r); };
    const ImU32 dark = Col(70, 45, 20, a), white = Col(255, 255, 255, a), black = Col(25, 25, 30, a);
    const auto face = [&](int fr, int fg, int fb, int er, int eg, int eb) { d->AddCircleFilled(c, r, Col(fr, fg, fb, a), 32); d->AddCircle(c, r * 0.97f, Col(er, eg, eb, a), 32, (std::max)(1.0f, r * 0.07f)); };
    const auto eyes = [&]() { dot(-0.36f, -0.2f, 0.11f, dark); dot(0.36f, -0.2f, 0.11f, dark); };
    const auto smile = [&](float w) { arc(0.0f, 0.02f, w, 0.25f * 3.14159f, 0.75f * 3.14159f, dark, 0.09f); };
    const auto frown = [&]() { arc(0.0f, 0.78f, 0.45f, 1.2f * 3.14159f, 1.8f * 3.14159f, dark, 0.09f); };
    constexpr float PI = 3.14159265f;
    switch (id) {
    case 0: face(255, 204, 60, 205, 145, 25); eyes(); smile(0.55f); break;
    case 1: face(255, 204, 60, 205, 145, 25); eyes(); d->PathArcTo(P(0.0f, 0.1f), 0.58f * r, 0.0f, PI, 14); d->PathFillConvex(Col(120, 30, 30, a)); d->AddRectFilled(P(-0.5f, 0.1f), P(0.5f, 0.25f), white, 0.0f); break;
    case 2: face(255, 204, 60, 205, 145, 25); arc(-0.36f, -0.12f, 0.15f, 1.05f * PI, 1.95f * PI, dark, 0.09f); arc(0.36f, -0.12f, 0.15f, 1.05f * PI, 1.95f * PI, dark, 0.09f);
            d->PathArcTo(P(0.0f, 0.1f), 0.58f * r, 0.0f, PI, 14); d->PathFillConvex(Col(120, 30, 30, a)); dot(-0.72f, 0.12f, 0.1f, Col(80, 170, 255, a)); dot(0.72f, 0.12f, 0.1f, Col(80, 170, 255, a)); break;
    case 3: face(255, 204, 60, 205, 145, 25); dot(-0.36f, -0.2f, 0.11f, dark); line(0.2f, -0.2f, 0.52f, -0.2f, dark, 0.1f); smile(0.55f); break;
    case 4: face(255, 204, 60, 205, 145, 25); d->AddRectFilled(P(-0.7f, -0.38f), P(-0.06f, -0.02f), black, r * 0.12f); d->AddRectFilled(P(0.06f, -0.38f), P(0.7f, -0.02f), black, r * 0.12f); line(-0.06f, -0.25f, 0.06f, -0.25f, black, 0.08f); smile(0.5f); break;
    case 5: face(255, 204, 60, 205, 145, 25); Heart(d, P(-0.38f, -0.2f), r * 0.28f, Col(230, 40, 70, a)); Heart(d, P(0.38f, -0.2f), r * 0.28f, Col(230, 40, 70, a)); smile(0.5f); break;
    case 6: face(255, 120, 70, 190, 60, 30); dot(-0.34f, -0.1f, 0.1f, dark); dot(0.34f, -0.1f, 0.1f, dark); line(-0.6f, -0.45f, -0.15f, -0.25f, dark, 0.1f); line(0.6f, -0.45f, 0.15f, -0.25f, dark, 0.1f); frown(); break;
    case 7: face(255, 204, 60, 205, 145, 25); dot(-0.36f, -0.2f, 0.2f, white); dot(0.36f, -0.2f, 0.2f, white); dot(-0.36f, -0.2f, 0.09f, black); dot(0.36f, -0.2f, 0.09f, black); d->AddEllipseFilled(P(0.0f, 0.5f), ImVec2(0.16f * r, 0.22f * r), Col(120, 30, 30, a)); break;
    case 8: face(255, 204, 60, 205, 145, 25); eyes(); line(-0.6f, -0.4f, -0.15f, -0.5f, dark, 0.08f); line(0.6f, -0.4f, 0.15f, -0.5f, dark, 0.08f); frown(); break;
    case 9: face(255, 204, 60, 205, 145, 25); eyes(); frown(); line(-0.36f, -0.05f, -0.42f, 0.5f, Col(80, 170, 255, a), 0.13f); line(0.36f, -0.05f, 0.42f, 0.5f, Col(80, 170, 255, a), 0.13f); break;
    case 10: face(255, 204, 60, 205, 145, 25); arc(-0.36f, -0.28f, 0.16f, 0.1f * PI, 0.9f * PI, dark, 0.09f); arc(0.36f, -0.28f, 0.16f, 0.1f * PI, 0.9f * PI, dark, 0.09f); dot(0.0f, 0.5f, 0.1f, dark);
            line(0.5f, -0.75f, 0.85f, -0.75f, dark, 0.07f); line(0.85f, -0.75f, 0.5f, -0.45f, dark, 0.07f); line(0.5f, -0.45f, 0.85f, -0.45f, dark, 0.07f); break;
    case 11: face(255, 204, 60, 205, 145, 25); for (int s = -1; s <= 1; s += 2) { line(s * 0.36f - 0.14f, -0.34f, s * 0.36f + 0.14f, -0.06f, dark, 0.08f); line(s * 0.36f + 0.14f, -0.34f, s * 0.36f - 0.14f, -0.06f, dark, 0.08f); }
            for (int k = 0; k < 4; ++k) line(-0.4f + k * 0.27f, k % 2 ? 0.5f : 0.38f, -0.4f + (k + 1) * 0.27f, k % 2 ? 0.38f : 0.5f, dark, 0.08f); break;
    case 12: face(170, 90, 210, 110, 50, 150); d->AddTriangleFilled(P(-0.85f, -0.45f), P(-0.8f, -1.2f), P(-0.3f, -0.85f), Col(220, 40, 60, a)); d->AddTriangleFilled(P(0.85f, -0.45f), P(0.8f, -1.2f), P(0.3f, -0.85f), Col(220, 40, 60, a));
            dot(-0.34f, -0.1f, 0.1f, black); dot(0.34f, -0.1f, 0.1f, black); line(-0.6f, -0.35f, -0.15f, -0.2f, black, 0.09f); line(0.6f, -0.35f, 0.15f, -0.2f, black, 0.09f); arc(0.0f, 0.02f, 0.55f, 0.2f * PI, 0.8f * PI, black, 0.1f); break;
    case 13: d->AddCircleFilled(P(0.0f, -0.1f), 0.8f * r, Col(235, 235, 225, a), 28); d->AddRectFilled(P(-0.45f, 0.4f), P(0.45f, 0.95f), Col(235, 235, 225, a), r * 0.1f);
            dot(-0.32f, -0.1f, 0.2f, black); dot(0.32f, -0.1f, 0.2f, black); d->AddTriangleFilled(P(0.0f, 0.12f), P(-0.1f, 0.32f), P(0.1f, 0.32f), black);
            for (int k = -1; k <= 1; ++k) line(k * 0.22f, 0.58f, k * 0.22f, 0.92f, black, 0.05f); break;
    case 14: d->AddCircleFilled(P(0.0f, -0.15f), 0.8f * r, Col(240, 245, 255, a), 28); d->AddRectFilled(P(-0.8f, -0.15f), P(0.8f, 0.7f), Col(240, 245, 255, a));
            for (int k = 0; k < 4; ++k) d->AddTriangleFilled(P(-0.8f + k * 0.4f, 0.65f), P(-0.4f + k * 0.4f, 0.65f), P(-0.6f + k * 0.4f, 0.98f), Col(240, 245, 255, a));
            dot(-0.3f, -0.2f, 0.12f, black); dot(0.3f, -0.2f, 0.12f, black); d->AddEllipseFilled(P(0.0f, 0.25f), ImVec2(0.1f * r, 0.15f * r), black); break;
    case 15: Heart(d, c, r * 0.95f, Col(235, 45, 75, a)); dot(-0.45f, -0.45f, 0.12f, Col(255, 255, 255, a * 0.6f)); break;
    case 16: Heart(d, c, r * 0.95f, Col(235, 45, 75, a)); { const float xs[] = {0.0f, -0.18f, 0.12f, -0.14f, 0.1f}; const float ys[] = {-0.65f, -0.3f, 0.0f, 0.35f, 0.9f}; for (int k = 0; k < 4; ++k) line(xs[k], ys[k], xs[k + 1], ys[k + 1], white, 0.1f); } break;
    case 17: Star5(d, c, r, Col(255, 205, 40, a)); break;
    case 18: dot(0.0f, 0.3f, 0.62f, Col(255, 110, 20, a)); d->AddTriangleFilled(P(-0.58f, 0.15f), P(0.58f, 0.15f), P(0.05f, -0.98f), Col(255, 110, 20, a)); dot(0.0f, 0.45f, 0.38f, Col(255, 205, 50, a)); d->AddTriangleFilled(P(-0.34f, 0.38f), P(0.34f, 0.38f), P(0.0f, -0.35f), Col(255, 205, 50, a)); break;
    case 19: d->AddQuadFilled(P(0.1f, -1.0f), P(-0.55f, 0.1f), P(-0.05f, 0.1f), P(0.4f, -1.0f), Col(255, 215, 40, a)); d->AddQuadFilled(P(-0.05f, 0.0f), P(0.5f, 0.0f), P(0.1f, 0.2f), P(-0.4f, 0.2f), Col(255, 215, 40, a)); d->AddTriangleFilled(P(0.5f, 0.0f), P(-0.2f, 1.0f), P(-0.1f, 0.1f), Col(255, 215, 40, a)); break;
    case 20: d->AddQuadFilled(P(0.0f, -1.0f), P(0.2f, 0.0f), P(0.0f, 1.0f), P(-0.2f, 0.0f), Col(255, 240, 120, a)); d->AddQuadFilled(P(-1.0f, 0.0f), P(0.0f, -0.2f), P(1.0f, 0.0f), P(0.0f, 0.2f), Col(255, 240, 120, a));
            d->AddQuadFilled(P(0.6f, -0.95f), P(0.68f, -0.7f), P(0.6f, -0.45f), P(0.52f, -0.7f), Col(255, 255, 200, a)); break;
    case 21: d->AddRectFilled(P(-0.8f, 0.1f), P(0.8f, 0.7f), Col(255, 200, 40, a), r * 0.05f); d->AddTriangleFilled(P(-0.8f, 0.2f), P(-0.8f, -0.7f), P(-0.3f, 0.2f), Col(255, 200, 40, a)); d->AddTriangleFilled(P(-0.35f, 0.2f), P(0.0f, -0.9f), P(0.35f, 0.2f), Col(255, 200, 40, a)); d->AddTriangleFilled(P(0.3f, 0.2f), P(0.8f, -0.7f), P(0.8f, 0.2f), Col(255, 200, 40, a));
            dot(-0.8f, -0.7f, 0.09f, Col(230, 60, 80, a)); dot(0.0f, -0.9f, 0.09f, Col(230, 60, 80, a)); dot(0.8f, -0.7f, 0.09f, Col(230, 60, 80, a)); break;
    case 22: face(250, 170, 70, 190, 110, 30); d->AddTriangleFilled(P(-0.9f, -0.2f), P(-0.7f, -1.0f), P(-0.2f, -0.7f), Col(250, 170, 70, a)); d->AddTriangleFilled(P(0.9f, -0.2f), P(0.7f, -1.0f), P(0.2f, -0.7f), Col(250, 170, 70, a));
            eyes(); d->AddTriangleFilled(P(-0.1f, 0.12f), P(0.1f, 0.12f), P(0.0f, 0.26f), Col(240, 110, 130, a)); line(-0.5f, 0.2f, -0.95f, 0.12f, dark, 0.04f); line(-0.5f, 0.3f, -0.95f, 0.38f, dark, 0.04f); line(0.5f, 0.2f, 0.95f, 0.12f, dark, 0.04f); line(0.5f, 0.3f, 0.95f, 0.38f, dark, 0.04f); break;
    case 23: d->AddEllipseFilled(P(-0.85f, 0.0f), ImVec2(0.28f * r, 0.55f * r), Col(120, 75, 40, a), 0.3f); d->AddEllipseFilled(P(0.85f, 0.0f), ImVec2(0.28f * r, 0.55f * r), Col(120, 75, 40, a), -0.3f);
            face(205, 150, 95, 140, 90, 50); dot(0.0f, 0.3f, 0.36f, Col(240, 215, 180, a)); eyes(); dot(0.0f, 0.18f, 0.13f, black); break;
    case 24: dot(-0.7f, -0.7f, 0.3f, Col(140, 90, 55, a)); dot(0.7f, -0.7f, 0.3f, Col(140, 90, 55, a)); face(160, 105, 65, 110, 70, 40); dot(0.0f, 0.3f, 0.36f, Col(235, 205, 165, a)); eyes(); dot(0.0f, 0.2f, 0.12f, black); break;
    case 25: dot(-0.7f, -0.7f, 0.3f, black); dot(0.7f, -0.7f, 0.3f, black); face(250, 250, 250, 150, 150, 150); dot(-0.38f, -0.15f, 0.22f, black); dot(0.38f, -0.15f, 0.22f, black); dot(-0.38f, -0.18f, 0.08f, white); dot(0.38f, -0.18f, 0.08f, white); dot(0.0f, 0.25f, 0.13f, black); break;
    case 26: dot(-0.5f, -0.75f, 0.3f, Col(110, 190, 70, a)); dot(0.5f, -0.75f, 0.3f, Col(110, 190, 70, a)); face(110, 190, 70, 60, 130, 40); dot(-0.5f, -0.75f, 0.16f, white); dot(0.5f, -0.75f, 0.16f, white); dot(-0.5f, -0.75f, 0.08f, black); dot(0.5f, -0.75f, 0.08f, black); arc(0.0f, -0.05f, 0.65f, 0.15f * PI, 0.85f * PI, Col(40, 90, 30, a), 0.09f); break;
    case 27: d->AddTriangleFilled(P(-0.9f, -0.2f), P(-0.7f, -0.95f), P(-0.2f, -0.7f), Col(245, 150, 170, a)); d->AddTriangleFilled(P(0.9f, -0.2f), P(0.7f, -0.95f), P(0.2f, -0.7f), Col(245, 150, 170, a)); face(250, 175, 190, 200, 110, 130);
            eyes(); d->AddEllipseFilled(P(0.0f, 0.3f), ImVec2(0.34f * r, 0.26f * r), Col(235, 130, 155, a)); dot(-0.11f, 0.3f, 0.06f, dark); dot(0.11f, 0.3f, 0.06f, dark); break;
    case 28: face(255, 225, 70, 220, 170, 20); eyes(); d->AddTriangleFilled(P(-0.17f, 0.1f), P(0.17f, 0.1f), P(0.0f, 0.4f), Col(255, 130, 30, a)); d->AddTriangleFilled(P(-0.1f, -0.95f), P(0.1f, -0.95f), P(0.0f, -0.6f), Col(255, 200, 40, a)); break;
    case 29: d->AddTriangleFilled(P(-0.95f, -0.1f), P(-0.7f, -1.0f), P(-0.15f, -0.7f), Col(240, 120, 40, a)); d->AddTriangleFilled(P(0.95f, -0.1f), P(0.7f, -1.0f), P(0.15f, -0.7f), Col(240, 120, 40, a)); face(245, 135, 50, 190, 90, 20);
            d->AddTriangleFilled(P(-0.97f, 0.1f), P(0.0f, 0.95f), P(-0.15f, 0.1f), Col(255, 245, 235, a)); d->AddTriangleFilled(P(0.97f, 0.1f), P(0.0f, 0.95f), P(0.15f, 0.1f), Col(255, 245, 235, a)); eyes(); dot(0.0f, 0.72f, 0.1f, black); break;

    // ---- v0.68_252: 34 more pictures ----
    case 30: face(255, 204, 60, 205, 145, 25); d->AddRectFilled(P(-0.2f, 0.3f), P(0.2f, 0.8f), Col(235, 90, 110, a), r * 0.2f); smile(0.55f); line(0.0f, 0.45f, 0.0f, 0.7f, Col(190, 60, 80, a), 0.04f); eyes(); break;
    case 31: face(255, 204, 60, 205, 145, 25); arc(-0.36f, -0.12f, 0.15f, 1.05f * PI, 1.95f * PI, dark, 0.09f); arc(0.36f, -0.12f, 0.15f, 1.05f * PI, 1.95f * PI, dark, 0.09f); Heart(d, P(0.12f, 0.42f), r * 0.2f, Col(230, 40, 70, a)); break;
    case 32: face(255, 204, 60, 205, 145, 25); d->AddCircle(P(-0.36f, -0.2f), 0.3f * r, black, 24, (std::max)(1.0f, r * 0.08f)); d->AddCircle(P(0.36f, -0.2f), 0.3f * r, black, 24, (std::max)(1.0f, r * 0.08f)); line(-0.06f, -0.2f, 0.06f, -0.2f, black, 0.08f); dot(-0.36f, -0.2f, 0.08f, dark); dot(0.36f, -0.2f, 0.08f, dark); smile(0.45f); break;
    case 33: face(255, 204, 60, 205, 145, 25); eyes(); line(-0.3f, 0.5f, 0.3f, 0.5f, dark, 0.09f); dot(0.72f, -0.5f, 0.14f, Col(80, 170, 255, a)); d->AddTriangleFilled(P(0.58f, -0.54f), P(0.86f, -0.54f), P(0.72f, -0.9f), Col(80, 170, 255, a)); break;
    case 34: face(150, 205, 90, 90, 140, 40); eyes(); for (int k = 0; k < 4; ++k) line(-0.4f + k * 0.27f, k % 2 ? 0.5f : 0.38f, -0.4f + (k + 1) * 0.27f, k % 2 ? 0.38f : 0.5f, dark, 0.08f); line(-0.6f, -0.45f, -0.15f, -0.38f, dark, 0.07f); line(0.6f, -0.45f, 0.15f, -0.38f, dark, 0.07f); break;
    case 35: face(150, 210, 255, 70, 130, 200); eyes(); d->AddRectFilled(P(-0.42f, 0.3f), P(0.42f, 0.6f), white, r * 0.06f); d->AddRect(P(-0.42f, 0.3f), P(0.42f, 0.6f), dark, r * 0.06f, 0, (std::max)(1.0f, r * 0.05f)); for (int k = -1; k <= 1; ++k) line(k * 0.21f, 0.3f, k * 0.21f, 0.6f, dark, 0.04f); line(-0.8f, -0.8f, -0.6f, -0.6f, white, 0.06f); line(0.8f, -0.8f, 0.6f, -0.6f, white, 0.06f); break;
    case 36: face(255, 100, 70, 190, 40, 30); arc(-0.36f, -0.15f, 0.15f, 1.05f * PI, 1.95f * PI, dark, 0.09f); arc(0.36f, -0.15f, 0.15f, 1.05f * PI, 1.95f * PI, dark, 0.09f); d->AddEllipseFilled(P(0.0f, 0.4f), ImVec2(0.3f * r, 0.3f * r), Col(120, 30, 30, a)); d->AddRectFilled(P(-0.12f, 0.45f), P(0.12f, 0.85f), Col(235, 90, 110, a), r * 0.1f); dot(0.75f, -0.45f, 0.12f, Col(80, 170, 255, a)); break;
    case 37: face(255, 204, 60, 205, 145, 25); eyes(); line(-0.35f, 0.45f, 0.3f, 0.4f, dark, 0.09f); line(0.3f, 0.4f, 0.5f, 0.28f, dark, 0.09f); line(0.1f, -0.55f, 0.55f, -0.45f, dark, 0.08f); break;
    case 38: face(255, 204, 60, 205, 145, 25); eyes(); d->AddRectFilled(P(-0.5f, 0.3f), P(0.5f, 0.62f), white, r * 0.08f); d->AddRect(P(-0.5f, 0.3f), P(0.5f, 0.62f), dark, r * 0.08f, 0, (std::max)(1.0f, r * 0.05f)); for (int k = -1; k <= 1; ++k) line(k * 0.25f, 0.3f, k * 0.25f, 0.62f, dark, 0.04f); line(-0.5f, 0.46f, 0.5f, 0.46f, dark, 0.04f); break;
    case 39: d->AddRectFilled(P(-0.85f, -0.7f), P(0.85f, 0.85f), Col(170, 180, 195, a), r * 0.2f); line(0.0f, -0.7f, 0.0f, -1.0f, Col(120, 125, 140, a), 0.08f); dot(0.0f, -1.0f, 0.1f, Col(230, 60, 60, a)); dot(-0.38f, -0.15f, 0.24f, black); dot(0.38f, -0.15f, 0.24f, black); dot(-0.38f, -0.15f, 0.17f, Col(80, 220, 255, a)); dot(0.38f, -0.15f, 0.17f, Col(80, 220, 255, a)); d->AddRectFilled(P(-0.45f, 0.35f), P(0.45f, 0.65f), black, r * 0.05f); for (int k = -1; k <= 1; ++k) line(k * 0.2f, 0.35f, k * 0.2f, 0.65f, Col(170, 180, 195, a), 0.04f); break;
    case 40: d->AddEllipseFilled(c, ImVec2(0.82f * r, 1.0f * r), Col(120, 220, 120, a)); d->AddEllipseFilled(P(-0.38f, -0.1f), ImVec2(0.27f * r, 0.17f * r), black, 0.5f); d->AddEllipseFilled(P(0.38f, -0.1f), ImVec2(0.27f * r, 0.17f * r), black, -0.5f); line(-0.2f, 0.55f, 0.2f, 0.55f, Col(40, 120, 50, a), 0.07f); dot(-0.06f, 0.3f, 0.03f, Col(40, 120, 50, a)); dot(0.06f, 0.3f, 0.03f, Col(40, 120, 50, a)); break;
    case 41: dot(-0.85f, -0.15f, 0.3f, Col(240, 90, 40, a)); dot(0.85f, -0.15f, 0.3f, Col(240, 90, 40, a)); dot(-0.6f, -0.7f, 0.25f, Col(240, 90, 40, a)); dot(0.6f, -0.7f, 0.25f, Col(240, 90, 40, a)); face(250, 245, 240, 170, 160, 150); dot(0.0f, 0.1f, 0.2f, Col(230, 40, 50, a)); eyes(); d->PathArcTo(P(0.0f, 0.18f), 0.62f * r, 0.15f * PI, 0.85f * PI, 14); d->PathStroke(Col(230, 40, 50, a), 0, 0.12f * r); break;
    case 42: { const ImVec2 g[5] = {P(-0.9f, -0.25f), P(-0.5f, -0.85f), P(0.5f, -0.85f), P(0.9f, -0.25f), P(0.0f, 0.95f)}; d->AddConvexPolyFilled(g, 5, Col(80, 190, 255, a)); line(-0.9f, -0.25f, 0.9f, -0.25f, Col(220, 245, 255, a), 0.05f); line(-0.5f, -0.85f, -0.25f, -0.25f, Col(220, 245, 255, a), 0.05f); line(0.5f, -0.85f, 0.25f, -0.25f, Col(220, 245, 255, a), 0.05f); line(-0.25f, -0.25f, 0.0f, 0.95f, Col(220, 245, 255, a), 0.05f); line(0.25f, -0.25f, 0.0f, 0.95f, Col(220, 245, 255, a), 0.05f); } break;
    case 43: d->AddCircleFilled(c, r, Col(60, 190, 90, a), 32); line(-0.45f, 0.0f, -0.1f, 0.38f, white, 0.22f); line(-0.1f, 0.38f, 0.5f, -0.32f, white, 0.22f); break;
    case 44: d->AddCircleFilled(c, r, Col(225, 60, 60, a), 32); line(-0.4f, -0.4f, 0.4f, 0.4f, white, 0.22f); line(0.4f, -0.4f, -0.4f, 0.4f, white, 0.22f); break;
    case 45: d->AddRectFilled(P(-0.17f, -0.95f), P(0.17f, 0.25f), Col(230, 60, 60, a), r * 0.15f); dot(0.0f, 0.62f, 0.2f, Col(230, 60, 60, a)); break;
    case 46: arc(0.0f, -0.4f, 0.42f, 1.05f * PI, 2.3f * PI, Col(130, 90, 220, a), 0.2f); line(0.25f, -0.06f, 0.0f, 0.2f, Col(130, 90, 220, a), 0.2f); line(0.0f, 0.2f, 0.0f, 0.32f, Col(130, 90, 220, a), 0.2f); dot(0.0f, 0.75f, 0.15f, Col(130, 90, 220, a)); break;
    case 47: dot(-0.1f, 0.2f, 0.7f, Col(40, 40, 50, a)); dot(-0.35f, -0.02f, 0.14f, Col(255, 255, 255, a * 0.45f)); line(0.3f, -0.35f, 0.6f, -0.7f, Col(150, 130, 100, a), 0.1f); dot(0.68f, -0.8f, 0.16f, Col(255, 150, 30, a)); dot(0.68f, -0.8f, 0.07f, Col(255, 240, 120, a)); break;
    case 48: for (int k = 0; k < 8; ++k) { const float an = k * PI / 4.0f; line(std::cos(an) * 0.68f, std::sin(an) * 0.68f, std::cos(an) * 0.98f, std::sin(an) * 0.98f, Col(255, 190, 40, a), 0.13f); } dot(0.0f, 0.0f, 0.55f, Col(255, 200, 50, a)); break;
    case 49: dot(-0.45f, 0.2f, 0.4f, Col(235, 240, 250, a)); dot(0.0f, -0.1f, 0.5f, Col(235, 240, 250, a)); dot(0.5f, 0.15f, 0.42f, Col(235, 240, 250, a)); d->AddRectFilled(P(-0.45f, 0.1f), P(0.5f, 0.57f), Col(235, 240, 250, a)); break;
    case 50: for (int k = 0; k < 3; ++k) { const float an = k * PI / 3.0f; line(-std::cos(an) * 0.95f, -std::sin(an) * 0.95f, std::cos(an) * 0.95f, std::sin(an) * 0.95f, Col(140, 210, 255, a), 0.1f); } dot(0.0f, 0.0f, 0.16f, Col(220, 245, 255, a)); break;
    case 51: dot(0.0f, 0.3f, 0.6f, Col(60, 150, 240, a)); d->AddTriangleFilled(P(-0.55f, 0.15f), P(0.55f, 0.15f), P(0.0f, -0.95f), Col(60, 150, 240, a)); dot(-0.22f, 0.4f, 0.12f, Col(255, 255, 255, a * 0.5f)); break;
    case 52: dot(-0.3f, 0.6f, 0.28f, Col(150, 90, 230, a)); line(-0.05f, 0.55f, -0.05f, -0.8f, Col(150, 90, 230, a), 0.14f); d->AddQuadFilled(P(-0.05f, -0.85f), P(0.65f, -0.55f), P(0.65f, -0.2f), P(-0.05f, -0.5f), Col(150, 90, 230, a)); break;
    case 53: d->AddCircleFilled(c, r, Col(225, 60, 60, a), 32); d->AddCircleFilled(c, 0.75f * r, white, 28); d->AddCircleFilled(c, 0.5f * r, Col(225, 60, 60, a), 24); d->AddCircleFilled(c, 0.25f * r, white, 20); break;
    case 54: { const ImVec2 g[5] = {P(-0.75f, -0.85f), P(0.75f, -0.85f), P(0.75f, 0.1f), P(0.0f, 0.95f), P(-0.75f, 0.1f)}; d->AddConvexPolyFilled(g, 5, Col(70, 110, 220, a)); const ImVec2 h[5] = {P(-0.6f, -0.7f), P(0.6f, -0.7f), P(0.6f, 0.05f), P(0.0f, 0.78f), P(-0.6f, 0.05f)}; d->AddConvexPolyFilled(h, 5, Col(95, 140, 245, a)); Star5(d, P(0.0f, -0.05f), r * 0.38f, white); } break;
    case 55: d->AddQuadFilled(P(-0.6f, -0.85f), P(0.6f, -0.85f), P(0.32f, 0.2f), P(-0.32f, 0.2f), Col(255, 200, 40, a)); arc(-0.62f, -0.5f, 0.28f, 0.5f * PI, 1.5f * PI, Col(255, 200, 40, a), 0.1f); arc(0.62f, -0.5f, 0.28f, 1.5f * PI, 2.5f * PI, Col(255, 200, 40, a), 0.1f); d->AddRectFilled(P(-0.1f, 0.2f), P(0.1f, 0.62f), Col(235, 170, 30, a)); d->AddRectFilled(P(-0.45f, 0.62f), P(0.45f, 0.88f), Col(235, 170, 30, a), r * 0.05f); break;
    case 56: d->AddEllipseFilled(P(-0.4f, -0.85f), ImVec2(0.17f * r, 0.5f * r), Col(245, 245, 245, a)); d->AddEllipseFilled(P(0.4f, -0.85f), ImVec2(0.17f * r, 0.5f * r), Col(245, 245, 245, a)); d->AddEllipseFilled(P(-0.4f, -0.85f), ImVec2(0.08f * r, 0.36f * r), Col(245, 170, 190, a)); d->AddEllipseFilled(P(0.4f, -0.85f), ImVec2(0.08f * r, 0.36f * r), Col(245, 170, 190, a)); d->AddCircleFilled(P(0.0f, 0.15f), 0.85f * r, Col(245, 245, 245, a), 28); d->AddCircle(P(0.0f, 0.15f), 0.83f * r, Col(190, 190, 195, a), 28, (std::max)(1.0f, r * 0.04f)); dot(-0.34f, 0.0f, 0.1f, dark); dot(0.34f, 0.0f, 0.1f, dark); dot(0.0f, 0.3f, 0.1f, Col(240, 120, 150, a)); line(0.0f, 0.4f, 0.0f, 0.5f, dark, 0.04f); break;
    case 57: dot(-0.7f, -0.65f, 0.38f, Col(165, 165, 175, a)); dot(0.7f, -0.65f, 0.38f, Col(165, 165, 175, a)); dot(-0.7f, -0.65f, 0.22f, Col(245, 170, 190, a)); dot(0.7f, -0.65f, 0.22f, Col(245, 170, 190, a)); face(185, 185, 195, 120, 120, 135); eyes(); dot(0.0f, 0.25f, 0.12f, Col(240, 120, 150, a)); line(-0.45f, 0.3f, -0.95f, 0.22f, dark, 0.03f); line(0.45f, 0.3f, 0.95f, 0.22f, dark, 0.03f); break;
    case 58: dot(-0.9f, 0.0f, 0.28f, Col(130, 85, 50, a)); dot(0.9f, 0.0f, 0.28f, Col(130, 85, 50, a)); face(150, 100, 60, 100, 65, 35); d->AddEllipseFilled(P(0.0f, 0.3f), ImVec2(0.6f * r, 0.5f * r), Col(235, 205, 160, a)); d->AddEllipseFilled(P(-0.22f, -0.25f), ImVec2(0.2f * r, 0.2f * r), Col(235, 205, 160, a)); d->AddEllipseFilled(P(0.22f, -0.25f), ImVec2(0.2f * r, 0.2f * r), Col(235, 205, 160, a)); dot(-0.22f, -0.25f, 0.07f, black); dot(0.22f, -0.25f, 0.07f, black); dot(-0.08f, 0.2f, 0.04f, dark); dot(0.08f, 0.2f, 0.04f, dark); arc(0.0f, 0.2f, 0.35f, 0.2f * PI, 0.8f * PI, dark, 0.06f); break;
    case 59: dot(0.0f, 0.0f, 1.0f, Col(190, 110, 40, a)); for (int k = 0; k < 10; ++k) { const float an = k * PI / 5.0f; dot(std::cos(an) * 0.88f, std::sin(an) * 0.88f, 0.17f, Col(165, 90, 30, a)); } dot(0.0f, 0.05f, 0.66f, Col(250, 200, 100, a)); dot(-0.55f, -0.65f, 0.16f, Col(250, 200, 100, a)); dot(0.55f, -0.65f, 0.16f, Col(250, 200, 100, a)); dot(-0.26f, -0.12f, 0.08f, dark); dot(0.26f, -0.12f, 0.08f, dark); d->AddTriangleFilled(P(-0.12f, 0.12f), P(0.12f, 0.12f), P(0.0f, 0.28f), black); arc(0.0f, 0.22f, 0.22f, 0.15f * PI, 0.85f * PI, dark, 0.05f); break;
    case 60: d->AddTriangleFilled(P(-0.85f, -0.35f), P(-0.7f, -1.0f), P(-0.2f, -0.7f), Col(140, 95, 55, a)); d->AddTriangleFilled(P(0.85f, -0.35f), P(0.7f, -1.0f), P(0.2f, -0.7f), Col(140, 95, 55, a)); face(150, 105, 65, 100, 70, 40); dot(-0.38f, -0.15f, 0.3f, Col(255, 235, 190, a)); dot(0.38f, -0.15f, 0.3f, Col(255, 235, 190, a)); dot(-0.38f, -0.15f, 0.16f, black); dot(0.38f, -0.15f, 0.16f, black); dot(-0.34f, -0.2f, 0.05f, white); dot(0.42f, -0.2f, 0.05f, white); d->AddTriangleFilled(P(-0.12f, 0.2f), P(0.12f, 0.2f), P(0.0f, 0.5f), Col(255, 160, 40, a)); break;
    case 61: d->AddEllipseFilled(c, ImVec2(0.85f * r, 1.0f * r), Col(40, 50, 70, a)); d->AddEllipseFilled(P(0.0f, 0.25f), ImVec2(0.58f * r, 0.7f * r), Col(250, 250, 250, a)); dot(-0.28f, -0.3f, 0.15f, white); dot(0.28f, -0.3f, 0.15f, white); dot(-0.28f, -0.3f, 0.07f, black); dot(0.28f, -0.3f, 0.07f, black); d->AddTriangleFilled(P(-0.17f, -0.05f), P(0.17f, -0.05f), P(0.0f, 0.18f), Col(255, 150, 30, a)); break;
    case 62: d->AddEllipseFilled(P(-0.2f, -0.6f), ImVec2(0.25f * r, 0.42f * r), Col(200, 230, 255, a * 0.9f), 0.4f); d->AddEllipseFilled(P(0.25f, -0.62f), ImVec2(0.25f * r, 0.42f * r), Col(200, 230, 255, a * 0.9f), -0.4f); d->AddEllipseFilled(c, ImVec2(0.85f * r, 0.58f * r), Col(255, 210, 50, a)); for (int k = 0; k < 3; ++k) line(-0.2f + k * 0.34f, -0.42f, -0.2f + k * 0.34f, 0.42f, black, 0.14f); d->AddTriangleFilled(P(0.8f, -0.1f), P(0.8f, 0.1f), P(1.0f, 0.0f), black); dot(-0.62f, -0.08f, 0.08f, black); break;
    case 63: d->AddTriangleFilled(P(-0.95f, -0.1f), P(-0.7f, -1.0f), P(-0.15f, -0.7f), Col(245, 150, 40, a)); d->AddTriangleFilled(P(0.95f, -0.1f), P(0.7f, -1.0f), P(0.15f, -0.7f), Col(245, 150, 40, a)); face(250, 160, 50, 190, 100, 20); d->AddEllipseFilled(P(0.0f, 0.4f), ImVec2(0.45f * r, 0.35f * r), Col(255, 245, 230, a)); eyes(); dot(0.0f, 0.2f, 0.1f, Col(235, 120, 140, a)); line(-0.15f, -0.9f, -0.1f, -0.55f, black, 0.08f); line(0.15f, -0.9f, 0.1f, -0.55f, black, 0.08f); line(-0.97f, 0.0f, -0.62f, 0.05f, black, 0.08f); line(0.97f, 0.0f, 0.62f, 0.05f, black, 0.08f); line(-0.95f, 0.3f, -0.62f, 0.28f, black, 0.08f); line(0.95f, 0.3f, 0.62f, 0.28f, black, 0.08f); break;
    default: break;
    }
}

}  // namespace emoji
