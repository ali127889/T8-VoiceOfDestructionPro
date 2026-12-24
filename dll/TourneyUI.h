#pragma once
// TOURNAMENT & TOOLS chapter (left menu). Included INSIDE namespace menu, after MatchesUI.h (which holds the shared on-screen box code).
// A set / score keeper for tournaments and friendly sets: names, round, first-to-N, score keys, a timer, a notes banner, a winner banner,
// a coin flip and random picks, a log of finished sets and optional text files for streaming tools. Everything is OFF by default.
#include <random>

inline gfx::LogCh logTt{L"t8tournament.log", "TOURNAMENT & TOOLS", "Tournament log"};
struct TtSet { long long t = 0; std::string round, p1, p2, winner; int s1 = 0, s2 = 0, ft = 2; std::string note; bool off = false; uint64_t opp = 0, me = 0; };   // off: the set was scored from offline fights; opp: the opponent's Steam ID (online sets), for the picture in the Sets log
static std::vector<TtSet> ttSets; static bool ttSetsLoaded = false; static std::string ttStatus;
static bool ttFreshHidden = false, ttFreshInit = false, ttSerEndOff = false; static uint64_t ttSerEndAt = 0;   // ttFreshHidden: the game just started, the scoreboard waits for the first game / a new set
static bool ttHideAll = false, ttSerEnded = false;   // ttHideAll: every box hidden by the hotkey (the tools keep working); ttSerEnded: the last series is finished, its score stays on screen until the next one starts
static bool ttOver = false; static int ttWinner = 0; static bool ttLastLogged = false; static uint64_t ttOverAt = 0, ttPreviewUntil = 0, ttToastUntil = 0, ttPvBox[4] = {0, 0, 0, 0};   // ttPvBox: the preview of ONE box (0 scoreboard, 1 timer, 2 notes, 3 winner); ttPreviewUntil shows all four
static std::vector<OvLine> ttToast; static std::vector<std::string> ttHistory;
static bool ttTmRun = false, ttTmDone = false; static uint64_t ttTmBase = 0, ttTmAccum = 0, ttTmFlashUntil = 0;

static std::filesystem::path TtDir() { return Ex.tt.dir.empty() ? SettingsDir() / "tournament" : std::filesystem::path(WidenUtf8(Ex.tt.dir)); }
static std::filesystem::path TtSetsFile() { return TtDir() / "t8_sets.tsv"; }
static std::filesystem::path TtObsDir() { return TtDir() / "obs"; }
static std::wstring TtLogDir() { return OvDirOf(Ex.tt.logDir); }
static void TtRosterAdd(const std::string& name); static void TtAddSetWith(const std::string& name, int side); static char ttFindBuf[64] = {};
static std::string TtShort(const std::string& s) { const size_t m = static_cast<size_t>(Ex.tt.sbMax); return OvUtf8Count(s) > m ? OvUtf8Cut(s, m > 1 ? m - 1 : 1) + "." : s; }
static const char* kTtRounds[] = {"", "Pools", "Winners Round 1", "Winners Round 2", "Winners Quarter-Final", "Winners Semi-Final", "Winners Final", "Losers Round 1", "Losers Round 2", "Losers Quarter-Final", "Losers Semi-Final", "Losers Final", "Grand Final", "Grand Final Reset", "Friendly set", "Top 8", "Top 4"};
static int TtFt() { return Ex.tt.firstTo <= 0 ? 1000000 : Ex.tt.firstTo; }   // 0 = unlimited: the set never finishes by itself
static void TtSetLogSwitch();
static std::string TtFormatOf(int ft) { if (ft == -1) return "Series"; if (ft == 0) return "Unlimited"; return ft <= 5 ? "Best of " + std::to_string(ft * 2 - 1) : "First to " + std::to_string(ft); }
static std::string TtFormat() { const int ft = Ex.tt.firstTo; if (ft == -1) return "Series"; if (ft == 0) return "Unlimited"; return ft <= 5 ? "Best of " + std::to_string(ft * 2 - 1) : "First to " + std::to_string(ft); }
static long long TtNow() { return static_cast<long long>(std::time(nullptr)); }

// ---------------------------------------------------------------- hotkeys (ids 56..65), see NewKeyPtr in MatchesUI.h
static int* TtKeyPtr(int id) { TtCfg& t = Ex.tt; switch (id) { case 56: return &t.kP1Up; case 57: return &t.kP1Dn; case 58: return &t.kP2Up; case 59: return &t.kP2Dn; case 60: return &t.kNew; case 61: return &t.kTm; case 62: return &t.kTmReset; case 63: return &t.kSb; case 64: return &t.kCoin; case 65: return &t.kPick; case 77: return &t.kSetLog; case 84: return &t.kCycle; case 85: return &t.kRefresh; case 86: return &t.kPics; case 74: return &t.kTmBox; case 75: return &t.kNtBox; case 76: return &t.kWnBox; case 70: return &t.kHide; case 71: return &t.kMaster; default: return nullptr; } }
static const char* TtKeyName(int id) { switch (id) { case 56: return "add a point to player 1"; case 57: return "take a point from player 1"; case 58: return "add a point to player 2"; case 59: return "take a point from player 2"; case 60: return "start a new set (scores to 0)"; case 61: return "start / pause the timer"; case 62: return "reset the timer"; case 63: return "show / hide the scoreboard"; case 64: return "flip a coin"; case 65: return "pick something from my random list"; case 77: return "switch the Sets log on / off"; case 84: return "scoreboard: cycle through the last 5 scores"; case 85: return "scoreboard: refresh all names and pictures"; case 86: return "scoreboard: show / hide the pictures (online and offline)"; case 74: return "show / hide the timer box"; case 75: return "show / hide the notes banner"; case 76: return "show / hide the winner banner"; case 70: return "show / hide ALL tournament boxes"; case 71: return "turn the tournament tools on / off"; default: return "another action"; } }

// ---------------------------------------------------------------- sets log
static bool TtSaveSets();
static void TtTrimSets() {   // oldest sets go when over the limit; a bulk trim asks first (see TrimMayRun)
    if (Ex.tt.setNoLimit) return; const int over = static_cast<int>(ttSets.size()) - Ex.tt.setKeep; if (over <= 0) return;
    if (!TrimMayRun(2, "sets log", static_cast<int>(ttSets.size()), Ex.tt.setKeep, over, []() { TtTrimSets(); TtSaveSets(); }, []() { return TtSetsFile(); })) return;
    ttSets.erase(ttSets.begin(), ttSets.begin() + (std::min)(static_cast<size_t>(over), ttSets.size()));
}
static bool TtSaveSets() {
    std::string out = "#T8 sets v1\n";
    for (const auto& s : ttSets) out += std::to_string(s.t) + "\t" + std::to_string(s.s1) + "\t" + std::to_string(s.s2) + "\t" + std::to_string(s.ft) + "\t" + OvClean(s.round) + "\t" + OvClean(s.p1) + "\t" + OvClean(s.p2) + "\t" + OvClean(s.winner) + "\t" + OvClean(s.note) + "\t" + (s.off ? "1" : "0") + "\t" + std::to_string(s.opp) + "\t" + std::to_string(s.me) + "\n";
    OvWriteFileAsync(TtSetsFile(), out); return true;
}
static void TtLoadSets() {
    ttSetsLoaded = true; ttSets.clear(); std::ifstream in(TtSetsFile(), std::ios::binary); if (!in) return; std::string line;
    while (std::getline(in, line) && ttSets.size() < 20000) {
        while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) line.pop_back(); if (line.empty() || line[0] == '#') continue;
        std::vector<std::string> f; size_t a = 0; while (true) { const size_t b = line.find('\t', a); f.push_back(line.substr(a, b == std::string::npos ? std::string::npos : b - a)); if (b == std::string::npos) break; a = b + 1; }
        if (f.size() < 8) continue; try { TtSet s; s.t = std::stoll(f[0]); s.s1 = std::stoi(f[1]); s.s2 = std::stoi(f[2]); s.ft = std::stoi(f[3]); s.round = f[4]; s.p1 = f[5]; s.p2 = f[6]; s.winner = f[7]; if (f.size() > 8) s.note = f[8]; s.off = f.size() > 9 && f[9] == "1"; if (f.size() > 10) s.opp = std::strtoull(f[10].c_str(), nullptr, 10); if (f.size() > 11) s.me = std::strtoull(f[11].c_str(), nullptr, 10); ttSets.push_back(s); } catch (...) {}
    }
}
static void TtEnsureSets() { if (!ttSetsLoaded) TtLoadSets(); }

// ---------------------------------------------------------------- set control
static void TtToastShow(const std::vector<OvLine>& lines, double secs) { ttToast = lines; ttToastUntil = GetTickCount64() + static_cast<uint64_t>(secs * 1000); }
static bool ttSetOff = false;   // this set got a point from an offline fight
static uint64_t ttOppKey = 0;   // the opponent of the online match / series that is running (0 offline): written into the set when it is logged, for the picture in the Sets log

// ---------------------------------------------------------------- scoreboard names and pictures (identities of the two scoreboard sides)
// Identities are captured per SET: they refresh while a fight / match is running and stay frozen in the warm-up after an online match.
// Index 0 / 1 = scoreboard player 1 / 2. "me" is the side Ex.tt.meSide. Pictures are CPU images (VoiceChat::Avatar); a null picture is drawn as the ? picture.
struct TtIdent { std::string name; std::shared_ptr<const VoiceChat::Avatar> pic; bool me = false; };   // me: this identity is ME (it travels with the identity when the players are swapped, so the hide switches stay right)
static TtIdent ttId[2]; static bool ttIdHave = false, ttIdOnline = false, ttIdLocked = false, ttIdForce = false;   // ttIdLocked: an online match just ended (warm-up), identities and score are kept
struct TtPrev { TtIdent id[2]; int s1 = 0, s2 = 0; bool online = false; long long t = 0; };
static std::vector<TtPrev> ttPrev; static bool ttRecDone = false; static int ttPrevView = 0; static uint64_t ttPrevUntil = 0;   // the last 5 scores (newest first, kept until the game closes); ttPrevView 0 = live, 1..5 = showing that one
static void TtRecordPrev() {   // the finished series / set goes on the last-5 list
    const TtCfg& t = Ex.tt; if (t.s1 + t.s2 <= 0) return;
    TtPrev p; p.id[0] = ttId[0]; p.id[1] = ttId[1]; p.s1 = t.s1; p.s2 = t.s2; p.online = ttIdOnline; p.t = static_cast<long long>(std::time(nullptr));
    ttPrev.insert(ttPrev.begin(), p); if (ttPrev.size() > 5) ttPrev.resize(5); ttRecDone = true;
}
static std::string TtName(int side) {   // the raw name of a scoreboard side (the display code applies the hide switches); before the first capture: the names typed on the Set tab
    const std::string& n = ttIdHave ? ttId[side & 1].name : (side == 0 ? Ex.tt.p1 : Ex.tt.p2);
    return n.empty() ? std::string(side == 0 ? "Player 1" : "Player 2") : n;
}
static long long ttPendT = 0; static uint64_t ttPendMatch = 0, ttPendUntil = 0, ttIdMatch = 0;   // a set was logged while a name was still the 'Player' placeholder: it is corrected once the real Steam name arrives (same match only)
static void TtNotePending(const TtSet& s) { if (s.off) { ttPendT = 0; return; } ttPendT = (s.p1 == "Player" || s.p2 == "Player") ? s.t : 0; ttPendMatch = ttIdMatch; ttPendUntil = GetTickCount64() + 120000; }
static bool TtSetLogWanted() { return Ex.tt.setLog && (!ttSetOff || Ex.tt.offSets); }
static void TtLogOpenSet(const char* why) {   // a set that never finished (first to 7 left at 4 - 2, or an unlimited / series score that was reset by hand): kept with a note, so nothing played is lost
    TtCfg& t = Ex.tt; if (!t.master || !TtSetLogWanted() || ttOver || t.s1 + t.s2 == 0) return; const int ft = t.firstTo;
    if (ft > 0 && (std::max)(t.s1, t.s2) >= ft) return;   // it was finished (and logged by TtFinishSet)
    if (ft == -1 && (!t.setSeries || ttSerEnded)) return;   // a series is logged when it ends
    TtEnsureSets(); TtSet st; st.off = ttSetOff; st.opp = ttSetOff ? 0 : ttOppKey; st.me = Ex.tt.myKey; st.t = TtNow(); st.round = t.round; st.p1 = TtName(0); st.p2 = TtName(1); st.s1 = t.s1; st.s2 = t.s2; st.ft = ft; st.winner = t.s1 == t.s2 ? "" : TtName(t.s1 > t.s2 ? 0 : 1);
    st.note = std::string("(not finished: ") + why + ")"; ttSets.push_back(st); TtNotePending(st); TtTrimSets(); TtSaveSets();
    gfx::LogLine(logTt, "unfinished set logged (%s): %d - %d, format %s", why, t.s1, t.s2, TtFormatOf(ft).c_str());
}
static void TtFinishSet(int side) {
    ttOver = true; ttWinner = side; ttOverAt = GetTickCount64(); ttLastLogged = false; if (!ttRecDone) TtRecordPrev();
    gfx::LogLine(logTt, "set finished: %s wins %d-%d (%s)", side == 0 ? "player 1" : "player 2", Ex.tt.s1, Ex.tt.s2, TtFormat().c_str());
    Notify("SET FINISHED", (HideName(TtName(side)) + " wins " + std::to_string(Ex.tt.s1) + " - " + std::to_string(Ex.tt.s2)).c_str(), 5);
    if (Ex.tt.setLog && (!ttSetOff || Ex.tt.offSets)) { TtEnsureSets(); TtSet s; s.off = ttSetOff; s.opp = ttSetOff ? 0 : ttOppKey; s.me = Ex.tt.myKey; s.t = TtNow(); s.round = Ex.tt.round; s.p1 = TtName(0); s.p2 = TtName(1); s.s1 = Ex.tt.s1; s.s2 = Ex.tt.s2; s.ft = Ex.tt.firstTo; s.winner = TtName(side);
        ttSets.push_back(s); TtNotePending(s); TtTrimSets(); TtSaveSets(); ttLastLogged = true; }
}
static void TtNewSet() { TtLogOpenSet("a new set was started"); if (!ttRecDone) TtRecordPrev(); ttRecDone = false; ttIdLocked = false; ttIdHave = false; ttFreshHidden = false; ttSetOff = false; Ex.tt.s1 = Ex.tt.s2 = 0; ttOver = false; ttWinner = 0; ttLastLogged = false; SaveAllSettings(); gfx::LogLine(logTt, "new set: scores back to 0"); }
static void TtPoint(int side, int delta) {
    TtCfg& t = Ex.tt; ttFreshHidden = false; int& sc = side == 0 ? t.s1 : t.s2; const int before = sc; sc = std::clamp(sc + delta, 0, 999); if (sc == before) return;
    if (ttRecDone && !ttPrev.empty()) { ttPrev.erase(ttPrev.begin()); } ttRecDone = false;   // a correction after the set was recorded: it is recorded again when it ends
    gfx::LogLine(logTt, "score %d - %d (player %d %+d)", t.s1, t.s2, side + 1, delta);
    if (ttOver && (t.s1 < TtFt() && t.s2 < TtFt())) {   // a correction after the set was finished: take it back
        ttOver = false; TtEnsureSets(); if (ttLastLogged && !ttSets.empty()) { ttSets.pop_back(); TtSaveSets(); gfx::LogLine(logTt, "the last logged set was taken back"); } ttLastLogged = false;
    }
    if (!ttOver && sc >= TtFt()) TtFinishSet(side);
    SaveAllSettings(); MhSetPointHook(side, delta);
}
static bool TtSeriesOn(bool offline) { return Ex.tt.master && Ex.tt.firstTo == -1 && (offline ? Ex.tt.serOff : Ex.tt.serOn); }
static void TtSeriesStart(bool offline) {   // a new opponent (online) or a new offline match (after the menus) begins: the score starts again from 0 (reset choice 0, the default)
    ttFreshHidden = false;   // a match began: the scoreboard may show
    ttOppKey = offline ? 0 : mhCur.opp;   // who this online series is against (the picture in the Sets log)
    if (!offline) { uint64_t mine = 0; { std::lock_guard lk(VoiceChat::presentationMutex); mine = VoiceChat::matchVoicePair.local; } if (mine && (mine >> 32) == 0x01100001ull && mine != Ex.tt.myKey) { Ex.tt.myKey = mine; SaveAllSettings(); } }   // my own Steam ID (the 'You' picture in the Sets log)
    if (!TtSeriesOn(offline)) return;
    if (Ex.tt.resetMode >= 2) { ttSerEnded = false; if (!offline) ttIdLocked = false; return; }   // 'only when I press New set' / 'only when the game starts': nothing resets by itself
    if (offline && ttSerEnded && !ttSerEndOff && Ex.tt.endOn != 4) return;   // back in the warm-up after an online series: that is not a new match, the score stays (until the next opponent), as the choice below says
    if (offline && ttIdLocked && Ex.tt.endOn != 4) return;   // the same, when the online series was never marked ended (it is kept until a new opponent or New set)
    if (Ex.tt.s1 || Ex.tt.s2 || ttOver || ttSerEnded) { gfx::LogLine(logTt, "series: a new %s series starts, the score goes back to 0", offline ? "offline" : "online"); TtNewSet(); }
    ttSerEnded = false;
}
static void TtSeriesEnd(bool offline) {   // the opponent is gone (back in warm-up) or the offline fight was left: the score is logged (if the set log is on) and stays on screen until the next series starts
    if (!TtSeriesOn(offline) || Ex.tt.resetMode >= 2) return;   // (reset choice 2 / 3: the score is logged when a new set is started)
    if (ttSerEnded && !(ttSerEndOff && !offline)) return;   // an online end may replace an offline 'end' (it was only the warm-up fight stopping)
    ttSerEnded = true; ttSerEndOff = offline; ttSerEndAt = GetTickCount64(); TtCfg& t = Ex.tt;
    gfx::LogLine(logTt, "series ended at %d - %d (%s)", t.s1, t.s2, offline ? "offline" : "online");
    if (!ttRecDone) TtRecordPrev();
    if (t.s1 + t.s2 > 0 && t.setLog && t.setSeries && (!ttSetOff || t.offSets)) {
        TtEnsureSets(); TtSet st; st.off = ttSetOff; st.opp = ttSetOff ? 0 : ttOppKey; st.me = Ex.tt.myKey; st.t = TtNow(); st.round = t.round; st.p1 = TtName(0); st.p2 = TtName(1); st.s1 = t.s1; st.s2 = t.s2; st.ft = -1; st.winner = t.s1 == t.s2 ? "" : TtName(t.s1 > t.s2 ? 0 : 1);
        st.note = std::string("(series, ") + (offline ? "offline" : "online") + ")"; ttSets.push_back(st); TtNotePending(st); TtTrimSets(); TtSaveSets(); }
    if (t.resetMode == 1 || (offline ? t.endOff : t.endOn) == 3) TtNewSet();   // 'back to 0 after every match' / 'clear it to 0 - 0 right away': the score was logged above, the box stays and shows 0 - 0
}
static void TtOfflinePoint(int side) {   // an offline fight was won by game player 'side' (0 or 1): the point goes to the same scoreboard side
    if (!Ex.tt.master) return;
    if (ttIdLocked && Ex.tt.firstTo == -1) { gfx::LogLine(logTt, "offline link: a warm-up fight after an online match does not change its score"); return; }
    if (ttOver) { gfx::LogLine(logTt, "offline link: the set is already finished, no point added"); return; }
    gfx::LogLine(logTt, "offline link: point to player %d", side + 1); ttSetOff = true; TtPoint(side, 1);
}
static void TtLinkFromResult(int result) {
    if (!Ex.tt.master) return;   // a match I marked as win / loss also adds the point (only called when 'match result -> set score' is ticked)
    if (result != 1 && result != 2) return; const int me = Ex.tt.meSide ? 1 : 0; const int side = result == 1 ? me : 1 - me;
    if (ttOver) { gfx::LogLine(logTt, "result link: the set is already finished, no point added"); return; }
    gfx::LogLine(logTt, "result link: my match was a %s, point to player %d", result == 1 ? "win" : "loss", side + 1); TtPoint(side, 1);
}
static std::vector<OvLine> TtAskLines() {
    std::vector<OvLine> L; if (!Ex.tt.askWinner) return L; const TtCfg& t = Ex.tt;
    auto kn = [](int k) { return k ? HotkeyName(k) : std::string("(no key)"); };
    L.push_back({"POINT TO:  " + kn(t.kP1Up) + " = " + HideName(TtShort(TtName(0))) + "   /   " + kn(t.kP2Up) + " = " + HideName(TtShort(TtName(1))), -1, 1.0f});
    return L;
}
static void TtSwapPlayers() { std::swap(Ex.tt.p1, Ex.tt.p2); std::swap(ttId[0], ttId[1]); std::swap(Ex.tt.s1, Ex.tt.s2); if (ttOver) ttWinner = 1 - ttWinner; SaveAllSettings(); gfx::LogLine(logTt, "players swapped"); }
static std::mt19937& TtRng() { static std::mt19937 g{std::random_device{}()}; return g; }
static std::vector<std::string> TtSplitList(const std::string& s) { std::vector<std::string> v; std::string cur; for (char c : s) { if (c == '\n' || c == '|' || c == ';') { while (!cur.empty() && cur.back() == ' ') cur.pop_back(); if (!cur.empty()) v.push_back(cur); cur.clear(); } else if (c != '\r' && !(cur.empty() && c == ' ')) cur += c; } while (!cur.empty() && cur.back() == ' ') cur.pop_back(); if (!cur.empty()) v.push_back(cur); return v; }
static void TtResult(const std::string& title, const std::string& what) {
    ttHistory.insert(ttHistory.begin(), title + ": " + what); if (ttHistory.size() > 8) ttHistory.resize(8);
    TtToastShow({{title, 0x9FB4C8, 0.7f}, {what, -1, 1.3f}}, 6); Notify(title.c_str(), HideName(what).c_str(), 4); gfx::LogLine(logTt, "%s: %s", title.c_str(), what.c_str());
}
static void TtCoin() { const bool heads = TtRng()() & 1; TtResult("COIN FLIP", std::string(heads ? "HEADS" : "TAILS") + "  -  " + TtName(heads ? 0 : 1)); }
static void TtPickList() { const auto v = TtSplitList(Ex.tt.picks); if (v.empty()) { Notify("RANDOM LIST IS EMPTY", "Type some entries (one per line) in TOURNAMENT & TOOLS > Tools.", 3); return; } TtResult("RANDOM PICK", v[TtRng()() % v.size()]); }
static void TtPickCharacter() {
    std::vector<std::string> names; for (const auto& f : mvs::roster) if (!f.name.empty() && std::find(names.begin(), names.end(), f.name) == names.end()) names.push_back(f.name);
    if (names.empty()) { Notify("NO CHARACTER LIST", "The character list comes from the moveset engine (MOVESETS chapter).", 3); return; }
    TtResult("RANDOM CHARACTER", names[TtRng()() % names.size()]);
}

