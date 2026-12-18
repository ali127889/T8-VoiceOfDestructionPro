#pragma once
// Picture processing for the camera feature: crop / scale and the look effects. Plain C++ (no Windows calls), runs on the camera thread.
#include "CamShare.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace camproc {

struct Img { int w = 0, h = 0; std::vector<uint8_t> rgba; };

inline float AspectOf(int aspect) { return aspect == 1 ? 4.0f / 3.0f : aspect == 2 ? 1.0f : 16.0f / 9.0f; }
inline int WidthFor(int aspect, int h) { return (std::max)(2, static_cast<int>(std::lround(h * AspectOf(aspect))) & ~1); }

// Source: 32-bit pixels in memory order B,G,R,x. Centre-crops to the chosen shape and scales to outH rows.
inline void ScaleFromBgrx(const uint8_t* src, int sw, int sh, int pitch, bool bottomUp, int aspect, int outH, Img& out) {
    if (!src || sw < 2 || sh < 2 || outH < 2) { out = {}; return; }
    const float A = AspectOf(aspect);
    int cw = sw, ch = sh;
    if (static_cast<float>(sw) / sh > A) cw = (std::max)(2, static_cast<int>(sh * A)); else ch = (std::max)(2, static_cast<int>(sw / A));
    const int cx = (sw - cw) / 2, cy = (sh - ch) / 2;
    const int outW = WidthFor(aspect, outH);
    out.w = outW; out.h = outH; out.rgba.assign(static_cast<size_t>(outW) * outH * 4, 255);
    const int nx = (std::clamp)(static_cast<int>(std::ceil(static_cast<float>(cw) / outW)), 1, 3);
    const int ny = (std::clamp)(static_cast<int>(std::ceil(static_cast<float>(ch) / outH)), 1, 3);
    std::vector<int> xs(static_cast<size_t>(outW) * nx);
    for (int ox = 0; ox < outW; ++ox) for (int i = 0; i < nx; ++i)
        xs[static_cast<size_t>(ox) * nx + i] = cx + (std::min)(cw - 1, static_cast<int>((ox + (i + 0.5f) / nx) * cw / outW));
    for (int oy = 0; oy < outH; ++oy) {
        int rows[3];
        for (int j = 0; j < ny; ++j) {
            const int sy = cy + (std::min)(ch - 1, static_cast<int>((oy + (j + 0.5f) / ny) * ch / outH));
            rows[j] = bottomUp ? sh - 1 - sy : sy;
        }
        uint8_t* dst = out.rgba.data() + static_cast<size_t>(oy) * outW * 4;
        for (int ox = 0; ox < outW; ++ox, dst += 4) {
            int r = 0, g = 0, b = 0;
            for (int j = 0; j < ny; ++j) {
                const uint8_t* row = src + static_cast<size_t>(rows[j]) * pitch;
                for (int i = 0; i < nx; ++i) { const uint8_t* p = row + static_cast<size_t>(xs[static_cast<size_t>(ox) * nx + i]) * 4; b += p[0]; g += p[1]; r += p[2]; }
            }
            const int n = nx * ny;
            dst[0] = static_cast<uint8_t>(r / n); dst[1] = static_cast<uint8_t>(g / n); dst[2] = static_cast<uint8_t>(b / n);
        }
    }
}

// Smaller copy (for the picture that is sent): area average.
inline void Downscale(const Img& in, int outH, Img& out) {
    if (in.h <= outH || outH < 2) { out = in; return; }
    const int outW = (std::max)(2, static_cast<int>(std::lround(static_cast<float>(in.w) * outH / in.h)) & ~1);
    out.w = outW; out.h = outH; out.rgba.assign(static_cast<size_t>(outW) * outH * 4, 255);
    for (int oy = 0; oy < outH; ++oy) {
        const int y0 = oy * in.h / outH, y1 = (std::max)(y0 + 1, (oy + 1) * in.h / outH);
        for (int ox = 0; ox < outW; ++ox) {
            const int x0 = ox * in.w / outW, x1 = (std::max)(x0 + 1, (ox + 1) * in.w / outW);
            int r = 0, g = 0, b = 0, n = 0;
            for (int y = y0; y < y1; ++y) for (int x = x0; x < x1; ++x) {
                const uint8_t* p = in.rgba.data() + (static_cast<size_t>(y) * in.w + x) * 4; r += p[0]; g += p[1]; b += p[2]; ++n;
            }
            uint8_t* d = out.rgba.data() + (static_cast<size_t>(oy) * outW + ox) * 4;
            d[0] = static_cast<uint8_t>(r / n); d[1] = static_cast<uint8_t>(g / n); d[2] = static_cast<uint8_t>(b / n);
        }
    }
}

inline void BoxBlur(Img& img, int passes) {
    if (passes <= 0 || img.w < 3 || img.h < 3) return;
    std::vector<uint8_t> tmp(img.rgba.size());
    for (int pass = 0; pass < passes; ++pass) {
        for (int y = 0; y < img.h; ++y) for (int x = 0; x < img.w; ++x) {
            int sum[3] = {0, 0, 0}, n = 0;
            for (int dy = -1; dy <= 1; ++dy) for (int dx = -1; dx <= 1; ++dx) {
                const int xx = x + dx, yy = y + dy;
                if (xx < 0 || yy < 0 || xx >= img.w || yy >= img.h) continue;
                const uint8_t* p = img.rgba.data() + (static_cast<size_t>(yy) * img.w + xx) * 4;
                sum[0] += p[0]; sum[1] += p[1]; sum[2] += p[2]; ++n;
            }
            uint8_t* d = tmp.data() + (static_cast<size_t>(y) * img.w + x) * 4;
            d[0] = static_cast<uint8_t>(sum[0] / n); d[1] = static_cast<uint8_t>(sum[1] / n); d[2] = static_cast<uint8_t>(sum[2] / n); d[3] = 255;
        }
        img.rgba.swap(tmp);
    }
}

