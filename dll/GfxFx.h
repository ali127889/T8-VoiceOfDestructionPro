#pragma once
// Graphics chapter, render side (used only by d3d12hook.cpp).
// Once per frame, after the game has drawn its picture and BEFORE the overlay is drawn, Apply() copies the finished picture,
// optionally blurs a half-size copy of it (soft focus / clarity / glow), and draws it back through one pixel shader
// (zoom, mirror, CRT, colour, sharpen, grading, vignette, grain, scan lines, black bars, before / after split, ...).
// When asked, it also copies the result for a screenshot (PNG or JPG, optionally also to the clipboard).
// The overlay is drawn afterwards, so menus and windows are never filtered. Nothing in the game's memory is read or changed.
// When the effects are off (the default) and no screenshot is waiting, Apply() returns at once and the frame is exactly as before.
// Everything this file needs (its own descriptor heap, a small constant buffer ring, two half-size blur pictures, an optional 3D colour table)
// is created only when a feature that needs it is on. Supported screen formats: 8-bit and 10-bit (RGBA / BGRA / R10G10B10A2). HDR is left alone.
#include <d3d12.h>
#include <d3dcompiler.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <oleauto.h>
#include <algorithm>
#include <climits>
#include <cstring>
#include <cwchar>
#include <filesystem>
#include <string>
#include <system_error>
#include <thread>
#include <vector>
#include "GfxCore.h"

#pragma comment(lib, "d3dcompiler.lib")
#pragma comment(lib, "windowscodecs.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "oleaut32.lib")
#pragma comment(lib, "user32.lib")