// ---------------------------------------------------------------- timer
static uint64_t TtTotalMs() { return static_cast<uint64_t>(Ex.tt.tmMin * 60 + Ex.tt.tmSec) * 1000; }
static uint64_t TtElapsed(uint64_t now) { return ttTmAccum + (ttTmRun ? now - ttTmBase : 0); }
static void TtTimerToggle() {
    const uint64_t now = GetTickCount64();
    if (ttTmRun) { ttTmAccum += now - ttTmBase; ttTmRun = false; gfx::LogLine(logTt, "timer paused"); return; }
    if (ttTmDone) { ttTmAccum = 0; ttTmDone = false; }
    ttTmBase = now; ttTmRun = true; gfx::LogLine(logTt, "timer started");
}
static void TtTimerReset() { ttTmRun = false; ttTmDone = false; ttTmAccum = 0; ttTmFlashUntil = 0; gfx::LogLine(logTt, "timer reset"); }
static std::string TtTimerText(uint64_t now) {
    uint64_t ms = TtElapsed(now); if (Ex.tt.tmMode == 0) { const uint64_t tot = TtTotalMs(); ms = ms >= tot ? 0 : tot - ms; }
    const uint64_t secs = (Ex.tt.tmMode == 0 ? (ms + 999) / 1000 : ms / 1000); char b[24]; snprintf(b, sizeof b, "%02llu:%02llu", static_cast<unsigned long long>(secs / 60), static_cast<unsigned long long>(secs % 60)); return b;
}
static void TtTimerTick(uint64_t now) {
    if (!ttTmRun || Ex.tt.tmMode != 0) return;
    if (TtElapsed(now) >= TtTotalMs()) { ttTmAccum = TtTotalMs(); ttTmRun = false; ttTmDone = true; ttTmFlashUntil = now + 6000; gfx::LogLine(logTt, "timer finished"); Notify("TIME IS UP", "The timer reached 00:00.", 4); if (Ex.tt.tmBeep) MessageBeep(MB_ICONEXCLAMATION); }
}

// ---------------------------------------------------------------- the ? picture, the picture library (4 lists x 10), WIC import, PNG writer for OBS
static std::shared_ptr<const VoiceChat::Avatar> TtQAvatar() {   // generated once: a grey disc with a ?  (console players, failures, "Player")
    static std::shared_ptr<const VoiceChat::Avatar> q = [] {
        auto a = std::make_shared<VoiceChat::Avatar>(); a->resolution = 64; a->rgba.assign(64 * 64 * 4, 255);
        for (int i = 0; i < 64 * 64; ++i) { a->rgba[i * 4] = 70; a->rgba[i * 4 + 1] = 80; a->rgba[i * 4 + 2] = 98; }
        static const char* g[7] = {" ### ", "#   #", "    #", "   # ", "  #  ", "     ", "  #  "};
        for (int gy = 0; gy < 7; ++gy) for (int gx = 0; gx < 5; ++gx) if (g[gy][gx] == '#') for (int dy = 0; dy < 6; ++dy) for (int dx = 0; dx < 6; ++dx) {
            const int x = 17 + gx * 6 + dx, y = 11 + gy * 6 + dy; uint8_t* p = &a->rgba[(static_cast<size_t>(y) * 64 + x) * 4]; p[0] = 215; p[1] = 225; p[2] = 240;
        }
        return std::shared_ptr<const VoiceChat::Avatar>(a);
    }();
    return q;
}
static std::filesystem::path TtAvDir() { return SettingsDir() / "avatars"; }
static std::map<std::string, std::shared_ptr<const VoiceChat::Avatar>> ttAvCache;   // file name -> picture (null = unreadable: shown as ?)
static std::shared_ptr<const VoiceChat::Avatar> TtAvLoad(const std::string& f) {
    if (f.empty() || f.find_first_of("\\/:") != std::string::npos) return nullptr;
    const auto it = ttAvCache.find(f); if (it != ttAvCache.end()) return it->second;
    std::shared_ptr<const VoiceChat::Avatar> res;
    try {
        std::ifstream in(TtAvDir() / f, std::ios::binary); char hdr[4] = {};
        if (in && in.read(hdr, 4) && memcmp(hdr, "T8A1", 4) == 0) { auto a = std::make_shared<VoiceChat::Avatar>(); a->resolution = 64; a->rgba.resize(64 * 64 * 4); in.read(reinterpret_cast<char*>(a->rgba.data()), static_cast<std::streamsize>(a->rgba.size())); if (in.gcount() == static_cast<std::streamsize>(a->rgba.size())) res = a; }
    } catch (...) {}
    if (!res) gfx::LogLine(logTt, "picture file %s could not be read (the ? picture is used)", f.c_str());
    ttAvCache[f] = res; return res;
}
static bool TtDecodePicture(const std::wstring& path, std::vector<uint8_t>& out) {   // any picture the system can read (png, jpg, bmp, gif ...) -> 64 x 64 RGBA, centre-cropped to a square
#ifdef _WIN32
    const HRESULT com = CoInitializeEx(nullptr, COINIT_MULTITHREADED); bool ok = false;
    IWICImagingFactory* f = nullptr; IWICBitmapDecoder* dec = nullptr; IWICBitmapFrameDecode* fr = nullptr; IWICFormatConverter* conv = nullptr; IWICBitmapScaler* sc = nullptr;
    do {
        if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&f)))) break;
        if (FAILED(f->CreateDecoderFromFilename(path.c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &dec))) break;
        if (FAILED(dec->GetFrame(0, &fr))) break;
        UINT w = 0, h = 0; if (FAILED(fr->GetSize(&w, &h)) || w == 0 || h == 0 || w > 20000 || h > 20000) break;
        if (FAILED(f->CreateFormatConverter(&conv))) break;
        if (FAILED(conv->Initialize(fr, GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom))) break;
        const double k = 64.0 / static_cast<double>((std::min)(w, h)); UINT nw = (std::max)(64u, static_cast<UINT>(std::ceil(w * k))), nh = (std::max)(64u, static_cast<UINT>(std::ceil(h * k)));
        if (FAILED(f->CreateBitmapScaler(&sc))) break;
        if (FAILED(sc->Initialize(conv, nw, nh, WICBitmapInterpolationModeFant))) break;
        WICRect r{static_cast<INT>((nw - 64) / 2), static_cast<INT>((nh - 64) / 2), 64, 64}; out.assign(64 * 64 * 4, 0);
        if (FAILED(sc->CopyPixels(&r, 64 * 4, 64 * 64 * 4, out.data()))) break; ok = true;
    } while (false);
    if (sc) sc->Release(); if (conv) conv->Release(); if (fr) fr->Release(); if (dec) dec->Release(); if (f) f->Release();
    if (SUCCEEDED(com)) CoUninitialize();
    return ok;
#else
    (void)path; (void)out; return false;
#endif
}
struct TtImp { int list; std::string file; };
static std::mutex ttImpMx; static std::vector<TtImp> ttImpDone; static std::string ttImpMsg; static std::atomic<int> ttImpBusy{0}; static int ttImpTarget = 0;
static void TtImportThread(std::wstring path, int list) {
    try {
        std::vector<uint8_t> px;
        if (!TtDecodePicture(path, px)) { std::lock_guard lk(ttImpMx); ttImpMsg = "That file could not be read as a picture."; }
        else {
            static std::atomic<unsigned> ctr{0}; char nm[48]; snprintf(nm, sizeof nm, "p%llx_%u.t8a", static_cast<unsigned long long>(GetTickCount64()), ctr.fetch_add(1));
            std::error_code ec; std::filesystem::create_directories(TtAvDir(), ec); bool ok = false;
            { std::ofstream o(TtAvDir() / nm, std::ios::binary | std::ios::trunc); if (o) { o.write("T8A1", 4); o.write(reinterpret_cast<const char*>(px.data()), static_cast<std::streamsize>(px.size())); ok = static_cast<bool>(o); } }
            std::lock_guard lk(ttImpMx); if (ok) { ttImpDone.push_back({list, nm}); ttImpMsg.clear(); } else ttImpMsg = "The picture could not be saved (is the settings folder writable?).";
        }
    } catch (...) { std::lock_guard lk(ttImpMx); ttImpMsg = "The picture could not be imported."; }
    ttImpBusy = 0;
}
static void TtImportPoll() {   // main thread: a finished file choice starts the import; a finished import fills the first free slot of its list
    if (const int st = pickState.load(); (st == 2 || st == 3) && pickKind == 28) {
        std::wstring chosen; { std::lock_guard lock(pickMutex); chosen = pickResult; } pickState = 0;
        if (st == 2 && !chosen.empty()) { int e = 0; if (ttImpBusy.compare_exchange_strong(e, 1)) { try { std::thread(TtImportThread, chosen, ttImpTarget).detach(); } catch (...) { ttImpBusy = 0; } } }
    }
    std::vector<TtImp> done; { std::lock_guard lk(ttImpMx); done.swap(ttImpDone); }
    for (const auto& d : done) {
        TtCfg& t = Ex.tt; if (d.list < 0 || d.list > 3) continue; int slot = -1; for (int i = 0; i < 10; ++i) if (t.lib[d.list][i].empty()) { slot = i; break; }
        if (slot < 0) { std::error_code ec; std::filesystem::remove(TtAvDir() / d.file, ec); std::lock_guard lk(ttImpMx); ttImpMsg = "That list already holds 10 pictures: delete one first."; continue; }
        t.lib[d.list][slot] = d.file; t.picSel[d.list / 2][d.list % 2] = slot; t.picSrc[d.list / 2][d.list % 2] = 1; ttIdForce = true; SaveAllSettings();
        gfx::LogLine(logTt, "picture added to list %d, place %d", d.list, slot + 1);
    }
}
static void TtLibDelete(int list, int idx) {
    TtCfg& t = Ex.tt; if (list < 0 || list > 3 || idx < 0 || idx > 9 || t.lib[list][idx].empty()) return;
    std::error_code ec; std::filesystem::remove(TtAvDir() / t.lib[list][idx], ec); ttAvCache.erase(t.lib[list][idx]);
    for (int i = idx; i < 9; ++i) t.lib[list][i] = t.lib[list][i + 1]; t.lib[list][9].clear();
    int& sel = t.picSel[list / 2][list % 2]; if (sel == idx) sel = 0; else if (sel > idx) --sel;
    ttIdForce = true; SaveAllSettings();
}
static uint32_t TtCrc32(const std::string& d) { static uint32_t tab[256]; static bool init = false; if (!init) { for (uint32_t i = 0; i < 256; ++i) { uint32_t c = i; for (int k = 0; k < 8; ++k) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1; tab[i] = c; } init = true; } uint32_t c = 0xFFFFFFFFu; for (unsigned char ch : d) c = tab[(c ^ ch) & 255] ^ (c >> 8); return c ^ 0xFFFFFFFFu; }
static void TtBe32(std::string& o, uint32_t v) { o += static_cast<char>(v >> 24); o += static_cast<char>(v >> 16); o += static_cast<char>(v >> 8); o += static_cast<char>(v); }
static std::string TtPngEncode(const VoiceChat::Avatar& a, int target) {   // a plain PNG (stored, not compressed) of the picture, scaled up with sharp pixels to about 'target' pixels
    const int src = (std::max)(1, a.resolution); if (a.rgba.size() < static_cast<size_t>(src) * src * 4) return std::string();
    const int sc = (std::max)(1, target / src), w = src * sc; std::string raw; raw.reserve(static_cast<size_t>(w) * (w * 4 + 1));
    for (int y = 0; y < w; ++y) { raw += '\0'; const uint8_t* row = a.rgba.data() + static_cast<size_t>(y / sc) * src * 4; for (int x = 0; x < w; ++x) raw.append(reinterpret_cast<const char*>(row + (x / sc) * 4), 4); }
    std::string z = "\x78\x01"; for (size_t off = 0; off < raw.size();) { const size_t n = (std::min)(static_cast<size_t>(65535), raw.size() - off); z += static_cast<char>(off + n >= raw.size() ? 1 : 0); z += static_cast<char>(n & 255); z += static_cast<char>(n >> 8); z += static_cast<char>(~n & 255); z += static_cast<char>((~n >> 8) & 255); z.append(raw, off, n); off += n; }
    uint32_t s1 = 1, s2 = 0; for (unsigned char ch : raw) { s1 = (s1 + ch) % 65521; s2 = (s2 + s1) % 65521; } TtBe32(z, (s2 << 16) | s1);
    std::string out = "\x89PNG\r\n\x1a\n";
    const auto chunk = [&](const char* type, const std::string& data) { TtBe32(out, static_cast<uint32_t>(data.size())); const std::string td = std::string(type, 4) + data; out += td; TtBe32(out, TtCrc32(td)); };
    std::string ih; TtBe32(ih, static_cast<uint32_t>(w)); TtBe32(ih, static_cast<uint32_t>(w)); ih += '\x08'; ih += '\x06'; ih += '\0'; ih += '\0'; ih += '\0';
    chunk("IHDR", ih); chunk("IDAT", z); chunk("IEND", std::string()); return out;
}

// ---------------------------------------------------------------- resolving who is who
struct TtLive { bool pairPresent = false, pairSteam = false, pairId = false; std::string rawPeer; std::string myName, myTekken, mySteam, oppName; bool consoleOpp = false; std::string platName, tekkenId, tekkenName; std::shared_ptr<const VoiceChat::Avatar> myPic, oppPic; };
static bool TtReadLive(TtLive& L) {   // false = the voice thread holds the lock: try again a little later (never wait in the frame)
    std::unique_lock lock(VoiceChat::presentationMutex, std::try_to_lock); if (!lock.owns_lock()) return false;
    const auto good = [](const std::string& s) { return !s.empty() && s != "Opponent" && s != "You" && s != "[unknown]" && s != "[anonymous]"; };   // Steam answers [unknown] until it has loaded the profile
    L.myName = good(VoiceChat::localView.name) ? VoiceChat::localView.name : good(VoiceChat::localView.gameName) ? VoiceChat::localView.gameName : std::string(); L.myPic = VoiceChat::localView.avatar;
    L.mySteam = good(VoiceChat::localView.name) ? VoiceChat::localView.name : std::string(); L.myTekken = good(VoiceChat::localView.gameName) ? VoiceChat::localView.gameName : std::string();   // my Steam name / my in-game name (when the game has shown it)
    const auto& mp = VoiceChat::matchVoicePair; L.pairPresent = mp.present; L.pairSteam = mp.steam; L.pairId = VoiceChat::peerView.steamId == mp.remote; L.rawPeer = VoiceChat::peerView.name;
    if (mp.present && mp.steam && VoiceChat::peerView.steamId == mp.remote) { if (good(VoiceChat::peerView.name)) L.oppName = VoiceChat::peerView.name; L.oppPic = VoiceChat::peerView.avatar; }
    if (mp.present && mp.steam && mp.remote && (L.oppName.empty() || !L.oppPic)) {   // no voice connection to this player: Steam name and picture asked from Steam directly
        VoiceChat::WantHistAvatar(mp.remote);
        if (L.oppName.empty()) { const std::string h = VoiceChat::HistName(mp.remote); if (good(h)) L.oppName = h; }
        if (!L.oppPic) L.oppPic = VoiceChat::HistAvatar(mp.remote);
    }
    L.consoleOpp = mp.present && !mp.steam;   // a console player: no Steam name exists, the account name and Tekken ID come from the match info
    if (mp.present) {
        if (good(mp.remotePlat) && L.consoleOpp) L.platName = mp.remotePlat;
        if (mp.remoteTekken.size() == 12) L.tekkenId = mp.remoteTekken.substr(0, 4) + "-" + mp.remoteTekken.substr(4, 4) + "-" + mp.remoteTekken.substr(8, 4);
        if (VoiceChat::peerView.steamId == mp.remote && good(VoiceChat::peerView.gameName)) L.tekkenName = VoiceChat::peerView.gameName;   // the in-game name, when the game has shown it
    }
    return true;
}
static std::shared_ptr<const VoiceChat::Avatar> TtPadAvatar() {   // generated once: a game controller on the same grey disc colour (console opponents)
    static std::shared_ptr<const VoiceChat::Avatar> q = [] {
        auto a = std::make_shared<VoiceChat::Avatar>(); a->resolution = 64; a->rgba.assign(64 * 64 * 4, 255);
        const int bg[3] = {70, 80, 98}, fg[3] = {215, 225, 240};
        for (int i = 0; i < 64 * 64; ++i) { a->rgba[i * 4] = bg[0]; a->rgba[i * 4 + 1] = bg[1]; a->rgba[i * 4 + 2] = bg[2]; }
        const auto put = [&](int x, int y, const int* c) { if (x < 0 || y < 0 || x >= 64 || y >= 64) return; uint8_t* p = &a->rgba[(static_cast<size_t>(y) * 64 + x) * 4]; p[0] = static_cast<uint8_t>(c[0]); p[1] = static_cast<uint8_t>(c[1]); p[2] = static_cast<uint8_t>(c[2]); };
        const auto disc = [&](int cx, int cy, int r, const int* c) { for (int y = cy - r; y <= cy + r; ++y) for (int x = cx - r; x <= cx + r; ++x) if ((x - cx) * (x - cx) + (y - cy) * (y - cy) <= r * r) put(x, y, c); };
        for (int y = 22; y <= 40; ++y) for (int x = 14; x <= 50; ++x) put(x, y, fg);
        disc(14, 31, 9, fg); disc(50, 31, 9, fg); disc(17, 42, 8, fg); disc(47, 42, 8, fg);
        for (int y = 28; y <= 38; ++y) for (int x = 21; x <= 23; ++x) put(x, y, bg);
        for (int x = 17; x <= 27; ++x) for (int y = 32; y <= 34; ++y) put(x, y, bg);
        disc(43, 28, 2, bg); disc(47, 32, 2, bg); disc(39, 32, 2, bg); disc(43, 36, 2, bg);
        return std::shared_ptr<const VoiceChat::Avatar>(a);
    }();
    return q;
}
// The other player's name on "automatic": the chosen source first, then the others in a fixed order, 'Player' only when nothing is known.
static std::string TtOppAutoName(const TtLive& L) { return OppNameFor(L.consoleOpp, L.consoleOpp ? L.platName : L.oppName, L.tekkenName, L.tekkenId); }   // (OppNameFor: MatchesUI.h, the same choice is used by the Match log)
static std::string TtTypedName(int who) { const TtCfg& t = Ex.tt; const int side = who == 0 ? (t.meSide ? 1 : 0) : (t.meSide ? 0 : 1); const std::string& n = side == 0 ? t.p1 : t.p2; return n.empty() ? std::string(side == 0 ? "Player 1" : "Player 2") : n; }
static TtIdent TtResolve(int who, bool online, const TtLive& L) {   // who 0 = me, 1 = the other player; online / offline use their own settings
    const TtCfg& t = Ex.tt; const int m = online ? 0 : 1; TtIdent id; std::string nm;
    switch (t.nameSrc[m][who]) {
        case 1: nm = t.nameMan[m][who].empty() ? TtTypedName(who) : t.nameMan[m][who]; break;
        case 2: nm = "Player"; break;
        default: if (who == 0) { const std::string& a = t.myNamePick[m] == 1 ? L.mySteam : L.myTekken; const std::string& b = t.myNamePick[m] == 1 ? L.myTekken : L.mySteam; nm = !a.empty() ? a : b; } else if (online) { nm = TtOppAutoName(L); if (nm.empty() && mhOpen) nm = mhCur.name; } break;
    }
    id.me = who == 0; nm = OvFold(nm); id.name = nm.empty() ? std::string("Player") : OvUtf8Cut(nm, 40);
    switch (t.picSrc[m][who]) {
        case 1: id.pic = TtAvLoad(t.lib[m * 2 + who][std::clamp(t.picSel[m][who], 0, 9)]); break;
        case 2: break;
        default: id.pic = who == 0 ? L.myPic : (online ? (L.consoleOpp ? TtPadAvatar() : L.oppPic) : nullptr); break;
    }
    return id;
}
static bool TtNameWaitOk(uint64_t now, uint64_t endAt) {   // how long after an online match the missing opponent name is still asked for (Names and pictures > drop-down)
    static const int secs[] = {30, 60, 120, 300, 600, -1, 0}; const int v = secs[std::clamp(Ex.tt.nameWait, 0, 6)]; if (v < 0) return true; if (v == 0 || endAt == 0) return false; return now - endAt < static_cast<uint64_t>(v) * 1000;
}
static bool TtAutoName(int who, bool online) { return Ex.tt.nameSrc[online ? 0 : 1][who] == 0; }
static void TtIdTick(uint64_t now) {
    static uint64_t next = 0; static bool wasOpen = false, wasHave = false; static uint64_t lastDiag = 0, endAt = 0;
    if (mhOpen) { ttIdLocked = false; wasOpen = true; ttIdMatch = mhCur.id; } else if (wasOpen) { wasOpen = false; endAt = now; ttIdLocked = Ex.tt.resetMode != 1; }   // the online match just ended: warm-up keeps the identities (and the score) of that opponent
    const int me = Ex.tt.meSide ? 1 : 0;
    const bool oppMissing = ttIdHave && ttIdOnline && TtAutoName(1, true) && ttId[1 - me].name == "Player" && ttIdMatch != 0 && TtNameWaitOk(now, endAt);   // the opponent's name never arrived: keep asking (also in the warm-up) until it does
    const bool force = ttIdForce; if (!force && now < next) return;
    if (!force) { if (ttIdLocked && ttIdHave && !oppMissing) return; if (ttIdHave && !mhOpen && !mhOffAct && !oppMissing) return; }   // menus / loading screens / frozen warm-up: keep what was captured
    TtLive L; if (!TtReadLive(L)) { next = now + 100; return; }
    next = now + 500; ttIdForce = false;
    const bool online = mhOpen || (ttIdLocked && ttIdHave && ttIdOnline);
    TtIdent a = TtResolve(0, online, L), b = TtResolve(1, online, L);
    if (online && ttIdHave && ttIdOnline && wasHave) {   // sticky: a real name or picture of THIS match is never replaced by the placeholder / nothing (a refresh that came up empty)
        const TtIdent& oa = ttId[me]; const TtIdent& ob = ttId[1 - me];
        if (a.name == "Player" && TtAutoName(0, true) && oa.name != "Player") a.name = oa.name;
        if (!a.pic && Ex.tt.picSrc[0][0] == 0) a.pic = oa.pic;
        if (b.name == "Player" && TtAutoName(1, true) && ob.name != "Player") b.name = ob.name;
        if (!b.pic && Ex.tt.picSrc[0][1] == 0) b.pic = ob.pic;
    }
    ttId[me] = a; ttId[1 - me] = b; ttIdHave = true; ttIdOnline = online; wasHave = true;
    if (online && b.name == "Player" && TtAutoName(1, true) && now - lastDiag > 8000) { lastDiag = now; gfx::LogLine(logTt, "opponent name not available yet: voice pair present=%d steam=%d id-match=%d, name from Steam='%s', match record name='%s'", L.pairPresent ? 1 : 0, L.pairSteam ? 1 : 0, L.pairId ? 1 : 0, L.rawPeer.c_str(), mhOpen ? mhCur.name.c_str() : ""); }
    if (ttPendT && now < ttPendUntil && ttIdMatch == ttPendMatch) {   // correct a set that was logged with the placeholder, now that the real names are known
        for (size_t k = ttSets.size(); k-- > 0;) { TtSet& s = ttSets[k]; if (s.t != ttPendT) continue; bool ch = false;
            if (s.p1 == "Player" && ttId[0].name != "Player") { s.p1 = ttId[0].name; ch = true; } if (s.p2 == "Player" && ttId[1].name != "Player") { s.p2 = ttId[1].name; ch = true; }
            if (ch) { if (s.winner == "Player" || s.winner.empty()) s.winner = s.s1 == s.s2 ? "" : (s.s1 > s.s2 ? s.p1 : s.p2); TtSaveSets(); gfx::LogLine(logTt, "the logged set now has the real names: %s vs %s", s.p1.c_str(), s.p2.c_str()); }
            if (s.p1 != "Player" && s.p2 != "Player") ttPendT = 0; break; }
    }
}
static void TtRefreshIds() { ttAvCache.clear(); ttIdForce = true; Notify("SCOREBOARD REFRESHED", "Names and pictures are read again.", 2); }
static void TtApplyPicStyle() { const TtCfg& t = Ex.tt; ovPic.border = t.picBorder; ovPic.thick = t.picThick; ovPic.borderCol = t.picBorderCol; ovPic.size = t.picSize; ovPic.alpha = t.picAlpha; ovPic.tint = t.picTint; ovPic.tintCol = t.picTintCol; }
static bool TtMatchOver() { return !mhOpen && (ttIdLocked || !mhOffAct); }   // no match / fight is running now (an online match that just ended counts as over also while warm-up fights run)
struct TtHide { bool pic = false, name = false, score = false; };
static TtHide TtOverHide(int who) {   // 'when the match is over' choices (0 nothing, 1 picture, 2 + name, 3 + score), per online / offline and per player
    TtHide h; const int lv = Ex.tt.overLvl[ttIdOnline ? 0 : 1][who]; if (lv <= 0 || !TtMatchOver()) return h; h.pic = true; h.name = lv >= 2; h.score = lv >= 3; return h;
}
static void TtShowSide(int side, const TtIdent* ids, std::string& name, std::shared_ptr<const VoiceChat::Avatar>& pic, TtHide* over = nullptr) {   // what a scoreboard side shows: hide switches and streamer mode applied; 'over' (live board only) also applies the when-over choices
    const TtCfg& t = Ex.tt; const TtIdent& id = ids[side & 1]; const int who = id.me ? 0 : 1;
    const TtHide oh = over ? TtOverHide(who) : TtHide(); if (over) *over = oh;
    const bool hideName = (who == 1 && (t.hideOppName || Ex.streamer)) || (who == 0 && t.hideMeName) || oh.name, hidePic = who == 1 && Ex.streamer;
    name = hideName ? std::string("Player") : id.name; pic = oh.pic ? nullptr : ((hidePic || !id.pic) ? TtQAvatar() : id.pic);
}
static void TtCycle() {
    if (!Ex.tt.master) { Notify("TOURNAMENT TOOLS ARE OFF", "Turn them on to look at the last scores.", 2.5); return; }
    if (ttPrev.empty()) { Notify("NO PREVIOUS SCORES YET", "A finished series or set is kept here.", 2.5); return; }
    ttPrevView = (ttPrevView + 1) % (static_cast<int>(ttPrev.size()) + 1); ttPrevUntil = GetTickCount64() + 9000;
}

