#pragma once
// HIT EFFECTS: a small picture (face, symbol, animal, or your own picture) and / or a sound when something happens in a fight: a hit, a block,
// a counter hit, a throw, a combo hit, a launcher, a wall hit, a screw, a hit on the ground, a hit from the side or back, a crouching hit,
// a big hit, a low or high hit, and (best effort) a round or a match won or lost. It is its own feature with its own master switches (default OFF)
// and does not use the frame data code, the frame data master switch or any frame numbers / advantage: it only looks at what the fighters are
// doing (hit result, damage, move state). So it works with frame data OFF, in the voice package and in the restricted online package.
// Everything here is visual / audible only: nothing is sent to anyone. No windows.h: the readers (d3d12hook.cpp, HitFxPics.h, HitFxSound.h) feed it.
#include "imgui/imgui.h"
#include "Emoji.h"
#include "TekkenBot/SpatialPosition.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

namespace hitfx {

constexpr int kEv = 16;
enum Ev { EV_HIT = 0, EV_BLOCK, EV_COUNTER, EV_THROW, EV_COMBO, EV_LAUNCH, EV_WALL, EV_SCREW, EV_GROUND, EV_SIDE, EV_CROUCH, EV_BIG, EV_LOW, EV_HIGH, EV_ROUND, EV_MATCH };
// tab 0: it happened to ME, tab 1: it happened to the OPPONENT
inline const char* const kEvName[2][kEv] = {
    {"I got hit", "I blocked", "I got counter hit", "I got thrown", "I am in a combo", "I was launched", "I hit the wall", "I got screwed (tornado)", "I got hit on the ground", "I got hit from the side or back", "I got hit crouching", "I took a big hit", "I got hit low", "I got hit high", "I lost the round", "I lost the match"},
    {"I hit them", "They blocked", "I counter hit them", "I threw them", "My combo hits them", "I launched them", "They hit the wall", "I screwed them (tornado)", "I hit them on the ground", "I hit them from the side or back", "I hit them crouching", "I landed a big hit", "I hit them low", "I hit them high", "I won the round", "I won the match"}};
inline const char* const kEvTip[kEv] = {
    "A hit that was not blocked.", "A hit that was blocked.", "A counter hit (the hit came while the move was starting or being used).",
    "A throw that connected.", "A hit that is part of a combo: it counts from the hit number set in LOOK (default 3rd hit within about a second of each other).",
    "The fighter was sent into the air by the hit.", "The fighter was pushed into a wall by the hit.",
    "The hit sent the fighter into a screw / tornado spin.", "A hit on a fighter who is lying on the ground.",
    "A hit that came from the side or from behind.", "A hit on a crouching fighter.", "A hit that took at least the 'big hit' damage set in LOOK.",
    "A hit with a low move.", "A hit with a high move.",
    "Best effort: it needs 'Automatic results' in MATCHES & HISTORY and shows when the next round starts, a moment after the round ended.",
    "Best effort: it needs 'Automatic results' in MATCHES & HISTORY and shows when the match is saved with its result."};
inline const char* const kWhere[4] = {"On the fighter who was hit (default)", "On the fighter who hit", "Between the two fighters", "Fixed spot on the screen"};
inline const char* const kFxName[7] = {"No movement", "Pop (starts big, settles)", "Float up", "Wobble sideways", "Shake", "Bounce", "Heartbeat"};
inline const char* const kWho[3] = {"Automatic (the mod's own side detection)", "I am player 1", "I am player 2"};
inline const char* const kPresetName[6] = {"Default look", "Quiet (small and short)", "Party (bursts of three, bounce)", "Big moments only (counter, throw, launcher, wall, screw, big hit)", "Faces only", "Symbols and animals only"};
constexpr int kBuiltinSnd = 10;
inline const char* const kSndName[kBuiltinSnd] = {"Pop", "Ding", "Thud", "Whoosh", "Coin", "Buzz", "Chime", "Laser", "Boing", "Crack"};
// a sound that is picked by default for each event (nothing plays until the sound switch and the event's tickbox are on)
inline const int kSndDefault[kEv] = {0, 2, 1, 9, 4, 3, 5, 7, 2, 8, 0, 6, 2, 0, 6, 6};
constexpr int kCustom = 100;   // pick value: one of the user's own pictures / sounds (by its file name)

// ---- the user's own pictures (a picture sheet of 8 x 8 cells of 128 px is built from them) and sounds
constexpr int kAtlas = 1024, kCell = 128, kMaxPics = 64, kMaxSnds = 32;
struct PicSet { int size = 100, nudge = 0; bool on[2] = {true, true}; };   // saved per file name
struct PicInfo { std::string name; int w = 0, h = 0; bool ok = false; std::string why; PicSet s; };
struct SndSet { int vol = 100; };
struct SndInfo { std::string name; std::vector<uint8_t> wav; bool ok = false; std::string why; int ms = 0; SndSet s; };

struct Cfg {
    bool on = false;            // MASTER SWITCH for the pictures (default OFF)
    bool log = false;           // the hit effects log (t8hiteffects.log)
    bool frontMenu = true;      // previews (and real effects) are drawn in front of the menu while it is open
    bool special = true;        // a special event shows ITS picture instead of the plain hit picture
    bool backdrop = false;      // a soft dark disc behind the picture
    int layer = 0, place = 0; bool mirror = false;   // frame data packages: layer 0 behind the flying numbers (default) / 1 in front; place 0 on the spot, 1 left, 2 right, 3 above, 4 below
    int who = 0;                // which fighter is me: 0 automatic, 1 player 1, 2 player 2
    int size = 100, offX = 0, offY = 0, alpha = 100, life = 900, fx = 1, count = 1, spread = 100, height = 80, where = 0, cool = 120;
    int comboAt = 3, bigDmg = 25;   // a hit counts as a combo hit from this hit number / as a big hit from this much damage
    bool sideOn[2] = {true, true};
    bool evOn[2][kEv]; int pick[2][kEv]; int evSize[2][kEv]; uint64_t mask[2] = {emoji::kAllMask, emoji::kAllMask}; std::string pickName[2][kEv];
    // sounds (OFF by default, own master switch)
    bool sndOn = false; bool sndSide[2] = {true, true}; bool sndEv[2][kEv]; int sndPick[2][kEv]; std::string sndName[2][kEv]; int sndVol[2][kEv]; int sndAll = 100; int sndDelay = 0; bool sndNoCut = false;   // sndAll and every volume: 0..400 % (100 = as the file is); sndDelay: 0..2000 ms before a sound starts (0 = at once)
    int key[5] = {0, 0, 0, 0, 0};   // hotkeys: pictures for my side, pictures for the opponent's side, sounds on / off, sounds for my side, sounds for the opponent's side (ids 359..363)
    std::string picDir, sndDir;     // folders for the user's own pictures / sounds (empty = the mod's own folder)
    std::map<std::string, PicSet> picSet; std::map<std::string, SndSet> sndSet;
    Cfg() { for (int t = 0; t < 2; ++t) for (int e = 0; e < kEv; ++e) { evOn[t][e] = true; pick[t][e] = -1; evSize[t][e] = 100; sndEv[t][e] = false; sndPick[t][e] = kSndDefault[e]; sndVol[t][e] = 100; } }
};
inline Cfg cfg;
inline std::mutex dataMx;                    // guards pics / snds / atlas (the scan threads write, the menu and the renderer read)
inline std::vector<PicInfo> pics; inline std::vector<SndInfo> snds;
inline std::shared_ptr<std::vector<uint8_t>> atlas; inline std::atomic<unsigned> atlasVer{0};   // RGBA, kAtlas x kAtlas
inline ImU64 atlasId = 0;                    // set by the renderer every frame when the sheet is on the GPU (0 = not yet)
inline std::atomic<uint64_t> picsWantedUntil{0};  // GetTickCount64() until which the renderer keeps the sheet on the GPU
inline std::atomic<int> picCount{0};          // how many own pictures were loaded
inline void (*playSound)(int tab, int ev) = nullptr;   // set by HitFxSound.h
inline void (*logSink)(const std::string&) = nullptr;   // the hit effects log (null while the log is off)

inline void ResetLook() { const Cfg d; cfg.size = d.size; cfg.offX = d.offX; cfg.offY = d.offY; cfg.alpha = d.alpha; cfg.life = d.life; cfg.fx = d.fx; cfg.count = d.count; cfg.spread = d.spread; cfg.height = d.height; cfg.where = d.where; cfg.cool = d.cool; cfg.frontMenu = d.frontMenu; cfg.special = d.special; cfg.backdrop = d.backdrop; cfg.who = d.who; cfg.layer = d.layer; cfg.place = d.place; cfg.mirror = d.mirror; cfg.comboAt = d.comboAt; cfg.bigDmg = d.bigDmg; }
inline void ResetPicks() { const Cfg d; for (int t = 0; t < 2; ++t) { cfg.sideOn[t] = d.sideOn[t]; cfg.mask[t] = d.mask[t]; for (int e = 0; e < kEv; ++e) { cfg.evOn[t][e] = d.evOn[t][e]; cfg.pick[t][e] = d.pick[t][e]; cfg.evSize[t][e] = d.evSize[t][e]; cfg.pickName[t][e].clear(); } } }
inline void ResetSounds() { const Cfg d; cfg.sndOn = d.sndOn; cfg.sndAll = d.sndAll; cfg.sndDelay = d.sndDelay; cfg.sndNoCut = d.sndNoCut; for (int t = 0; t < 2; ++t) { cfg.sndSide[t] = d.sndSide[t]; for (int e = 0; e < kEv; ++e) { cfg.sndEv[t][e] = d.sndEv[t][e]; cfg.sndPick[t][e] = d.sndPick[t][e]; cfg.sndVol[t][e] = d.sndVol[t][e]; cfg.sndName[t][e].clear(); } } }
inline void ResetAll() { int k[5]; for (int i = 0; i < 5; ++i) k[i] = cfg.key[i]; cfg = Cfg(); for (int i = 0; i < 5; ++i) cfg.key[i] = k[i]; }   // everything back to the defaults (OFF); the keys are kept

inline unsigned long long nSeen[kEv] = {}, nShown[kEv] = {}; inline unsigned long long nFeeds = 0, nSounds = 0; inline bool fighting = false;   // for the diagnostics

inline void ApplyPreset(int n) {   // looks only: the master switches, the keys, the sounds and the log are not touched
    ResetLook(); ResetPicks();
    switch (n) {
    case 1: cfg.size = 70; cfg.life = 600; cfg.fx = 0; cfg.alpha = 85; cfg.cool = 250; break;
    case 2: cfg.size = 120; cfg.count = 3; cfg.spread = 140; cfg.fx = 5; cfg.life = 1100; cfg.cool = 60; break;
    case 3: for (int t = 0; t < 2; ++t) for (int e : {EV_HIT, EV_BLOCK, EV_COMBO, EV_GROUND, EV_SIDE, EV_CROUCH, EV_LOW, EV_HIGH}) cfg.evOn[t][e] = false; cfg.size = 140; cfg.fx = 1; break;
    case 4: for (int t = 0; t < 2; ++t) cfg.mask[t] = emoji::FaceMask(); break;                                   // all the faces
    case 5: for (int t = 0; t < 2; ++t) cfg.mask[t] = emoji::kAllMask & ~emoji::FaceMask(); break;                    // symbols and animals
    default: break;
    }
}

// ---- one picture on the screen. em: 0..29 a built-in picture, kCustom + n the n-th custom picture (cell n of the sheet)
struct P { int tab, ev, em; double t0; bool hasW; WorldPoint w; float jx, jy; float sx, sy; float mul; };
inline std::vector<P> parts;
inline std::optional<CameraSnapshot> cam;
inline void SetCamera(const std::optional<CameraSnapshot>& c) { cam = c; }
inline double NowS() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
inline uint32_t Rnd() { static uint32_t s = 2463534242u; s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
inline float Rf() { return (Rnd() & 0xFFFFu) / 65535.0f; }
inline int CustomIndex(const std::string& name) { for (size_t i = 0; i < pics.size(); ++i) if (pics[i].name == name && pics[i].ok) return static_cast<int>(i); return -1; }
inline int PickEm(int tab, int ev) {   // caller holds dataMx
    const int c = cfg.pick[tab][ev]; if (c == -2) return -1; if (c >= 0 && c < emoji::kCount) return c;
    if (c == kCustom) { const int i = CustomIndex(cfg.pickName[tab][ev]); if (i >= 0) return kCustom + i; }
    int pool[emoji::kCount + kMaxPics]; int n = 0;
    for (int i = 0; i < emoji::kCount; ++i) if ((cfg.mask[tab] >> i) & 1ull) pool[n++] = i;
    for (size_t i = 0; i < pics.size() && i < static_cast<size_t>(kMaxPics); ++i) if (pics[i].ok && pics[i].s.on[tab]) pool[n++] = kCustom + static_cast<int>(i);
    return n ? pool[Rnd() % static_cast<uint32_t>(n)] : -1;
}
inline void Add(int tab, int ev, const WorldPoint* w, float sx, float sy) {   // w: the place in the fight (or none: a fixed spot on the screen)
    const int n = std::clamp(cfg.count, 1, 5);
    std::lock_guard<std::mutex> lk(dataMx);
    for (int k = 0; k < n; ++k) {
        const int em = PickEm(tab, ev); if (em < 0) return;
        if (parts.size() >= 40) parts.erase(parts.begin());
        P p{tab, ev, em, NowS(), w != nullptr, w ? *w : WorldPoint{}, 0, 0, sx, sy, std::clamp(cfg.evSize[tab][ev], 30, 400) / 100.0f};
        if (n > 1) { const float a = (6.2831853f * k) / n + Rf() * 0.6f; p.jx = std::cos(a); p.jy = std::sin(a); } else { p.jx = 0; p.jy = 0; }
        parts.push_back(p);
    }
}
inline void Sample(int tab, int ev) {   // the preview buttons: the same picture in the middle of the screen (left = me, right = the opponent)
    tab = tab == 1 ? 1 : 0; ev = std::clamp(ev, 0, kEv - 1); Add(tab, ev, nullptr, tab ? 0.62f : 0.38f, 0.42f);
}

inline void SampleEm(int tab, int em) {   // preview of one chosen picture (a built-in number or kCustom + n), in the middle of the screen
    tab = tab == 1 ? 1 : 0; std::lock_guard<std::mutex> lk(dataMx); if (parts.size() >= 40) parts.erase(parts.begin());
    parts.push_back(P{tab, 0, em, NowS(), false, WorldPoint{}, 0, 0, tab ? 0.62f : 0.38f, 0.42f, 1.0f});
}

// ---- what the reader gives us each frame
struct F { bool ok = false; int dmg = 0, outcome = 0, simple = 0, moveId = 0; long long atk = 0; bool pos = false; WorldPoint p; };
inline F prevF[2]; inline bool havePrev = false; inline int lastFrame = -1; inline double comboUntil[2] = {0, 0}, lastEv[2][kEv] = {}; inline int comboN[2] = {0, 0};
inline bool InAir(int s) { return s == 14 || s == 24 || s == 25 || s == 26 || s == 27; }
inline bool InJuggle(int o) { return o == 3 || o == 4 || o == 5 || o == 7; }
inline void Idle() { havePrev = false; fighting = false; }
inline void LogEv(const char* what, int i, int ev, int tab) { if (logSink) { char b[200]; std::snprintf(b, sizeof b, "%s: %s (side p%d, %s)", what, kEvName[tab][ev], i + 1, tab ? "opponent" : "me"); logSink(b); } }
inline bool PicturesWanted(int tab, int ev) { return cfg.on && cfg.sideOn[tab] && cfg.evOn[tab][ev]; }
inline bool SoundWanted(int tab, int ev) { return cfg.sndOn && cfg.sndSide[tab] && cfg.sndEv[tab][ev]; }
// returns true when something was shown or played
inline bool Fire(int victim, int ev, int tab, const F f[2], bool global = false) {
    ++nSeen[ev];
    const bool pic = PicturesWanted(tab, ev), snd = SoundWanted(tab, ev);
    if (!pic && !snd) { LogEv("seen, switched off", victim, ev, tab); return false; }
    const double now = NowS();
    if (cfg.cool > 0 && (now - lastEv[tab][ev]) * 1000.0 < cfg.cool) { LogEv("seen, too soon after the last one", victim, ev, tab); return false; }
    lastEv[tab][ev] = now; ++nShown[ev];
    if (pic) {
        const WorldPoint* w = nullptr; WorldPoint mid, up;
        if (!global && f) {
            const F& v = f[victim]; const F& a = f[1 - victim];
            switch (cfg.where) {
            case 0: if (v.pos) w = &v.p; break;
            case 1: if (a.pos) w = &a.p; break;
            case 2: if (v.pos && a.pos) { mid = WorldPoint{(v.p.x + a.p.x) * 0.5f, (v.p.y + a.p.y) * 0.5f, (v.p.z + a.p.z) * 0.5f}; w = &mid; } else if (v.pos) w = &v.p; break;
            default: break;
            }
            if (w) { up = *w; up.y += cfg.height * 10.0f; w = &up; }
        }
        Add(tab, ev, w, tab ? 0.62f : 0.38f, 0.42f);
    }
    if (snd && playSound) { ++nSounds; playSound(tab, ev); }
    LogEv(pic && snd ? "shown and played" : pic ? "shown" : "played", victim, ev, tab);
    return true;
}
inline void FireGlobal(int tab, int ev) { if (cfg.on || cfg.sndOn) Fire(tab == 0 ? 0 : 1, ev, tab, nullptr, true); }   // a round or match result (no fighter place)
// me: 0 / 1 = which entry of f is me (the fighter the effects call "I")
inline void Feed(int frame, const F f[2], int me) {
    if (!cfg.on && !cfg.sndOn) { Idle(); return; }
    ++nFeeds; fighting = f[0].ok && f[1].ok;
    if (!havePrev || frame < lastFrame || frame - lastFrame > 180) { prevF[0] = f[0]; prevF[1] = f[1]; havePrev = true; lastFrame = frame; comboUntil[0] = comboUntil[1] = 0; comboN[0] = comboN[1] = 0; return; }   // first frame, a new round or a jump: only remember
    if (frame == lastFrame) return;
    lastFrame = frame; const double now = NowS();
    for (int i = 0; i < 2; ++i) {
        const F& c = f[i]; const F& o = prevF[i]; if (!c.ok || !o.ok) continue;
        const int tab = (i == me) ? 0 : 1;
        const bool blockNow = c.outcome == 1 || c.outcome == 2, hitNow = c.outcome >= 3 && c.outcome <= 19;
        const bool oChg = c.outcome != o.outcome, mChg = c.moveId != o.moveId;
        const bool dmgChg = c.dmg > 0 && c.dmg != o.dmg && c.dmg < 100000;
        const bool block = blockNow && (oChg || mChg);
        const bool hit = !blockNow && (dmgChg || (hitNow && oChg));
        if (block) { Fire(i, EV_BLOCK, tab, f); comboUntil[i] = 0; comboN[i] = 0; }
        else if (hit) {
            if (now < comboUntil[i]) ++comboN[i]; else comboN[i] = 1;
            comboUntil[i] = now + 1.2;
            const long long atk = f[1 - i].atk; const int delta = c.dmg > o.dmg ? c.dmg - o.dmg : 0;
            const bool thr = atk == 6291466LL, ctr = c.outcome == 10 || c.outcome == 11;
            const bool launch = (InJuggle(c.outcome) && !InJuggle(o.outcome)) || (InAir(c.simple) && !InAir(o.simple));
            const bool screw = c.outcome == 4 || c.outcome == 5 || c.outcome == 7;
            const bool ground = c.outcome == 8 || c.outcome == 9;
            const bool side = c.outcome >= 14 && c.outcome <= 19;
            const bool crouch = c.outcome == 11 || c.outcome == 13 || c.outcome == 15 || c.outcome == 17 || c.outcome == 19;
            const bool big = delta >= cfg.bigDmg;
            const bool lowh = atk == 2097153LL, highh = atk == 10485765LL;
            const bool combo = comboN[i] >= std::max(2, cfg.comboAt);
            // one picture per hit: the first of these that matches AND is switched on wins; the plain hit is the last one
            struct Cand { bool m; int ev; };
            const Cand cands[] = {{thr, EV_THROW}, {launch, EV_LAUNCH}, {ctr, EV_COUNTER}, {screw, EV_SCREW}, {big, EV_BIG}, {ground, EV_GROUND}, {side, EV_SIDE}, {combo, EV_COMBO}, {crouch, EV_CROUCH}, {lowh, EV_LOW}, {highh, EV_HIGH}};
            bool fired = false;
            for (const Cand& cd : cands) { if (!cd.m) continue; if (!(PicturesWanted(tab, cd.ev) || SoundWanted(tab, cd.ev))) continue; fired = Fire(i, cd.ev, tab, f); if (fired) break; }
            if (!fired || !cfg.special) Fire(i, EV_HIT, tab, f);
        }
        if ((c.simple == 18 || c.simple == 19) && !(o.simple == 18 || o.simple == 19)) Fire(i, EV_WALL, tab, f);
    }
    prevF[0] = f[0]; prevF[1] = f[1];
}

// ---- drawing (called every frame from overlay::Init; cheap when nothing is on the screen)
inline void DrawAll(const ImVec2& disp, bool menuOpen) {
    if (parts.empty()) return;
    ImDrawList* dl = ((menuOpen && cfg.frontMenu) || cfg.layer == 1) ? ImGui::GetForegroundDrawList() : ImGui::GetBackgroundDrawList();   // layer 0 (default): behind the flying numbers and rings; 1: in front of them
    const double now = NowS(); const float kS = disp.y / 1080.0f, life = (float)std::clamp(cfg.life, 300, 3000) / 1000.0f;
    std::lock_guard<std::mutex> lk(dataMx);
    for (size_t i = 0; i < parts.size();) {
        P& p = parts[i]; const float pr = (float)((now - p.t0) / life);
        if (pr >= 1.0f || pr < 0.0f) { parts.erase(parts.begin() + i); continue; }
        ++i;
        ImVec2 c(p.sx * disp.x, p.sy * disp.y);
        if (p.hasW && cam) { const auto a = cam->project(p.w); if (a && std::abs(a->horizontal) <= 1.2f && std::abs(a->vertical) <= 1.2f) c = ImVec2(disp.x * 0.5f * (1.0f + a->horizontal), disp.y * 0.5f * (1.0f - a->vertical)); }
        float er = 26.0f * kS * std::clamp(cfg.size, 30, 400) / 100.0f * p.mul;
        const int ci = p.em >= kCustom ? p.em - kCustom : -1;
        float picMul = 1.0f, nudge = 0.0f; if (ci >= 0 && ci < static_cast<int>(pics.size())) { picMul = std::clamp(pics[ci].s.size, 30, 400) / 100.0f; nudge = static_cast<float>(pics[ci].s.nudge); }
        er *= picMul;
        { const float sgn = (cfg.mirror && p.tab == 1) ? -1.0f : 1.0f; const float step = er * 1.8f;
          switch (cfg.place) { case 1: c.x -= sgn * step; break; case 2: c.x += sgn * step; break; case 3: c.y -= step; break; case 4: c.y += step; break; default: break; } }
        c.x += cfg.offX * kS + p.jx * er * 1.3f * cfg.spread / 100.0f; c.y += cfg.offY * kS + nudge * kS + p.jy * er * 1.3f * cfg.spread / 100.0f;
        switch (cfg.fx) {
        case 1: er *= 1.0f + 0.7f * std::exp(-pr * 12.0f); break;
        case 2: c.y -= pr * er * 2.4f; break;
        case 3: c.x += std::sin(pr * 14.0f) * er * 0.5f; break;
        case 4: c.x += std::sin(pr * 160.0f) * er * 0.16f * (1.0f - pr); break;
        case 5: c.y -= std::fabs(std::sin(pr * 9.4247780f)) * er * 1.0f * (1.0f - pr); break;
        case 6: er *= 1.0f + 0.14f * std::sin(pr * 40.0f) * (1.0f - pr); break;
        default: break;
        }
        float al = pr > 0.65f ? (1.0f - pr) / 0.35f : 1.0f; al = std::clamp(al, 0.0f, 1.0f) * std::clamp(cfg.alpha, 10, 100) / 100.0f;
        if (cfg.backdrop) dl->AddCircleFilled(c, er * 1.1f, IM_COL32(0, 0, 0, (int)(110 * al)), 24);
        if (ci < 0) { emoji::Draw(dl, p.em, c, er, al); continue; }
        if (!atlasId || ci >= static_cast<int>(pics.size()) || !pics[ci].ok || pics[ci].w < 1 || pics[ci].h < 1) continue;   // the sheet is not on the GPU yet: nothing this time
        const float mx = static_cast<float>(std::max(pics[ci].w, pics[ci].h)); const float hw = er * pics[ci].w / mx, hh = er * pics[ci].h / mx;
        const float cx0 = static_cast<float>((ci % 8) * kCell), cy0 = static_cast<float>((ci / 8) * kCell), ox = (kCell - pics[ci].w) * 0.5f, oy = (kCell - pics[ci].h) * 0.5f;
        const ImVec2 uv0((cx0 + ox) / kAtlas, (cy0 + oy) / kAtlas), uv1((cx0 + ox + pics[ci].w) / kAtlas, (cy0 + oy + pics[ci].h) / kAtlas);
        dl->AddImage(atlasId, ImVec2(c.x - hw, c.y - hh), ImVec2(c.x + hw, c.y + hh), uv0, uv1, IM_COL32(255, 255, 255, static_cast<int>(255 * al)));
    }
}

// ---- settings (one section of the ini: the caller gives a writer / reader)
inline std::string PackSets() { std::string o; for (const auto& [n, s] : cfg.picSet) { if (n.find('|') != std::string::npos || n.find('<') != std::string::npos) continue; o += n + "|" + std::to_string(s.size) + "|" + std::to_string(s.nudge) + "|" + (s.on[0] ? "1" : "0") + "|" + (s.on[1] ? "1" : "0") + "<"; } return o; }
inline std::string PackSnd() { std::string o; for (const auto& [n, s] : cfg.sndSet) { if (n.find('|') != std::string::npos || n.find('<') != std::string::npos) continue; o += n + "|" + std::to_string(s.vol) + "<"; } return o; }
inline std::vector<std::string> SplitBy(const std::string& s, char d) { std::vector<std::string> v; std::string c; for (char ch : s) { if (ch == d) { v.push_back(c); c.clear(); } else c += ch; } v.push_back(c); return v; }
template <class W> inline void SaveTo(W w) {
    const auto b = [](bool v) { return std::string(v ? "true" : "false"); }; const auto t = [](int v) { return std::to_string(v); };
    w("on", b(cfg.on)); w("log", b(cfg.log)); w("frontMenu", b(cfg.frontMenu)); w("special", b(cfg.special)); w("backdrop", b(cfg.backdrop)); w("who", t(cfg.who)); w("layer", t(cfg.layer)); w("place", t(cfg.place)); w("mirror", b(cfg.mirror));
    w("size", t(cfg.size)); w("offX", t(cfg.offX)); w("offY", t(cfg.offY)); w("alpha", t(cfg.alpha)); w("life", t(cfg.life)); w("fx", t(cfg.fx));
    w("count", t(cfg.count)); w("spread", t(cfg.spread)); w("height", t(cfg.height)); w("where", t(cfg.where)); w("cool", t(cfg.cool)); w("comboAt", t(cfg.comboAt)); w("bigDmg", t(cfg.bigDmg));
    w("sndOn", b(cfg.sndOn)); w("sndAll", t(cfg.sndAll)); w("sndDelay", t(cfg.sndDelay)); w("sndNoCut", b(cfg.sndNoCut)); for (int i = 0; i < 5; ++i) w("key" + t(i), t(cfg.key[i]));
    w("picDir", cfg.picDir); w("sndDir", cfg.sndDir); w("picSet", PackSets()); w("sndSet", PackSnd());
    for (int s = 0; s < 2; ++s) {
        w("sideOn" + t(s), b(cfg.sideOn[s])); w("mask64" + t(s), std::to_string(cfg.mask[s])); w("sndSide" + t(s), b(cfg.sndSide[s]));
        for (int e = 0; e < kEv; ++e) {
            const std::string k = t(s) + "_" + t(e); w("evOn" + k, b(cfg.evOn[s][e])); w("pick" + k, t(cfg.pick[s][e])); w("evSize" + k, t(cfg.evSize[s][e])); w("pickName" + k, cfg.pickName[s][e]);
            w("sndEv" + k, b(cfg.sndEv[s][e])); w("sndPick" + k, t(cfg.sndPick[s][e])); w("sndName" + k, cfg.sndName[s][e]); w("sndVol" + k, t(cfg.sndVol[s][e]));
        }
    }
}
template <class R> inline void LoadFrom(R r) {   // r(key, default) -> string
    const auto bv = [&](const std::string& k, bool d) { return r(k, d ? "true" : "false") == "true"; };
    const auto iv = [&](const std::string& k, int d, int lo, int hi) { int v = d; try { v = std::stoi(r(k, std::to_string(d))); } catch (...) {} return std::clamp(v, lo, hi); };
    const auto nm = [&](const std::string& k) { std::string v = r(k, ""); if (v.size() > 200) v.clear(); return v; };
    const Cfg d;
    cfg.on = bv("on", false); cfg.log = bv("log", false); cfg.frontMenu = bv("frontMenu", true); cfg.special = bv("special", true); cfg.backdrop = bv("backdrop", false); cfg.who = iv("who", 0, 0, 2); cfg.layer = iv("layer", 0, 0, 1); cfg.place = iv("place", 0, 0, 4); cfg.mirror = bv("mirror", false);
    cfg.size = iv("size", d.size, 30, 400); cfg.offX = iv("offX", 0, -600, 600); cfg.offY = iv("offY", 0, -600, 600); cfg.alpha = iv("alpha", 100, 10, 100); cfg.life = iv("life", d.life, 300, 3000);
    cfg.fx = iv("fx", d.fx, 0, 6); cfg.count = iv("count", 1, 1, 5); cfg.spread = iv("spread", 100, 0, 300); cfg.height = iv("height", d.height, -100, 250); cfg.where = iv("where", 0, 0, 3); cfg.cool = iv("cool", d.cool, 0, 1500);
    cfg.comboAt = iv("comboAt", 3, 2, 10); cfg.bigDmg = iv("bigDmg", 25, 5, 200);
    cfg.sndOn = bv("sndOn", false); cfg.sndAll = iv("sndAll", 100, 0, 400); cfg.sndDelay = iv("sndDelay", 0, 0, 2000); cfg.sndNoCut = bv("sndNoCut", false); for (int i = 0; i < 5; ++i) cfg.key[i] = iv("key" + std::to_string(i), 0, 0, 2047);
    cfg.picDir = nm("picDir"); cfg.sndDir = nm("sndDir");
    cfg.picSet.clear(); for (const std::string& rec : SplitBy(r("picSet", ""), '<')) { const auto f = SplitBy(rec, '|'); if (f.size() != 5 || f[0].empty() || cfg.picSet.size() >= 200) continue; PicSet s; try { s.size = std::clamp(std::stoi(f[1]), 30, 400); s.nudge = std::clamp(std::stoi(f[2]), -300, 300); } catch (...) { continue; } s.on[0] = f[3] != "0"; s.on[1] = f[4] != "0"; cfg.picSet[f[0]] = s; }
    cfg.sndSet.clear(); for (const std::string& rec : SplitBy(r("sndSet", ""), '<')) { const auto f = SplitBy(rec, '|'); if (f.size() != 2 || f[0].empty() || cfg.sndSet.size() >= 100) continue; SndSet s; try { s.vol = std::clamp(std::stoi(f[1]), 0, 400); } catch (...) { continue; } cfg.sndSet[f[0]] = s; }
    for (int s = 0; s < 2; ++s) {
        const std::string ss = std::to_string(s); cfg.sideOn[s] = bv("sideOn" + ss, true); cfg.sndSide[s] = bv("sndSide" + ss, true);
        try { const std::string m64 = r("mask64" + ss, ""); if (!m64.empty()) cfg.mask[s] = std::stoull(m64) & emoji::kAllMask; else cfg.mask[s] = (std::stoull(r("mask" + ss, "1073741823")) & emoji::kOldMask) | (emoji::kAllMask & ~emoji::kOldMask); } catch (...) { cfg.mask[s] = emoji::kAllMask; }   // saved before v0.68_252: the pictures that did not exist then start ticked
        for (int e = 0; e < kEv; ++e) {
            const std::string k = ss + "_" + std::to_string(e);
            cfg.evOn[s][e] = bv("evOn" + k, true); cfg.pick[s][e] = iv("pick" + k, -1, -2, kCustom); if (cfg.pick[s][e] > emoji::kCount - 1 && cfg.pick[s][e] != kCustom) cfg.pick[s][e] = -1; cfg.evSize[s][e] = iv("evSize" + k, 100, 30, 400); cfg.pickName[s][e] = nm("pickName" + k);
            cfg.sndEv[s][e] = bv("sndEv" + k, false); cfg.sndPick[s][e] = iv("sndPick" + k, kSndDefault[e], 0, kCustom); if (cfg.sndPick[s][e] >= kBuiltinSnd && cfg.sndPick[s][e] != kCustom) cfg.sndPick[s][e] = kSndDefault[e]; cfg.sndVol[s][e] = iv("sndVol" + k, 100, 0, 400); cfg.sndName[s][e] = nm("sndName" + k);
        }
    }
}
inline std::string StateLine() {   // for the diagnostics (no file names, no paths)
    char b[640]; std::snprintf(b, sizeof b, "pictures %s (size %d%%, movement %d, place %d, shows for %d ms, %d picture(s) per hit, sides me/opponent %s/%s), sounds %s (%llu played), own pictures %d, own sounds %d, log %s; events seen/shown: hit %llu/%llu, block %llu/%llu, counter %llu/%llu, throw %llu/%llu, combo %llu/%llu, launcher %llu/%llu, wall %llu/%llu, screw %llu/%llu, ground %llu/%llu, side %llu/%llu, crouch %llu/%llu, big %llu/%llu, low %llu/%llu, high %llu/%llu, round %llu/%llu, match %llu/%llu",
        cfg.on ? "ON" : "off", cfg.size, cfg.fx, cfg.where, cfg.life, cfg.count, cfg.sideOn[0] ? "on" : "off", cfg.sideOn[1] ? "on" : "off", cfg.sndOn ? "ON" : "off", nSounds, static_cast<int>(pics.size()), static_cast<int>(snds.size()), cfg.log ? "on" : "off",
        nSeen[0], nShown[0], nSeen[1], nShown[1], nSeen[2], nShown[2], nSeen[3], nShown[3], nSeen[4], nShown[4], nSeen[5], nShown[5], nSeen[6], nShown[6], nSeen[7], nShown[7], nSeen[8], nShown[8], nSeen[9], nShown[9], nSeen[10], nShown[10], nSeen[11], nShown[11], nSeen[12], nShown[12], nSeen[13], nShown[13], nSeen[14], nShown[14], nSeen[15], nShown[15]);
    return b;
}
}   // namespace hitfx