namespace gfx {
using Microsoft::WRL::ComPtr;

inline const char* kShader = R"HLSL(
cbuffer C : register(b0) {
    float4 c0; float4 c1; float4 c2; float4 c3; float4 c4; float4 c5; float4 c6; float4 c7; float4 c8; float4 c9; float4 c10; float4 c11; float4 c12;
    float4 c13; float4 c14; float4 c15; float4 c16; float4 c17; float4 c18; float4 c19; float4 c20; float4 c21; float4 c22; float4 c23; float4 c24; float4 c25;
};
// c0 bright contrast sat gamma | c1 warm tint sharp vig | c2 vigSoft grain scan bars | c3 cbMode cbStr splitPos time | c4 w h 1/w 1/h
// c5 strength vibrance hue fade | c6 shadows highlights black white | c7 gainRGB toneMode | c8 toneStr chroma pixel poster | c9 outline vigShape | c10 duoA | c11 duoB | c12 vigCol
// c13 zoom panX panY mirror | c14 crtCurve crtMask crtGlow wobble | c15 flicker pulse monoAmt cbSim | c16 monoRGB cbSimStr | c17 gmAmt gmMid stAmt stBal
// c18 gmA.rgb dither | c19 gmB.rgb blurSoft | c20 gmC.rgb clarity | c21 stShadow.rgb glow | c22 stHigh.rgb glowThr | c23 lutAmt lutSize 0 hasBlur
// c24 blur direction xy, blur size | c25 1/srcW 1/srcH 1/outW 1/outH (blur passes)
Texture2D<float4> src : register(t0);
Texture2D<float4> blr : register(t1);
Texture3D<float4> lut : register(t2);
SamplerState smp : register(s0);
static const float kBayer[16] = {0.0, 8.0, 2.0, 10.0, 12.0, 4.0, 14.0, 6.0, 3.0, 11.0, 1.0, 9.0, 15.0, 7.0, 13.0, 5.0};
struct VSO { float4 pos : SV_Position; };
VSO VS(uint id : SV_VertexID) {
    VSO o; float2 t = float2((id << 1) & 2, id & 2);
    o.pos = float4(t * float2(2, -2) + float2(-1, 1), 0, 1); return o;
}
float3 Ld(int2 p) { p = clamp(p, int2(0, 0), int2(c4.xy) - 1); return src.Load(int3(p, 0)).rgb; }
float Lum(float3 c) { return dot(c, float3(0.2126, 0.7152, 0.0722)); }
float Hash(float2 p) { float3 q = frac(float3(p.x, p.y, p.x) * 0.1031); q += dot(q, q.yzx + 33.33); return frac((q.x + q.y) * q.z); }
float Bayer(int2 p) { return (kBayer[(p.y & 3) * 4 + (p.x & 3)] + 0.5) / 16.0; }
float4 PSBlur(VSO i) : SV_Target {   // one direction of a soft blur (9 taps, each between two pixels): first pass shrinks to half size, both read c25 for the pixel size
    float2 uv = i.pos.xy * c25.zw;
    float2 d = c24.xy * c25.zw * c24.z;
    float3 a = src.SampleLevel(smp, uv, 0).rgb * 0.2270270270;
    a += src.SampleLevel(smp, uv + d * 1.3846153846, 0).rgb * 0.3162162162;
    a += src.SampleLevel(smp, uv - d * 1.3846153846, 0).rgb * 0.3162162162;
    a += src.SampleLevel(smp, uv + d * 3.2307692308, 0).rgb * 0.0702702703;
    a += src.SampleLevel(smp, uv - d * 3.2307692308, 0).rgb * 0.0702702703;
    return float4(a, 1.0);
}
float4 PS(VSO i) : SV_Target {
    int2 p = int2(i.pos.xy);
    float3 orig = Ld(p);
    float2 uv = i.pos.xy * c4.zw;
    float splitX = c3.z * c4.x;
    bool before = (c3.z >= 0.0) && (i.pos.x < splitX);
    float3 c = orig;
    if (!before) {
        float2 q = i.pos.xy;
        if (c8.z >= 2.0) q = floor(q / c8.z) * c8.z + c8.z * 0.5;   // pixelate: every block shows its centre pixel
        float2 g = q * c4.zw;                                       // where to read the game picture (0..1); changed below by the shape effects
        bool geo = false;
        const float mm = c13.w;
        if (mm > 0.5) {   // mirror / flip
            if (abs(mm - 1.0) < 0.5 || abs(mm - 3.0) < 0.5) g.x = 1.0 - g.x;
            if (abs(mm - 2.0) < 0.5 || abs(mm - 3.0) < 0.5) g.y = 1.0 - g.y;
            if (abs(mm - 4.0) < 0.5 && g.x > 0.5) g.x = 1.0 - g.x;
            if (abs(mm - 5.0) < 0.5 && g.x < 0.5) g.x = 1.0 - g.x;
            geo = true;
        }
        if (c14.x > 0.0) {   // CRT screen curvature
            float2 cc = g * 2.0 - 1.0;
            cc *= 1.0 + c14.x * 0.3 * float2(cc.y * cc.y, cc.x * cc.x);
            g = cc * 0.5 + 0.5; geo = true;
        }
        if (c14.w > 0.0) {   // VHS wobble: rows shift sideways, a band of tracking error crawls down
            float w1 = sin(g.y * 30.0 + c3.w * 4.0) * 0.5 + sin(g.y * 7.0 - c3.w * 1.7) * 0.5;
            g.x += w1 * c14.w * 0.004;
            g.x += (Hash(float2(floor(q.y), floor(c3.w * 30.0))) - 0.5) * c14.w * 0.003;
            float tb = frac(c3.w * 0.15); float dd = abs(g.y - tb);
            if (dd < 0.03) g.x += (0.03 - dd) * c14.w * 1.5;
            geo = true;
        }
        if (c13.x > 1.001) {   // zoom / crop: pan moves the visible part around inside the picture
            g = (g - 0.5) / c13.x + 0.5 + c13.yz * 0.5 * (1.0 - 1.0 / c13.x);
            geo = true;
        }
        bool outside = geo && (g.x < 0.0 || g.x > 1.0 || g.y < 0.0 || g.y > 1.0);
        g = saturate(g);
        int2 bp = int2(floor(g * c4.xy));
        bp = clamp(bp, int2(0, 0), int2(c4.xy) - 1);
        if (!geo) bp = int2(floor(q));
        c = geo ? src.SampleLevel(smp, g, 0).rgb : Ld(bp);
        const float3 cref = geo ? c : orig;                          // the picture before any colour effect (what "strength" blends back to)
        float3 bl = float3(0, 0, 0);
        if (c23.w > 0.5) bl = blr.SampleLevel(smp, g, 0).rgb;       // soft copy of the picture for soft focus / clarity / glow
        if (c8.y > 0.0) {   // chromatic aberration: red and blue pulled apart, more towards the edges
            float2 o = (uv - 0.5) * c8.y * 0.015 * c4.xy;
            c.r = Ld(bp + int2(o)).r; c.b = Ld(bp - int2(o)).b;
        }
        if (c1.z > 0.0) {   // sharpen (contrast adaptive: flat areas stay clean, edges get crisper)
            float3 a = Ld(bp + int2(0, -1)), b = Ld(bp + int2(-1, 0)), d = Ld(bp + int2(1, 0)), e = Ld(bp + int2(0, 1));
            float3 mn = min(min(min(a, b), min(d, e)), c), mx = max(max(max(a, b), max(d, e)), c);
            float3 amp = sqrt(saturate(min(mn, 1.0 - mx) / max(mx, 0.0001)));
            float3 w = amp * lerp(-0.125, -0.2, c1.z);
            c = saturate((c + (a + b + d + e) * w) / (1.0 + 4.0 * w));
        }
        if (c3.x > 0.5) {   // colour-blind helper: shifts colours you may not tell apart into ones you can
            float3x3 M;
            if (c3.x < 1.5) M = float3x3(0.567, 0.433, 0.0, 0.558, 0.442, 0.0, 0.0, 0.242, 0.758);
            else if (c3.x < 2.5) M = float3x3(0.625, 0.375, 0.0, 0.7, 0.3, 0.0, 0.0, 0.3, 0.7);
            else M = float3x3(0.95, 0.05, 0.0, 0.0, 0.433, 0.567, 0.0, 0.475, 0.525);
            float3 err = c - mul(M, c);
            float3 sh = (c3.x < 2.5) ? float3(0.0, err.r * 0.7 + err.g, err.r * 0.7 + err.b) : float3(err.b * 0.7 + err.r, err.b * 0.7 + err.g, 0.0);
            c = saturate(c + sh * c3.y);
        }
        c = saturate((c - c6.z) / max(c6.w - c6.z, 0.05));                    // levels: black point / white point
        c *= 1.0 + c7.xyz * 0.5;                                              // red / green / blue balance
        float l0 = Lum(c);
        c += c6.x * 0.3 * (1.0 - l0) * (1.0 - l0) + c6.y * 0.3 * l0 * l0;     // shadows / highlights
        c += c5.w * 0.3 * (1.0 - saturate(c));                                // fade (lifted blacks)
        c += c0.x * 0.5;
        c = (c - 0.5) * c0.y + 0.5;
        c = lerp(Lum(c).xxx, c, c0.z);
        if (c5.y != 0.0) {  // vibrance: boosts dull colours more than strong ones
            float mxc = max(c.r, max(c.g, c.b)), mnc = min(c.r, min(c.g, c.b));
            c = lerp(Lum(c).xxx, c, 1.0 + c5.y * (1.0 - saturate(mxc - mnc)));
        }
        if (c5.z != 0.0) {  // hue shift: rotate the colours around the grey axis
            float cs = cos(c5.z), sn = sin(c5.z); float3 k = float3(0.57735, 0.57735, 0.57735);
            c = c * cs + cross(k, c) * sn + k * dot(k, c) * (1.0 - cs);
        }
        c = pow(max(c, 0.0), 1.0 / max(c0.w, 0.1));
        c.r += c1.x * 0.1; c.b -= c1.x * 0.1;
        c.g -= c1.y * 0.1; c.r += c1.y * 0.05; c.b += c1.y * 0.05;
        c = saturate(c);
        if (c23.x > 0.0) {   // colour table (.cube): the picture's colours are looked up in a 3D table
            float n = c23.y;
            float3 lc = lut.SampleLevel(smp, c * ((n - 1.0) / n) + 0.5 / n, 0).rgb;
            c = lerp(c, saturate(lc), c23.x);
        }
        if (c15.z > 0.0) {   // black and white with a channel mixer (like a coloured filter on a camera)
            float m = saturate(dot(c, c16.xyz));
            c = lerp(c, float3(m, m, m), c15.z);
        }
        if (c17.x > 0.0) {   // gradient map: dark / middle / bright colour picked by brightness
            float tl = saturate(Lum(c));
            float3 gm = (tl < c17.y) ? lerp(c18.rgb, c19.rgb, tl / max(c17.y, 0.001)) : lerp(c19.rgb, c20.rgb, (tl - c17.y) / max(1.0 - c17.y, 0.001));
            c = lerp(c, gm, c17.x);
        }
        if (c17.z > 0.0) {   // split toning: tint for the dark parts and another for the bright parts
            float tl = Lum(c); float pivot = clamp(0.5 + c17.w, 0.1, 0.9);
            float wS = saturate((pivot - tl) / pivot), wH = saturate((tl - pivot) / (1.0 - pivot));
            c += (c21.rgb - Lum(c21.rgb)) * wS * c17.z + (c22.rgb - Lum(c22.rgb)) * wH * c17.z;
            c = saturate(c);
        }
        if (c7.w > 0.5) {   // one-colour looks: sepia / duotone / negative
            float3 t;
            if (c7.w < 1.5) t = float3(dot(c, float3(0.393, 0.769, 0.189)), dot(c, float3(0.349, 0.686, 0.168)), dot(c, float3(0.272, 0.534, 0.131)));
            else if (c7.w < 2.5) t = lerp(c10.rgb, c11.rgb, saturate(Lum(c)));
            else t = 1.0 - c;
            c = lerp(c, saturate(t), c8.x);
        }
        if (c15.w > 0.5) {   // colour-blind SIMULATION: shows what the picture looks like with that kind of colour vision
            float3 s;
            if (c15.w < 1.5) s = float3(dot(c, float3(0.152286, 1.052583, -0.204868)), dot(c, float3(0.114503, 0.786281, 0.099216)), dot(c, float3(-0.003882, -0.048116, 1.051998)));
            else if (c15.w < 2.5) s = float3(dot(c, float3(0.367322, 0.860646, -0.227968)), dot(c, float3(0.280085, 0.672501, 0.047413)), dot(c, float3(-0.011820, 0.042940, 0.968881)));
            else if (c15.w < 3.5) s = float3(dot(c, float3(1.255528, -0.076749, -0.178779)), dot(c, float3(-0.078411, 0.930809, 0.147602)), dot(c, float3(0.004733, 0.691367, 0.303900)));
            else { float y = Lum(c); s = float3(y, y, y); }
            c = lerp(c, saturate(s), c16.w);
        }
        if (c8.w >= 2.0) {   // colour steps (posterize); with dither on, the steps get a dot pattern
            float n = c8.w - 1.0;
            if (c18.w > 0.0) c += (Bayer(p) - 0.5) * c18.w / n;
            c = floor(c * n + 0.5) / n;
        }
        if (c9.x > 0.0) {   // outline: darken where the brightness changes quickly
            float edge = abs(Lum(Ld(bp + int2(1, 0))) - Lum(Ld(bp + int2(-1, 0)))) + abs(Lum(Ld(bp + int2(0, 1))) - Lum(Ld(bp + int2(0, -1))));
            c *= 1.0 - saturate((edge - 0.05) * c9.x * 6.0);
        }
        if (c19.w > 0.0) c = lerp(c, bl, c19.w);                              // soft focus
        if (c20.w != 0.0) {   // clarity: local contrast (the difference between the picture and its soft copy), strongest in the mid-tones
            float mid = 1.0 - abs(2.0 * Lum(c) - 1.0) * 0.6;
            c += (cref - bl) * c20.w * 1.5 * mid;
        }
        if (c21.w > 0.0) {   // glow: the bright parts of the soft copy are added back on top (screen blend)
            float3 gl = max(bl - c22.w, 0.0) / max(1.0 - c22.w, 0.05);
            c = 1.0 - (1.0 - saturate(c)) * (1.0 - saturate(gl * c21.w * 1.2));
        }
        c = saturate(c);
        if (c15.x > 0.0) c *= 1.0 + (Hash(float2(floor(c3.w * 24.0), 7.0)) - 0.5) * c15.x * 0.25;   // film flicker
        if (c1.w > 0.0) {   // dark corners (any colour, round or screen-shaped), optionally pulsing
            float asp = (c9.y > 0.5) ? 1.0 : c4.x / c4.y;
            float d = length((uv - 0.5) * float2(asp, 1.0)) / length(float2(0.5 * asp, 0.5));
            float va = saturate(c1.w * (1.0 + c15.y * 0.6 * sin(c3.w * 2.5)));
            c = lerp(c, c12.rgb, va * smoothstep(0.85 - 0.6 * c2.x, 1.0, d));
        }
        if (c2.y > 0.0) c += (Hash(i.pos.xy + c3.w * 61.0) - 0.5) * c2.y * 0.3;
        if (c2.z > 0.0 && (p.y & 1) == 1) c *= 1.0 - c2.z * 0.45 * (1.0 - c14.z * saturate(Lum(c)));
        if (c14.y > 0.0) {   // phosphor dot mask: red, green and blue columns like a tube screen
            int mx = p.x % 3;
            float3 mk = (mx == 0) ? float3(1.0, 0.35, 0.35) : ((mx == 1) ? float3(0.35, 1.0, 0.35) : float3(0.35, 0.35, 1.0));
            c *= lerp(float3(1, 1, 1), mk * 1.35, c14.y);
        }
        if (c18.w > 0.0 && c8.w < 2.0) c += (Bayer(p) - 0.5) * c18.w * (4.0 / 255.0);   // dither: breaks up colour banding
        c = lerp(cref, saturate(c), c5.x);                                    // effect strength
        float bh = c2.w * c5.x;                                               // black bars grow in with the effect strength
        if (bh > 0.0 && (uv.y < bh || uv.y > 1.0 - bh)) c = float3(0, 0, 0);
        if (outside) c = float3(0, 0, 0);                                     // beyond the picture (curved screen corners, zoom pan edge)
    }
    if (c3.z >= 0.0 && abs(i.pos.x - splitX) < 1.0) c = float3(1, 1, 1);
    return float4(saturate(c), 1.0);
}
)HLSL";

inline constexpr UINT kHeapDescs = 12;      // own shader-visible heap: [0..2] first blur pass, [3..5] second blur pass, [6..8] and [9..11] the main pass (two sets, swapped when its contents change)
inline constexpr UINT kCbSlices = 32, kCbSize = 512;   // constant buffer ring: one slice per pass, a few frames deep
inline constexpr UINT kConstFloats = 26 * 4;
inline constexpr DXGI_FORMAT kBlurFmt = DXGI_FORMAT_R16G16B16A16_FLOAT, kLutFmt = DXGI_FORMAT_R16G16B16A16_UNORM;