static void TtShowPrev(int k) {   // k 1..5 = that one of the last scores, 0 = back to the live score
    if (!Ex.tt.master) { Notify("TOURNAMENT TOOLS ARE OFF", "Turn them on to look at the last scores.", 2.5); return; }
    if (k > 0 && k > static_cast<int>(ttPrev.size())) { Notify("NO SCORE THERE YET", "Only finished series or sets are kept.", 2.5); return; }
    ttPrevView = k; ttPrevUntil = GetTickCount64() + 9000;
}

// ---------------------------------------------------------------- the boxes on the game screen
// Is MY name to be shown on the other side than the scoreboard's own order? The scoreboard keeps "me" on the side chosen with 'I am' (Set tab); the side choice (Auto / left / right) only mirrors what is DRAWN.
static bool TtMirrorNow(bool live) {
    const int real = VoiceChat::localScreenSide.load();
    const int side = SideFor(kSideScore, real >= 0 ? real : (live ? -1 : globals::previewSide));
    return side >= 0 && side != (Ex.tt.meSide ? 1 : 0);
}
static std::vector<OvLine> TtBoardLines(const TtIdent* ids, int s1, int s2, bool live = false) {   // the names / pictures / score part of the scoreboard (also used for the last-5 view)
    const TtCfg& t = Ex.tt; static const TtIdent none[2] = {}; const TtIdent* use = ids ? ids : none; std::vector<OvLine> L;
    std::string a, b; std::shared_ptr<const VoiceChat::Avatar> pa, pb;
    TtHide h0, h1;
    if (ids) { TtShowSide(0, use, a, pa, live ? &h0 : nullptr); TtShowSide(1, use, b, pb, live ? &h1 : nullptr); } else { a = TtName(0); b = TtName(1); pa = pb = TtQAvatar(); if (Ex.streamer) { b = "Player"; } }
    std::string n1 = t.sbNames ? TtShort(a) : "P1", n2 = t.sbNames ? TtShort(b) : "P2"; if (!t.picShow) pa = pb = nullptr;
    const bool showSc = t.sbScores || t.sbStyle == 2;   // "Show the score numbers" (off: only the names; the scores-only style always shows them)
    std::string sc1 = !showSc ? "" : h0.score ? "-" : std::to_string(s1), sc2 = !showSc ? "" : h1.score ? "-" : std::to_string(s2);
    if (t.sbStyle != 1 && TtMirrorNow(live)) { std::swap(n1, n2); std::swap(sc1, sc2); std::swap(pa, pb); }   // me on the other side of the screen than the scoreboard has me: names, scores and pictures swap places on the screen only (nothing saved changes)
    if (t.sbStyle == 0 && t.sbSpacing > 0) { OvLine l{n1, -1, 1.25f * t.sbNameSz / 100.0f}; l.scoreScale = static_cast<float>(t.sbScoreSz) / (std::max)(1, t.sbNameSz); l.split = true; l.textR = n2; l.sL = sc1; l.sR = sc2; l.picL = pa; l.picR = pb; L.push_back(l); }   // spaced apart: a clear middle for the game's round counter and lights
    else if (t.sbStyle == 0) { OvLine l{showSc ? n1 + "   " + sc1 + " - " + sc2 + "   " + n2 : n1 + "   -   " + n2, -1, 1.25f * t.sbNameSz / 100.0f}; l.picL = pa; l.picR = pb; L.push_back(l); }
    else if (t.sbStyle == 1) { OvLine l1{showSc ? n1 + "   " + sc1 : n1, -1, 1.1f * t.sbNameSz / 100.0f}, l2{showSc ? n2 + "   " + sc2 : n2, -1, 1.1f * t.sbNameSz / 100.0f}; l1.picL = pa; l2.picL = pb; L.push_back(l1); L.push_back(l2); }
    else { OvLine l{sc1 + " - " + sc2, -1, 1.5f * t.sbScoreSz / 100.0f}; l.picL = pa; l.picR = pb; L.push_back(l); }
    return L;
}
static void TtDrawBoard(std::vector<OvLine> L, bool pv) {   // a spaced-apart scoreboard is drawn as ONE block (one background, one border); the plain layouts as before
    if (L.empty()) return;
    if (!L[0].split) { OvDraw(Ex.tt.sb, L, pv); SideHoverIcon(kSideScore, "score", ovLastMn, ovLastMx); return; }   // (the plain styles keep the normal Aa list)
    std::vector<OvLine> rows; for (const auto& l : L) if (l.split) rows.push_back(l);
    static const char* const infoNames[] = {"Info: round + format left, game right", "Info: round left, format + game right", "Info: all on the left", "Info: all on the right"};
    static const OvExtra ex[] = {
        {"Scores to middle", "Scores to names", &Ex.tt.sbScoreNear, 0, 100, 10, nullptr, "Moves each score between the middle and its name. Keeps the middle clear of the game's round lights."},
        {"Middle gap -", "Middle gap +", &Ex.tt.sbSpacing, 0, 3000, 20, nullptr, "The empty space in the middle between the two sides."},
        {"Names -", "Names +", &Ex.tt.sbNameSz, 30, 300, 10, nullptr, "Size of the player names."},
        {"Scores -", "Scores +", &Ex.tt.sbScoreSz, 30, 300, 10, nullptr, "Size of the two score numbers."},
        {"Info text -", "Info text +", &Ex.tt.sbInfoSz, 30, 300, 10, nullptr, "Size of the small info text (round, format, game, rounds)."},
        {"", "", &Ex.tt.sbInfoMode, 0, 3, 1, infoNames, "Click: where the info goes (round, format, game number)."}};
    ovSplit.scoreNear = Ex.tt.sbScoreNear; ovExtraFor = &Ex.tt.sb; ovExtraP = ex; ovExtraN = static_cast<int>(sizeof ex / sizeof ex[0]);
    OvDrawSplitBlock(Ex.tt.sb, rows, pv, Ex.tt.sbSpacing);
    SideHoverIcon(kSideScore, "score", ovLastMn, ovLastMx);   // the menu is open + mouse near: a small side icon above the scoreboard
    ovExtraFor = nullptr; ovExtraN = 0;
}
static std::vector<OvLine> TtPrevLines(int k) {   // the k-th previous score (0 = newest) laid out like the live scoreboard
    std::vector<OvLine> L; if (k < 0 || k >= static_cast<int>(ttPrev.size())) return L; const TtPrev& p = ttPrev[static_cast<size_t>(k)];
    L = TtBoardLines(p.id, p.s1, p.s2); char tm[16] = "--:--"; const std::time_t tt = static_cast<std::time_t>(p.t); std::tm lt{}; if (localtime_s(&lt, &tt) == 0) strftime(tm, sizeof tm, "%H:%M", &lt);
    if (!L.empty() && L[0].split) { OvLine l{"Previous score " + std::to_string(k + 1) + " of " + std::to_string(ttPrev.size()), 0xFFD27F, 0.7f}; l.split = true; l.textR = std::string(p.online ? "online" : "offline") + "  -  " + tm; L.push_back(l); return L; }
    L.push_back({"Previous score " + std::to_string(k + 1) + " of " + std::to_string(ttPrev.size()) + "  -  " + (p.online ? "online" : "offline") + "  -  " + tm, 0xFFD27F, 0.7f}); return L;
}
static std::string TtMatchLabel() {   // the match-type word at the start of the info line (chosen by hand, except 'Automatic' = Online / Offline)
    const TtCfg& t = Ex.tt; const int m = (ttIdHave ? ttIdOnline : mhOpen) ? 0 : 1;
    static const char* names[] = {"", "", "Casual match", "Quick match", "Ranked match", "Player match (lobby)", "Tournament", "Practice", "Versus CPU", "Local versus"};
    const int k = t.mtype[m]; if (k <= 0) return std::string(); if (k == 1) return m == 0 ? "Online" : "Offline"; if (k <= 9) return names[k]; return OvFold(t.mcustom[m]);
}
static std::vector<OvLine> TtScoreLines(bool sample) {
    const TtCfg& t = Ex.tt; std::vector<OvLine> L; if (!sample && ttSerEnded) { const int md = ttSerEndOff ? t.endOff : t.endOn; if (md == 2 || (md == 1 && GetTickCount64() - ttSerEndAt > 30000)) return L; }   // the finished series: stays, stays 30 s, or goes at once
    std::vector<OvLine> B = TtBoardLines(ttIdHave ? ttId : nullptr, t.s1, t.s2, !sample); for (auto& l : B) L.push_back(l);
    const int g = t.s1 + t.s2 + 1;
    std::string type = TtMatchLabel(), rnd, fmt, gm; if (t.sbRound) rnd = !t.round.empty() ? t.round : (sample ? std::string("Winners Final") : std::string()); if (t.sbFt) fmt = TtFormat(); if (t.sbGame && !ttOver) gm = std::string("Game ") + std::to_string(g);
    const auto cat = [](std::string& to, const std::string& x) { if (x.empty()) return; if (!to.empty()) to += "  -  "; to += x; };
    const bool spl = !L.empty() && L[0].split;   // spaced apart: the info goes into the left and right boxes too, never into the middle
    if (spl) {
        std::string iL, iR;
        switch (t.sbInfoMode) {   // where the info goes (also on the scoreboard's own 'Aa Text' list)
            case 1: cat(iL, type); cat(iL, rnd); cat(iR, fmt); cat(iR, gm); break;
            case 2: cat(iL, type); cat(iL, rnd); cat(iL, fmt); cat(iL, gm); break;
            case 3: cat(iR, type); cat(iR, rnd); cat(iR, fmt); cat(iR, gm); break;
            default: cat(iL, type); cat(iL, rnd); cat(iL, fmt); cat(iR, gm); break;
        }
        if (!iL.empty() || !iR.empty()) { OvLine l{iL, 0x9FB4C8, 0.7f * t.sbInfoSz / 100.0f}; l.split = true; l.textR = iR; L.push_back(l); }
    } else { std::string info; cat(info, type); cat(info, rnd); cat(info, fmt); cat(info, gm); if (!info.empty()) L.push_back({info, 0x9FB4C8, 0.7f * t.sbInfoSz / 100.0f}); }
    if (t.sbRounds && !sample && Ex.mh.autoRes == 1 && (mhOpen || mhOffAct) && rsAu.seen) {   // the rounds of the fight that is running now (counted automatically), on the scoreboard's sides
        const int mine = rsAu.wins[0], theirs = rsAu.wins[1];   // already "me first" (see MhApplyAuto)
        int r1 = mhOpen ? (t.meSide == 0 ? mine : theirs) : rsAu.wins[0], r2 = mhOpen ? (t.meSide == 0 ? theirs : mine) : rsAu.wins[1];   // offline: game player 1 = scoreboard player 1
        if (mhOpen && t.sbStyle != 1 && TtMirrorNow(true)) std::swap(r1, r2);   // me on the other side of the screen than the scoreboard has me: the names are swapped on screen (TtBoardLines), so the rounds must be too
        if (spl) { OvLine l{"Rounds  " + std::to_string(r1), 0xFFD27F, 0.8f * t.sbInfoSz / 100.0f}; l.split = true; l.textR = "Rounds  " + std::to_string(r2); L.push_back(l); } else L.push_back({"Rounds  " + std::to_string(r1) + " - " + std::to_string(r2), 0xFFD27F, 0.8f * t.sbInfoSz / 100.0f});
    } else if (t.sbRounds && sample) { if (spl) { OvLine l{"Rounds  1", 0xFFD27F, 0.8f * t.sbInfoSz / 100.0f}; l.split = true; l.textR = "Rounds  0"; L.push_back(l); } else L.push_back({"Rounds  1 - 0", 0xFFD27F, 0.8f * t.sbInfoSz / 100.0f}); }
    return L;
}
static std::vector<OvLine> TtTimerLines(uint64_t now) {
    const TtCfg& t = Ex.tt; std::vector<OvLine> L; int col = -1;
    if (t.tmMode == 0) { const uint64_t el = TtElapsed(now), tot = TtTotalMs(); const long long left = tot > el ? static_cast<long long>((tot - el) / 1000) : 0; if (ttTmRun && t.tmWarn > 0 && left <= t.tmWarn) col = 0xFF6B5B; }
    const bool flashOff = t.tmFlash && now < ttTmFlashUntil && ((now / 400) & 1);
    L.push_back({t.tmMode == 0 ? "TIMER" : "STOPWATCH", 0x9FB4C8, 0.6f}); L.push_back({flashOff ? "" : TtTimerText(now), ttTmDone ? 0xFF6B5B : col, 1.6f});
    if (flashOff) L.back().text = " ";
    return L;
}
static std::vector<OvLine> TtNotesLines(bool sample) { std::vector<OvLine> L; auto v = TtSplitList(Ex.tt.notes); if (v.empty() && sample) v = {"Winner picks the stage", "Loser picks the character", "No Rage Art in the last round"}; if (static_cast<int>(v.size()) > Ex.tt.ntLines) v.resize(Ex.tt.ntLines); for (auto& s : v) L.push_back({s, -1, 0.9f}); return L; }
static std::vector<OvLine> TtWinnerLines(bool sample) {
    std::vector<OvLine> L; if (sample) { L.push_back({"WINNER", 0xFFD27F, 0.8f}); L.push_back({HideName(TtName(0)), -1, 1.6f}); L.push_back({"2 - 1", 0x9FB4C8, 1.0f}); return L; }
    L.push_back({"WINNER", 0xFFD27F, 0.8f}); L.push_back({HideName(TtName(ttWinner)), -1, 1.6f}); L.push_back({std::to_string(Ex.tt.s1) + " - " + std::to_string(Ex.tt.s2), 0x9FB4C8, 1.0f}); return L;
}
// ---------------------------------------------------------------- NAMES UNDER THE LIFE BARS (off by default; online and offline have their own settings)
static uint64_t lbPreviewUntil = 0; static int lbPreviewMode = 0;
static const char* const kLbSrcNames[] = {"In-game Tekken name", "Steam name (console players: console account name)", "Tekken ID", "Same name as the scoreboard", "My own custom name (the same for everybody)"};
static std::string LbSample(int who, int src, const std::string& custom) {
    switch (src) { case 0: return who == 0 ? "MyTekkenName" : "TekkenName"; case 1: return who == 0 ? "MySteamName" : "SteamName"; case 2: return "ABCD-EFGH-IJKL"; case 3: return who == 0 ? "Scoreboard (me)" : "Scoreboard (them)"; default: return custom.empty() ? std::string(who == 0 ? "My custom name" : "Rival") : custom; }
}
static std::string LbName(int m, int who, const TtLive& L, int side) {   // empty = nothing to show
    const TtCfg& t = Ex.tt; const int src = std::clamp(t.lbSrc[m][who], 0, 4); std::string n;
    switch (src) {
        case 0: n = who == 0 ? L.myTekken : L.tekkenName; break;
        case 1: n = who == 0 ? L.mySteam : (L.consoleOpp ? L.platName : L.oppName); break;
        case 2: n = who == 0 ? std::string() : L.tekkenId; break;
        case 4: return t.lbCustom[m][who];   // only what was typed (empty = nothing)
        default: break;
    }
    if (n.empty() && ttIdHave) n = ttId[side & 1].name;   // the chosen name is not known: the scoreboard's name
    if (n == "Player") n.clear();
    return n;
}
static void LbFrame(uint64_t now) {
    TtCfg& t = Ex.tt;
    { static bool lbFightWas = false; const bool fightNow = mhOpen || mhOffAct; if (lbPreviewUntil > now && fightNow && !lbFightWas) lbPreviewUntil = 0; lbFightWas = fightNow; }   // a preview hides when a NEW real match / fight starts; one opened during a fight (Training Mode) stays
    const bool pv = now < lbPreviewUntil;
    const int m = mhOpen ? 0 : (mhOffAct ? 1 : -1);
    if (!pv && (m < 0 || !(t.lb[m][0].on || t.lb[m][1].on))) return;   // off by default: nothing happens (no look-ups) unless a box is switched on
    static TtLive L; static uint64_t at = 0;
    if (!pv && now - at > 400) { at = now; TtLive n; if (TtReadLive(n)) L = n; }   // the voice thread is never waited for
    const int mm = pv ? lbPreviewMode : m, me = t.meSide ? 1 : 0;
    for (int side = 0; side < 2; ++side) {
        OvCfg& c = t.lb[mm][side]; if (!pv && !c.on) continue;
        const int who = side == me ? 0 : 1;   // the player on the left / right life bar: me when I am that side
        std::string nm = pv ? LbSample(who, t.lbSrc[mm][who], t.lbCustom[mm][who]) : LbName(mm, who, L, side);
        if (nm.empty()) continue;
        nm = HideName(OvUtf8Cut(OvFold(nm), 40));
        std::vector<OvLine> lines(1); lines[0].text = nm; OvDraw(c, lines, pv);
    }
}
static void LbReset() { const TtCfg d; TtCfg& t = Ex.tt; for (int m = 0; m < 2; ++m) { t.myNamePick[m] = d.myNamePick[m]; for (int w = 0; w < 2; ++w) { t.lb[m][w] = d.lb[m][w]; t.lbSrc[m][w] = d.lbSrc[m][w]; t.lbCustom[m][w] = d.lbCustom[m][w]; } } lbPreviewUntil = 0; }
static void TtObsTick(uint64_t now);
static void TtFrame() {
    const uint64_t now = GetTickCount64(); TtCfg& t = Ex.tt;
    LbFrame(now);   // names under the life bars (own switches, independent of the scoreboard's master switch)
    if (t.log) gfx::LogSet(logTt, true, TtLogDir()); else gfx::LogSet(logTt, false, L"");
    TtTimerTick(now); TtImportPoll(); TtApplyPicStyle(); if (t.master || now < ttPreviewUntil || now < ttPvBox[0] || now < ttPvBox[1] || now < ttPvBox[2] || now < ttPvBox[3]) TtIdTick(now);
    if (ttOver && !t.autoNext && now - ttOverAt > static_cast<uint64_t>(t.winSecs) * 1000 + 4000) TtNewSet();   // unticked "keep the finished set": a fresh set starts by itself
    TtObsTick(now);
    if (!ttFreshInit) { ttFreshInit = true; if (t.startMode == 0 || t.resetMode == 3) { TtLogOpenSet("the game was closed"); ttFreshHidden = true; t.s1 = t.s2 = 0; ttOver = false; } }   // the game just started: fresh scoreboard (done at once, even while the master switch is off, so switching it on later does not count as 'a new start')
    if (ttFreshHidden && (mhOpen || mhOffAct)) ttFreshHidden = false;   // a fight or match is already running (for example the master switch was turned on during it): the scoreboard shows now, it does not wait for the next one
    { static bool ttFightWas = false; const bool fightNow = mhOpen || mhOffAct; if (fightNow && !ttFightWas) { if (ttPreviewUntil > now) ttPreviewUntil = 0; for (uint64_t& u : ttPvBox) if (u > now) u = 0; } ttFightWas = fightNow; }   // a preview hides when a NEW real match / fight starts; one opened during a fight (Training Mode) stays
    bool pvB[4]; for (int k = 0; k < 4; ++k) pvB[k] = now < ttPreviewUntil || now < ttPvBox[k];   // the preview of all four boxes, or of that one box
    const bool pv = pvB[0] || pvB[1] || pvB[2] || pvB[3], live = t.master && !ttHideAll;   // live: the real boxes (the master switch is on and the hide-all key is not pressed)
    if (!pv && !live) return;
    // WHERE the live boxes (scoreboard, timer, notes) show: 0 only in a fight, warm-up, practice or match (default), 1 only in a real match, 2 off in the main menu until the next fight (also select screens stay off), 3 always, 4 everywhere except the main menu. Worked out only when a live box is on.
    bool whereOk = true;
    if (live && t.sbWhere != 3 && (t.sb.on || t.tm.on || t.nt.on)) {
        const bool real = mhOpen || mhOffAct; const std::string world = t8e::StageWatch::WorldName();   // the level the game is in: "MainMenu_PL" main menu, "PolarisBattlePL" fight or warm-up, others loading / select screens
        const bool known = !world.empty();
        const bool fight = known ? world == "PolarisBattlePL" : (real || (vfx::engineOk.load() && vfx::FightNow()));
        static bool menuLatch = false;   // set in the main menu, cleared when a fight or warm-up starts: the boxes stay off on the way (quick match, select screens, loading) until then
        if (known && world == "MainMenu_PL") menuLatch = true; else if (fight || real) menuLatch = false;
        const bool inMenuLevel = known && world == "MainMenu_PL";   // the game is in the main menu level: an old "fight" flag that was not cleared (leaving an offline fight to the main menu) must not keep the boxes on
        whereOk = t.sbWhere == 1 ? (real && !inMenuLevel) : t.sbWhere == 0 ? ((fight || real) && !inMenuLevel) : t.sbWhere == 4 ? (known ? world != "MainMenu_PL" : (fight || MvsInLoungeNow())) : !menuLatch;
    }
    const bool prevOn = ttPrevView > 0 && now < ttPrevUntil && ttPrevView <= static_cast<int>(ttPrev.size()); if (!prevOn) ttPrevView = 0;
    ovSplit.mode = t.sbBgMode; ovSplit.fade = t.sbFade; ovSplit.border = t.sbBorderMode; ovSplit.thick = t.sbBorderThick; ovSplit.scoreNear = t.sbScoreNear;
    if (prevOn && !pvB[0] && live) TtDrawBoard(TtPrevLines(ttPrevView - 1), false);   // the last-5 view replaces the live scoreboard for a few seconds (also when the scoreboard itself is switched off)
    else if ((live && whereOk && t.sb.on && (!ttFreshHidden || t.sbWhere == 3)) || pvB[0]) { auto L = TtScoreLines(pvB[0]); if (!L.empty()) TtDrawBoard(L, pvB[0]); }   // "Always, also in the main menu" (sbWhere 3) shows it at once, also right after the game started
    if ((live && whereOk && t.tm.on) || pvB[1]) OvDraw(t.tm, TtTimerLines(now), pvB[1]);
    if ((live && whereOk && t.nt.on) || pvB[2]) { auto L = TtNotesLines(pvB[2]); if (!L.empty()) OvDraw(t.nt, L, pvB[2]); }
    if (pvB[3]) OvDraw(t.wn, TtWinnerLines(true), true);
    else if (live && t.wn.on && ttOver && now - ttOverAt < static_cast<uint64_t>(t.winSecs) * 1000) OvDraw(t.wn, TtWinnerLines(false), false);
    else if (live && t.wn.on && now < ttToastUntil) OvDraw(t.wn, ttToast, false);
}
static void TtKeyPoll(const std::function<bool(int)>& edge) {
    TtCfg& t = Ex.tt;
    if (edge(t.kP1Up)) TtPoint(0, 1); if (edge(t.kP1Dn)) TtPoint(0, -1); if (edge(t.kP2Up)) TtPoint(1, 1); if (edge(t.kP2Dn)) TtPoint(1, -1);
    if (edge(t.kPics)) { t.picShow = !t.picShow; SaveAllSettings(); Notify(t.picShow ? "SCOREBOARD PICTURES ON" : "SCOREBOARD PICTURES OFF", "", 1.5); }
    if (edge(t.kCycle)) TtCycle(); if (edge(t.kRefresh)) TtRefreshIds();
    if (edge(t.kNew)) TtNewSet(); if (edge(t.kTm)) TtTimerToggle(); if (edge(t.kTmReset)) TtTimerReset();
    if (edge(t.kSb)) { t.sb.on = !t.sb.on; SaveAllSettings(); Notify(t.sb.on ? "SCOREBOARD ON" : "SCOREBOARD OFF", "", 1.5); }
    if (edge(t.kSetLog)) { t.setLog = !t.setLog; SaveAllSettings(); Notify(t.setLog ? "SETS LOG ON" : "SETS LOG OFF", "", 1.5); }
    if (edge(t.kTmBox)) { t.tm.on = !t.tm.on; SaveAllSettings(); Notify(t.tm.on ? "TIMER BOX ON" : "TIMER BOX OFF", "", 1.5); }
    if (edge(t.kNtBox)) { t.nt.on = !t.nt.on; SaveAllSettings(); Notify(t.nt.on ? "NOTES BANNER ON" : "NOTES BANNER OFF", "", 1.5); }
    if (edge(t.kWnBox)) { t.wn.on = !t.wn.on; SaveAllSettings(); Notify(t.wn.on ? "WINNER BANNER ON" : "WINNER BANNER OFF", "", 1.5); }
    if (edge(t.kHide)) { ttHideAll = !ttHideAll; Notify(ttHideAll ? "TOURNAMENT BOXES HIDDEN" : "TOURNAMENT BOXES SHOWN", "", 1.5); }
    if (edge(t.kMaster)) { t.master = !t.master; SaveAllSettings(); Notify(t.master ? "TOURNAMENT TOOLS ON" : "TOURNAMENT TOOLS OFF", t.master ? "" : "Boxes hidden, no automatic points.", 2); }
    if (edge(t.kCoin)) TtCoin(); if (edge(t.kPick)) TtPickList();
}