inline void Pixelate(Img& img, int level) {
    if (level <= 0) return;
    const int block = 2 + level * 3;   // 5 .. 26 pixels
    for (int by = 0; by < img.h; by += block) for (int bx = 0; bx < img.w; bx += block) {
        const int ex = (std::min)(img.w, bx + block), ey = (std::min)(img.h, by + block);
        int sum[3] = {0, 0, 0}, n = 0;
        for (int y = by; y < ey; ++y) for (int x = bx; x < ex; ++x) { const uint8_t* p = img.rgba.data() + (static_cast<size_t>(y) * img.w + x) * 4; sum[0] += p[0]; sum[1] += p[1]; sum[2] += p[2]; ++n; }
        for (int y = by; y < ey; ++y) for (int x = bx; x < ex; ++x) {
            uint8_t* p = img.rgba.data() + (static_cast<size_t>(y) * img.w + x) * 4;
            p[0] = static_cast<uint8_t>(sum[0] / n); p[1] = static_cast<uint8_t>(sum[1] / n); p[2] = static_cast<uint8_t>(sum[2] / n);
        }
    }
}

inline void Mirror(Img& img) {
    for (int y = 0; y < img.h; ++y) {
        uint8_t* row = img.rgba.data() + static_cast<size_t>(y) * img.w * 4;
        for (int x = 0; x < img.w / 2; ++x) std::swap_ranges(row + x * 4, row + x * 4 + 4, row + (img.w - 1 - x) * 4);
    }
}

// Colour grading + vignette. Order: blur, pixelate, brightness / contrast / saturation, posterize, tint, vignette, mirror.
inline void ApplyFx(Img& img, const VoiceChat::CamFx& fx, bool forceGrey = false) {
    if (img.w < 2 || img.h < 2) return;
    BoxBlur(img, fx.blur);
    Pixelate(img, fx.pixelate);
    const int sat = forceGrey ? 0 : fx.saturation;
    const bool grade = fx.brightness != 0 || fx.contrast != 100 || sat != 100 || fx.posterize >= 2 || fx.tintStrength > 0 || fx.vignette > 0;
    if (grade) {
        const float contrast = fx.contrast / 100.0f, satF = sat / 100.0f, tint = fx.tintStrength / 100.0f;
        const int bright = fx.brightness * 255 / 100;
        const int levels = fx.posterize >= 2 ? fx.posterize : 0;
        const float vig = fx.vignette / 100.0f, cx = img.w * 0.5f, cy = img.h * 0.5f;
        const float invR2 = 1.0f / (cx * cx + cy * cy);
        for (int y = 0; y < img.h; ++y) {
            uint8_t* p = img.rgba.data() + static_cast<size_t>(y) * img.w * 4;
            const float dy = y - cy;
            for (int x = 0; x < img.w; ++x, p += 4) {
                float r = p[0], g = p[1], b = p[2];
                const float grey = 0.299f * r + 0.587f * g + 0.114f * b;
                r = grey + (r - grey) * satF; g = grey + (g - grey) * satF; b = grey + (b - grey) * satF;
                r = (r - 128.0f) * contrast + 128.0f + bright; g = (g - 128.0f) * contrast + 128.0f + bright; b = (b - 128.0f) * contrast + 128.0f + bright;
                if (levels) { const float step = 255.0f / (levels - 1); r = std::round(r / step) * step; g = std::round(g / step) * step; b = std::round(b / step) * step; }
                if (tint > 0) {   // tint: multiply the grey picture by the colour, mixed by strength
                    const float lum = (0.299f * r + 0.587f * g + 0.114f * b) / 255.0f;
                    r = r + (fx.tint[0] * lum - r) * tint; g = g + (fx.tint[1] * lum - g) * tint; b = b + (fx.tint[2] * lum - b) * tint;
                }
                if (vig > 0) {
                    const float dx = x - cx, d = (dx * dx + dy * dy) * invR2;   // 0 centre .. 1 corner
                    const float t = (std::clamp)((d - 0.25f) / 0.75f, 0.0f, 1.0f);
                    const float k = 1.0f - vig * t * t * (3.0f - 2.0f * t) * 0.95f;
                    r *= k; g *= k; b *= k;
                }
                p[0] = static_cast<uint8_t>((std::clamp)(r, 0.0f, 255.0f)); p[1] = static_cast<uint8_t>((std::clamp)(g, 0.0f, 255.0f)); p[2] = static_cast<uint8_t>((std::clamp)(b, 0.0f, 255.0f));
            }
        }
    }
    if (fx.mirrorSent) Mirror(img);
}

inline void ToBgr24(const Img& img, std::vector<uint8_t>& out) {
    out.resize(static_cast<size_t>(img.w) * img.h * 3);
    for (size_t i = 0, n = static_cast<size_t>(img.w) * img.h; i < n; ++i) {
        out[i * 3] = img.rgba[i * 4 + 2]; out[i * 3 + 1] = img.rgba[i * 4 + 1]; out[i * 3 + 2] = img.rgba[i * 4];
    }
}

}  // namespace camproc