inline ID3D12Device* dev = nullptr;
inline ComPtr<ID3DBlob> vsBlob, psBlob, blurBlob;
inline bool compileFailed = false; inline std::string compileError, compileDetail;   // compileDetail: the full compiler message (for the log)
inline ComPtr<ID3D12RootSignature> root;
inline ComPtr<ID3D12PipelineState> pso, psoBlur; inline DXGI_FORMAT psoFmt = DXGI_FORMAT_UNKNOWN;
inline ComPtr<ID3D12Resource> copyTex; inline UINT64 copyW = 0; inline UINT copyH = 0; inline DXGI_FORMAT copyFmt = DXGI_FORMAT_UNKNOWN;
inline ComPtr<ID3D12Resource> readback; inline UINT64 readbackSize = 0;
inline D3D12_PLACED_SUBRESOURCE_FOOTPRINT readFp{}; inline UINT readW = 0, readH = 0; inline DXGI_FORMAT readFmt = DXGI_FORMAT_UNKNOWN;
inline ComPtr<ID3D12DescriptorHeap> fxHeap, rtvHeap; inline UINT fxInc = 0, rtvInc = 0;
inline ComPtr<ID3D12Resource> cbRes; inline uint8_t* cbMap = nullptr; inline UINT cbNext = 0;
inline ComPtr<ID3D12Resource> blurTex[2]; inline UINT blurW = 0, blurH = 0;
inline ComPtr<ID3D12Resource> lutTex; inline int lutN = 0; inline unsigned lutSeen = UINT_MAX;
inline bool descDirty = true; inline int mainSet = 0;
struct Dead { ComPtr<ID3D12Resource> res; int age = 0; };
inline std::vector<Dead> dead;   // resources that were replaced while earlier frames may still be reading them: released a little later

inline HRESULT lastHr = 0;
inline HRESULT HR(HRESULT h) { lastHr = h; return h; }   // remembers the last result so a failure can be written to the log
inline const char* FmtName(int f) {
    switch (f) { case 28: return "R8G8B8A8_UNORM"; case 29: return "R8G8B8A8_UNORM_SRGB"; case 87: return "B8G8R8A8_UNORM"; case 91: return "B8G8R8A8_UNORM_SRGB"; case 24: return "R10G10B10A2_UNORM"; case 10: return "R16G16B16A16_FLOAT (HDR)"; case 0: return "unknown"; default: return "other"; }
}
inline bool FormatOk(DXGI_FORMAT f) {
    return f == DXGI_FORMAT_R8G8B8A8_UNORM || f == DXGI_FORMAT_B8G8R8A8_UNORM || f == DXGI_FORMAT_R10G10B10A2_UNORM ||
           f == DXGI_FORMAT_R8G8B8A8_UNORM_SRGB || f == DXGI_FORMAT_B8G8R8A8_UNORM_SRGB;
}


inline void Bury(ComPtr<ID3D12Resource>& r) { if (r) { dead.push_back({r, 0}); r.Reset(); } }
inline void AgeDead() { for (auto& d : dead) ++d.age; dead.erase(std::remove_if(dead.begin(), dead.end(), [](const Dead& d) { return d.age > 12; }), dead.end()); }

inline void Detach() {   // the screen is being resized or the device changes: let go of everything tied to it (the GPU is idle here)
    LogLine(logFx, "render: letting go of the effect's pictures and heaps (screen resized, device changed or the game is closing)");
    copyTex.Reset(); readback.Reset(); pso.Reset(); psoBlur.Reset(); psoFmt = DXGI_FORMAT_UNKNOWN; copyW = 0; copyH = 0; readbackSize = 0;
    blurTex[0].Reset(); blurTex[1].Reset(); blurW = blurH = 0; lutTex.Reset(); lutN = 0; lutSeen = UINT_MAX;
    if (cbRes && cbMap) cbRes->Unmap(0, nullptr);
    cbMap = nullptr; cbRes.Reset(); cbNext = 0; fxHeap.Reset(); rtvHeap.Reset(); root.Reset(); dead.clear(); descDirty = true; mainSet = 0;
    status.pipelineOk = false; status.applied = false;
    if (shotState.load() == 2) shotState = 0;
}
inline void Shutdown() { Detach(); vsBlob.Reset(); psBlob.Reset(); blurBlob.Reset(); dev = nullptr; }

inline bool CompileShaders() {
    if (vsBlob && psBlob && blurBlob) return true;
    if (compileFailed) { status.error = compileError; return false; }
    ComPtr<ID3DBlob> err;
    const auto one = [&](const char* entry, const char* target, ComPtr<ID3DBlob>& out) {
        err.Reset();
        return SUCCEEDED(D3DCompile(kShader, strlen(kShader), "t8gfx", nullptr, nullptr, entry, target, D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &out, &err));
    };
    if (!(one("VS", "vs_5_0", vsBlob) && one("PS", "ps_5_0", psBlob) && one("PSBlur", "ps_5_0", blurBlob))) {
        compileFailed = true; vsBlob.Reset(); psBlob.Reset(); blurBlob.Reset();
        compileError = "The effect shader could not be compiled (d3dcompiler_47.dll missing or the shader was rejected).";
        status.error = compileError;
        if (err && err->GetBufferPointer()) { std::string m(static_cast<const char*>(err->GetBufferPointer()), err->GetBufferSize()); DebugLog("[gfx] shader: %s\n", m.c_str()); compileDetail = m.substr(0, 1200); }
        LogLine(logFx, "shader: compile FAILED. %s", compileDetail.empty() ? "(no compiler message)" : compileDetail.c_str());
        return false;
    }
    LogLine(logFx, "shader: compiled OK at run time (vertex, main and blur pixel shaders)");
    return true;
}

inline bool EnsureRoot() {
    if (root) return true;
    D3D12_DESCRIPTOR_RANGE range{};
    range.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV; range.NumDescriptors = 3; range.BaseShaderRegister = 0;
    range.OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;
    D3D12_ROOT_PARAMETER rp[2]{};
    rp[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV; rp[0].Descriptor.ShaderRegister = 0; rp[0].Descriptor.RegisterSpace = 0;
    rp[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    rp[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    rp[1].DescriptorTable.NumDescriptorRanges = 1; rp[1].DescriptorTable.pDescriptorRanges = &range;
    rp[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    D3D12_STATIC_SAMPLER_DESC ss{};
    ss.Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR; ss.AddressU = ss.AddressV = ss.AddressW = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
    ss.MipLODBias = 0; ss.MaxAnisotropy = 1; ss.ComparisonFunc = D3D12_COMPARISON_FUNC_ALWAYS; ss.BorderColor = D3D12_STATIC_BORDER_COLOR_TRANSPARENT_BLACK;
    ss.MinLOD = 0; ss.MaxLOD = D3D12_FLOAT32_MAX; ss.ShaderRegister = 0; ss.RegisterSpace = 0; ss.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    D3D12_ROOT_SIGNATURE_DESC rd{}; rd.NumParameters = 2; rd.pParameters = rp; rd.NumStaticSamplers = 1; rd.pStaticSamplers = &ss; rd.Flags = D3D12_ROOT_SIGNATURE_FLAG_NONE;
    ComPtr<ID3DBlob> blob, err;
    if (FAILED(D3D12SerializeRootSignature(&rd, D3D_ROOT_SIGNATURE_VERSION_1, &blob, &err)) ||
        FAILED(HR(dev->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(), IID_PPV_ARGS(&root))))) {
        status.error = "The effect could not create its root signature."; root.Reset(); return false;
    }
    return true;
}

inline bool MakePso(const ComPtr<ID3DBlob>& ps, DXGI_FORMAT fmt, ComPtr<ID3D12PipelineState>& out) {
    D3D12_GRAPHICS_PIPELINE_STATE_DESC d{};
    d.pRootSignature = root.Get();
    d.VS = {vsBlob->GetBufferPointer(), vsBlob->GetBufferSize()};
    d.PS = {ps->GetBufferPointer(), ps->GetBufferSize()};
    d.BlendState.RenderTarget[0].BlendEnable = FALSE;
    d.BlendState.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
    d.SampleMask = UINT_MAX;
    d.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID; d.RasterizerState.CullMode = D3D12_CULL_MODE_NONE; d.RasterizerState.DepthClipEnable = TRUE;
    d.DepthStencilState.DepthEnable = FALSE; d.DepthStencilState.StencilEnable = FALSE;
    d.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    d.NumRenderTargets = 1; d.RTVFormats[0] = fmt; d.SampleDesc.Count = 1;
    return SUCCEEDED(dev->CreateGraphicsPipelineState(&d, IID_PPV_ARGS(&out)));
}
inline bool BuildPipeline(DXGI_FORMAT fmt) {
    if (pso && psoFmt == fmt) return true;
    pso.Reset();
    if (!CompileShaders() || !EnsureRoot()) return false;
    if (!MakePso(psBlob, fmt, pso)) { status.error = "The effect could not create its pipeline for this screen format."; pso.Reset(); return false; }
    psoFmt = fmt;
    LogLine(logFx, "pipeline: main effect pipeline built for %s", FmtName(fmt));
    return true;
}
inline bool BuildBlurPipeline() {
    if (psoBlur) return true;
    if (!CompileShaders() || !EnsureRoot()) return false;
    if (!MakePso(blurBlob, kBlurFmt, psoBlur)) { status.error = "The blur effects could not create their pipeline."; psoBlur.Reset(); return false; }
    LogLine(logFx, "pipeline: blur pipeline built");
    return true;
}

// The effect's own small set of objects: descriptor heaps and the constant buffer ring. Made once, only when effects are really drawn.
inline bool EnsureFx() {
    if (fxHeap && rtvHeap && cbRes && cbMap) return true;
    D3D12_DESCRIPTOR_HEAP_DESC hd{}; hd.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV; hd.NumDescriptors = kHeapDescs; hd.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
    D3D12_DESCRIPTOR_HEAP_DESC rh{}; rh.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV; rh.NumDescriptors = 2; rh.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
    if (FAILED(HR(dev->CreateDescriptorHeap(&hd, IID_PPV_ARGS(&fxHeap)))) || FAILED(HR(dev->CreateDescriptorHeap(&rh, IID_PPV_ARGS(&rtvHeap))))) { status.error = "The effect could not create its descriptor heap."; fxHeap.Reset(); rtvHeap.Reset(); return false; }
    fxInc = dev->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV); rtvInc = dev->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
    D3D12_HEAP_PROPERTIES hp{}; hp.Type = D3D12_HEAP_TYPE_UPLOAD;
    D3D12_RESOURCE_DESC rd{};
    rd.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER; rd.Width = static_cast<UINT64>(kCbSlices) * kCbSize; rd.Height = 1; rd.DepthOrArraySize = 1; rd.MipLevels = 1;
    rd.Format = DXGI_FORMAT_UNKNOWN; rd.SampleDesc.Count = 1; rd.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    if (FAILED(HR(dev->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &rd, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&cbRes))))) { status.error = "The effect could not create its constant buffer."; fxHeap.Reset(); rtvHeap.Reset(); return false; }
    D3D12_RANGE none{0, 0}; void* p = nullptr;
    if (FAILED(cbRes->Map(0, &none, &p)) || !p) { status.error = "The effect could not map its constant buffer."; cbRes.Reset(); fxHeap.Reset(); rtvHeap.Reset(); return false; }
    cbMap = static_cast<uint8_t*>(p); cbNext = 0; descDirty = true;
    LogLine(logFx, "resources: own descriptor heaps and constant buffer ring created (%u descriptors, %u slices of %u bytes)", kHeapDescs, kCbSlices, kCbSize);
    return true;
}
inline D3D12_CPU_DESCRIPTOR_HANDLE FxCpu(UINT i) { D3D12_CPU_DESCRIPTOR_HANDLE h = fxHeap->GetCPUDescriptorHandleForHeapStart(); h.ptr += static_cast<SIZE_T>(fxInc) * i; return h; }
inline D3D12_GPU_DESCRIPTOR_HANDLE FxGpu(UINT i) { D3D12_GPU_DESCRIPTOR_HANDLE h = fxHeap->GetGPUDescriptorHandleForHeapStart(); h.ptr += static_cast<UINT64>(fxInc) * i; return h; }
inline void Srv2D(ID3D12Resource* r, DXGI_FORMAT f, UINT slot) {   // r == nullptr writes an empty ("null") descriptor, so every slot of a table is always valid
    D3D12_SHADER_RESOURCE_VIEW_DESC sv{};
    sv.Format = f; sv.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D; sv.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING; sv.Texture2D.MipLevels = 1;
    dev->CreateShaderResourceView(r, &sv, FxCpu(slot));
}
inline void Srv3D(ID3D12Resource* r, DXGI_FORMAT f, UINT slot) {
    D3D12_SHADER_RESOURCE_VIEW_DESC sv{};
    sv.Format = f; sv.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE3D; sv.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING; sv.Texture3D.MipLevels = 1;
    dev->CreateShaderResourceView(r, &sv, FxCpu(slot));
}
// Writes the descriptors of every pass. The main pass has two sets: when its pictures change, the other set is written and used, so frames still
// being drawn by the graphics card keep seeing the set they were recorded with.
inline void WriteDescriptors(DXGI_FORMAT fmt) {
    Srv2D(copyTex.Get(), fmt, 0); Srv2D(nullptr, DXGI_FORMAT_R8G8B8A8_UNORM, 1); Srv3D(nullptr, kLutFmt, 2);
    Srv2D(blurTex[0].Get(), kBlurFmt, 3); Srv2D(nullptr, DXGI_FORMAT_R8G8B8A8_UNORM, 4); Srv3D(nullptr, kLutFmt, 5);
    mainSet ^= 1;
    const UINT b = 6 + 3 * static_cast<UINT>(mainSet);
    Srv2D(copyTex.Get(), fmt, b);
    Srv2D(blurTex[1].Get(), kBlurFmt, b + 1);   // an empty descriptor when the blur pictures do not exist
    Srv3D(lutTex.Get(), kLutFmt, b + 2);
    descDirty = false;
}