// ---------------------------------------------------------------- text files for streaming tools
static void TtObsTick(uint64_t now) {
    const TtCfg& t = Ex.tt; static std::map<std::string, std::string> cache; static uint64_t next = 0; static std::shared_ptr<const VoiceChat::Avatar> lastPic[2]; static bool picWritten[2] = {false, false};
    if (!t.obs) { cache.clear(); lastPic[0] = lastPic[1] = nullptr; picWritten[0] = picWritten[1] = false; return; } if (now < next) return; next = now + 500;
    std::string n[2]; std::shared_ptr<const VoiceChat::Avatar> pic[2]; TtHide hid[2];
    if (ttIdHave) { for (int sd = 0; sd < 2; ++sd) { TtShowSide(sd, ttId, n[sd], pic[sd], &hid[sd]); if (!pic[sd]) pic[sd] = TtQAvatar(); } }   // a picture hidden "when the match is over" is the ? picture in the file   // streamer mode: the other player's name and picture are not written
    else { n[0] = TtName(0); n[1] = TtName(1); pic[0] = pic[1] = TtQAvatar(); if (Ex.streamer) n[1] = "Player"; }
    std::map<std::string, std::string> files = {{"p1_name.txt", n[0]}, {"p2_name.txt", n[1]}, {"p1_score.txt", hid[0].score ? "-" : std::to_string(t.s1)}, {"p2_score.txt", hid[1].score ? "-" : std::to_string(t.s2)}, {"round.txt", t.round}, {"format.txt", TtFormat()},
        {"scoreboard.txt", n[0] + " " + (hid[0].score ? "-" : std::to_string(t.s1)) + " - " + (hid[1].score ? "-" : std::to_string(t.s2)) + " " + n[1]}, {"timer.txt", TtTimerText(now)}, {"winner.txt", ttOver ? n[ttWinner & 1] : ""}};
    for (const auto& [name, text] : files) { auto it = cache.find(name); if (it != cache.end() && it->second == text) continue; if (OvWriteFileAtomic(TtObsDir() / name, text)) cache[name] = text; else gfx::LogLine(logTt, "could not write %s", name.c_str()); }
    for (int sd = 0; sd < 2; ++sd) {   // p1_avatar.png / p2_avatar.png: only written when the picture changed
        if (picWritten[sd] && lastPic[sd] == pic[sd]) continue; if (!pic[sd]) continue;
        const std::string png = TtPngEncode(*pic[sd], 128);
        if (!png.empty() && OvWriteFileAtomic(TtObsDir() / (sd == 0 ? "p1_avatar.png" : "p2_avatar.png"), png)) { lastPic[sd] = pic[sd]; picWritten[sd] = true; } else { picWritten[sd] = true; lastPic[sd] = pic[sd]; gfx::LogLine(logTt, "could not write the picture file of player %d", sd + 1); }
    }
}


