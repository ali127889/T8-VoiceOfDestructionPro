#pragma once
// VISUAL EFFECTS (v0.68_254, extended in 255): the settings and the data shared between the menu (render thread) and the engine part (game thread, Engine/mods/EffectControl.cpp).
// Windows-free on purpose (tested headless). Everything is OFF by default: with the master switch off the engine part does nothing at all.
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <deque>
#include <map>
#include <mutex>
#include <string>
#include <vector>

namespace vfx {

inline uint64_t NowMs() { return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count()); }

// What to do with one effect (found by its name; a name that starts with * matches every effect whose name CONTAINS the rest).
struct Rule {
    bool on = true;                    // this change is active
    bool hide = false;                 // the effect is not drawn
    bool kill = false;                 // the effect is stopped the moment it starts (stronger than hide)
    int scale = 100;                   // size in percent (10..400)
    bool col = false; float color[4] = {1.0f, 1.0f, 1.0f, 1.0f}; std::string colParam = "User.Color";   // a colour for one of the effect's own colour settings
    bool num = false; std::string numParam; int numVal = 100;                                          // a number (percent / 100) for one of the effect's own number settings
    int side = 0;                      // 0 everyone, 1 only fighter 1 (the left one at the start), 2 only fighter 2 - only when the effect belongs to a fighter
};
inline bool operator==(const Rule& a, const Rule& b) { return a.on == b.on && a.hide == b.hide && a.kill == b.kill && a.scale == b.scale && a.col == b.col && a.color[0] == b.color[0] && a.color[1] == b.color[1] && a.color[2] == b.color[2] && a.color[3] == b.color[3] && a.colParam == b.colParam && a.num == b.num && a.numParam == b.numParam && a.numVal == b.numVal && a.side == b.side; }

struct Move {
    std::string name, note, stamp;       // stamp = the game build it was made for
    bool on = true;
    std::map<std::string, Rule> rules;
};
struct Cfg {
    bool on = false;        // master switch (nothing happens while it is off)
    bool discover = true;   // list the effects that appear (needed to find their names); only runs while the master switch is on
    bool log = false;       // t8visualeffects.log
    bool describe = false;  // reserved
    int key[3] = {0, 0, 0}; // 0 master on / off, 1 mark this moment, 2 hide ALL effects on / off (the whole-game switch)
    std::map<std::string, Rule> rules;   // by effect name
    int autoOff = 0;        // when the Single effects switch turns itself off: see kAutoLabel / kAutoMin (default 0: off again when the game starts)
    int wholeAuto = 1;      // the same list for the WHOLE GAME switches (hide ALL effects, effect amount); default 1: they stay as chosen, also after a restart
    bool hideStage = true;  // do not list the stage's own always-present effects (names that start with NS_EF_ENV)
    std::vector<Move> moves;      // saved moves: a name and its own effect changes
};
inline Cfg cfg;

struct Stat { int total = 0; int active = 0; int starts = 0; uint64_t lastMs = 0; std::string owner; int side = -1; };   // per effect name
struct Ev { uint64_t ms = 0; std::string name, owner; int side = -1; };

inline std::mutex mx;                         // guards everything below and cfg.rules
inline std::map<std::string, Stat> stats;     // effects seen in this session
inline std::deque<Ev> events;                 // the last effect starts (newest at the back)
inline std::deque<std::string> logQ;          // log lines from the game thread, written out by the menu thread
inline std::string status = "not started";    // one line for the page
inline std::atomic<uint32_t> ver{1};          // counts changes of cfg (the engine part re-reads when it moves)
inline std::atomic<bool> markReq{false};
inline std::atomic<bool> surveyReq{false};    // "survey other effect types" pressed (answered in a fight, written to the log)      // "mark this moment" pressed
inline std::string describeReq;               // an effect name whose details should be written to the log (guarded by mx)
inline std::atomic<int> tracked{0}, activeNow{0}, changed{0};   // components known, effects running now, effects currently changed by a rule
inline std::atomic<int> marks{0};
inline std::atomic<bool> engineOk{false};
inline std::atomic<bool> inFightRaw{false};            // set by the engine part every frame
inline std::atomic<uint64_t> lastFrameMs{0};           // when it was set (a stale value counts as "no fight")
inline std::atomic<int> costUs100{0};                  // measured cost of the engine part per frame, in 1/100 microseconds (smoothed)
inline std::atomic<uint64_t> onSince{0};               // when the master switch was turned on (for the timer)
inline std::atomic<bool> autoOffFired{false};          // the timer switched it off (the menu shows a note)
inline bool FightNow() { return inFightRaw.load() && NowMs() - lastFrameMs.load() < 1500; }
inline const char* const kAutoLabel[] = {
    "Turn off when the game restarts", "Stay on, also after a restart", "Turn off when this fight or warm-up ends",
    "Turn off after 2 minutes", "Turn off after 5 minutes", "Turn off after 10 minutes", "Turn off after 15 minutes", "Turn off after 30 minutes",
    "Turn off after 1 hour", "Turn off after 2 hours", "Turn off after 4 hours" };