inline bool EnsureCopy(const D3D12_RESOURCE_DESC& bd) {
    if (copyTex && copyW == bd.Width && copyH == bd.Height && copyFmt == bd.Format) return true;
    Bury(copyTex);
    D3D12_HEAP_PROPERTIES hp{}; hp.Type = D3D12_HEAP_TYPE_DEFAULT;
    D3D12_RESOURCE_DESC rd{};
    rd.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D; rd.Width = bd.Width; rd.Height = bd.Height; rd.DepthOrArraySize = 1; rd.MipLevels = 1;
    rd.Format = bd.Format; rd.SampleDesc.Count = 1; rd.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN; rd.Flags = D3D12_RESOURCE_FLAG_NONE;
    if (FAILED(HR(dev->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &rd, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, nullptr, IID_PPV_ARGS(&copyTex))))) { status.error = "Not enough video memory for the effect's picture copy."; return false; }
    copyW = bd.Width; copyH = bd.Height; copyFmt = bd.Format; descDirty = true;
    LogLine(logFx, "resources: picture copy created %llux%u %s (about %.1f MB of video memory)", static_cast<unsigned long long>(bd.Width), bd.Height, FmtName(bd.Format), static_cast<double>(bd.Width) * bd.Height * 4.0 / 1048576.0);
    return true;
}
// Two half-size pictures for the blur (only made when soft focus, clarity or glow is on).
inline bool EnsureBlur(const D3D12_RESOURCE_DESC& bd) {
    const UINT w = (std::max)(1u, static_cast<UINT>(bd.Width / 2)), h = (std::max)(1u, bd.Height / 2);
    if (blurTex[0] && blurTex[1] && blurW == w && blurH == h) return true;
    Bury(blurTex[0]); Bury(blurTex[1]);
    D3D12_HEAP_PROPERTIES hp{}; hp.Type = D3D12_HEAP_TYPE_DEFAULT;
    D3D12_RESOURCE_DESC rd{};
    rd.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D; rd.Width = w; rd.Height = h; rd.DepthOrArraySize = 1; rd.MipLevels = 1;
    rd.Format = kBlurFmt; rd.SampleDesc.Count = 1; rd.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN; rd.Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
    for (int i = 0; i < 2; ++i) {
        if (FAILED(HR(dev->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &rd, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, nullptr, IID_PPV_ARGS(&blurTex[i]))))) {
            status.error = "Not enough video memory for the blur effects."; blurTex[0].Reset(); blurTex[1].Reset(); descDirty = true; return false;
        }
        D3D12_CPU_DESCRIPTOR_HANDLE h2 = rtvHeap->GetCPUDescriptorHandleForHeapStart(); h2.ptr += static_cast<SIZE_T>(rtvInc) * i;
        dev->CreateRenderTargetView(blurTex[i].Get(), nullptr, h2);
    }
    blurW = w; blurH = h; descDirty = true;
    LogLine(logFx, "resources: two blur pictures created %ux%u (16-bit float, about %.1f MB together)", w, h, static_cast<double>(w) * h * 8.0 * 2.0 / 1048576.0);
    return true;
}

// Colour table: builds the 3D picture from the parsed .cube data (made by the menu on a helper thread) and records its upload.
inline void SyncLut(ID3D12GraphicsCommandList* cl) {
    const unsigned serial = lutSerial.load();
    if (serial == lutSeen) return;
    lutSeen = serial;
    Bury(lutTex); lutN = 0; descDirty = true;
    std::vector<uint16_t> data; int n = 0;
    { std::lock_guard lock(lutData.m); if (lutData.size >= 2 && lutData.rgba.size() == static_cast<size_t>(lutData.size) * lutData.size * lutData.size * 4) { data = lutData.rgba; n = lutData.size; } }
    if (n < 2) return;
    D3D12_HEAP_PROPERTIES hp{}; hp.Type = D3D12_HEAP_TYPE_DEFAULT;
    D3D12_RESOURCE_DESC rd{};
    rd.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE3D; rd.Width = static_cast<UINT64>(n); rd.Height = static_cast<UINT>(n); rd.DepthOrArraySize = static_cast<WORD>(n); rd.MipLevels = 1;
    rd.Format = kLutFmt; rd.SampleDesc.Count = 1; rd.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN; rd.Flags = D3D12_RESOURCE_FLAG_NONE;
    if (FAILED(HR(dev->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &rd, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&lutTex))))) { lutTex.Reset(); return; }
    D3D12_PLACED_SUBRESOURCE_FOOTPRINT fp{}; UINT rows = 0; UINT64 rowSize = 0, total = 0;
    dev->GetCopyableFootprints(&rd, 0, 1, 0, &fp, &rows, &rowSize, &total);
    ComPtr<ID3D12Resource> up;
    D3D12_HEAP_PROPERTIES uh{}; uh.Type = D3D12_HEAP_TYPE_UPLOAD;
    D3D12_RESOURCE_DESC bd{};
    bd.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER; bd.Width = total; bd.Height = 1; bd.DepthOrArraySize = 1; bd.MipLevels = 1;
    bd.Format = DXGI_FORMAT_UNKNOWN; bd.SampleDesc.Count = 1; bd.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    if (FAILED(HR(dev->CreateCommittedResource(&uh, D3D12_HEAP_FLAG_NONE, &bd, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&up))))) { lutTex.Reset(); return; }
    uint8_t* m = nullptr; D3D12_RANGE none{0, 0};
    if (FAILED(up->Map(0, &none, reinterpret_cast<void**>(&m))) || !m) { lutTex.Reset(); return; }
    const size_t rowBytes = static_cast<size_t>(n) * 8, slicePitch = static_cast<size_t>(fp.Footprint.RowPitch) * rows;
    for (int z = 0; z < n; ++z)
        for (int y = 0; y < n; ++y)
            memcpy(m + fp.Offset + slicePitch * z + static_cast<size_t>(fp.Footprint.RowPitch) * y, data.data() + (static_cast<size_t>(z) * n + y) * n * 4, rowBytes);
    up->Unmap(0, nullptr);
    D3D12_TEXTURE_COPY_LOCATION dst{}; dst.pResource = lutTex.Get(); dst.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX; dst.SubresourceIndex = 0;
    D3D12_TEXTURE_COPY_LOCATION srcLoc{}; srcLoc.pResource = up.Get(); srcLoc.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT; srcLoc.PlacedFootprint = fp;
    cl->CopyTextureRegion(&dst, 0, 0, 0, &srcLoc, nullptr);
    D3D12_RESOURCE_BARRIER b = {}; b.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION; b.Transition.pResource = lutTex.Get();
    b.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES; b.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST; b.Transition.StateAfter = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
    cl->ResourceBarrier(1, &b);
    dead.push_back({up, 0});   // keep the upload buffer alive until the copy has certainly finished
    lutN = n;
    LogLine(logFx, "resources: colour table uploaded to the graphics card (%d x %d x %d)", n, n, n);
}