// ---------------------------------------------------------------- the shared PEOPLE list and the player search (Match log, Players and Sets log tabs)
static std::string FpLower(std::string s) { for (char& c : s) c = static_cast<char>(tolower(static_cast<unsigned char>(c))); return s; }
// Where else does this PEOPLE-list player appear?  bit 0 = Match log, bit 1 = finished sets, bit 2 = saved tournament players (used by the list's filter)
static int PeopleSeenIn(const HistRow& r) {
    static uint64_t at = 0; static std::set<uint64_t> inMatches; static std::set<std::string> inSets, inRoster;
    const uint64_t now = GetTickCount64();
    if (now >= at) {
        at = now + 2500; inMatches.clear(); inSets.clear(); inRoster.clear(); MhEnsure(); for (const auto& m : mhList) if (m.opp) inMatches.insert(m.opp);
        TtEnsureSets(); for (const auto& s : ttSets) { inSets.insert(FpLower(s.p1)); inSets.insert(FpLower(s.p2)); } for (const auto& n : TtSplitList(Ex.tt.roster)) inRoster.insert(FpLower(n));
    }
    const std::string nm = FpLower(PeopleShown(r)); int v = 0; if (inMatches.count(r.id)) v |= 1; if (!nm.empty() && inSets.count(nm)) v |= 2; if (!nm.empty() && inRoster.count(nm)) v |= 4; return v;
}
// The extra right-click commands of the PEOPLE list. The list itself lives in ExtrasUI.h and is the same list on the Extras tab, the Camera tab and the
// MATCHES & HISTORY / TOURNAMENT TOOLS tabs, so these commands are the same everywhere.
static bool peoOpenNote = false, peoOpenRen = false, peoOpenDel = false; static uint64_t peoId = 0; static char peoBuf[130] = {}; static std::string peoName;
static void PeopleExtraMenu(const HistRow& r) {   // the commands every PEOPLE list right-click has, wherever the list is shown
    const bool real = r.id != 0; const bool steam = real && (r.id >> 32) == 0x01100001ull && !r.console; const std::string nm = r.name, shown = PeopleShown(r);   // nm = the saved name (empty for console players), shown = what the list shows
    const auto setBlock = [&](bool v, bool t2, bool c) { HistRow h = r; h.blockVoice = v; h.blockText = t2; h.blockCam = c; HistWrite(h); friendDirty = true; PeopleLog(std::string("BLOCK CHANGED  ") + PeopleWho(h)); };
    if (ImGui::MenuItem("Friend", nullptr, r.isFriend, real)) LobbySetFriend(r.id, r.console, -1, nm, r.platId, !r.isFriend);
    if (ImGui::MenuItem("Edit the note...", nullptr, false, real)) { peoId = r.id; peoName = nm; snprintf(peoBuf, sizeof peoBuf, "%s", r.note.c_str()); peoOpenNote = true; }
    if (ImGui::MenuItem("Rename...", nullptr, false, real)) { peoId = r.id; peoName = nm; snprintf(peoBuf, sizeof peoBuf, "%s", nm.c_str()); peoOpenRen = true; }
    if (ImGui::BeginMenu("Word filter for this player", real)) {   // this player's own choice wins over the general word filter (TEXT CHAT > Settings)
        const CfPl cur = CfPlayerGet(r.id); bool changed = false; int mode = cur.mode, style = cur.style;
        if (ImGui::MenuItem("Follow my filter settings", nullptr, mode == 0)) { mode = 0; changed = true; }
        if (ImGui::MenuItem("Always hide bad words from this player", nullptr, mode == 1)) { mode = 1; changed = true; }
        if (ImGui::MenuItem("Never hide words from this player", nullptr, mode == 2)) { mode = 2; changed = true; }
        ImGui::Separator();
        ImGui::BeginDisabled(mode == 2);
        if (ImGui::BeginMenu("Replace a bad word with")) {
            static const char* const nm4[] = {"Follow my filter settings", "Stars (****)", "[filtered]", "First letter + stars (f***)", "Four stars (****), always the same length"};
            if (ImGui::MenuItem(nm4[0], nullptr, style < 0)) { style = -1; changed = true; }
            if (ImGui::MenuItem("Stars, as long as the word", nullptr, style == 0)) { style = 0; changed = true; }
            if (ImGui::MenuItem("[filtered]", nullptr, style == 1)) { style = 1; changed = true; }
            if (ImGui::MenuItem("First letter + stars", nullptr, style == 2)) { style = 2; changed = true; }
            if (ImGui::MenuItem("Four stars (always the same)", nullptr, style == 3)) { style = 3; changed = true; }
            ImGui::EndMenu();
        }
        ImGui::EndDisabled();
        if (changed) { CfPlayerSet(r.id, mode, style); SaveAllSettings(); }
        ImGui::TextDisabled("Applies to their messages on screen and in the Logs tab.");
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("Blocks (one at a time)", real)) {
        if (ImGui::MenuItem("Voice (muted for me)", nullptr, r.blockVoice)) setBlock(!r.blockVoice, r.blockText, r.blockCam);
        if (ImGui::MenuItem("Text (their messages are dropped)", nullptr, r.blockText)) setBlock(r.blockVoice, !r.blockText, r.blockCam);
        if (ImGui::MenuItem("Camera (never requested, shown or sent)", nullptr, r.blockCam)) setBlock(r.blockVoice, r.blockText, !r.blockCam);
        ImGui::EndMenu();
    }
    if (ImGui::MenuItem("Remove from the list...", nullptr, false, real)) { peoId = r.id; peoName = nm; peoOpenDel = true; }
    ImGui::Separator();
    if (ImGui::MenuItem("Copy the name", nullptr, false, !shown.empty())) ImGui::SetClipboardText(shown.c_str());
    if (ImGui::MenuItem("Copy the Steam ID", nullptr, false, steam)) ImGui::SetClipboardText(std::to_string(r.id).c_str());
    if (ImGui::MenuItem("Copy the Tekken ID", nullptr, false, !r.tekken.empty())) ImGui::SetClipboardText(TekkenFmt(r.tekken).c_str());
    if (ImGui::MenuItem("Copy the profile link", nullptr, false, steam)) ImGui::SetClipboardText(("https://steamcommunity.com/profiles/" + std::to_string(r.id)).c_str());
    if (ImGui::MenuItem("Open the Steam profile", nullptr, false, steam)) VoiceChat::openProfileRequest = r.id;
    ImGui::Separator();
    if (ImGui::BeginMenu("Matches & History", real)) {
        int w = 0, l = 0, n = 0; for (const auto& mm : mhList) if (mm.opp == r.id) { ++n; if (mm.result == 1) ++w; else if (mm.result == 2) ++l; }
        MhMatch* last = MhLastWith(r.id);
        ImGui::TextDisabled("Record against them: %d - %d  (%d match(es))", w, l, n);
        if (last) ImGui::TextDisabled("Last match: %s, %s", OvStamp(last->start, true).c_str(), last->result == 1 ? "win" : last->result == 2 ? "loss" : "not marked"); else ImGui::TextDisabled("No match with them in the log yet.");
        ImGui::Separator();
        if (ImGui::MenuItem("Mark their last match as a WIN", nullptr, false, last != nullptr)) MhResult(last, 1);
        if (ImGui::MenuItem("Mark their last match as a LOSS", nullptr, false, last != nullptr)) MhResult(last, 2);
        if (ImGui::MenuItem("Star their last match", nullptr, last && last->star, last != nullptr)) { last->star = !last->star; MhSave(); }
        if (ImGui::MenuItem("Show all their matches in the Match log tab", nullptr, false, !shown.empty())) { snprintf(mhFindBuf, sizeof mhFindBuf, "%s", shown.c_str()); Notify("MATCH LOG SEARCH SET", "Open the Match log tab to see their matches.", 3); }
        if (ImGui::MenuItem("Add a match with them by hand")) MhAddManual(r.id, shown);
        ImGui::Separator();
        if (ImGui::MenuItem("Add to the Players tab")) MhPinAdd(r.id, shown);
        if (ImGui::MenuItem("Remove from the Players tab")) MhPinRemove(r.id);
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("Tournament", !shown.empty())) {
        if (ImGui::MenuItem("Add to my saved tournament players")) TtRosterAdd(shown);
        if (ImGui::MenuItem("Set as player 1 in the Set tab")) { Ex.tt.p1 = shown.substr(0, 40); SaveAllSettings(); }
        if (ImGui::MenuItem("Set as player 2 in the Set tab")) { Ex.tt.p2 = shown.substr(0, 40); SaveAllSettings(); }
        if (ImGui::MenuItem("Add a set by hand, they are player 1")) TtAddSetWith(shown, 0);
        if (ImGui::MenuItem("Add a set by hand, they are player 2")) TtAddSetWith(shown, 1);
        if (ImGui::MenuItem("Show their sets in the Sets log tab")) { snprintf(ttFindBuf, sizeof ttFindBuf, "%s", shown.c_str()); Notify("SETS LOG SEARCH SET", "Open the Sets log tab to see their sets.", 3); }
        ImGui::EndMenu();
    }
}
static void PeopleExtraModals() {   // the small windows the commands above open (drawn once per PEOPLE list)
    if (peoOpenNote) { ImGui::OpenPopup("Edit the note##peonote"); peoOpenNote = false; }
    if (peoOpenRen) { ImGui::OpenPopup("Rename##peoren"); peoOpenRen = false; }
    if (peoOpenDel) { ImGui::OpenPopup("Remove player##peodel"); peoOpenDel = false; }
    if (ImGui::BeginPopupModal("Edit the note##peonote", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::SetNextItemWidth(380); ImGui::InputText("##peonotebuf", peoBuf, sizeof peoBuf);
        if (ImGui::Button("Save")) { PlayerNoteSet(peoId, false, -1, peoName, "", OvClean(peoBuf)); friendDirty = true; ImGui::CloseCurrentPopup(); }
        ImGui::SameLine(); if (ImGui::Button("Cancel")) ImGui::CloseCurrentPopup(); ImGui::EndPopup();
    }
    if (ImGui::BeginPopupModal("Rename##peoren", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        OvNote("Changes the name in the PEOPLE list, on every match of this player in the Match log, and on their Players tab pin.");
        ImGui::SetNextItemWidth(380); ImGui::InputText("##peorenbuf", peoBuf, sizeof peoBuf);
        if (ImGui::Button("Save")) { MhRenamePlayer(peoId, OvClean(peoBuf)); ImGui::CloseCurrentPopup(); }
        ImGui::SameLine(); if (ImGui::Button("Cancel")) ImGui::CloseCurrentPopup(); ImGui::EndPopup();
    }
    if (ImGui::BeginPopupModal("Remove player##peodel", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("Remove %s from the PEOPLE list?", HideName(peoName.empty() ? std::to_string(peoId) : peoName).c_str());
        ImGui::TextDisabled("This also removes their friend mark, note and blocks. Your Match log is not changed.");
        if (ImGui::Button("Yes, remove")) { HistDelete(peoId); friendDirty = true; ImGui::CloseCurrentPopup(); }
        ImGui::SameLine(); if (ImGui::Button("Cancel")) ImGui::CloseCurrentPopup(); ImGui::EndPopup();
    }
}
static void DrawPeopleSections(const char* id) {
    ImGui::PushID(id);
    if (ImGui::CollapsingHeader("PEOPLE LIST  (the same list as the Extras and Camera tabs)###peoplehdr")) {
        OvNote("ONE list for everything, with one search box. Friends, notes and blocks you set here are the same ones as on the Extras tab (PEOPLE) and on the Camera tab ('Block list and friends'), and the other way round. Search by name, Steam ID, Tekken ID, platform name or note; the filter box can also show only players from your Match log, finished sets or saved tournament players. RIGHT-CLICK a name for: block, copy IDs, open the profile, use them in the Set tab, pin them to the Players tab, add a match by hand or show their matches.");
        DrawPeopleList(false);
    }
    Tip("The same list as on the Extras tab (VOICE, TEXT, CAMERA chapter) and the Camera tab. Friend, note and the three blocks (voice, text, camera) work exactly the same here. Nothing is copied: it is one list shown in several places. Players who only have a name (no Steam ID) from a set you typed in are not in this list; they are in the Sets log and the Set tab's saved players.");
    ImGui::PopID();
}

// ---------------------------------------------------------------- the page
static void TtResetSet() { TtCfg d; TtCfg& t = Ex.tt; t.firstTo = d.firstTo; t.autoNext = d.autoNext; t.meSide = d.meSide; t.linkResult = d.linkResult; t.linkSet = d.linkSet; t.askWinner = d.askWinner; t.serOn = d.serOn; t.serOff = d.serOff; t.endOn = d.endOn; t.endOff = d.endOff; t.startMode = d.startMode; t.master = d.master; SaveAllSettings(); }
static void TtResetOverlays() { LbReset(); const TtCfg d; TtCfg& t = Ex.tt; t.sbWhere = d.sbWhere; t.sb = d.sb; t.tm = d.tm; t.nt = d.nt; t.wn = d.wn; t.sbStyle = d.sbStyle; t.sbSpacing = d.sbSpacing; t.sbBgMode = d.sbBgMode; t.sbFade = d.sbFade; t.sbBorderMode = d.sbBorderMode; t.sbBorderThick = d.sbBorderThick; t.sbNameSz = d.sbNameSz; t.sbScoreSz = d.sbScoreSz; t.sbInfoSz = d.sbInfoSz; t.sbNames = d.sbNames; t.sbMax = d.sbMax; t.sbRound = d.sbRound; t.sbFt = d.sbFt; t.sbScores = d.sbScores; t.sbGame = d.sbGame; t.sbInfoMode = d.sbInfoMode; t.sbScoreNear = d.sbScoreNear; t.winSecs = d.winSecs; t.ntLines = d.ntLines; SaveAllSettings(); }
static void TtFolderPicked() {
    const int st = pickState.load(); if ((st != 2 && st != 3) || (pickKind != 26 && pickKind != 27)) return;
    std::wstring chosen; { std::lock_guard lock(pickMutex); chosen = pickResult; } const int kind = pickKind; pickState = 0; if (st != 2 || chosen.empty()) return;
    if (kind == 26) { Ex.tt.dir = Utf8(chosen); ttSetsLoaded = false; ttStatus = "Files are now kept in: " + Utf8(chosen); } else { Ex.tt.logDir = Utf8(chosen); ttStatus = "The log file will now be written in: " + Utf8(chosen); }
    SaveAllSettings();
}
static void TtText(const char* label, std::string& s, int cap, float width, const char* hint = nullptr) {
    char buf[512]; snprintf(buf, sizeof buf, "%s", s.c_str()); ImGui::SetNextItemWidth(width);
    const bool ch = hint ? ImGui::InputTextWithHint(label, hint, buf, (std::min)(cap + 1, 511)) : ImGui::InputText(label, buf, (std::min)(cap + 1, 511));
    if (ch) s = buf; if (ImGui::IsItemDeactivatedAfterEdit()) SaveAllSettings();
}
static void TtRosterAdd(const std::string& name) { if (name.empty()) return; auto v = TtSplitList(Ex.tt.roster); for (const auto& x : v) if (x == name) return; if (v.size() >= 40) return; v.push_back(name); std::string o; for (const auto& x : v) o += x + "|"; Ex.tt.roster = o; SaveAllSettings(); }
static void TtPlayerPicker(const char* id, int side) {
    const auto v = TtSplitList(Ex.tt.roster); std::string& dst = side == 0 ? Ex.tt.p1 : Ex.tt.p2;
    ImGui::SetNextItemWidth(180); if (ImGui::BeginCombo(id, "Pick from saved players")) { for (const auto& n : v) if (ImGui::Selectable(n.c_str())) { dst = n; SaveAllSettings(); } if (v.empty()) ImGui::TextDisabled("none saved yet"); ImGui::EndCombo(); }
}
static void TtMasterSwitch() {   // the tournament on / off switch and the hide / show control: shown on the Set tab AND the Overlays tab (the same settings, the same keys)
    TtCfg& t = Ex.tt;
    if (ImGui::Checkbox("Tournament tools ON (everything in this chapter)", &t.master)) SaveAllSettings(); LwTarget(205);
    Tip("Default OFF. The master switch: when off, no box is drawn and nothing is counted or logged by this chapter.");
    HotkeyRow("Key: tools on / off", 71, &t.kMaster, "Unassigned by default. The same switch as the tick above.");
    HotkeyRow("Key: hide / show boxes / overlays", 70, &t.kHide, "Unassigned by default. Hides every tournament box on the game screen at once; the tools keep working. The same as the button.");
    if (ImGui::Button(ttHideAll ? "Show boxes / overlays##ttshowhide" : "Hide boxes / overlays##ttshowhide")) { ttHideAll = !ttHideAll; Notify(ttHideAll ? "TOURNAMENT BOXES HIDDEN" : "TOURNAMENT BOXES SHOWN", "", 1.5); }
    Tip("Hide / show boxes / overlays: hides every tournament box on the game screen at once, or shows them again. The tools keep working while hidden. Always available, even when the tools are off. Boxes are shown by default.");
}
// ---------------------------------------------------------------- scoreboard: names, pictures, library, last scores (menu)
static void DrawTtPicLibrary(int list) {
    TtCfg& t = Ex.tt; const int m = list / 2, w = list % 2; const float sz = ImGui::GetFontSize() * 2.6f; int shown = 0, del = -1; ImDrawList* dl = ImGui::GetWindowDrawList();
    ImGui::PushID(list);
    for (int i = 0; i < 10; ++i) {
        if (t.lib[list][i].empty()) continue; if (shown++) ImGui::SameLine();
        ImGui::PushID(i); const ImVec2 at = ImGui::GetCursorScreenPos();
        if (ImGui::InvisibleButton("##pic", ImVec2(sz, sz))) { t.picSel[m][w] = i; t.picSrc[m][w] = 1; ttIdForce = true; SaveAllSettings(); }
        Tip("Click: use this picture. Right-click: delete it from the list.");
        if (ImGui::BeginPopupContextItem("##picdel")) { if (ImGui::Selectable("Delete this picture")) { del = i; ImGui::CloseCurrentPopup(); } ImGui::EndPopup(); }
        auto av = TtAvLoad(t.lib[list][i]); DrawAvatar(dl, at, sz, av ? av : TtQAvatar());
        if (t.picSrc[m][w] == 1 && t.picSel[m][w] == i) dl->AddRect(ImVec2(at.x - 2, at.y - 2), ImVec2(at.x + sz + 2, at.y + sz + 2), IM_COL32(120, 230, 160, 255), 0.0f, 0, 2.0f);
        ImGui::PopID();
    }
    if (!shown) ImGui::TextDisabled("No pictures in this list yet.");
    if (del >= 0) TtLibDelete(list, del);
    const bool busy = pickState.load() == 1 || ttImpBusy.load() != 0;
    ImGui::BeginDisabled(busy || shown >= 10); if (ImGui::Button("Add a picture...")) { ttImpTarget = list; PickAsync(28, std::wstring()); } ImGui::EndDisabled();
    Tip("Choose a picture file (png, jpg, bmp, gif). It is cut to a square and shrunk to 64 x 64, saved in the mod's 'avatars' folder next to the settings and used for this side. Up to 10 per list.");
    ImGui::SameLine(); ImGui::TextDisabled("%d / 10", shown);
    { std::string msg; { std::lock_guard lk(ttImpMx); msg = ttImpMsg; } if (!msg.empty()) ImGui::TextColored(ImVec4(1, 0.7f, 0.4f, 1), "%s", msg.c_str()); }
    ImGui::PopID();
}
static void DrawTtNamesPictures() {
    TtCfg& t = Ex.tt; ImGui::PushID("ttnp");
    OvNote("By default the scoreboard shows YOUR Steam name and picture on your side and the other player's Steam name and picture on theirs. When a name is not known (offline, against the CPU, console players) it shows 'Player' and a ? picture. Online and offline are set separately.");
    { static const char* cn[] = {"In-game Tekken name (default)", "Console account name", "Tekken ID"}; static const char* pn[] = {"In-game Tekken name (default)", "Steam name", "Tekken ID"};
      ImGui::SetNextItemWidth(ImGui::GetFontSize() * 16); if (ImGui::Combo("Console opponent: show their##ttcon", &t.oppNameCon, cn, 3)) SaveAllSettings();
      Tip("Online only, and only while the name is on automatic. For a console player there is no Steam name. 'In-game Tekken name' is their name in the game (for example Christos). If the mod cannot read it yet, it shows the console account name instead, then the Tekken ID, and 'Player' only when nothing is known. The picture is a game controller.");
      ImGui::SetNextItemWidth(ImGui::GetFontSize() * 16); if (ImGui::Combo("PC (Steam) opponent: show their##ttpc", &t.oppNameSteam, pn, 3)) SaveAllSettings();
      Tip("Online only, and only while the name is on automatic. 'In-game Tekken name' is their name in the game. If the mod cannot read it yet, their Steam name is shown instead (default behaviour until the Tekken name can be read), then the Tekken ID, then 'Player'.");
      if (ImGui::Checkbox("If my choice is not known, show the next available name", &t.oppNameFb)) SaveAllSettings();
      Tip("Default ON. When the name you chose above is not known, the next one is used: Tekken name, then console account / Steam name, then Tekken ID, and 'Player' only if none is known. Untick it to show ONLY the name you chose (otherwise 'Player'). Note: the in-game Tekken name cannot be read yet, so with this unticked and 'In-game Tekken name' chosen you will see 'Player'.");
      OvNote("The in-game Tekken name is not stored in a place the mod knows yet. Until it is found, the choices fall back to the account / Steam name. To help find it: Research Lab > Pattern & text search > type the name as it shows on the game screen, choose 'wide text (UTF-16)' and 'All writable game memory', search (offline or with the lab set to Full online).");
    }
    { static const char* nw[] = {"30 seconds", "1 minute", "2 minutes (default)", "5 minutes", "10 minutes", "Until the next match", "Do not ask after the match"}; ImGui::SetNextItemWidth(ImGui::GetFontSize() * 14);
      if (ImGui::Combo("Look for a missing opponent name after the match", &t.nameWait, nw, 7)) SaveAllSettings();
      Tip("Only for the other player's name on 'Steam name' (automatic), online. During a match the name is always read again every half second. If it is still missing when the match ends, it keeps being asked for in the warm-up for this long, and stops as soon as it is found. Default 2 minutes. 'Until the next match' has no limit; 'Do not ask after the match' stops at once."); }
    if (ImGui::Checkbox("Show pictures", &t.picShow)) SaveAllSettings(); Tip("Default ON. Round pictures next to the names on the scoreboard (online and offline, also in the last-scores view). A hotkey for it is just below.");
    HotkeyRow("Key: show / hide the pictures", 86, &t.kPics, "Unassigned by default. Turns the pictures of both players off or on together, online and offline, and in the last-scores view. Names and score stay. The choice is saved.");
    ImGui::SameLine(); if (ImGui::Checkbox("Hide my name", &t.hideMeName)) SaveAllSettings(); Tip("Default OFF. Your side shows 'Player' instead of your name (the picture stays).");
    ImGui::SameLine(); if (ImGui::Checkbox("Hide the other player's name", &t.hideOppName)) SaveAllSettings(); Tip("Default OFF. The other side shows 'Player' instead of their name (their picture stays; streamer mode hides that too).");
    if (ImGui::Button("Refresh names and pictures")) TtRefreshIds(); Tip("Reads the names and pictures again right now (also useful after you changed a library picture or when a name arrived late).");
    static const char* nsrc[] = {"Automatic (see the name choices above)", "Typed name", "Player"}; static const char* psrc[] = {"Automatic (Steam picture)", "One of my pictures", "Question mark (?)"};
    for (int m = 0; m < 2; ++m) {
        if (!ImGui::TreeNodeEx(m == 0 ? "ONLINE matches##npm" : "OFFLINE (warm-up, CPU, local play)##npm", m == 0 ? ImGuiTreeNodeFlags_DefaultOpen : ImGuiTreeNodeFlags_None)) continue;
        for (int who = 0; who < 2; ++who) {
            ImGui::PushID(m * 2 + who); ImGui::TextColored(ImVec4(0.6f, 0.85f, 1, 1), "%s", who == 0 ? "ME" : "THE OTHER PLAYER");
            ImGui::SetNextItemWidth(ImGui::GetFontSize() * 16); if (ImGui::Combo("Name##src", &t.nameSrc[m][who], nsrc, 3)) { ttIdForce = true; SaveAllSettings(); }
            Tip(who == 0 ? "Automatic: your Steam name. Typed name: the name below (empty = the name typed on the Set tab, or Player 1 / Player 2). Player: the word 'Player'."
                         : (m == 0 ? "Automatic: their Steam name once it is known (console players stay 'Player'). Typed name: the name below. Player: the word 'Player'."
                                   : "Automatic: offline there is no other player's name, so it shows 'Player'. Typed name: the name below. Player: the word 'Player'."));
            if (t.nameSrc[m][who] == 1) { ImGui::SameLine(); TtText("##nman", t.nameMan[m][who], 40, ImGui::GetFontSize() * 12, "typed name"); }
            if (who == 0) { static const char* mp[] = {"In-game Tekken name, else Steam name (default)", "Steam name, else in-game Tekken name"}; ImGui::SetNextItemWidth(ImGui::GetFontSize() * 20); if (ImGui::Combo("My name on automatic##mynp", &t.myNamePick[m], mp, 2)) { ttIdForce = true; SaveAllSettings(); }
                Tip("Only while my name is on Automatic. Default: your in-game Tekken name (the one the game shows under your life bar) when the mod knows it, and your Steam name when it does not. Online and offline have their own choice. For any name you like, choose 'Typed name' above."); }
            ImGui::SetNextItemWidth(ImGui::GetFontSize() * 16); if (ImGui::Combo("Picture##src", &t.picSrc[m][who], psrc, 3)) { ttIdForce = true; SaveAllSettings(); }
            Tip(who == 0 ? "Automatic: your Steam profile picture (? if it cannot be read). One of my pictures: choose below. Question mark: always the ? picture."
                         : (m == 0 ? "Automatic: their Steam profile picture (? for console players or when it cannot be read). One of my pictures: choose below. Question mark: always the ? picture."
                                   : "Automatic: offline there is no other player's picture, so it shows ?. One of my pictures: choose below (for example a CPU character). Question mark: always the ? picture."));
            { const char* ov[] = {"Keep everything (default)", "Hide the picture", "Hide picture + name", "Hide picture + name + score"}; ImGui::SetNextItemWidth(ImGui::GetFontSize() * 16);
              if (ImGui::Combo("When the match is over##over", &t.overLvl[m][who], ov, 4)) SaveAllSettings();
              Tip("Default: nothing is hidden. Choose what disappears from this side of the scoreboard once the match is over (back in the warm-up or the menus; it comes back when the next match starts). A hidden score shows '-'. The same choice also applies to the Stream (OBS) files (the picture file shows the ? picture)."); }
            if (t.picSrc[m][who] == 1) DrawTtPicLibrary(m * 2 + who);
            else { ImGui::SameLine(); if (ImGui::SmallButton("My pictures...")) { t.picSrc[m][who] = 1; ttIdForce = true; SaveAllSettings(); } Tip("Switches this side to your own pictures and shows the list."); }
            ImGui::PopID(); ImGui::Spacing();
        }
        ImGui::TreePop();
    }
    ImGui::Separator(); ImGui::TextUnformatted("NAMES UNDER THE LIFE BARS");
    OvNote("Optional extra text under each life bar, for example the Steam name next to the game's own Tekken name. OFF by default. Online and offline have their own settings. A box shows the name of the player on that life bar (you, when 'I am' on the Set tab says you are on that side).");
    { const uint64_t nowL = GetTickCount64(); const bool onL = lbPreviewUntil > nowL;
      if (ImGui::Button(onL ? "Close preview##lbprev" : (t.prevKeep ? "Preview (stays on)##lbprev" : "Preview (10 s)##lbprev"))) { lbPreviewUntil = onL ? 0 : (t.prevKeep ? UINT64_MAX : nowL + 10000); }
      Tip("Shows both names with sample text for 10 seconds (the mode you opened below: online or offline), even when the boxes are off. You can drag a box with the left mouse button while it shows. Press again to close it. It hides by itself when a real match starts. 'Keep the preview on until I close it' (Tournament chapter) makes it stay on."); }
    for (int m = 0; m < 2; ++m) {
        if (!ImGui::TreeNodeEx(m == 0 ? "ONLINE: names under the life bars##lbm" : "OFFLINE: names under the life bars##lbm", ImGuiTreeNodeFlags_None)) continue;
        lbPreviewMode = m;   // (the preview shows the mode that is open)
        for (int w = 0; w < 2; ++w) {
            ImGui::PushID(m * 10 + w + 500); ImGui::SetNextItemWidth(ImGui::GetFontSize() * 24);
            if (ImGui::Combo(w == 0 ? "My name shows" : "The other player's name shows", &t.lbSrc[m][w], kLbSrcNames, 5)) SaveAllSettings();
            Tip(w == 0 ? "Which name goes under MY life bar. The in-game Tekken name is only known when the game has shown it to the mod; if the chosen name is not known the scoreboard's name is used. Offline there is only your own name."
                       : "Which name goes under THE OTHER PLAYER's life bar. Console players have no Steam name: 'Steam name' then shows their console account name. In-game Tekken names of console players cannot be read yet. If the chosen name is not known the scoreboard's name is used. 'Custom' is ONE name for everybody (for example 'Rival').");
            if (t.lbSrc[m][w] == 4) { ImGui::SameLine(); TtText("##lbcus", t.lbCustom[m][w], 40, ImGui::GetFontSize() * 12, "custom name"); }
            ImGui::PopID();
        }
        DrawOvEditor(m == 0 ? "lb00" : "lb10", t.lb[m][0], TtCfg().lb[m][0], "The name of the player on the LEFT life bar (Player 1 side).", "Show a name under the LEFT life bar", "Default OFF. Draws that player's name on top of the game, under the left life bar. Drag it to the right place (open this page, press Preview, drag with the left mouse button).");
        DrawOvEditor(m == 0 ? "lb01" : "lb11", t.lb[m][1], TtCfg().lb[m][1], "The name of the player on the RIGHT life bar (Player 2 side).", "Show a name under the RIGHT life bar", "Default OFF. Draws that player's name on top of the game, under the right life bar. Drag it to the right place (open this page, press Preview, drag with the left mouse button).");
        ImGui::TreePop();
    }
    ImGui::Separator(); ImGui::TextUnformatted("PICTURE LOOK");
    if (OvRSlider("Picture size", &t.picSize, 50, 200, 100, "%d%%")) SaveAllSettings(); Tip("Relative to the text of the scoreboard (the pictures also grow and shrink with the box's Size slider).");
    if (OvRSlider("Picture opacity", &t.picAlpha, 10, 100, 100, "%d%%")) SaveAllSettings(); Tip("Its own opacity, separate from the box's opacity.");
    if (ImGui::Checkbox("Border", &t.picBorder)) SaveAllSettings(); ImGui::SameLine(); ImGui::BeginDisabled(!t.picBorder); OvColor("Border colour##pic", t.picBorderCol); ImGui::SameLine(); if (ImGui::Checkbox("Thick", &t.picThick)) SaveAllSettings(); ImGui::EndDisabled();
    Tip("A ring around each round picture. Thick is about three times as wide as thin.");
    if (OvRSlider("Picture tint", &t.picTint, 0, 100, 0, "%d%%")) SaveAllSettings(); ImGui::SameLine(); OvColor("Tint colour##pic", t.picTintCol);
    Tip("0 = the real colours. More mixes the picture towards the tint colour. Only the pictures are tinted, never the text or the box.");
    if (ImGui::Button("Reset names and pictures settings")) { const TtCfg d; for (int m = 0; m < 2; ++m) for (int w = 0; w < 2; ++w) { t.nameSrc[m][w] = 0; t.picSrc[m][w] = 0; t.picSel[m][w] = 0; t.nameMan[m][w].clear(); }
        t.picShow = d.picShow; t.hideMeName = false; t.hideOppName = false; t.picBorder = d.picBorder; t.picThick = false; t.picBorderCol = d.picBorderCol; t.picSize = 100; t.picAlpha = 100; t.picTint = 0; t.picTintCol = d.picTintCol; ttIdForce = true; SaveAllSettings(); }
    Tip("Puts every name / picture choice and the picture look back to the defaults. Your uploaded pictures stay in the lists.");
    ImGui::PopID();
}
static void DrawTtLastScores() {
    TtCfg& t = Ex.tt; ImGui::PushID("ttlast");
    ImGui::BeginDisabled(!t.master); if (ImGui::Button("Show the last scores on the game (cycle)")) TtCycle(); ImGui::EndDisabled();
    Tip("Each press shows the next one of your last 5 scores (different opponents, online and offline, people and CPU) on the scoreboard, with names and pictures; after the last one it goes back to the live score. It also goes back by itself after 9 seconds. Needs the tournament tools to be ON.");
    ImGui::SameLine(); if (ImGui::Button("Refresh names and pictures##last")) TtRefreshIds(); Tip("Reads the names and pictures of the scoreboard again right now.");
    HotkeyRow("Key: cycle the last 5 scores", 84, &t.kCycle, "Unassigned by default. Same as the button.");
    HotkeyRow("Key: refresh scoreboard names and pictures", 85, &t.kRefresh, "Unassigned by default. Same as the 'Refresh' button.");
    if (ttPrev.empty()) ImGui::TextDisabled("No finished scores yet (kept in memory, they are gone when the game closes).");
    for (size_t i = 0; i < ttPrev.size(); ++i) {
        std::string a, b; std::shared_ptr<const VoiceChat::Avatar> pa, pb; TtShowSide(0, ttPrev[i].id, a, pa); TtShowSide(1, ttPrev[i].id, b, pb);
        ImGui::Text("%d.  %s  %d - %d  %s   (%s)", static_cast<int>(i) + 1, a.c_str(), ttPrev[i].s1, ttPrev[i].s2, b.c_str(), ttPrev[i].online ? "online" : "offline");
    }
    ImGui::PopID();
}
static void DrawTtStreamerSwitch(const char* id) {
    XCheck("Streamer mode", Ex.streamer, "OFF by default. The same switch as in the Extras and Camera tabs. Hides the other player's name and picture on the scoreboard, in the Stream (OBS) files and everywhere else it is listed below.");
    StreamerExplain(id);
}
static void TtPreviewControls() {   // the preview button (press again to close) and the keep-on tickbox: shown on the Overlays tab and on the Set tab
    TtCfg& t = Ex.tt; const bool on = ttPreviewUntil > GetTickCount64();
    if (ImGui::Button(on ? "Close the preview##ttprev" : (t.prevKeep ? "Preview all four on the game screen (stays on)##ttprev" : "Preview all four on the game screen (12 s)##ttprev"))) OvPreviewToggle(&ttPreviewUntil, 12000);
    Tip("Shows all four boxes on the game screen with sample or real values, even if they are turned off, so you can place them. You can drag them with the left mouse button. Press it again to close the preview.");
    ImGui::SameLine(); if (ImGui::Checkbox("Keep the preview on until I close it##ttprevkeep", &t.prevKeep)) { SaveAllSettings(); if (!t.prevKeep && ttPreviewUntil == UINT64_MAX) ttPreviewUntil = GetTickCount64() + 12000; }
    Tip("Default OFF (the preview closes by itself after 12 seconds). ON: the preview stays until you press the button again. If you forget it and a real match starts, the preview is hidden and the real overlay takes over.");
}
static void DrawTtSetTab() {
    TtCfg& t = Ex.tt;
    TtMasterSwitch(); ImGui::Separator();
    TtSetLogSwitch(); TtPreviewControls(); ImGui::Separator();
    ImGui::TextUnformatted("PLAYERS"); OvNote("These typed names are used when a scoreboard name is set to 'Typed name' (Overlays tab > Scoreboard > Names and pictures). By default the scoreboard takes the Steam names by itself."); TtText("##ttp1", t.p1, 40, 220, "Player 1 name"); ImGui::SameLine(); TtPlayerPicker("##ttpick1", 0); ImGui::SameLine(); if (ImGui::SmallButton("Save name##1")) TtRosterAdd(t.p1);
    Tip("Adds this name to your list of saved players, so you can pick it again later.");
    TtText("##ttp2", t.p2, 40, 220, "Player 2 name"); ImGui::SameLine(); TtPlayerPicker("##ttpick2", 1); ImGui::SameLine(); if (ImGui::SmallButton("Save name##2")) TtRosterAdd(t.p2);
    if (ImGui::Button("Swap players (names and scores)")) TtSwapPlayers(); Tip("Swaps who is player 1 and player 2, with their scores. Useful when the game puts them on the other side.");
    ImGui::SameLine(); ImGui::BeginDisabled(TtSplitList(t.roster).empty()); if (ImGui::SmallButton("Clear saved names")) { t.roster.clear(); SaveAllSettings(); } ImGui::EndDisabled();
    ImGui::Separator(); ImGui::TextUnformatted("SET");
    ImGui::SetNextItemWidth(220); if (ImGui::BeginCombo("Round##ttround", t.round.empty() ? "(none)" : t.round.c_str())) { for (const char* r : kTtRounds) { if (ImGui::Selectable(*r ? r : "(none)", t.round == r)) { t.round = r; SaveAllSettings(); } } ImGui::EndCombo(); }
    ImGui::SameLine(); TtText("##ttroundtxt", t.round, 40, 220, "or type your own");
    const char* fts[] = {"Series (happy-go-lucky: score restarts for each new opponent)", "Best of 1 (first to 1)", "Best of 3 (first to 2)", "Best of 5 (first to 3)", "Best of 7 (first to 4)", "Best of 9 (first to 5)", "First to 6", "First to 7", "First to 8", "First to 9", "First to 10", "First to 11 to 30 (choose below)", "Unlimited (keeps counting)"};
    int fi = t.firstTo == -1 ? 0 : t.firstTo == 0 ? 12 : t.firstTo > 10 ? 11 : t.firstTo; ImGui::SetNextItemWidth(ImGui::GetFontSize() * 40);
    if (ImGui::Combo("Format", &fi, fts, 13)) { t.firstTo = fi == 0 ? -1 : fi == 12 ? 0 : fi == 11 ? 11 : fi; SaveAllSettings(); }
    Tip("Series: no 'first to'. The score counts every game and goes back to 0 by itself when a NEW opponent (online) or a NEW offline match (after the menus / character select) begins. Rematches against the same opponent, even with loading screens, keep counting. Pick a number for a normal first-to set. 'Unlimited' never finishes by itself until you press New set.");
    if (t.firstTo == -1) {
        ImGui::Indent(14);
        if (ImGui::Checkbox("Series in online matches", &t.serOn)) SaveAllSettings(); Tip("Default ON. A new opponent starts the score again from 0. When you finish with that opponent (back to the warm-up lobby) the score is logged to the Sets log if that is enabled.");
        if (ImGui::Checkbox("Series in offline matches", &t.serOff)) SaveAllSettings(); Tip("Default ON. A new offline match (after the menus / character select) starts the score again from 0. Rematches continue counting. Leaving the offline fight logs the score.");
        { const char* rm[] = {"Keep it until a new opponent or a fresh new match (default)", "Back to 0 after every match", "Only when I press New set", "Only when the game starts"}; ImGui::SetNextItemWidth(430); if (ImGui::Combo("When does the score go back to 0?", &t.resetMode, rm, 4)) SaveAllSettings();
          Tip("Default: the score stays on screen, also in the warm-up after an online match, until a NEW opponent starts an online match (a warm-up fight after an online match does not count and does not reset it). 'After every match' clears it when the match ends (the finished score is logged and kept in the last-5 list). 'Only when I press New set' never resets by itself. 'Only when the game starts' resets once when the game is started. Online and offline are detected separately; a fresh offline match after an online one needs New set (or the 'after every match' choice).\nApplies to the Series format."); }
        const char* endm[] = {"Leave the score on screen until the next opponent (default)", "Leave it for 30 seconds, then hide it", "Hide it right away", "Clear it to 0 - 0 right away (the box stays)", "Leave it until the next opponent or the next offline fight"};
        ImGui::SetNextItemWidth(430); if (ImGui::Combo("When I finish with an opponent (online)", &t.endOn, endm, 5)) SaveAllSettings();
        Tip("What happens to the score when you are back in the warm-up after an online match. Default: the score stays on screen, also while you play in the warm-up, until a new match with an opponent begins (the score then restarts at 0). 'Clear it to 0 - 0 right away' keeps the box but starts from zero after every opponent. 'Until the next opponent or the next offline fight' restarts at 0 as soon as a fight loads in the warm-up. The score is logged to the Sets log in every case (if enabled).");
        ImGui::SetNextItemWidth(430); if (ImGui::Combo("When I leave an offline match", &t.endOff, endm, 4)) SaveAllSettings();
        Tip("Default: the final score stays on screen until the next new offline match begins. Same choices as online (without the last one); set independently.");
        ImGui::Unindent(14);
    } else if (t.firstTo > 10) { int more = t.firstTo - 11; const char* nums[] = {"11","12","13","14","15","16","17","18","19","20","21","22","23","24","25","26","27","28","29","30"}; ImGui::SetNextItemWidth(120); ImGui::TextUnformatted("First to:"); ImGui::SameLine(); if (ImGui::Combo("##ttmore", &more, nums, 20)) { t.firstTo = more + 11; SaveAllSettings(); } Tip("Wins needed to finish the set (11 to 30)."); }
    if (ImGui::Checkbox("Keep the finished set on screen until I start a new one", &t.autoNext)) SaveAllSettings();
    Tip("Default ON: the final score stays on the scoreboard until you press New set. Untick it if you want the scoreboard to start a fresh set by itself after a while.");
    { const char* sm[] = {"Start fresh: scores 0 - 0, scoreboard hidden until the first game or New set", "Keep the last score and show it"}; ImGui::SetNextItemWidth(380); if (ImGui::Combo("When the game starts", &t.startMode, sm, 2)) SaveAllSettings(); }
    Tip("Default: when you start the game the scoreboard begins fresh, so last time's score is not on screen. It appears again when a game is scored, a match begins or you press New set. Choose 'Keep' to carry the score over game restarts (the winner banner never carries over).");
    ImGui::Separator();
    ImGui::PushStyleColor(ImGuiCol_Text, ttOver ? ImVec4(0.45f, 0.9f, 0.55f, 1) : ImGui::GetStyleColorVec4(ImGuiCol_Text));
    ImGui::Text("%s  %d  -  %d  %s", HideName(TtName(0)).c_str(), t.s1, t.s2, HideName(TtName(1)).c_str()); ImGui::PopStyleColor();
    ImGui::TextDisabled("%s  |  %s  |  %s", t.round.empty() ? "no round" : t.round.c_str(), TtFormat().c_str(), ttOver ? ("set finished: " + TtName(ttWinner) + " wins").c_str() : ("game " + std::to_string(t.s1 + t.s2 + 1)).c_str());
    const float bw = 110 * ImGui::GetFontSize() / 16.0f;
    if (ImGui::Button("P1  +1", ImVec2(bw, 0))) TtPoint(0, 1); ImGui::SameLine(); if (ImGui::Button("P1  -1", ImVec2(bw, 0))) TtPoint(0, -1); ImGui::SameLine(); ImGui::Dummy(ImVec2(20, 0)); ImGui::SameLine();
    if (ImGui::Button("P2  +1", ImVec2(bw, 0))) TtPoint(1, 1); ImGui::SameLine(); if (ImGui::Button("P2  -1", ImVec2(bw, 0))) TtPoint(1, -1);
    if (ImGui::Button("New set (scores to 0)")) TtNewSet();
    ImGui::SameLine(); ImGui::BeginDisabled(!t.master); if (ImGui::Button("Cycle last scores")) TtCycle(); ImGui::EndDisabled(); Tip("Shows the next one of your last 5 scores on the game's scoreboard (see 'LAST SCORES' on the Overlays tab).");
    ImGui::SameLine(); if (ImGui::Button("Refresh scoreboard names and pictures")) TtRefreshIds(); Tip("Reads your name / picture and the other player's again right now.");
    {   // direct score entry
        int a = t.s1, b2 = t.s2; ImGui::SetNextItemWidth(110); const bool c1 = ImGui::InputInt("Player 1 score", &a, 1, 1); ImGui::SameLine(); ImGui::SetNextItemWidth(110); const bool c2 = ImGui::InputInt("Player 2 score", &b2, 1, 1);
        if (c1 || c2) { a = std::clamp(a, 0, 999); b2 = std::clamp(b2, 0, 999); t.s1 = a; t.s2 = b2; if (!ttOver && (a >= TtFt() || b2 >= TtFt()) && a != b2) TtFinishSet(a > b2 ? 0 : 1); else if (ttOver && a < TtFt() && b2 < TtFt()) ttOver = false; SaveAllSettings(); gfx::LogLine(logTt, "scores typed in: %d - %d", a, b2); }
        Tip("Type the scores directly if a point was missed or added by mistake.");
    }
    ImGui::Separator(); ImGui::TextColored(ImVec4(0.6f, 0.85f, 1, 1), "SCORE FROM MY MATCHES  -  needs set-up, all OFF by default");
    OvNote("The game does not tell this mod who won a game. Choose how points get in: press the P1 / P2 keys yourself (below); or tick 'Ask who won' to see a reminder on screen; or link your Win / Loss result of MATCHES & HISTORY to this score. Tell the mod which side you are, then tick what you want.");
    ImGui::TextUnformatted("How are results recorded?"); DrawResultModeCombo("ttset");
    { const char* sides[] = {"Player 1", "Player 2"}; ImGui::SetNextItemWidth(160); if (ImGui::Combo("I am", &t.meSide, sides, 2)) { ttIdForce = true; SaveAllSettings(); } Tip("Which side of the scoreboard is you. Needed for the two links below."); }
    if (ImGui::Checkbox("Ask who won (shows a reminder with the point keys)", &t.askWinner)) SaveAllSettings();
    Tip("Default OFF. Adds a line to the 'Did you win?' box of MATCHES & HISTORY (turn that box on in Matches > Settings > RESULTS): it shows which key gives the point to which player. Press the P1 +1 or P2 +1 key (below) to answer.");
    if (ImGui::Checkbox("When I mark a match Win / Loss, add the point to the set", &t.linkResult)) SaveAllSettings();
    Tip("Default ON (also for results found by the Automatic mode). A WIN adds a point to your side, a LOSS to the other side. Not added when the set is already finished.");
    if (ImGui::Checkbox("When a point is added here, mark my last match", &t.linkSet)) SaveAllSettings();
    Tip("Default ON. Adding a point to your side marks your last match (if it is not marked yet and ended in the last 15 minutes) as a WIN, to the other side as a LOSS.");
    ImGui::Separator(); ImGui::TextUnformatted("KEYS (unassigned by default)");
    HotkeyRow("Player 1 +1", 56, &t.kP1Up, "Unassigned by default. Adds a point to player 1 without opening the overlay."); HotkeyRow("Player 1 -1", 57, &t.kP1Dn, "Unassigned by default. Takes a point back.");
    HotkeyRow("Player 2 +1", 58, &t.kP2Up, "Unassigned by default."); HotkeyRow("Player 2 -1", 59, &t.kP2Dn, "Unassigned by default."); HotkeyRow("New set", 60, &t.kNew, "Unassigned by default. Scores back to 0-0.");
    ImGui::Dummy(ImVec2(0, ImGui::GetTextLineHeight()));
    if (ImGui::Button("Reset this tab to defaults##ttsetreset")) TtResetSet(); Tip("Puts the format back to 'Series' with its tickboxes. Names, scores and keys are not changed; use New set for the scores.");
}
static void DrawTtOverlaysTab() {
    TtCfg& t = Ex.tt;
    OvNote("Four boxes can be drawn on the game: the scoreboard, a timer, a notes banner and a winner banner (also used for coin flip and random pick results). Each has its own position, size, colours and an option to drag it with the mouse. All OFF by default.");
    TtPreviewControls();
    ImGui::SameLine(); if (ImGui::Button("Reset all four boxes")) TtResetOverlays();
    Tip("Puts positions, sizes, colours and options of all four boxes back to the defaults (the scoreboard on, the other three off).");
    TtMasterSwitch();
    if (!t.master) OvNote("Tournament tools are OFF (tick 'Tournament tools ON' above): no box shows in the real game until they are on. The Preview buttons always work.");
    {   // the scoreboard's own switch and preview, here at the top too (the same setting as in the SCOREBOARD section below)
        ImGui::PushID("sbtop");
        if (ImGui::Checkbox("Show the SCOREBOARD during fights", &t.sb.on)) SaveAllSettings();
        Tip("Turns the scoreboard on in the real game. Needs 'Tournament tools ON'. It appears once a fight or match starts. Default ON. The same switch as the one in the SCOREBOARD section below.");
        ImGui::SameLine(); ImGui::SetNextItemWidth(ImGui::GetFontSize() * 24.0f);
        { static const char* wn[] = {"Only in a fight, warm-up, practice or match (default)", "Only in a real match (not warm-up or practice)", "Not after the main menu, until the next fight or warm-up", "Always, also in the main menu", "Everywhere except the main menu itself"};
          if (ImGui::BeginCombo("##sbwhere", wn[std::clamp(t.sbWhere, 0, 4)])) { for (int i = 0; i < 5; ++i) if (ImGui::Selectable(wn[i], i == t.sbWhere)) { t.sbWhere = i; SaveAllSettings(); } ImGui::EndCombo(); }
          Tip("Where the live boxes (scoreboard, timer, notes banner) show.\n- Only in a fight, warm-up, practice or match (default): they show only while a fight is on the screen, whether it is a warm-up, practice, or an online or offline match. They are gone in the main menu, character select, lobbies and loading screens.\n- Only in a real match (not warm-up or practice): gone in warm-up and practice too.\n- Not after the main menu, until the next fight or warm-up: gone from the main menu on, and stay gone in select screens and loading screens until a fight or warm-up starts; then they stay through lobbies and between matches until you are back in the main menu.\n- Always: also in the main menu, and right after the game starts (this choice also ignores the start setting that waits for the first game).\n- Everywhere except the main menu itself: also in select screens and loading screens.\nThis only decides WHERE they show. What the scoreboard does when a match or series ends is set below under 'When I finish with an opponent'. The preview buttons ignore it.");
          ImGui::SameLine(); if (ImGui::SmallButton("R##sbwhr")) { t.sbWhere = 0; SaveAllSettings(); } Tip("Back to the default: only in a fight, warm-up, practice or match."); }
        ImGui::SameLine(); const bool pvOn = ttPvBox[0] > GetTickCount64();
        const std::string pl = pvOn ? std::string("Close preview") : std::string("Preview scoreboard ") + (t.prevKeep ? "(stays on)" : "(12 s)");
        if (ImGui::SmallButton(pl.c_str())) OvPreviewToggle(&ttPvBox[0], 12000);
        Tip("Shows only the scoreboard on the game screen with sample text, even when it is switched off. Press again to close it.");
        ImGui::AlignTextToFramePadding(); ImGui::TextUnformatted("SCOREBOARD SIDE: my name on"); ImGui::SameLine();
        SideKindCombo(kSideScore, ImGui::GetFontSize() * 9.0f, 4);   // Auto / left / right: the same setting as the Sides drop-down in the header, the VOICE tab and the icon on the scoreboard
        ImGui::SameLine(); if (ImGui::SmallButton("Preview##sbside")) OvPreviewToggle(&ttPvBox[0], 12000);
        Tip("Shows the scoreboard with sample names for a few seconds, on the side you chose here (Auto: the side you stand on now). The same preview as 'Preview scoreboard'.\nChanging the side only changes where the names and scores are DRAWN. Your scores, sets and history are not changed.");
        ImGui::PopID();
    }
    {   // LAST 5 SCORES: right at the top, with the key
        ImGui::PushID("last5top"); ImGui::TextUnformatted("LAST 5 SCORES:"); ImGui::SameLine();
        ImGui::BeginDisabled(!t.master);
        if (ImGui::SmallButton("Next one")) TtCycle();
        Tip("Shows the next one of your last 5 finished scores on the game's scoreboard (names, pictures, score), newest first. After the 5th it goes back to the live score; it also goes back by itself after 9 seconds. Needs 'Tournament tools ON'. Same as the key below.");
        for (int k = 1; k <= 5; ++k) { ImGui::SameLine(); const bool have = k <= static_cast<int>(ttPrev.size()); ImGui::BeginDisabled(!have); if (ImGui::SmallButton((std::to_string(k) + "##l5").c_str())) TtShowPrev(k); ImGui::EndDisabled(); Tip(have ? "Shows this score straight away (1 = the newest) for 9 seconds." : "Nothing here yet: a finished series or set is kept on this list until the game closes."); }
        ImGui::SameLine(); if (ImGui::SmallButton("Back to live##l5")) TtShowPrev(0); Tip("Closes the last-score view and shows the live score again.");
        ImGui::EndDisabled();
        HotkeyRow("Key: show the next of the last 5 scores", 84, &t.kCycle, "Unassigned by default. Each press shows the next one of your last 5 scores on the scoreboard; after the last one it goes back to the live score. Same as the 'Next one' button.");
        ImGui::PopID();
    }
    if (ImGui::CollapsingHeader("SCOREBOARD", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::PushID("sbopts"); const char* st[] = {"One line:  Name  2 - 1  Name", "Two lines (one per player)", "Score only"}; ImGui::SetNextItemWidth(260); if (ImGui::Combo("Style", &t.sbStyle, st, 3)) SaveAllSettings();
        Tip("One line: name, score, score, name. Two lines: one row per player. Score only: just the two numbers.");
        { static const char* lays[] = {"Automatic (by width)", "All on one line (default)", "Info on its own line"}; ImGui::SetNextItemWidth(260); int l2 = std::clamp(t.sb.layout, 0, 2); if (ImGui::Combo("Layout of the info", &l2, lays, 3)) { t.sb.layout = l2; SaveAllSettings(); }
          Tip("All on one line: picture, name, round / format / game info and the score all sit in ONE row (default). Info on its own line: the info stays on a small line below. Automatic: one line when the box is wide enough. The same choice as 'Layout' further down and on the scoreboard's own 'Aa Text' list in the game."); }

        if (t.sbStyle == 0) {
            if (OvRSlider("Gap in the middle (between the two sides)", &t.sbSpacing, 0, 3000, 450, "%d%%")) SaveAllSettings();
            Tip("Default 100%. How far the left player (picture, name, score) and the right player are pushed apart, leaving a clear middle for the game's own round counter and round lights. 0% puts everything back on one compact line like before. Also on the scoreboard's own 'Aa Text' list in the game.");
            if (OvRSlider("Scores: distance from the names", &t.sbScoreNear, 0, 100, 70, "%d%%")) SaveAllSettings();
            Tip("Default 70%. 0% = each score sits at the middle edge of its side. 100% = each score sits right next to its name (and the info after the name). Move the scores towards the names to keep the middle clear of the game's round lights. Also on the scoreboard's own 'Aa Text' list.");
            { static const char* im[] = {"Round + format on the left, game number on the right (default)", "Round on the left, format + game number on the right", "Everything on the left side", "Everything on the right side"}; ImGui::SetNextItemWidth(420); if (ImGui::Combo("Where the info goes", &t.sbInfoMode, im, 4)) SaveAllSettings(); }
            Tip("Shares the small info (match type, round name, format, game number) between the two sides of the scoreboard. Default: the round name and the format (for example 'Series') on the left player's side and the game number ('Game 2') on the right player's side. Also on the scoreboard's own 'Aa Text' list: click the row to go to the next choice.");
            ImGui::BeginDisabled(t.sbSpacing == 0); { const char* bm[] = {"Dissolve towards the middle (default)", "Two separate boxes", "One box that gets longer"}; ImGui::SetNextItemWidth(300); if (ImGui::Combo("Background when spaced apart", &t.sbBgMode, bm, 3)) SaveAllSettings(); }
            Tip("Dissolve: each side has its own shaded box that fades away towards the middle. Two separate boxes: two boxes with a clear gap between them. One box that gets longer: a single box that stretches to cover both sides and the middle.");
            { const char* bo[] = {"One border round each side (default)", "One big border round everything", "Outer edges only (open in the middle)", "No border"}; int bi = t.sb.border ? t.sbBorderMode : 3; ImGui::SetNextItemWidth(300);
              if (ImGui::Combo("Border when spaced apart", &bi, bo, 4)) { if (bi == 3) t.sb.border = false; else { t.sb.border = true; t.sbBorderMode = bi; } SaveAllSettings(); } }
            Tip("One border goes round the whole left side (all its rows together) and another round the right side, so the middle stays clear. One big border: a single border round both sides and the middle. Outer edges only: open towards the middle (best with Dissolve). No border: switches the border off (same as the Border tickbox below).");
            ImGui::BeginDisabled(!t.sb.border); if (OvRSlider("Border thickness", &t.sbBorderThick, 25, 400, 100, "%d%%")) SaveAllSettings(); ImGui::SameLine(); OvColor("Border colour##sbspl", t.sb.borderCol); ImGui::EndDisabled();
            Tip("Default 100%. Make the border thinner (down to 25%) or thicker (up to 400%), and pick its colour.");
            ImGui::BeginDisabled(t.sbBgMode != 0); if (OvRSlider("Dissolve length", &t.sbFade, 0, 100, 50, "%d%%")) SaveAllSettings(); ImGui::EndDisabled();
            Tip("Default 50%. How long the fade-out towards the middle is (only for the Dissolve background). 0% is a hard edge.");
            ImGui::EndDisabled();
            OvNote("The middle stays completely clear (no text, no border, and with Dissolve no background) so the game's round counter and lights show. The match info (type, round, format, game) and the live rounds are shared out between the left and right boxes.");
        }
        if (ImGui::TreeNode("Text sizes (scoreboard)")) {
            if (OvRSlider("Names", &t.sbNameSz, 30, 300, 100, "%d%%")) SaveAllSettings(); Tip("Size of the player names, on top of the box's own Size slider. Default 100%.");
            if (OvRSlider("Scores", &t.sbScoreSz, 30, 300, 100, "%d%%")) SaveAllSettings(); Tip("Size of the two score numbers (and the score-only style). Default 100%.");
            if (OvRSlider("Info lines", &t.sbInfoSz, 30, 300, 100, "%d%%")) SaveAllSettings(); Tip("Size of the small lines: match type, round, format, game and the live rounds. Default 100%.");
            ImGui::TreePop();
        }
        if (ImGui::TreeNode("Text font (all overlay boxes)")) {
            static const char* fam[] = {"Verdana (default)", "Segoe UI", "Arial", "Tahoma", "Calibri", "Consolas"};
            static const char* sty[] = {"Normal (default)", "Bold", "Italic", "Bold italic", "Thin / light", "Extra bold"};
            ImGui::SetNextItemWidth(ImGui::GetFontSize() * 17); if (ImGui::Combo("Font", &Ex.ovFont, fam, 6)) SaveAllSettings();
            Tip("The typeface of the text in the overlay boxes on the game screen (scoreboard, timer, notes, winner banner and the other overlay lines). Default Verdana. Uses the fonts installed with Windows.");
            ImGui::SetNextItemWidth(ImGui::GetFontSize() * 17); if (ImGui::Combo("Style", &Ex.ovFontStyle, sty, 6)) SaveAllSettings();
            Tip("Default Normal. Not every font has every style: Verdana has Normal, Bold, Italic and Bold italic; Segoe UI has all six; Arial has no Thin; Calibri has no Extra bold; Tahoma has Normal and Bold only. A style that does not exist uses the nearest one that does.");
            OvNote("Applies the next time the game starts (the game's font list is built once at start-up). Text sizes: the Size slider of each box, and the Text sizes (scoreboard) section above.");
            ImGui::TreePop();
        }
        const char* nm[] = {"P1 / P2", "Player names"}; ImGui::SetNextItemWidth(260); if (ImGui::Combo("Shown as", &t.sbNames, nm, 2)) SaveAllSettings();
        if (OvRSlider("Longest name (letters)", &t.sbMax, 6, 40, 18)) SaveAllSettings();
        if (ImGui::Checkbox("Rounds of the fight now (live)", &t.sbRounds)) SaveAllSettings();
        Tip("Default ON. A line under the score with the rounds won in the fight that is running, for example 'Rounds 1 - 0'. Counted automatically from the game, so it needs 'How are results recorded?' on Automatic and 'Record my matches' on. It disappears when no fight is being counted.");
        { static const char* mt[] = {"Not shown (default)", "Automatic: Online / Offline", "Casual match", "Quick match", "Ranked match", "Player match (lobby)", "Tournament", "Practice", "Versus CPU", "Local versus", "My own text..."};
          for (int m = 0; m < 2; ++m) { ImGui::PushID(m); ImGui::SetNextItemWidth(ImGui::GetFontSize() * 15); if (ImGui::Combo(m == 0 ? "Match type (online)" : "Match type (offline)", &t.mtype[m], mt, 11)) SaveAllSettings();
            Tip("A word at the start of the info line under the score, for example 'Ranked match  -  Series  -  Game 1'. The game does not tell the mod which kind of match it is, so you choose it by hand (online and offline separately). 'Automatic' only says Online or Offline."); 
            if (t.mtype[m] == 10) { ImGui::SameLine(); TtText("##mcust", t.mcustom[m], 40, ImGui::GetFontSize() * 14, "your text"); } ImGui::PopID(); } }
        if (ImGui::Checkbox("Score numbers (the set score next to each name)", &t.sbScores)) SaveAllSettings();
        Tip("Default ON. The two numbers of the set score next to the names, for example 1 and 0. Untick it to show only the names. The 'score only' style always shows them. The scores are still counted and saved in the match and tournament logs.");
        if (ImGui::Checkbox("Round name (for example Winners Final)", &t.sbRound)) SaveAllSettings();
        Tip("Shows the round name you typed on the Set tab, for example 'Winners Final'. Nothing is shown while that box is empty. This is NOT the word 'Series': that is the Format below.");
        if (ImGui::Checkbox("Format (Series, First to 3...)", &t.sbFt)) SaveAllSettings();
        Tip("Shows the format of the set from the Set tab: 'Series', 'First to 3' and so on. Untick it to remove the word 'Series' from the scoreboard.");
        if (ImGui::Checkbox("Game number (Game 2)", &t.sbGame)) SaveAllSettings();
        Tip("Shows which game of the set is being played, for example 'Game 2'.");
        ImGui::PopID();
        if (ImGui::TreeNodeEx("Names and pictures##sbnp", ImGuiTreeNodeFlags_None)) { DrawTtNamesPictures(); ImGui::TreePop(); }
        if (ImGui::TreeNodeEx("Last scores (cycle)##sblast", ImGuiTreeNodeFlags_None)) { DrawTtLastScores(); ImGui::TreePop(); }
        if (ImGui::TreeNodeEx("Streamer mode##sbstream", ImGuiTreeNodeFlags_None)) { DrawTtStreamerSwitch("tt"); ImGui::TreePop(); }
        DrawOvEditor("sb", t.sb, TtCfg().sb, "The scoreboard shows the live score from the Set tab.", "Show the SCOREBOARD during fights", "Turns the scoreboard on in the real game. Needs 'Tournament tools ON'. It appears once a fight or match starts. Default ON. 'Preview scoreboard' shows it anyway. The same switch as at the top of this tab.", &ttPvBox[0], &t.kSb, 63, "scoreboard", "Key: switch the SCOREBOARD on / off");
    }
    if (ImGui::CollapsingHeader("TIMER")) DrawOvEditor("tm", t.tm, TtCfg().tm, "Behaviour (countdown or stopwatch, length, warning) is on the Timer tab.", "Show the TIMER box in the game", "Turns the timer box on in the real game. Needs 'Tournament tools ON'. It shows 0:00 until you start the timer on the Timer tab. Default OFF.", &ttPvBox[1], &t.kTmBox, 74, "timer", "Key: switch the TIMER box on / off");
    if (ImGui::CollapsingHeader("NOTES BANNER")) {
        ImGui::PushID("ntopts"); if (OvRSlider("Most lines shown", &t.ntLines, 1, 12, 4)) SaveAllSettings(); ImGui::PopID();
        DrawOvEditor("nt", t.nt, TtCfg().nt, "The text comes from the 'Notes & rules' tab.", "Show the NOTES & RULES banner in the game", "Turns the notes banner on in the real game. The text comes from the Notes & rules tab. Needs 'Tournament tools ON'. Default OFF.", &ttPvBox[2], &t.kNtBox, 75, "notes", "Key: switch the NOTES banner on / off");
    }
    if (ImGui::CollapsingHeader("WINNER BANNER (also coin flip / random results)")) {
        ImGui::PushID("wnopts"); if (OvRSlider("Seconds the winner stays", &t.winSecs, 2, 60, 8)) SaveAllSettings(); ImGui::PopID();
        DrawOvEditor("wn", t.wn, TtCfg().wn, "Shown when a set is won, and for a few seconds after a coin flip or a random pick.", "Show the WINNER banner when a set is won", "Shows the winner banner when a set is won, and for a few seconds after a coin flip or random pick. Needs 'Tournament tools ON'. Default OFF.", &ttPvBox[3], &t.kWnBox, 76, "winner banner", "Key: switch the WINNER banner on / off");
    }
}
static void DrawTtTimerTab() {
    TtCfg& t = Ex.tt; const uint64_t now = GetTickCount64();
    ImGui::Text("%s   %s", t.tmMode == 0 ? "Timer" : "Stopwatch", TtTimerText(now).c_str());
    if (ImGui::Button(ttTmRun ? "Pause" : "Start")) TtTimerToggle(); ImGui::SameLine(); if (ImGui::Button("Reset")) TtTimerReset();
    ImGui::Separator();
    const char* modes[] = {"Countdown (a break or a time limit)", "Stopwatch (counts up)"}; ImGui::SetNextItemWidth(300); if (ImGui::Combo("Mode", &t.tmMode, modes, 2)) { TtTimerReset(); SaveAllSettings(); }
    ImGui::BeginDisabled(t.tmMode != 0);
    ImGui::SetNextItemWidth(160); if (ImGui::SliderInt("Minutes", &t.tmMin, 0, 120)) SaveAllSettings(); ImGui::SetNextItemWidth(160); if (ImGui::SliderInt("Seconds", &t.tmSec, 0, 59)) SaveAllSettings();
    ImGui::SetNextItemWidth(160); if (ImGui::SliderInt("Turn red in the last (seconds, 0 = never)", &t.tmWarn, 0, 600)) SaveAllSettings();
    if (ImGui::Checkbox("Flash when it reaches 00:00", &t.tmFlash)) SaveAllSettings(); if (ImGui::Checkbox("Play a short sound when it reaches 00:00", &t.tmBeep)) SaveAllSettings();
    ImGui::EndDisabled();
    Tip("The sound is the standard Windows alert sound. Default OFF.");
    ImGui::Separator(); HotkeyRow("Start / pause", 61, &t.kTm, "Unassigned by default."); HotkeyRow("Reset", 62, &t.kTmReset, "Unassigned by default.");
    OvNote("To show the timer on the game screen, tick it on the Overlays tab.");
    ImGui::Dummy(ImVec2(0, ImGui::GetTextLineHeight()));
    if (ImGui::Button("Reset this tab to defaults##tttmreset")) { const TtCfg d; t.tmMode = d.tmMode; t.tmMin = d.tmMin; t.tmSec = d.tmSec; t.tmBeep = d.tmBeep; t.tmFlash = d.tmFlash; t.tmWarn = d.tmWarn; TtTimerReset(); SaveAllSettings(); }
}
static void DrawTtToolsTab() {
    TtCfg& t = Ex.tt;
    OvNote("Coin flip and random picks. The result is shown as a pop-up and, if the winner banner is on, on the game screen for a few seconds. Names come from the Set tab.");
    if (ImGui::Button("Flip a coin")) TtCoin(); ImGui::SameLine(); HotkeyRow("Key", 64, &t.kCoin, "Unassigned by default.");
    if (ImGui::Button("Random character")) TtPickCharacter(); Tip("Picks any character from the list the moveset chapter knows (needs the moveset engine set up). Nothing is changed in the game.");
    ImGui::Separator(); ImGui::TextUnformatted("MY RANDOM LIST (stages, rules, anything)");
    { char buf[1024]; snprintf(buf, sizeof buf, "%s", t.picks.c_str()); if (ImGui::InputTextMultiline("##ttpicks", buf, sizeof buf, ImVec2(-1, ImGui::GetTextLineHeight() * 6.5f))) t.picks = buf; if (ImGui::IsItemDeactivatedAfterEdit()) SaveAllSettings(); }
    OvNote("One entry per line (or separate them with | ).");
    if (ImGui::Button("Pick from my list")) TtPickList(); ImGui::SameLine(); HotkeyRow("Key", 65, &t.kPick, "Unassigned by default.");
    ImGui::Separator(); ImGui::TextUnformatted("LAST RESULTS");
    if (ttHistory.empty()) ImGui::TextDisabled("none yet"); for (const auto& h : ttHistory) ImGui::TextUnformatted(HideName(h).c_str());
    if (ImGui::SmallButton("Clear##tthist")) ttHistory.clear();
    ImGui::Dummy(ImVec2(0, ImGui::GetTextLineHeight()));
    if (ImGui::Button("Reset this tab to defaults##tttoolsreset")) { t.picks.clear(); t.kCoin = 0; t.kPick = 0; ttHistory.clear(); SaveAllSettings(); }
    Tip("Empties the random list and unassigns the two keys.");
}
static void DrawTtNotesTab() {
    TtCfg& t = Ex.tt;
    OvNote("Rules or reminders shown in the notes banner (for example 'Winner picks the stage'). One line per row. Turn the banner on in the Overlays tab.");
    { char buf[2048]; snprintf(buf, sizeof buf, "%s", t.notes.c_str()); if (ImGui::InputTextMultiline("##ttnotes", buf, sizeof buf, ImVec2(-1, ImGui::GetTextLineHeight() * 9))) t.notes = buf; if (ImGui::IsItemDeactivatedAfterEdit()) SaveAllSettings(); }
    if (ImGui::Button("Show the NOTES banner for 10 s")) ttPvBox[2] = GetTickCount64() + 10000;
    ImGui::SameLine(); if (ImGui::Button("Clear the notes")) { t.notes.clear(); SaveAllSettings(); }
}
static TtSet ttEdit; static int ttEditIdx = -1; static bool ttOpenEditor = false; static char ttEdRound[48], ttEdP1[48], ttEdP2[48], ttEdWin[48], ttEdNote[200];
static void TtOpenEditor(int idx) {
    ttEditIdx = idx; if (idx >= 0) ttEdit = ttSets[idx]; else { ttEdit = TtSet{}; ttEdit.t = TtNow(); ttEdit.ft = Ex.tt.firstTo; ttEdit.note = "(added by hand)"; }
    snprintf(ttEdRound, sizeof ttEdRound, "%s", ttEdit.round.c_str()); snprintf(ttEdP1, sizeof ttEdP1, "%s", ttEdit.p1.c_str()); snprintf(ttEdP2, sizeof ttEdP2, "%s", ttEdit.p2.c_str()); snprintf(ttEdWin, sizeof ttEdWin, "%s", ttEdit.winner.c_str()); snprintf(ttEdNote, sizeof ttEdNote, "%s", ttEdit.note.c_str()); ttOpenEditor = true;
}
static void DrawTtSetEditor() {
    if (ttOpenEditor) { ImGui::OpenPopup("Edit set##ttedit"); ttOpenEditor = false; }
    if (!ImGui::BeginPopupModal("Edit set##ttedit", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) return;
    ImGui::TextDisabled(ttEditIdx < 0 ? "A new set, added by hand." : "Change anything about this set and press Save.");
    ImGui::SetNextItemWidth(300); ImGui::InputText("Round", ttEdRound, sizeof ttEdRound);
    ImGui::SetNextItemWidth(300); ImGui::InputText("Player 1", ttEdP1, sizeof ttEdP1); ImGui::SetNextItemWidth(300); ImGui::InputText("Player 2", ttEdP2, sizeof ttEdP2);
    ImGui::SetNextItemWidth(100); ImGui::InputInt("Score 1", &ttEdit.s1, 0, 0); ImGui::SameLine(); ImGui::SetNextItemWidth(100); ImGui::InputInt("Score 2", &ttEdit.s2, 0, 0); ImGui::SetNextItemWidth(100); ImGui::InputInt("First to", &ttEdit.ft, 0, 0);
    ImGui::SetNextItemWidth(300); ImGui::InputText("Winner", ttEdWin, sizeof ttEdWin); ImGui::SameLine(); if (ImGui::SmallButton("From score")) snprintf(ttEdWin, sizeof ttEdWin, "%s", (ttEdit.s1 == ttEdit.s2 ? "" : (ttEdit.s1 > ttEdit.s2 ? ttEdP1 : ttEdP2)));
    ImGui::TextUnformatted("Date and time"); OvDateEdit("tt", ttEdit.t);
    ImGui::SetNextItemWidth(300); ImGui::InputText("Note", ttEdNote, sizeof ttEdNote); ImGui::Checkbox("Scored from offline fights", &ttEdit.off);
    if (ImGui::Button("Save")) {
        TtEnsureSets(); ttEdit.s1 = std::clamp(ttEdit.s1, 0, 999); ttEdit.s2 = std::clamp(ttEdit.s2, 0, 999); ttEdit.ft = std::clamp(ttEdit.ft, 0, 30);
        ttEdit.round = OvClean(ttEdRound); ttEdit.p1 = OvClean(ttEdP1); ttEdit.p2 = OvClean(ttEdP2); ttEdit.winner = OvClean(ttEdWin); ttEdit.note = OvClean(ttEdNote);
        if (ttEditIdx >= 0 && ttEditIdx < static_cast<int>(ttSets.size())) ttSets[ttEditIdx] = ttEdit; else ttSets.push_back(ttEdit);
        std::stable_sort(ttSets.begin(), ttSets.end(), [](const TtSet& a, const TtSet& b) { return a.t < b.t; }); ttLastLogged = false;
        TtSaveSets(); gfx::LogLine(logTt, "set %s by hand", ttEditIdx >= 0 ? "edited" : "added"); ImGui::CloseCurrentPopup();
    }
    ImGui::SameLine(); if (ImGui::Button("Cancel")) ImGui::CloseCurrentPopup();
    ImGui::EndPopup();
}
static void TtAddSetWith(const std::string& name, int side) {   // from the PEOPLE list: opens the "add a set by hand" window on the Sets log tab with this player filled in
    TtOpenEditor(-1); snprintf(side == 0 ? ttEdP1 : ttEdP2, 48, "%s", name.c_str()); if (side == 0) ttEdit.p1 = name; else ttEdit.p2 = name; Notify("ADD A SET", "Open the Sets log tab: the window is ready.", 3);
}
static void TtSetLogSwitch() {   // the main on / off switch of the Sets log: shown on the Set tab AND on the Sets log tab (the same setting, the same key)
    TtCfg& t = Ex.tt;
    if (ImGui::Checkbox("Keep a log of my sets (Sets log tab)", &t.setLog)) SaveAllSettings();
    Tip("Default ON. The same switch as on the Sets log tab. A row is added when a set is finished, when a Series ends (you finished with an opponent) and when a set is left unfinished (for example first to 7 stopped at 4 - 2, marked with an orange !). Matches are always written to the MATCHES & HISTORY log by themselves; this log is only for sets and series.");
    HotkeyRow("Key: Sets log on / off", 77, &t.kSetLog, "Unassigned by default. Switches the Sets log on or off.");
    ImGui::BeginDisabled(!t.setLog);
    if (ImGui::Checkbox("Include Series matches (happy-go-lucky)", &t.setSeries)) SaveAllSettings();
    Tip("Default ON. When the format is 'Series', the score against each opponent is logged when you finish with them (online: back to the warm-up; offline: leaving the match). Untick to log only first-to sets.");
    ImGui::EndDisabled();
}
// The Steam IDs behind a row of the Sets log. YOU = my own ID (written into the set; older sets use the one learned from my first online match). OPPONENT = written into the set when it was logged;
// older sets are matched by name against the PEOPLE list (rebuilt at most every 3 s, only while this tab draws rows that need it), never to my own entry.
// My own Steam ID and picture: known from the game start (the Steam link the voice part binds to), so the 'You' column works for every set, also the ones logged before this was saved. Read every 2 s, never per row.
static uint64_t ttMyId = 0; static decltype(VoiceChat::localView.avatar) ttMyAv; static uint64_t ttMyAt = 0;
static void TtMyRefresh() {
    const uint64_t now = GetTickCount64(); if (now < ttMyAt) return; ttMyAt = now + 2000;
    { std::lock_guard lk(VoiceChat::presentationMutex); ttMyId = VoiceChat::localView.steamId; ttMyAv = VoiceChat::localView.avatar; }
    if (ttMyId && (ttMyId >> 32) == 0x01100001ull && ttMyId != Ex.tt.myKey) { Ex.tt.myKey = ttMyId; SaveAllSettings(); }
}
static uint64_t TtSetMeKey(const TtSet& s) { return s.me ? s.me : Ex.tt.myKey; }
static uint64_t TtSetOppKey(const TtSet& s) {
    if (s.opp) return s.opp;
    if (s.off) return 0;
    static std::map<std::string, uint64_t> byName; static uint64_t at = 0; const uint64_t now = GetTickCount64();
    if (now >= at) { at = now + 3000; byName.clear(); HistEnsureLoaded(); for (const auto& [rid, r] : histMap) { if (!r.id || r.name.empty()) continue; const std::string k = FpLower(r.name); if (!byName.count(k)) byName[k] = r.id; } }
    const uint64_t me = TtSetMeKey(s);
    for (const std::string* nm : {&s.p2, &s.p1}) { const auto it = byName.find(FpLower(*nm)); if (it != byName.end() && it->second != me) return it->second; }
    return 0;
}
// The right-click commands for ME in the Sets log (my own picture / ID): nothing here is sent to anyone.
static void TtMeMenu(uint64_t meKey, const TtSet& s) {
    const bool steam = meKey && (meKey >> 32) == 0x01100001ull;
    std::string myName = meKey ? VoiceChat::HistName(meKey) : std::string();
    if (myName.empty()) myName = s.p1;
    ImGui::TextDisabled("You: %s", HideName(myName).c_str());
    if (ImGui::MenuItem("Show only my sets (clear the search)")) { ttFindBuf[0] = 0; }
    if (ImGui::MenuItem("Use my name as player 1 in the Set tab", nullptr, false, !myName.empty())) { Ex.tt.p1 = myName.substr(0, 40); SaveAllSettings(); Notify("SET TAB", "You are player 1 now.", 2.5); }
    if (ImGui::MenuItem("Add my name to my saved players", nullptr, false, !myName.empty())) TtRosterAdd(myName);
    ImGui::Separator();
    if (ImGui::MenuItem("Copy my name", nullptr, false, !myName.empty())) ImGui::SetClipboardText(myName.c_str());
    if (ImGui::MenuItem("Copy my Steam ID", nullptr, false, steam)) ImGui::SetClipboardText(std::to_string(meKey).c_str());
    if (ImGui::MenuItem("Copy my profile link", nullptr, false, steam)) ImGui::SetClipboardText(("https://steamcommunity.com/profiles/" + std::to_string(meKey)).c_str());
    if (ImGui::MenuItem("Open my Steam profile", nullptr, false, steam)) VoiceChat::openProfileRequest = meKey;
}
static void DrawTtSetsLogTab() {
    TtCfg& t = Ex.tt; TtEnsureSets(); static bool confirm = false; char* find = ttFindBuf; TtMyRefresh();
    TtSetLogSwitch();
    ImGui::BeginDisabled(t.setNoLimit); ImGui::SetNextItemWidth(160); if (ImGui::SliderInt("Keep at most", &t.setKeep, 20, 10000)) SaveAllSettings(); if (ImGui::IsItemDeactivatedAfterEdit()) { trimAsk[2].snooze = false; TtTrimSets(); } ImGui::EndDisabled(); ImGui::SameLine(); if (ImGui::Checkbox("Unlimited##setkeep", &t.setNoLimit)) { SaveAllSettings(); trimAsk[2].snooze = false; TtTrimSets(); } Tip("Default OFF (limit 500). Never remove old sets because of their number. If you lower the limit below the number of sets you have, you are asked before anything is removed (a backup copy is saved first)."); ImGui::SameLine(); TblHCombo();
    if (ImGui::Checkbox("Also log sets scored from offline fights", &t.offSets)) SaveAllSettings();
    Tip("Default ON. Sets that got their points from offline fights (see MATCHES & HISTORY > Settings > RESULTS) are logged too and shown on the Offline tab below. Untick it to log only online sets.");
    static bool viewOff = false;
    if (ImGui::BeginTabBar("ttview")) { if (ImGui::BeginTabItem("Online sets")) { viewOff = false; ImGui::EndTabItem(); } if (ImGui::BeginTabItem("Offline sets")) { viewOff = true; ImGui::EndTabItem(); } ImGui::EndTabBar(); }
    ImGui::SetNextItemWidth(200); ImGui::InputTextWithHint("##ttsfind", "Search name or round", find, sizeof ttFindBuf);
    if (ImGui::Button("Add a set by hand...")) TtOpenEditor(-1);
    Tip("For a set that was not recorded. Opens the same window as 'Edit this set'.");
    ImGui::SameLine(); if (ImGui::Button("Rescan file")) { ttSetsLoaded = false; TtEnsureSets(); }
    ImGui::SameLine(); if (ImGui::Button("Open the folder")) OvOpenFolder(TtDir());
    ImGui::SameLine(); if (ImGui::Button("Export to a CSV file")) {
        std::string out = "date,round,player1,player2,score1,score2,first_to,winner,note\r\n"; for (const auto& s : ttSets) out += OvStamp(s.t, true) + "," + MhCsvQuote(s.round) + "," + MhCsvQuote(s.p1) + "," + MhCsvQuote(s.p2) + "," + std::to_string(s.s1) + "," + std::to_string(s.s2) + "," + std::to_string(s.ft) + "," + MhCsvQuote(s.winner) + "," + MhCsvQuote(s.note) + "\r\n";
        const std::filesystem::path p = TtDir() / ("t8_sets_export-" + OvStampNow() + ".csv"); ttStatus = OvWriteFileAtomic(p, out) ? "Exported to " + Utf8(p.wstring()) : "Could not write the export file.";
    }
    if (!ttStatus.empty()) OvNote(ttStatus.c_str());
    ImGui::TextDisabled("File: %s   (%d set(s))", Utf8(TtSetsFile().wstring()).c_str(), static_cast<int>(ttSets.size()));
    ImGui::BeginChild("ttsets", ImVec2(0, TblHpx(ImGui::GetTextLineHeightWithSpacing() * 12)), true);
    if (ImGui::BeginTable("ttstbl", 8, ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable | ImGuiTableFlags_ScrollX | ImGuiTableFlags_ScrollY | ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_BordersInnerV)) {
        const float f = ImGui::GetFontSize() / 16.0f; ImGui::TableSetupScrollFreeze(1, 1);   // the players stay put while the rest scrolls sideways
        ImGui::TableSetupColumn("Players", ImGuiTableColumnFlags_WidthFixed, 230 * f); ImGui::TableSetupColumn("You", ImGuiTableColumnFlags_WidthFixed, 56 * f); ImGui::TableSetupColumn("Opponent", ImGuiTableColumnFlags_WidthFixed, 72 * f); ImGui::TableSetupColumn("When", ImGuiTableColumnFlags_WidthFixed, 130 * f); ImGui::TableSetupColumn("Round", ImGuiTableColumnFlags_WidthFixed, 150 * f); ImGui::TableSetupColumn("Format", ImGuiTableColumnFlags_WidthFixed, 110 * f); ImGui::TableSetupColumn("Score", ImGuiTableColumnFlags_WidthFixed, 60 * f); ImGui::TableSetupColumn("Winner", ImGuiTableColumnFlags_WidthFixed, 220 * f);
        ImGui::TableHeadersRow(); std::string needle = find; for (char& c : needle) c = static_cast<char>(tolower(static_cast<unsigned char>(c))); int del = -1; const int n = static_cast<int>(ttSets.size());
        for (int k = n - 1; k >= 0; --k) {
            const TtSet& s = ttSets[k]; if (s.off != viewOff) continue; if (!needle.empty()) { std::string hay = s.round + " " + s.p1 + " " + s.p2 + " " + s.winner; for (char& c : hay) c = static_cast<char>(tolower(static_cast<unsigned char>(c))); if (hay.find(needle) == std::string::npos) continue; }
            const uint64_t meKey = TtSetMeKey(s); uint64_t oppKey = s.opp;   // the two picture columns (You, Opponent): older sets are matched by name only for rows that are on screen (or when the menu opens), so a long log costs nothing for the rows you cannot see (the same picture as in the Match log and the PEOPLE list; hidden in streamer mode)
            ImGui::TableNextRow(); ImGui::PushID(k); ImGui::TableSetColumnIndex(0); ImGui::Selectable((HideName(OvFold(s.p1) + "  vs  " + OvFold(s.p2)) + "##ttrow").c_str(), false, ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowOverlap);
            if (ImGui::BeginPopupContextItem("##ttsctx")) { if (ImGui::MenuItem("Edit this set...")) TtOpenEditor(k); if (ImGui::MenuItem(s.off ? "Move to the Online list" : "Move to the Offline list")) { ttSets[k].off = !ttSets[k].off; TtSaveSets(); } ImGui::Separator();
                if (!oppKey) oppKey = TtSetOppKey(s);
                if (meKey && ImGui::BeginMenu("Me (the left picture)")) { TtMeMenu(meKey, s); ImGui::EndMenu(); }
                if (oppKey) {   // the opponent of this set: the same commands as the PEOPLE list, plus the ones for this chapter
                    HistRow orow; const bool known = HistRead(oppKey, orow); const std::string oname = known ? PeopleShown(orow) : (s.p2.empty() ? s.p1 : s.p2);
                    int n = 0; for (const auto& q : ttSets) if (TtSetOppKey(q) == oppKey) ++n;
                    ImGui::TextDisabled("%d set(s) in the log with %s", n, HideName(oname).c_str());
                    if (ImGui::MenuItem("Show only this opponent's sets")) { snprintf(ttFindBuf, sizeof ttFindBuf, "%s", oname.c_str()); }
                    if (ImGui::MenuItem("Use them as player 2 in the Set tab")) { Ex.tt.p2 = oname.substr(0, 40); SaveAllSettings(); Notify("SET TAB", "They are player 2 now.", 2.5); }
                    if (known && ImGui::BeginMenu("Opponent: all PEOPLE list commands")) { PeopleExtraMenu(orow); ImGui::EndMenu(); }
                    else if (!known) { ImGui::TextDisabled("Not in the PEOPLE list yet."); if (ImGui::MenuItem("Open the Steam profile", nullptr, false, (oppKey >> 32) == 0x01100001ull)) VoiceChat::openProfileRequest = oppKey; }
                    ImGui::Separator();
                }
                if (ImGui::MenuItem("Save player 1 to my saved players")) TtRosterAdd(s.p1); if (ImGui::MenuItem("Save player 2 to my saved players")) TtRosterAdd(s.p2); ImGui::Separator(); if (ImGui::MenuItem("Copy as text")) ImGui::SetClipboardText((s.round + ": " + s.p1 + " " + std::to_string(s.s1) + " - " + std::to_string(s.s2) + " " + s.p2).c_str()); if (ImGui::MenuItem("Delete this set")) del = k; ImGui::EndPopup(); }
            ImGui::TableSetColumnIndex(1); { const float sz = ImGui::GetTextLineHeight(); const ImVec2 at = ImGui::GetCursorScreenPos(); if (meKey && ImGui::IsRectVisible(at, ImVec2(at.x + sz, at.y + sz))) { if (meKey == ttMyId && ttMyAv && !Ex.streamer) { DrawAvatar(ImGui::GetWindowDrawList(), at, sz, ttMyAv); ImGui::Dummy(ImVec2(sz, sz)); } else OppIcon(meKey); } }   // YOU: my own picture (the one the game has loaded, else the PEOPLE list's)
            ImGui::TableSetColumnIndex(2); { const float sz = ImGui::GetTextLineHeight(); const ImVec2 at = ImGui::GetCursorScreenPos(); if (ImGui::IsRectVisible(at, ImVec2(at.x + sz, at.y + sz))) { if (!oppKey) oppKey = TtSetOppKey(s); if (oppKey) OppIcon(oppKey); } }   // OPPONENT: their picture
            ImGui::TableSetColumnIndex(3); ImGui::TextUnformatted(OvStamp(s.t, true).c_str()); ImGui::TableSetColumnIndex(4); ImGui::TextUnformatted(s.round.c_str());
            ImGui::TableSetColumnIndex(5); ImGui::TextUnformatted(TtFormatOf(s.ft).c_str());
            if (s.ft > 0 && (std::max)(s.s1, s.s2) < s.ft) { ImGui::SameLine(0, 4); ImGui::TextColored(ImVec4(1.0f, 0.65f, 0.15f, 1), "!"); if (ImGui::IsItemHovered()) { ImGui::BeginTooltip(); ImGui::Text("Cut short: nobody reached %d wins (stopped at %d - %d).", s.ft, s.s1, s.s2); ImGui::EndTooltip(); } }
            else if (s.ft == -1) { if (ImGui::IsItemHovered()) { ImGui::BeginTooltip(); ImGui::TextUnformatted("Series: no first-to number, the score against one opponent."); ImGui::EndTooltip(); } }
            ImGui::TableSetColumnIndex(6); ImGui::Text("%d - %d", s.s1, s.s2); ImGui::TableSetColumnIndex(7); ImGui::TextUnformatted(HideName(s.winner).c_str()); if (!s.note.empty()) { ImGui::SameLine(); ImGui::TextDisabled("(note)"); Tip(s.note.c_str()); } ImGui::PopID();
        }
        if (del >= 0 && del < static_cast<int>(ttSets.size())) { ttSets.erase(ttSets.begin() + del); ttLastLogged = false; TtSaveSets(); }
        ImGui::EndTable();
    }
    ImGui::EndChild();
    ImGui::Checkbox("I am sure##ttsure", &confirm); ImGui::SameLine(); ImGui::BeginDisabled(!confirm || ttSets.empty());
    if (ImGui::Button("Delete ALL sets")) { ttSets.clear(); TtSaveSets(); confirm = false; gfx::LogLine(logTt, "all sets deleted by the user"); } ImGui::EndDisabled();
    DrawTtSetEditor();
    ImGui::TextDisabled("Right-click a set to edit it. Everything here can be changed later.");
    ImGui::Spacing(); DrawPeopleSections("ttsets");
}
static void DrawTtStreamTab() {
    TtCfg& t = Ex.tt;
    OvNote("For streaming programs (OBS and similar): the mod writes small text files that a 'Text (read from file)' source can show. They update by themselves while you change scores, names or the timer. Default OFF.");
    if (ImGui::Checkbox("Write text files for streaming programs", &t.obs)) SaveAllSettings();
    Tip("Writes p1_name.txt, p2_name.txt, p1_score.txt, p2_score.txt, round.txt, format.txt, scoreboard.txt, timer.txt, winner.txt and the pictures p1_avatar.png / p2_avatar.png (128 x 128, updated only when a picture changes) into the 'obs' folder below. Nothing is sent anywhere.");
    ImGui::TextDisabled("Files go to: %s", Utf8(TtObsDir().wstring()).c_str());
    const bool picking = pickState.load() == 1; ImGui::BeginDisabled(picking); if (ImGui::Button("Choose folder...##ttdir")) PickAsync(26, TtDir().wstring()); ImGui::EndDisabled();
    Tip("The folder holds the sets file (t8_sets.tsv) and a sub-folder called 'obs' with the text files.");
    ImGui::SameLine(); ImGui::BeginDisabled(t.dir.empty()); if (ImGui::Button("Use default folder##ttdir")) { t.dir.clear(); ttSetsLoaded = false; SaveAllSettings(); } ImGui::EndDisabled();
    ImGui::SameLine(); if (ImGui::Button("Open folder##ttdir")) OvOpenFolder(TtObsDir());
    DrawTtStreamerSwitch("ttobs");
    OvNote("Streamer mode hides the OTHER player's name and picture in these files too (they show 'Player' and the ? picture), so nothing private reaches your stream by accident. Your own name and picture are written as they are.");
    ImGui::Dummy(ImVec2(0, ImGui::GetTextLineHeight()));
    if (ImGui::Button("Reset this tab to defaults##ttobsreset")) { t.obs = false; t.dir.clear(); ttSetsLoaded = false; SaveAllSettings(); }
}
static void DrawTtLogFileTab() {
    TtCfg& t = Ex.tt;
    if (ImGui::Checkbox("Save a log file for troubleshooting (tournament)", &t.log)) SaveAllSettings(); LwHere(2, t.log);
    Tip("Default OFF. Writes t8tournament.log: score changes, finished sets, timer events, coin flips and picks, and any file problem. It also goes into the zip made on UPDATES & DIAGNOSTICS.");
    const std::filesystem::path file = std::filesystem::path(TtLogDir()) / logTt.name; ImGui::TextDisabled("Log file: %s", Utf8(file.wstring()).c_str());
    if (t.log && !logTt.on.load()) ImGui::TextColored(ImVec4(1, 0.6f, 0.3f, 1), "The log file could not be created in this folder. Choose another folder.");
    const bool picking = pickState.load() == 1; ImGui::BeginDisabled(picking); if (ImGui::Button("Choose folder...##ttlog")) PickAsync(27, TtLogDir()); ImGui::EndDisabled();
    ImGui::SameLine(); ImGui::BeginDisabled(t.logDir.empty()); if (ImGui::Button("Use default folder##ttlog")) { t.logDir.clear(); SaveAllSettings(); } ImGui::EndDisabled();
    ImGui::SameLine(); if (ImGui::Button("Open folder##ttlog")) OvOpenFolder(TtLogDir()); ImGui::SameLine(); if (ImGui::Button("Delete the log##ttlog")) { std::error_code ec; std::filesystem::remove(file, ec); }
    ImGui::Dummy(ImVec2(0, ImGui::GetTextLineHeight()));
    if (ImGui::Button("Reset this tab to defaults##ttlogreset")) { t.log = false; t.logDir.clear(); SaveAllSettings(); }
}
static void DrawTtHelpTab() {
    OvNote("WHAT THIS CHAPTER DOES");
    OvBullet("Set: names, round, format (best of N) and the score, with +1 / -1 buttons and optional keys. A set ends when a player reaches the target.");
    OvBullet("Overlays: scoreboard, timer, notes banner and winner banner drawn on the game, each with position, size, colours, border, opacity and mouse dragging. All OFF by default.");
    OvBullet("Timer: countdown (breaks, time limits) or stopwatch, with a red warning, flash and an optional sound.");
    OvBullet("Tools: coin flip, random character, and your own random list (stages, rules).");
    OvBullet("Sets log: every finished set with date, round, names and score (optional). Stream: text files for OBS.");
    ImGui::Spacing(); OvNote("TO PLACE THE BOXES");
    OvBullet("Overlays tab > Preview, then drag with the left mouse button (menu open, mouse over the box). Or tick 'I can drag it with the mouse in the game' for a box that is already showing.");
    ImGui::Spacing(); OvNote("PRESETS, MASTER SAVE AND DIAGNOSTICS");
    OvBullet("'Presets for Tournament & Tools page' saves the options (not the names or scores). MASTER SAVE > SAVE EVERYTHING keeps everything.");
    OvBullet("t8tournament.log (if ticked) and t8_sets.tsv can be ticked into the zip on UPDATES & DIAGNOSTICS.");
}
static void DrawTournamentPage() {
    TtFolderPicked();
    DrawTabPresets(10);
    if (ImGui::BeginTabBar("TtTabs")) {
        if (ImGui::BeginTabItem("Set", nullptr, LwTabFlag("Set"))) { DrawTtSetTab(); ImGui::EndTabItem(); }
        if (ImGui::BeginTabItem("Overlays")) { DrawTtOverlaysTab(); ImGui::EndTabItem(); }
        if (ImGui::BeginTabItem("Timer")) { DrawTtTimerTab(); ImGui::EndTabItem(); }
        if (ImGui::BeginTabItem("Tools")) { DrawTtToolsTab(); ImGui::EndTabItem(); }
        if (ImGui::BeginTabItem("Notes & rules")) { DrawTtNotesTab(); ImGui::EndTabItem(); }
        if (ImGui::BeginTabItem("Sets log")) { DrawTtSetsLogTab(); ImGui::EndTabItem(); }
        if (ImGui::BeginTabItem("Stream (OBS)")) { DrawTtStreamTab(); ImGui::EndTabItem(); }
        if (LwTabItem("Log file")) { DrawTtLogFileTab(); ImGui::EndTabItem(); }
        if (ImGui::BeginTabItem("Setup & help")) { DrawTtHelpTab(); ImGui::EndTabItem(); }
        ImGui::EndTabBar();
    }
}
