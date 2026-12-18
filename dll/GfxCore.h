#pragma once
// Graphics chapter, shared part. No Direct3D in here, so the menu code can use it freely:
//  - Params: the look the player chose, copied every frame from the settings (menu) to the render hook (GfxFx.h).
//  - Status / frame timing / screenshot state: written by the render hook, read by the menu.
// Everything happens on the render thread (the menu is drawn inside the same Present call), except the PNG saving thread,
// which only touches shotState / shotSeq / shotMsg (guarded).
#include <atomic>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <ctime>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <system_error>
#include <filesystem>
#include <mutex>
#include <thread>
#include <condition_variable>
#include <deque>
#include <vector>
#include <string>

namespace gfx {

struct Params {
    bool on = false;                                     // master switch for the look below
    float bright = 0, contrast = 1, sat = 1, gamma = 1;  // bright -0.5..0.5 (added as 0.5 x), the others are factors
    float warm = 0, tint = 0;                            // -0.5..0.5 (warm = orange / blue, tint = green / magenta)
    float sharp = 0, vig = 0, vigSoft = 0.5f, grain = 0, scan = 0, bars = 0;   // 0..1 (bars: 0..0.25 = height of each black bar)
    int cb = 0; float cbStr = 1;                         // colour-blind helper: 0 off, 1 protan, 2 deutan, 3 tritan
    bool split = false; float splitPos = 0.5f;           // compare: left of the line = untouched picture
    float strength = 1;                                  // the whole look blended in: 0 = untouched, 1 = full
    float vibrance = 0, hue = 0, fade = 0;               // vibrance -1..1, hue in radians, fade 0..0.5
    float shadows = 0, highlights = 0, blackPt = 0, whitePt = 1;   // -0.5..0.5 / levels 0..1
    float gainR = 0, gainG = 0, gainB = 0;               // colour balance -0.5..0.5
    int tone = 0; float toneStr = 1;                     // 0 off, 1 sepia, 2 duotone, 3 negative
    float duoA[3] = {0.08f, 0.12f, 0.24f}, duoB[3] = {1.0f, 0.82f, 0.5f}, vigCol[3] = {0, 0, 0};
    float chroma = 0, pixel = 0, poster = 0, outline = 0;   // chroma 0..1, pixel block size in pixels (<2 = off), poster steps (<2 = off), outline 0..1
    int vigShape = 0;                                    // 0 round, 1 follows the screen shape (oval)
    // ---- added in v0.68_10 ----
    float zoom = 1, panX = 0, panY = 0; int mirror = 0;  // zoom / crop 1..4 (centre moves with pan -1..1); mirror 0 off, 1 left-right, 2 up-down, 3 both, 4 left half copied to the right, 5 right half copied to the left
    float crtCurve = 0, crtMask = 0, crtGlow = 0;        // CRT look: screen curvature, phosphor dot mask, scan lines weaker on bright parts (all 0..1)
    float wobble = 0, flicker = 0, pulse = 0;            // animated: VHS wobble, film flicker, vignette pulse (0..1)
    float monoAmt = 0; float monoW[3] = {0.299f, 0.587f, 0.114f};   // black and white with a filter mixer (weights per colour channel)
    int cbSim = 0; float cbSimStr = 1;                   // colour-blind SIMULATION: 0 off, 1 protan, 2 deutan, 3 tritan, 4 no colour at all
    float gmAmt = 0, gmMid = 0.5f;                       // gradient map: dark / middle / bright colour by brightness
    float gmA[3] = {0, 0, 0}, gmB[3] = {0.5f, 0.5f, 0.5f}, gmC[3] = {1, 1, 1};
    float stAmt = 0, stBal = 0;                          // split toning: tint for dark parts and bright parts
    float stSh[3] = {0.2f, 0.45f, 0.7f}, stHi[3] = {1.0f, 0.75f, 0.45f};
    float dither = 0;                                    // 0..1 (smooths colour banding, gives a retro dot pattern together with colour steps)
    float blurSoft = 0, blurSize = 1.5f, clarity = 0, glow = 0, glowThr = 0.6f;   // blur based: soft focus, local contrast (-1..1), glow (bloom)
    float lutAmt = 0;                                    // colour grading file (.cube) strength
    int shotFmt = 0, jpgQ = 92;                          // screenshot file type 0 PNG 1 JPG, JPG quality
    bool shotClip = false;                               // also copy the screenshot to the clipboard
    std::wstring shotPattern = L"Tekken8_{date}_{time}"; // file name pattern: {date} {time} {n}
    int fpsCap = 0;                                      // 0 = off
    bool fpsShow = false;                                // the small on-screen frame counter is on
    std::wstring shotDir;                                // where screenshots go
};
inline Params params;

struct Status {
    bool tried = false;       // a first attempt to build the effect has been made
    bool pipelineOk = false;  // the effect shader / pipeline exists for the current screen format
    bool formatOk = true;     // the screen format is one the effects support (normal 8-bit and 10-bit, not HDR)
    bool applied = false;     // effects were drawn on the last frame
    std::string error;        // short reason when something failed (also written to the log)
    uint32_t w = 0, h = 0; int fmt = 0;
};
inline Status status;

inline float fps = 0, frameMs = 0;      // smoothed
inline float hist[180] = {};            // last frame times in ms, ring buffer
inline int histPos = 0;
inline int statsHold = 0;               // the Frames tab sets this every frame it is drawn; frame timing only runs while it is above 0, the counter is on, or a limit is set

inline std::atomic<int> shotState{0};   // 0 idle, 1 asked for, 2 copied by the GPU (waiting for it to finish), 3 being saved to a file
inline std::atomic<unsigned> shotSeq{0};
inline std::mutex shotMutex;
inline std::string shotMsg, shotPath;   // last result text / path (UTF-8)

// ---- optional log files (all OFF by default; the Graphics page has a tickbox, a folder and buttons for each)
// Three separate files so you can turn on only what you need: EFFECTS (the picture effects, colour table, guides), FRAMES (frame timing and screenshots), SETUP (what this PC has).
// Nothing personal is written: no player names, no web addresses, no file contents. Each file stops growing at 2 MB.
struct LogCh {
    std::mutex m; std::atomic<bool> on{false}; std::atomic<unsigned> gen{0};   // gen goes up every time the log is (re)started: writers use it to print their current state again
    std::wstring file, dir; size_t bytes = 0; bool capped = false; const wchar_t* name; const char* title; const char* product;
    LogCh(const wchar_t* n, const char* t, const char* p = "Graphics log") : name(n), title(t), product(p) {}   // product: the first line of the file ("<mod> - <product>: <title>")
};
inline LogCh logFx{L"t8gfx_effects.log", "EFFECTS"}, logFrames{L"t8gfx_frames.log", "FRAMES & SCREENSHOTS"}, logSetup{L"t8gfx_setup.log", "SETUP"}, logEng{L"t8engine.log", "ENGINE & FPS", "Engine & FPS log"};
inline std::string LogStamp(bool withDate) {
    std::time_t t = std::time(nullptr); std::tm tmv{};
#ifdef _WIN32
    localtime_s(&tmv, &t);
#else
    localtime_r(&t, &tmv);
#endif
    char b[48]; std::strftime(b, sizeof b, withDate ? "%Y-%m-%d %H:%M:%S" : "%H:%M:%S", &tmv); return b;
}
inline void LogSet(LogCh& c, bool on, const std::wstring& dir) {   // called every frame from the menu; only acts when something changed
    if (!on) { c.on = false; return; }
    std::lock_guard lock(c.m);
    if (c.on.load() && c.dir == dir) return;
    if (dir.empty()) { c.on = false; return; }
    c.dir = dir; std::error_code ec; std::filesystem::create_directories(std::filesystem::path(dir), ec);
    const std::filesystem::path p = std::filesystem::path(dir) / c.name; c.file = p.wstring();
    std::ofstream f(p, std::ios::trunc);
    if (!f) { c.on = false; return; }
    f << "T8-VoiceOfDestruction Pro - " << c.product << ": " << c.title << "\nstarted " << LogStamp(true) << "\n"
      << "Lines start with the time (hour:minute:second). Only turn this on while you test; it stops by itself at 2 MB.\n";
    f.flush(); { const long long pos = static_cast<long long>(f.tellp()); c.bytes = pos > 0 ? static_cast<size_t>(pos) : 0; } c.capped = false; c.on = true; ++c.gen;
}
// ---- file appends happen on a helper thread, never on the game's render thread: with real-time virus protection every open / close of a file can take seconds, and the logs were written in the middle of a frame (v0.68_149).
struct AsyncAppend { std::mutex m; std::condition_variable cv; std::deque<std::pair<std::wstring, std::string>> q; bool started = false, writing = false; };
inline AsyncAppend& AA() { static AsyncAppend a; return a; }
inline void AppendAsync(const std::wstring& path, std::string data, bool text = true) {
    if (path.empty() || data.empty()) return;
#ifdef _WIN32
    if (text) { std::string o; o.reserve(data.size() + 16); for (char ch : data) { if (ch == '\n') o += '\r'; o += ch; } data.swap(o); }
#endif
    AsyncAppend& a = AA(); std::lock_guard lock(a.m);
    if (a.q.size() > 20000) return;   // a stuck disk must never grow memory without end
    a.q.emplace_back(path, std::move(data));
    if (!a.started) {
        a.started = true;
        std::thread([] {
            AsyncAppend& w = AA();
            for (;;) {
                std::deque<std::pair<std::wstring, std::string>> batch;
                { std::unique_lock lk(w.m); w.cv.wait_for(lk, std::chrono::milliseconds(400), [&] { return !w.q.empty(); }); if (w.q.empty()) continue; w.writing = true; batch.swap(w.q); }
                std::this_thread::sleep_for(std::chrono::milliseconds(300));   // let a burst of lines gather: one open / close for many lines
                { std::lock_guard lk(w.m); while (!w.q.empty()) { batch.push_back(std::move(w.q.front())); w.q.pop_front(); } }
                for (size_t i = 0; i < batch.size();) {
                    std::string joined = batch[i].second; size_t j = i + 1; while (j < batch.size() && batch[j].first == batch[i].first) { joined += batch[j].second; ++j; }
                    std::ofstream f(std::filesystem::path(batch[i].first), std::ios::app | std::ios::binary); if (f) f << joined;
                    i = j;
                }
                { std::lock_guard lk(w.m); w.writing = false; }
            }
        }).detach();
    }
    a.cv.notify_one();
}
inline void AppendFlush() {   // waits (at most 2 s) until everything queued is on disk: used before a diagnostics zip is made
    for (int i = 0; i < 40; ++i) { { AsyncAppend& a = AA(); std::lock_guard lk(a.m); if (a.q.empty() && !a.writing) return; } std::this_thread::sleep_for(std::chrono::milliseconds(50)); }
}
inline void LogLine(LogCh& c, const char* fmt, ...) {
    if (!c.on.load()) return;
    char buf[1400]; va_list ap; va_start(ap, fmt); vsnprintf(buf, sizeof buf, fmt, ap); va_end(ap);
    std::lock_guard lock(c.m);
    if (!c.on.load() || c.capped || c.file.empty()) return;
    std::string line = LogStamp(false) + "  " + buf + "\n"; c.bytes += line.size();
    if (c.bytes > 2u * 1024u * 1024u) { line += "-- the log reached 2 MB: logging stopped (turn the tickbox off and on to start a new file) --\n"; c.capped = true; }
    AppendAsync(c.file, std::move(line));
}

inline void RequestShot() {
    int idle = 0;
    if (shotState.compare_exchange_strong(idle, 1)) LogLine(logFrames, "screenshot: requested");
    else LogLine(logFrames, "screenshot: request ignored, the previous one is still being taken or saved (state %d)", idle);
}

// ---- colour grading file (.cube, 3D) ----
// Parsed on a helper thread (UI side), uploaded by the render hook when lutSerial changes. Data: RGBA, 16 bit, red index fastest (= texture x = red, y = green, z = blue).
struct LutData { std::mutex m; std::vector<uint16_t> rgba; int size = 0; std::string name, error; };
inline LutData lutData;
inline std::atomic<unsigned> lutSerial{0};
inline std::atomic<bool> lutLoading{false};
inline int Scan3(const char* s, float* o) {   // reads up to three numbers from a text line; returns how many were read
    int k = 0; char* e = nullptr;
    for (; k < 3; ++k) { const float x = std::strtof(s, &e); if (e == s) break; o[k] = x; s = e; }
    return k;
}
inline bool ParseCube(const std::filesystem::path& path, std::vector<uint16_t>& out, int& n, std::string& title, std::string& err) {
    std::ifstream f(path);
    if (!f) { err = "The file could not be opened."; return false; }
    std::string line; n = 0; title.clear();
    float dmin[3] = {0, 0, 0}, dmax[3] = {1, 1, 1};
    std::vector<float> v;
    while (std::getline(f, line)) {
        size_t a = line.find_first_not_of(" \t\r\n"); if (a == std::string::npos) continue;
        line = line.substr(a);
        if (line[0] == '#') continue;
        if (line.compare(0, 5, "TITLE") == 0) { size_t q1 = line.find('"'), q2 = line.rfind('"'); if (q1 != std::string::npos && q2 > q1) title = line.substr(q1 + 1, q2 - q1 - 1); continue; }
        if (line.compare(0, 12, "LUT_1D_SIZE ") == 0 || line.compare(0, 12, "LUT_1D_INPUT") == 0) { err = "This is a 1D table. Only 3D .cube files are supported."; return false; }
        if (line.compare(0, 12, "LUT_3D_SIZE ") == 0) { n = std::atoi(line.c_str() + 12); if (n < 2 || n > 65) { err = "Unsupported table size (2 to 65 are supported)."; return false; } v.reserve(static_cast<size_t>(n) * n * n * 3); continue; }
        if (line.compare(0, 10, "DOMAIN_MIN") == 0) { Scan3(line.c_str() + 10, dmin); continue; }
        if (line.compare(0, 10, "DOMAIN_MAX") == 0) { Scan3(line.c_str() + 10, dmax); continue; }
        if (!((line[0] >= '0' && line[0] <= '9') || line[0] == '-' || line[0] == '.')) continue;   // any other keyword
        float rgb[3];
        if (Scan3(line.c_str(), rgb) == 3) { v.push_back(rgb[0]); v.push_back(rgb[1]); v.push_back(rgb[2]); }
    }
    if (n < 2) { err = "No LUT_3D_SIZE line found. This does not look like a 3D .cube file."; return false; }
    const size_t need = static_cast<size_t>(n) * n * n;
    if (v.size() < need * 3) { err = "The file has fewer colour entries than its size says."; return false; }
    out.assign(need * 4, 0);
    for (size_t i = 0; i < need; ++i) {
        for (int k = 0; k < 3; ++k) {
            float d = dmax[k] - dmin[k]; if (d < 1e-6f) d = 1;
            float x = (v[i * 3 + k] - dmin[k]) / d; x = x < 0 ? 0 : (x > 1 ? 1 : x);
            out[i * 4 + k] = static_cast<uint16_t>(x * 65535.0f + 0.5f);
        }
        out[i * 4 + 3] = 65535;
    }
    return true;
}
inline void LutWorker(std::wstring path) {
    std::vector<uint16_t> data; int n = 0; std::string title, err; bool ok = false;
    const std::string t0 = LogStamp(false);
    try {
        LogLine(logFx, "colour table: reading the file (started %s)", t0.c_str());
        ok = ParseCube(std::filesystem::path(path), data, n, title, err);
        std::string shown = title;
        if (shown.empty()) { try { shown = std::filesystem::path(path).filename().string(); } catch (...) { shown = "colour table"; } }   // file names with unusual characters can not always be shown as plain text
        std::lock_guard lock(lutData.m);
        if (ok) { lutData.rgba = std::move(data); lutData.size = n; lutData.error.clear(); lutData.name = shown; }
        else lutData.error = err;
    } catch (...) {
        std::lock_guard lock(lutData.m); lutData.error = "The file could not be read."; ok = false;
    }
    if (ok) { ++lutSerial; LogLine(logFx, "colour table: loaded OK, size %d x %d x %d (%.1f MB as 16-bit colours)", n, n, n, static_cast<double>(n) * n * n * 8.0 / 1048576.0); }
    else { std::lock_guard lock(lutData.m); LogLine(logFx, "colour table: NOT loaded - %s", lutData.error.c_str()); }
    lutLoading = false;
}
inline void LutLoad(const std::wstring& path) {
    bool idle = false; if (!lutLoading.compare_exchange_strong(idle, true)) return;
    try { std::thread(LutWorker, path).detach(); } catch (...) { lutLoading = false; }
}
inline void LutClear() { { std::lock_guard lock(lutData.m); lutData.rgba.clear(); lutData.rgba.shrink_to_fit(); lutData.size = 0; lutData.name.clear(); lutData.error.clear(); } ++lutSerial; }

inline std::atomic<int> shotCounter{1};   // the {n} of the screenshot file name; goes up after every saved shot

inline bool Near(float a, float b) { return std::fabs(a - b) < 1e-4f; }
inline bool IsNeutral(const Params& p) {
    return Near(p.bright, 0) && Near(p.contrast, 1) && Near(p.sat, 1) && Near(p.gamma, 1) && Near(p.warm, 0) && Near(p.tint, 0) &&
           Near(p.sharp, 0) && Near(p.vig, 0) && Near(p.grain, 0) && Near(p.scan, 0) && Near(p.bars, 0) && p.cb == 0 && !p.split &&
           Near(p.vibrance, 0) && Near(p.hue, 0) && Near(p.fade, 0) && Near(p.shadows, 0) && Near(p.highlights, 0) && Near(p.blackPt, 0) && Near(p.whitePt, 1) &&
           Near(p.gainR, 0) && Near(p.gainG, 0) && Near(p.gainB, 0) && p.tone == 0 && Near(p.chroma, 0) && p.pixel < 2 && p.poster < 2 && Near(p.outline, 0) &&
           Near(p.zoom, 1) && p.mirror == 0 && Near(p.crtCurve, 0) && Near(p.crtMask, 0) && Near(p.wobble, 0) && Near(p.flicker, 0) && Near(p.pulse, 0) &&
           Near(p.monoAmt, 0) && p.cbSim == 0 && Near(p.gmAmt, 0) && Near(p.stAmt, 0) && Near(p.dither, 0) &&
           Near(p.blurSoft, 0) && Near(p.clarity, 0) && Near(p.glow, 0) && (Near(p.lutAmt, 0) || lutData.size == 0);
}

// Smooth look changes: a blend of two looks (floats blend, switches snap at the half way point).
inline Params Lerp(const Params& a, const Params& b, float t) {
    Params r = b;
    auto L = [&](float x, float y) { return x + (y - x) * t; };
#define GL(f) r.f = L(a.f, b.f)
    GL(bright); GL(contrast); GL(sat); GL(gamma); GL(warm); GL(tint); GL(sharp); GL(vig); GL(vigSoft); GL(grain); GL(scan); GL(bars); GL(cbStr); GL(splitPos); GL(strength);
    GL(vibrance); GL(hue); GL(fade); GL(shadows); GL(highlights); GL(blackPt); GL(whitePt); GL(gainR); GL(gainG); GL(gainB); GL(toneStr); GL(chroma); GL(outline);
    GL(zoom); GL(panX); GL(panY); GL(crtCurve); GL(crtMask); GL(crtGlow); GL(wobble); GL(flicker); GL(pulse); GL(monoAmt); GL(cbSimStr); GL(gmAmt); GL(gmMid);
    GL(stAmt); GL(stBal); GL(dither); GL(blurSoft); GL(blurSize); GL(clarity); GL(glow); GL(glowThr); GL(lutAmt);
#undef GL
    for (int i = 0; i < 3; ++i) {
        r.duoA[i] = L(a.duoA[i], b.duoA[i]); r.duoB[i] = L(a.duoB[i], b.duoB[i]); r.vigCol[i] = L(a.vigCol[i], b.vigCol[i]); r.monoW[i] = L(a.monoW[i], b.monoW[i]);
        r.gmA[i] = L(a.gmA[i], b.gmA[i]); r.gmB[i] = L(a.gmB[i], b.gmB[i]); r.gmC[i] = L(a.gmC[i], b.gmC[i]); r.stSh[i] = L(a.stSh[i], b.stSh[i]); r.stHi[i] = L(a.stHi[i], b.stHi[i]);
    }
    if (t < 0.5f) { r.cb = a.cb; r.tone = a.tone; r.mirror = a.mirror; r.cbSim = a.cbSim; r.vigShape = a.vigShape; r.pixel = a.pixel; r.poster = a.poster; }
    return r;
}

}  // namespace gfx