inline bool EnsureReadback(const D3D12_RESOURCE_DESC& bd) {
    if (readback && readW == bd.Width && readH == bd.Height && readFmt == bd.Format) return true;
    readback.Reset();
    UINT rows = 0; UINT64 rowSize = 0, total = 0;
    dev->GetCopyableFootprints(&bd, 0, 1, 0, &readFp, &rows, &rowSize, &total);
    D3D12_HEAP_PROPERTIES hp{}; hp.Type = D3D12_HEAP_TYPE_READBACK;
    D3D12_RESOURCE_DESC rd{};
    rd.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER; rd.Width = total; rd.Height = 1; rd.DepthOrArraySize = 1; rd.MipLevels = 1;
    rd.Format = DXGI_FORMAT_UNKNOWN; rd.SampleDesc.Count = 1; rd.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    if (FAILED(HR(dev->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &rd, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&readback))))) return false;
    readbackSize = total; readW = static_cast<UINT>(bd.Width); readH = bd.Height; readFmt = bd.Format;
    return true;
}


inline std::string ToUtf8(const std::wstring& w) {
    if (w.empty()) return {};
    const int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    std::string s(static_cast<size_t>(n > 0 ? n : 0), '\0');
    if (n > 0) WideCharToMultiByte(CP_UTF8, 0, w.c_str(), static_cast<int>(w.size()), s.data(), n, nullptr, nullptr);
    return s;
}
inline void ShotResult(const std::string& msg, const std::string& path) {
    { std::lock_guard lock(shotMutex); shotMsg = msg; if (!path.empty()) shotPath = path; }
    ++shotSeq; shotState = 0;
}

// Frames log: a summary line every 5 seconds (and a line for every long hitch, at most a few per summary).
struct FrameAcc { double since = 0; int n = 0, over33 = 0, over50 = 0, hitches = 0; double sum = 0, worst = 0; std::vector<float> ms; unsigned gen = UINT_MAX; };
inline FrameAcc fracc;
inline void FrameLog(float ms, double now) {
    FrameAcc& a = fracc;
    if (a.gen != logFrames.gen.load()) {
        a = FrameAcc{}; a.gen = logFrames.gen.load(); a.since = now;
        LogLine(logFrames, "frames: log started. frame counter %s, frame limit %s, graph/stats tab %s", params.fpsShow ? "ON" : "off", params.fpsCap >= 20 ? std::to_string(params.fpsCap).c_str() : "off", statsHold > 0 ? "open" : "closed");
        LogLine(logFrames, "frames: each line below = 5 seconds of frame times measured at Present (when the picture is handed to the screen)");
    }
    ++a.n; a.sum += ms; if (ms > a.worst) a.worst = ms; if (ms > 33.4f) ++a.over33; if (ms > 50.0f) ++a.over50; if (a.ms.size() < 2000) a.ms.push_back(ms);
    if (ms > 250.0f && a.hitches < 5) { ++a.hitches; LogLine(logFrames, "frames: HITCH, one frame took %.0f ms", ms); }
    if (now - a.since >= 5.0 && a.n > 0) {
        std::vector<float> v = a.ms; std::sort(v.begin(), v.end());
        const size_t k = v.size() / 100 + 1; double low = 0; for (size_t i = 0; i < k && i < v.size(); ++i) low += v[v.size() - 1 - i]; low /= static_cast<double>((std::min)(k, v.size()));
        const double avg = a.sum / a.n;
        LogLine(logFrames, "frames: %d in %.1f s | average %.1f ms (%.0f fps) | worst %.0f ms | slowest 1%% average %.1f ms | over 33 ms: %d | over 50 ms: %d | frame limit %s", a.n, now - a.since, avg, 1000.0 / (avg > 0 ? avg : 1), a.worst, low, a.over33, a.over50, params.fpsCap >= 20 ? std::to_string(params.fpsCap).c_str() : "off");
        const unsigned g = a.gen; a = FrameAcc{}; a.gen = g; a.since = now;
    }
}
// Called at the very start of every Present: frame statistics and the optional frame-rate cap (waits so frames are not presented faster than the cap).
// When nothing needs it (graph not on screen, counter off, no limit) it does nothing at all.
inline double tickLast = 0;
inline void FrameTick() {
    const bool need = params.fpsShow || params.fpsCap >= 20 || statsHold > 0 || logFrames.on.load();
    if (!need) {
        if (tickLast > 0) { tickLast = 0; fps = 0; frameMs = 0; histPos = 0; for (float& h : hist) h = 0; }   // idle: forget old numbers so they do not show up stale later
        return;
    }
    static LARGE_INTEGER freq{};
    if (!freq.QuadPart) QueryPerformanceFrequency(&freq);
    const auto now = [&] { LARGE_INTEGER t; QueryPerformanceCounter(&t); return static_cast<double>(t.QuadPart) / static_cast<double>(freq.QuadPart); };
    double t = now();
    if (tickLast > 0 && t - tickLast < 0.0005) return;   // a second Present hook for the same frame: ignore
    if (statsHold > 0) --statsHold;
    if (params.fpsCap >= 20 && tickLast > 0) {
        const double target = tickLast + 1.0 / params.fpsCap;
        const double limit = t + 0.25;           // never wait longer than a quarter second in one go
        while (t < target && t < limit) {
            if (target - t > 0.0025) {   // a high-resolution timer sleeps close to the time asked for; plain Sleep(1) can oversleep by a whole timer tick (up to ~15 ms) and make the frame time jitter
                static HANDLE hrTimer = CreateWaitableTimerExW(nullptr, nullptr, 0x00000002 /*CREATE_WAITABLE_TIMER_HIGH_RESOLUTION*/, TIMER_ALL_ACCESS);
                LARGE_INTEGER due; due.QuadPart = -static_cast<LONGLONG>((target - t - 0.0015) * 1e7);
                if (hrTimer && due.QuadPart < 0 && SetWaitableTimer(hrTimer, &due, 0, nullptr, nullptr, FALSE)) WaitForSingleObject(hrTimer, 20); else Sleep(1);
            } else YieldProcessor();
            t = now();
        }
    }
    if (tickLast > 0) {
        const float ms = static_cast<float>((t - tickLast) * 1000.0);
        if (logFrames.on.load()) FrameLog(ms, t);
        const float shown = (std::min)(ms, 100.0f);
        hist[histPos] = shown; histPos = (histPos + 1) % 180;
        frameMs = frameMs <= 0 ? shown : frameMs * 0.9f + shown * 0.1f;
        fps = frameMs > 0 ? 1000.0f / frameMs : 0;
    }
    tickLast = t;
}

inline D3D12_RESOURCE_BARRIER Tr(ID3D12Resource* r, D3D12_RESOURCE_STATES a, D3D12_RESOURCE_STATES b) {
    D3D12_RESOURCE_BARRIER bar{}; bar.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION; bar.Transition.pResource = r;
    bar.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES; bar.Transition.StateBefore = a; bar.Transition.StateAfter = b; return bar;
}
inline void CopyToReadback(ID3D12GraphicsCommandList* cl, ID3D12Resource* back) {
    D3D12_TEXTURE_COPY_LOCATION dst{}; dst.pResource = readback.Get(); dst.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT; dst.PlacedFootprint = readFp;
    D3D12_TEXTURE_COPY_LOCATION src{}; src.pResource = back; src.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX; src.SubresourceIndex = 0;
    cl->CopyTextureRegion(&dst, 0, 0, 0, &src, nullptr);
}