inline constexpr int kAutoCount = 11;
inline constexpr int kAutoMin[kAutoCount] = { 0, 0, 0, 2, 5, 10, 15, 30, 60, 120, 240 };

inline void Touch() { ver.fetch_add(1); }
inline void Log(const std::string& s) { if (!cfg.log) return; std::lock_guard<std::mutex> lk(mx); if (logQ.size() < 400) logQ.push_back(s); }
template <class F> inline void DrainLog(F f) { std::deque<std::string> q; { std::lock_guard<std::mutex> lk(mx); q.swap(logQ); } for (const auto& s : q) f(s); }
inline void AddEvent(const Ev& e) { std::lock_guard<std::mutex> lk(mx); events.push_back(e); while (events.size() > 200) events.pop_front(); }

inline const Rule* FindRule(const std::map<std::string, Rule>& rules, const std::string& name) {   // caller holds mx (or owns the copy)
    auto it = rules.find(name); if (it != rules.end()) return &it->second;
    std::string low = name; std::transform(low.begin(), low.end(), low.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    for (const auto& [k, r] : rules) {
        if (k.size() < 2 || k[0] != '*') continue; std::string part = k.substr(1); std::transform(part.begin(), part.end(), part.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        if (low.find(part) != std::string::npos) return &r;
    }
    return nullptr;
}

inline std::map<std::string, Rule> MergedRules() {   // the loose changes first, then the ones from every move that is switched on (a name already in the loose list wins)
    std::lock_guard<std::mutex> lk(mx); std::map<std::string, Rule> m = cfg.rules;
    for (const Move& mv : cfg.moves) { if (!mv.on) continue; for (const auto& [n, r] : mv.rules) if (r.on && !m.count(n)) m[n] = r; }
    return m;
}
inline void ResetRules() { std::lock_guard<std::mutex> lk(mx); cfg.rules.clear(); Touch(); }
inline void ResetAll() { { std::lock_guard<std::mutex> lk(mx); cfg.rules.clear(); cfg.moves.clear(); cfg.autoOff = 0; cfg.wholeAuto = 1; cfg.hideStage = true; stats.clear(); events.clear(); } cfg.on = false; cfg.discover = true; Touch(); }

inline std::string StateLine() {
    int n = 0, h = 0; { std::lock_guard<std::mutex> lk(mx); n = static_cast<int>(cfg.rules.size()); for (const auto& [k, r] : cfg.rules) if (r.on && r.hide) ++h; }
    size_t mv = 0; { std::lock_guard<std::mutex> lk(mx); mv = cfg.moves.size(); }
    char b[520]; std::snprintf(b, sizeof b, "visual effects %s (turn-off choice %d: %s), watching %s, %d change(s) saved (%d hide), %d saved move(s), engine %s, %d effect part(s) known, %d running now, %d changed now, %d mark(s), cost %.2f ms per frame | %s",
        cfg.on ? "ON" : "OFF", cfg.autoOff, kAutoLabel[std::clamp(cfg.autoOff, 0, kAutoCount - 1)], cfg.discover ? "ON" : "OFF", n, h, static_cast<int>(mv), engineOk.load() ? "ready" : "not ready", tracked.load(), activeNow.load(), changed.load(), marks.load(), costUs100.load() / 100000.0, status.c_str());
    return b;
}

// ---- settings (the caller gives a writer / reader for one ini section)
inline std::vector<std::string> SplitBy(const std::string& s, char d) { std::vector<std::string> v; std::string c; for (char ch : s) { if (ch == d) { v.push_back(c); c.clear(); } else c += ch; } v.push_back(c); return v; }
inline bool GoodName(const std::string& s) { return !s.empty() && s.size() <= 120 && s.find_first_of("|<>~\r\n") == std::string::npos; }
inline std::string PackRuleMap(const std::map<std::string, Rule>& rules) {   // caller holds mx
    std::string o;
    for (const auto& [n, r] : rules) {
        if (!GoodName(n) || !GoodName(r.colParam) || (!r.numParam.empty() && !GoodName(r.numParam))) continue;
        char b[160]; std::snprintf(b, sizeof b, "|%d|%d|%d|%d|%.3f|%.3f|%.3f|%.3f|", r.on ? 1 : 0, r.hide ? 1 : 0, r.scale, r.col ? 1 : 0, r.color[0], r.color[1], r.color[2], r.color[3]);
        char c[48]; std::snprintf(c, sizeof c, "|%d|", r.num ? 1 : 0); char d[64]; std::snprintf(d, sizeof d, "|%d|%d|%d", r.numVal, r.side, r.kill ? 1 : 0);
        o += n + b + r.colParam + c + r.numParam + d + "<";
    }
    return o;
}
inline void UnpackRuleMap(const std::string& text, std::map<std::string, Rule>& out) {   // caller holds mx
    for (const std::string& rec : SplitBy(text, '<')) {
        const auto f = SplitBy(rec, '|'); if ((f.size() != 14 && f.size() != 15) || f[0].empty() || out.size() >= 200) continue;   // name + 13 fields (+ kill)
        Rule x; try {
            x.on = f[1] == "1"; x.hide = f[2] == "1"; x.scale = std::clamp(std::stoi(f[3]), 10, 400); x.col = f[4] == "1";
            for (int i = 0; i < 4; ++i) x.color[i] = std::clamp(std::stof(f[5 + i]), 0.0f, 4.0f);
            x.colParam = f[9].empty() ? std::string("User.Color") : f[9]; x.num = f[10] == "1"; x.numParam = f[11]; x.numVal = std::clamp(std::stoi(f[12]), 0, 1000); x.side = std::clamp(std::stoi(f[13]), 0, 2);
            x.kill = f.size() == 15 && f[14] == "1";
        } catch (...) { continue; }
        if (GoodName(f[0])) out[f[0]] = x;
    }
}
inline std::string CleanText(std::string s) { for (char& ch : s) if (ch == '|' || ch == '<' || ch == '>' || ch == '~' || ch == ';' || ch == '\r' || ch == '\n') ch = ' '; if (s.size() > 80) s.resize(80); return s; }
inline std::string PackRules() { std::lock_guard<std::mutex> lk(mx); return PackRuleMap(cfg.rules); }
inline std::string PackMoves() {   // a move = name ~ note ~ stamp ~ on ~ rules, moves joined by >
    std::string o; std::lock_guard<std::mutex> lk(mx);
    for (const Move& m : cfg.moves) o += CleanText(m.name) + "~" + CleanText(m.note) + "~" + CleanText(m.stamp) + "~" + (m.on ? "1" : "0") + "~" + PackRuleMap(m.rules) + ">";
    return o;
}
inline void UnpackMoves(const std::string& text) {   // caller holds mx
    cfg.moves.clear();
    for (const std::string& rec : SplitBy(text, '>')) {
        const auto f = SplitBy(rec, '~'); if (f.size() != 5 || f[0].empty() || cfg.moves.size() >= 60) continue;
        Move m; m.name = f[0]; m.note = f[1]; m.stamp = f[2]; m.on = f[3] == "1"; UnpackRuleMap(f[4], m.rules); cfg.moves.push_back(std::move(m));
    }
}
template <class W> inline void SaveTo(W w) {
    const auto b = [](bool v) { return std::string(v ? "true" : "false"); };
    w("vfxOn", b(cfg.on)); w("vfxDiscover", b(cfg.discover)); w("vfxLog", b(cfg.log)); w("vfxKey0", std::to_string(cfg.key[0])); w("vfxKey1", std::to_string(cfg.key[1])); w("vfxKey2", std::to_string(cfg.key[2])); w("vfxWholeAuto", std::to_string(cfg.wholeAuto)); w("vfxAutoV", "3"); w("vfxWholeV", "1"); w("vfxRules", PackRules()); w("vfxMoves", PackMoves()); w("vfxAuto", std::to_string(cfg.autoOff)); w("vfxHideStage", b(cfg.hideStage));
}
template <class R> inline void LoadFrom(R r) {   // r(key, default) -> string
    const auto bv = [&](const std::string& k, bool d) { return r(k, d ? "true" : "false") == "true"; };
    const auto iv = [&](const std::string& k, int d, int lo, int hi) { int v = d; try { v = std::stoi(r(k, std::to_string(d))); } catch (...) {} return std::clamp(v, lo, hi); };
    cfg.autoOff = iv("vfxAuto", 0, 0, kAutoCount - 1); if (r("vfxAutoV", "") != "3") cfg.autoOff = 0;   // builds 261 and 262 briefly defaulted to 1: back to the default once
    cfg.wholeAuto = iv("vfxWholeAuto", 1, 0, kAutoCount - 1); if (r("vfxWholeV", "") != "1" && cfg.wholeAuto == 0) cfg.wholeAuto = 1;   // build 261 saved 0 as its default: moved to the new default once cfg.key[2] = iv("vfxKey2", 0, 0, 2047); cfg.hideStage = bv("vfxHideStage", true);
    cfg.on = cfg.autoOff == 1 ? bv("vfxOn", false) : false;   // only "stay on, also after a restart" brings the switch back on; everything else starts off with the game
    cfg.discover = bv("vfxDiscover", true); cfg.log = bv("vfxLog", false); cfg.key[0] = iv("vfxKey0", 0, 0, 2047); cfg.key[1] = iv("vfxKey1", 0, 0, 2047);
    std::lock_guard<std::mutex> lk(mx); cfg.rules.clear(); UnpackRuleMap(r("vfxRules", ""), cfg.rules); UnpackMoves(r("vfxMoves", ""));
    Touch();
}

}   // namespace vfx