struct ShotOpts { std::wstring dir, pattern; int fmt = 0, quality = 92; bool clip = false; int n = 1; };
inline std::wstring ExpandPattern(const std::wstring& pat, const SYSTEMTIME& st, int n) {
    std::wstring out; wchar_t buf[32];
    for (size_t i = 0; i < pat.size();) {
        if (pat.compare(i, 6, L"{date}") == 0) { swprintf(buf, 32, L"%04d%02d%02d", st.wYear, st.wMonth, st.wDay); out += buf; i += 6; }
        else if (pat.compare(i, 6, L"{time}") == 0) { swprintf(buf, 32, L"%02d%02d%02d", st.wHour, st.wMinute, st.wSecond); out += buf; i += 6; }
        else if (pat.compare(i, 3, L"{n}") == 0) { swprintf(buf, 32, L"%04d", n); out += buf; i += 3; }
        else { const wchar_t ch = pat[i++]; if (ch >= 32 && !wcschr(L"\\/:*?\"<>|", ch)) out += ch; }   // characters Windows does not allow in file names are dropped
    }
    while (!out.empty() && (out.back() == L' ' || out.back() == L'.')) out.pop_back();
    if (out.empty()) { swprintf(buf, 32, L"Tekken8_%04d%02d%02d_%02d%02d%02d", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond); out = buf; }
    return out;
}
// Puts the picture on the clipboard as a bitmap. Needs a window to own the clipboard: a tiny hidden one is made for the moment.
inline bool CopyToClipboard(const std::vector<uint8_t>& bgra, UINT w, UINT h) {
    const size_t bytes = static_cast<size_t>(w) * h * 4;
    HGLOBAL mem = GlobalAlloc(GMEM_MOVEABLE, sizeof(BITMAPINFOHEADER) + bytes);
    if (!mem) return false;
    uint8_t* p = static_cast<uint8_t*>(GlobalLock(mem));
    if (!p) { GlobalFree(mem); return false; }
    BITMAPINFOHEADER bi{}; bi.biSize = sizeof(bi); bi.biWidth = static_cast<LONG>(w); bi.biHeight = static_cast<LONG>(h); bi.biPlanes = 1; bi.biBitCount = 32; bi.biCompression = BI_RGB; bi.biSizeImage = static_cast<DWORD>(bytes);
    memcpy(p, &bi, sizeof(bi));
    for (UINT y = 0; y < h; ++y) memcpy(p + sizeof(bi) + static_cast<size_t>(y) * w * 4, bgra.data() + static_cast<size_t>(h - 1 - y) * w * 4, static_cast<size_t>(w) * 4);   // bitmaps on the clipboard are stored bottom row first
    GlobalUnlock(mem);
    HWND owner = CreateWindowExW(0, L"STATIC", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, GetModuleHandleW(nullptr), nullptr);
    bool ok = false;
    if (owner) {
        for (int tries = 0; tries < 10 && !ok; ++tries) {
            if (OpenClipboard(owner)) {
                EmptyClipboard();
                if (SetClipboardData(CF_DIB, mem)) { ok = true; mem = nullptr; }   // the clipboard owns the memory now
                CloseClipboard();
            } else Sleep(20);
        }
        DestroyWindow(owner);
    }
    if (mem) GlobalFree(mem);
    return ok;
}
// Runs on its own thread: writes the picture (BGRA, 8 bit) to a PNG or JPG file and, when asked, also puts it on the clipboard.
inline void SaveShot(std::vector<uint8_t> bgra, UINT w, UINT h, ShotOpts o) {
    const HRESULT initHr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    bool ok = false, clipOk = false; std::wstring file; const bool jpg = o.fmt == 1; const char* step = "start"; const uint64_t t0 = GetTickCount64();
    do {
        step = "making the folder";
        std::error_code ec; std::filesystem::create_directories(o.dir, ec);
        if (ec) LogLine(logFrames, "screenshot: folder could not be made (%s)", ec.message().c_str());
        SYSTEMTIME st; GetLocalTime(&st);
        const std::wstring name = ExpandPattern(o.pattern, st, o.n); const std::wstring ext = jpg ? L".jpg" : L".png";
        file = (std::filesystem::path(o.dir) / (name + ext)).wstring();
        for (int n = 2; std::filesystem::exists(file, ec) && n < 100; ++n) file = (std::filesystem::path(o.dir) / (name + L"_" + std::to_wstring(n) + ext)).wstring();
        step = "starting the Windows picture encoder (WIC)";
        ComPtr<IWICImagingFactory> factory;
        if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory)))) break;
        step = "opening the file for writing";
        ComPtr<IWICStream> stream; if (FAILED(factory->CreateStream(&stream)) || FAILED(stream->InitializeFromFilename(file.c_str(), GENERIC_WRITE))) break;
        step = "creating the encoder";
        ComPtr<IWICBitmapEncoder> enc; if (FAILED(factory->CreateEncoder(jpg ? GUID_ContainerFormatJpeg : GUID_ContainerFormatPng, nullptr, &enc)) || FAILED(enc->Initialize(stream.Get(), WICBitmapEncoderNoCache))) break;
        ComPtr<IWICBitmapFrameEncode> frame; ComPtr<IPropertyBag2> bag;
        if (FAILED(enc->CreateNewFrame(&frame, &bag))) break;
        if (jpg && bag) {   // JPG quality 0..1
            PROPBAG2 opt{}; opt.pstrName = const_cast<LPOLESTR>(L"ImageQuality");
            VARIANT v; VariantInit(&v); v.vt = VT_R4; v.fltVal = static_cast<float>(std::clamp(o.quality, 50, 100)) / 100.0f;
            bag->Write(1, &opt, &v);
        }
        if (FAILED(frame->Initialize(bag.Get())) || FAILED(frame->SetSize(w, h))) break;
        step = "writing the picture";
        if (jpg) {   // JPG has no transparency: write plain 24 bit colour
            WICPixelFormatGUID pf = GUID_WICPixelFormat24bppBGR;
            if (FAILED(frame->SetPixelFormat(&pf))) break;
            std::vector<uint8_t> rgb(static_cast<size_t>(w) * h * 3);
            for (size_t i = 0, n = static_cast<size_t>(w) * h; i < n; ++i) { rgb[i * 3] = bgra[i * 4]; rgb[i * 3 + 1] = bgra[i * 4 + 1]; rgb[i * 3 + 2] = bgra[i * 4 + 2]; }
            if (FAILED(frame->WritePixels(h, w * 3, static_cast<UINT>(rgb.size()), rgb.data())) || FAILED(frame->Commit()) || FAILED(enc->Commit())) break;
        } else {
            WICPixelFormatGUID pf = GUID_WICPixelFormat32bppBGRA;
            if (FAILED(frame->SetPixelFormat(&pf)) || FAILED(frame->WritePixels(h, w * 4, static_cast<UINT>(bgra.size()), bgra.data())) || FAILED(frame->Commit()) || FAILED(enc->Commit())) break;
        }
        ok = true;
    } while (false);
    if (!ok) LogLine(logFrames, "screenshot: FAILED while %s (file %s)", step, ToUtf8(file).c_str());
    if (o.clip) { clipOk = CopyToClipboard(bgra, w, h); LogLine(logFrames, "screenshot: clipboard copy %s", clipOk ? "OK" : "FAILED (the clipboard was busy or refused)"); }
    if (ok) { std::error_code ec; const auto sz = std::filesystem::file_size(std::filesystem::path(file), ec); LogLine(logFrames, "screenshot: saved %s, %ux%u, %s, %.0f KB, took %llu ms", ToUtf8(file).c_str(), w, h, jpg ? "JPG" : "PNG", ec ? 0.0 : static_cast<double>(sz) / 1024.0, static_cast<unsigned long long>(GetTickCount64() - t0)); }
    if (SUCCEEDED(initHr)) CoUninitialize();
    if (ok) { ++shotCounter; ShotResult("Saved: " + ToUtf8(file) + (o.clip ? (clipOk ? "  (also copied to the clipboard)" : "  (the clipboard was busy: not copied)") : ""), ToUtf8(file)); }
    else {
        std::error_code ec; if (!file.empty()) std::filesystem::remove(file, ec);
        ShotResult(clipOk ? "The file could not be saved (is the folder writable?), but the picture is on the clipboard." : "The screenshot could not be saved (is the folder writable?).", "");
    }
}
// Called every frame after the GPU has finished the previous frame: picks up a finished screenshot copy.
inline void PollShot() {
    if (shotState.load() != 2) return;
    if (!readback) { LogLine(logFrames, "screenshot: FAILED, no read-back buffer"); ShotResult("The screenshot could not be taken.", ""); return; }
    uint8_t* mapped = nullptr; D3D12_RANGE rr{0, static_cast<SIZE_T>(readbackSize)};
    if (FAILED(readback->Map(0, &rr, reinterpret_cast<void**>(&mapped))) || !mapped) { LogLine(logFrames, "screenshot: FAILED, the picture could not be read back from the graphics card"); ShotResult("The screenshot could not be read back from the graphics card.", ""); return; }
    std::vector<uint8_t> out(static_cast<size_t>(readW) * readH * 4);
    for (UINT y = 0; y < readH; ++y) {
        const uint8_t* row = mapped + readFp.Offset + static_cast<size_t>(y) * readFp.Footprint.RowPitch;
        uint8_t* o = out.data() + static_cast<size_t>(y) * readW * 4;
        for (UINT x = 0; x < readW; ++x) {
            if (readFmt == DXGI_FORMAT_R10G10B10A2_UNORM) {
                uint32_t v; memcpy(&v, row + x * 4, 4);
                o[x * 4 + 0] = static_cast<uint8_t>(((v >> 20) & 1023) >> 2); o[x * 4 + 1] = static_cast<uint8_t>(((v >> 10) & 1023) >> 2); o[x * 4 + 2] = static_cast<uint8_t>((v & 1023) >> 2);
            } else if (readFmt == DXGI_FORMAT_R8G8B8A8_UNORM || readFmt == DXGI_FORMAT_R8G8B8A8_UNORM_SRGB) {
                o[x * 4 + 0] = row[x * 4 + 2]; o[x * 4 + 1] = row[x * 4 + 1]; o[x * 4 + 2] = row[x * 4 + 0];
            } else { o[x * 4 + 0] = row[x * 4 + 0]; o[x * 4 + 1] = row[x * 4 + 1]; o[x * 4 + 2] = row[x * 4 + 2]; }
            o[x * 4 + 3] = 255;
        }
    }
    D3D12_RANGE none{0, 0}; readback->Unmap(0, &none);
    shotState = 3;
    LogLine(logFrames, "screenshot: picture read back %ux%u %s, saving as %s%s", readW, readH, FmtName(readFmt), params.shotFmt == 1 ? "JPG" : "PNG", params.shotClip ? " + clipboard" : "");
    ShotOpts so; so.dir = params.shotDir.empty() ? std::wstring(L"screenshots") : params.shotDir; so.pattern = params.shotPattern; so.fmt = params.shotFmt; so.quality = params.jpgQ; so.clip = params.shotClip; so.n = shotCounter.load();
    try { std::thread(SaveShot, std::move(out), readW, readH, std::move(so)).detach(); }
    catch (...) { LogLine(logFrames, "screenshot: FAILED, the saving thread could not be started"); ShotResult("The screenshot could not be saved (no thread).", ""); }
}

// Fills the shader constants (see the layout comment in the shader) for the main pass.
inline void FillMain(float* c, const Params& p, UINT w, UINT h, bool hasBlur, bool hasLut) {
    const float t = static_cast<float>(GetTickCount64() % 100000) / 1000.0f;
    const float cc[kConstFloats] = {
        p.bright, p.contrast, p.sat, p.gamma,
        p.warm, p.tint, p.sharp, p.vig,
        p.vigSoft, p.grain, p.scan, p.bars,
        static_cast<float>(p.cb), p.cbStr, p.split ? p.splitPos : -1.0f, t,
        static_cast<float>(w), static_cast<float>(h), 1.0f / static_cast<float>(w), 1.0f / static_cast<float>(h),
        p.strength, p.vibrance, p.hue, p.fade,
        p.shadows, p.highlights, p.blackPt, p.whitePt,
        p.gainR, p.gainG, p.gainB, static_cast<float>(p.tone),
        p.toneStr, p.chroma, p.pixel, p.poster,
        p.outline, static_cast<float>(p.vigShape), 0.0f, 0.0f,
        p.duoA[0], p.duoA[1], p.duoA[2], 0.0f,
        p.duoB[0], p.duoB[1], p.duoB[2], 0.0f,
        p.vigCol[0], p.vigCol[1], p.vigCol[2], 0.0f,
        // c13 .. c25
        p.zoom, p.panX, p.panY, static_cast<float>(p.mirror),
        p.crtCurve, p.crtMask, p.crtGlow, p.wobble,
        p.flicker, p.pulse, p.monoAmt, static_cast<float>(p.cbSim),
        p.monoW[0], p.monoW[1], p.monoW[2], p.cbSimStr,
        p.gmAmt, p.gmMid, p.stAmt, p.stBal,
        p.gmA[0], p.gmA[1], p.gmA[2], p.dither,
        p.gmB[0], p.gmB[1], p.gmB[2], hasBlur ? p.blurSoft : 0.0f,
        p.gmC[0], p.gmC[1], p.gmC[2], hasBlur ? p.clarity : 0.0f,
        p.stSh[0], p.stSh[1], p.stSh[2], hasBlur ? p.glow : 0.0f,
        p.stHi[0], p.stHi[1], p.stHi[2], p.glowThr,
        hasLut ? p.lutAmt : 0.0f, static_cast<float>(lutN), 0.0f, hasBlur ? 1.0f : 0.0f,
        0, 0, 0, 0,
        0, 0, 0, 0};
    memcpy(c, cc, sizeof cc);
}
// One draw of the full-screen triangle with its own slice of the constant buffer and its own descriptor set.
inline void DrawPass(ID3D12GraphicsCommandList* cl, const float* consts, UINT srvBase, UINT w, UINT h) {
    const UINT slice = cbNext; cbNext = (cbNext + 1) % kCbSlices;
    memcpy(cbMap + static_cast<size_t>(slice) * kCbSize, consts, kConstFloats * sizeof(float));
    D3D12_VIEWPORT vp{0, 0, static_cast<float>(w), static_cast<float>(h), 0, 1};
    D3D12_RECT sc{0, 0, static_cast<LONG>(w), static_cast<LONG>(h)};
    cl->RSSetViewports(1, &vp); cl->RSSetScissorRects(1, &sc);
    cl->SetGraphicsRootConstantBufferView(0, cbRes->GetGPUVirtualAddress() + static_cast<UINT64>(slice) * kCbSize);
    cl->SetGraphicsRootDescriptorTable(1, FxGpu(srvBase));
    cl->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    cl->DrawInstanced(3, 1, 0, 0);
}

// The picture 'back' must be in the PRESENT state. Returns true when it has been handled and 'back' is now in the RENDER_TARGET state
// (the caller then skips its own PRESENT -> RENDER_TARGET barrier). Returns false and does nothing when there is nothing to do or something is not possible.
inline int fxPath = 0;   // what the last frame did: 0 nothing (off or all at default), 1 effects drawn, 2 screenshot only
inline bool fxHadBlur = false, fxHadLut = false;
inline bool ApplyImpl(ID3D12Device* device, ID3D12GraphicsCommandList* cl, ID3D12Resource* back, D3D12_CPU_DESCRIPTOR_HANDLE rtv, ID3D12DescriptorHeap* srvHeap) {
    fxPath = 0; fxHadBlur = fxHadLut = false;
    PollShot();
    AgeDead();
    status.applied = false;
    const bool wantShot = shotState.load() == 1;
    const bool wantFx = params.on && !IsNeutral(params);
    if (!wantFx && !wantShot) return false;
    if (!device || !cl || !back || !srvHeap) return false;
    if (dev != device) { Detach(); dev = device; }
    const D3D12_RESOURCE_DESC bd = back->GetDesc();
    status.tried = true; status.w = static_cast<uint32_t>(bd.Width); status.h = bd.Height; status.fmt = static_cast<int>(bd.Format);
    status.formatOk = FormatOk(bd.Format) && bd.SampleDesc.Count == 1 && bd.DepthOrArraySize == 1;
    if (!status.formatOk) { LogLine(logFrames, "screenshot/effects: screen format %s (%d) is not supported (HDR or unusual); nothing is drawn", FmtName(static_cast<int>(bd.Format)), static_cast<int>(bd.Format)); if (wantShot) ShotResult("Screenshots are not available in this display mode (HDR or an unusual format).", ""); return false; }
    status.error.clear();
    const Params p = params;
    const bool needBlurWanted = p.blurSoft > 0.0f || p.clarity != 0.0f || p.glow > 0.0f;
    bool doFx = wantFx, hasBlur = false, hasLut = false;
    if (doFx) {
        if (!EnsureFx() || !BuildPipeline(bd.Format) || !EnsureCopy(bd)) { status.pipelineOk = false; doFx = false; if (!wantShot) return false; }
        else {
            if (needBlurWanted) hasBlur = BuildBlurPipeline() && EnsureBlur(bd);
            if (p.lutAmt > 0.0f) { SyncLut(cl); hasLut = lutTex && lutN >= 2; }
            status.pipelineOk = true;
        }
    }
    bool doShot = wantShot;
    if (doShot && !EnsureReadback(bd)) { ShotResult("The screenshot could not be prepared (video memory).", ""); doShot = false; if (!doFx) return false; }

    if (doFx) {
        if (descDirty) WriteDescriptors(bd.Format);
        const UINT mainBase = 6 + 3 * static_cast<UINT>(mainSet);
        D3D12_RESOURCE_BARRIER b1[2] = {Tr(back, D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_COPY_SOURCE), Tr(copyTex.Get(), D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_COPY_DEST)};
        cl->ResourceBarrier(2, b1);
        cl->CopyResource(copyTex.Get(), back);
        D3D12_RESOURCE_BARRIER b2[2] = {Tr(back, D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET), Tr(copyTex.Get(), D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE)};
        cl->ResourceBarrier(2, b2);

        ID3D12DescriptorHeap* heaps[] = {fxHeap.Get()};
        cl->SetDescriptorHeaps(1, heaps);
        cl->SetGraphicsRootSignature(root.Get());
        float consts[kConstFloats];
        if (hasBlur) {
            // two small passes: a sideways blur that also shrinks the picture to half size, then an up-down blur
            const D3D12_CPU_DESCRIPTOR_HANDLE rt0 = rtvHeap->GetCPUDescriptorHandleForHeapStart();
            D3D12_CPU_DESCRIPTOR_HANDLE rt1 = rt0; rt1.ptr += static_cast<SIZE_T>(rtvInc);
            cl->SetPipelineState(psoBlur.Get());
            const float size = std::clamp(p.blurSize, 1.0f, 4.0f);
            memset(consts, 0, sizeof consts);
            consts[24 * 4 + 0] = 1.0f; consts[24 * 4 + 1] = 0.0f; consts[24 * 4 + 2] = size;
            consts[25 * 4 + 0] = 1.0f / static_cast<float>(bd.Width); consts[25 * 4 + 1] = 1.0f / static_cast<float>(bd.Height); consts[25 * 4 + 2] = 1.0f / static_cast<float>(blurW); consts[25 * 4 + 3] = 1.0f / static_cast<float>(blurH);
            D3D12_RESOURCE_BARRIER bb0 = Tr(blurTex[0].Get(), D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET); cl->ResourceBarrier(1, &bb0);
            cl->OMSetRenderTargets(1, &rt0, FALSE, nullptr);
            DrawPass(cl, consts, 0, blurW, blurH);
            D3D12_RESOURCE_BARRIER bb1[2] = {Tr(blurTex[0].Get(), D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE), Tr(blurTex[1].Get(), D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET)};
            cl->ResourceBarrier(2, bb1);
            cl->OMSetRenderTargets(1, &rt1, FALSE, nullptr);
            consts[24 * 4 + 0] = 0.0f; consts[24 * 4 + 1] = 1.0f;
            DrawPass(cl, consts, 3, blurW, blurH);
            D3D12_RESOURCE_BARRIER bb2 = Tr(blurTex[1].Get(), D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE); cl->ResourceBarrier(1, &bb2);
        }
        FillMain(consts, p, static_cast<UINT>(bd.Width), bd.Height, hasBlur, hasLut);
        cl->SetPipelineState(pso.Get());
        cl->OMSetRenderTargets(1, &rtv, FALSE, nullptr);
        DrawPass(cl, consts, mainBase, static_cast<UINT>(bd.Width), bd.Height);
        status.applied = true; fxPath = 1; fxHadBlur = hasBlur; fxHadLut = hasLut;
        if (doShot) {
            LogLine(logFrames, "screenshot: copy queued on the graphics card (effects %s in the picture)", "included");
            D3D12_RESOURCE_BARRIER b3 = Tr(back, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE); cl->ResourceBarrier(1, &b3);
            CopyToReadback(cl, back);
            D3D12_RESOURCE_BARRIER b4 = Tr(back, D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET); cl->ResourceBarrier(1, &b4);
            shotState = 2;
        }
        return true;
    }
    // screenshot only (no effects on)
    fxPath = 2; LogLine(logFrames, "screenshot: copy queued on the graphics card (no effects in the picture)");
    D3D12_RESOURCE_BARRIER b1 = Tr(back, D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_COPY_SOURCE); cl->ResourceBarrier(1, &b1);
    CopyToReadback(cl, back);
    D3D12_RESOURCE_BARRIER b2 = Tr(back, D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET); cl->ResourceBarrier(1, &b2);
    shotState = 2;
    return true;
}

// ---- effects log: what the render side is doing, written only while the log tickbox is on
struct FxAcc { unsigned gen = UINT_MAX; uint64_t since = 0; int frames = 0, drew = 0, idle = 0, shotOnly = 0; double cpuSum = 0, cpuMax = 0; std::string feat, err; int lastPath = -1; bool lastBlur = false, lastLut = false; };
inline FxAcc fxa;
inline std::string FeatureText(const Params& p) {
    std::string f; char b[64];
    const auto add = [&](const char* n, float v, float def) { if (!Near(v, def)) { snprintf(b, sizeof b, "%s=%.2f ", n, v); f += b; } };
    add("bright", p.bright, 0); add("contrast", p.contrast, 1); add("sat", p.sat, 1); add("gamma", p.gamma, 1); add("warm", p.warm, 0); add("tint", p.tint, 0); add("sharp", p.sharp, 0);
    add("vig", p.vig, 0); add("grain", p.grain, 0); add("scan", p.scan, 0); add("bars", p.bars, 0); add("vibrance", p.vibrance, 0); add("hue", p.hue, 0); add("fade", p.fade, 0);
    add("shadows", p.shadows, 0); add("highlights", p.highlights, 0); add("black", p.blackPt, 0); add("white", p.whitePt, 1); add("gainR", p.gainR, 0); add("gainG", p.gainG, 0); add("gainB", p.gainB, 0);
    add("chroma", p.chroma, 0); add("outline", p.outline, 0); add("zoom", p.zoom, 1); add("panX", p.panX, 0); add("panY", p.panY, 0); add("crtCurve", p.crtCurve, 0); add("crtMask", p.crtMask, 0);
    add("crtGlow", p.crtGlow, 0); add("wobble", p.wobble, 0); add("flicker", p.flicker, 0); add("pulse", p.pulse, 0); add("mono", p.monoAmt, 0); add("gradientMap", p.gmAmt, 0);
    add("splitTone", p.stAmt, 0); add("dither", p.dither, 0); add("softFocus", p.blurSoft, 0); add("clarity", p.clarity, 0); add("glow", p.glow, 0);
    if (p.blurSoft > 0 || p.clarity != 0 || p.glow > 0) { add("blurSize", p.blurSize, 1.5f); if (p.glow > 0) add("glowStart", p.glowThr, 0.6f); }
    if (lutData.size >= 2) add("colourTable", p.lutAmt, 0);
    if (p.cb) { snprintf(b, sizeof b, "colourBlindHelper=%d ", p.cb); f += b; } if (p.cbSim) { snprintf(b, sizeof b, "colourBlindSim=%d ", p.cbSim); f += b; }
    if (p.tone) { snprintf(b, sizeof b, "tone=%d ", p.tone); f += b; } if (p.mirror) { snprintf(b, sizeof b, "mirror=%d ", p.mirror); f += b; }
    if (p.pixel >= 2) { snprintf(b, sizeof b, "pixel=%.0f ", p.pixel); f += b; } if (p.poster >= 2) { snprintf(b, sizeof b, "colourSteps=%.0f ", p.poster); f += b; }
    if (p.split) f += "beforeAfterLine ";
    if (!Near(p.strength, 1)) { snprintf(b, sizeof b, "strength=%.2f ", p.strength); f += b; }
    return f;
}
inline void FxLogAfter(bool handled, double cpuUs) {
    FxAcc& a = fxa; const uint64_t now = GetTickCount64();
    if (a.gen != logFx.gen.load()) {   // the log was just (re)started: write down the state the render side is in right now
        a = FxAcc{}; a.gen = logFx.gen.load(); a.since = now;
        LogLine(logFx, "render: log started. effects switch %s | screen %ux%u format %s (%d) | supported: %s", params.on ? "ON" : "off", status.w, status.h, FmtName(status.fmt), status.fmt, status.tried ? (status.formatOk ? "yes" : "NO") : "not checked yet (nothing was drawn so far)");
        LogLine(logFx, "render: shader %s | root signature %s | main pipeline %s | blur pipeline %s | picture copy %s | blur pictures %s | colour table %s",
                compileFailed ? "COMPILE FAILED earlier" : (psBlob ? "compiled" : "not compiled yet"), root ? "ready" : "not made yet", pso ? "ready" : "not made yet", psoBlur ? "ready" : "not made yet",
                copyTex ? "ready" : "not made yet", (blurTex[0] && blurTex[1]) ? "ready" : "not made yet", lutTex ? "uploaded" : "none");
        if (compileFailed && !compileDetail.empty()) LogLine(logFx, "shader: earlier compile message: %s", compileDetail.c_str());
        LogLine(logFx, "render: colour table file in memory: %s", lutData.size >= 2 ? "yes" : "no");
        LogLine(logFx, "render: each 'summary' line below covers 5 seconds. 'cpu' is the time this mod spends recording the effect for one frame (the graphics card's own time is not measured here)");
    }
    ++a.frames; if (fxPath == 1) { ++a.drew; a.cpuSum += cpuUs; if (cpuUs > a.cpuMax) a.cpuMax = cpuUs; } else if (fxPath == 2) ++a.shotOnly; else ++a.idle;
    if (a.frames % 10 == 1 || fxPath != a.lastPath) {   // changes are checked every few frames
        const std::string f = params.on ? FeatureText(params) : std::string("(effects switch is off)");
        if (f != a.feat) { a.feat = f; LogLine(logFx, "settings in use: %s", f.empty() ? "everything at default (nothing to draw)" : f.c_str()); }
    }
    if (fxPath != a.lastPath || fxHadBlur != a.lastBlur || fxHadLut != a.lastLut) {
        a.lastPath = fxPath; a.lastBlur = fxHadBlur; a.lastLut = fxHadLut;
        LogLine(logFx, "render: now %s%s%s", fxPath == 1 ? "DRAWING the effects" : (fxPath == 2 ? "taking a screenshot only" : (params.on ? "idle (every slider at default, or the effect could not start)" : "idle (effects off)")), fxHadBlur ? " + blur pass" : "", fxHadLut ? " + colour table" : "");
    }
    if (status.error != a.err) { a.err = status.error; if (!a.err.empty()) LogLine(logFx, "PROBLEM: %s (last graphics result 0x%08lX)", a.err.c_str(), static_cast<unsigned long>(lastHr)); else LogLine(logFx, "problem cleared"); }
    if (now - a.since >= 5000) {
        LogLine(logFx, "summary: %d frames | drew effects on %d | idle %d | screenshot-only %d | cpu per drawn frame: average %.0f us, worst %.0f us | blur %s | colour table %s",
                a.frames, a.drew, a.idle, a.shotOnly, a.drew ? a.cpuSum / a.drew : 0.0, a.cpuMax, fxHadBlur ? "on" : "off", fxHadLut ? "on" : "off");
        a.since = now; a.frames = a.drew = a.idle = a.shotOnly = 0; a.cpuSum = a.cpuMax = 0;
    }
    (void)handled;
}
inline bool Apply(ID3D12Device* device, ID3D12GraphicsCommandList* cl, ID3D12Resource* back, D3D12_CPU_DESCRIPTOR_HANDLE rtv, ID3D12DescriptorHeap* srvHeap) {
    if (!logFx.on.load()) return ApplyImpl(device, cl, back, rtv, srvHeap);
    LARGE_INTEGER f, a, b; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&a);
    const bool r = ApplyImpl(device, cl, back, rtv, srvHeap);
    QueryPerformanceCounter(&b);
    FxLogAfter(r, f.QuadPart ? static_cast<double>(b.QuadPart - a.QuadPart) * 1e6 / static_cast<double>(f.QuadPart) : 0.0);
    return r;
}

}  // namespace gfx
