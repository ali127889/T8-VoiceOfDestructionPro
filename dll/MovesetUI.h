#pragma once
#include <cstdarg>
// MOVESET SELECTOR page (left menu, after GRAPHICS). Included INSIDE namespace menu, after ExtrasUI.h and GfxUI.h.
// A friendly front-end for the player's own MovesetEngine.exe (see MovesetCore.h): pick a moveset file, press a button, and the engine puts that moveset on Player 1 / Player 2.
// Nothing happens until a button is pressed. The swap buttons stay locked until the practice-only box is ticked. A swap is refused while an online match is running.
// (MovesetCore.h is included in menu.cpp OUTSIDE namespace menu, next to GfxCore.h)

static std::string mvsLogStatus;
static std::wstring MvsLibDir() { return Ex.mvs.lib.empty() ? (SettingsDir() / "movesets").wstring() : WidenUtf8(Ex.mvs.lib); }
static std::wstring MvsLogDir() { return Ex.mvs.logDir.empty() ? SettingsDir().wstring() : WidenUtf8(Ex.mvs.logDir); }
// The the engine copy that ships inside the mod package is found automatically. A path chosen by hand (Setup & help, advanced) wins when it exists.
static std::filesystem::path MvsModuleDir() {
    HMODULE me = nullptr; wchar_t b[2 * MAX_PATH] = {};
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(&MvsModuleDir), &me) || !me) return {};
    if (!GetModuleFileNameW(me, b, 2 * MAX_PATH)) return {};
    return std::filesystem::path(b).parent_path();
}
static std::wstring MvsBundledExe() {
    std::vector<std::filesystem::path> dirs; std::error_code ec;
    const std::filesystem::path dll = MvsModuleDir(), set = SettingsDir();
    for (const wchar_t* nm : {L"MovesetEngine", L"the engine"}) {
        if (!dll.empty()) { dirs.push_back(dll / L"T8FrameOfDestruction" / nm); dirs.push_back(dll / nm); }
        if (!set.empty()) { dirs.push_back(set / nm); dirs.push_back(set.parent_path() / nm); }
    }
    for (const auto& d : dirs) for (const wchar_t* ex : {L"MovesetEngine.exe", L"MovesetEngine.exe"}) if (std::filesystem::is_regular_file(d / ex, ec)) return (d / ex).wstring();
    return {};
}
static bool mvsUsingBundled = false;
static std::string mvsEffExe;   // what is really used (UTF-8), refreshed by MvsExeOk
static bool MvsExeOk();
static std::wstring MvsExe() { MvsExeOk(); return WidenUtf8(mvsEffExe); }
static std::wstring MvsExeDir() { MvsExeOk(); return std::filesystem::path(WidenUtf8(mvsEffExe)).parent_path().wstring(); }
static bool MvsExeOk() {   // checked now and then, not every frame
    static uint64_t at = 0; static bool ok = false; static std::string last; static bool first = true;
    const uint64_t now = GetTickCount64();
    if (first || last != Ex.mvs.exe || now - at > 1500) {
        first = false; last = Ex.mvs.exe; at = now; std::error_code ec; ok = false; mvsUsingBundled = false; mvsEffExe.clear();
        if (!Ex.mvs.exe.empty() && std::filesystem::is_regular_file(std::filesystem::path(WidenUtf8(Ex.mvs.exe)), ec)) { ok = true; mvsEffExe = Ex.mvs.exe; }
        else { const std::wstring b = MvsBundledExe(); if (!b.empty()) { ok = true; mvsUsingBundled = true; mvsEffExe = Utf8(b); } }
    }
    return ok;
}
static bool MvsBusy() { return mvs::sh.busy.load(); }
static bool MvsOnlineNow() {   // a real opponent is paired with this game right now (voice pair), so a swap would desync the match
    std::lock_guard lock(VoiceChat::presentationMutex);
    const auto& pair = VoiceChat::matchVoicePair;
    return VoiceChat::FreshMatchVoicePair(pair, GetTickCount64()) || (pair.present && GetTickCount64() >= pair.presentAt && GetTickCount64() - pair.presentAt < 500);
}
static bool MvsInLoungeNow() { std::lock_guard lock(VoiceChat::presentationMutex); return VoiceChat::FreshLounge(VoiceChat::loungeView, GetTickCount64()); }
// "Write" (research): may a value be written into the game right now? One choice, shared by the Research Lab list and the Movesets > Research tab.
static bool WriteAllowedNow(std::string* why = nullptr) {
    const bool match = MvsOnlineNow(); const int mode = globals::LabLockedOnline() ? std::min(std::clamp(Ex.labWriteMode, 0, 2), 1) : std::clamp(Ex.labWriteMode, 0, 2);   // the offline-only packages never write during a match, whatever the choice
    if (mode == 2) return true;
    if (match) { if (why) *why = "An online match is running and 'Write in online sessions' is set to block it."; return false; }
    if (mode == 0 && MvsInLoungeNow()) { if (why) *why = "You are in an online session and 'Write in online sessions' is set to 'Off in all online modes'."; return false; }
    return true;
}
static void DrawWriteModeCombo(const char* id) {
    static const char* const items[] = {"Off in all online modes", "Off when an online match starts, on in other online sessions (default)", "On in all online modes, matches too"};
    ImGui::SetNextItemWidth((std::min)(ImGui::GetContentRegionAvail().x, 470.0f));
    if (ImGui::Combo((std::string("Write in online sessions##") + id).c_str(), &Ex.labWriteMode, items, 3)) { Ex.labWriteMode = std::clamp(Ex.labWriteMode, 0, 2); SaveAllSettings(); }
    Tip("When the Write buttons (Research Lab list and Movesets > Research) may change the game while you are online.\n'Off in all online modes': never, as soon as you are in a lounge, room or match.\n'Off when an online match starts' (default): works in warm-up, lounges and rooms, switches itself off while a match with an opponent is running.\n'On in all online modes': also in matches. A Write changes only YOUR game, so in a match the two games can desync or disconnect, and it can look like cheating. Use it only to test with a player you know who agrees.\nOffline and in practice it always works.");
}
static const char* const kMvsCodecArg[] = {"compact-zstd", "lz4", "lzma", "none"};
static const char* const kMvsCodecName[] = {"Small files (compact-zstd) - recommended", "Fast to write (lz4)", "Smallest, slow (lzma)", "No compression (big files)"};
static const char* const kMvsCatsArg[] = {"default", "all", "none"};
static const char* const kMvsCatsName[] = {"Body, hands and camera (smaller files)", "Everything: body, hands, face, swing, camera, extra (default)", "Moves only, no animations (tiny, may look wrong)"};
static bool mvsGoSetup = false, mvsLibForce = true;
static std::vector<mvs::Entry> mvsLib; static std::wstring mvsLibDirCached, mvsSel; static uint64_t mvsLibAt = 0; static unsigned mvsLibSerial = ~0u;

// ---------------------------------------------------------------- every frame (also while the page is closed): file choosers, log file, pop-up when a job ends
// ---- the game's data file (tkdata.bin) and the state of the built movesets
struct MvsTkInfo { std::wstring path; bool ok = false; };
static MvsTkInfo MvsTk() {   // cached: the page asks every frame
    static MvsTkInfo c; static uint64_t at = 0; static std::wstring ov = L"?"; const uint64_t now = GetTickCount64();
    if (ov != mvs::tkdataOverride || now - at > 1500) { ov = mvs::tkdataOverride; at = now; c.path = mvs::TkdataPath(); std::error_code ec; c.ok = !c.path.empty() && std::filesystem::is_regular_file(std::filesystem::path(c.path), ec); }
    return c;
}
static std::string mvsGameMsg;
static int mvsMadeState = 0; static std::string mvsMadeDate; static int mvsMadeCount = 0;   // 0 not checked, 1 not built (or not complete), 2 up to date, 3 game changed since, 4 game data file not found
static void MvsScanBuilds() {   // cheap: a look at two small files, no engine needed
    const MvsTkInfo tk = MvsTk(); if (!tk.ok) { mvsMadeState = 4; return; }
    const mvs::Manifest m = mvs::ReadManifest(MvsLibDir()); mvsMadeDate = m.date; mvsMadeCount = static_cast<int>(m.files.size());
    if (!m.ok || !m.complete) mvsMadeState = 1; else mvsMadeState = (m.stamp == mvs::TkdataStamp(tk.path)) ? 2 : 3;
}
static void MvsBuildJob(const std::vector<std::string>& codes, const std::vector<std::string>& names, int catsIdx, int codecIdx, bool replaceOld);
static void MvsBuildAll(bool replaceOld, bool automatic) {
    std::vector<std::string> codes, names; for (const auto& f : mvs::roster) { codes.push_back(f.code); names.push_back(f.name); }
    const int cats = automatic ? Ex.mvs.autoCats : Ex.mvs.cats, codec = automatic ? Ex.mvs.autoCodec : Ex.mvs.codec;
    MvsBuildJob(codes, names, cats, codec, replaceOld);
}
static void MvsAddFile(const std::wstring& src) {
    const std::wstring lib = MvsLibDir();
    if (!mvs::Start("Add a file to the library", MvsExe(), [=](mvs::Ctx& c) {
            std::error_code ec; std::filesystem::create_directories(lib, ec);
            const std::filesystem::path s(src); const auto dst = mvs::UniquePath(lib, s.stem().wstring(), L".tkmvst");
            std::filesystem::copy_file(s, dst, ec);
            if (ec) c.Fail("The file could not be copied into the library: " + ec.message()); else c.Say("Added to the library: " + mvs::U8(dst.filename().wstring()));
        })) Notify("MOVESETS", "Another job is still running. Try again when it is finished.", 4.0);
}
static void MvsPickDone() {
    const int st = pickState.load(); if ((st != 2 && st != 3) || pickKind < 19 || pickKind > 23) return;
    std::wstring chosen; { std::lock_guard lock(pickMutex); chosen = pickResult; }
    const int kind = pickKind; pickState = 0;
    if (st != 2 || chosen.empty()) return;
    if (kind == 19) MvsAddFile(chosen);
    else if (kind == 20) { Ex.mvs.exe = Utf8(chosen); SaveAllSettings(); mvsLibForce = true; }
    else if (kind == 21) { Ex.mvs.lib = Utf8(chosen); SaveAllSettings(); mvsLibForce = true; }
    else if (kind == 23) { Ex.mvs.gameDir = Utf8(chosen); mvs::tkdataOverride = chosen; SaveAllSettings(); const MvsTkInfo t = MvsTk(); mvsGameMsg = t.ok ? "Using the game data file in the folder you chose." : "tkdata.bin is not in that folder. Choose the 'pak' folder inside TEKKEN 8\\Polaris\\Content\\Binary."; MvsScanBuilds(); }
    else { Ex.mvs.logDir = Utf8(chosen); SaveAllSettings(); mvsLogStatus = "The log file will now be written in: " + Utf8(chosen); }
}
struct MvsDupItem { std::wstring path; std::string label; long long size = 0; bool del = false; };
struct MvsDupGroup { std::vector<MvsDupItem> items; };
static std::vector<MvsDupGroup> mvsDupGroups; static std::mutex mvsDupMutex; static std::atomic<bool> mvsDupReady{false};
static bool mvsDupOpen = false, mvsDupSeen = false; static int mvsDupLastFrame = 0;
static bool contOpen = false, contSeen = false; static int contLast = 0, contKind = 0;   // contKind 1 motbin folder, 2 .tkmvst file
static void ContOpenFileWindow(const mvs::Entry& e);   // the "What's inside" window, defined further down
static void ConvTkToMot(const mvs::Entry& e, int slot);   // converter, defined with the Other formats tab
// ---------------------------------------------------------------- remembering what was put on each player / character
struct MvsMem { std::wstring file; std::string label; };
struct MvsAutoSlot { bool ok = false; long long chara = -1, moves = 0; bool sawBad = true; uint64_t at = 0; };   // what the checker last saw of a fighter, and what it was right after our swap
static std::mutex mvsMemMutex; static MvsMem mvsMemSlot[2]; static std::map<long long, MvsMem> mvsMemChar; static bool mvsMemLoaded = false; static int mvsMemKeepWas = -1;
static MvsAutoSlot mvsAuto[2]; static std::atomic<bool> mvsPollBusy{false}, mvsPollReady{false}; static struct { bool ok = false; long long chara = -1, moves = 0; } mvsPollRes[2];
static std::filesystem::path MvsMemPath() { return SettingsDir() / "voice_moveset_memory.txt"; }
static void MvsMemSave() {   // only when 'also after the game restarts' is chosen
    if (Ex.mvs.remKeep != 1) return;
    std::string t; { std::lock_guard lock(mvsMemMutex);
        for (int s = 0; s < 2; ++s) if (!mvsMemSlot[s].file.empty()) t += "P" + std::to_string(s) + "\t" + Utf8(mvsMemSlot[s].file) + "\t" + mvsMemSlot[s].label + "\n";
        for (const auto& kv : mvsMemChar) t += "C" + std::to_string(kv.first) + "\t" + Utf8(kv.second.file) + "\t" + kv.second.label + "\n"; }
    std::error_code ec; std::filesystem::create_directories(SettingsDir(), ec); std::ofstream f(MvsMemPath(), std::ios::binary | std::ios::trunc); f << t;
}
static void MvsMemLoad() {
    std::ifstream f(MvsMemPath(), std::ios::binary); if (!f) return; std::string line; std::lock_guard lock(mvsMemMutex);
    while (std::getline(f, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        const size_t a = line.find('\t'), b = a == std::string::npos ? a : line.find('\t', a + 1); if (b == std::string::npos || line.size() < 2) continue;
        MvsMem m; m.file = WidenUtf8(line.substr(a + 1, b - a - 1)); m.label = line.substr(b + 1);
        if (line[0] == 'P' && (line[1] == '0' || line[1] == '1')) mvsMemSlot[line[1] - '0'] = m;
        else if (line[0] == 'C') mvsMemChar[atoll(line.substr(1, a - 1).c_str())] = m;
    }
}
static void MvsMemForgetAll() { { std::lock_guard lock(mvsMemMutex); mvsMemSlot[0] = {}; mvsMemSlot[1] = {}; mvsMemChar.clear(); } std::error_code ec; std::filesystem::remove(MvsMemPath(), ec); }
static bool MvsSlotRemembered(int s) { return Ex.mvs.remWhich == 0 || Ex.mvs.remWhich == s + 1; }
static uint64_t mvsNextPoll = 0, mvsApplyT0 = 0;   // when to look at the fighters next; when the changer started its last apply
static void MvsAfterApply(int s, const std::wstring& file, const std::string& label, bool user, bool own) {   // called by the apply job once the player was read again
    mvs::PlayerInfo p; { std::lock_guard lock(mvs::playersMutex); p = mvs::players[s]; }
    { std::lock_guard lock(mvsMemMutex);
        mvsAuto[s].ok = p.ok; mvsAuto[s].chara = p.chara; mvsAuto[s].moves = p.moves; mvsAuto[s].sawBad = false; mvsAuto[s].at = GetTickCount64();
        if (user) {
            if (own) { mvsMemSlot[s] = {}; if (p.ok) mvsMemChar.erase(p.chara); }   // putting the character's own moveset back clears what was remembered
            else { if (Ex.mvs.remPlayers && MvsSlotRemembered(s)) mvsMemSlot[s] = {file, label}; if (Ex.mvs.remChars && p.ok && p.chara >= 0) mvsMemChar[p.chara] = {file, label}; }
        } }
    if (user) MvsMemSave();
    if (mvsApplyT0) { gfx::LogLine(mvs::logMvs, "changer: the apply for player %d took %.1f s", s + 1, (GetTickCount64() - mvsApplyT0) / 1000.0); mvsApplyT0 = 0; }
    mvsNextPoll = 0;   // look again right away: the other player may be waiting
}
static const MvsMem* MvsWanted(int s, long long chara, MvsMem& out) {   // the player's own choice wins, then the character's
    std::lock_guard lock(mvsMemMutex);
    if (Ex.mvs.remPlayers && MvsSlotRemembered(s) && !mvsMemSlot[s].file.empty()) { out = mvsMemSlot[s]; return &out; }
    if (Ex.mvs.remChars) { auto it = mvsMemChar.find(chara); if (it != mvsMemChar.end()) { out = it->second; return &out; } }
    return nullptr;
}
static void MvsApplyJob(const std::wstring& file, const std::string& label, int slotMode, bool user = true, bool own = false);
static bool MvsMotOnBusy(); static int MvsMotOnTake(int s); static std::string MvsMotOnMsg(int s); static void MvsMotOnlineStart(int s, const std::wstring& folder, const std::string& code, bool restore);
// ---------------------------------------------------------------- moveset changer (Mokujin / chosen moveset per player) and the online agreement (see the "Online practice" tab)
static std::mutex mvsNowMx; static long long mvsNowManualId[2] = {-2, -2}; static std::string mvsNowManualText[2];   // what a Library "apply" last put on each fighter (id -2: nothing noted; -1: only a text); the players list shows it, cleared when the changer takes over or a new level loads
static void MvsNowClear(int s) { std::lock_guard<std::mutex> lk(mvsNowMx); mvsNowManualId[s] = -2; mvsNowManualText[s].clear(); }
static void MvsNowSet(int s, long long id, const std::string& text) { std::lock_guard<std::mutex> lk(mvsNowMx); mvsNowManualId[s] = id; mvsNowManualText[s] = text; }
static std::string mvsMokuCur[2], mvsMokuOnl[2]; static bool mvsRestoreMine[2] = {false, false}; /* "put my normal moveset back" is waiting / held for this player until it loads again */ static std::string mvsOnApplied[2]; static uint64_t mvsOnRetryAt[2] = {0, 0}; static uint64_t mvsOnReloadAt[2] = {0, 0}; static uint64_t mvsOnlineLastTrue = 0; static bool mvsOnlineEver = false;
static const char* MvsSourceOf(const mvs::Entry& e);
static void MvsLibRefresh();
static std::wstring MvsFindOwn(const std::string& name);
static void MvsRestoreClear() { mvsRestoreMine[0] = mvsRestoreMine[1] = false; }   // a changed choice ends a held "normal moveset"
static void MvsDim(const char* fmt, ...) { char buf[1500]; va_list a; va_start(a, fmt); vsnprintf(buf, sizeof buf, fmt, a); va_end(a); ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled)); ImGui::TextWrapped("%s", buf); ImGui::PopStyleColor(); }   // grey text that wraps instead of running off the page
static std::string MvsAscii(const std::string& s) { std::string r; for (char c : s) if (static_cast<uint8_t>(c) >= 0x20 && static_cast<uint8_t>(c) < 0x7F) r.push_back(c); if (r.size() > 64) r.resize(64); return r; }
static uint64_t MvsGameStamp() { static uint64_t h = 0, at = 0; const uint64_t now = GetTickCount64(); if (at && now - at < 3000) return h; at = now; const std::string t = mvs::TkdataStamp(MvsTk().path); h = 1469598103934665603ULL; for (char c : t) { h ^= static_cast<uint8_t>(c); h *= 1099511628211ULL; } return h; }
static const mvs::Entry* MvsOnFind(const std::string& ascii) { if (ascii.empty()) return nullptr; for (const auto& e : mvsLib) if (MvsAscii(e.file) == ascii) return &e; return nullptr; }
static VoiceChat::MvsNetPeer MvsPeerNow() { std::lock_guard lock(VoiceChat::mvsNetMutex); return VoiceChat::mvsNetPeer; }
// flags sent to the opponent: bit0 I allow it, bit1 my chosen moveset may change at any time, bit2 I accept their on-the-fly changes, bit3 I have the file they picked, bit4 my pick is Mokujin, bit5 I accept their Mokujin
static constexpr uint8_t kNetAllow = 1, kNetAny = 2, kNetAcceptAny = 4, kNetHaveFile = 8, kNetIsMoku = 16, kNetAcceptMoku = 32;   // bits 6-7: the games I allow (0 Tekken 8, 1 + Tekken 7, 2 any)
struct MvsMotPick { std::string label, code; std::wstring path; };   // a motbin folder that can be picked online: label "motbin:FOLDER#size" (both players need the same folder name and the same moves-file size)
static bool MvsIsMot(const std::string& n) { return n.rfind("motbin:", 0) == 0; }
static bool MvsMotFind(const std::string& label, MvsMotPick* out = nullptr);   // defined after the folder list
static std::vector<MvsMotPick> MvsMotList();
static int MvsFmtOf(const std::string& n) { return MvsIsMot(n) ? 2 : 1; }   // bit0 .tkmvst, bit1 motbin folder
static int MvsGameRank(const std::string& fileName) { if (MvsIsMot(fileName)) return 0; const std::string k = mvs::GameKeyOfFile(fileName); return k == "T8" ? 0 : k == "T7" ? 1 : 2; }
static int MvsGamesNow() {   // the games both of us allow: the narrower of the two settings
    const auto p = MvsPeerNow(); const int mine = std::clamp(Ex.mvs.oppGames, 0, 2);
    return (p.have && GetTickCount64() - p.at < 4000) ? (std::min)(mine, static_cast<int>((p.flags >> 6) & 3)) : mine;
}
static int MvsFmtMine() { return std::clamp(Ex.mvs.oppFmt, 1, 3); }
static int MvsFmtPeer(bool* known = nullptr) { const auto p = MvsPeerNow(); const bool k = p.have && GetTickCount64() - p.at < 4000; if (known) *known = k; if (!k) return 3; const int f = (p.cats >> 2) & 3; return f ? f : 1; }   // an older mod sends nothing here: it only knows .tkmvst
static int MvsFmtNow() { bool k = false; const int pe = MvsFmtPeer(&k), mine = MvsFmtMine(); if (!k) return mine; const int e = mine & pe; return e ? e : 1; }   // what both allow; if nothing is shared, both fall back to .tkmvst
static bool MvsFmtFallback() { bool k = false; const int pe = MvsFmtPeer(&k); return k && !(MvsFmtMine() & pe); }
static const char* MvsFmtWords(int f) { return f == 1 ? ".tkmvst files only" : f == 2 ? "motbin folders only" : ".tkmvst files and motbin folders"; }
static std::string MvsCharText(long long id) {   // "Jin (17)": the name and the number the game uses; number only if ticked
    if (id < 0) return "?"; const std::string n = mvs::NameOfPlayerId(id), num = std::to_string(id);
    return Ex.mvs.charNumOnly ? num : n.empty() ? "character " + num : n + " (" + num + ")";
}
static const char* MvsGameWord(int rank) { return rank == 0 ? "Tekken 8" : rank == 1 ? "Tekken 7" : "another game's"; }
static bool MvsPresetResolve(bool online, int& mode, std::string& file) {   // an active preset that applies here; the offline section is looked at first, so it wins when both apply
    for (int sc = 0; sc < 2; ++sc) {
        const int idx = Ex.mvs.preAct[sc]; if (idx < 0 || idx >= Ex.mvs.preN[sc]) continue;
        const int w = Ex.mvs.preWhere[sc]; if (w != 2 && w != (online ? 1 : 0)) continue;
        mode = Ex.mvs.pre[sc][idx].mode; file = Ex.mvs.pre[sc][idx].file; return true;
    }
    return false;
}
static int MvsOffMode(int s) { int m; std::string f; if (MvsPresetResolve(false, m, f)) return m; return Ex.mvs.chgMode[s]; }
static std::string MvsOffPick(int s) { int m; std::string f; if (MvsPresetResolve(false, m, f)) return f; return Ex.mvs.chgPick[s]; }
static int MvsOnlMode() { int m; std::string f; if (MvsPresetResolve(true, m, f)) return m; return Ex.mvs.onlMode; }
static std::string MvsOnlPick() { int m; std::string f; if (MvsPresetResolve(true, m, f)) return f; return Ex.mvs.onlPick; }
static std::string MvsOnStatus(bool* agreed = nullptr) {   // the first thing that is missing, or "agreed"
    if (agreed) *agreed = false;
    if (!Ex.mvs.onPlay) return "Off: tick 'Play movesets online' first.";
    if (!MvsOnlineNow()) return "Waiting: no online match with a voice pair is running right now.";
    const auto p = MvsPeerNow(); const uint64_t now = GetTickCount64();
    if (!p.have || now - p.at > 4000) return "Waiting: your opponent's mod has not answered (they need this mod with 'Play movesets online' ticked).";
    if (!(p.flags & kNetAllow)) return "Waiting: your opponent has not ticked 'Play movesets online'.";
    if ((p.cats & 3) != static_cast<uint8_t>(std::clamp(Ex.mvs.cats, 0, 2))) return "Stopped: you and your opponent built the movesets with different 'animations' settings.";
    if (p.stamp != MvsGameStamp()) return "Stopped: your game files differ from your opponent's (a different game version?).";
    if (agreed) *agreed = true;
    return "Agreed: both of you allow it. Each of you changes only your own fighter.";
}
static bool MvsOnlineAgreed() { bool a = false; MvsOnStatus(&a); return a; }
static std::string MvsOnMissing() {   // things the player should know: a missing file, or something the other side does not allow
    const auto p = MvsPeerNow(); std::string r; const int me = VoiceChat::localPlayerSlot.load();
    if (MvsFmtFallback()) r += std::string("You allow ") + MvsFmtWords(MvsFmtMine()) + " and your opponent allows " + MvsFmtWords(MvsFmtPeer()) + ": nothing is shared, so for now you both use .tkmvst files. ";
    if (!p.label.empty() && !(MvsIsMot(p.label) ? MvsMotFind(p.label) : MvsOnFind(p.label) != nullptr)) r += "You do not have your opponent's pick '" + p.label + "' in your library. ";
    if (!(p.flags & kNetHaveFile)) r += "Your opponent does not have your pick. ";
    if (me >= 0 && MvsOnlMode() == 1 && !(p.flags & kNetAcceptMoku)) r += "Your opponent does not allow Mokujin: your fighter keeps its own moveset. ";
    if (me >= 0 && MvsOnlMode() == 2 && Ex.mvs.onlTiming == 1 && !(p.flags & kNetAcceptAny)) r += "Your opponent does not allow changes during a round: yours only change when fighters load. ";
    if ((p.flags & kNetIsMoku) && !Ex.mvs.allowMoku) r += "Your opponent uses Mokujin, which you do not allow: their fighter keeps its own moveset. ";
    if (!(p.flags & kNetIsMoku) && (p.flags & kNetAny) && !Ex.mvs.allowFly) r += "Your opponent's changes only apply when fighters load (you do not allow changes during a round). ";
    return r;
}
static std::string MvsRememberedName(int s) {   // what the "remember" options would put on this player, as a library file name (so it also works online)
    if (!Ex.mvs.remPlayers && !Ex.mvs.remChars) return {};
    mvs::PlayerInfo p; { std::lock_guard lock(mvs::playersMutex); p = mvs::players[s]; }
    if (!p.ok || p.chara < 0) return {};
    MvsMem w; if (!MvsWanted(s, p.chara, w)) return {};
    for (const auto& e : mvsLib) if (e.path == w.file) return MvsAscii(e.file);
    return {};
}
static std::string MvsChgName(int s, bool online) {   // what the changer would put on player s from my own settings (file name, ASCII), "" = nothing; online = the online settings (my own player only)
    const int mode = online ? MvsOnlMode() : MvsOffMode(s); if (online && mode == 0) return MvsRememberedName(s); if (mode == 1) return MvsAscii(online ? mvsMokuOnl[s] : mvsMokuCur[s]); if (mode == 2) return MvsAscii(online ? MvsOnlPick() : MvsOffPick(s)); return {};
}
static bool MvsOnSomeoneSet() {   // does anyone have a pick or Mokujin set? (me, or the opponent through their message)
    const int me = VoiceChat::localPlayerSlot.load(); const auto p = MvsPeerNow();
    if (p.have && (!p.label.empty() || (p.flags & kNetIsMoku) || (p.cats & 0x80))) return true;
    if (mvsRestoreMine[0] || mvsRestoreMine[1]) return true;
    return MvsOnlMode() != 0 || (VoiceChat::localPlayerSlot.load() >= 0 && !MvsRememberedName(VoiceChat::localPlayerSlot.load()).empty());
}
static bool MvsChgAny() { return MvsOffMode(0) != 0 || MvsOffMode(1) != 0 || mvsRestoreMine[0] || mvsRestoreMine[1]; }
static void MvsOnPublish() {   // every frame: what my side tells the opponent
    VoiceChat::MvsNetMine me; me.on = Ex.mvs.onPlay; me.cats = static_cast<uint8_t>(std::clamp(Ex.mvs.cats, 0, 2) | (MvsFmtMine() << 2)); me.stamp = Ex.mvs.onPlay ? MvsGameStamp() : 0;
    const int mine = VoiceChat::localPlayerSlot.load(); const auto p = MvsPeerNow();
    me.flags = static_cast<uint8_t>((Ex.mvs.onPlay ? kNetAllow : 0) | (Ex.mvs.onlTiming == 1 ? kNetAny : 0) | (Ex.mvs.allowFly ? kNetAcceptAny : 0) | (Ex.mvs.allowMoku ? kNetAcceptMoku : 0) | (MvsOnlMode() == 1 ? kNetIsMoku : 0) | (static_cast<uint8_t>(std::clamp(Ex.mvs.oppGames, 0, 2)) << 6) | ((p.label.empty() || (MvsIsMot(p.label) ? MvsMotFind(p.label) : MvsOnFind(p.label) != nullptr)) ? kNetHaveFile : 0));
    if (mine >= 0) { me.label = mvsRestoreMine[mine] ? std::string() : MvsChgName(mine, true); if (mvsRestoreMine[mine]) me.cats |= 0x80; }
    std::lock_guard lock(VoiceChat::mvsNetMutex); VoiceChat::mvsNetMine = me;
}
static void MvsMokuRoll(int s, bool online) {   // a random built moveset for player s (offline or online settings)
    std::string& cur = online ? mvsMokuOnl[s] : mvsMokuCur[s]; const int poolSel = online ? Ex.mvs.onlPool : Ex.mvs.mokuPool; const bool noRep = online ? Ex.mvs.onlNoRepeat : Ex.mvs.mokuNoRepeat;
    MvsLibRefresh(); std::vector<const mvs::Entry*> pool;
    for (const auto& e : mvsLib) { if (e.game != "T8" || e.t7) continue; if (poolSel == 0 && std::string(MvsSourceOf(e)) != "built") continue; pool.push_back(&e); }
    if (pool.empty()) { gfx::LogLine(mvs::logMvs, "mokujin: nothing to pick from (build the movesets first)"); cur.clear(); return; }
    static std::mt19937_64 rng{std::random_device{}() ^ GetTickCount64()};
    for (int tries = 0; tries < 8; ++tries) { const mvs::Entry* e = pool[rng() % pool.size()]; if (pool.size() > 1 && noRep && MvsAscii(e->file) == cur) continue; cur = MvsAscii(e->file); break; }
    gfx::LogLine(mvs::logMvs, "mokujin (%s): player %d gets '%s'", online ? "online" : "offline", s + 1, cur.c_str());
}
static bool MvsChgMine(int s, bool online) { if (online) return VoiceChat::localPlayerSlot.load() == s && (MvsOnlMode() != 0 || !MvsRememberedName(s).empty()); return MvsOffMode(s) != 0; }   // do my settings decide this player?
static bool MvsChgAnyTime(int s, bool online) {   // may this player be changed in the middle of a round? Only a chosen moveset, never Mokujin (that one is only rolled when a fighter loads)
    if (!online) return MvsOffMode(s) == 2 && Ex.mvs.onTiming == 1;
    const auto p = MvsPeerNow(); const bool mineSlot = VoiceChat::localPlayerSlot.load() == s;
    return mineSlot ? (MvsOnlMode() == 2 && !MvsIsMot(MvsOnlPick()) && Ex.mvs.onlTiming == 1 && (p.flags & kNetAcceptAny)) : (!(p.flags & kNetIsMoku) && !MvsIsMot(p.label) && (p.flags & kNetAny) && Ex.mvs.allowFly);
}
static bool MvsOnWanted(int s, bool online, MvsMem& out) {   // what player s should use now because of the changer or the online agreement
    const int me = VoiceChat::localPlayerSlot.load(); std::string name;
    if (online) {
        if (me < 0) return false; const auto p = MvsPeerNow();
        if (s == me) { name = MvsChgName(s, true); if (!name.empty() && (!(p.flags & kNetHaveFile) || (MvsOnlMode() == 1 && !(p.flags & kNetAcceptMoku)))) return false; }   // the opponent cannot show it or does not allow it: leave it alone on both screens
        else { if ((p.flags & kNetIsMoku) && !Ex.mvs.allowMoku) return false; name = MvsAscii(p.label); }
    } else { if (MvsOffMode(s) == 0) return false; name = MvsChgName(s, false); }
    if (online && !name.empty() && MvsGameRank(name) > MvsGamesNow()) return false;   // a game that one of you does not allow: that fighter keeps its normal Tekken 8 moveset on both screens
    if (online && !name.empty() && !(MvsFmtOf(name) & MvsFmtNow())) return false;   // a kind of file (.tkmvst / motbin) that one of you does not allow
    if (MvsIsMot(name)) { MvsMotPick mp; if (!online || !MvsMotFind(name, &mp)) return false; out.file = mp.path; out.label = mp.label; return true; }
    const mvs::Entry* e = MvsOnFind(name); if (!e) return false;
    if (MvsGameRank(e->file) > 0 && !mvs::GameCanApply(e->game)) return false;
    out.file = e->path; out.label = e->label; return true;
}
static std::string MvsOnPlayKeyText() { return Ex.mvs.keyOnPlay ? std::string("press your 'play movesets online' key or ") : std::string(); }
static void MvsOnPrompt(bool onlineNow) {   // once per opponent: they have it on too, so you know and can switch it
    static uint64_t shownFor = 0, lastSeen = 0; static std::set<std::string> told; const auto p = MvsPeerNow(); const uint64_t now = GetTickCount64();
    const bool fresh = onlineNow && p.have && now - p.at < 4000 && (p.flags & kNetAllow);
    if (fresh) { lastSeen = now; if (shownFor != p.from) { shownFor = p.from; Notify("MOVESETS ONLINE", Ex.mvs.onPlay ? ("Your opponent also allows moveset changes online, and yours is ON. To turn it off, " + MvsOnPlayKeyText() + "untick it in MOVESETS > Online practice.").c_str() : ("Your opponent allows moveset changes online, but yours is OFF. To join in, " + MvsOnPlayKeyText() + "tick it in MOVESETS > Online practice.").c_str(), 7.0); } }
    else if (shownFor && now - lastSeen > 10000) { shownFor = 0; told.clear(); }
    if (fresh) {   // a pick that cannot be shown: tell both players once (the opponent's mod tells them about yours)
        const int me = VoiceChat::localPlayerSlot.load(); const int eff = MvsGamesNow();
        auto tell = [&](const std::string& key, const std::string& text) { if (told.insert(key).second) Notify("MOVESETS ONLINE", text.c_str(), 8.0); };
        if (MvsFmtFallback()) tell("f|" + std::to_string(MvsFmtMine()) + std::to_string(MvsFmtPeer()), std::string("You allow ") + MvsFmtWords(MvsFmtMine()) + ", your opponent allows " + MvsFmtWords(MvsFmtPeer()) + ". Nothing is shared, so for now both of you use .tkmvst files. Your own fighter keeps its normal moveset if your pick is a motbin folder, until one of you changes the choice in MOVESETS > Online practice.");
        const int fe = MvsFmtNow();
        if (!p.label.empty() && !(MvsFmtOf(p.label) & fe)) tell("F|" + p.label, std::string("Your opponent chose a ") + (MvsIsMot(p.label) ? "motbin folder" : ".tkmvst file") + " (" + p.label + "), but you do not both allow that kind (" + MvsFmtWords(fe) + "). Their fighter keeps its normal moveset on both screens.");
        else if (!p.label.empty()) {
            const int rk = MvsGameRank(p.label);
            if (rk > eff) tell("g|" + p.label, std::string("Your opponent chose a ") + MvsGameWord(rk) + " moveset (" + p.label + "), but that game is not allowed for both of you. Their fighter keeps its normal Tekken 8 moveset, and only Tekken 8 changes are allowed on both sides.");
            else if (!(MvsIsMot(p.label) ? MvsMotFind(p.label) : MvsOnFind(p.label) != nullptr)) tell("m|" + p.label, "Your opponent chose '" + p.label + "' but you do not have " + (MvsIsMot(p.label) ? "that motbin folder (or yours is a different version of it)" : "that file") + ", so their fighter keeps its normal moveset.");
        }
        if (me >= 0) { const std::string mine = MvsChgName(me, true);
            if (!mine.empty() && !(MvsFmtOf(mine) & fe)) tell("X|" + mine, std::string("Your pick (") + mine + ") is a " + (MvsIsMot(mine) ? "motbin folder" : ".tkmvst file") + ", but you do not both allow that kind (" + MvsFmtWords(fe) + "). Your fighter keeps its normal moveset on both screens. Pick a " + (MvsIsMot(mine) ? ".tkmvst file" : "motbin folder") + " or change the 'Movesets my opponent may choose' choice.");
            else if (!mine.empty()) { const int rk = MvsGameRank(mine);
                if (rk > eff) tell("G|" + mine, std::string("Your pick (") + mine + ") is a " + MvsGameWord(rk) + " moveset, which your opponent does not allow. Your fighter keeps its normal Tekken 8 moveset, and only Tekken 8 changes are allowed on both sides.");
                else if (!(p.flags & kNetHaveFile)) tell("M|" + mine, "Your opponent does not have your pick (" + mine + ") in their library, so your fighter keeps its normal moveset on both screens."); } }
    }
}
static void MvsHotkeyOnPlay() { Ex.mvs.onPlay = !Ex.mvs.onPlay; SaveAllSettings(); Notify(Ex.mvs.onPlay ? "MOVESETS ONLINE ON" : "MOVESETS ONLINE OFF", Ex.mvs.onPlay ? "Moveset changes online are allowed again (your opponent must allow them too)." : "Nothing is sent to your opponent and nothing changes in online matches.", 3.0); }
static void MvsPollThread(std::wstring exe, bool low) {   // a quiet look at both fighters (no job box, no pop-up): was a fighter loaded again?
    static std::atomic<bool> never{false}; mvs::lowPrioHere = low;
    std::error_code ec; const std::wstring cwd = std::filesystem::path(exe).parent_path().wstring();
    for (int s = 0; s < 2; ++s) {
        const mvs::Outcome o = mvs::RunProcess(exe, {L"state-t8", std::to_wstring(s)}, 8000, cwd, never);
        mvs::Json j; const bool have = mvs::ParseText(o.text, j);
        bool ok = o.started && !o.timedOut && o.code == 0 && have; if (ok && j.k == mvs::Json::K::Obj && j.Get("ok") != nullptr) ok = j.Flag("ok");
        mvsPollRes[s].ok = ok; mvsPollRes[s].chara = ok ? j.Int("character", -1) : -1; mvsPollRes[s].moves = ok ? j.Int("moves", 0) : 0;
    }
    mvsPollReady = true; mvsPollBusy = false;
}
static const unsigned kGuardMs[] = {3000, 5000, 8000, 15000, 30000};
static const unsigned kOffDelayMs[] = {0, 500, 1000, 1500, 2000, 3000, 5000};   // extra wait before the OFFLINE changer puts a moveset on a freshly loaded fighter (default: 1 s)
static bool mvsDelayWaiting = false, mvsWasOnline = false;
// The game's frame counter restarts three times when a fight begins: when the fighters load, when the intros start, and when ROUND 1 is about to start. Counting the restarts after the load tells when the intros are over (used by the "just before the round starts" timing).
static int mvsRewindN = 0, mvsRewindLast = -1; static unsigned mvsRestartSerial = 0, mvsSeenRestart[2] = {0, 0}; static unsigned mvsQuietSer = 0;
static bool MvsIntroOn() { return Ex.mvs.offIntro == 1 || (!Ex.mvs.onlIntroTied && Ex.mvs.onlIntro == 1); }
// Watches the game's frame counter. A restart down to <= 25 = a fight (re)started (loading, or a rematch without a loading screen): counted in mvsRestartSerial so BOTH fighters are looked at again (a rematch that does not change a fighter's moves cannot be seen any other way). The next two restarts (intros, round 1) are counted in mvsRewindN for the "just before the round starts" timing.
static void MvsRoundSignal() {
    if (!MvsChgAny()) { mvsRewindLast = -1; return; }
    if (!resbus::valid.load()) { mvsRewindLast = -1; mvsRewindN = 0; return; }   // no fight on screen: the next fight starts counting from zero (a stale count let the first fighter through during the intros)
    const int fr = resbus::frame.load();
    if (mvsRewindLast < 0) mvsRewindN = 0;
    else if (mvsRewindLast > 60 && fr >= 0 && fr <= 60 && fr + 30 < mvsRewindLast) { if (fr <= 25) { mvsRewindN = 0; ++mvsRestartSerial; } else ++mvsRewindN; }
    mvsRewindLast = fr;
}
static uint64_t mvsIdleSince[2] = {0, 0};
static int mvsFailTries[2] = {0, 0}; static bool mvsJobChg = false; static int mvsJobSlot = -1; static unsigned mvsJobSer = 0;   // a failed apply by the changer is tried again (twice), the first apply after a load sometimes fails when the fighter is not ready yet
static void MvsDrawBadge();
static uint64_t mvsBadgePrevUntil = 0;   // the match label preview (a sample label shown even when no match is running)
static void MvsRememberFrame() {   // every few seconds, only while an option is on, the practice box is ticked and no online match runs
    const MvsCfg& m = Ex.mvs;
    { static uint64_t nextW = 0; static std::string lastW; const uint64_t nt = GetTickCount64(); if (nt >= nextW) { nextW = nt + 250; const std::string w = t8e::StageWatch::WorldName(); if (w != lastW) { if (!lastW.empty()) { MvsNowClear(0); MvsNowClear(1); } lastW = w; } } }   // a new level loads the fighters again: a moveset put on by hand is gone
    MvsRoundSignal();
    { const unsigned ser = mvs::sh.serial.load(); if (ser != mvsJobSer) { mvsJobSer = ser; if (mvsJobChg && mvsJobSlot >= 0) {
        bool ok; { std::lock_guard lk(mvs::sh.m); ok = mvs::sh.resultOk; } mvsJobChg = false;
        if (ok) mvsFailTries[mvsJobSlot] = 0;
        else if (mvsFailTries[mvsJobSlot] < 4) { mvsQuietSer = ser; ++mvsFailTries[mvsJobSlot]; mvsOnApplied[mvsJobSlot].clear(); mvsOnRetryAt[mvsJobSlot] = GetTickCount64() + 5000; gfx::LogLine(mvs::logMvs, "changer: the apply for player %d failed, trying again in about 3.5 s (try %d of 4)", mvsJobSlot + 1, mvsFailTries[mvsJobSlot]); }
        else gfx::LogLine(mvs::logMvs, "changer: the apply for player %d failed again, giving up until the fighter loads next", mvsJobSlot + 1); } } }
    if (m.remKeep != mvsMemKeepWas) { if (mvsMemKeepWas == -1 && m.remKeep == 1) MvsMemLoad(); if (m.remKeep == 1) MvsMemSave(); else if (mvsMemKeepWas == 1) { std::error_code ec; std::filesystem::remove(MvsMemPath(), ec); } mvsMemKeepWas = m.remKeep; }
    MvsOnPublish();
    const bool onlineNow = MvsOnlineNow();
    if (onlineNow != mvsWasOnline) { mvsWasOnline = onlineNow; if (onlineNow && MvsChgAny()) { gfx::LogLine(mvs::logMvs, "changer: an online match was found, the OFFLINE changer is paused until it ends"); for (int s = 0; s < 2; ++s) { mvsMokuCur[s].clear(); mvsOnApplied[s].clear(); MvsNowClear(s); } } }   // the fighters are loaded again for the online match: what was put on them is gone
    MvsOnPrompt(onlineNow);
    if (!m.remPlayers && !m.remChars && !(m.onPlay && onlineNow && (m.onWatch == 1 || MvsOnSomeoneSet())) && !MvsChgAny()) return;
    bool agreed = false; MvsOnStatus(&agreed);
    if (mvsPollReady.exchange(false)) {
        for (int s = 0; s < 2 && !MvsBusy() && !MvsMotOnBusy(); ++s) {
            const auto r = mvsPollRes[s]; MvsAutoSlot& a = mvsAuto[s]; const uint64_t now = GetTickCount64();
            { const int mr = MvsMotOnTake(s); if (mr == 2) { if (mvsFailTries[s] < 4) { ++mvsFailTries[s]; mvsOnApplied[s].clear(); mvsOnRetryAt[s] = now + 5000; } } else if (mr == 3) Notify("MOVESETS ONLINE", MvsMotOnMsg(s).c_str(), 8.0); }
            if (!r.ok) { a.sawBad = true; a.ok = false; continue; }
            const bool restarted = mvsSeenRestart[s] != mvsRestartSerial; mvsSeenRestart[s] = mvsRestartSerial;
            bool reloaded = a.sawBad || a.chara != r.chara || (a.moves != r.moves && now - a.at > kGuardMs[std::clamp(m.remGuardIdx, 0, 4)]);
            if (!reloaded && restarted && MvsChgAny() && !onlineNow && mvsOnReloadAt[s] && now - mvsOnReloadAt[s] > 8000) reloaded = true;   // a rematch without a loading screen: the fighter's moves look the same as before, the frame counter restart tells
            a.ok = true;
            if (agreed || (MvsChgAny() && !onlineNow && m.ack)) {   // the online agreement, or the changer offline (never while an online match is paired: the "offline never online" tick, and nothing else, decides about warm-up before that)
                if (reloaded) {
                    gfx::LogLine(mvs::logMvs, "changer: player %d was loaded again (character %lld, %lld moves)%s", s + 1, r.chara, r.moves, mvsOnReloadAt[s] ? "" : " (first look)");
                    mvsOnApplied[s].clear(); mvsFailTries[s] = 0; mvsOnReloadAt[s] = now; a.chara = r.chara; a.moves = r.moves; a.sawBad = false; a.at = now;
                    if ((agreed ? MvsOnlMode() : MvsOffMode(s)) == 1 && MvsChgMine(s, agreed)) MvsMokuRoll(s, agreed);
                }
                if (reloaded) mvsRestoreMine[s] = false;   // the held "normal moveset" ends when the fighter loads again
                const int meSlot = VoiceChat::localPlayerSlot.load();
                const bool humanSide = meSlot >= 0 ? s == meSlot : s == 0;   // the fighter I control (the idle-wait of the other, CPU fighter is stricter)
                if (mvsRestoreMine[s] || (agreed && s != meSlot && (MvsPeerNow().cats & 0x80))) {   // "put the normal moveset back": always allowed, mine or the opponent's
                    if (mvsOnApplied[s] != "@own") {
                        if (motbridge::CanRestore(s)) { mvsOnApplied[s] = "@own"; MvsNowClear(s); a.at = now; MvsMotOnlineStart(s, std::wstring(), std::string(), true); break; }   // a motbin moveset was put on this fighter: undo it the same way
                        const std::wstring own = MvsFindOwn(mvs::NameOfPlayerId(r.chara));
                        if (!own.empty()) { gfx::LogLine(mvs::logMvs, "changer: putting the normal moveset back on player %d", s + 1); mvsOnApplied[s] = "@own"; MvsNowClear(s); a.at = now; mvsApplyT0 = now; MvsApplyJob(own, mvs::NameOfPlayerId(r.chara) + " (normal moveset)", s, false, true); break; }
                        gfx::LogLine(mvs::logMvs, "changer: no built file for character %lld to put back on player %d", r.chara, s + 1); mvsOnApplied[s] = "@own"; MvsNowClear(s);
                    }
                    continue;
                }
                MvsMem w;
                { const int intro = agreed ? (m.onlIntroTied ? m.offIntro : m.onlIntro) : m.offIntro;   // "just before the round starts": wait for the intros (the 2nd restart of the frame counter after the load), at most 25 s
                  if (intro == 1 && MvsOnWanted(s, agreed, w) && w.label != mvsOnApplied[s] && mvsOnReloadAt[s] && now - mvsOnReloadAt[s] < (mvsRewindN == 0 ? 12000u : 60000u) && mvsRewindN < 2) { mvsDelayWaiting = true; continue; } }
                if (!agreed && MvsOnWanted(s, agreed, w) && w.label != mvsOnApplied[s] && mvsOnReloadAt[s] && now - mvsOnReloadAt[s] < (std::max)(kOffDelayMs[std::clamp(m.offDelayIdx, 0, 6)], 2000u)) { mvsDelayWaiting = true; continue; }   // the delay chosen under the offline changer: let the intro start first
                if (!agreed && MvsOnWanted(s, agreed, w) && w.label != mvsOnApplied[s] && now >= mvsOnRetryAt[s] && resbus::valid.load()) {   // never swap the moves of a fighter that is in the middle of a move (a CPU fighter swapped mid-move got stuck repeating that move); wait for its idle stance, at most 6 s
                    const int mvNow = resbus::mv[s].load();
                    if (mvNow >= 0 && mvNow < 32768) { if (!mvsIdleSince[s]) { mvsIdleSince[s] = now; gfx::LogLine(mvs::logMvs, "changer: player %d is in the middle of a move (%d), waiting for its idle stance before putting the moveset on", s + 1, mvNow); } { if (humanSide) { if (now - mvsIdleSince[s] < 6000) { mvsDelayWaiting = true; continue; } }   /* my own fighter (I may be pressing buttons in warm-up): a short wait, then it is put on as before */ else { static bool gaveUpLogged[2] = {false, false}; mvsDelayWaiting = true; if (now - mvsIdleSince[s] >= 30000 && !gaveUpLogged[s]) { gaveUpLogged[s] = true; gfx::LogLine(mvs::logMvs, "changer: player %d has not been in its idle stance for 30 s; the moveset is NOT forced on in the middle of a move (a fighter swapped mid-move can get stuck repeating it), it is put on as soon as the fighter is idle", s + 1); } continue; } }   }
                    { static uint64_t idleOkAt[2] = {0, 0}; if (!idleOkAt[s]) idleOkAt[s] = now; if (mvNow >= 0 && mvNow < 32768) idleOkAt[s] = 0; else if (now - idleOkAt[s] < 350 && mvsFailTries[s] > 0) { mvsDelayWaiting = true; continue; } }   // after a failed try the fighter must be idle for a short moment before the next try
                    mvsIdleSince[s] = 0; }
                if (MvsOnWanted(s, agreed, w) && w.label != mvsOnApplied[s] && now >= mvsOnRetryAt[s] && (MvsChgAnyTime(s, agreed) || now - mvsOnReloadAt[s] < ((agreed ? (m.onlIntroTied ? m.offIntro : m.onlIntro) : m.offIntro) == 1 ? 90000u : (!agreed && mvsFailTries[s] > 0 ? 60000u : 20000u)))) {   // a failed apply is tried again for up to 60 s after the load (the first try of the second fighter only starts about 10 s in, so 20 s was too short and the try was dropped)
                    std::error_code ec; if (!std::filesystem::exists(w.file, ec)) continue;
                    gfx::LogLine(mvs::logMvs, "changer: putting '%s' on player %d (%.1f s after the fighter loaded)", w.label.c_str(), s + 1, (now - mvsOnReloadAt[s]) / 1000.0);
                    if (MvsIsMot(w.label)) { MvsMotPick mp; if (MvsMotFind(w.label, &mp)) { mvsOnApplied[s] = w.label; MvsNowClear(s); a.at = now; mvsApplyT0 = now; MvsMotOnlineStart(s, mp.path, mp.code, false); } break; }   // a motbin folder: put on by the in-mod writer, not the engine
                    mvsOnApplied[s] = w.label; MvsNowClear(s); a.at = now; mvsApplyT0 = now;
                    mvsJobChg = true; mvsJobSlot = s; mvsJobSer = mvs::sh.serial.load();
                    MvsApplyJob(w.file, w.label + (agreed ? " (online)" : " (changer)"), s, false, false);
                    if (!MvsBusy()) { gfx::LogLine(mvs::logMvs, "changer: the apply for player %d did not start (not allowed right now); trying again in a few seconds", s + 1); mvsOnApplied[s].clear(); mvsOnRetryAt[s] = now + 4000; }
                    break;
                }
                if (agreed || MvsChgMine(s, false)) continue;
            }
            if (!reloaded) continue;
            MvsMem w; if (!MvsWanted(s, r.chara, w)) { a.chara = r.chara; a.moves = r.moves; a.sawBad = false; a.at = now; continue; }
            std::error_code ec;
            if (!std::filesystem::exists(w.file, ec)) { gfx::LogLine(mvs::logMvs, "remember: the file for player %d is gone: %s", s + 1, w.label.c_str()); { std::lock_guard lock(mvsMemMutex); if (mvsMemSlot[s].file == w.file) mvsMemSlot[s] = {}; for (auto it = mvsMemChar.begin(); it != mvsMemChar.end();) it = it->second.file == w.file ? mvsMemChar.erase(it) : std::next(it); } MvsMemSave(); Notify("MOVESETS", ("The remembered moveset file for Player " + std::to_string(s + 1) + " no longer exists, so it was forgotten.").c_str(), 6.0); a.sawBad = false; a.chara = r.chara; a.moves = r.moves; continue; }
            gfx::LogLine(mvs::logMvs, "remember: putting '%s' back on player %d (character %lld)", w.label.c_str(), s + 1, r.chara);
            a.chara = r.chara; a.moves = r.moves; a.sawBad = false; a.at = now;   // so a failed swap is not repeated every few seconds
            MvsApplyJob(w.file, w.label + " (remembered)", s, false, false);
            break;   // one job at a time; the other player is handled at the next look
        }
    }
    uint64_t& next = mvsNextPoll; const uint64_t now = GetTickCount64();
    if (now < next || MvsBusy() || mvsPollBusy.load() || !(m.ack || agreed) || (onlineNow && !agreed) || !MvsExeOk()) return;
    static const unsigned kMenuMs[] = {2000, 3000, 5000, 10000}, kFightMs[] = {5000, 10000, 15000, 30000, 60000};
    const bool inFight = mvsAuto[0].ok || mvsAuto[1].ok;   // from the last look: fighters loaded = a fight (or practice); none loaded = menus or loading
    unsigned wait = inFight ? kFightMs[std::clamp(m.remFightIdx, 0, 4)] : kMenuMs[std::clamp(m.remMenuIdx, 0, 3)];
    if (m.remMode == 1 && inFight) wait = 30000;     // "menus and loading only": during a fight it only peeks now and then, to notice that the fight ended
    if (m.remMode == 2 && !inFight) wait = 10000;
    if ((agreed || MvsChgAny()) && (m.remMode == 0 || !inFight)) wait = inFight ? (std::min)(wait, (agreed ? m.onlTiming : m.onTiming) == 1 ? 2000u : 5000u) : 1000u;   // the changer wants to catch a fighter soon after it loads    // "fights only": in the menus it only peeks now and then, to notice that a fight began
    if (!agreed && MvsChgAny() && !onlineNow && ((mvsFailTries[0] > 0 && mvsFailTries[0] < 4 && now - mvsOnReloadAt[0] < 60000) || (mvsFailTries[1] > 0 && mvsFailTries[1] < 4 && now - mvsOnReloadAt[1] < 60000))) wait = (std::min)(wait, 1500u);   // offline: an apply failed and its second try is waiting: look again soon, so the try is not late (online is never changed here)
    if (mvsDelayWaiting) { wait = (std::min)(wait, 500u); mvsDelayWaiting = false; }
    next = now + wait; mvsPollBusy = true; std::thread(MvsPollThread, MvsExe(), m.remLow).detach();
}
static void RsHoldFrame(); static void MvsCheckBuildJob(bool manual);
static bool mvsStartDone = false;
static void MvsQuickGreen();   // defined with the build check below
static void MvsRunStartup() {   // is what was built still right for this version of the game? is the engine right for it? And, if the player asked for it, build now.
    if (mvsStartDone || !MvsExeOk() || MvsBusy()) return; mvsStartDone = true; MvsScanBuilds();
    MvsQuickGreen();
    gfx::LogLine(mvs::logMvs, "start-up check of the built movesets: state %d (1 none/incomplete, 2 up to date, 3 game changed, 4 game data not found), auto %d, when updated %d, check at %d", mvsMadeState, Ex.mvs.autoBuild, Ex.mvs.autoUpd, Ex.mvs.checkWhen);
    { const MvsTkInfo tk0 = MvsTk(); const std::string tkey = "toast:mvs:" + (tk0.ok ? mvs::TkdataStamp(tk0.path) : std::string("?")); if (mvsMadeState == 3 && !UpdIgnored(tkey)) { UpdIgnore(tkey); SaveAllSettings(); Notify("MOVESETS", Ex.mvs.autoBuild && Ex.mvs.autoUpd == 1 ? "The game was updated: rebuilding your movesets in the background." : "The game was updated since your movesets were built. Look for the ! on the MOVESETS button: it says what to press.", 7.0); } }   // once per game build, not at every start
    if (Ex.mvs.autoBuild && !MvsOnlineNow() && (mvsMadeState == 1 || (mvsMadeState == 3 && Ex.mvs.autoUpd == 1))) { Notify("MOVESETS", "Building the movesets from the game's files in the background (you can keep playing).", 5.0); MvsBuildAll(mvsMadeState == 3, true); }
    else MvsCheckBuildJob(false);   // the engine's own check (does it still match this game version?), the same one the button under Setup & help runs
}
static void MvsFrame() {
    MvsPickDone();
    RsHoldFrame();
    MvsRememberFrame();
    MvsDrawBadge();
    if (contOpen && contSeen && ImGui::GetFrameCount() - contLast > 3) contOpen = false;   // the overlay was closed
    if (mvsDupOpen && mvsDupSeen && ImGui::GetFrameCount() - mvsDupLastFrame > 3) { mvsDupOpen = false; std::lock_guard lock(mvsDupMutex); mvsDupGroups.clear(); }   // the overlay was closed
    { const std::wstring want = WidenUtf8(Ex.mvs.gameDir); if (want != mvs::tkdataOverride) mvs::tkdataOverride = want; }
    {   // the start-up check: when the game starts (a few seconds after the overlay loaded), or the first time the overlay is opened, or when the chapter is opened (setting 'checkWhen')
        static uint64_t t0 = GetTickCount64(); const uint64_t up = GetTickCount64() - t0;
        if (!mvsStartDone && ((Ex.mvs.checkWhen == 0 && up > 15000) || (Ex.mvs.checkWhen == 1 && isOpen && up > 3000))) MvsRunStartup();
    }
    static std::string lastExe = "?";
    MvsExeOk(); if (lastExe != mvsEffExe) { lastExe = mvsEffExe; mvs::LoadRoster(mvsEffExe.empty() ? std::wstring() : MvsExeDir()); }
    if (Ex.mvs.log) gfx::LogSet(mvs::logMvs, true, MvsLogDir()); else gfx::LogSet(mvs::logMvs, false, L"");
    if (mvs::logMvs.on.load()) {   // the settings in use: written once when the log starts and again when they change
        static unsigned gen = ~0u; static std::string last;
        const MvsCfg& m = Ex.mvs; char b[420];
        snprintf(b, sizeof b, "settings: MovesetEngine.exe %s (%s) | library folder %s | file size '%s' | animations '%s' | skip-unloaded %d | check-first %d | practice-only box %d | names file %s, %d characters", m.exe.empty() ? "NOT SET" : MvsExeOk() ? "found" : "NOT FOUND", m.exe.empty() ? "-" : mvs::FileOf(m.exe).c_str(),
                 m.lib.empty() ? "default" : "own", kMvsCodecArg[std::clamp(m.codec, 0, 3)], kMvsCatsArg[std::clamp(m.cats, 0, 2)], m.noArchive, m.dryFirst, m.ack, mvs::rosterFromFile ? "read from the engine" : "built in", static_cast<int>(mvs::roster.size()));
        if (gen != mvs::logMvs.gen.load()) { gen = mvs::logMvs.gen.load(); last.clear(); }
        if (last != b) { last = b; gfx::LogLine(mvs::logMvs, "%s", b); }
    }
    static unsigned seen = 0; const unsigned sr = mvs::sh.serial.load();
    if (sr != seen) {   // a job just ended: a short pop-up top right
        seen = sr; MvsScanBuilds(); std::string res, title; bool ok = true; { std::lock_guard lock(mvs::sh.m); res = mvs::sh.result; ok = mvs::sh.resultOk; title = mvs::sh.title; }
        const size_t nl = res.find('\n'); if (nl != std::string::npos) res.resize(nl);
        if (res.size() > 150) res = res.substr(0, 147) + "...";
        const bool retrying = !ok && (sr == mvsQuietSer || (mvsJobChg && mvsJobSlot >= 0 && mvsFailTries[mvsJobSlot] < 4));   // the changer tries a failed apply again: no error pop-up for the first try
        if (!retrying) Notify(ok ? "MOVESETS" : "MOVESETS - PROBLEM", res.c_str(), ok ? 4.0 : 7.0);
    }
}

// ---------------------------------------------------------------- the library list
static void MvsLibRefresh() {
    const std::wstring dir = MvsLibDir(); const uint64_t now = GetTickCount64();
    if (!mvsLibForce && dir == mvsLibDirCached && mvsLibSerial == mvs::sh.serial.load() && now - mvsLibAt < 4000) return;
    mvsLibForce = false; mvsLibDirCached = dir; mvsLibSerial = mvs::sh.serial.load(); mvsLibAt = now; mvsLib = mvs::ScanLibrary(dir);
}
static const mvs::Entry* MvsSelected() { for (const auto& e : mvsLib) if (e.path == mvsSel) return &e; return nullptr; }
static std::string MvsSizeText(long long b) { char t[32]; if (b >= 1073741824) snprintf(t, sizeof t, "%.2f GB", b / 1073741824.0); else if (b >= 1048576) snprintf(t, sizeof t, "%.1f MB", b / 1048576.0); else snprintf(t, sizeof t, "%lld KB", (b + 1023) / 1024); return t; }

// ---------------------------------------------------------------- the jobs (each is one background job; the page only starts them)
static bool MvsStart(const std::string& title, std::function<void(mvs::Ctx&)> body) {
    if (!MvsExeOk()) { Notify("MOVESETS", "The moveset engine (MovesetEngine folder) is missing - see Setup & help.", 5.0); mvsGoSetup = true; return false; }
    if (!mvs::Start(title, MvsExe(), std::move(body))) { Notify("MOVESETS", "Another job is still running. Wait for it or press Cancel.", 4.0); return false; }
    return true;
}
static bool MvsSwapAllowed() {   // the same checks for every button that changes the game
    if (MvsOnlineNow() && MvsOnlineAgreed()) return true;   // both players agreed on the Online practice tab
    if (!Ex.mvs.ack) { Notify("MOVESETS", "Tick the practice-only box first.", 4.0); return false; }
    if (MvsOnlineNow()) { gfx::LogLine(mvs::logMvs, "refused: an online match is running"); Notify("MOVESETS", "An online match is running: swapping movesets would desync it. Not applied.", 6.0); return false; }
    return true;
}
static void MvsReadPlayersJob() {
    MvsStart("Read the players", [](mvs::Ctx& c) {
        mvs::ReadPlayers(c);
        std::lock_guard lock(mvs::playersMutex);
        if (!mvs::players[0].ok && !mvs::players[1].ok) c.Fail("Could not read the players: " + (mvs::players[0].error.empty() ? std::string("no answer") : mvs::players[0].error));
        else c.Say("Players read.");
    });
}
static std::string MvsProbePlayers();   // defined further down
static std::string mvsProbeShown;
static void MvsApplyJob(const std::wstring& file, const std::string& label, int slotMode, bool user, bool own) {   // slotMode 0 = P1, 1 = P2, 2 = both; user = a person asked (so it may be remembered)
    if (!MvsSwapAllowed()) return;
    const bool dry = Ex.mvs.dryFirst;
    MvsStart("Apply " + label, [=](mvs::Ctx& c) {
        for (int s = 0; s < 2; ++s) {
            if (slotMode != 2 && slotMode != s) continue;
            if (c.Cancelled()) { c.Fail("Cancelled."); return; }
            const std::wstring slot = std::to_wstring(s); const std::string who = s == 0 ? "Player 1" : "Player 2";
            mvs::Json j;
            if (dry) { if (!c.Run((who + ": checking first").c_str(), {L"check-import-t8", file, slot}, 120000, &j).ok) return; }
            if (!c.Run((who + ": applying").c_str(), {L"import-t8", file, slot}, 240000, &j).ok) { c.Say("Why the engine could not find the fighter: " + MvsProbePlayers()); return; }
            { const std::string raw = j.Text("source_character"); const bool num = !raw.empty() && raw.find_first_not_of("0123456789") == std::string::npos; MvsNowSet(s, num ? atoll(raw.c_str()) : -1, num ? std::string() : (raw.empty() ? label : raw)); }
            { std::string sc = j.Text("source_character"); if (!sc.empty() && sc.find_first_not_of("0123456789") == std::string::npos) sc = MvsCharText(atoll(sc.c_str())); c.Say(who + " now uses the moveset of " + (sc.empty() ? label : sc) + "."); }
        }
        mvs::ReadPlayers(c);
        for (int s = 0; s < 2; ++s) if (slotMode == 2 || slotMode == s) MvsAfterApply(s, file, label, user, own);
    });
}
static std::wstring MvsFindOwn(const std::string& name) {   // the character's own file (as built from the game's files)
    const std::string want = mvs::Lower(name);
    for (const auto& e : mvsLib) if (e.game == "T8" && mvs::Lower(e.label) == want) return e.path;
    return {};
}
static void MvsRestoreJob(int slot) {
    if (!MvsSwapAllowed()) return;
    mvs::PlayerInfo p; { std::lock_guard lock(mvs::playersMutex); p = mvs::players[slot]; }
    if (!p.ok) { Notify("MOVESETS", "Press 'Read the players now' first so I know which character this is.", 5.0); return; }
    const std::string name = mvs::NameOfPlayerId(p.chara);
    if (name.empty()) { Notify("MOVESETS", "I do not know this character number. Pick the character's own file in the list and apply it instead.", 6.0); return; }
    const std::wstring own = MvsFindOwn(name);
    if (own.empty()) { Notify("MOVESETS", ("No file for " + name + " in the library yet. Build the movesets from the game's files first (Get movesets tab).").c_str(), 7.0); return; }
    MvsApplyJob(own, name + " (own moveset)", slot, true, true);
}
static std::atomic<bool> mvsSwapActive{false}; static long long mvsSwapOrig[2] = {0, 0};   // after a swap: how many moves each fighter had before it, to tell later whether they are still swapped
static void MvsSwapPlayersJob(bool back = false) {   // P1's moveset goes to P2 and the other way round; back = undo the last swap
    if (!MvsSwapAllowed()) return;
    const std::wstring lib = MvsLibDir(); const std::wstring stamp = mvs::TimeStamp4(); const std::string cats = kMvsCatsArg[std::clamp(Ex.mvs.cats, 0, 2)]; const bool noArch = Ex.mvs.noArchive;
    MvsStart(back ? "Swap the movesets back" : "Swap the movesets of Player 1 and Player 2", [=](mvs::Ctx& c) {
        mvs::ReadPlayers(c); long long mv[2] = {0, 0}; bool okp[2]; { std::lock_guard lock(mvs::playersMutex); for (int s = 0; s < 2; ++s) { mv[s] = mvs::players[s].moves; okp[s] = mvs::players[s].ok; } }
        if (back && !(mvsSwapActive.load() && okp[0] && okp[1] && mv[0] == mvsSwapOrig[1] && mv[1] == mvsSwapOrig[0])) { c.Fail("Nothing to swap back: the two fighters no longer have each other's movesets (the game loads them fresh in a new fight, or you changed them since)."); return; }
        std::error_code ec; std::vector<std::filesystem::path> temp, files;
        for (int s = 0; s < 2; ++s) {
            const std::filesystem::path dir = std::filesystem::path(lib) / (L"_swap_" + stamp + L"_p" + std::to_wstring(s + 1)); temp.push_back(dir);
            std::vector<std::wstring> a = {L"export-t8", dir.wstring(), std::to_wstring(s), mvs::W(cats)}; if (noArch) a.push_back(L"no-archive");
            if (!c.Run(s == 0 ? "saving Player 1's moveset" : "saving Player 2's moveset", a, 300000).ok) break;
            const auto f = mvs::FirstTkmvst(dir); if (f.empty()) { c.Fail("The saved file for Player " + std::to_string(s + 1) + " was not found."); break; }
            files.push_back(f);
        }
        if (!c.failed && files.size() == 2) {
            for (int s = 0; s < 2 && !c.failed; ++s) c.Run(s == 0 ? "giving Player 1 the other moveset" : "giving Player 2 the other moveset", {L"import-t8", files[1 - s].wstring(), std::to_wstring(s)}, 240000);
            if (!c.failed) { c.Say(back ? "Done: Player 1 and Player 2 have their own movesets back." : "Done: Player 1 and Player 2 now use each other's movesets."); if (back) mvsSwapActive = false; else { mvsSwapOrig[0] = mv[0]; mvsSwapOrig[1] = mv[1]; mvsSwapActive = true; } }
        }
        for (const auto& d : temp) std::filesystem::remove_all(d, ec);
        if (!c.failed) mvs::ReadPlayers(c);
    });
}
static void MvsSaveSlotJob(int slot) {   // the running game's moveset of one player -> the library
    const std::wstring lib = MvsLibDir(); const std::wstring stamp = mvs::TimeStamp4(); const std::string cats = kMvsCatsArg[std::clamp(Ex.mvs.cats, 0, 2)]; const bool noArch = Ex.mvs.noArchive;
    MvsStart(slot == 0 ? "Save Player 1's moveset" : "Save Player 2's moveset", [=](mvs::Ctx& c) {
        std::error_code ec; std::filesystem::create_directories(lib, ec);
        const std::filesystem::path tmp = std::filesystem::path(lib) / (L"_save_" + stamp + L"_p" + std::to_wstring(slot + 1));
        std::vector<std::wstring> a = {L"export-t8", tmp.wstring(), std::to_wstring(slot), mvs::W(cats)}; if (noArch) a.push_back(L"no-archive");
        mvs::Json j; const mvs::Outcome o = c.Run("saving the moveset", a, 300000, &j);
        if (o.ok) {
            const auto f = mvs::FirstTkmvst(tmp);
            if (f.empty()) c.Fail("the engine said it saved the file, but no file was found.");
            else {
                std::wstring stem = f.stem().wstring(); stem = mvs::SafeName(stem) + L" (saved " + stamp.substr(0, 4) + L")";
                const auto dst = mvs::UniquePath(lib, stem, L".tkmvst"); std::filesystem::rename(f, dst, ec);
                if (ec) c.Fail("The saved file could not be moved into the library: " + ec.message()); else c.Say("Saved: " + mvs::U8(dst.filename().wstring()));
            }
        }
        std::filesystem::remove_all(tmp, ec);
    });
}
static void MvsBuildJob(const std::vector<std::string>& codes, const std::vector<std::string>& names, int catsIdx, int codecIdx, bool replaceOld) {   // one engine run per character, so there is progress and Cancel works
    const std::wstring lib = MvsLibDir(); const std::wstring tk = mvs::TkdataPath(); const std::string cats = kMvsCatsArg[std::clamp(catsIdx, 0, 2)], codec = kMvsCodecArg[std::clamp(codecIdx, 0, 3)];
    const std::string stampNow = mvs::TkdataStamp(tk); const bool whole = codes.size() == mvs::roster.size();
    std::vector<std::string> rosterNames; for (const auto& f : mvs::roster) rosterNames.push_back(f.name);
    MvsStart("Build movesets from the game's files", [=](mvs::Ctx& c) {
        std::error_code ec; std::filesystem::create_directories(lib, ec);
        if (!std::filesystem::exists(tk, ec)) { c.Fail("The game's data file was not found: " + mvs::U8(tk)); return; }
        mvs::lowPrio = true; struct Back { ~Back() { mvs::lowPrio = false; } } back;   // the engine runs at low priority so the game keeps its speed
        mvs::Manifest man = mvs::ReadManifest(lib);
        if (replaceOld) {   // the old built files are moved aside (never deleted) so the engine makes new ones
            const std::filesystem::path old = std::filesystem::path(lib) / L"_old" / (L"before_" + mvs::TimeStamp4()); int moved = 0;
            std::set<std::string> mine(man.files.begin(), man.files.end()); for (const auto& n : rosterNames) { mine.insert("T8_" + n + ".tkmvst"); mine.insert(n + ".tkmvst"); }
            for (const auto& n : mine) { const auto f = std::filesystem::path(lib) / mvs::W(n); if (std::filesystem::is_regular_file(f, ec) && mvs::MoveAside(f, old)) ++moved; }
            man.files.clear(); c.Say("Moved " + std::to_string(moved) + " older built file(s) into the _old folder inside the library (nothing was deleted).");
        }
        const auto before = mvs::ListTkmvst(lib);
        int built = 0, existed = 0, failed = 0, row = 0; std::string firstErr; bool stopped = false;
        for (size_t i = 0; i < codes.size(); ++i) {
            if (c.Cancelled()) { c.Fail("Cancelled."); stopped = true; break; }
            for (const auto& f : mvs::roster) if (f.code == codes[i]) gfx::LogLine(mvs::logMvs, "build: character number %d (roster id %d, code %s) = %s", f.runtime >= 0 ? f.runtime : f.id, f.id, f.code.c_str(), f.name.c_str());
            mvs::Json j; const std::string label = "building " + std::to_string(i + 1) + " of " + std::to_string(codes.size()) + ": " + names[i];
            const mvs::Outcome o = c.Run(label.c_str(), {L"build-disk-movesets-t8", tk, lib, mvs::W(codes[i]), mvs::W(cats), mvs::W(codec)}, 600000, &j, false);
            std::string err;
            if (o.ok) { ++built; continue; }
            if (o.cancelled) { c.Fail("Cancelled."); stopped = true; break; }
            if (j.k == mvs::Json::K::Obj) { if (const mvs::Json* ms = j.Get("movesets")) if (ms->k == mvs::Json::K::Arr && !ms->a.empty()) err = ms->a[0].Text("error"); if (err.empty()) err = j.Text("error"); }
            if (err.empty()) err = mvs::Flat(o.text, 200);
            if (mvs::Lower(err).find("exist") != std::string::npos) { ++existed; continue; }
            ++failed; if (firstErr.empty()) firstErr = names[i] + ": " + err;
            if (++row >= 3 && built == 0 && existed == 0) { c.Fail("Stopped after three failures. First problem - " + firstErr); stopped = true; break; }
        }
        const auto after = mvs::ListTkmvst(lib); for (const auto& n : after) if (!before.count(n)) man.files.push_back(n);
        if (!stopped && !stampNow.empty()) { man.stamp = stampNow; man.date = mvs::DateNow(); man.complete = whole && failed == 0; mvs::WriteManifest(lib, man); }   // remembers which version of the game's files these were built from
        if (!c.failed) {
            c.Say("Built " + std::to_string(built) + ", already in the library " + std::to_string(existed) + ", failed " + std::to_string(failed) + ".");
            if (failed > 0) c.Say("First problem - " + firstErr);
            if (built == 0 && failed > 0) c.Fail("Nothing was built. " + firstErr);
        }
    });
}
static void MvsListJob() {   // let the engine itself look at every file in the library: valid or not, which game, which character
    const std::wstring lib = MvsLibDir();
    MvsStart("Check the files in the library", [=](mvs::Ctx& c) {
        mvs::Json j; const mvs::Outcome o = c.Run("checking the files", {L"list", lib}, 180000, &j);
        if (!o.ok) return;
        int good = 0, bad = 0;
        if (j.k == mvs::Json::K::Arr) {
            std::lock_guard lock(mvs::checkedMutex);
            for (const auto& it : j.a) {
                const std::string f = mvs::Lower(mvs::FileOf(it.Text("file"))); const bool v = it.Flag("valid");
                std::string info = it.Text("game_id"); const std::string ch = it.Text("character"); if (!ch.empty()) info += (info.empty() ? "" : ", ") + ch;
                mvs::checked[f] = {v ? 1 : 0, info}; if (v) ++good; else ++bad;
            }
        }
        c.Say(std::to_string(good) + " file(s) are fine" + (bad ? ", " + std::to_string(bad) + " could not be used." : "."));
    });
}
static bool MvsParseMove(const char* txt, std::wstring& out) {   // a move number: 1234 or 0x8001
    std::string s; for (const char* p = txt; *p; ++p) if (!std::isspace(static_cast<unsigned char>(*p))) s.push_back(*p);
    if (s.empty() || s.size() > 12) return false;
    char* end = nullptr; const unsigned long v = std::strtoul(s.c_str(), &end, 0); if (!end || *end != 0 || v > 0xFFFFFu) return false;
    out = std::to_wstring(v); return true;
}

// ---------------------------------------------------------------- resets
static void MvsResetSwap() { MvsCfg& m = Ex.mvs; m.dryFirst = false; m.sort = 0; m.srcMask = 63; m.hide7 = false; m.game.clear(); m.ack = true; m.remPlayers = m.remChars = false; m.remWhich = 0; m.remKeep = 0; m.remMode = 0; m.remMenuIdx = 0; m.remFightIdx = 0; m.remGuardIdx = 2; m.remLow = true; SaveAllSettings(); }
static void MvsResetGet() { MvsCfg& m = Ex.mvs; m.codec = 0; m.cats = 1; m.noArchive = false; m.offer = true; m.autoBuild = false; m.autoCats = 1; m.autoCodec = 0; m.autoUpd = 0; m.checkWhen = 0; m.warnOld = true; m.gameDir.clear(); mvs::tkdataOverride.clear(); mvsGameMsg.clear(); SaveAllSettings(); MvsScanBuilds(); }
static void MvsResetLog() { Ex.mvs.log = false; Ex.mvs.logDir.clear(); mvsLogStatus = "Log turned off and its folder set back to the default."; SaveAllSettings(); }
static void MvsResetOnline(); static void MvsResetChanger();
static void MvsResetAll() { MvsResetSwap(); MvsResetGet(); MvsResetLog(); MvsResetOnline(); MvsResetChanger(); }   // your MovesetEngine.exe and library folder are kept

// ---------------------------------------------------------------- the log box (same layout as the Graphics log boxes)
static void DrawMvsLog() {
    LwHeader("LOG FILE FOR TROUBLESHOOTING (moveset selector)");
    const bool mvOpen = ImGui::CollapsingHeader("LOG FILE FOR TROUBLESHOOTING (moveset selector)"); LwBarDot("LOG FILE FOR TROUBLESHOOTING (moveset selector)");
    if (!mvOpen) return;
    MvsCfg& m = Ex.mvs;
    ImGui::PushID("mvslog");
    if (ImGui::Checkbox("Save a log file of the moveset selector", &m.log)) { SaveAllSettings(); mvsLogStatus.clear(); } LwHere(3, m.log);
    Tip("Default OFF. Writes t8moveset.log: every command sent to the engine (file names only), how long it took, what it answered and whether it worked, plus the settings in use.\n"
        "Turn it on, do what goes wrong once (for example press 'Apply to Player 1'), then send me the file. It also shows the exact error the engine gave.\nNo player names or web addresses are written. The file stops at 2 MB.");
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 40.0f);
    ImGui::TextDisabled("Use it when a swap fails, a character looks wrong afterwards, building movesets stops, or the page says the engine did not answer.");
    ImGui::PopTextWrapPos();
    const std::filesystem::path file = std::filesystem::path(MvsLogDir()) / mvs::logMvs.name;
    ImGui::TextDisabled("Log file: %s", Utf8(file.wstring()).c_str());
    if (m.log && !mvs::logMvs.on.load()) ImGui::TextColored(ImVec4(1, 0.6f, 0.3f, 1), "The log file could not be created in this folder. Choose another folder.");
    ImGui::BeginDisabled(pickState.load() == 1);
    if (ImGui::Button("Choose folder...")) PickAsync(22, MvsLogDir());
    ImGui::EndDisabled();
    Tip("Choose the folder the log file is written to. It is saved with your settings.");
    ImGui::SameLine();
    ImGui::BeginDisabled(m.logDir.empty());
    if (ImGui::Button("Use default folder")) { m.logDir.clear(); SaveAllSettings(); mvsLogStatus = "The log file is back next to the settings."; }
    ImGui::EndDisabled();
    Tip("Puts the log file back next to your settings file.");
    ImGui::SameLine();
    if (ImGui::Button("Open folder")) { std::error_code ec; std::filesystem::create_directories(MvsLogDir(), ec); const std::wstring d = MvsLogDir(); ShellExecuteW(nullptr, L"open", d.c_str(), nullptr, nullptr, SW_SHOWNORMAL); }
    Tip("Opens the folder in Windows Explorer.");
    ImGui::SameLine();
    if (ImGui::Button("Delete log")) { std::error_code ec; std::filesystem::remove(file, ec); mvsLogStatus = "Log file deleted."; }
    Tip("Deletes the log file. It is created again while the tickbox is on.");
    ImGui::SameLine();
    if (ImGui::Button("Reset log settings")) MvsResetLog();
    Tip("Turns this log off and puts its folder back to the default.");
    if (!mvsLogStatus.empty()) ImGui::TextDisabled("%s", mvsLogStatus.c_str());
    ImGui::PopID();
}

// ---------------------------------------------------------------- game update check (works for any Tekken 8 Steam build the engine's byte patterns can still find)
static std::atomic<int> mvsBuildState{0};   // 0 not checked, 1 checking, 2 matches the game, 3 game changed (update available), 4 could not check
static std::atomic<int> mvsBuildChanges{0}, mvsBuildFailed{0};
static std::atomic<bool> mvsBuildUpdated{false};   // an update was just written this session
static std::string mvsBuildStamp;                  // guarded by mvs::sh.m
static std::wstring MvsGameExe() { wchar_t b[2 * MAX_PATH] = {}; return GetModuleFileNameW(nullptr, b, 2 * MAX_PATH) ? std::wstring(b) : std::wstring(); }
static std::wstring MvsIniPath() { return (std::filesystem::path(MvsExeDir()) / L"Resources" / L"game_addresses.ini").wstring(); }
// The engine's addresses for this game build are kept in a second place (your settings folder). A reinstall of the mod puts the packaged (older) file back,
// which made the "engine out of date" question come back at every new build; now the saved copy for this exact game build is put back by itself.
static std::filesystem::path MvsSavedIni() { return SettingsDir() / "engine_addresses" / ("game_addresses." + AddressLists::GameBuildText() + ".ini"); }
static std::string MvsReadFile(const std::filesystem::path& p) { std::ifstream f(p, std::ios::binary); return f ? std::string((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>()) : std::string(); }
static bool MvsRestoreSavedIni(const std::wstring& ini) {   // true = the saved copy was put back
    std::error_code ec; const auto saved = MvsSavedIni(); if (ini.empty() || !std::filesystem::exists(saved, ec)) return false;
    const std::string a = MvsReadFile(saved); if (a.empty() || a == MvsReadFile(ini)) return false;
    const std::wstring bak = ini + L".before-restore.bak"; if (std::filesystem::exists(ini, ec) && !std::filesystem::exists(bak, ec)) std::filesystem::copy_file(ini, bak, ec);
    std::filesystem::copy_file(saved, ini, std::filesystem::copy_options::overwrite_existing, ec); return !ec;
}
static void MvsSaveGoodIni(const std::wstring& ini) {   // the engine matched this game: keep this file for this game build
    std::error_code ec; if (ini.empty() || !std::filesystem::exists(ini, ec)) return; const auto saved = MvsSavedIni();
    if (MvsReadFile(saved) == MvsReadFile(ini)) return; std::filesystem::create_directories(saved.parent_path(), ec); std::filesystem::copy_file(ini, saved, std::filesystem::copy_options::overwrite_existing, ec);
}
// Walks, inside the game, the same chain the engine uses to find the two fighters (registry -> map -> round -> player list) and says which step breaks.
// Read-only. The text is shown on the MOVESETS page, written to the moveset log and put in diagnostics.txt, so a failure names the exact step.
static std::string MvsIniVal(const std::string& txt, const char* key) {
    const std::string k = std::string("val:t8-retail_") + key; size_t p = txt.find(k); if (p == std::string::npos) return "";
    p = txt.find('=', p); if (p == std::string::npos) return ""; ++p; while (p < txt.size() && txt[p] == ' ') ++p;
    size_t e = p; while (e < txt.size() && (isxdigit((unsigned char)txt[e]) || txt[e] == 'x' || txt[e] == 'X')) ++e; return txt.substr(p, e - p);
}
static std::string MvsProbePlayers() {
    const std::string ini = MvsReadFile(std::filesystem::path(MvsIniPath()));
    const std::string a = MvsIniVal(ini, "registry_rva"), b = MvsIniVal(ini, "round_key_rva");
    if (a.empty() || b.empty()) return "The engine's address file has no player-lookup entries (registry/round key).";
    const uintptr_t base = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    const uintptr_t regSlot = base + strtoull(a.c_str(), nullptr, 16), keySlot = base + strtoull(b.c_str(), nullptr, 16);
    auto rd = [](uintptr_t addr, void* out, size_t n) { SIZE_T got = 0; return addr >= 0x10000 && ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<LPCVOID>(addr), out, n, &got) && got == n; };
    auto q = [&](uintptr_t addr, uint64_t& v) { return rd(addr, &v, 8); };
    char buf[200]; std::string r = "registry at +" + a + ", round key at +" + b + ". ";
    uint64_t reg = 0, map = 0, head = 0, buckets = 0, mask = 0, round = 0, list = 0, begin = 0, end = 0; uint32_t key = 0;
    if (!q(regSlot, reg) || !reg) return r + "FAILED at step 1: the registry slot is empty or unreadable (the saved registry address is wrong for this game, or no fight is loaded).";
    if (!q(reg + 0x10, map) || !map) return r + "FAILED at step 2: registry+0x10 is empty (no fight loaded, or the layout changed).";
    if (!q(map + 0x100, head) || !q(map + 0x110, buckets) || !q(map + 0x128, mask) || !rd(keySlot, &key, 4)) return r + "FAILED at step 3: the map or the round key is unreadable.";
    if (mask > 0x1fffff || ((mask + 1) & mask)) return r + "FAILED at step 3: the map's size field looks wrong (layout changed).";
    uint64_t first = 0, node = 0; if (!q(buckets + (uint64_t(key) & mask) * 16, first) || !q(buckets + (uint64_t(key) & mask) * 16 + 8, node)) return r + "FAILED at step 4: the map buckets are unreadable.";
    uint64_t found = 0; for (int i = 0; i < 4096 && node != head; ++i) { uint32_t k = 0; if (!node || !rd(node + 0x10, &k, 4)) break; if (k == key) { found = node; break; } if (node == first) break; if (!q(node + 8, node)) break; }
    snprintf(buf, sizeof buf, "round key value %u. ", key); r += buf;
    if (!found) return r + "FAILED at step 4: the current round was not found in the map (the round key address may be wrong, or no round is running).";
    if (!q(found + 0x18, round) || !round || !q(round, list) || !list) return r + "FAILED at step 5: the round has no player list.";
    if (!q(list + 8, begin) || !q(list + 0x10, end) || end < begin || ((end - begin) & 7) || end - begin > 64 * 8) return r + "FAILED at step 5: the player list looks wrong (layout changed).";
    int slots = 0; std::string who;
    for (uint64_t at = begin; at < end; at += 8) { uint64_t entry = 0; if (!q(at, entry) || !entry) continue; uint32_t slot = 99; rd(entry + 0x90 + 4, &slot, 4); uint32_t ch = 0xffff; rd(entry + 0x90 + 0x168, &ch, 4);
        snprintf(buf, sizeof buf, "[slot %u char %u] ", slot, ch); who += buf; if (slot < 4) ++slots; }
    if (slots < 1) return r + "no fighters to look at right now (the player list is empty: you are not in a fight / warm-up at this moment, which is normal) " + who + ".";
    return r + "OK: the engine's chain finds " + std::to_string(slots) + " fighter(s): " + who;
}
static void MvsQuickGreen() {   // the engine file is the one that matched this exact game build last time: show it as matching right away; the engine's own check (a few seconds) confirms it
    const std::wstring ini0 = MvsIniPath(); MvsRestoreSavedIni(ini0); const std::string a0 = MvsReadFile(MvsSavedIni()), b0 = MvsReadFile(ini0);
    if (mvsBuildState.load() == 0 && !a0.empty() && a0 == b0) { { std::lock_guard lock(mvs::sh.m); mvsBuildStamp = AddressLists::GameBuildText(); } mvsBuildState = 2; }
}
static void MvsScanInto(mvs::Ctx& c, const std::wstring& game, const std::wstring& ini, bool say) {
    if (MvsRestoreSavedIni(ini)) c.Say("The engine's addresses for this game build were put back from your saved copy (a reinstall of the mod had brought the older file back).");
    mvs::Json j;
    std::vector<std::wstring> args = {L"scan-addresses-t8"}; if (!game.empty()) args.push_back(game);
    if (!ini.empty() && std::filesystem::exists(ini)) { args.push_back(L"--ini"); args.push_back(ini); }
    mvsBuildState = 1;
    if (!c.Run("reading the game's program file", args, 120000, &j, false).ok) { mvsBuildState = 4; return; }
    const int changes = static_cast<int>(j.Count("changes")), failed = static_cast<int>(j.Count("failed"));
    { std::lock_guard lock(mvs::sh.m); mvsBuildStamp = j.Text("pe_timestamp", "?"); }
    mvsBuildChanges = changes; mvsBuildFailed = failed; mvsBuildState = (changes == 0 && failed == 0) ? 2 : 3;
    if (mvsBuildState == 2) MvsSaveGoodIni(ini);   // kept for this game build
    if (say) c.Say(std::string("Game program stamp ") + j.Text("pe_timestamp", "?") + ": " + std::to_string(changes) + " address(es) changed, " + std::to_string(failed) + " not found. " + (mvsBuildState == 2 ? "The engine matches this game." : "The game was updated since the engine's data was made - use 'Update for this game version'."));
}
static bool MvsOutdatedWarn() {   // the small ! on the MOVESETS button: the game was patched after the movesets were built / the engine no longer matches the game (never for a brand-new user who has built nothing)
    if (!Ex.mvs.warnOld) return false;
    return mvsMadeState == 3 || (mvsBuildState.load() == 3 && mvsMadeState == 2);
}
static void MvsCheckBuildJob(bool manual) {
    const std::wstring game = MvsGameExe(), ini = MvsIniPath();
    if (!MvsStart("Check for a game update", [=](mvs::Ctx& c) { MvsScanInto(c, game, ini, manual); })) mvsBuildState = 0;
}
static void MvsUpdateBuildJob() {
    const std::wstring game = MvsGameExe(), ini = MvsIniPath();
    MvsStart("Update for this game version", [=](mvs::Ctx& c) {
        std::error_code ec;
        if (std::filesystem::exists(ini, ec)) { const std::wstring bak = ini + L".before-update.bak"; if (!std::filesystem::exists(bak, ec)) std::filesystem::copy_file(ini, bak, ec); }
        mvs::Json j;
        std::vector<std::wstring> args = {L"update-addresses-t8"}; if (!game.empty()) args.push_back(game);
        if (std::filesystem::exists(ini, ec)) { args.push_back(L"--ini"); args.push_back(ini); }
        if (!c.Run("updating the engine's addresses", args, 120000, &j).ok) { mvsBuildState = 4; return; }
        c.Say("Addresses written: " + std::to_string(j.Count("updated")) + " changed. Checking again...");
        MvsScanInto(c, game, ini, false);
        mvsBuildUpdated = true;
        if (mvsBuildState == 2) c.Say("Done. The engine now matches your game version. (A copy of the old file is kept as game_addresses.ini.before-update.bak.)");
        else if (mvsBuildState == 3) c.Fail("Some addresses could not be found automatically (" + std::to_string(mvsBuildFailed.load()) + "). This patch changed more than an automatic update can handle; a newer the engine is needed. Swaps may fail until then.");
    });
}

// Big patches: the engine's author publishes a fresh address file. This downloads it (curl.exe ships with Windows 10/11), checks it, keeps a backup, and re-checks the game.
static int MvsIniVersion(const std::string& text) {
    size_t at = 0; while (at < text.size()) {
        size_t e = text.find('\n', at); if (e == std::string::npos) e = text.size();
        std::string ln = text.substr(at, e - at); at = e + 1;
        const size_t k = ln.find("val:global_addr_version"); if (k == std::string::npos) continue;
        const size_t q = ln.find('=', k); if (q == std::string::npos) continue;
        return atoi(ln.c_str() + q + 1);
    }
    return -1;
}
static std::string MvsReadAll(const std::wstring& path) { std::ifstream f{std::filesystem::path(path), std::ios::binary}; std::stringstream ss; ss << f.rdbuf(); return ss.str(); }
static void MvsFetchLatestJob() {
    const std::wstring game = MvsGameExe(), ini = MvsIniPath();
    MvsStart("Get the latest game data", [=](mvs::Ctx& c) {
        wchar_t sysdir[MAX_PATH] = {}; GetSystemDirectoryW(sysdir, MAX_PATH);
        const std::wstring curl = (std::filesystem::path(sysdir) / L"curl.exe").wstring(), tmp = ini + L".download";
        std::error_code ec; std::filesystem::remove(tmp, ec);
        c.Status("downloading");
        const mvs::Outcome o = mvs::RunProcess(curl, {L"-fsSL", L"--max-time", L"60", L"-o", tmp, L"https://raw.githubusercontent.com/Kiloutre/TKMovesets/master/TKMovesets2/Resources/game_addresses.ini"}, 90000, std::wstring(), mvs::sh.cancel);
        gfx::LogLine(mvs::logMvs, "fetch latest game data: started=%d code=%lu text='%s'", o.started, static_cast<unsigned long>(o.code), o.text.substr(0, 200).c_str());
        if (!o.started || o.code != 0) { c.Fail("Could not download the latest game data. Check your internet connection (or a firewall), then try again."); return; }
        const std::string fresh = MvsReadAll(tmp);
        if (fresh.size() < 20000 || MvsIniVersion(fresh) < 0 || fresh.find("t8-retail") == std::string::npos) { std::filesystem::remove(tmp, ec); c.Fail("The downloaded file does not look right, so it was not used."); return; }
        const int have = MvsIniVersion(MvsReadAll(ini)), got = MvsIniVersion(fresh);
        if (got <= have) { std::filesystem::remove(tmp, ec); c.Say("Your game data is already the newest available (version " + std::to_string(have) + "). Checking your game against it..."); MvsScanInto(c, game, ini, true); return; }
        const std::wstring bak = ini + L".before-download.bak"; if (!std::filesystem::exists(bak, ec)) std::filesystem::copy_file(ini, bak, ec);
        std::filesystem::rename(tmp, ini, ec);
        if (ec) { std::filesystem::copy_file(tmp, ini, std::filesystem::copy_options::overwrite_existing, ec); std::filesystem::remove(tmp); }
        if (ec) { c.Fail("The new game data could not be saved (" + ec.message() + ")."); return; }
        c.Say("New game data installed (version " + std::to_string(have) + " -> " + std::to_string(got) + "). Checking your game against it...");
        MvsScanInto(c, game, ini, true);
        if (mvsBuildState == 3) c.Say("The game still differs: press 'Update for this game version' to let the engine re-find the rest.");
    });
}

// ---------------------------------------------------------------- status line at the top of the page (job progress, result, details)
static void DrawMvsStatus() {
    ImGui::PushID("mvsstatus");
    const ImVec4 green(0.45f, 0.9f, 0.55f, 1), red(1, 0.45f, 0.4f, 1), amber(1, 0.8f, 0.3f, 1);
    if (!MvsExeOk()) {
        ImGui::TextColored(red, "The moveset engine  was not found. The MovesetEngine folder that comes with the mod is missing.");
        ImGui::SameLine(); if (ImGui::SmallButton("Help")) mvsGoSetup = true;
        Tip("Opens the Setup & help tab. Normally nothing is needed: reinstall the mod package so its MovesetEngine folder is back, or pick your own copy there.");
    } else {
        ImGui::TextColored(green, mvsUsingBundled ? "Moveset engine ready (included with the mod)." : "Moveset engine ready (your own copy)."); ImGui::SameLine(); ImGui::TextDisabled("(%s)", mvs::FileOf(mvsEffExe).c_str());
    }
    if (MvsExeOk()) {
        const int bs = mvsBuildState.load();
        if (bs == 3) {
            ImGui::TextColored(amber, "Tekken 8 has been updated: the engine's data is out of date for your game version (%d address(es) changed, %d not found).", mvsBuildChanges.load(), mvsBuildFailed.load());
            ImGui::BeginDisabled(MvsBusy());
            if (ImGui::Button("Update for this game version")) MvsUpdateBuildJob();
            ImGui::EndDisabled();
            Tip("Searches your installed Tekken 8 program file for the places the engine needs and saves the new ones into the engine's own game_addresses.ini (the old file is kept as a .bak copy). It only reads the game file; nothing in the game or this mod is changed. Takes a few seconds.");
            ImGui::SameLine(); ImGui::BeginDisabled(MvsBusy());
            if (ImGui::Button("Get the latest game data (online)")) MvsFetchLatestJob();
            ImGui::EndDisabled();
            Tip("For bigger patches: downloads the newest game data published by the engine's author, checks it, keeps a backup, then checks your game again. Needs internet. If no newer data exists yet, nothing changes.");
        } else if (bs == 2) {
            std::string st; { std::lock_guard lock(mvs::sh.m); st = mvsBuildStamp; }
            ImGui::TextColored(green, mvsBuildUpdated.load() ? "Updated: the engine now matches your game version." : "The engine matches your game version."); ImGui::SameLine(); ImGui::TextDisabled("(game stamp %s)", st.c_str());
        } else if (bs == 4) ImGui::TextColored(amber, "Could not check the game version (see Details / the MOVESET log).");
        else if (bs == 1) ImGui::TextDisabled("Checking whether the game was updated...");
        ImGui::SameLine(); ImGui::BeginDisabled(MvsBusy());
        if (ImGui::SmallButton("Check for a game update")) MvsCheckBuildJob(true);
        ImGui::EndDisabled();
        if (ImGui::Button("Test: can the engine find the fighters?")) { static std::string probeText; probeText = MvsProbePlayers(); gfx::LogLine(mvs::logMvs, "engine-probe: %s", probeText.c_str()); mvsProbeShown = probeText; }
        Tip("Looks, inside the game, at the same places the moveset engine looks at to find Player 1 and Player 2, and tells you which step fails. Start a practice or a match first. Changes nothing.");
        if (!mvsProbeShown.empty()) { ImGui::TextWrapped("%s", mvsProbeShown.c_str()); }
        Tip("Reads your installed Tekken 8 program file and compares it with what the engine knows. If the game got a patch, an 'Update for this game version' button appears. Nothing is changed by checking.");
        { const char* cw[] = {"When the game starts (a few seconds after the overlay has loaded)", "The first time I open the overlay (F1 or my key), in any chapter", "Only when I open this chapter"}; ImGui::SetNextItemWidth(ImGui::GetFontSize() * 28); if (ImGui::Combo("Check for a game update (and build, if ticked below)##mvscw", &Ex.mvs.checkWhen, cw, 3)) SaveAllSettings(); }
        Tip("Default: when the game starts. Waits about 15 seconds after the overlay loaded so nothing slows the game's start-up, then checks whether a game patch outdated the engine or your built movesets (and builds, if 'Build all movesets when the game starts' is ticked). The check only reads files. Choose 'only when I open this chapter' for the old behaviour.");
        if (ImGui::Checkbox("Show a small ! on the MOVESETS button when the build is out of date##mvswarn", &Ex.mvs.warnOld)) SaveAllSettings();
        Tip("Default ON. After a game patch a small amber ! appears on the MOVESETS button (hover for what to do). Never shown if you have not built any movesets yet.");
        if (mvsBuildState.load() == 4) { ImGui::SameLine(); ImGui::BeginDisabled(MvsBusy()); if (ImGui::SmallButton("Get the latest game data (online)##b")) MvsFetchLatestJob(); ImGui::EndDisabled(); }
    }
    if (MvsBusy()) {
        std::string title, status; uint64_t t0 = 0; { std::lock_guard lock(mvs::sh.m); title = mvs::sh.title; status = mvs::sh.status; t0 = mvs::sh.startedAt; }
        ImGui::TextColored(amber, "Working: %s%s%s  (%llu s)", title.c_str(), status.empty() ? "" : " - ", status.c_str(), static_cast<unsigned long long>((GetTickCount64() - t0) / 1000));
        ImGui::SameLine(); if (ImGui::SmallButton("Cancel")) mvs::sh.cancel = true;
        Tip("Stops the job: the the engine process doing it is ended. Anything already written stays.");
    } else {
        std::string res; bool ok = true; { std::lock_guard lock(mvs::sh.m); res = mvs::sh.result; ok = mvs::sh.resultOk; }
        if (!res.empty()) {
            ImGui::PushStyleColor(ImGuiCol_Text, ok ? green : red); ImGui::PushTextWrapPos(0.0f); ImGui::TextUnformatted(res.c_str()); ImGui::PopTextWrapPos(); ImGui::PopStyleColor();
            if (!ok) { const std::string h = mvs::HintFor(res); if (!h.empty()) { ImGui::PushTextWrapPos(0.0f); ImGui::TextColored(amber, "%s", h.c_str()); ImGui::PopTextWrapPos(); } }
            static std::vector<char> buf; static unsigned bufSerial = ~0u;
            if (ImGui::TreeNode("Details: what the engine said")) {
                const unsigned sr = mvs::sh.serial.load();
                if (bufSerial != sr) { bufSerial = sr; std::string d; { std::lock_guard lock(mvs::sh.m); d = mvs::sh.details; } buf.assign(d.begin(), d.end()); buf.push_back('\0'); }
                ImGui::InputTextMultiline("##mvsdetails", buf.data(), buf.size(), ImVec2(-1, ImGui::GetTextLineHeight() * 9), ImGuiInputTextFlags_ReadOnly);
                if (ImGui::SmallButton("Copy all")) ImGui::SetClipboardText(buf.data());
                Tip("Copies the text above to the clipboard, so you can paste it to me.");
                ImGui::SameLine(); if (ImGui::SmallButton("Clear message")) { std::lock_guard lock(mvs::sh.m); mvs::sh.result.clear(); }
                ImGui::TreePop();
            }
        }
    }
    ImGui::PopID();
}

// ---------------------------------------------------------------- tab: Library & swap
static void DrawMvsPlayers() {
    if (!ImGui::CollapsingHeader("PLAYERS IN THE GAME RIGHT NOW", ImGuiTreeNodeFlags_DefaultOpen)) return;
    for (int s = 0; s < 2; ++s) {
        mvs::PlayerInfo p; { std::lock_guard lock(mvs::playersMutex); p = mvs::players[s]; }
        std::string line;
        if (!p.known) line = "not read yet";
        else if (!p.ok) line = "not available (" + mvs::Flat(p.error.empty() ? "no answer" : p.error, 70) + ")";
        else { const std::string nm = mvs::NameOfPlayerId(p.chara); char b[160]; snprintf(b, sizeof b, "%s (character number %lld), %lld moves", nm.empty() ? "unknown character" : nm.c_str(), p.chara, p.moves); line = b;
               long long mid; std::string mtext; { std::lock_guard<std::mutex> lk(mvsNowMx); mid = mvsNowManualId[s]; mtext = mvsNowManualText[s]; }   // a moveset put on by hand (Library apply) wins over what the changer noted
               const std::string used = mid != -2 ? std::string() : mvsOnApplied[s];   // what the changer has put on this fighter (kept by the changer already: nothing is read here)
               if (mid != -2) { if (mid != p.chara) line += ", but using the moves of " + (mid >= 0 ? MvsCharText(mid) : mtext); }
               else if (!used.empty() && used != "@own") {
                   std::string base = used; const size_t br = base.find(" ("); if (br != std::string::npos) base = base.substr(0, br); std::string lab = used;
                   for (long long id = 0; id < 120; ++id) if (mvs::NameOfPlayerId(id) == base) { lab = used + " (" + std::to_string(id) + ")"; break; }
                   const bool online = MvsOnlineNow() && MvsOnlineAgreed(); const int me = VoiceChat::localPlayerSlot.load();
                   const bool moku = online ? (me == s ? MvsOnlMode() == 1 : (MvsPeerNow().flags & kNetIsMoku) != 0) : MvsOffMode(s) == 1;
                   line += ", but using the moves of " + lab + (moku ? " (Mokujin mode)" : ""); } }
        ImGui::Text("Player %d (%s):", s + 1, s == 0 ? "left side" : "right side"); ImGui::SameLine(); ImGui::TextColored(p.ok ? ImVec4(0.45f, 0.9f, 0.55f, 1) : ImVec4(0.7f, 0.7f, 0.7f, 1), "%s", line.c_str());
    }
    ImGui::BeginDisabled(!MvsExeOk() || MvsBusy());
    if (ImGui::Button("Read the players now")) MvsReadPlayersJob();
    ImGui::EndDisabled();
    Tip("Asks the engine which two characters are on screen. Do this in a practice or versus fight (both fighters visible). It only reads; nothing is changed.\nIt also runs by itself after every swap.");
    ImGui::SameLine(); ImGui::BeginDisabled(!MvsExeOk() || MvsBusy());
    if (ImGui::SmallButton("Save P1's moveset")) MvsSaveSlotJob(0);
    Tip("Saves the moveset Player 1 has right now into your library (the time is in the name). Only reads the game. Uses the animation choice on the Get movesets tab.");
    ImGui::SameLine(); if (ImGui::SmallButton("Save P2's moveset")) MvsSaveSlotJob(1);
    Tip("The same for Player 2.");
    ImGui::EndDisabled();
}
static bool MvsRecycle(const std::wstring& p);
// ---- how much room the library takes (and how much is left on the drive)
struct MvsStore { unsigned long long lib = 0, old = 0, freeB = 0; int files = 0, oldFiles = 0; uint64_t at = 0; std::wstring dir; };
static const MvsStore& MvsStorage() {
    static MvsStore st; const std::wstring dir = MvsLibDir(); const uint64_t now = GetTickCount64();
    if (st.dir != dir || now - st.at > 4000) {
        st = MvsStore(); st.dir = dir; st.at = now; std::error_code ec;
        for (const auto& e : std::filesystem::directory_iterator(std::filesystem::path(dir), std::filesystem::directory_options::skip_permission_denied, ec)) { std::error_code e2; if (!e.is_regular_file(e2)) continue; if (_wcsicmp(e.path().extension().wstring().c_str(), L".tkmvst") != 0) continue; const auto sz = e.file_size(e2); if (!e2) { st.lib += sz; ++st.files; } }
        const auto oldDir = std::filesystem::path(dir) / L"_old";
        for (const auto& e : std::filesystem::recursive_directory_iterator(oldDir, std::filesystem::directory_options::skip_permission_denied, ec)) { std::error_code e2; if (!e.is_regular_file(e2)) continue; const auto sz = e.file_size(e2); if (!e2) { st.old += sz; ++st.oldFiles; } }
        ULARGE_INTEGER av{}, tot{}, fr{}; std::filesystem::path probe(dir); for (int guard = 0; guard < 64 && !probe.empty() && !std::filesystem::exists(probe, ec); ++guard) { auto up = probe.parent_path(); if (up == probe) { probe.clear(); break; } probe = up; }
        if (!probe.empty() && GetDiskFreeSpaceExW(probe.wstring().c_str(), &av, &tot, &fr)) st.freeB = av.QuadPart;
    }
    return st;
}
static void DrawMvsStorage(bool showOld) {   // "the library uses X, Y is free" (+ the _old folder)
    const MvsStore& st = MvsStorage(); const bool low = st.freeB > 0 && st.freeB < 5ull * 1073741824ull;
    ImGui::TextDisabled("Library size: %s in %d file(s).", MvsSizeText(static_cast<long long>(st.lib)).c_str(), st.files); ImGui::SameLine();
    if (st.freeB) { if (low) ImGui::TextColored(ImVec4(1, 0.8f, 0.3f, 1), "Only %s free on this drive.", MvsSizeText(static_cast<long long>(st.freeB)).c_str()); else ImGui::TextDisabled("%s free on this drive.", MvsSizeText(static_cast<long long>(st.freeB)).c_str()); }
    Tip("The total size of the moveset files in your library folder, and the free room on the drive the folder is on. A full set of all characters is large; the 'File size' choice makes the files smaller.");
    if (showOld && st.old > 0) {
        ImGui::TextDisabled("Older built files (the _old folder): %s in %d file(s).", MvsSizeText(static_cast<long long>(st.old)).c_str(), st.oldFiles);
        Tip("When you press 'Rebuild everything' the old built files are moved here instead of being deleted. You can look at them, or free the space with the button.");
        const std::wstring oldDir = (std::filesystem::path(MvsLibDir()) / L"_old").wstring();
        ImGui::SameLine(); if (ImGui::SmallButton("Open##mvsold")) ShellExecuteW(nullptr, L"open", oldDir.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
        Tip("Opens the _old folder.");
        static uint64_t armed = 0; ImGui::SameLine(); ImGui::BeginDisabled(MvsBusy());
        if (ImGui::SmallButton(GetTickCount64() - armed < 5000 ? "Click again to confirm##mvsold2" : "Free this space...##mvsold2")) { if (GetTickCount64() - armed < 5000) { MvsRecycle(oldDir); armed = 0; mvsLibForce = true; } else armed = GetTickCount64(); }
        ImGui::EndDisabled();
        Tip("Moves the whole _old folder to the Recycle Bin (press twice to confirm).");
    }
}
// ---- duplicate files: exact copies, found by comparing the files themselves
static void MvsDupScanJob() {
    const std::vector<mvs::Entry> files = mvsLib;
    MvsStart("Look for duplicate moveset files", [=](mvs::Ctx& c) {
        std::map<long long, std::vector<size_t>> bySize; for (size_t i = 0; i < files.size(); ++i) if (files[i].size > 0) bySize[files[i].size].push_back(i);
        size_t total = 0; for (const auto& kv : bySize) if (kv.second.size() > 1) total += kv.second.size();
        std::map<std::tuple<long long, uint64_t, uint64_t>, std::vector<size_t>> byHash; size_t done = 0;
        for (const auto& kv : bySize) {
            if (kv.second.size() < 2) continue;
            for (const size_t i : kv.second) {
                if (c.Cancelled()) { c.Fail("Cancelled."); return; }
                c.Status("comparing " + std::to_string(++done) + " of " + std::to_string(total) + ": " + files[i].label);
                uint64_t h1 = 0, h2 = 0; if (!mvs::HashFile(files[i].path, mvs::sh.cancel, h1, h2)) { if (c.Cancelled()) { c.Fail("Cancelled."); return; } continue; }
                byHash[{kv.first, h1, h2}].push_back(i);
            }
        }
        const auto score = [](const std::string& l) { int pen = 0; if (l.find(" (copy") != std::string::npos) pen += 2; if (!l.empty() && l.back() == ')') { const size_t o = l.rfind(" ("); if (o != std::string::npos && o + 2 < l.size() && std::isdigit(static_cast<unsigned char>(l[o + 2]))) pen += 1; } return pen; };
        std::vector<MvsDupGroup> groups;
        for (const auto& kv : byHash) {
            if (kv.second.size() < 2) continue;
            std::vector<size_t> idx = kv.second;
            std::sort(idx.begin(), idx.end(), [&](size_t a, size_t b) { const int sa = score(files[a].label), sb = score(files[b].label); if (sa != sb) return sa < sb; if (files[a].label.size() != files[b].label.size()) return files[a].label.size() < files[b].label.size(); return files[a].path < files[b].path; });   // the first one is the one kept
            MvsDupGroup g; for (size_t k = 0; k < idx.size(); ++k) { MvsDupItem it; it.path = files[idx[k]].path; it.label = files[idx[k]].label; it.size = files[idx[k]].size; it.del = k > 0; g.items.push_back(std::move(it)); }
            groups.push_back(std::move(g));
        }
        std::sort(groups.begin(), groups.end(), [](const MvsDupGroup& a, const MvsDupGroup& b) { return mvs::Lower(a.items[0].label) < mvs::Lower(b.items[0].label); });
        const size_t n = groups.size(); { std::lock_guard lock(mvsDupMutex); mvsDupGroups = std::move(groups); }
        if (n == 0) c.Say("No duplicates found: every file in the library is different."); else { c.Say(std::to_string(n) + " group(s) of identical files found. Check the list in the window that opens."); mvsDupReady = true; }
    });
}
static void DrawMvsDupDialog() {   // a window of its own (closes with Esc, with the overlay key, or with the buttons)
    if (mvsDupReady.exchange(false)) { mvsDupOpen = true; mvsDupSeen = false; }
    if (!mvsDupOpen) return;
    mvsDupSeen = true; mvsDupLastFrame = ImGui::GetFrameCount();
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    bool keep = true;
    if (ImGui::Begin("Duplicate movesets##mvsdup", &keep, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings)) {
        std::lock_guard lock(mvsDupMutex);
        int groups = static_cast<int>(mvsDupGroups.size()), sel = 0; long long freed = 0; for (const auto& g : mvsDupGroups) for (const auto& it : g.items) if (it.del) { ++sel; freed += it.size; }
        ImGui::PushTextWrapPos(ImGui::GetFontSize() * 36.0f);
        ImGui::TextWrapped("These files are exact copies of each other (byte for byte). In every group the first file is kept; the ticked ones go to the Recycle Bin, so you can bring them back. Untick any you want to keep.");
        ImGui::PopTextWrapPos();
        ImGui::Text("%d group(s). %d file(s) selected, %s would be freed.", groups, sel, MvsSizeText(freed).c_str());
        ImGui::BeginChild("##mvsduplist", ImVec2(ImGui::GetFontSize() * 36.0f, ImGui::GetTextLineHeightWithSpacing() * 14.0f), true);
        for (int gi = 0; gi < groups; ++gi) {
            auto& g = mvsDupGroups[gi]; ImGui::PushID(gi);
            ImGui::SetNextItemOpen(gi < 5, ImGuiCond_Appearing);   // the first five groups are open, the rest are folded
            char t[160]; snprintf(t, sizeof t, "%s  (%d identical files, %s each)###g", g.items[0].label.c_str(), static_cast<int>(g.items.size()), MvsSizeText(g.items[0].size).c_str());
            if (ImGui::TreeNode(t)) {
                for (size_t k = 0; k < g.items.size(); ++k) {
                    ImGui::PushID(static_cast<int>(k));
                    if (k == 0) ImGui::TextDisabled("keep   %s", g.items[k].label.c_str()); else { ImGui::Checkbox("##del", &g.items[k].del); ImGui::SameLine(); ImGui::TextUnformatted(g.items[k].label.c_str()); }
                    if (ImGui::IsItemHovered()) TipShow("%s", Utf8(g.items[k].path).c_str());
                    ImGui::PopID();
                }
                ImGui::TreePop();
            }
            ImGui::PopID();
        }
        ImGui::EndChild();
        if (groups > 5) ImGui::TextDisabled("Groups after the first five are folded: click one to look inside.");
        ImGui::BeginDisabled(sel == 0);
        char b[80]; snprintf(b, sizeof b, "Move %d file(s) to the Recycle Bin", sel);
        if (ImGui::Button(b)) {
            std::wstring from; for (const auto& g : mvsDupGroups) for (const auto& it : g.items) if (it.del) { std::error_code ec; if (std::filesystem::exists(it.path, ec)) { from += it.path; from.push_back(L'\0'); } }
            if (!from.empty()) { from.push_back(L'\0'); SHFILEOPSTRUCTW op{}; op.wFunc = FO_DELETE; op.pFrom = from.c_str(); op.fFlags = FOF_ALLOWUNDO | FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI; SHFileOperationW(&op); }
            mvsLibForce = true; mvsSel.clear(); keep = false; Notify("MOVESETS", (std::to_string(sel) + " duplicate file(s) moved to the Recycle Bin.").c_str(), 4.0);
        }
        Tip("Moves the ticked files to the Recycle Bin. The kept file of every group stays.");
        ImGui::EndDisabled();
        ImGui::SameLine(); if (ImGui::Button("Cancel")) keep = false;
        ImGui::SameLine(); ImGui::TextDisabled("(Esc also closes this)");
        if (ImGui::IsKeyPressed(ImGuiKey_Escape, false)) keep = false;
    }
    ImGui::End();
    if (!keep) { mvsDupOpen = false; std::lock_guard lock(mvsDupMutex); mvsDupGroups.clear(); }
}
// ---- commands on one library file (right-click menu and the buttons under the list)
static std::wstring mvsActPath; static std::string mvsActLabel; static bool mvsOpenRename = false, mvsOpenDelete = false; static char mvsRenameBuf[200]; static std::string mvsActMsg;
static void MvsReveal(const std::wstring& p) { const std::wstring a = L"/select,\"" + p + L"\""; ShellExecuteW(nullptr, L"open", L"explorer.exe", a.c_str(), nullptr, SW_SHOWNORMAL); }
static bool MvsRecycle(const std::wstring& p) {   // to the Recycle Bin, so it can be brought back
    std::wstring from = p; from.push_back(L'\0'); SHFILEOPSTRUCTW op{}; op.wFunc = FO_DELETE; op.pFrom = from.c_str(); op.fFlags = FOF_ALLOWUNDO | FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI;
    return SHFileOperationW(&op) == 0 && !op.fAnyOperationsAborted;
}
static void MvsDuplicateJob(const std::wstring& src) {
    const std::wstring lib = MvsLibDir();
    MvsStart("Duplicate a moveset", [=](mvs::Ctx& c) {
        std::error_code ec; const std::filesystem::path s(src); const auto dst = mvs::UniquePath(std::filesystem::path(src).parent_path(), s.stem().wstring() + L" (copy)", L".tkmvst");
        c.Status("copying"); std::filesystem::copy_file(s, dst, ec);
        if (ec) c.Fail("The file could not be copied: " + ec.message()); else c.Say("Made a copy: " + mvs::U8(dst.filename().wstring()));
    });
}
static void MvsValidateOneJob(const std::wstring& f) {
    MvsStart("Check a moveset file", [=](mvs::Ctx& c) { mvs::Json j; const mvs::Outcome o = c.Run("checking the file", {L"validate", f}, 180000, &j); if (o.ok) c.Say("The file passed the checks."); });
}
static void MvsOpenOps(const mvs::Entry& e, int what) { mvsActPath = e.path; mvsActLabel = e.label; mvsActMsg.clear(); if (what == 1) { std::string stem = Utf8(std::filesystem::path(e.path).stem().wstring()); snprintf(mvsRenameBuf, sizeof mvsRenameBuf, "%s", stem.c_str()); mvsOpenRename = true; } else mvsOpenDelete = true; }
static void MvsFileMenu(const mvs::Entry& e) {   // the same list in the right-click menu and (for the main ones) as buttons under the list
    MvsCfg& m = Ex.mvs; const bool idle = !MvsBusy(); const bool canApply = idle && MvsExeOk() && m.ack && mvs::GameCanApply(e.game);
    ImGui::TextDisabled("%s", e.label.c_str()); ImGui::Separator();
    if (ImGui::MenuItem("Apply to Player 1", nullptr, false, canApply)) MvsApplyJob(e.path, e.label, 0);
    if (ImGui::MenuItem("Apply to Player 2", nullptr, false, canApply)) MvsApplyJob(e.path, e.label, 1);
    if (ImGui::MenuItem("Apply to both", nullptr, false, canApply)) MvsApplyJob(e.path, e.label, 2);
    if (!canApply && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) TipShow(!mvs::GameCanApply(e.game) ? "Files for this game cannot be put on a Tekken 8 fighter (only Tekken 8 and Tekken 7 files can)." : "Tick the practice-only box under the list first.");
    ImGui::Separator();
    if (ImGui::MenuItem("Duplicate", nullptr, false, idle)) MvsDuplicateJob(e.path);
    if (ImGui::MenuItem("Rename...", nullptr, false, idle)) MvsOpenOps(e, 1);
    if (ImGui::MenuItem("Delete...", nullptr, false, idle)) MvsOpenOps(e, 2);
    ImGui::Separator();
    if (ImGui::BeginMenu("Convert to a motbin folder (uses the running game)", idle && mvs::GameCanApply(e.game) && e.game == "T8" && !MvsOnlineNow())) {
        if (ImGui::MenuItem("With Player 1's fighter")) ConvTkToMot(e, 0);
        if (ImGui::MenuItem("With Player 2's fighter")) ConvTkToMot(e, 1);
        ImGui::TextDisabled("Offline Practice, same character only."); ImGui::EndMenu(); }
    if (ImGui::MenuItem("What's inside...")) ContOpenFileWindow(e);
    if (ImGui::MenuItem("Show in folder")) MvsReveal(e.path);
    if (ImGui::MenuItem("Copy name")) ImGui::SetClipboardText(e.label.c_str());
    if (ImGui::MenuItem("Copy file path")) ImGui::SetClipboardText(Utf8(e.path).c_str());
    if (ImGui::MenuItem("Check this file", nullptr, false, idle && MvsExeOk())) MvsValidateOneJob(e.path);
}
static void DrawMvsFileDialogs() {   // rename and delete questions (modal)
    if (mvsOpenRename) { ImGui::OpenPopup("Rename a moveset##mvs"); mvsOpenRename = false; }
    if (mvsOpenDelete) { ImGui::OpenPopup("Delete a moveset##mvs"); mvsOpenDelete = false; }
    if (ImGui::BeginPopupModal("Rename a moveset##mvs", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextUnformatted("New file name (without .tkmvst):"); ImGui::SetNextItemWidth(460.0f); ImGui::InputText("##mvsrn", mvsRenameBuf, sizeof mvsRenameBuf);
        Tip("Keep the start of the name (T8_, T7_, ...): the mod uses it to know which game the file is for.");
        if (!mvsActMsg.empty()) ImGui::TextColored(ImVec4(1, 0.8f, 0.3f, 1), "%s", mvsActMsg.c_str());
        if (ImGui::Button("Rename")) {
            std::wstring nw = mvs::SafeName(WidenUtf8(mvsRenameBuf)); while (!nw.empty() && (nw.back() == L' ' || nw.back() == L'.')) nw.pop_back();
            const std::filesystem::path src(mvsActPath), dst = src.parent_path() / (nw + L".tkmvst"); std::error_code ec;
            if (nw.empty()) mvsActMsg = "The name is empty.";
            else if (dst == src) ImGui::CloseCurrentPopup();
            else if (std::filesystem::exists(dst, ec)) mvsActMsg = "A file with that name already exists.";
            else { std::filesystem::rename(src, dst, ec); if (ec) mvsActMsg = "Could not rename: " + ec.message(); else {
                { std::lock_guard lock(mvs::checkedMutex); const std::string o = mvs::Lower(Utf8(src.filename().wstring())), n = mvs::Lower(Utf8(dst.filename().wstring())); const auto it = mvs::checked.find(o); if (it != mvs::checked.end()) { mvs::checked[n] = it->second; mvs::checked.erase(o); } }
                mvsSel = dst.wstring(); mvsLibForce = true; ImGui::CloseCurrentPopup(); } }
        }
        ImGui::SameLine(); if (ImGui::Button("Cancel")) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
    if (ImGui::BeginPopupModal("Delete a moveset##mvs", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("Delete '%s'?", mvsActLabel.c_str()); ImGui::TextDisabled("It goes to the Recycle Bin, so you can bring it back from there.");
        if (!mvsActMsg.empty()) ImGui::TextColored(ImVec4(1, 0.8f, 0.3f, 1), "%s", mvsActMsg.c_str());
        if (ImGui::Button("Move to the Recycle Bin")) { if (MvsRecycle(mvsActPath)) { if (mvsSel == mvsActPath) mvsSel.clear(); mvsLibForce = true; ImGui::CloseCurrentPopup(); } else mvsActMsg = "Could not delete it (is it in use?)."; }
        ImGui::SameLine(); if (ImGui::Button("Cancel##del")) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
}
static const char* MvsSourceOf(const mvs::Entry& e) {   // where a file came from, read from its name: built from the game's files, saved from a running game, converted, a copy, or edited
    const std::string l = mvs::Lower(e.label);
    if (l.find("(saved") != std::string::npos) return "saved";
    if (l.find("(converted") != std::string::npos) return "converted";
    if (l.find("(copy") != std::string::npos) return "copy";
    if (l.find("(settings") != std::string::npos) return "edited";
    for (const auto& f : mvs::roster) if (l == mvs::Lower(f.name) && e.game == "T8") return "built";
    return "";
}
static int MvsSourceRank(const char* s) { const std::string t = s; return t == "built" ? 0 : t == "saved" ? 1 : t == "converted" ? 2 : t == "copy" ? 3 : t == "edited" ? 4 : 5; }
static ImVec4 MvsSourceColor(const char* s) {
    switch (MvsSourceRank(s)) { case 0: return ImVec4(0.45f, 0.9f, 0.55f, 1); case 1: return ImVec4(1.0f, 0.8f, 0.3f, 1); case 2: return ImVec4(0.75f, 0.55f, 1.0f, 1); case 3: return ImVec4(0.6f, 0.75f, 0.9f, 1); case 4: return ImVec4(1.0f, 0.6f, 0.35f, 1); default: return ImVec4(0.6f, 0.6f, 0.6f, 1); }
}
static std::string MvsBaseName(const std::string& label) { const size_t p = label.find(" ("); return p == std::string::npos ? label : label.substr(0, p); }
static std::string MvsTimeText(long long ticks) {   // a file's last-changed time as "2026-12-15 01:45" (local time, like the Windows file list)
    if (ticks <= 0) return "-";
    try { const std::filesystem::file_time_type ft{std::filesystem::file_time_type::duration(ticks)}; const std::time_t t = std::chrono::system_clock::to_time_t(std::chrono::clock_cast<std::chrono::system_clock>(ft)); std::tm tmv{}; if (localtime_s(&tmv, &t) != 0) return "-"; char b[32]; strftime(b, sizeof b, "%Y-%m-%d %H:%M", &tmv); return b; } catch (...) { return "-"; }
}
static const char* const kMvsSrcNames[6] = {"Built from the game", "Saved from a game", "Converted", "Copies", "Edited", "Other (no tag)"};
static void DrawMvsSourceFilter() {
    MvsCfg& m = Ex.mvs; char cur[64]; if (m.srcMask == 63) snprintf(cur, sizeof cur, "All kinds"); else { int n = 0; for (int i = 0; i < 6; ++i) if (m.srcMask & (1 << i)) ++n; snprintf(cur, sizeof cur, "%d of 6 kinds", n); }
    ImGui::SetNextItemWidth(130.0f);
    if (ImGui::BeginCombo("##mvssrc", cur)) {
        for (int i = 0; i < 6; ++i) { bool on = (m.srcMask >> i) & 1; ImGui::PushStyleColor(ImGuiCol_Text, MvsSourceColor(i == 0 ? "built" : i == 1 ? "saved" : i == 2 ? "converted" : i == 3 ? "copy" : i == 4 ? "edited" : "")); if (ImGui::Checkbox(kMvsSrcNames[i], &on)) { m.srcMask = on ? (m.srcMask | (1 << i)) : (m.srcMask & ~(1 << i)); SaveAllSettings(); } ImGui::PopStyleColor(); }
        ImGui::Separator(); if (ImGui::SmallButton("Show all")) { m.srcMask = 63; SaveAllSettings(); }
        ImGui::SameLine(); if (ImGui::SmallButton("Only my own (saved, converted, copies, edited)")) { m.srcMask = 2 | 4 | 8 | 16; SaveAllSettings(); }
        ImGui::EndCombo();
    }
    Tip("Which kinds of file to show. Tick several to combine, for example 'Saved' + 'Edited' to see only what you made. It works together with the search box and the game filter.\n- Built from the game: made from the game's own files.\n- Saved from a game: taken from a fighter in a running game.\n- Converted: changed from an older game.\n- Copies: made with Duplicate.\n- Edited: changed with the import settings.\n- Other: files whose name has no tag.");
}
static const char* MvsGameShort(const std::string& k) { if (k == "TTT2") return "Tag 2"; if (k == "TTT") return "Tag"; if (k == "TREV") return "Revolution"; if (k == "OTHER") return "Other game"; static std::string s; s = mvs::GameNameOfKey(k); return s.c_str(); }
static bool MvsGameShown(const mvs::Entry& e) { const std::string& g = Ex.mvs.game; if (g.empty()) return true; if (g == "CAN") return mvs::GameCanApply(e.game); return e.game == g; }
static void DrawMvsGameFilter() {
    MvsCfg& m = Ex.mvs; std::map<std::string, int> n; for (const auto& e : mvsLib) ++n[e.game];
    int can = 0; for (const auto& e : mvsLib) if (mvs::GameCanApply(e.game)) ++can;
    char cur[96]; if (m.game.empty()) snprintf(cur, sizeof cur, "All games (%d)", static_cast<int>(mvsLib.size())); else if (m.game == "CAN") snprintf(cur, sizeof cur, "Can be applied now (%d)", can);
    else snprintf(cur, sizeof cur, "%s (%d)", m.game == "OTHER" ? "Other games" : mvs::GameNameOfKey(m.game), n.count(m.game) ? n[m.game] : 0);
    ImGui::SetNextItemWidth(240.0f);
    if (ImGui::BeginCombo("##mvsgame", cur)) {
        char b[96];
        snprintf(b, sizeof b, "All games (%d)", static_cast<int>(mvsLib.size())); if (ImGui::Selectable(b, m.game.empty())) { m.game.clear(); SaveAllSettings(); }
        snprintf(b, sizeof b, "Can be applied now: Tekken 8 and 7 (%d)", can); if (ImGui::Selectable(b, m.game == "CAN")) { m.game = "CAN"; SaveAllSettings(); }
        ImGui::Separator();
        for (const auto& g : mvs::kGames) { snprintf(b, sizeof b, "%s (%d)", g.name, n.count(g.key) ? n[g.key] : 0); if (ImGui::Selectable(b, m.game == g.key)) { m.game = g.key; SaveAllSettings(); } }
        snprintf(b, sizeof b, "Other games, not Tekken (%d)", n.count("OTHER") ? n["OTHER"] : 0); if (ImGui::Selectable(b, m.game == "OTHER")) { m.game = "OTHER"; SaveAllSettings(); }
        ImGui::EndCombo();
    }
    Tip("Which game's movesets to show. 'Can be applied now' shows the ones that work in Tekken 8 (Tekken 8 files, and Tekken 7 files which are converted on the way). Files for other Tekken games or other games can be kept here, but only Tekken 8 and 7 files can be put on a fighter for now. The game is read from the start of the file name (T8_, T7_, TTT2_, T6_ ...).");
}
// ------------------------------------------------------------------ OTHER FORMATS tab (v0.68_131): movesets kept as a folder with moveset.motbin / .anmbin / .mvl / .stllstb / moveset.ini
// This tab only FINDS and LISTS them (reads moveset.ini, file sizes and the first bytes of moveset.motbin). It never changes them and never touches the game.
struct OfEnt { std::filesystem::path p; std::string name, code, charName, version, target, kind; long long mtime = 0; uint64_t motbin = 0, anmbin = 0, mvl = 0, stll = 0; bool ini = false, motOk = false; };
static std::vector<OfEnt> ofList; static uint64_t ofAt = 0; static std::string ofShownDir;
static const char* OfCharName(const std::string& code) {
    static const char* const t[][2] = {{"grf","Paul"},{"pig","Law"},{"pgn","King"},{"cml","Yoshimitsu"},{"snk","Hwoarang"},{"rat","Ling Xiaoyu"},{"ant","Jin"},{"cht","Bryan"},{"grl","Kazuya"},{"bsn","Steve"},{"ccn","Jack-8"},{"der","Asuka"},{"swl","Devil Jin"},{"klw","Feng"},{"hms","Lili"},{"kmd","Dragunov"},{"ghp","Leo"},{"lzd","Lars"},{"mnt","Alisa"},{"ctr","Claudio"},{"hrs","Shaheen"},{"kal","Nina"},{"wlf","Lee"},{"rbt","Kuma"},{"ttr","Panda"},{"crw","Zafina"},{"jly","Leroy"},{"aml","Jun"},{"zbr","Reina"},{"cat","Azucena"},{"lon","Victor"},{"bbn","Raven"},{"got","Azazel"},{"dog","Eddy"},{"cbr","Lidia"},{"bee","Heihachi"},{"okm","Clive"},{"kgr","Anna"},{"tgr","Fahkumram"},{"knk","Armor King"},{"wkz","Miary Zo"},{"ker","Kunimitsu"},{"usi","Bob"},{"inu","Roger"},{"dek","Practice Dummy"}};
    const std::string c = mvs::Lower(code); for (const auto& r : t) if (c == r[0]) return r[1];
    for (const auto& f : mvs::roster) if (mvs::Lower(f.code) == c) return f.name.c_str();
    return "";
}
static std::filesystem::path OfDir() {
    if (!Ex.mvs.polDir.empty()) return std::filesystem::path(WidenUtf8(Ex.mvs.polDir));
    const std::wstring exe = MvsGameExe(); if (exe.empty()) return {};
    return std::filesystem::path(exe).parent_path().parent_path().parent_path() / L"Content" / L"Binary" / L"Mods" / L"Movesets";   // ...\Polaris\Binaries\Win64\game.exe -> ...\Polaris\Content\Binary\Mods\Movesets
}
static void OfScan() {
    std::vector<OfEnt> out; std::error_code ec; const std::filesystem::path root = OfDir();
    if (!root.empty()) for (std::filesystem::directory_iterator it(root, std::filesystem::directory_options::skip_permission_denied, ec), end; !ec && it != end && out.size() < 500; it.increment(ec)) {
        std::error_code e2; if (!it->is_directory(e2)) continue;
        OfEnt e; e.p = it->path(); e.name = Utf8(e.p.filename().wstring());
        const auto sz = [&](const wchar_t* f) -> uint64_t { std::error_code e3; const auto q = e.p / f; if (!std::filesystem::is_regular_file(q, e3)) return 0; const auto s = std::filesystem::file_size(q, e3); return e3 ? 0 : static_cast<uint64_t>(s); };
        { std::error_code e4; const auto lt = std::filesystem::last_write_time(e.p / L"moveset.motbin", e4); if (!e4) e.mtime = static_cast<long long>(lt.time_since_epoch().count()); else { const auto l2 = std::filesystem::last_write_time(e.p, e4); if (!e4) e.mtime = static_cast<long long>(l2.time_since_epoch().count()); } }
        e.motbin = sz(L"moveset.motbin"); e.anmbin = sz(L"moveset.anmbin"); e.mvl = sz(L"moveset.mvl"); e.stll = sz(L"moveset.stllstb");
        { std::ifstream f(e.p / L"moveset.ini"); std::string line; while (f && std::getline(f, line)) {
            while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back(); const size_t q = line.find('='); if (q == std::string::npos) continue; e.ini = true;
            std::string k = mvs::Lower(line.substr(0, q)), v = line.substr(q + 1); while (!v.empty() && v.front() == ' ') v.erase(v.begin()); if (v.size() > 40) v.resize(40);
            if (k == "originalcharacter") e.code = v; else if (k == "version") e.version = v; else if (k == "defaulttarget") e.target = v; } }
        if (e.motbin >= 64) { std::ifstream f(e.p / L"moveset.motbin", std::ios::binary); char h[16] = {}; f.read(h, sizeof h); e.motOk = f.gcount() == 16 && h[8] == 'T' && h[9] == 'E' && h[10] == 'K'; }
        { std::ifstream f(e.p / L"moveset.source"); std::string k; if (f && std::getline(f, k)) { while (!k.empty() && (k.back() == '\r' || k.back() == ' ')) k.pop_back(); if (k == "built" || k == "saved" || k == "converted") e.kind = k; } }
        if (e.kind.empty()) e.kind = "imported";
        e.charName = OfCharName(e.code);
        if (e.motbin || e.anmbin || e.mvl || e.stll || e.ini) out.push_back(std::move(e));
    }
    std::sort(out.begin(), out.end(), [](const OfEnt& a, const OfEnt& b) { return mvs::Lower(a.name) < mvs::Lower(b.name); });
    ofList.swap(out);
}
// ---- "What's inside": a window listing what a motbin folder or a .tkmvst file holds, with buttons that open the folders (v0.68_140). Most of it is folded until clicked.
static std::filesystem::path PkGameDir();
struct ContFile { std::string rel; uint64_t size = 0; bool dir = false; };
static OfEnt contOf; static mvs::Entry contEnt; static std::vector<ContFile> contFiles; static std::mutex contMx; static mvs::Json contJson; static bool contJsonHave = false; static std::string contJsonErr; static std::atomic<bool> contBusy{false};
static void ContOpenPath(const std::wstring& p) { ShellExecuteW(nullptr, L"open", p.c_str(), nullptr, nullptr, SW_SHOWNORMAL); }   // a folder opens in Explorer
static void ContOpenFolderWindow(const OfEnt& f) {
    contKind = 1; contOf = f; contFiles.clear(); std::error_code ec;
    for (std::filesystem::recursive_directory_iterator it(f.p, std::filesystem::directory_options::skip_permission_denied, ec), end; !ec && it != end && contFiles.size() < 400; it.increment(ec)) {
        ContFile c; c.rel = Utf8(std::filesystem::relative(it->path(), f.p, ec).wstring()); c.dir = it->is_directory(ec); if (!c.dir) c.size = static_cast<uint64_t>(it->file_size(ec)); contFiles.push_back(c); }
    std::sort(contFiles.begin(), contFiles.end(), [](const ContFile& a, const ContFile& b) { return mvs::Lower(a.rel) < mvs::Lower(b.rel); });
    contOpen = true; contSeen = false;
}
static void ContReadEngine(std::wstring file) {
    std::thread([file] {
        mvs::Json j; std::string err; bool have = false;
        if (!MvsExeOk()) err = "The moveset engine was not found (see the Setup & help tab)."; else {
            static std::atomic<bool> never{false}; const std::wstring exe = MvsExe(); const mvs::Outcome o = mvs::RunProcess(exe, {L"inspect", file}, 60000, std::filesystem::path(exe).parent_path().wstring(), never);
            have = o.started && !o.timedOut && mvs::ParseText(o.text, j); if (!have) err = o.text.empty() ? "The engine gave no answer." : mvs::Flat(o.text, 300); }
        { std::lock_guard lk(contMx); contJson = j; contJsonHave = have; contJsonErr = err; } contBusy = false; }).detach();
}
static void ContOpenFileWindow(const mvs::Entry& e) { contKind = 2; contEnt = e; { std::lock_guard lk(contMx); contJsonHave = false; contJsonErr.clear(); contJson = mvs::Json(); } contOpen = true; contSeen = false; }
static void ContJsonDraw(const mvs::Json& j, const std::string& key, int depth) {   // exactly what the engine reports: values as text, lists and groups folded
    using K = mvs::Json::K; const char* kk = key.c_str();
    if (j.k == K::Obj || j.k == K::Arr) {
        const size_t n = j.k == K::Obj ? j.o.size() : j.a.size(); char t[200]; snprintf(t, sizeof t, "%s  (%d %s)###%s", kk, static_cast<int>(n), j.k == K::Obj ? "entries" : "items", kk);
        if (depth < 5 && ImGui::TreeNode(t)) {
            if (j.k == K::Obj) for (const auto& kv : j.o) { ImGui::PushID(kv.first.c_str()); ContJsonDraw(kv.second, kv.first, depth + 1); ImGui::PopID(); }
            else { for (size_t i = 0; i < j.a.size() && i < 40; ++i) { ImGui::PushID(static_cast<int>(i)); ContJsonDraw(j.a[i], "#" + std::to_string(i + 1), depth + 1); ImGui::PopID(); } if (j.a.size() > 40) ImGui::TextDisabled("... and %d more", static_cast<int>(j.a.size() - 40)); }
            ImGui::TreePop(); }
    } else { std::string v = j.k == K::Str ? j.s : j.k == K::Bool ? (j.b ? "yes" : "no") : j.k == K::Num ? [&] { char b[40]; if (j.n == std::floor(j.n) && std::fabs(j.n) < 9e15) snprintf(b, sizeof b, "%lld", static_cast<long long>(j.n)); else snprintf(b, sizeof b, "%g", j.n); return std::string(b); }() : std::string("-"); if (v.size() > 200) v = v.substr(0, 200) + "..."; ImGui::TextWrapped("%s: %s", kk, v.c_str()); }
}
static void ContFileRow(const char* name, const char* what, const std::filesystem::path& dir) {   // one expected file: present or not, its size, a button to show it
    std::error_code ec; const std::filesystem::path p = dir / mvs::W(name); const bool have = std::filesystem::is_regular_file(p, ec);
    if (have) { ImGui::TextColored(ImVec4(0.45f, 0.9f, 0.55f, 1), "has"); ImGui::SameLine(60.0f); ImGui::Text("%s - %s", what, MvsSizeText(static_cast<long long>(std::filesystem::file_size(p, ec))).c_str()); ImGui::SameLine(); ImGui::PushID(name); if (ImGui::SmallButton("Show")) MvsReveal(p.wstring()); ImGui::PopID(); }
    else { ImGui::TextColored(ImVec4(1, 0.8f, 0.3f, 1), "none"); ImGui::SameLine(60.0f); ImGui::TextDisabled("%s - not in this folder", what); }
    if (ImGui::IsItemHovered() || ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {}
}
static void DrawMvsContentsWindow() {
    if (!contOpen) return;
    contSeen = true; contLast = ImGui::GetFrameCount();
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f)); ImGui::SetNextWindowSizeConstraints(ImVec2(ImGui::GetFontSize() * 30.0f, 0), ImVec2(ImGui::GetFontSize() * 46.0f, ImGui::GetMainViewport()->Size.y * 0.85f));
    bool keep = true;
    if (ImGui::Begin(contKind == 1 ? "What's inside this folder##mvscont" : "What's inside this file##mvscont", &keep, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings)) {
        if (ImGui::IsKeyPressed(ImGuiKey_Escape) && ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows)) keep = false;
        if (contKind == 1) {
            const OfEnt& f = contOf; std::error_code ec; const bool full = f.motbin && f.anmbin && f.motOk;
            ImGui::Text("%s", f.name.c_str()); ImGui::SameLine(); ImGui::TextDisabled("(motbin folder%s%s)", f.charName.empty() ? "" : ", ", f.charName.c_str());
            if (full) ImGui::TextColored(ImVec4(0.45f, 0.9f, 0.55f, 1), "FULL: the moves and the animations are both here.");
            else { ImGui::TextColored(ImVec4(1, 0.8f, 0.3f, 1), "PART: %s", !f.motbin ? "there is no moves file, so this folder cannot be used." : !f.motOk ? "the moves file does not look right." : "the moves are here but the animations file is not."); if (f.motbin && f.motOk) ImGui::TextDisabled("It still works: the fighter keeps its own animations and gets these moves."); }
            if (ImGui::CollapsingHeader("What the folder has", ImGuiTreeNodeFlags_DefaultOpen)) {
                ContFileRow("moveset.motbin", "Moves", f.p); ContFileRow("moveset.anmbin", "Animations", f.p); ContFileRow("moveset.mvl", "Move list", f.p); ContFileRow("moveset.stllstb", "Small file (stllstb)", f.p); ContFileRow("moveset.ini", "Info", f.p);
            }
            if (ImGui::CollapsingHeader("Info (moveset.ini)")) {
                ImGui::Text("Character code: %s", f.code.empty() ? "-" : f.code.c_str()); ImGui::Text("Character: %s", f.charName.empty() ? "-" : f.charName.c_str()); ImGui::Text("Version: %s", f.version.empty() ? "-" : f.version.c_str()); ImGui::Text("Default target: %s", f.target.empty() ? "-" : f.target.c_str()); ImGui::Text("Kind: %s", f.kind.c_str());
            }
            if (ImGui::CollapsingHeader("Everything inside the folder")) {
                if (contFiles.empty()) ImGui::TextDisabled("Nothing found.");
                for (size_t i = 0; i < contFiles.size(); ++i) { const ContFile& c = contFiles[i]; ImGui::PushID(static_cast<int>(i));
                    if (c.dir) { ImGui::TextColored(ImVec4(0.62f, 0.78f, 1.0f, 1), "[folder] %s", c.rel.c_str()); ImGui::SameLine(); if (ImGui::SmallButton("Open")) ContOpenPath((f.p / mvs::W(c.rel)).wstring()); }
                    else { ImGui::Text("%s", c.rel.c_str()); ImGui::SameLine(); ImGui::TextDisabled("%s", MvsSizeText(static_cast<long long>(c.size)).c_str()); ImGui::SameLine(); if (ImGui::SmallButton("Show")) MvsReveal((f.p / mvs::W(c.rel)).wstring()); }
                    ImGui::PopID(); }
                if (contFiles.size() >= 400) ImGui::TextDisabled("(only the first 400 are listed)");
            }
            if (ImGui::CollapsingHeader("Where things live")) {
                ImGui::TextWrapped("This folder: %s", Utf8(f.p.wstring()).c_str()); if (ImGui::SmallButton("Open this folder##c1")) ContOpenPath(f.p.wstring());
                const auto root = OfDir(); if (!root.empty()) { ImGui::TextWrapped("All motbin movesets (Mods\\Movesets): %s", Utf8(root.wstring()).c_str()); if (ImGui::SmallButton("Open Mods\\Movesets##c2")) ContOpenPath(root.wstring()); }
                const auto pk = PkGameDir(); if (!pk.empty()) { ImGui::TextWrapped("Asset packs (models, effects, voices): %s", Utf8(pk.wstring()).c_str()); if (ImGui::SmallButton("Open the asset packs folder##c3")) ContOpenPath(pk.wstring()); }
            }
        } else if (contKind == 2) {
            const mvs::Entry& e = contEnt; std::error_code ec;
            ImGui::Text("%s", e.label.c_str()); ImGui::SameLine(); ImGui::TextDisabled("(.tkmvst file)");
            ImGui::Text("Kind: %s", std::string(MvsSourceOf(e)).empty() ? "added by you" : MvsSourceOf(e)); ImGui::Text("Game: %s", e.game == "T8" ? "Tekken 8" : e.game == "T7" ? "Tekken 7" : e.game.c_str()); ImGui::Text("Size: %s", MvsSizeText(e.size).c_str());
            ImGui::TextWrapped("A .tkmvst is one file that holds the moves and, depending on the 'Animations to include' choice it was built with, the animations too. A bigger file usually means animations are inside.");
            if (ImGui::CollapsingHeader("What the engine says it holds", ImGuiTreeNodeFlags_DefaultOpen)) {
                bool have; std::string err; { std::lock_guard lk(contMx); have = contJsonHave; err = contJsonErr; }
                ImGui::BeginDisabled(contBusy.load() || MvsBusy());
                if (ImGui::Button(have ? "Read it again##cj" : "Read it from the engine##cj")) { contBusy = true; ContReadEngine(e.path); }
                ImGui::EndDisabled(); Tip("Asks the moveset engine to look inside the file and lists exactly what it answers. Nothing is changed. Large files take a few seconds.");
                if (contBusy.load()) ImGui::TextDisabled("Reading...");
                if (!err.empty()) ImGui::TextColored(ImVec4(1, 0.6f, 0.4f, 1), "%s", err.c_str());
                if (have) { std::lock_guard lk(contMx); ImGui::TextDisabled("Shown exactly as the engine reports it. Click a line with an arrow to open it."); if (contJson.k == mvs::Json::K::Obj) for (const auto& kv : contJson.o) { ImGui::PushID(kv.first.c_str()); ContJsonDraw(kv.second, kv.first, 0); ImGui::PopID(); } else ContJsonDraw(contJson, "answer", 0); }
            }
            if (ImGui::CollapsingHeader("Where it lives")) {
                ImGui::TextWrapped("File: %s", Utf8(e.path).c_str()); if (ImGui::SmallButton("Show this file##c4")) MvsReveal(e.path);
                ImGui::SameLine(); if (ImGui::SmallButton("Open the library folder##c5")) ContOpenPath(std::filesystem::path(e.path).parent_path().wstring());
            }
        }
        ImGui::Separator(); if (ImGui::Button("Close##contx")) keep = false;
    }
    ImGui::End(); if (!keep) contOpen = false;
}
static bool libPickMot = false;   // the last row clicked in the Library & swap list was a motbin folder (true) or a .tkmvst file (false)
static void ConvMotToTk(const OfEnt& f, int slot); static void ConvTkToMot(const mvs::Entry& e, int slot);   // the converters (defined with the Other formats tab); they use the running game
static void MvsMotLibPut(const OfEnt& f, int which); static bool MvsMotLibBusy(); static std::vector<std::pair<int, std::string>> MvsMotLibRes();   // defined with the Other formats tab: which 0 = Player 1, 1 = Player 2, 2 = both, 3/4 = put the normal moveset back on Player 1 / 2
static std::string ofSel;   // the selected folder (names only: a motbin folder is listed, it is never applied by the Library & swap buttons)
static void MotCheck(const OfEnt& f, int slot);   // defined with the Other formats tab
static std::string ofActName; static std::wstring ofActPath; static bool ofOpenRename = false, ofOpenDelete = false; static char ofRenameBuf[200]; static std::string ofActMsg;
static void OfDuplicateJob(const std::wstring& src) {
    MvsStart("Duplicate a motbin folder", [=](mvs::Ctx& c) {
        std::error_code ec; const std::filesystem::path s0(src); const std::wstring base = s0.filename().wstring() + L" (copy)"; std::filesystem::path dst = s0.parent_path() / base;
        for (int i = 2; std::filesystem::exists(dst, ec) && i < 100; ++i) dst = s0.parent_path() / (base + L" " + std::to_wstring(i));
        c.Status("copying the folder (the animations file is big, this can take a moment)"); std::filesystem::copy(s0, dst, std::filesystem::copy_options::recursive, ec);
        if (ec) c.Fail("The folder could not be copied: " + ec.message()); else { c.Say("Made a copy: " + mvs::U8(dst.filename().wstring())); ofAt = 0; }
    });
}
static void OfFileMenu(const OfEnt& f) {   // the right-click menu of a motbin folder: the same kinds of commands as for a .tkmvst file
    MvsCfg& m = Ex.mvs; const bool idle = !MvsBusy() && !MvsMotLibBusy(); const bool canApply = idle && m.ack && !MvsOnlineNow() && f.motOk;
    ImGui::TextDisabled("%s (motbin folder)", f.name.c_str()); ImGui::Separator();
    if (ImGui::MenuItem("Apply to Player 1", nullptr, false, canApply)) MvsMotLibPut(f, 0);
    if (ImGui::MenuItem("Apply to Player 2", nullptr, false, canApply)) MvsMotLibPut(f, 1);
    if (ImGui::MenuItem("Apply to both", nullptr, false, canApply)) MvsMotLibPut(f, 2);
    if (!canApply && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) TipShow(MvsOnlineNow() ? "Not in an online match (use the Online practice tab)." : !f.motOk ? "This folder's moveset.motbin does not look right." : "Tick the practice-only box under the list first.");
    if (ImGui::MenuItem("Put Player 1 back to its own moveset", nullptr, false, idle && !MvsOnlineNow())) MvsMotLibPut(f, 3);
    if (ImGui::MenuItem("Put Player 2 back", nullptr, false, idle && !MvsOnlineNow())) MvsMotLibPut(f, 4);
    ImGui::Separator();
    if (ImGui::MenuItem("Check against Player 1 (read only)", nullptr, false, idle)) MotCheck(f, 0);
    if (ImGui::MenuItem("Check against Player 2 (read only)", nullptr, false, idle)) MotCheck(f, 1);
    ImGui::Separator();
    if (ImGui::MenuItem("Duplicate", nullptr, false, idle)) OfDuplicateJob(f.p.wstring());
    if (ImGui::MenuItem("Rename...", nullptr, false, idle)) { ofActName = f.name; ofActPath = f.p.wstring(); ofActMsg.clear(); snprintf(ofRenameBuf, sizeof ofRenameBuf, "%s", f.name.c_str()); ofOpenRename = true; }
    if (ImGui::MenuItem("Delete...", nullptr, false, idle)) { ofActName = f.name; ofActPath = f.p.wstring(); ofActMsg.clear(); ofOpenDelete = true; }
    ImGui::Separator();
    if (ImGui::BeginMenu("Convert to a .tkmvst file (uses the running game)", idle && !MvsOnlineNow())) {
        if (ImGui::MenuItem("With Player 1's fighter")) ConvMotToTk(f, 0);
        if (ImGui::MenuItem("With Player 2's fighter")) ConvMotToTk(f, 1);
        ImGui::TextDisabled("Offline Practice, same character only."); ImGui::EndMenu(); }
    if (ImGui::MenuItem("What's inside...")) ContOpenFolderWindow(f);
    if (ImGui::MenuItem("Show in folder")) ShellExecuteW(nullptr, L"open", f.p.wstring().c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    if (ImGui::MenuItem("Copy name")) ImGui::SetClipboardText(f.name.c_str());
    if (ImGui::MenuItem("Copy folder path")) ImGui::SetClipboardText(Utf8(f.p.wstring()).c_str());
}
static void DrawOfDialogs() {   // rename and delete questions for a motbin folder
    if (ofOpenRename) { ImGui::OpenPopup("Rename a motbin folder##of"); ofOpenRename = false; }
    if (ofOpenDelete) { ImGui::OpenPopup("Delete a motbin folder##of"); ofOpenDelete = false; }
    if (ImGui::BeginPopupModal("Rename a motbin folder##of", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextUnformatted("New folder name:"); ImGui::SetNextItemWidth(460.0f); ImGui::InputText("##ofrn", ofRenameBuf, sizeof ofRenameBuf);
        Tip("Only the folder is renamed. The files inside stay as they are. Online, both players need the same folder name.");
        if (!ofActMsg.empty()) ImGui::TextColored(ImVec4(1, 0.8f, 0.3f, 1), "%s", ofActMsg.c_str());
        if (ImGui::Button("Rename##ofr")) {
            std::wstring nw = mvs::SafeName(WidenUtf8(ofRenameBuf)); while (!nw.empty() && (nw.back() == L' ' || nw.back() == L'.')) nw.pop_back();
            const std::filesystem::path src(ofActPath), dst = src.parent_path() / nw; std::error_code ec;
            if (nw.empty()) ofActMsg = "The name is empty."; else if (dst == src) ImGui::CloseCurrentPopup();
            else if (std::filesystem::exists(dst, ec)) ofActMsg = "A folder with that name already exists.";
            else { std::filesystem::rename(src, dst, ec); if (ec) ofActMsg = "Could not rename: " + ec.message(); else { ofSel = Utf8(nw); ofAt = 0; ImGui::CloseCurrentPopup(); } }
        }
        ImGui::SameLine(); if (ImGui::Button("Cancel##ofr")) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
    if (ImGui::BeginPopupModal("Delete a motbin folder##of", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("Delete the folder '%s'?", ofActName.c_str()); ImGui::TextDisabled("The whole folder (moves, animations, move list) goes to the Recycle Bin, so you can bring it back from there.");
        if (!ofActMsg.empty()) ImGui::TextColored(ImVec4(1, 0.8f, 0.3f, 1), "%s", ofActMsg.c_str());
        if (ImGui::Button("Move to the Recycle Bin##ofd")) { if (MvsRecycle(ofActPath)) { if (ofSel == ofActName) ofSel.clear(); ofAt = 0; ImGui::CloseCurrentPopup(); } else ofActMsg = "Could not delete it (is the game using it?)."; }
        ImGui::SameLine(); if (ImGui::Button("Cancel##ofd")) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
}
static std::vector<MvsMotPick> MvsMotList();
static void OfRefresh();
static std::vector<MvsMotPick> MvsMotList() {
    OfRefresh(); std::vector<MvsMotPick> r;
    for (const auto& e : ofList) { if (!e.motOk || !e.motbin) continue; const std::string nm = e.name; if (MvsAscii(nm) != nm || nm.empty()) continue; MvsMotPick p; p.label = "motbin:" + nm + "#" + std::to_string(e.motbin); if (p.label.size() > 64) continue; p.code = e.code; p.path = e.p.wstring(); r.push_back(p); }
    return r;
}
static bool MvsMotFind(const std::string& label, MvsMotPick* out) { for (const auto& p : MvsMotList()) if (p.label == label) { if (out) *out = p; return true; } return false; }
static void OfRefresh() { const std::filesystem::path root = OfDir(); const std::string rootS = root.empty() ? std::string() : Utf8(root.wstring()); const uint64_t now = GetTickCount64(); if (!ofAt || now - ofAt > 5000 || ofShownDir != rootS) { OfScan(); ofAt = now; ofShownDir = rootS; } }

static int MotSlotRoster(int slot);   // roster index of the fighter on player 1 or 2 (-1: not found); defined further down
// ---- BUILD MOVESET FOLDERS (motbin way) from the game's own data file (v0.68_136): moveset.motbin, move list, small file and (optional) animations, one folder per character, no running game needed.
static void MvsBuildMotbinJob(const std::vector<std::string>& codes, const std::vector<std::string>& names, bool anims, bool replace, bool doMotbin, bool doTkmvst, int catsIdx, int codecIdx, bool replaceTk) {
    const std::wstring tk = mvs::TkdataPath(); const std::filesystem::path root = OfDir(); const std::string stamp = mvs::TkdataStamp(tk); const std::string cats = kMvsCatsArg[std::clamp(catsIdx, 0, 2)], codec = kMvsCodecArg[std::clamp(codecIdx, 0, 3)]; const std::wstring lib = MvsLibDir();
    MvsStart(doMotbin && doTkmvst ? "Build movesets (.tkmvst and motbin folders) from the game's files" : doMotbin ? "Build moveset folders (motbin way) from the game's files" : "Build movesets (.tkmvst) from the game's files", [=](mvs::Ctx& c) {
        std::error_code ec; if (doMotbin && root.empty()) { c.Fail("The game's Mods\\Movesets folder was not found."); return; }
        if (!std::filesystem::exists(tk, ec)) { c.Fail("The game's data file was not found: " + mvs::U8(tk)); return; }
        if (doMotbin) std::filesystem::create_directories(root, ec); if (doTkmvst) std::filesystem::create_directories(lib, ec); mvs::lowPrio = true; struct Back { ~Back() { mvs::lowPrio = false; } } back;
        int built = 0, existed = 0, failed = 0, tkBuilt = 0, tkExisted = 0, tkMoved = 0; std::string firstErr, lastText; const std::filesystem::path oldDir = std::filesystem::path(lib) / L"_old" / (L"before_" + mvs::TimeStamp4());
        for (size_t i = 0; i < codes.size(); ++i) {
            if (c.Cancelled()) { c.Fail("Cancelled."); return; }
            if (doTkmvst && replaceTk) for (const std::string& fn : {"T8_" + names[i] + ".tkmvst", names[i] + ".tkmvst"}) { const auto f = std::filesystem::path(lib) / mvs::W(fn); if (std::filesystem::is_regular_file(f, ec) && mvs::MoveAside(f, oldDir)) ++tkMoved; }   // 'make again': the old file is moved aside (never deleted) so a new one is made
            if (doTkmvst) { const std::string l = "building " + std::to_string(i + 1) + " of " + std::to_string(codes.size()) + " (.tkmvst): " + names[i]; const mvs::Outcome o = c.Run(l.c_str(), {L"build-disk-movesets-t8", tk, lib, mvs::W(codes[i]), mvs::W(cats), mvs::W(codec)}, 600000, nullptr, false); if (o.cancelled) { c.Fail("Cancelled."); return; } lastText = mvs::Flat(o.text, 160); const std::string lo = mvs::Lower(o.text); if (o.ok) ++tkBuilt; else if ((lo.find("already") != std::string::npos || lo.find("exists") != std::string::npos) && lo.find("not exist") == std::string::npos) ++tkExisted; else { ++failed; if (firstErr.empty()) firstErr = names[i] + " (.tkmvst): " + mvs::Flat(o.text, 160); } }
            if (!doMotbin) continue;
            const std::string code = mvs::Lower(codes[i]); std::string nm;
            { std::string first = names[i].substr(0, names[i].find(' ')); int same = 0; for (const auto& rf : mvs::roster) if (rf.name.substr(0, rf.name.find(' ')) == first) ++same;   // "Kazuya Mishima" -> TK8_KAZUYA, like the folders you already have; the whole name when two fighters share a first word
              for (char ch : same > 1 ? names[i] : first) if (std::isalnum(static_cast<unsigned char>(ch))) nm += static_cast<char>(std::toupper(static_cast<unsigned char>(ch))); }
            if (nm.empty()) nm = code;
            const std::filesystem::path dir = root / mvs::W("TK8_" + nm);
            if (!replace && std::filesystem::exists(dir / L"moveset.motbin", ec)) { ++existed; continue; }
            const bool dirWasThere = std::filesystem::exists(dir, ec);   // a folder that was already there is never deleted by a failed rebuild
            std::filesystem::create_directories(dir, ec); const std::string tag = "building " + std::to_string(i + 1) + " of " + std::to_string(codes.size()) + ": " + names[i];
            const auto get = [&](const std::string& vfs, const wchar_t* out, const char* what) -> bool {   // the engine only writes to a file that does not exist yet: it writes a new "...new" file, and only when that worked does it replace the old one (a failed rebuild never destroys a good folder)
                const std::filesystem::path tmp = dir / (std::wstring(out) + L".new"); { std::error_code er; std::filesystem::remove(tmp, er); }
                const std::string l = tag + " (" + what + ")"; const mvs::Outcome o = c.Run(l.c_str(), {L"read-tkdata-t8", tk, mvs::W(vfs), tmp.wstring()}, 900000, nullptr, false); lastText = mvs::Flat(o.text, 160);
                std::error_code e2; const bool good = o.ok && std::filesystem::is_regular_file(tmp, e2) && std::filesystem::file_size(tmp, e2) > 0;
                if (good) { std::filesystem::remove(dir / out, e2); std::filesystem::rename(tmp, dir / out, e2); if (e2) return false; } else std::filesystem::remove(tmp, e2);
                return good; };
            if (!get("mothead/bin/" + code + ".motbin", L"moveset.motbin", "moves")) { ++failed; if (firstErr.empty()) firstErr = names[i] + ": the moves file could not be read from the game's data (looked for " + "mothead/bin/" + code + ".motbin; engine said: " + (lastText.empty() ? std::string("nothing") : lastText) + ")"; if (!dirWasThere) std::filesystem::remove_all(dir, ec); if (c.Cancelled()) { c.Fail("Cancelled."); return; } continue; }
            get("mothead/bin/" + code + ".stllstb", L"moveset.stllstb", "small file"); get("mothead/movelist/" + code + ".mvl", L"moveset.mvl", "move list"); if (anims) get("mothead/bin/" + code + ".anmbin", L"moveset.anmbin", "animations");
            uint64_t mv = 0; bool exact = false; std::string why; const bool readable = motbridge::CheckFolder(Utf8(dir.wstring()), mv, exact, why);
            gfx::LogLine(mvs::logMvs, "motbin build: %s: %s (%llu moves)", names[i].c_str(), readable ? why.c_str() : ("NOT readable: " + why).c_str(), static_cast<unsigned long long>(mv));
            { std::ofstream f(dir / L"moveset.ini", std::ios::trunc); f << "[Info]\nOriginalCharacter=" << code << "\nVersion=" << (stamp.empty() ? "built from the game files" : stamp) << "\nDefaultTarget=" << code << "\n"; }
            { std::ofstream f(dir / L"moveset.source", std::ios::trunc); f << "built\n"; }
            if (!readable) { if (firstErr.empty()) firstErr = names[i] + ": the moves file was written but could not be read (" + why + ")"; ++failed; } else ++built;
        }
        c.Say(std::string(doTkmvst ? ".tkmvst files built: " + std::to_string(tkBuilt) + (tkExisted ? ", already in the library " + std::to_string(tkExisted) + " (tick 'make again' to replace)" : "") + (tkMoved ? ", old ones moved to _old " + std::to_string(tkMoved) : "") + ". " : "") + (doMotbin ? "Motbin folders built: " + std::to_string(built) + ", already there " + std::to_string(existed) + ". Folder: " + Utf8(root.wstring()) : "") + " Failed: " + std::to_string(failed) + ".");
        if (failed > 0) c.Say("First problem - " + firstErr);
        if (doTkmvst && tkBuilt == 0 && tkExisted == 0 && failed == 0 && !doMotbin) c.Fail("Nothing was built and the engine gave no reason: " + lastText);
        if (built + tkBuilt == 0 && existed == 0 && failed > 0) c.Fail("Nothing was built. " + firstErr);
    });
}
static void DrawMvsLibraryList(float height) {
    MvsLibRefresh();
    MvsCfg& m = Ex.mvs; static char search[64] = {};
    ImGui::SetNextItemWidth(200.0f * (std::max)(1.0f, ImGui::GetFontSize() / 16.0f)); ImGui::InputTextWithHint("##mvssearch", "Search a character...", search, sizeof search);
    Tip("Type part of a name to show only those files.");
    ImGui::SameLine(); ImGui::SetNextItemWidth(170.0f);
    static const char* const sorts[] = {"Name (A to Z)", "Tekken 8 first", "Largest first", "Newest first", "Smallest first", "Oldest first", "Kind (built, saved...)", "Character, then kind"};   // (the filters are next to it)
    if (ImGui::Combo("##mvssort", &m.sort, sorts, 8)) SaveAllSettings();
    Tip("How the list is ordered. 'Newest first' puts the files you made or saved last at the top. 'Kind' groups built, saved, converted, copies and edited files together. 'Character, then kind' keeps each character's files side by side.");
    ImGui::SameLine(); DrawMvsGameFilter(); ImGui::SameLine(); DrawMvsSourceFilter();
    ImGui::SameLine(); { static const char* const fm[] = {"All file types", ".tkmvst files only", "Motbin folders only"}; ImGui::SetNextItemWidth(160.0f); if (ImGui::Combo("##mvsfmt", &m.fmtFilter, fm, 3)) SaveAllSettings(); Tip("Which file type to show: .tkmvst files (one file per moveset in your library), motbin folders (from the game's Mods\\Movesets folder), or both."); }
    ImGui::BeginDisabled(MvsBusy());
    if (ImGui::SmallButton("Refresh list")) mvsLibForce = true;
    Tip("Looks at the library folder again. This also happens by itself every few seconds while this tab is open.");
    ImGui::SameLine(); if (ImGui::SmallButton("Add a file...")) PickAsync(19, MvsLibDir());
    Tip("Choose a moveset file (.tkmvst) from anywhere on your PC; a copy is put into the library. The original is not touched.");
    ImGui::SameLine(); ImGui::BeginDisabled(!MvsExeOk()); if (ImGui::SmallButton("Check the files")) MvsListJob(); ImGui::EndDisabled();
    Tip("Lets the engine open every file in the library and say whether it is usable, which game it is for and which character. Only reads. Files that cannot be used get a red cross.");
    ImGui::EndDisabled();
    ImGui::SameLine(); if (ImGui::SmallButton("Open library folder")) { std::error_code ec; std::filesystem::create_directories(MvsLibDir(), ec); const std::wstring d = MvsLibDir(); ShellExecuteW(nullptr, L"open", d.c_str(), nullptr, nullptr, SW_SHOWNORMAL); }
    Tip("Opens the folder that holds your moveset files.");
    ImGui::TextDisabled("Library folder: %s", Utf8(MvsLibDir()).c_str());
    DrawMvsStorage(false);

    std::vector<int> view; const std::string q = mvs::Lower(search);
    for (size_t i = 0; i < mvsLib.size(); ++i) { const auto& e = mvsLib[i]; if (m.fmtFilter == 2 || !MvsGameShown(e)) continue; { const int rk = MvsSourceRank(MvsSourceOf(e)); if (!((m.srcMask >> rk) & 1)) continue; } if (!q.empty() && mvs::Lower(e.label).find(q) == std::string::npos) continue; view.push_back(static_cast<int>(i)); }
    std::sort(view.begin(), view.end(), [&](int a, int b) {
        const auto& x = mvsLib[a]; const auto& y = mvsLib[b];
        if (m.sort == 1 && (x.game == "T8") != (y.game == "T8")) return x.game == "T8";
        if (m.sort == 2 && x.size != y.size) return x.size > y.size;
        if (m.sort == 3 && x.mtime != y.mtime) return x.mtime > y.mtime;
        if (m.sort == 4 && x.size != y.size) return x.size < y.size;
        if (m.sort == 5 && x.mtime != y.mtime) return x.mtime < y.mtime;
        if (m.sort == 6) { const int rx = MvsSourceRank(MvsSourceOf(x)), ry = MvsSourceRank(MvsSourceOf(y)); if (rx != ry) return rx < ry; }
        if (m.sort == 7) { const std::string bx = mvs::Lower(MvsBaseName(x.label)), by = mvs::Lower(MvsBaseName(y.label)); if (bx != by) return bx < by; const int rx = MvsSourceRank(MvsSourceOf(x)), ry = MvsSourceRank(MvsSourceOf(y)); if (rx != ry) return rx < ry; }
        return mvs::Lower(x.label) < mvs::Lower(y.label);
    });
    { const float w0 = ImGui::GetContentRegionAvail().x; ImGui::TextDisabled("Name"); ImGui::SameLine(w0 * 0.34f); ImGui::TextDisabled("Kind / type"); ImGui::SameLine(w0 * 0.50f); ImGui::TextDisabled("Game"); ImGui::SameLine(w0 * 0.60f); ImGui::TextDisabled("Size"); ImGui::SameLine(w0 * 0.69f); ImGui::TextDisabled("Date and time"); ImGui::SameLine(w0 * 0.92f); ImGui::TextDisabled("State"); }
    ImGui::BeginChild("##mvslist", ImVec2(0, height), true);
    if (mvsLib.empty()) { ImGui::PushTextWrapPos(0.0f); ImGui::TextDisabled("No moveset files in this folder yet. Open the 'Get movesets' tab and build them from the game's own files, or press 'Add a file...'."); ImGui::PopTextWrapPos(); }
    else if (view.empty()) ImGui::TextDisabled("Nothing matches the search.");
    ImGuiListClipper clip; clip.Begin(static_cast<int>(view.size()));
    while (clip.Step()) for (int r = clip.DisplayStart; r < clip.DisplayEnd; ++r) {
        const mvs::Entry& e = mvsLib[view[r]]; ImGui::PushID(view[r]);
        const float w = ImGui::GetContentRegionAvail().x;
        if (ImGui::Selectable(e.label.c_str(), e.path == mvsSel, ImGuiSelectableFlags_AllowDoubleClick)) { mvsSel = e.path; libPickMot = false; }
        if (ImGui::IsItemHovered()) TipShow("%s\n%s%s%s\nRight-click for more commands.", e.file.c_str(), e.game == "T7" ? "Tekken 7 file (converted when applied)" : mvs::GameCanApply(e.game) ? "Tekken 8 file" : "A file for another game: it can be kept here but not put on a Tekken 8 fighter.", e.info.empty() ? "" : "\nthe engine says: ", e.info.c_str());
        if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) { mvsSel = e.path; libPickMot = false; }
        if (ImGui::BeginPopupContextItem("##mvsctx")) { MvsFileMenu(e); ImGui::EndPopup(); }
        { const char* src = MvsSourceOf(e); ImGui::SameLine(w * 0.34f); if (*src) { ImGui::TextColored(MvsSourceColor(src), "%s", src); ImGui::SameLine(); } ImGui::TextDisabled(".tkmvst"); }
        ImGui::SameLine(w * 0.50f); ImGui::TextDisabled("%s", MvsGameShort(e.game));
        ImGui::SameLine(w * 0.60f); ImGui::TextDisabled("%s", MvsSizeText(e.size).c_str());
        ImGui::SameLine(w * 0.69f); ImGui::TextDisabled("%s", MvsTimeText(e.mtime).c_str());
        if (e.valid >= 0) { ImGui::SameLine(w * 0.92f); if (e.valid) ImGui::TextColored(ImVec4(0.45f, 0.9f, 0.55f, 1), "ok"); else ImGui::TextColored(ImVec4(1, 0.45f, 0.4f, 1), "x"); }
        ImGui::PopID();
    }
    OfRefresh();
    { bool head = false;
      for (size_t i = 0; i < ofList.size(); ++i) {
        const OfEnt& f = ofList[i]; const std::string label = (f.charName.empty() ? f.name : f.charName + "  -  " + f.name);
        if (m.fmtFilter == 1 || (!q.empty() && mvs::Lower(label).find(q) == std::string::npos)) continue;
        if (!head) { head = true; ImGui::Separator(); ImGui::TextDisabled("Folders with moveset.motbin (from the game's Mods\\Movesets folder)"); }
        ImGui::PushID(static_cast<int>(100000 + i)); const float w = ImGui::GetContentRegionAvail().x;
        if (ImGui::Selectable(label.c_str(), libPickMot && ofSel == f.name)) { ofSel = f.name; libPickMot = true; }
        if (ImGui::IsItemHovered()) TipShow("%s\nA folder with moveset.motbin / .anmbin. It is listed here with the other movesets, Select it and use the Apply buttons below (offline Practice only, same character only). More in the Other formats tab.", Utf8(f.p.wstring()).c_str());
        if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) { ofSel = f.name; libPickMot = true; }
        if (ImGui::BeginPopupContextItem("##ofctx")) { OfFileMenu(f); ImGui::EndPopup(); }
        ImGui::SameLine(w * 0.34f); ImGui::TextColored(f.kind == "imported" ? ImVec4(0.62f, 0.78f, 1.0f, 1) : MvsSourceColor(f.kind.c_str()), "%s", f.kind.c_str()); ImGui::SameLine(); ImGui::TextDisabled(".motbin");
        ImGui::SameLine(w * 0.50f); ImGui::TextDisabled("Tekken 8");
        ImGui::SameLine(w * 0.60f); ImGui::TextDisabled("%s", MvsSizeText(static_cast<long long>(f.motbin + f.anmbin + f.mvl + f.stll)).c_str());
        ImGui::SameLine(w * 0.69f); ImGui::TextDisabled("%s", MvsTimeText(f.mtime).c_str());
        ImGui::SameLine(w * 0.92f); if (f.motbin && f.anmbin && f.motOk) ImGui::TextColored(ImVec4(0.45f, 0.9f, 0.55f, 1), "full"); else ImGui::TextColored(ImVec4(1, 0.8f, 0.3f, 1), "part");
        if (ImGui::IsItemHovered()) { ImGui::BeginTooltip(); ImGui::TextUnformatted(f.motbin && f.anmbin && f.motOk ? "FULL: moves and animations are both here." : "PART: something is missing."); ImGui::TextColored(f.motbin ? ImVec4(0.45f, 0.9f, 0.55f, 1) : ImVec4(1, 0.8f, 0.3f, 1), "%s moves (moveset.motbin)", f.motbin ? "has" : "none"); ImGui::TextColored(f.anmbin ? ImVec4(0.45f, 0.9f, 0.55f, 1) : ImVec4(1, 0.8f, 0.3f, 1), "%s animations (moveset.anmbin)", f.anmbin ? "has" : "none"); ImGui::TextColored(f.mvl ? ImVec4(0.45f, 0.9f, 0.55f, 1) : ImVec4(1, 0.8f, 0.3f, 1), "%s move list (moveset.mvl)", f.mvl ? "has" : "none"); ImGui::TextColored(f.stll ? ImVec4(0.45f, 0.9f, 0.55f, 1) : ImVec4(1, 0.8f, 0.3f, 1), "%s small file (moveset.stllstb)", f.stll ? "has" : "none"); ImGui::TextDisabled("Right-click the folder > What's inside..."); ImGui::EndTooltip(); }
        ImGui::PopID(); } }
    ImGui::EndChild();
    ImGui::TextDisabled("Kinds:"); for (int i = 0; i < 5; ++i) { const char* k = i == 0 ? "built" : i == 1 ? "saved" : i == 2 ? "converted" : i == 3 ? "copy" : "edited"; ImGui::SameLine(); ImGui::TextColored(MvsSourceColor(k), "%s", k); } ImGui::SameLine(); ImGui::TextColored(ImVec4(0.62f, 0.78f, 1.0f, 1), "imported");
    Tip("The kind shown in the list: built from the game's files, saved from a running game, converted from an older game, a copy, edited with import settings, or imported (a folder with moveset.motbin). After the kind comes the file format: .tkmvst files and .motbin folders can both be put on a fighter (offline Practice).");
    {   // the commands for the selected file, also in the right-click menu
        const mvs::Entry* sel = MvsSelected(); const bool idle = !MvsBusy();
        ImGui::BeginDisabled(!sel || !idle);
        if (ImGui::SmallButton("Duplicate##mvsfb") && sel) MvsDuplicateJob(sel->path);
        Tip("Makes a copy of the selected file next to it, named '... (copy)'. Handy to try changes on a copy.");
        ImGui::SameLine(); if (ImGui::SmallButton("Rename...##mvsfb") && sel) MvsOpenOps(*sel, 1);
        Tip("Gives the selected file another name. Keep the start of the name (T8_, T7_ ...).");
        ImGui::SameLine(); if (ImGui::SmallButton("Delete...##mvsfb") && sel) MvsOpenOps(*sel, 2);
        Tip("Moves the selected file to the Recycle Bin after asking.");
        ImGui::EndDisabled();
        { const OfEnt* mfs = nullptr; if (libPickMot) for (const auto& f : ofList) if (f.name == ofSel) mfs = &f;
          ImGui::BeginDisabled(!sel && !mfs); ImGui::SameLine(); if (ImGui::SmallButton("What's inside...##mvsfb")) { if (libPickMot && mfs) ContOpenFolderWindow(*mfs); else if (sel) ContOpenFileWindow(*sel); } ImGui::EndDisabled();
          Tip("Opens a window that lists what the selected file or folder holds (moves, animations, move list ...) and where it lives, with buttons that open the folders."); }
        ImGui::BeginDisabled(!sel);
        ImGui::SameLine(); if (ImGui::SmallButton("Show in folder##mvsfb") && sel) MvsReveal(sel->path);
        Tip("Opens Explorer with the selected file highlighted.");
        ImGui::EndDisabled();
        ImGui::BeginDisabled(!idle || mvsLib.size() < 2);
        ImGui::SameLine(); if (ImGui::SmallButton("Find duplicates...##mvsfb")) MvsDupScanJob();
        Tip("Compares all the files in the library with each other and lists exact copies. A window then asks which to remove (they go to the Recycle Bin). Only reads the files until you confirm.");
        ImGui::EndDisabled();
        ImGui::SameLine(); ImGui::TextDisabled("(right-click a file or folder for more)");
    }
    DrawMvsFileDialogs(); DrawOfDialogs();
}
static void DrawMvsApply() {
    MvsCfg& m = Ex.mvs; const mvs::Entry* e = MvsSelected();
    ImGui::Separator();
    { const OfEnt* mf = nullptr; if (libPickMot) for (const auto& f : ofList) if (f.name == ofSel) mf = &f;
      if (mf) {   // a motbin folder is selected: the same buttons, but the moves are put on by the in-mod writer
        ImGui::Text("Selected: %s (motbin folder)", mf->name.c_str());
        if (ImGui::Checkbox("Practice / offline use only: I understand", &m.ack)) SaveAllSettings();
        Tip("Default ON. Untick it to lock the buttons below again. A moveset put on a character only exists on YOUR game, so never use this online.");
        const bool online = MvsOnlineNow(); const bool can = m.ack && !online && !MvsMotLibBusy() && mf->motOk;
        ImGui::BeginDisabled(!can);
        if (ImGui::Button("Apply to Player 1##mfa1")) MvsMotLibPut(*mf, 0);
        Tip("Puts this folder's moves on Player 1 (the left-side fighter) in the running game. Offline Practice only, and only on the same character the folder is for. It lasts until the game loads the character again.");
        ImGui::SameLine(); if (ImGui::Button("Apply to Player 2##mfa2")) MvsMotLibPut(*mf, 1);
        Tip("Puts this folder's moves on Player 2 (the right-side fighter).");
        ImGui::SameLine(); if (ImGui::Button("Apply to both##mfa3")) MvsMotLibPut(*mf, 2);
        Tip("Puts this folder's moves on Player 1 and then on Player 2 (each fighter must be the character the folder is for).");
        ImGui::EndDisabled();
        ImGui::BeginDisabled(online || MvsMotLibBusy());
        if (ImGui::Button("Put Player 1 back to its own moveset##mfr1")) MvsMotLibPut(*mf, 3);
        Tip("Undoes the folder's moves on Player 1.");
        ImGui::SameLine(); if (ImGui::Button("Put Player 2 back##mfr2")) MvsMotLibPut(*mf, 4);
        Tip("Undoes the folder's moves on Player 2.");
        ImGui::EndDisabled();
        if (online) ImGui::TextColored(ImVec4(1, 0.8f, 0.3f, 1), "An online match is running: use the Online practice tab for motbin folders.");
        else if (!mf->motOk) ImGui::TextColored(ImVec4(1, 0.6f, 0.4f, 1), "This folder's moveset.motbin does not look right, so it cannot be used.");
        else if (!m.ack) ImGui::TextColored(ImVec4(1, 0.8f, 0.3f, 1), "Tick the practice-only box to unlock the buttons.");
        for (const auto& r : MvsMotLibRes()) ImGui::TextColored(r.first > 0 ? ImVec4(0.45f, 0.9f, 0.55f, 1) : r.first < 0 ? ImVec4(1, 0.5f, 0.45f, 1) : ImVec4(0.7f, 0.7f, 0.7f, 1), "%s", r.second.c_str());
        ImGui::TextDisabled("The hotkeys and 'Check first' below belong to .tkmvst files; the key for Player 1 / Player 2 also works for a selected motbin folder.");
        return; } }
    if (e) ImGui::Text("Selected: %s", e->label.c_str()); else ImGui::TextDisabled("Pick a file in the list above.");
    if (ImGui::Checkbox("Practice / offline use only: I understand", &m.ack)) SaveAllSettings();
    Tip("Default ON. Untick it to lock the buttons below again.\nA moveset put on a character only exists on YOUR game. In an online match the other player's game does not have it, so the match falls out of step (desync) - and it is not allowed in ranked.\nThis chapter is for offline practice and training. It also refuses to apply anything while an online match is running.");
    const bool gameOk = e && mvs::GameCanApply(e->game);
    const bool can = MvsExeOk() && !MvsBusy() && e != nullptr && gameOk;
    ImGui::BeginDisabled(!can || !m.ack);
    if (ImGui::Button("Apply to Player 1")) MvsApplyJob(e->path, e->label, 0);
    Tip("Puts the selected moveset on Player 1 (the left-side fighter) in the running game. Do it in a practice or versus fight when both fighters are on screen.\nIt lasts until the game loads the character again (a new fight, a new round select, leaving the mode); then apply it again.");
    ImGui::SameLine(); if (ImGui::Button("Apply to Player 2")) MvsApplyJob(e->path, e->label, 1);
    Tip("Puts the selected moveset on Player 2 (the right-side fighter).");
    ImGui::SameLine(); if (ImGui::Button("Apply to both")) MvsApplyJob(e->path, e->label, 2);
    Tip("Puts the selected moveset on Player 1 and then on Player 2.");
    ImGui::EndDisabled();
    if (e && !gameOk) { ImGui::PushTextWrapPos(0.0f); ImGui::TextColored(ImVec4(1, 0.8f, 0.3f, 1), "This is a file for another game. It can be kept, duplicated and renamed here, but it cannot be put on a Tekken 8 fighter: the engine only converts Tekken 7 movesets to Tekken 8."); ImGui::PopTextWrapPos(); }
    else if (!m.ack && can) ImGui::TextColored(ImVec4(1, 0.8f, 0.3f, 1), "Tick the practice-only box to unlock the buttons.");
    if (ImGui::Checkbox("Check first (a harmless test before every swap)", &m.dryFirst)) SaveAllSettings();
    Tip("Default OFF. When on, the engine first tries the swap on a private copy of the game's memory and only then does it for real. Safer but slower. If the test fails, nothing is changed.");
    HotkeyRow("Key: selected moveset to Player 1", 24, &m.keyP1, "Unassigned by default. Press it while you play (overlay closed) and the moveset selected in the list is put on Player 1. Needs the practice-only box ticked and is refused in an online match. Pick the file in the list once each time you start the game.");
    HotkeyRow("Key: selected moveset to Player 2", 25, &m.keyP2, "Unassigned by default. The same for Player 2.");
    ImGui::Spacing();
    ImGui::TextUnformatted("Other quick actions:");
    ImGui::BeginDisabled(!MvsExeOk() || MvsBusy() || !m.ack);
    if (ImGui::Button("Put Player 1 back to its own moveset")) MvsRestoreJob(0);
    Tip("Applies the character's own file (the one built from the game's files) to Player 1 again. It needs 'Read the players now' first, and the character's file in the library.");
    ImGui::SameLine(); if (ImGui::Button("Put Player 2 back")) MvsRestoreJob(1);
    Tip("The same for Player 2.");
    if (ImGui::Button("Swap the movesets of Player 1 and Player 2")) MvsSwapPlayersJob();
    Tip("Player 1 gets Player 2's moveset and Player 2 gets Player 1's. Both are saved from the running game first, then put on the other player (temporary files are deleted).");
    ImGui::SameLine(); ImGui::BeginDisabled(!mvsSwapActive.load());
    if (ImGui::Button("Swap back")) MvsSwapPlayersJob(true);
    ImGui::EndDisabled();
    Tip("Undoes the last swap: each player gets their own moveset back. It works while the same fighters are still on screen after you swapped. If a new fight has loaded since, the game has already reset them and there is nothing to undo.");
    ImGui::EndDisabled();
}
static void DrawMvsRemember() {
    MvsCfg& m = Ex.mvs;
    ImGui::PushTextWrapPos(0.0f);
    ImGui::TextDisabled("A swap normally lasts until the game loads the fighter again (next fight). These options put your choice back for you. All off by default; the checking options appear once one is ticked. What you remember here works offline AND online: online it only changes your own fighter, and only while you and your opponent have both agreed on the Online practice tab (your opponent's mod then shows the same moveset on your fighter).");
    ImGui::PopTextWrapPos();
    if (ImGui::Checkbox("Remember what I put on each player", &m.remPlayers)) SaveAllSettings();
    Tip("Default OFF. Remembers the last moveset you applied to Player 1 and to Player 2 (separately) and puts it back automatically whenever that player's fighter is loaded again, for example in the next match, whichever character is picked.");
    ImGui::BeginDisabled(!m.remPlayers);
    ImGui::SameLine(); ImGui::SetNextItemWidth(ImGui::GetFontSize() * 9.0f);
    static const char* const which[] = {"Both players", "Player 1 only", "Player 2 only"};
    if (ImGui::Combo("##mvsremwhich", &m.remWhich, which, 3)) SaveAllSettings();
    Tip("Which players to remember. 'Player 1 only' leaves Player 2 alone, and the other way round.");
    ImGui::EndDisabled();
    if (ImGui::Checkbox("Remember what I put on each character", &m.remChars)) SaveAllSettings();
    Tip("Default OFF. Remembers the moveset you applied to a character (for example Jin with Kazuya's moves) and puts it back whenever that character is loaded, on either side. If a player rule above also applies, the player rule wins.");
    ImGui::TextUnformatted("Keep what is remembered:"); ImGui::SameLine(); ImGui::SetNextItemWidth(ImGui::GetFontSize() * 15.0f);
    static const char* const keep[] = {"Until the game restarts", "Also after the game restarts"};
    if (ImGui::Combo("##mvsremkeep", &m.remKeep, keep, 2)) SaveAllSettings();
    Tip("'Until the game restarts': the choices live only while the game is running, and the two 'Remember' ticks above switch themselves off again when the game starts, so nothing is remembered until you tick them. 'Also after the game restarts': they are saved to a small file (voice_moveset_memory.txt next to your settings) and come back next time.");
    if (m.remPlayers || m.remChars) {
        ImGui::Separator(); ImGui::TextUnformatted("How and when it checks");
        ImGui::TextUnformatted("Check:"); ImGui::SameLine(); ImGui::SetNextItemWidth(ImGui::GetFontSize() * 21.0f);
        static const char* const modes[] = {"In menus, loading and fights (default)", "Only in menus and loading", "Only during fights"};
        if (ImGui::Combo("##mvsremmode", &m.remMode, modes, 3)) SaveAllSettings();
        Tip("When the mod looks at the fighters to see if a new fight was loaded. 'Menus and loading' means no fighters are on screen yet; the mod cannot tell menus from a loading screen, so they are one choice.\n- Menus, loading and fights: the normal way; the moveset is put back as soon as the new fighters appear.\n- Only in menus and loading: during a fight it only peeks every 30 seconds, just to notice when the fight is over. Lightest during play.\n- Only during fights: in the menus it only peeks every 10 seconds. The moveset can arrive a few seconds late.");
        ImGui::BeginDisabled(m.remMode == 2);
        ImGui::TextUnformatted("In menus and loading, every:"); ImGui::SameLine(); ImGui::SetNextItemWidth(ImGui::GetFontSize() * 6.0f);
        static const char* const menuS[] = {"2 s", "3 s", "5 s", "10 s"};
        if (ImGui::Combo("##mvsremmenu", &m.remMenuIdx, menuS, 4)) SaveAllSettings();
        Tip("How often to look while no fighters are loaded. Default 2 s. Shorter = the moveset is back sooner once a fight loads; longer = less work. Nothing is being played here, so this is safe to keep short.");
        ImGui::EndDisabled();
        ImGui::BeginDisabled(m.remMode == 1);
        ImGui::TextUnformatted("During a fight, every:"); ImGui::SameLine(); ImGui::SetNextItemWidth(ImGui::GetFontSize() * 6.0f);
        static const char* const fightS[] = {"5 s", "10 s", "15 s", "30 s", "60 s"};
        if (ImGui::Combo("##mvsremfight", &m.remFightIdx, fightS, 5)) SaveAllSettings();
        Tip("How often to look while the fighters are loaded. Default 5 s, so the moveset is back within a few seconds of a new fight loading. Each look is a tiny background job at low priority. If you ever notice a stutter during a fight, choose a longer time (10, 15, 30 or 60 s) or the 'menus and loading' mode. A longer time only delays noticing that a fight ended; it does not stop the moveset coming back.");
        ImGui::EndDisabled();
        ImGui::TextUnformatted("Quick-rematch safeguard:"); ImGui::SameLine(); ImGui::SetNextItemWidth(ImGui::GetFontSize() * 6.0f);
        static const char* const guardS[] = {"3 s", "5 s", "8 s", "15 s", "30 s"};
        if (ImGui::Combo("##mvsremguard", &m.remGuardIdx, guardS, 5)) SaveAllSettings();
        Tip("After the mod puts a moveset back, this is how long it waits before it will believe the fighter was loaded again without a menu in between (for example a quick rematch with the same character). Default 8 s. Shorter catches faster rematches but could repeat a swap that did not take; longer is more cautious.");
        if (ImGui::Checkbox("Low priority: the game always comes first", &m.remLow)) SaveAllSettings();
        Tip("Default ON. Each look runs at below-normal priority so Windows gives the game the CPU first. Leave it on unless the moveset keeps arriving too late.");
        ImGui::Separator();
        if (!m.ack) { ImGui::PushTextWrapPos(0.0f); ImGui::TextColored(ImVec4(1, 0.8f, 0.3f, 1), "Tick the practice-only box above first: nothing is put back automatically until then."); ImGui::PopTextWrapPos(); }
        else ImGui::TextDisabled("Watching for new fights as set above. It never acts during an online match.");
        std::lock_guard lock(mvsMemMutex);
        bool any = false;
        for (int s = 0; s < 2; ++s) if (!mvsMemSlot[s].file.empty()) { any = true; ImGui::Text("Player %d: %s", s + 1, mvsMemSlot[s].label.c_str()); ImGui::SameLine(); if (ImGui::SmallButton((std::string("Forget##mvsfp") + std::to_string(s)).c_str())) { mvsMemSlot[s] = {}; } }
        long long drop = -1;
        for (const auto& kv : mvsMemChar) { any = true; const std::string nm = mvs::NameOfPlayerId(kv.first); ImGui::Text("%s: %s", nm.empty() ? ("character " + std::to_string(kv.first)).c_str() : nm.c_str(), kv.second.label.c_str()); ImGui::SameLine(); if (ImGui::SmallButton((std::string("Forget##mvsfc") + std::to_string(kv.first)).c_str())) drop = kv.first; }
        if (drop >= 0) mvsMemChar.erase(drop);
        if (!any) ImGui::TextDisabled("Nothing remembered yet. Apply a moveset to a player and it appears here.");
    }
    if (ImGui::Button("Forget everything remembered")) MvsMemForgetAll();
    Tip("Clears every remembered choice, and the saved file too.");
    ImGui::SameLine(); if (ImGui::Button("Reset these options##mvsrem")) { m.remPlayers = m.remChars = false; m.remWhich = 0; m.remKeep = 0; m.remMode = 0; m.remMenuIdx = 0; m.remFightIdx = 0; m.remGuardIdx = 2; m.remLow = true; SaveAllSettings(); }
    Tip("Puts these options back to off. Remembered choices are kept until you press 'Forget everything'.");
}
namespace rs { inline bool Rd(uintptr_t a, void* out, size_t n); }
static uintptr_t RsPlayerBase(int who);
static std::string MvsRowLabel(int s) {   // "Player 1: Jin (left)": the character read from the game and, when it reads cleanly, which side the fighter stands on
    std::string t = s == 0 ? "Player 1" : "Player 2";
    mvs::PlayerInfo p; { std::lock_guard lock(mvs::playersMutex); p = mvs::players[s]; }
    if (p.ok && p.chara >= 0) t += ": " + MvsCharText(p.chara);
    float x[2] = {0, 0}; bool ok = true;
    for (int q = 0; q < 2 && ok; ++q) { const uintptr_t b = RsPlayerBase(q); ok = b && rs::Rd(b + 0x3620, &x[q], 4) && std::isfinite(x[q]) && std::fabs(x[q]) < 100000.0f; }
    if (ok && std::fabs(x[0] - x[1]) > 1.0f) t += (x[s] < x[1 - s]) ? " (left)" : " (right)";
    return t;
}
static void MvsPresetActivate(int sc, int idx) {   // use preset idx of section sc (0 offline, 1 online) now
    MvsCfg& m = Ex.mvs; if (sc < 0 || sc > 1 || idx < 0 || idx >= m.preN[sc]) return;
    MvsRestoreClear();
    m.preAct[sc] = idx; for (auto& x : mvsMokuCur) x.clear(); for (auto& x : mvsMokuOnl) x.clear(); const uint64_t now = GetTickCount64();
    const int w = m.preWhere[sc];
    if (w != 1) for (int s = 0; s < 2; ++s) if (MvsOffMode(s) != 0) { if (MvsOffMode(s) == 1) MvsMokuRoll(s, false); mvsOnApplied[s].clear(); mvsOnReloadAt[s] = now; }   // offline: right now
    if (w != 0) { const int me = VoiceChat::localPlayerSlot.load(); if (me >= 0 && MvsOnlineNow() && MvsOnlineAgreed() && MvsChgAnyTime(me, true)) { mvsOnApplied[me].clear(); mvsOnReloadAt[me] = now; } else { for (auto& x : mvsOnApplied) x.clear(); } }   // online: right now only if changing mid-round is allowed, otherwise at the next load
    mvsNextPoll = 0; SaveAllSettings();
    const MvsPreset& pr = m.pre[sc][idx]; const mvs::Entry* e = MvsOnFind(MvsAscii(pr.file));
    Notify("MOVESET PRESET", ("Using: " + (pr.mode == 1 ? std::string("Mokujin (random)") : e ? e->label : pr.file)).c_str(), 3.0);
}
static void MvsRestoreNow() {   // "put my normal moveset back": my fighter online (and, through the message, on the opponent's screen), both fighters offline
    const bool online = MvsOnlineNow(); const int me = VoiceChat::localPlayerSlot.load();
    if (online) {
        if (!MvsOnlineAgreed() || me < 0) { Notify("MOVESETS", "No agreed online match right now, so there is nothing to put back.", 4.0); return; }
        mvsRestoreMine[me] = true; mvsOnApplied[me].clear();
    } else { for (int s = 0; s < 2; ++s) { mvsRestoreMine[s] = true; mvsOnApplied[s].clear(); } }
    mvsNextPoll = 0; Notify("MOVESETS", online ? "Putting your normal moveset back (within a couple of seconds)." : "Putting the normal movesets back (within a couple of seconds).", 3.0);
    gfx::LogLine(mvs::logMvs, "changer: restore pressed (%s)", online ? "online, my fighter" : "offline, both fighters");
}
static void MvsPresetStep(int sc, int dir) { const int n = Ex.mvs.preN[sc]; if (n <= 0) return; const int cur = Ex.mvs.preAct[sc]; MvsPresetActivate(sc, cur < 0 ? (dir > 0 ? 0 : n - 1) : (cur + dir + n) % n); }
static void MvsDrawBadge() {   // optional small label while a changer is in use: who is using what
    const uint64_t nowT = GetTickCount64(); const bool prev = mvsBadgePrevUntil > nowT;
    if (!Ex.mvs.badge && !prev) return;
    const bool online = MvsOnlineNow() && MvsOnlineAgreed(); const int me = VoiceChat::localPlayerSlot.load();
    // WHEN to show it. A fight is known from the engine part (a stale answer counts as no fight); without the engine part the old rule is used (a changer is in use, or an online match).
    const bool known = vfx::engineOk.load(); const bool fight = known ? vfx::FightNow() : (online || MvsChgAny());
    const bool offViable = !MvsOnlineNow() && MvsChgAny(), onlViable = online;   // a paired online opponent pauses the offline changer even when no online agreement exists: then nothing is shown
    const int when = std::clamp(Ex.mvs.badgeWhen, 0, 4);
    bool cond = false;
    switch (when) { case 0: cond = fight && (offViable || onlViable); break; case 1: cond = fight; break; case 2: cond = online || MvsChgAny(); break;
                    case 3: cond = fight && onlViable; break; default: cond = fight && offViable; break; }
    static bool latch = false; static std::string badgeWorld;   // once it has shown in this fight or warm-up it stays until you are back in the menu, even if you switch the changer off in the middle
    { const std::string w = t8e::StageWatch::WorldName(); if (w != badgeWorld) { badgeWorld = w; latch = false; } }   // a new level (loading screen, next match, rematch): look again whether a change is possible in this session
    if (when == 2) latch = false; else if (!fight) latch = false; else if (cond) latch = true;
    const bool real = Ex.mvs.badge && (when == 2 ? cond : (cond || (latch && fight)));
    if (!real && !prev) return;
    std::string t;
    if (!real) t = "PREVIEW:  Player 1: Reina using Zafina (22)   |   Player 2: Kazuya (own moveset)";
    else {
        auto desc = [&](int s) { mvs::PlayerInfo p; { std::lock_guard lock(mvs::playersMutex); p = mvs::players[s]; }
            std::string who = (p.ok && p.chara >= 0) ? MvsCharText(p.chara) : std::string("?");
            const std::string a = mvsOnApplied[s];
            auto withNum = [](const std::string& label) {   // "King" -> "King (4)": the number the game uses for that character, as for the fighter itself (a name that is not found stays as it is)
                std::string base = label; const size_t br = base.find(" ("); if (br != std::string::npos) base = base.substr(0, br);
                for (long long id = 0; id < 120; ++id) if (mvs::NameOfPlayerId(id) == base) return Ex.mvs.charNumOnly ? std::to_string(id) : label + " (" + std::to_string(id) + ")";
                return label; };
            return who + (a.empty() ? " (own moveset)" : a == "@own" ? " (own moveset, put back)" : " using " + withNum(a)); };
        if (online && me >= 0) t = "You: " + desc(me) + "   |   Opponent: " + desc(1 - me); else t = "Player 1: " + desc(0) + "   |   Player 2: " + desc(1);
    }
    ImFont* font = ImGui::GetFont(); const float fs = ImGui::GetFontSize() * std::clamp(Ex.mvs.badgeSize, 100, 400) / 100.0f;
    const ImVec2 sz = font->CalcTextSizeA(fs, FLT_MAX, 0.0f, t.c_str()); const ImVec2 ds = ImGui::GetIO().DisplaySize; const ImVec2 pos((ds.x - sz.x) * 0.5f, 10.0f);
    ImDrawList* dl = ImGui::GetForegroundDrawList(); dl->AddRectFilled(ImVec2(pos.x - 8, pos.y - 3), ImVec2(pos.x + sz.x + 8, pos.y + sz.y + 3), IM_COL32(0, 0, 0, 150), 4.0f); dl->AddText(font, fs, pos, IM_COL32(255, 255, 255, 230), t.c_str());
}
static void DrawMvsPresets(int sc) {   // up to 10 presets for the offline (sc 0) or online (sc 1) section
    MvsCfg& m = Ex.mvs; ImGui::PushID(sc * 1000 + 77);
    ImGui::TextUnformatted(sc == 0 ? "OFFLINE PRESETS (up to 10)" : "ONLINE PRESETS (up to 10)");
    Tip(sc == 0 ? "A preset is a ready-made choice for your fighter: Mokujin, or one moveset file. Press its Use button, or give it a key, to switch to it at any time. Default: used offline only. If an offline preset and an online preset are both in use and both apply in the same place (for example both set to 'offline and online'), the OFFLINE section wins."
                : "A preset is a ready-made choice for your own fighter online: Mokujin, or one moveset file. Press its Use button, or give it a key, to switch to it at any time. Default: used online only. If an offline preset and an online preset are both in use and both apply in the same place, the OFFLINE section wins.");
    MvsDim(sc == 0 ? "Used offline by default. If offline and online presets both apply in the same place, the offline section wins." : "Used online by default. If offline and online presets both apply in the same place, the offline section wins.");
    ImGui::SetNextItemWidth(-1); { const char* wh[] = {"Where this section's preset is used: offline only", "Where this section's preset is used: online only", "Where this section's preset is used: offline and online"}; if (ImGui::Combo("##prewhere", &m.preWhere[sc], wh, 3)) SaveAllSettings(); }
    Tip("Choose where the preset in use from this section applies. The offline section is the default for offline, the online section for online. If you set both sections to the same place and they hold different choices, the offline section's choice is used there.");
    for (int i = 0; i < m.preN[sc]; ++i) {
        ImGui::PushID(i); const bool act = m.preAct[sc] == i; const MvsPreset& pr = m.pre[sc][i]; const mvs::Entry* e = MvsOnFind(MvsAscii(pr.file));
        if (act) ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.2f, 0.55f, 0.3f, 1));
        if (ImGui::Button(act ? "In use" : "Use")) MvsPresetActivate(sc, i);
        if (act) ImGui::PopStyleColor();
        Tip("Switch to this preset now. Online, a moveset choice is applied at the next load unless changing in a round is allowed.");
        ImGui::SameLine(); ImGui::Text("%d. %s", i + 1, pr.mode == 1 ? "Mokujin (random)" : e ? e->label.c_str() : (pr.file + " (file not found)").c_str());
        ImGui::SameLine(); HotkeyRow("Key", 29 + sc * 10 + i, &m.preKey[sc][i], "Unassigned by default. Switches to this preset without opening the overlay.");
        ImGui::SameLine(); if (ImGui::SmallButton("Remove")) {
            for (int k = i; k + 1 < m.preN[sc]; ++k) { m.pre[sc][k] = m.pre[sc][k + 1]; m.preKey[sc][k] = m.preKey[sc][k + 1]; }
            m.pre[sc][m.preN[sc] - 1] = {}; m.preKey[sc][m.preN[sc] - 1] = 0; --m.preN[sc]; if (m.preAct[sc] == i) m.preAct[sc] = -1; else if (m.preAct[sc] > i) --m.preAct[sc]; SaveAllSettings(); ImGui::PopID(); break; }
        ImGui::PopID();
    }
    if (m.preN[sc] < 10) {
        static int addSel[2] = {-1, -1}; ImGui::SetNextItemWidth(-90);
        const int level = sc == 1 ? m.oppGames : 0;
        const mvs::Entry* ae = addSel[sc] >= 0 && addSel[sc] < static_cast<int>(mvsLib.size()) ? &mvsLib[addSel[sc]] : nullptr;
        if (ImGui::BeginCombo("##preadd", addSel[sc] == -2 ? "Mokujin (random)" : ae ? ae->label.c_str() : "Add a preset: choose Mokujin or a moveset...")) {
            if (ImGui::Selectable("Mokujin (random)", addSel[sc] == -2)) addSel[sc] = -2;
            for (size_t k = 0; k < mvsLib.size(); ++k) { const auto& e = mvsLib[k]; const int rk = MvsGameRank(e.file); if (rk > level || (rk > 0 && !mvs::GameCanApply(e.game))) continue; if (ImGui::Selectable((e.label + "##pa" + e.file).c_str(), addSel[sc] == static_cast<int>(k))) addSel[sc] = static_cast<int>(k); }
            ImGui::EndCombo(); }
        ImGui::SameLine(); ImGui::BeginDisabled(addSel[sc] == -1 || (addSel[sc] >= 0 && !ae));
        if (ImGui::Button("Add")) { MvsPreset p; if (addSel[sc] == -2) { p.mode = 1; } else { p.mode = 2; p.file = ae->file; } m.pre[sc][m.preN[sc]++] = p; addSel[sc] = -1; SaveAllSettings(); }
        ImGui::EndDisabled();
    } else MvsDim("10 presets: remove one to add another.");
    ImGui::BeginDisabled(m.preN[sc] == 0);
    if (ImGui::Button("< Previous")) MvsPresetStep(sc, -1);
    Tip("Switch to the previous preset in the list (it wraps round).");
    ImGui::SameLine(); HotkeyRow("Key", 50 + sc * 2, &m.stepKey[sc][0], "Unassigned by default. Previous preset.");
    if (ImGui::Button("Next >")) MvsPresetStep(sc, 1);
    Tip("Switch to the next preset in the list (it wraps round).");
    ImGui::SameLine(); HotkeyRow("Key", 51 + sc * 2, &m.stepKey[sc][1], "Unassigned by default. Next preset.");
    ImGui::EndDisabled();
    if (ImGui::Button("Stop using a preset")) { MvsRestoreClear(); m.preAct[sc] = -1; for (auto& x : mvsOnApplied) x.clear(); SaveAllSettings(); }
    Tip("Goes back to the choices set above. Nothing is removed.");
    ImGui::SameLine(); if (ImGui::Button("Reset these presets")) { for (int i = 0; i < 10; ++i) { m.pre[sc][i] = {}; m.preKey[sc][i] = 0; } m.preN[sc] = 0; m.preAct[sc] = -1; m.preWhere[sc] = sc == 0 ? 0 : 1; SaveAllSettings(); }
    Tip("Deletes this section's presets and their keys and puts 'where it is used' back to its default.");
    ImGui::PopID();
}
static void DrawMvsBadgeControls(const char* id) {   // the match label: on/off, when it shows, size, and number-only characters (the same settings in the offline and the online section)
    MvsCfg& m = Ex.mvs; ImGui::PushID(id);
    ImGui::TextDisabled("MATCH LABEL (both tickboxes are OFF by default)");
    if (ImGui::Checkbox("Show a small label in the match: what each side is using", &m.badge)) SaveAllSettings();
    Tip("Default OFF. Shows a label at the top of the screen with the character and moveset of each player. The same setting is in the offline section and the Online practice tab.");
    ImGui::BeginDisabled(!m.badge);
    { static const char* wn[] = {"Only when a moveset change is possible (default)", "In every fight and warm-up, until the main menu", "Always, also in the menus", "Only online, where a change is possible", "Only offline (warm-up, offline fights), where a change is possible"};
      ImGui::SetNextItemWidth(ImGui::GetFontSize() * 31.0f);
      if (ImGui::BeginCombo("When to show it##badgewhen", wn[std::clamp(m.badgeWhen, 0, 4)])) { for (int i = 0; i < 5; ++i) if (ImGui::Selectable(wn[i], i == m.badgeWhen)) { m.badgeWhen = i; SaveAllSettings(); } ImGui::EndCombo(); }
      Tip("When the label is drawn on the game screen.\n"
          "- Only when a moveset change is possible (default): in a warm-up or fight where one of your changers (Mokujin or a chosen moveset) is on offline, or in an online match where the online changer is agreed with your opponent. Not in the menus.\n"
          "- In every fight and warm-up, until the main menu: whenever a fight or warm-up is running, even with no changer on.\n"
          "- Always, also in the menus: the way it worked before (offline: whenever a changer is on).\n"
          "- Only online / Only offline: the same as the first choice, but only for that kind of match.\n"
          "Once it has appeared in a fight or warm-up it stays until you are back in the menu, even if you switch the changer off in the middle."); }
    ImGui::SameLine(); if (ImGui::SmallButton("R##badgewhenr")) { m.badgeWhen = 0; SaveAllSettings(); } Tip("Back to the default: only when a moveset change is possible.");
    ImGui::SetNextItemWidth(260); if (ImGui::SliderInt("Label size", &m.badgeSize, 100, 400, "%d%%")) SaveAllSettings();
    Tip("How big the label is: 100% is the normal text size, 400% is four times bigger. Default 170%.");
    ImGui::SameLine(); if (ImGui::SmallButton("Reset size")) { m.badgeSize = 170; SaveAllSettings(); }
    ImGui::EndDisabled();
    { const bool onP = mvsBadgePrevUntil > GetTickCount64();
      if (ImGui::Button(onP ? "Close the label preview##badgeprev" : (m.badgePrevKeep ? "Preview the label (stays on)##badgeprev" : "Preview the label (10 s)##badgeprev"))) mvsBadgePrevUntil = onP ? 0 : (m.badgePrevKeep ? UINT64_MAX : GetTickCount64() + 10000);
      Tip("Shows a sample label at the top of the game screen with your size, so you can set it up without being in a match. Works even when the tickbox above is off. Press again to close it.");
      ImGui::SameLine(); if (ImGui::Checkbox("Keep the preview on until I close it##badgeprevkeep", &m.badgePrevKeep)) { SaveAllSettings(); if (!m.badgePrevKeep && mvsBadgePrevUntil == UINT64_MAX) mvsBadgePrevUntil = GetTickCount64() + 10000; }
      Tip("OFF by default: the preview closes by itself after 10 seconds. ON: it stays until you press 'Close the label preview'. This tickbox belongs to this preview only."); }
    if (ImGui::Checkbox("Show characters as a number only (hide the names)", &m.charNumOnly)) SaveAllSettings();
    Tip("Default OFF: characters are shown with number and name, for example 'Jin (17)'. Tick it to show only the number the game uses.");
    ImGui::PopID();
}
static void DrawMvsChanger() {   // Mokujin / a chosen moveset per player, offline and online
    MvsCfg& m = Ex.mvs; MvsLibRefresh();
    ImGui::TextWrapped("OFFLINE (practice) settings. Changes a player's moveset by itself each time that fighter is loaded (or any time, if you choose). Each player is set separately, so a CPU or a human can have Mokujin (a random moveset) while the other keeps theirs. Everything is off by default and needs the practice-only box. Online has its own, separate choices (Mokujin, a moveset you choose, when it changes) in the Online practice tab; nothing here is used online.");
    ImGui::Separator(); DrawMvsBadgeControls("off"); ImGui::Separator();
    const char* modes[] = {"Off (keep the normal moveset)", "Mokujin: a random moveset", "A moveset I choose"};
    for (int s = 0; s < 2; ++s) {
        ImGui::PushID(s); ImGui::TextUnformatted(MvsRowLabel(s).c_str());
        ImGui::SetNextItemWidth(-1); if (ImGui::Combo("##chgmode", &m.chgMode[s], modes, 3)) { MvsRestoreClear(); mvsMokuCur[s].clear(); mvsOnApplied[s].clear(); SaveAllSettings(); }
        Tip("Default OFF. Mokujin picks a new random moveset each time this fighter loads. 'A moveset I choose' puts the file you pick below on this fighter each time it loads.");
        if (m.chgMode[s] == 2) {
            const mvs::Entry* ce = MvsOnFind(MvsAscii(m.chgPick[s])); const std::string cur = ce ? ce->label : std::string("(choose a file)");
            ImGui::SetNextItemWidth(-1);
            if (ImGui::BeginCombo("##chgpick", cur.c_str())) {
                for (const auto& e : mvsLib) { if (e.game != "T8" || e.t7) continue; if (ImGui::Selectable((e.label + "##c" + e.file).c_str(), e.file == m.chgPick[s])) { m.chgPick[s] = e.file; MvsRestoreClear(); mvsOnApplied[s].clear(); SaveAllSettings(); } }
                ImGui::EndCombo(); }
            
        }
        if (m.chgMode[s] == 1) { ImGui::TextDisabled("Mokujin now: %s", mvsMokuCur[s].empty() ? "-" : mvsMokuCur[s].c_str()); }
        ImGui::PopID();
    }
    if (ImGui::Button("Swap the Player 1 and Player 2 rows")) {
        std::swap(m.chgMode[0], m.chgMode[1]); std::swap(m.chgPick[0], m.chgPick[1]); std::swap(mvsMokuCur[0], mvsMokuCur[1]);
        for (auto& x : mvsOnApplied) x.clear(); SaveAllSettings(); }
    Tip("Moves everything set for Player 1 over to Player 2 and the other way round. Use it if you switch sides in the game. The character and side shown at the left of each row come from the running game: the side is worked out from where the fighters stand, so it only shows when that reads clearly.");
    ImGui::SetNextItemWidth(-1); { const char* tm[] = {"A moveset I choose: only when a fighter loads (loading, new match, rematch) - safest", "A moveset I choose: also any time, even in the middle of a round (risky)"}; if (ImGui::Combo("##mvsontiming", &m.onTiming, tm, 2)) SaveAllSettings(); }
    Tip("Mokujin is always rolled only when a fighter loads (loading screen, a new match, a rematch, just before round 1). A moveset you choose can also be changed on the fly, even in a round, if you pick the second option. The default changes a fighter only in the short moment after it was loaded: the mod looks every second or so while nothing is loaded and takes about 1 to 2 seconds to change a fighter. If the game loads the fighters again at the start of each round, that counts too (the log shows whether it does). Offline only: the online setting is in the Online practice tab.");
    ImGui::SetNextItemWidth(-1); { const char* dl[] = {"Wait after a fighter loads: none (fastest, as before)", "Wait after a fighter loads: 0.5 second (quick)", "Wait after a fighter loads: 1 second", "Wait after a fighter loads: 1.5 seconds", "Wait after a fighter loads: 2 seconds (default)", "Wait after a fighter loads: 3 seconds (slow)", "Wait after a fighter loads: 5 seconds (slowest)"}; if (ImGui::Combo("##mvsoffdelay", &m.offDelayIdx, dl, 7)) SaveAllSettings(); }
    Tip("OFFLINE only. How long the mod waits after a fighter has loaded before it puts the Mokujin or chosen moveset on it. A short wait lets the round intro start by itself; with none, a very fast change can make the intro hang (you had to press Start). Too long and the first moves of the round come with the old moveset. Default 2 seconds (your logs showed that 1 second was sometimes too early on the first fight after loading the game: the first apply failed, so it is now also tried again by itself, up to 2 times). There is no such setting online on purpose: both players' mods must act in step, and a different wait on each side could desync the match.");
    { const char* ti[] = {"When to put it on: right after the fighter loads (default)", "When to put it on: just before the round starts, after the intros (experimental)"};
      ImGui::SetNextItemWidth(-1); if (ImGui::Combo("##mvsoffintro", &m.offIntro, ti, 2)) SaveAllSettings();
      Tip("OFFLINE. Default: the moveset goes on soon after the fighter loads (see the wait above), while the intros play. EXPERIMENTAL second choice: the mod waits until the intros are over (it watches the game's frame counter restart for the second time after the load, at most 25 seconds), then applies. Good if the intros hang until you press Start. Limit: a swap takes about 5 seconds per fighter, so the first seconds of round 1 can still show the old moveset, and if the game never gives the signal (you skipped the intros) it applies after 25 seconds at the latest. Needs the game reading, which the mod switches on by itself for this.");
      if (ImGui::Checkbox("Online uses the same choice as offline", &m.onlIntroTied)) SaveAllSettings();
      Tip("Default ON. Online practice (the Online practice tab) follows the choice above. Untick it to choose a different timing for online. Online, both players' mods act in step, so the experimental timing is best tried with a friend who also has it set.");
      ImGui::BeginDisabled(m.onlIntroTied); const char* to[] = {"ONLINE: right after the fighter loads (default)", "ONLINE: just before the round starts, after the intros (experimental)"};
      ImGui::SetNextItemWidth(-1); if (ImGui::Combo("##mvsonlintro", &m.onlIntro, to, 2)) SaveAllSettings(); ImGui::EndDisabled();
      if (m.onlIntroTied) ImGui::TextDisabled("Greyed out: online follows the offline choice (tickbox above)."); }
    ImGui::TextDisabled("This page is paused by itself while an online match is paired (hover for details).");
    Tip("As soon as the game pairs you with an online opponent, everything set on THIS page (offline Mokujin, chosen movesets, remembered picks) is paused until that match ends, so the offline and online settings never fight over your fighter. This is always on, because changing your game against a real opponent without their agreement would desync the match. Online has its own changer in the Online practice tab.\nLimit: in a quick match the mod only knows it is online once the opponent is found. In the first moments of warm-up before that, your fighter can still carry an offline moveset until it loads again.");
    ImGui::SetNextItemWidth(-1); { const char* pool[] = {"Mokujin pool: the built movesets (Tekken 8 only)", "Mokujin pool: every file in my library (Tekken 8 only)"}; if (ImGui::Combo("##mvsmokupool", &m.mokuPool, pool, 2)) SaveAllSettings(); }
    Tip("The built movesets are the safest choice. This is the offline pool; online has its own.");
    if (ImGui::Checkbox("Mokujin: never the same moveset twice in a row", &m.mokuNoRepeat)) SaveAllSettings();
    ImGui::BeginDisabled(MvsBusy() || !MvsChgAny());
    if (ImGui::Button("Change now (roll again and apply)")) { MvsRestoreClear();
        for (int s = 0; s < 2; ++s) if (MvsChgMine(s, false)) { if (m.chgMode[s] == 1) MvsMokuRoll(s, false); mvsOnApplied[s].clear(); mvsOnReloadAt[s] = GetTickCount64(); }
        mvsNextPoll = 0; }
    ImGui::EndDisabled();
    Tip("Rolls a new Mokujin pick (or re-applies your chosen file) now and puts it on the fighter within a second or two. Offline only; online has its own button in the Online practice tab.");
    if (ImGui::Button("Put the normal movesets back##off")) MvsRestoreNow();
    Tip("Puts each character's own moveset back on both fighters now. It stays that way until a fighter loads again.");
    ImGui::SameLine(); HotkeyRow("Key", 49, &m.keyRestore, "Unassigned by default. Puts the normal moveset back without opening the overlay (the same key is used online).");
    ImGui::Separator(); DrawMvsPresets(0);
}
static void DrawMvsSwapTab() {
    ImGui::PushTextWrapPos(0.0f);
    ImGui::TextWrapped("Pick a character's moveset from your library and put it on Player 1 or Player 2 in the running game: for example Jin with Kazuya's moves. Swaps are for offline practice. They last until the game loads the character again.");
    ImGui::PopTextWrapPos();
    DrawMvsPlayers();
    if (ImGui::CollapsingHeader("YOUR MOVESET FILES AND SWAPPING", ImGuiTreeNodeFlags_DefaultOpen)) { DrawMvsLibraryList(ImGui::GetTextLineHeightWithSpacing() * 11); DrawMvsApply(); }
    if (ImGui::CollapsingHeader("OFFLINE MOVESET CHANGER: MOKUJIN AND RANDOM MOVES, EACH PLAYER")) DrawMvsChanger();
    if (ImGui::CollapsingHeader("REMEMBER MY CHOICES BETWEEN MATCHES  (offline and online)###mvsremsec")) DrawMvsRemember();
    DrawMvsLog();
    ImGui::Dummy(ImVec2(0, ImGui::GetTextLineHeight()));
    if (ImGui::Button("Reset this tab to defaults##mvsr1")) { MvsResetSwap(); MvsResetChanger(); }
    Tip("Puts this tab's options back to their defaults: practice-only box ticked, check-first off, the remember options off, list order and the filters. Your files and your the engine setup are kept.");
}

// ---------------------------------------------------------------- tab: Get movesets
static void DrawMvsGamePath() {   // where the game's data file is, with a search button for when it was moved
    const MvsTkInfo tk = MvsTk(); const bool own = !Ex.mvs.gameDir.empty();
    ImGui::PushTextWrapPos(0.0f); ImGui::TextDisabled("Game data file: %s", Utf8(tk.path).c_str()); ImGui::PopTextWrapPos();
    ImGui::TextColored(tk.ok ? ImVec4(0.45f, 0.9f, 0.55f, 1) : ImVec4(1, 0.45f, 0.4f, 1), "%s", tk.ok ? (own ? "found (the folder you chose)" : "found (automatic)") : "NOT found");
    Tip("tkdata.bin: the game's own data file, normally in TEKKEN 8\\Polaris\\Content\\Binary\\pak. The mod looks for it from where the running game is installed. If it says NOT found (for example the game folder was moved or is on another drive), press 'Scan for it'.");
    ImGui::BeginDisabled(MvsBusy());
    if (ImGui::SmallButton("Scan for it##mvsgp")) {
        const std::wstring f = mvs::TkdataScan();
        if (f.empty()) mvsGameMsg = "Not found by the scan. Press 'Choose folder...' and pick the 'pak' folder inside TEKKEN 8\\Polaris\\Content\\Binary.";
        else { Ex.mvs.gameDir = Utf8(std::filesystem::path(f).parent_path().wstring()); mvs::tkdataOverride = WidenUtf8(Ex.mvs.gameDir); SaveAllSettings(); mvsGameMsg = "Found: " + Utf8(f); MvsScanBuilds(); }
    }
    Tip("Looks for tkdata.bin in Steam's own list of game libraries and in the usual Steam folders on every drive of this PC. If it finds it, the folder is remembered.");
    ImGui::SameLine(); if (ImGui::SmallButton("Choose folder...##mvsgp")) PickAsync(23, tk.ok ? std::filesystem::path(tk.path).parent_path().wstring() : std::wstring());
    Tip("Pick the folder that holds tkdata.bin yourself (TEKKEN 8\\Polaris\\Content\\Binary\\pak).");
    ImGui::EndDisabled();
    if (own) { ImGui::SameLine(); if (ImGui::SmallButton("Use automatic##mvsgp")) { Ex.mvs.gameDir.clear(); mvs::tkdataOverride.clear(); SaveAllSettings(); mvsGameMsg = "Back to the automatic search."; MvsScanBuilds(); } Tip("Forgets the folder you chose and goes back to finding the file from the running game."); }
    if (!mvsGameMsg.empty()) { ImGui::PushTextWrapPos(0.0f); ImGui::TextDisabled("%s", mvsGameMsg.c_str()); ImGui::PopTextWrapPos(); }
}
static void DrawMvsGetTab() {
    MvsCfg& m = Ex.mvs; std::error_code ec;
    ImGui::TextWrapped("Movesets are files (.tkmvst) in your library. You can build one for every character straight from the game's own files, or save what a player has right now in the running game, or add files you were given.");
    if (ImGui::CollapsingHeader("BUILD MOVESETS FROM THE GAME'S OWN FILES", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::PushTextWrapPos(0.0f);
        ImGui::TextWrapped("This reads the game's data file and writes one moveset per character into your library. The game does not need to be running. It takes a minute or more, shows progress, and can be cancelled. Files that already exist are left alone (use 'Rebuild' to make them again).");
        ImGui::PopTextWrapPos();
        DrawMvsGamePath();
        const MvsTkInfo tk = MvsTk(); const bool tkOk = tk.ok;
        static bool all = true; static std::vector<char> pick;
        if (pick.size() != mvs::roster.size()) pick.assign(mvs::roster.size(), 0);
        ImGui::Checkbox("All characters", &all);
        Tip("Default ON. Untick it to choose only some characters (list appears below).");
        if (!all) {
            ImGui::BeginChild("##mvschars", ImVec2(0, ImGui::GetTextLineHeightWithSpacing() * 8.5f), true);
            if (ImGui::BeginTable("##mvschtbl", 3)) {
                for (size_t i = 0; i < mvs::roster.size(); ++i) { ImGui::TableNextColumn(); bool v = pick[i] != 0; ImGui::PushID(static_cast<int>(i)); if (ImGui::Checkbox(mvs::roster[i].name.c_str(), &v)) pick[i] = v ? 1 : 0; ImGui::PopID(); }
                ImGui::EndTable();
            }
            ImGui::EndChild();
            if (ImGui::SmallButton("Select all")) std::fill(pick.begin(), pick.end(), static_cast<char>(1));
            ImGui::SameLine(); if (ImGui::SmallButton("Select none")) std::fill(pick.begin(), pick.end(), static_cast<char>(0));
        }
        ImGui::SetNextItemWidth(360.0f); if (ImGui::Combo("File size", &m.codec, kMvsCodecName, 4)) SaveAllSettings();
        Tip("How the files are squeezed on disk. 'Small files' is best for almost everybody. The choice does not change how a moveset plays.");
        ImGui::SetNextItemWidth(360.0f); if (ImGui::Combo("Animations to include", &m.cats, kMvsCatsName, 3)) SaveAllSettings();
        Tip("A moveset is the list of moves plus the animations they play. The default, 'Everything', makes complete movesets (face and cloth/hair swing included) and bigger files. 'Body, hands and camera' is smaller and looks right in practice. 'Moves only' is tiny, but the moves then use whatever animations the character already has.");
        std::vector<std::string> codes, names;
        for (size_t i = 0; i < mvs::roster.size(); ++i) if (all || pick[i]) { codes.push_back(mvs::roster[i].code); names.push_back(mvs::roster[i].name); }
        ImGui::BeginDisabled(!MvsExeOk() || MvsBusy() || !tkOk || codes.empty());
        char b[80]; snprintf(b, sizeof b, "Build %d moveset file(s)", static_cast<int>(codes.size()));
        if (ImGui::Button(b)) MvsBuildJob(codes, names, m.cats, m.codec, false);
        Tip("Starts the build. Progress and a Cancel button show at the top of the page. Nothing in the game is touched.");
        ImGui::SameLine(); if (ImGui::Button("Rebuild everything")) MvsBuildAll(true, false);
        Tip("Use this after a game update. The movesets that were built from the game before are moved into the '_old' folder inside the library (never deleted) and new ones are built for ALL characters with the two choices above.");
        ImGui::EndDisabled();
        if (!tkOk) ImGui::TextColored(ImVec4(1, 0.8f, 0.3f, 1), "The buttons stay locked until the game data file is found (see 'Scan for it' above).");
        else if (!MvsExeOk()) ImGui::TextColored(ImVec4(1, 0.8f, 0.3f, 1), "The moveset engine was not found (see the Setup & help tab).");
        ImGui::Spacing();
        switch (mvsMadeState) {
            case 2: ImGui::TextColored(ImVec4(0.45f, 0.9f, 0.55f, 1), "Your built movesets match this version of the game (built %s).", mvsMadeDate.c_str()); break;
            case 3: ImGui::TextColored(ImVec4(1, 0.8f, 0.3f, 1), "The game was updated since your movesets were built (%s). Press 'Rebuild everything' to bring them up to date.", mvsMadeDate.c_str()); break;
            case 1: ImGui::TextDisabled("Not all characters are built from the game's files yet."); break;
            case 4: ImGui::TextDisabled("Cannot tell yet: the game data file was not found."); break;
            default: ImGui::TextDisabled("Not checked yet."); break;
        }
        ImGui::SameLine(); if (ImGui::SmallButton("Check now##mvsmade")) MvsScanBuilds();
        Tip("Compares the game's data file with the version your movesets were built from. A game update changes it. Reads two small files only.");
        MvsLibRefresh(); DrawMvsStorage(true);
    }
    if (ImGui::CollapsingHeader("BUILD FOR ONE FIGHTER, BOTH PLAYERS OR THE WHOLE ROSTER (.tkmvst, motbin folder or both)")) {
        ImGui::TextWrapped("Choose WHO to build and WHICH KIND of file, then press the button. Everything is built from the game's own files. The game only needs to be running for the two 'Player' choices (to see which fighters are on the screen).");
        static int who = 0, kind = 0, one = 0; static bool anims = false, repl = false, replTk = false;
        static const char* whoN[] = {"The whole roster", "One character I choose", "The fighter on Player 1", "The fighter on Player 2", "Both players' fighters"};
        static const char* kindN[] = {".tkmvst file (our usual way)", "Motbin folder (the other way)", "Both of them"};
        ImGui::SetNextItemWidth(280.0f); ImGui::Combo("Who to build##mbw", &who, whoN, 5);
        Tip("The whole roster, one character from the list, or the fighters standing on Player 1 and/or Player 2 right now (needs the game running with a fight loaded).");
        if (who == 1) { std::vector<const char*> it; for (const auto& f : mvs::roster) it.push_back(f.name.c_str()); one = std::clamp(one, 0, it.empty() ? 0 : static_cast<int>(it.size()) - 1); ImGui::SetNextItemWidth(280.0f); ImGui::Combo("Character##mbone", &one, it.data(), static_cast<int>(it.size())); }
        ImGui::SetNextItemWidth(280.0f); ImGui::Combo("Kind of file##mbk", &kind, kindN, 3);
        Tip(".tkmvst is one file per character in your library. A motbin folder goes in the game's Mods\\Movesets folder (moveset.motbin, move list, small file). 'Both' makes each.");
        if (kind != 0) { ImGui::Checkbox("Motbin folders: also copy the animations (250 to 380 MB each)##mba", &anims); Tip("Default OFF. The animations make a folder complete but are big: the whole roster needs around 10 GB. Without them the moveset still works and the fighter keeps its own animations."); }
        if (kind != 1) { ImGui::Checkbox(".tkmvst files: make again if they already exist##mbrt", &replTk); Tip("Default OFF: a .tkmvst that is already in the library is left alone. ON: the old file is moved into the library's _old folder (never deleted) and a new one is built. This is separate from the motbin tickbox below."); }
        if (kind != 0) { ImGui::Checkbox("Motbin folders: make again if they already exist##mbr", &repl); Tip("Default OFF: a folder that already has a moveset.motbin is left alone. ON: the files in that folder are made again (the folder itself stays). Separate from the .tkmvst tickbox above."); }
        std::vector<std::string> mc, mn; std::string whoNote;
        const auto addIdx = [&](int ix) { if (ix < 0 || ix >= static_cast<int>(mvs::roster.size())) return; for (const auto& c2 : mc) if (c2 == mvs::roster[ix].code) return; mc.push_back(mvs::roster[ix].code); mn.push_back(mvs::roster[ix].name); };
        if (who == 0) for (size_t i = 0; i < mvs::roster.size(); ++i) addIdx(static_cast<int>(i));
        else if (who == 1) addIdx(one);
        else { static int p1c = -1, p2c = -1; static double nextRead = 0; const double now = ImGui::GetTime(); if (now >= nextRead) { nextRead = now + 0.5; p1c = MotSlotRoster(0); p2c = MotSlotRoster(1); }
            if (who == 2 || who == 4) addIdx(p1c); if (who == 3 || who == 4) addIdx(p2c);
            if (who == 2 || who == 4) whoNote += "Player 1: " + (p1c >= 0 ? mvs::roster[p1c].name : std::string("not found")) + "   ";
            if (who == 3 || who == 4) whoNote += "Player 2: " + (p2c >= 0 ? mvs::roster[p2c].name : std::string("not found")); }
        if (!whoNote.empty()) ImGui::TextDisabled("%s", whoNote.c_str());
        const MvsTkInfo tk2 = MvsTk();
        ImGui::BeginDisabled(!MvsExeOk() || MvsBusy() || !tk2.ok || mc.empty());
        char b2[112]; snprintf(b2, sizeof b2, "Build %d character(s)##mbgo", static_cast<int>(mc.size()));
        if (ImGui::Button(b2)) MvsBuildMotbinJob(mc, mn, anims, repl, kind != 0, kind != 1, m.cats, m.codec, replTk);
        Tip("Reads the game's data file and writes what you chose. Progress and Cancel show at the top of the page. Nothing in the game is touched.");
        ImGui::EndDisabled();
        if (!tk2.ok) ImGui::TextColored(ImVec4(1, 0.8f, 0.3f, 1), "The button stays locked until the game data file is found (see 'Scan for it' above).");
        else if (mc.empty() && who >= 2) ImGui::TextColored(ImVec4(1, 0.8f, 0.3f, 1), "No fighter was found. Start a fight (offline Practice) so a character is loaded.");
    }
    if (ImGui::CollapsingHeader("BUILD AUTOMATICALLY WHEN THE GAME STARTS", ImGuiTreeNodeFlags_DefaultOpen)) {
        if (ImGui::Checkbox("Ask me to build when I first open this chapter, if nothing is built", &m.offer)) SaveAllSettings();
        Tip("Default ON. When the MOVESETS chapter is opened and your movesets are not built yet, a question appears at the top: Build now / Not now / Don't ask again. It only asks; nothing is built until you say yes. It does not appear when the automatic build below is ticked.");
        if (ImGui::Checkbox("Build all movesets when the game starts, if they are not built yet", &m.autoBuild)) SaveAllSettings();
        Tip("Default OFF. When on, a short while after the game starts the mod checks your library. If the characters are not built from the game's files yet, it builds them by itself in the background (low priority, so the game keeps its speed) using the choices below. It never runs during an online match. Only reads the game's files.");
        ImGui::BeginDisabled(!m.autoBuild);
        ImGui::SetNextItemWidth(360.0f); if (ImGui::Combo("What to build##auto", &m.autoCats, kMvsCatsName, 3)) SaveAllSettings();
        Tip("The same choice as 'Animations to include' above, but for the automatic build. Default 'Everything' (complete movesets, bigger files); 'Body, hands and camera' is smaller; 'Moves only' is tiny.");
        ImGui::SetNextItemWidth(360.0f); if (ImGui::Combo("File size##auto", &m.autoCodec, kMvsCodecName, 4)) SaveAllSettings();
        Tip("How the automatic build squeezes the files on disk. 'Small files' suits almost everybody.");
        static const char* const upd[] = {"Only tell me (a message at the start)", "Rebuild by itself (old files go to the _old folder)"};
        ImGui::SetNextItemWidth(360.0f); if (ImGui::Combo("When the game was updated##auto", &m.autoUpd, upd, 2)) SaveAllSettings();
        Tip("Every start the mod compares the game's data file with the version your movesets were built from. If a patch changed it: 'Only tell me' shows a message and you rebuild when you like; 'Rebuild by itself' builds new ones in the background. Older files are moved aside, never deleted.");
        ImGui::EndDisabled();
        if (m.autoBuild) DrawMvsStorage(false);
        if (!m.autoBuild) ImGui::TextDisabled("(off: nothing is built by itself. The check of whether a patch outdated your movesets still runs and only shows a message.)");
        if (ImGui::Button("Reset the automatic options##mvsauto")) { m.offer = true; m.autoBuild = false; m.autoCats = 1; m.autoCodec = 0; m.autoUpd = 0; SaveAllSettings(); }
        Tip("Automatic building off, the first-run question back on, and the three choices back to their defaults.");
    }
    if (ImGui::CollapsingHeader("SAVE A PLAYER'S MOVESET FROM THE RUNNING GAME", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::TextWrapped("Saves the moveset Player 1 or Player 2 has right now into your library, with the time in the name. Handy to keep a moveset you built in the engine's editor, or before you swap. Uses the 'Animations to include' choice above.");
        ImGui::BeginDisabled(!MvsExeOk() || MvsBusy());
        if (ImGui::Button("Save Player 1's moveset")) MvsSaveSlotJob(0);
        Tip("Needs the game running with the fighters on screen. Only reads the game.");
        ImGui::SameLine(); if (ImGui::Button("Save Player 2's moveset")) MvsSaveSlotJob(1);
        Tip("The same for Player 2.");
        ImGui::EndDisabled();
        if (ImGui::Checkbox("Skip animations the game has not loaded", &m.noArchive)) SaveAllSettings();
        Tip("Default OFF (animations that are not loaded are read from the data file, so the saved moveset is complete). Tick it for smaller files and faster saving: animations that are not loaded are left out. Used by the two save buttons above.");
    }
    if (ImGui::CollapsingHeader("ADD FILES YOU ALREADY HAVE")) {
        ImGui::TextWrapped("Moveset files from other people or from the full editor can be copied into the library. You can also just drop them into the library folder.");
        ImGui::BeginDisabled(MvsBusy()); if (ImGui::Button("Add a moveset file...")) PickAsync(19, MvsLibDir()); ImGui::EndDisabled();
        Tip("Choose a .tkmvst file; a copy goes into the library.");
        ImGui::SameLine(); if (ImGui::Button("Open library folder##mvsg")) { std::filesystem::create_directories(MvsLibDir(), ec); const std::wstring d = MvsLibDir(); ShellExecuteW(nullptr, L"open", d.c_str(), nullptr, nullptr, SW_SHOWNORMAL); }
        Tip("Opens the folder that holds your moveset files.");
    }
    DrawMvsLog();
    ImGui::Dummy(ImVec2(0, ImGui::GetTextLineHeight()));
    if (ImGui::Button("Reset this tab to defaults##mvsr2")) MvsResetGet();
    Tip("File size, animations, the skip option, the automatic-build options and the game data folder back to their defaults (the game data file is searched for automatically again).");
}

// ---------------------------------------------------------------- tab: Preview, convert & edit
static void DrawMvsToolsTab() {
    MvsCfg& m = Ex.mvs; std::error_code ec;
    if (ImGui::CollapsingHeader("PLAY A MOVE (PREVIEW)", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::TextWrapped("Makes a fighter do one move straight away, so you can see what a moveset's move looks like. You need the move's number (row number, or an alias like 0x8001) from the engine's move list.");
        static int slot = 0; static char mv[24] = "0x8001";
        ImGui::RadioButton("Player 1##mvspv", &slot, 0); ImGui::SameLine(); ImGui::RadioButton("Player 2##mvspv", &slot, 1);
        ImGui::SetNextItemWidth(140.0f); ImGui::InputText("Move number", mv, sizeof mv);
        Tip("A whole number (for example 1234) or a hexadecimal one starting with 0x (for example 0x8001).");
        std::wstring mw; const bool mvOk = MvsParseMove(mv, mw);
        if (!mvOk) ImGui::TextColored(ImVec4(1, 0.8f, 0.3f, 1), "That is not a move number.");
        const mvs::Entry* e = MvsSelected();
        ImGui::BeginDisabled(!MvsExeOk() || MvsBusy() || !mvOk || !m.ack);
        if (ImGui::Button("Play it now on the fighter")) { if (MvsSwapAllowed()) { const std::wstring slotW = std::to_wstring(slot); const std::wstring mm = mw; MvsStart("Play a move", [=](mvs::Ctx& c) { mvs::Json j; if (c.Run("playing the move", {L"queue-t8", slotW, mm}, 60000, &j).ok) c.Say("The move is queued; it plays when the fighter is free."); }); } }
        Tip("Queues the move on the fighter's CURRENT moveset. The fighter does it as soon as he or she can.");
        ImGui::BeginDisabled(e == nullptr);
        ImGui::SameLine(); if (ImGui::Button("Apply the selected file, then play it")) { if (MvsSwapAllowed() && e) { const std::wstring slotW = std::to_wstring(slot), mm = mw, file = e->path; MvsStart("Preview a move from a file", [=](mvs::Ctx& c) { mvs::Json j; if (c.Run("applying and playing", {L"preview-t8", file, slotW, mm}, 240000, &j).ok) { c.Say("Applied, and the move is queued."); mvs::ReadPlayers(c); } }); } }
        Tip("Puts the file selected on the Library & swap tab on the fighter and then plays the move. The moveset STAYS on the fighter afterwards.");
        ImGui::EndDisabled(); ImGui::EndDisabled();
        if (!m.ack) ImGui::TextDisabled("(Locked until the practice-only box on the Library & swap tab is ticked.)");
    }
    if (ImGui::CollapsingHeader("CONVERT A TEKKEN 7 MOVESET TO TEKKEN 8", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::TextWrapped("Tekken 7 movesets can be applied directly (they are converted on the way). Converting first makes a normal Tekken 8 file you can keep, check and edit. Moves and effects that Tekken 8 has no equivalent for are dropped, so a conversion is never perfect.");
        const mvs::Entry* e = MvsSelected(); const bool t7 = e && e->t7;
        if (e && !t7) ImGui::TextDisabled("The selected file is not a Tekken 7 file (its name does not start with T7_).");
        ImGui::BeginDisabled(!MvsExeOk() || MvsBusy() || !e || !t7);
        if (ImGui::Button("Convert the selected file")) {
            const std::wstring in = e->path, lib = MvsLibDir(); const std::string codec = kMvsCodecArg[std::clamp(m.codec, 0, 3)];
            const std::wstring stem = std::filesystem::path(in).stem().wstring();
            MvsStart("Convert to Tekken 8", [=](mvs::Ctx& c) {
                std::wstring base = stem; if (base.size() > 3 && (base.compare(0, 3, L"T7_") == 0 || base.compare(0, 3, L"t7_") == 0)) base = L"T8_" + base.substr(3);
                const auto out = mvs::UniquePath(lib, base + L" (converted)", L".tkmvst");
                mvs::Json j; if (c.Run("converting", {L"convert-t8", in, out.wstring(), mvs::W(codec)}, 300000, &j).ok) c.Say("Converted: " + mvs::U8(out.filename().wstring()));
            });
        }
        ImGui::EndDisabled();
        Tip("Writes a new Tekken 8 file next to the original (the original stays). Only works on a Tekken 7 file (its name starts with T7_); the button is greyed out for anything else. The 'File size' choice on the Get movesets tab is used.");
    }
    if (ImGui::CollapsingHeader("EDIT A MOVESET (THE ENGINE'S EDITOR)", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::TextWrapped("Editing moves, frame data and cancels is done in the engine's own editor window. Here you can open it with the selected file. In that editor, small changes show in the running game at once, and Ctrl+S saves.");
        const mvs::Entry* e = MvsSelected();
        ImGui::BeginDisabled(!MvsExeOk() || e == nullptr);
        if (ImGui::Button("Open the selected file in the editor")) { const std::wstring exe = MvsExe(), dir = MvsExeDir(), arg = mvs::QuoteArg(e->path); ShellExecuteW(nullptr, L"open", exe.c_str(), arg.c_str(), dir.c_str(), SW_SHOWNORMAL); }
        Tip("Starts the engine with this file open in its editor. It opens as its own window (outside the game).");
        ImGui::EndDisabled();
        ImGui::SameLine(); ImGui::BeginDisabled(!MvsExeOk());
        if (ImGui::Button("Open the full editor")) { const std::wstring exe = MvsExe(), dir = MvsExeDir(); ShellExecuteW(nullptr, L"open", exe.c_str(), nullptr, dir.c_str(), SW_SHOWNORMAL); }
        Tip("Starts the full editor normally, with all its own menus.");
        ImGui::EndDisabled();
    }
    ImGui::Dummy(ImVec2(0, ImGui::GetTextLineHeight()));
    DrawMvsLog();
}

// ---------------------------------------------------------------- tab: Game data (take things out of the game's own files)
static std::wstring MvsDataDir() { return (SettingsDir() / "game_data").wstring(); }
static std::string mvsDataMsg;
static void DrawMvsDataTab() {
    std::error_code ec;
    ImGui::TextWrapped("Take data out of the game's own files into normal folders, for study or for making movesets. Nothing here touches the running game and the game does not need to be running. Results go to the 'game_data' folder next to your settings, each run in its own new folder.");
    const std::wstring tk = MvsTk().path; const bool tkOk = MvsTk().ok;
    DrawMvsGamePath();
    if (ImGui::CollapsingHeader("ANIMATIONS OF THE CHARACTERS", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::TextWrapped("Writes every animation of the chosen characters as separate files (.panm) into a new folder. Large: all characters can be several gigabytes.");
        static bool all = false; static std::vector<char> pick;
        if (pick.size() != mvs::roster.size()) pick.assign(mvs::roster.size(), 0);
        ImGui::Checkbox("All characters##dataanim", &all);
        Tip("Default OFF. Tick it to take every character (slow, very big). Otherwise choose below.");
        if (!all) {
            ImGui::BeginChild("##mvsdatachars", ImVec2(0, ImGui::GetTextLineHeightWithSpacing() * 8.5f), true);
            if (ImGui::BeginTable("##mvsdatatbl", 3)) {
                for (size_t i = 0; i < mvs::roster.size(); ++i) { ImGui::TableNextColumn(); bool v = pick[i] != 0; ImGui::PushID(static_cast<int>(i)); if (ImGui::Checkbox(mvs::roster[i].name.c_str(), &v)) pick[i] = v ? 1 : 0; ImGui::PopID(); }
                ImGui::EndTable();
            }
            ImGui::EndChild();
            if (ImGui::SmallButton("Select none##data")) std::fill(pick.begin(), pick.end(), static_cast<char>(0));
        }
        std::string codes; int n = 0;
        for (size_t i = 0; i < mvs::roster.size(); ++i) if (!all && pick[i]) { if (!codes.empty()) codes += ","; codes += mvs::roster[i].code; ++n; }
        ImGui::BeginDisabled(!MvsExeOk() || MvsBusy() || !tkOk || (!all && n == 0));
        char b[80]; snprintf(b, sizeof b, all ? "Extract the animations of ALL characters" : "Extract the animations of %d character(s)", n);
        if (ImGui::Button(b)) {
            const std::wstring out = (std::filesystem::path(MvsDataDir()) / (L"animations_" + mvs::TimeStamp4())).wstring(); const std::string cs = all ? std::string() : codes;
            mvsDataMsg = "Extracting into: " + Utf8(out);
            MvsStart("Extract animations from the game's files", [=](mvs::Ctx& c) {
                std::error_code e2; std::filesystem::create_directories(MvsDataDir(), e2);
                std::vector<std::wstring> args = {L"extract-disk-animations-t8", tk, out}; if (!cs.empty()) args.push_back(mvs::W(cs));
                mvs::Json j; const mvs::Outcome o = c.Run("extracting animations (can take several minutes)", args, 3600000, &j);
                if (o.ok) c.Say("Done. Folder: " + mvs::U8(out));
            });
        }
        ImGui::EndDisabled();
        Tip("Starts the extraction. Progress and a Cancel button show at the top of the page. Cancelling keeps what was already written.");
    }
    if (ImGui::CollapsingHeader("ONE FILE OUT OF THE GAME'S DATA", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::TextWrapped("Reads one file by its path inside the game's data archive and saves it decrypted. You need to know the path (for example from the list below).");
        static char vfs[256] = "";
        ImGui::SetNextItemWidth(420.0f); ImGui::InputText("Path inside the archive", vfs, sizeof vfs);
        Tip("The file's path as it appears inside the game's data, for example a folder/file name. Use the list of characters or an earlier extraction to learn paths.");
        ImGui::BeginDisabled(!MvsExeOk() || MvsBusy() || !tkOk || vfs[0] == 0);
        if (ImGui::Button("Save this file")) {
            const std::string v = vfs; std::wstring name = mvs::SafeName(mvs::W(mvs::FileOf(v))); if (name.empty()) name = L"file";
            const std::wstring dir = (std::filesystem::path(MvsDataDir()) / L"files").wstring();
            MvsStart("Read one game file", [=](mvs::Ctx& c) {
                std::error_code e2; std::filesystem::create_directories(dir, e2);
                const auto out = mvs::UniquePath(dir, name, L"");
                mvs::Json j; if (c.Run("reading the file", {L"read-tkdata-t8", tk, mvs::W(v), out.wstring()}, 300000, &j).ok) c.Say("Saved: " + mvs::U8(out.wstring()));
            });
        }
        ImGui::EndDisabled();
        Tip("Writes the file into the game_data/files folder. A name that already exists is never overwritten.");
    }
    if (ImGui::CollapsingHeader("LIST THE CHARACTERS IN THE GAME'S DATA")) {
        ImGui::TextWrapped("Asks the engine which character movesets exist in the game's data and which fighter number each has. The answer is shown in the 'Details' box at the top of the page.");
        ImGui::BeginDisabled(!MvsExeOk() || MvsBusy() || !tkOk);
        if (ImGui::Button("List the characters")) MvsStart("List the characters in the game's data", [=](mvs::Ctx& c) {
            mvs::Json j; const mvs::Outcome o = c.Run("reading the game's data", {L"roster-t8", tk}, 300000, &j);
            if (o.ok) c.Say("Done: " + std::to_string(j.Count("characters") ? j.Count("characters") : j.Count("roster")) + " entries. Open the Details box for the full list.");
        });
        ImGui::EndDisabled();
        Tip("Only reads the game's data file.");
    }
    if (!mvsDataMsg.empty()) ImGui::TextDisabled("%s", mvsDataMsg.c_str());
    ImGui::BeginDisabled(false);
    if (ImGui::Button("Open the game_data folder")) { std::filesystem::create_directories(MvsDataDir(), ec); const std::wstring d = MvsDataDir(); ShellExecuteW(nullptr, L"open", d.c_str(), nullptr, nullptr, SW_SHOWNORMAL); }
    Tip("Opens the folder where all extracted data is written.");
    ImGui::EndDisabled();
    ImGui::SameLine(); if (ImGui::Button("Reset this tab##mvsdatareset")) mvsDataMsg.clear();
    Tip("Clears this tab's message. Extracted files stay on disk (delete the folder yourself if you want the space back). Choices on this tab are not saved, so they start fresh each time the game starts.");
    ImGui::Dummy(ImVec2(0, ImGui::GetTextLineHeight()));
    DrawMvsLog();
}

// ---------------------------------------------------------------- tab: Check & profile (inspect a file, change how it is imported)
static std::string mvsProfMsg;
static void DrawMvsProfileTab() {
    const mvs::Entry* e = MvsSelected();
    ImGui::TextWrapped("Look inside a moveset file and set how the game treats it when it is applied. Works on the file selected on the Library & swap tab and never changes the original: changes go into a new copy next to it. None of this touches the running game.");
    ImGui::TextDisabled("Selected file: %s", e ? e->file.c_str() : "(none - select one on the Library & swap tab)");
    if (ImGui::CollapsingHeader("LOOK INSIDE THE FILE", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::BeginDisabled(!MvsExeOk() || MvsBusy() || !e);
        if (ImGui::Button("Inspect")) { const std::wstring f = e->path; MvsStart("Inspect a moveset file", [=](mvs::Ctx& c) { mvs::Json j; const mvs::Outcome o = c.Run("reading the file", {L"inspect", f}, 120000, &j); if (o.ok) c.Say("Done. The details are in the Details box."); }); }
        Tip("Shows what the file is: its container, compression and who made it. The answer appears in the 'Details' box at the top of the page.");
        ImGui::SameLine(); if (ImGui::Button("Check for problems")) { const std::wstring f = e->path; MvsStart("Check a moveset file", [=](mvs::Ctx& c) { mvs::Json j; const mvs::Outcome o = c.Run("checking the file", {L"validate", f}, 180000, &j); if (o.ok) c.Say("The file passed the checks."); }); }
        Tip("Checks the file's layout and that its references point at real things. A file that fails here may crash or misbehave when applied.");
        ImGui::SameLine(); if (ImGui::Button("Show how it is imported")) { const std::wstring f = e->path; MvsStart("Show the import settings", [=](mvs::Ctx& c) { mvs::Json j; const mvs::Outcome o = c.Run("reading the file", {L"profile", f}, 120000, &j); if (o.ok) c.Say("Done. The settings are in the Details box."); }); }
        Tip("Shows the import settings stored in the file (who it acts as, body type and so on).");
        ImGui::EndDisabled();
    }
    if (ImGui::CollapsingHeader("EDIT THE MOVES YOURSELF (ADVANCED)")) {
        ImGui::PushTextWrapPos(0.0f);
        ImGui::TextUnformatted("The engine that comes with the mod is a full editor. Its own window can list and edit every move of a file: names, lengths, properties (including Heat and Rage), cancels, pushback and more.");
        ImGui::TextColored(ImVec4(1, 0.8f, 0.3f, 1), "Work on a copy (use Duplicate on the Library tab first). The editor can also connect to the running game, so use it offline only.");
        ImGui::PopTextWrapPos();
        ImGui::BeginDisabled(!MvsExeOk());
        if (ImGui::Button("Open the full editor")) ShellExecuteW(nullptr, L"open", MvsExe().c_str(), nullptr, MvsExeDir().c_str(), SW_SHOWNORMAL);
        ImGui::EndDisabled();
        Tip("Opens the engine's own window, separate from the game. Open your moveset library folder from there. The mod does not control that window.");
    }
    if (ImGui::CollapsingHeader("CHANGE HOW IT IS IMPORTED (MAKES A COPY)", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::TextWrapped("These options are stored in the copy and used when you apply it. 'Game decides' leaves the choice to the game, which is the normal behaviour.");
        static int gender = 0, body = 0, heat = 0, flags = 0, stage = 0, special = 0, effects = 0;
        static const char* const gName[] = {"Like the target character", "Male", "Female"}; static const char* const gArg[] = {"target", "male", "female"};
        static const char* const bName[] = {"Game decides", "Normal", "Big", "Bear"}; static const char* const bArg[] = {"game", "normal", "big", "bear"};
        static const char* const tri[] = {"Leave as it is", "Off", "On"};
        ImGui::SetNextItemWidth(260.0f); ImGui::Combo("Gender", &gender, gName, 3);
        Tip("Which gender's animations and effects the moveset uses. Default: like the character it is applied to.");
        ImGui::SetNextItemWidth(260.0f); ImGui::Combo("Body type", &body, bName, 4);
        Tip("Body size class the moveset assumes. Default: the game decides.");
        ImGui::SetNextItemWidth(260.0f); ImGui::Combo("Rage / heat state", &heat, tri, 3);
        Tip("In-heat flag stored with the moveset (the engine's 'in_heat' option). 'Leave as it is' does not write it.");
        ImGui::SetNextItemWidth(260.0f); ImGui::Combo("Clear story flags", &flags, tri, 3);
        Tip("The engine's 'flags_clear' option. 'Leave as it is' does not write it.");
        ImGui::SetNextItemWidth(260.0f); ImGui::Combo("Story-mode effects", &effects, tri, 3);
        Tip("The engine's 'story_effects' option. 'Leave as it is' does not write it.");
        ImGui::SetNextItemWidth(260.0f); ImGui::Combo("Special modes", &special, tri, 3);
        Tip("The engine's 'special_modes' option. 'Leave as it is' does not write it.");
        ImGui::SetNextItemWidth(260.0f); ImGui::Combo("Stage option", &stage, tri, 3);
        Tip("The engine's 'stage' option. 'Leave as it is' does not write it.");
        ImGui::BeginDisabled(!MvsExeOk() || MvsBusy() || !e);
        if (ImGui::Button("Make a copy with these settings")) {
            std::vector<std::wstring> kv;
            if (gender) kv.push_back(L"gender=" + mvs::W(gArg[gender])); if (body) kv.push_back(L"body=" + mvs::W(bArg[body]));
            const auto tri01 = [&](const wchar_t* k, int v) { if (v) kv.push_back(std::wstring(k) + (v == 2 ? L"=1" : L"=0")); };
            tri01(L"in_heat", heat); tri01(L"flags_clear", flags); tri01(L"story_effects", effects); tri01(L"special_modes", special); tri01(L"stage", stage);
            const std::wstring in = e->path, lib = MvsLibDir(); const std::wstring stem = std::filesystem::path(in).stem().wstring();
            if (kv.empty()) mvsProfMsg = "Nothing to change: every option is on its default.";
            else { mvsProfMsg.clear(); MvsStart("Make a copy with new import settings", [=](mvs::Ctx& c) {
                const auto out = mvs::UniquePath(lib, stem + L" (settings)", L".tkmvst");
                std::vector<std::wstring> args = {L"set-profile", in, out.wstring()}; args.insert(args.end(), kv.begin(), kv.end());
                mvs::Json j; if (c.Run("writing the copy", args, 120000, &j).ok) c.Say("Saved a copy: " + mvs::U8(out.filename().wstring()) + " (it shows up in the library).");
            }); mvsLibForce = true; }
        }
        ImGui::EndDisabled();
        Tip("Writes a new file next to the selected one with these options stored. The original is not changed. Apply the copy from the Library & swap tab.");
        if (!mvsProfMsg.empty()) ImGui::TextColored(ImVec4(1, 0.8f, 0.3f, 1), "%s", mvsProfMsg.c_str());
        if (ImGui::Button("Reset this tab##mvsprofreset")) { gender = body = heat = flags = stage = special = effects = 0; mvsProfMsg.clear(); }
        Tip("Every option above back to its default. Choices on this tab are not saved; they also start fresh each time the game starts.");
    }
    ImGui::Dummy(ImVec2(0, ImGui::GetTextLineHeight()));
    DrawMvsLog();
}

// ---------------------------------------------------------------- tab: Research (a small Cheat-Engine-style explorer inside the game process; mostly read-only)
namespace rs {
inline uintptr_t ModBase() { return reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)); }
inline bool Rd(uintptr_t a, void* out, size_t n) { SIZE_T got = 0; return a && ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<LPCVOID>(a), out, n, &got) && got == n; }
inline bool Wr(uintptr_t a, const void* in, size_t n) { SIZE_T got = 0; return a && WriteProcessMemory(GetCurrentProcess(), reinterpret_cast<LPVOID>(a), in, n, &got) && got == n; }
inline std::vector<uintptr_t> ParseHexList(const char* t) {
    std::vector<uintptr_t> v; const char* p = t;
    while (*p) { while (*p && !std::isxdigit(static_cast<unsigned char>(*p))) ++p; if (!*p) break; char* e = nullptr; const unsigned long long x = std::strtoull(p, &e, 16); if (e == p) break; v.push_back(static_cast<uintptr_t>(x)); p = e; }
    return v;
}
inline uintptr_t Chain(const std::vector<uintptr_t>& trail) {   // module + first offset, read a pointer; then each next offset is added and read (same rule as the mod's own reader)
    uintptr_t a = ModBase(); if (trail.empty()) return 0;
    for (size_t i = 0; i < trail.size(); ++i) { if (!a) return 0; uintptr_t n = 0; if (!Rd(a + trail[i], &n, sizeof n)) return 0; a = n; }
    return a;
}
constexpr size_t kBlock = 0xE220;   // one player block (the second player starts p2 offset after the first)
struct Row { uint32_t off; uint32_t a, b; };
struct Watch { int who = 0; uintptr_t off = 0; int type = 0; std::string label; char edit[32] = ""; };   // who: 0 P1, 1 P2, 2 absolute address
struct Hit { uintptr_t addr; uint32_t prev; };
inline std::mutex scanMutex; inline std::vector<Hit> hits; inline std::atomic<bool> scanBusy{false}; inline std::atomic<unsigned> scanProgress{0}; inline std::string scanMsg;
}
static char rsChain[96] = "959a320 10 68 8 88", rsP2[16] = "e220";
static std::vector<uint8_t> rsA, rsB; static std::vector<rs::Row> rsRows; static std::string rsMsg;
static std::vector<rs::Watch> rsWatch = {{0, 0x440, 1, "speed?", ""}, {1, 0x440, 1, "speed?", ""}};
static bool rsLive = false; static std::vector<uint8_t> rsPrev; static std::vector<uint32_t> rsCount; static std::vector<uint32_t> rsLastVal; static uint64_t rsLiveAt = 0; static int rsLiveWho = 0;
static uintptr_t RsPlayerBase(int who) {
    const uintptr_t b = rs::Chain(rs::ParseHexList(rsChain)); if (!b) return 0;
    const auto p2 = rs::ParseHexList(rsP2); return who == 0 ? b : b + (p2.empty() ? 0 : p2[0]);
}
static void RsHoldFrame() {}   // (the speed test was removed; kept so the per-frame call stays harmless)
static std::string RsRva(uintptr_t a) { const uintptr_t m = rs::ModBase(); if (a >= m && a < m + 0x10000000) { char b[40]; snprintf(b, sizeof b, "game+0x%llX", static_cast<unsigned long long>(a - m)); return b; } return std::string(); }
static std::string RsVal(const uint8_t* p, int type) {   // 0 int32, 1 float, 2 int16, 3 byte, 4 pointer(8)
    char b[48];
    if (type == 0) { int32_t v; memcpy(&v, p, 4); snprintf(b, sizeof b, "%d", v); }
    else if (type == 1) { float v; memcpy(&v, p, 4); snprintf(b, sizeof b, "%.5g", v); }
    else if (type == 2) { int16_t v; memcpy(&v, p, 2); snprintf(b, sizeof b, "%d", v); }
    else if (type == 3) snprintf(b, sizeof b, "%d", p[0]);
    else { uint64_t v; memcpy(&v, p, 8); snprintf(b, sizeof b, "0x%llX", static_cast<unsigned long long>(v)); }
    return b;
}
static const char* const kRsType[] = {"int32", "float", "int16", "byte", "pointer"}; static const int kRsSize[] = {4, 4, 2, 1, 8};
static void RsScanFirst(int type, double value) {   // every writable, committed 4-byte slot equal to the value (cap on hits)
    if (rs::scanBusy.exchange(true)) return;
    std::thread([=] {
        std::vector<rs::Hit> out; uint32_t want = 0; if (type == 1) { const float f = static_cast<float>(value); memcpy(&want, &f, 4); } else want = static_cast<uint32_t>(static_cast<int64_t>(value));
        SYSTEM_INFO si{}; GetSystemInfo(&si); uintptr_t a = reinterpret_cast<uintptr_t>(si.lpMinimumApplicationAddress); const uintptr_t end = reinterpret_cast<uintptr_t>(si.lpMaximumApplicationAddress);
        std::vector<uint8_t> buf; const size_t kCap = 3000000; bool capped = false; unsigned long long scanned = 0;
        while (a < end && !capped) {
            MEMORY_BASIC_INFORMATION mi{}; if (!VirtualQuery(reinterpret_cast<LPCVOID>(a), &mi, sizeof mi)) break;
            const uintptr_t base = reinterpret_cast<uintptr_t>(mi.BaseAddress), size = mi.RegionSize;
            const bool good = mi.State == MEM_COMMIT && !(mi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) && (mi.Protect & (PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY));
            if (good) for (uintptr_t off = 0; off < size && !capped; off += 0x100000) {
                const size_t n = std::min<size_t>(0x100000, size - off); buf.resize(n); if (!rs::Rd(base + off, buf.data(), n)) continue;
                scanned += n;
                for (size_t i = 0; i + 4 <= n; i += 4) { uint32_t v; memcpy(&v, buf.data() + i, 4); if (v == want) { out.push_back({base + off + i, v}); if (out.size() >= kCap) { capped = true; break; } } }
            }
            a = base + size; rs::scanProgress = static_cast<unsigned>(std::min<unsigned long long>(99, scanned >> 26));
        }
        { std::lock_guard lock(rs::scanMutex); rs::hits = std::move(out); rs::scanMsg = std::to_string(rs::hits.size()) + " match(es)" + (capped ? " (stopped at the limit: narrow it with a next scan)" : "") + ", " + std::to_string(scanned >> 20) + " MB looked at."; }
        rs::scanBusy = false;
    }).detach();
}
static void RsScanNext(int type, int cond, double value) {   // cond: 0 equals, 1 changed, 2 unchanged, 3 increased, 4 decreased
    if (rs::scanBusy.exchange(true)) return;
    std::thread([=] {
        std::vector<rs::Hit> in; { std::lock_guard lock(rs::scanMutex); in = rs::hits; }
        std::vector<rs::Hit> out; uint32_t want = 0; if (type == 1) { const float f = static_cast<float>(value); memcpy(&want, &f, 4); } else want = static_cast<uint32_t>(static_cast<int64_t>(value));
        for (const auto& h : in) {
            uint32_t v = 0; if (!rs::Rd(h.addr, &v, 4)) continue;
            bool keep = false;
            if (cond == 0) keep = v == want; else if (cond == 1) keep = v != h.prev; else if (cond == 2) keep = v == h.prev;
            else { if (type == 1) { float x, y; memcpy(&x, &v, 4); memcpy(&y, &h.prev, 4); keep = cond == 3 ? x > y : x < y; } else { const int32_t x = static_cast<int32_t>(v), y = static_cast<int32_t>(h.prev); keep = cond == 3 ? x > y : x < y; } }
            if (keep) out.push_back({h.addr, v});
        }
        { std::lock_guard lock(rs::scanMutex); rs::hits = std::move(out); rs::scanMsg = std::to_string(rs::hits.size()) + " left."; }
        rs::scanBusy = false;
    }).detach();
}
static void RsSaveReport() {
    std::error_code ec; std::filesystem::create_directories(MvsLogDir(), ec);
    std::ofstream f(std::filesystem::path(MvsLogDir()) / L"t8research.txt", std::ios::app);
    f << "---- research notes ----\nchain: " << rsChain << " | p2 offset: " << rsP2 << " | game base 0x" << std::hex << rs::ModBase() << std::dec << "\n";
    f << "P1 block 0x" << std::hex << RsPlayerBase(0) << " P2 block 0x" << RsPlayerBase(1) << std::dec << "\n";
    for (const auto& w : rsWatch) { f << "watch: " << (w.who == 2 ? "absolute" : w.who == 0 ? "P1" : "P2") << " +0x" << std::hex << w.off << std::dec << " " << kRsType[w.type] << " '" << w.label << "'"; const uintptr_t base = w.who == 2 ? 0 : RsPlayerBase(w.who); uint8_t b[8] = {}; if (rs::Rd(base + w.off, b, kRsSize[w.type])) f << " = " << RsVal(b, w.type); f << " " << (w.who == 2 ? RsRva(w.off) : std::string()) << "\n"; }
    int n = 0; for (const auto& r : rsRows) { if (++n > 200) break; f << "diff +0x" << std::hex << r.off << std::dec << ": " << std::hex << r.a << " -> " << r.b << std::dec << "\n"; }
    { std::lock_guard lock(rs::scanMutex); int k = 0; for (const auto& h : rs::hits) { if (++k > 100) break; uint32_t v = 0; rs::Rd(h.addr, &v, 4); f << "scan hit 0x" << std::hex << h.addr << std::dec << " " << RsRva(h.addr) << " now " << std::hex << v << std::dec << "\n"; } }
    rsMsg = "Notes appended to " + Utf8((std::filesystem::path(MvsLogDir()) / L"t8research.txt").wstring());
}
// ---------------------------------------------------------------- read-only move reports (for finding out how heat, rage and special moves are stored)
static std::filesystem::path MvsMovesReportPath() { return std::filesystem::path(MvsLogDir()) / L"t8moves_report.txt"; }
static void MvsReportAdd(const std::string& t) { std::error_code ec; std::filesystem::create_directories(MvsLogDir(), ec); std::ofstream f(MvsMovesReportPath(), std::ios::app | std::ios::binary); f << t; }
static std::string MvsClip(const std::string& t, size_t n) { return t.size() > n ? t.substr(0, n) + "\n... (cut, " + std::to_string(t.size()) + " bytes in all)\n" : t; }
static std::string MvsNowText() { char b[40]; std::time_t t = std::time(nullptr); std::tm tmv{}; localtime_s(&tmv, &t); std::strftime(b, sizeof b, "%Y-%m-%d %H:%M:%S", &tmv); return b; }
static void MvsFileReportJob(const std::wstring& file, const std::string& label, const std::string& note) {   // everything here only reads
    const std::wstring dump = (std::filesystem::path(MvsLogDir()) / (L"t8moves_dump_" + mvs::TimeStamp4() + L".bin")).wstring();
    MvsStart("Move report for a file", [=](mvs::Ctx& c) {
        std::string out = "\n==================== FILE REPORT " + MvsNowText() + " ====================\nfile: " + label + "\nnote: " + note + "\n";
        const struct { const char* n; std::vector<std::wstring> a; } cmds[] = { {"inspect", {L"inspect", file}}, {"validate", {L"validate", file}}, {"plan-import-t8 (offline pointer diagnostic)", {L"plan-import-t8", file}}, {"profile", {L"profile", file}} };
        for (const auto& k : cmds) { if (c.Cancelled()) break; const mvs::Outcome o = c.Run(k.n, k.a, 180000, nullptr, false); out += std::string("\n--- ") + k.n + " ---\n" + MvsClip(o.text, 40000) + "\n"; }
        if (!c.Cancelled()) {
            const mvs::Outcome o = c.Run("dump-payload-t8", {L"dump-payload-t8", file, dump}, 240000, nullptr, false);
            out += "\n--- dump-payload-t8 ---\n" + MvsClip(o.text, 4000) + "\n";
            std::error_code ec; std::ifstream f(std::filesystem::path(dump), std::ios::binary);
            if (f) {
                std::vector<char> buf((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>()); out += "raw dump: " + Utf8(dump) + " (" + std::to_string(buf.size()) + " bytes, kept for later study)\nfirst 128 bytes: ";
                char h[4]; for (size_t i = 0; i < buf.size() && i < 128; ++i) { snprintf(h, sizeof h, "%02X", static_cast<unsigned char>(buf[i])); out += h; out += ' '; }
                out += "\ntext found inside (6+ letters, first 300 different ones):\n";
                std::set<std::string> seen; std::string cur; int shown = 0;
                for (size_t i = 0; i <= buf.size() && shown < 300; ++i) { const unsigned char ch = i < buf.size() ? static_cast<unsigned char>(buf[i]) : 0; if (ch >= 32 && ch < 127) cur.push_back(static_cast<char>(ch)); else { if (cur.size() >= 6 && seen.insert(cur).second) { out += "  " + cur.substr(0, 120) + "\n"; ++shown; } cur.clear(); } }
            } else out += "no dump file was written (see the answer above).\n";
        }
        MvsReportAdd(out); c.Say("Report added to t8moves_report.txt in the log folder.");
    });
}
static void MvsLiveReportJob(const std::string& note) {   // both fighters, read only
    MvsStart("Move report for the running fighters", [=](mvs::Ctx& c) {
        std::string out = "\n==================== LIVE REPORT " + MvsNowText() + " ====================\nnote (what was happening): " + note + "\n";
        for (int s = 0; s < 2 && !c.Cancelled(); ++s) {
            const std::wstring sl = std::to_wstring(s);
            const struct { const char* n; std::vector<std::wstring> a; } cmds[] = { {"state-t8", {L"state-t8", sl}}, {"compare-compiled-t8 (read-only, first 40)", {L"compare-compiled-t8", sl, L"40"}} };
            for (const auto& k : cmds) { const mvs::Outcome o = c.Run(k.n, k.a, 60000, nullptr, false); out += "\n--- player " + std::to_string(s + 1) + ": " + k.n + " ---\n" + MvsClip(o.text, 30000) + "\n"; }
        }
        MvsReportAdd(out); c.Say("Report added to t8moves_report.txt in the log folder.");
    });
}
static std::wstring MvsNewestDump() {   // the most recent raw dump in the log folder
    std::error_code ec; std::filesystem::path best; std::filesystem::file_time_type bt{};
    for (const auto& d : std::filesystem::directory_iterator(MvsLogDir(), ec)) { const std::wstring n = d.path().filename().wstring(); if (n.rfind(L"t8moves_dump_", 0) != 0) continue; const auto t = d.last_write_time(ec); if (best.empty() || t > bt) { best = d.path(); bt = t; } }
    return best.wstring();
}
static const unsigned kMvsRecSecs[] = {5, 10, 20, 30, 60, 120};
static int mvsRecWho = 2, mvsRecSecIdx = 2; static char mvsRecNote[160] = {};
static void MvsRecordJobSlow(int who, unsigned secs, const std::string& note) {   // who: 0 = Player 1, 1 = Player 2, 2 = both. Reads only.
    MvsStart("Record the moves", [=](mvs::Ctx& c) {
        static std::atomic<bool> never{false}; const uint64_t t0 = GetTickCount64(); std::string out; char b[200];
        out += "\n==================== MOVE RECORDING " + MvsNowText() + " ====================\nnote: " + note + "\nrecording " + std::string(who == 2 ? "both players" : who == 0 ? "Player 1" : "Player 2") + " for " + std::to_string(secs) + " s. Each line: time, player, the move id the fighter is in now (from state-t8 'current').\n";
        long long last[2] = {-2, -2}, lastChar[2] = {-1, -1}; std::map<long long, int> seen[2]; int polls = 0, errors = 0;
        while (!c.Cancelled() && GetTickCount64() - t0 < static_cast<uint64_t>(secs) * 1000) {
            for (int s = 0; s < 2; ++s) {
                if (who != 2 && who != s) continue; if (c.Cancelled()) break;
                const mvs::Outcome o = mvs::RunProcess(c.exe, {L"state-t8", std::to_wstring(s)}, 8000, c.cwd, never); ++polls;
                mvs::Json j; const bool have = mvs::ParseText(o.text, j); const bool ok = o.started && o.code == 0 && have && (j.Get("ok") == nullptr || j.Flag("ok"));
                if (!ok) { ++errors; if (last[s] != -3) { snprintf(b, sizeof b, "+%6.2fs  P%d  (not readable: no fighter loaded)\n", (GetTickCount64() - t0) / 1000.0, s + 1); out += b; last[s] = -3; } continue; }
                const long long cur = j.Int("current", -1), ch = j.Int("character", -1);
                c.Status(std::to_string((GetTickCount64() - t0) / 1000) + " s of " + std::to_string(secs) + " s");
                if (ch != lastChar[s] || cur != last[s]) {
                    snprintf(b, sizeof b, "+%6.2fs  P%d  character %lld  move %s  (moves in table: %lld)\n", (GetTickCount64() - t0) / 1000.0, s + 1, ch, cur < 0 ? "none (cinematic or between moves)" : std::to_string(cur).c_str(), j.Int("moves", 0)); out += b;
                    last[s] = cur; lastChar[s] = ch; ++seen[s][cur];
                }
            }
        }
        out += "\nsummary: " + std::to_string(polls) + " reads, " + std::to_string(errors) + " unreadable.\n";
        for (int s = 0; s < 2; ++s) if (!seen[s].empty()) { out += "Player " + std::to_string(s + 1) + " move ids seen (id x times entered):"; for (const auto& kv : seen[s]) out += " " + std::to_string(kv.first) + "x" + std::to_string(kv.second); out += "\n"; }
        MvsReportAdd(out); c.Say("Recording finished and added to t8moves_report.txt.");
    });
}
struct MvsFastRow { double t; int slot; unsigned long long ptr; unsigned mframe, gframe, chara; };
static void MvsRecordFast(int who, unsigned secs, const std::string& note) {   // reads the fighters' memory inside the game many times a second; the engine is only asked now and then to learn which move number a pointer means
    MvsStart("Record the moves", [=](mvs::Ctx& c) {
        static std::atomic<bool> never{false}; char b[260];
        uintptr_t base[2] = {RsPlayerBase(0), RsPlayerBase(1)}; bool use[2] = {who != 1, who != 0};
        for (int s = 0; s < 2; ++s) if (use[s] && !base[s]) use[s] = false;
        if (!use[0] && !use[1]) { c.Fail("No fighter found. Start a practice or versus fight first (and check the pointer chain on the Research tab)."); return; }
        std::string out = "\n==================== MOVE RECORDING (fast, read inside the game) " + MvsNowText() + " ====================\nnote: " + note + "\nrecording " + std::string(who == 2 ? "both players" : who == 0 ? "Player 1" : "Player 2") + " for " + std::to_string(secs) + " s. Each line: time, the game's frame counter, player, character, and the move.\n";
        std::mutex pm; std::vector<std::pair<unsigned long long, long long>> pairs; std::atomic<bool> stop{false};
        std::thread cal([&] {   // now and then, ask the engine which move number the fighter is in, and note the pointer it was at
            while (!stop.load()) {
                for (int s = 0; s < 2 && !stop.load(); ++s) {
                    if (!use[s]) continue; unsigned long long p0 = 0, p1 = 0; rs::Rd(base[s] + 0x3E0, &p0, 8);
                    const mvs::Outcome o = mvs::RunProcess(c.exe, {L"state-t8", std::to_wstring(s)}, 8000, c.cwd, never);
                    rs::Rd(base[s] + 0x3E0, &p1, 8); mvs::Json j; if (!(o.started && o.code == 0 && mvs::ParseText(o.text, j))) continue;
                    const long long id = j.Int("current", -1); if (p0 && p0 == p1 && id >= 0) { std::lock_guard lock(pm); pairs.push_back({p0, id}); }
                }
                for (int i = 0; i < 6 && !stop.load(); ++i) Sleep(50);
            }
        });
        std::vector<MvsFastRow> rows; unsigned long long lastPtr[2] = {~0ull, ~0ull}; unsigned lastChar[2] = {~0u, ~0u}; unsigned loops = 0;
        const auto t0 = std::chrono::steady_clock::now();
        while (!c.Cancelled()) {
            const double el = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); if (el >= secs) break;
            if ((++loops & 63) == 0) { for (int s = 0; s < 2; ++s) { const uintptr_t nb = RsPlayerBase(s); if (nb && use[s] != (who == 2 || who == s)) use[s] = true; if (nb) base[s] = nb; } c.Status(std::to_string(static_cast<int>(el)) + " s of " + std::to_string(secs) + " s"); }
            for (int s = 0; s < 2; ++s) {
                if (!use[s]) continue; unsigned long long ptr = 0; unsigned mf = 0, gf = 0, ch = 0;
                const bool ok = rs::Rd(base[s] + 0x3E0, &ptr, 8) && rs::Rd(base[s] + 0x390, &mf, 4) && rs::Rd(base[s] + 0x168, &ch, 4) && rs::Rd(base[s] + 0x1824, &gf, 4);
                if (!ok) { ptr = 0; ch = ~0u; }
                if ((ptr != lastPtr[s] || ch != lastChar[s]) && rows.size() < 300000) { rows.push_back({el, s, ptr, mf, gf, ch}); lastPtr[s] = ptr; lastChar[s] = ch; }
            }
            Sleep(3);
        }
        stop = true; cal.join();
        // learn how a pointer maps to a move number: pointer = start + number * size, checked against every pair the engine gave us
        long long stride = 0; unsigned long long mbase = 0; bool mapped = false; std::vector<std::pair<unsigned long long, long long>> pr; { std::lock_guard lock(pm); pr = pairs; }
        for (size_t i = 0; i < pr.size() && !mapped; ++i) for (size_t k = i + 1; k < pr.size() && !mapped; ++k) {
            const long long di = pr[k].second - pr[i].second; if (!di) continue; const long long dp = static_cast<long long>(pr[k].first) - static_cast<long long>(pr[i].first);
            if (dp % di || dp / di <= 0) continue; const long long st = dp / di; const unsigned long long mb = pr[i].first - static_cast<unsigned long long>(pr[i].second * st); bool all = true;
            for (const auto& q : pr) if (q.first != mb + static_cast<unsigned long long>(q.second * st)) { all = false; break; }
            if (all) { mapped = true; stride = st; mbase = mb; }
        }
        snprintf(b, sizeof b, "move table: %s", mapped ? "learned" : "NOT learned (not enough different moves seen, or the pointers do not fit a table)"); out += b;
        if (mapped) { snprintf(b, sizeof b, " - first move starts at 0x%llX, each move takes 0x%llX bytes", mbase, static_cast<unsigned long long>(stride)); out += b; }
        out += "\nengine check points (pointer -> move number):"; for (const auto& q : pr) { snprintf(b, sizeof b, " 0x%llX->%lld", q.first, q.second); out += b; } out += "\n\n";
        std::map<long long, int> seen[2];
        for (const auto& r : rows) {
            std::string mv; long long id = -1;
            if (!r.ptr) mv = "(not readable)"; else if (mapped && r.ptr >= mbase && (r.ptr - mbase) % static_cast<unsigned long long>(stride) == 0) { id = static_cast<long long>((r.ptr - mbase) / static_cast<unsigned long long>(stride)); mv = std::to_string(id); }
            else { snprintf(b, sizeof b, "? (pointer 0x%llX)", r.ptr); mv = b; }
            snprintf(b, sizeof b, "+%8.3fs  game frame %-7u P%d  character %-3d  move %s\n", r.t, r.gframe, r.slot + 1, static_cast<int>(r.chara), mv.c_str()); out += b; if (r.ptr) ++seen[r.slot][id];
        }
        snprintf(b, sizeof b, "\nsummary: %zu changes recorded.\n", rows.size()); out += b;
        for (int s = 0; s < 2; ++s) if (!seen[s].empty()) { out += "Player " + std::to_string(s + 1) + " move numbers seen (number x times entered):"; for (const auto& kv : seen[s]) out += " " + (kv.first < 0 ? std::string("?") : std::to_string(kv.first)) + "x" + std::to_string(kv.second); out += "\n"; }
        MvsReportAdd(out); c.Say("Recording finished and added to t8moves_report.txt.");
    });
}
static void MvsRecordJob(int who, unsigned secs, const std::string& note, bool fast) { if (fast) MvsRecordFast(who, secs, note); else MvsRecordJobSlow(who, secs, note); }
static bool MvsRecording() { if (!MvsBusy()) return false; std::lock_guard lock(mvs::sh.m); return mvs::sh.title == "Record the moves"; }
static void MvsHotkeyRecord(bool start) {   // the keys for the recorder (read-only, but it still needs the engine)
    if (!Ex.mvs.resOn) { Notify("MOVESETS", "The research tools are turned off. Turn them on at the top of the Research tab first.", 4.0); return; }
    if (start) { if (MvsBusy()) { Notify("MOVESETS", "Not started: another job is still running.", 3.0); return; } if (!MvsExeOk()) { Notify("MOVESETS", "The moveset engine is missing.", 4.0); return; } MvsRecordJob(mvsRecWho, kMvsRecSecs[std::clamp(mvsRecSecIdx, 0, 5)], mvsRecNote, Ex.mvs.recFast); Notify("MOVESETS", "Recording the moves: started.", 3.0); }
    else if (MvsRecording()) { mvs::sh.cancel = true; Notify("MOVESETS", "Recording stopped. The result is added to the report.", 4.0); }
}
static bool ResHeader(const char* l, ImGuiTreeNodeFlags f = 0) { ImGui::PushItemFlag(ImGuiItemFlags_Disabled, false); const bool o = ImGui::CollapsingHeader(l, f); ImGui::PopItemFlag(); return o; }   // section titles still open and close while the research tools are off
static bool ResTree(const char* l) { ImGui::PushItemFlag(ImGuiItemFlags_Disabled, false); const bool o = ImGui::TreeNode(l); ImGui::PopItemFlag(); return o; }
static void DrawMvsMovesReport() {
    char* note = mvsRecNote; int& recWho = mvsRecWho; int& recSecIdx = mvsRecSecIdx; const mvs::Entry* e = MvsSelected(); const bool idle = MvsExeOk() && !MvsBusy();
    ImGui::PushTextWrapPos(0.0f);
    ImGui::TextColored(ImVec4(0.55f, 0.8f, 1.0f, 1), "For research and development");
    ImGui::TextUnformatted("These tools are for developers and curious modders. They only read the game and your moveset files, and write what they find into a plain text report. You do not need them to play or to swap movesets. Nothing here changes the game or any file.");
    if (ResTree("What is this for? (details)")) {
        ImGui::TextUnformatted("The reports show how Tekken 8 stores and uses its moves, so people can build on that knowledge:");
        ImGui::BulletText("Which move each fighter is in at every moment: walking, running, sidesteps, jumps, crouching, normal moves, strings, throws, Heat, Rage and Rage Arts, hits taken, cinematics.");
        ImGui::BulletText("How a character's moveset is built: how many moves it has, how they are numbered, and what the game's own tools report about the file (is it valid, how it is packed, what is inside).");
        ImGui::BulletText("The raw moveset data saved as a .bin file, with the readable text found inside it, for people who write tools that read or edit it.");
        ImGui::TextUnformatted("What that can be used for:");
        ImGui::BulletText("Move editors and moveset tools: listing, changing, removing or adding moves, and special systems such as Heat and Rage.");
        ImGui::BulletText("New mod options built on what is found (movement, speed, spacing and similar), and finding the right places in the game for them.");
        ImGui::BulletText("Training tools and AI that learn from recorded fights: the recording gives a timed list of what each fighter did, for Player 1 and Player 2, human or CPU.");
        ImGui::TextUnformatted("Today the reports hold the move numbers, the character, the size of the move table and the engine's file checks. More detail will be added as we learn where it is stored. If you would like to help, send your logs and the .bin to the mod's developer, or to any developer who can use them.");
        ImGui::TreePop();
    }
    ImGui::TextDisabled("Each press adds a section to t8moves_report.txt in the same folder as the moveset log (the buttons at the bottom open it).");
    ImGui::PopTextWrapPos();
    ImGui::SetNextItemWidth(360.0f); ImGui::InputTextWithHint("##mvsnote", "What is happening? (e.g. 'Jin standing idle', 'P1 in heat')", mvsRecNote, sizeof mvsRecNote);
    Tip("A short note written into the report so I know which situation it belongs to. Take one report standing still, one in Heat, one after a Rage Art, and so on.");
    ImGui::SeparatorText("One-off reports");
    ImGui::BeginDisabled(!idle || !e);
    if (ImGui::Button("Report on the selected file")) MvsFileReportJob(e->path, e->label, note);
    ImGui::EndDisabled();
    Tip("Select a Tekken 8 moveset file on the Library & swap tab first. The engine inspects and checks it, its raw data is saved as a .bin file next to the report, and the readable text found inside is listed.");
    ImGui::SameLine(); ImGui::BeginDisabled(!idle);
    if (ImGui::Button("Report on both fighters now")) MvsLiveReportJob(note);
    ImGui::EndDisabled();
    Tip("Needs a practice or versus fight on screen. Reads both fighters (human or CPU) once and adds what it sees to the report.");
    ImGui::SeparatorText("Record while you play");
    ImGui::TextUnformatted("Record:"); ImGui::SameLine(); ImGui::SetNextItemWidth(ImGui::GetFontSize() * 11.0f);
    static const char* const whoS[] = {"Player 1 only", "Player 2 only", "Both players"};
    ImGui::Combo("##mvsrecwho", &recWho, whoS, 3);
    Tip("Whose moves to record. Player 2 works the same whether it is a person or the CPU.");
    ImGui::SameLine(); ImGui::TextUnformatted("for"); ImGui::SameLine(); ImGui::SetNextItemWidth(ImGui::GetFontSize() * 6.0f);
    static const char* const secS[] = {"5 s", "10 s", "20 s", "30 s", "1 min", "2 min"};
    ImGui::Combo("##mvsrecsecs", &recSecIdx, secS, 6);
    Tip("How long to record. Default 20 seconds. Start it, close the overlay (or use a hotkey for the overlay), play or let the CPU act, and it stops by itself. You can also press Cancel in the job box at the top.");
    ImGui::SameLine(); ImGui::BeginDisabled(!idle);
    if (ImGui::Button("Start recording")) { MvsRecordJob(recWho == 0 ? 0 : recWho == 1 ? 1 : 2, kMvsRecSecs[std::clamp(recSecIdx, 0, 5)], note, Ex.mvs.recFast); Notify("MOVESETS", "Recording started. Close the overlay and play; it stops by itself.", 4.0); }
    ImGui::EndDisabled();
    Tip("Writes a line every time a fighter changes move (walk, heat, rage art, sidestep...), with the time and the move id. Needs a practice or versus fight. It asks the engine many times a second, so a very short move can be missed; it is read-only. The result is added to t8moves_report.txt.");
    ImGui::SameLine(); ImGui::BeginDisabled(!MvsRecording());
    if (ImGui::Button("Stop")) mvs::sh.cancel = true;
    ImGui::EndDisabled();
    Tip("Stops a recording now. What was recorded so far is still written to the report.");
    if (ImGui::Checkbox("Fast: read inside the game", &Ex.mvs.recFast)) SaveAllSettings();
    Tip("Default ON. The mod reads the fighters' move data itself, hundreds of times a second, so even a fast jab is caught, with the game's frame counter. It only reads, and costs almost nothing. The engine is asked now and then to learn the move numbers. Off = the older way: ask the engine about 5 times a second (slower, may miss short moves).");
    HotkeyRow("Key: start recording", 26, &Ex.mvs.keyRecGo, "Unassigned by default. Starts a recording with the choices above, from inside the game, without opening the overlay. Needs a practice or versus fight on screen.");
    HotkeyRow("Key: stop recording", 27, &Ex.mvs.keyRecStop, "Unassigned by default. Stops the recording now; what was recorded so far is still written to the report.");
    ImGui::SeparatorText("Where the files are");
    static std::wstring dump; static uint64_t dumpAt = 0; { const uint64_t t = GetTickCount64(); if (!dumpAt || t - dumpAt > 2000) { dump = MvsNewestDump(); dumpAt = t; } }   // a folder scan twice a second at most, not on every frame
    ImGui::PushTextWrapPos(0.0f);
    ImGui::TextDisabled("Report: %s", Utf8(MvsMovesReportPath().wstring()).c_str());
    ImGui::TextDisabled("Latest raw dump (.bin): %s", dump.empty() ? "none yet (made by 'Report on the selected file')" : Utf8(dump).c_str());
    ImGui::PopTextWrapPos();
    static bool haveRep = false; static uint64_t repAt = 0; { const uint64_t t = GetTickCount64(); if (!repAt || t - repAt > 1000) { std::error_code ec; haveRep = std::filesystem::exists(MvsMovesReportPath(), ec); repAt = t; } }
    std::error_code ec0;
    ImGui::BeginDisabled(!haveRep);
    if (ImGui::Button("Open the report")) ShellExecuteW(nullptr, L"open", MvsMovesReportPath().wstring().c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    ImGui::EndDisabled();
    Tip("Opens t8moves_report.txt in your text editor.");
    ImGui::SameLine(); ImGui::BeginDisabled(dump.empty());
    if (ImGui::Button("Show the .bin file")) MvsReveal(dump);
    ImGui::EndDisabled();
    Tip("Opens Explorer with the newest raw dump (t8moves_dump_....bin) highlighted. This is the file to send along with the report. There is one per 'Report on the selected file'.");
    ImGui::SameLine(); if (ImGui::Button("Open the folder")) { const std::wstring d = MvsLogDir(); std::filesystem::create_directories(d, ec0); ShellExecuteW(nullptr, L"open", d.c_str(), nullptr, nullptr, SW_SHOWNORMAL); }
    Tip("Opens the folder that holds t8moves_report.txt and the .bin dumps.");
}
static void DrawMvsResearchBody() {
    ImGui::TextWrapped("A small explorer that runs inside the game, for finding out what we can build into the mod (game speed, walk speed, spacing, new options). Looking is safe. The only thing here that changes the game is 'Write' on the Watch list, and that stays locked until the practice-only box (Library & swap tab) is ticked and refuses to work in an online match. Use it offline only.");
    ImGui::TextColored(ImVec4(1, 0.8f, 0.3f, 1), "Do not use online or ranked. Reading memory is invisible to the game, but changing it in an online match is cheating and risks a ban.");
    if (ResHeader("MOVE REPORTS: HEAT, RAGE AND SPECIAL MOVES (READ-ONLY)", ImGuiTreeNodeFlags_DefaultOpen)) DrawMvsMovesReport();
    if (ResHeader("PLAYER DATA (WHERE IS IT)", ImGuiTreeNodeFlags_DefaultOpen)) {
        AlDrawBar("mvsal", false);   // the address lists: after a game update this is the first thing to try
        ImGui::SetNextItemWidth(320.0f); ImGui::InputText("Pointer chain (hex)", rsChain, sizeof rsChain);
        Tip("How to reach the player data from the game's start address: the first number is added to the game's base, then each number after it is added to the pointer found. The default is the mod's own chain for the current build (memory_address.ini). After a game patch it may be wrong; the mod's own frame data breaks at the same time.");
        ImGui::SetNextItemWidth(120.0f); ImGui::InputText("Player 2 offset (hex)", rsP2, sizeof rsP2);
        Tip("How far Player 2's block starts after Player 1's.");
        const uintptr_t p1 = Ex.mvs.resLive ? RsPlayerBase(0) : 0, p2 = Ex.mvs.resLive ? RsPlayerBase(1) : 0;
        ImGui::TextDisabled("Game base: 0x%llX", static_cast<unsigned long long>(rs::ModBase()));
        if (p1) { ImGui::TextColored(ImVec4(0.45f, 0.9f, 0.55f, 1), "Player 1 block: 0x%llX   Player 2 block: 0x%llX", static_cast<unsigned long long>(p1), static_cast<unsigned long long>(p2));
            uint8_t b[0x4000] = {}; static const struct { const char* n; uint32_t off; int t; } known[] = {{"frame count", 0x1824, 0}, {"character id", 0x168, 0}, {"facing", 0x3ab4, 0}, {"current move (pointer)", 0x3e0, 4}, {"current move frame", 0x390, 0}, {"next move id", 0x290C, 0}, {"contact position X (float)", 0x3620, 1}, {"animation speed (float)", 0x440, 1}};
            if (ImGui::BeginTable("##rsknown", 3, ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingFixedFit)) {
                ImGui::TableSetupColumn("Field"); ImGui::TableSetupColumn("Player 1"); ImGui::TableSetupColumn("Player 2"); ImGui::TableHeadersRow();
                for (const auto& k : known) { ImGui::TableNextRow(); ImGui::TableNextColumn(); ImGui::Text("%s  (+0x%X)", k.n, k.off); for (int w = 0; w < 2; ++w) { ImGui::TableNextColumn(); if (rs::Rd((w ? p2 : p1) + k.off, b, 8)) ImGui::TextUnformatted(RsVal(b, k.t).c_str()); else ImGui::TextDisabled("-"); } }
                ImGui::EndTable();
            }
        } else if (!Ex.mvs.resLive) ImGui::TextDisabled("Live values are turned off (tick 'Show live values' at the top).");
        else ImGui::TextColored(ImVec4(1, 0.8f, 0.3f, 1), "Not found yet. The player data only exists inside a practice or versus fight.");
    }
    if (ResHeader("WHAT CHANGES WHEN I DO SOMETHING (COMPARE TWO MOMENTS)", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::TextWrapped("Take a snapshot, do something in the game (walk, sidestep, get hit, change a setting), take a second snapshot, and see which numbers in the player data changed. Those are the candidates for a feature.");
        static int who = 0; ImGui::RadioButton("Player 1##rsw", &who, 0); ImGui::SameLine(); ImGui::RadioButton("Player 2##rsw", &who, 1);
        const uintptr_t base = RsPlayerBase(who);
        ImGui::BeginDisabled(!base);
        if (ImGui::Button("Snapshot A")) { rsA.assign(rs::kBlock, 0); if (!rs::Rd(base, rsA.data(), rs::kBlock)) rsA.clear(); rsMsg = rsA.empty() ? "Could not read the player data." : "Snapshot A taken."; }
        Tip("Remembers the player's data right now.");
        ImGui::SameLine(); if (ImGui::Button("Snapshot B and compare")) {
            rsB.assign(rs::kBlock, 0); if (!rs::Rd(base, rsB.data(), rs::kBlock)) { rsB.clear(); rsMsg = "Could not read the player data."; }
            else if (rsA.size() != rs::kBlock) rsMsg = "Take snapshot A first.";
            else { rsRows.clear(); for (size_t i = 0; i + 4 <= rs::kBlock; i += 4) { uint32_t x, y; memcpy(&x, &rsA[i], 4); memcpy(&y, &rsB[i], 4); if (x != y) rsRows.push_back({static_cast<uint32_t>(i), x, y}); } rsMsg = std::to_string(rsRows.size()) + " number(s) changed."; }
        }
        Tip("Reads the data again and lists every 4-byte number that is different from snapshot A.");
        ImGui::EndDisabled();
        if (!rsMsg.empty()) ImGui::TextDisabled("%s", rsMsg.c_str());
        if (!rsRows.empty() && ImGui::BeginChild("##rsrows", ImVec2(0, ImGui::GetTextLineHeightWithSpacing() * 10.0f), true)) {
            int shown = 0; for (const auto& r : rsRows) {
                if (++shown > 400) { ImGui::TextDisabled("...more not shown. Narrow it: repeat with a smaller action."); break; }
                float fa, fb; memcpy(&fa, &r.a, 4); memcpy(&fb, &r.b, 4);
                ImGui::PushID(shown); ImGui::Text("+0x%04X  %d -> %d   (float %.4g -> %.4g)", r.off, static_cast<int>(r.a), static_cast<int>(r.b), fa, fb); ImGui::SameLine();
                if (ImGui::SmallButton("Watch")) { rs::Watch w; w.who = who; w.off = r.off; w.type = 0; w.label = "from compare"; rsWatch.push_back(w); }
                ImGui::PopID();
            }
        }
        if (!rsRows.empty()) ImGui::EndChild();
        ImGui::Checkbox("Count changes live (move around, then look)", &rsLive);
        Tip("While ticked, the data is read about 5 times a second and the numbers that keep changing are counted. Numbers that change a lot while you hold still are noise (timers). Numbers that change only when you do something are the interesting ones.");
        if (rsLive && base) {
            const uint64_t now = GetTickCount64();
            if (now - rsLiveAt > 200 || rsLiveWho != who) {
                if (rsLiveWho != who || rsPrev.size() != rs::kBlock) { rsPrev.assign(rs::kBlock, 0); rsCount.assign(rs::kBlock / 4, 0); rsLastVal.assign(rs::kBlock / 4, 0); rs::Rd(base, rsPrev.data(), rs::kBlock); rsLiveWho = who; }
                else { std::vector<uint8_t> cur(rs::kBlock); if (rs::Rd(base, cur.data(), rs::kBlock)) { for (size_t i = 0; i + 4 <= rs::kBlock; i += 4) if (memcmp(&cur[i], &rsPrev[i], 4) != 0) { ++rsCount[i / 4]; memcpy(&rsLastVal[i / 4], &cur[i], 4); } rsPrev.swap(cur); } }
                rsLiveAt = now;
            }
            std::vector<std::pair<uint32_t, uint32_t>> order; for (size_t i = 0; i < rsCount.size(); ++i) if (rsCount[i]) order.push_back({rsCount[i], static_cast<uint32_t>(i * 4)});
            std::sort(order.begin(), order.end());   // rarest changes first: those are the interesting ones
            ImGui::BeginChild("##rslive", ImVec2(0, ImGui::GetTextLineHeightWithSpacing() * 9.0f), true);
            int shown = 0; for (const auto& o : order) { if (++shown > 60) break; float f; const uint32_t v = rsLastVal[o.second / 4]; memcpy(&f, &v, 4); ImGui::PushID(shown); ImGui::Text("+0x%04X changed %u time(s), now %d (float %.4g)", o.second, o.first, static_cast<int>(v), f); ImGui::SameLine(); if (ImGui::SmallButton("Watch")) { rs::Watch w; w.who = who; w.off = o.second; rsWatch.push_back(w); } ImGui::PopID(); }
            ImGui::EndChild();
            if (ImGui::SmallButton("Clear the counts")) std::fill(rsCount.begin(), rsCount.end(), 0u);
        }
    }
    if (ResHeader("FIND A NUMBER ANYWHERE IN THE GAME (SCANNER)")) {
        ImGui::TextWrapped("Like Cheat Engine's scanner. Example for game speed: scan for the float 1, make the game change speed (slow motion at a KO or Rage Art), press 'Changed', go back to normal speed, press 'Unchanged' or scan for 1 again, and repeat until a few results are left.");
        static int type = 1; static char val[32] = "1"; static int cond = 0;
        ImGui::RadioButton("float##rst", &type, 1); ImGui::SameLine(); ImGui::RadioButton("int32##rst", &type, 0);
        ImGui::SetNextItemWidth(140.0f); ImGui::InputText("Value", val, sizeof val);
        const bool busy = rs::scanBusy.load();
        ImGui::BeginDisabled(busy);
        if (ImGui::Button("First scan (all memory)")) RsScanFirst(type, atof(val));
        Tip("Looks at all of the game's writable memory for that value. Takes several seconds and the game may stutter. The result list is capped.");
        static const char* const cn[] = {"Equals the value", "Changed", "Unchanged", "Increased", "Decreased"};
        ImGui::SetNextItemWidth(180.0f); ImGui::Combo("##rscond", &cond, cn, 5); ImGui::SameLine();
        if (ImGui::Button("Next scan")) RsScanNext(type, cond, atof(val));
        Tip("Keeps only the results that fit the condition compared with the last scan.");
        ImGui::EndDisabled();
        if (busy) ImGui::TextDisabled("Scanning...");
        { std::lock_guard lock(rs::scanMutex); ImGui::TextDisabled("%s", rs::scanMsg.c_str());
          if (!rs::hits.empty() && rs::hits.size() <= 300 && !busy) {
              ImGui::BeginChild("##rshits", ImVec2(0, ImGui::GetTextLineHeightWithSpacing() * 8.0f), true);
              int k = 0; for (const auto& h : rs::hits) { uint32_t v = 0; rs::Rd(h.addr, &v, 4); float f; memcpy(&f, &v, 4); const std::string r = RsRva(h.addr); ImGui::PushID(++k); ImGui::Text("0x%llX %s  now %d (float %.4g)", static_cast<unsigned long long>(h.addr), r.c_str(), static_cast<int>(v), f); ImGui::SameLine();
                  if (ImGui::SmallButton("Watch")) { rs::Watch w; w.who = 2; w.off = h.addr; w.type = type; w.label = "from scan"; rsWatch.push_back(w); } ImGui::PopID(); }
              ImGui::EndChild(); }
          else if (rs::hits.size() > 300) ImGui::TextDisabled("Too many to list. Use 'Next scan' to narrow it below 300."); }
        if (ImGui::SmallButton("Forget the scan")) { std::lock_guard lock(rs::scanMutex); rs::hits.clear(); rs::scanMsg.clear(); }
    }
    if (ResHeader("WATCH LIST (AND TEST A VALUE)", ImGuiTreeNodeFlags_DefaultOpen)) {
        if (rsWatch.empty()) ImGui::TextDisabled("Nothing watched yet. Press 'Watch' next to a result above, or add one:");
        static int addWho = 0; static char addOff[24] = ""; static int addType = 0;
        ImGui::SetNextItemWidth(110.0f); ImGui::Combo("##rsaw", &addWho, "Player 1 +\0Player 2 +\0Address\0"); ImGui::SameLine();
        ImGui::SetNextItemWidth(130.0f); ImGui::InputText("##rsao", addOff, sizeof addOff); ImGui::SameLine();
        ImGui::SetNextItemWidth(90.0f); ImGui::Combo("##rsat", &addType, kRsType, 5); ImGui::SameLine();
        if (ImGui::Button("Add##rsadd")) { const auto v = rs::ParseHexList(addOff); if (!v.empty()) { rs::Watch w; w.who = addWho; w.off = v[0]; w.type = addType; rsWatch.push_back(w); } }
        Tip("An offset into a player's data (hex, for example 3ab4), or a full address (hex).");
        DrawWriteModeCombo("rswm");
        int del = -1;
        for (size_t i = 0; i < rsWatch.size(); ++i) {
            auto& w = rsWatch[i]; ImGui::PushID(static_cast<int>(i));
            const uintptr_t base = w.who == 2 ? 0 : RsPlayerBase(w.who); uint8_t b[8] = {}; const bool ok = rs::Rd(base + w.off, b, kRsSize[w.type]);
            ImGui::Text("%s +0x%llX %s: %s  %s", w.who == 2 ? "addr" : w.who == 0 ? "P1" : "P2", static_cast<unsigned long long>(w.off), kRsType[w.type], ok ? RsVal(b, w.type).c_str() : "(unreadable)", w.who == 2 ? RsRva(w.off).c_str() : "");
            ImGui::SameLine(); ImGui::SetNextItemWidth(90.0f); ImGui::InputText("##e", w.edit, sizeof w.edit); ImGui::SameLine();
            ImGui::BeginDisabled(!ok || w.type == 4);
            if (ImGui::SmallButton("Write")) {
                std::string whyNo; if (!WriteAllowedNow(&whyNo)) Notify("RESEARCH", whyNo.c_str(), 6.0); else if (MvsOnlineNow() || MvsSwapAllowed()) { uint8_t nb[8] = {}; const double d = atof(w.edit); if (w.type == 1) { const float f = static_cast<float>(d); memcpy(nb, &f, 4); } else { const int64_t x = static_cast<int64_t>(d); memcpy(nb, &x, 8); } rs::Wr(base + w.off, nb, kRsSize[w.type]); }
            }
            ImGui::EndDisabled();
            Tip("Writes the number in the box into the game's memory, for testing (for example 0.5 into a suspected game-speed value). Locked until the practice-only box is ticked and refused in online matches. The game may crash if it is a wrong address.");
            ImGui::SameLine(); if (ImGui::SmallButton("Remove")) del = static_cast<int>(i);
            ImGui::PopID();
        }
        if (del >= 0) rsWatch.erase(rsWatch.begin() + del);
    }
    ImGui::Dummy(ImVec2(0, ImGui::GetTextLineHeight()));
    if (ImGui::Button("Save my findings to a file")) RsSaveReport();
    Tip("Appends the watch list, the last compare and the first scan results to t8research.txt (next to the moveset log). Send me that file and I can turn the findings into mod features.");
    ImGui::SameLine(); if (ImGui::Button("Reset this tab##rsreset")) { rsA.clear(); rsB.clear(); rsRows.clear(); rsWatch.clear(); rsLive = false; rsPrev.clear(); rsCount.clear(); rsMsg.clear(); std::lock_guard lock(rs::scanMutex); rs::hits.clear(); rs::scanMsg.clear(); snprintf(rsChain, sizeof rsChain, "959a320 10 68 8 88"); snprintf(rsP2, sizeof rsP2, "e220"); }
    Tip("Clears snapshots, the watch list, the scan, and puts the pointer chain back to the default. Nothing in the game is changed.");
}

static void DrawMvsResearchTab() {
    MvsCfg& m = Ex.mvs;
    if (ImGui::Checkbox("Turn the research tools on", &m.resOn)) { if (!m.resOn) { rsLive = false; } SaveAllSettings(); }
    Tip("Default OFF. While off, everything below can still be read and its sections opened, but nothing in it runs: no recording, no reports, no scanning, no writing, and the recording keys do nothing. Turn it on only when you want to research. None of this is needed to play or to swap movesets.");
    ImGui::SameLine(); if (ImGui::Checkbox("Show live values", &m.resLive)) SaveAllSettings();
    Tip("Default ON. Shows the fighters' numbers updating in the Player data table. It only reads, only while this tab is open, and costs next to nothing (a handful of memory reads per frame). Untick it if you want this tab to do no work at all.");
    if (!m.resOn) ImGui::TextDisabled("Research tools are OFF: the sections below are for reading only.");
    ImGui::PushStyleVar(ImGuiStyleVar_DisabledAlpha, 0.8f); ImGui::BeginDisabled(!m.resOn);
    DrawMvsResearchBody();
    ImGui::EndDisabled(); ImGui::PopStyleVar();
}


// ---------------------------------------------------------------- tab: Online practice (both players must agree)
static void MvsResetChanger() { MvsRestoreClear(); MvsCfg& m = Ex.mvs; m.charNumOnly = false; m.badgeSize = 170; m.badgeWhen = 0; m.badgePrevKeep = false; mvsBadgePrevUntil = 0; m.chgMode[0] = m.chgMode[1] = 0; m.chgPick[0].clear(); m.chgPick[1].clear(); m.mokuNoRepeat = true; m.mokuPool = 0; m.onTiming = 0; m.offDelayIdx = 4; m.offIntro = 0; m.onlIntro = 0; m.onlIntroTied = true; m.badge = false; for (int i = 0; i < 10; ++i) { m.pre[0][i] = {}; m.preKey[0][i] = 0; } m.preN[0] = 0; m.preAct[0] = -1; m.preWhere[0] = 0; for (auto& x : mvsMokuCur) x.clear(); for (auto& x : mvsOnApplied) x.clear(); SaveAllSettings(); }
static void MvsResetOnline() { MvsRestoreClear(); MvsCfg& m = Ex.mvs; m.badgeSize = 170; m.badgeWhen = 0; m.badgePrevKeep = false; mvsBadgePrevUntil = 0; m.oppGames = 0; m.oppFmt = 1; for (int i = 0; i < 10; ++i) { m.pre[1][i] = {}; m.preKey[1][i] = 0; } m.preN[1] = 0; m.preAct[1] = -1; m.preWhere[1] = 1; m.onlMode = 0; m.onlPick.clear(); m.onlPool = 0; m.onlTiming = 0; m.onlNoRepeat = true; for (auto& x : mvsMokuOnl) x.clear(); m.allowFly = true; m.allowMoku = true; m.onWatch = 0; Ex.mvs.onPlay = true; for (auto& x : mvsMokuCur) x.clear(); for (auto& x : mvsOnApplied) x.clear(); SaveAllSettings(); }
static void DrawMvsOnlineTab() {
    MvsCfg& m = Ex.mvs; MvsLibRefresh();
    ImGui::TextWrapped("EXPERIMENTAL. Lets two players who both run this mod use their own character's moveset in an online practice, quick match or lobby match. Nothing happens unless BOTH of you tick the box below. Each of you changes only your own player, independently of the other. Changing game data online can make a match desync or disconnect, and may be against the game's rules; never use it in ranked matches. Use it at your own risk.");
    ImGui::Separator();
    DrawMvsBadgeControls("onl"); ImGui::Separator();
    if (ImGui::Checkbox("Play movesets online (both players must tick this)", &Ex.mvs.onPlay)) SaveAllSettings();
    Tip("Default ON and saved: it stays as you leave it, from one match to the next and after a restart. You get a pop-up when an opponent who also has it on joins, and you can switch it with a key (set it below). While off, nothing is sent to your opponent and nothing changes in an online match.");
    ImGui::SameLine(0, 30); HotkeyRow("Key", 28, &Ex.mvs.keyOnPlay, "Unassigned by default. Switches 'Play movesets online' on or off without opening the overlay.");
    { static const char* gm[] = {"Movesets my opponent may choose: Tekken 8 .tkmvst only (default)", "Movesets my opponent may choose: Tekken 8 motbin only", "Movesets my opponent may choose: Tekken 8 .tkmvst and motbin", "Movesets my opponent may choose: Tekken 8 and Tekken 7 (all kinds of file)", "Movesets my opponent may choose: all files my library can use"};
      int sel = m.oppGames == 0 ? std::clamp(m.oppFmt, 1, 3) - 1 : m.oppGames == 1 ? 3 : 4;
      ImGui::SetNextItemWidth(-1);
      if (ImGui::Combo("##oppgames", &sel, gm, 5)) { static const int gg[] = {0, 0, 0, 1, 2}, ff[] = {1, 2, 3, 3, 3}; m.oppGames = gg[sel]; m.oppFmt = ff[sel]; mvsOnApplied[0].clear(); mvsOnApplied[1].clear(); SaveAllSettings(); }
      Tip("Which kind of moveset you accept for your opponent's fighter, and may choose yourself: .tkmvst files (our usual way), motbin folders (Mods\\Movesets), or both, and which games. Both mods follow what you BOTH allow. If one of you allows only .tkmvst and the other only motbin, nothing is shared, so you both use .tkmvst for now and each of you gets a pop-up saying why. If your opponent picks something you do not allow, or a file or folder you do not have, you both get a pop-up and their fighter keeps its normal moveset. A motbin folder only fits its own character and is only put on when fighters load, never in the middle of a round."); }
    bool agreed = false; const std::string st = MvsOnStatus(&agreed);
    ImGui::TextColored(agreed ? ImVec4(0.45f, 0.9f, 0.5f, 1) : ImVec4(1, 0.8f, 0.4f, 1), "%s", st.c_str());
    if (agreed) { const std::string miss = MvsOnMissing(); if (!miss.empty()) ImGui::TextColored(ImVec4(1, 0.6f, 0.4f, 1), "%s", miss.c_str()); }
    { const auto p = MvsPeerNow(); const uint64_t now = GetTickCount64();
      if (p.have && now - p.at < 4000) ImGui::TextDisabled("Opponent: allows it %s, picked: %s, changes %s", (p.flags & kNetAllow) ? "yes" : "no", p.label.empty() ? "their own moveset" : p.label.c_str(), (p.flags & kNetAny) ? "at any time" : "when fighters load");
      else ImGui::TextDisabled("Opponent: not heard from."); }
    { bool known = false; const int pe = MvsFmtPeer(&known); if (known) { ImGui::TextDisabled("Kinds of file: you allow %s, your opponent allows %s. In use now: %s%s.", MvsFmtWords(MvsFmtMine()), MvsFmtWords(pe), MvsFmtWords(MvsFmtNow()), MvsFmtFallback() ? " (nothing in common, so the .tkmvst fallback)" : ""); } }
    ImGui::Separator();
    if (ImGui::Checkbox("Allow my opponent's Mokujin mode", &m.allowMoku)) SaveAllSettings();
    Tip("Default ON. Mokujin picks a random moveset for your opponent's fighter each time it loads (loading screen, new match, rematch). If you untick it your opponent is told, and their fighter keeps its own moveset on both screens.");
    if (ImGui::Checkbox("Allow my opponent's moveset changes on the fly (in the middle of a round)", &m.allowFly)) SaveAllSettings();
    Tip("Default ON. Only matters if your opponent chose to change their moveset any time. If you untick it your opponent is told, and their changes only apply when fighters load (loading, a new match, a rematch, just before round 1), never between rounds. Both mods follow it, so the two screens stay the same.");
    ImGui::SetNextItemWidth(-1); { const char* wt[] = {"Checking: only when someone has a pick or Mokujin set (default, lightest)", "Checking: always while an online match is agreed (heavier)"}; if (ImGui::Combo("##mvsonwatch", &m.onWatch, wt, 2)) SaveAllSettings(); }
    Tip("How often the mod looks at the fighters during an online match. The default does nothing at all until you or your opponent has Mokujin or a moveset chosen, so a normal match costs nothing extra. 'Always' keeps looking every second or so, which only helps to catch a pick the moment your opponent sets it.");
    ImGui::Separator();
    ImGui::TextUnformatted("MY MOVESET ONLINE (my own player only; separate from the offline settings in Library & swap)");
    { const char* modes[] = {"Off (keep my normal moveset)", "Mokujin: a random moveset", "A moveset I choose"};
      ImGui::SetNextItemWidth(-1); if (ImGui::Combo("##onlmode", &m.onlMode, modes, 3)) { MvsRestoreClear(); mvsMokuOnl[0].clear(); mvsMokuOnl[1].clear(); mvsOnApplied[0].clear(); mvsOnApplied[1].clear(); SaveAllSettings(); }
      Tip("Default OFF. Mokujin: a new random moveset each time your fighter loads (loading screen, new match, rematch, just before round 1). Your opponent's mod puts the same one on your fighter on their screen. It never changes in the middle of a round."); }
    ImGui::BeginDisabled(m.onlMode != 2);
    { const mvs::Entry* ce = MvsOnFind(MvsAscii(m.onlPick)); MvsMotPick cmp; const bool curMot = MvsIsMot(m.onlPick) && MvsMotFind(m.onlPick, &cmp); const std::string cur = curMot ? "[motbin] " + cmp.label.substr(7, cmp.label.find('#') - 7) : ce ? ce->label : std::string("(choose a file: used when 'A moveset I choose' is selected)");
      ImGui::SetNextItemWidth(-1);
      if (ImGui::BeginCombo("##onlpick", cur.c_str())) {
          if (m.oppFmt & 2) for (const auto& mp : MvsMotList()) { if (ImGui::Selectable(("[motbin] " + mp.label.substr(7, mp.label.find('#') - 7) + "##om" + mp.label).c_str(), mp.label == m.onlPick)) { m.onlPick = mp.label; MvsRestoreClear(); mvsOnApplied[0].clear(); mvsOnApplied[1].clear(); SaveAllSettings(); } }
          if (m.oppFmt & 1) for (const auto& e : mvsLib) { { const int rk = MvsGameRank(e.file); if (rk > m.oppGames || (rk > 0 && !mvs::GameCanApply(e.game))) continue; } if (ImGui::Selectable((e.label + "##o" + e.file).c_str(), e.file == m.onlPick)) { m.onlPick = e.file; MvsRestoreClear(); mvsOnApplied[0].clear(); mvsOnApplied[1].clear(); SaveAllSettings(); } }
          ImGui::EndCombo(); }
      Tip("Used when 'A moveset I choose' is selected. Your opponent's mod finds the same file by name, so they need it in their library too (built from the same game version and the same animation setting)."); }
    ImGui::SetNextItemWidth(-1); { const char* tm[] = {"Changes only when my fighter loads (loading, new match, rematch) - safest", "Also any time, even in the middle of a round (risky)"}; if (ImGui::Combo("##onltiming", &m.onlTiming, tm, 2)) SaveAllSettings(); }
    Tip("Applies to a moveset you choose. It can also be changed on the fly, even in a round. Your opponent can switch that off with their 'Allow my opponent's moveset changes on the fly' tick; then it only changes at the load window. Changing mid-round can desync or disconnect a match.");
    ImGui::EndDisabled();
    ImGui::BeginDisabled(m.onlMode != 1);
    ImGui::SetNextItemWidth(-1); { const char* pool[] = {"Mokujin pool: the built movesets (Tekken 8 only)", "Mokujin pool: every file in my library (Tekken 8 only)"}; if (ImGui::Combo("##onlpool", &m.onlPool, pool, 2)) SaveAllSettings(); }
    Tip("Used when Mokujin is selected. Your opponent needs the same files. The built movesets are the safest choice because both of you can make them from the game.");
    if (ImGui::Checkbox("Mokujin: never the same moveset twice in a row##onl", &m.onlNoRepeat)) SaveAllSettings();
    ImGui::TextDisabled("Mokujin now: %s", [&] { const int me = VoiceChat::localPlayerSlot.load(); static std::string t; t = (me >= 0 && !mvsMokuOnl[me].empty()) ? mvsMokuOnl[me] : std::string("-"); return t.c_str(); }());
    ImGui::EndDisabled();
    if (m.onlMode == 2 && m.onlTiming == 1) {
        ImGui::BeginDisabled(MvsBusy() || !agreed);
        if (ImGui::Button("Change now (apply during the round)##onl")) { MvsRestoreClear(); const int me = VoiceChat::localPlayerSlot.load(); if (me >= 0 && MvsChgAnyTime(me, true)) { mvsOnApplied[me].clear(); mvsOnReloadAt[me] = GetTickCount64(); mvsNextPoll = 0; } else Notify("MOVESETS ONLINE", "Your opponent does not allow changes during a round, so it only applies when your fighter loads.", 5.0); }
        ImGui::EndDisabled();
        Tip("Puts your chosen moveset on your fighter now, in the middle of the round. Only while your opponent allows changes on the fly. Risky online.");
    } else MvsDim("It is applied automatically when your fighter loads (loading screen, new match, rematch).");
    if (ImGui::Button("Put my normal moveset back##onl")) MvsRestoreNow();
    Tip("Puts your character's own moveset back on your fighter now, and your opponent's mod does the same on their screen. It stays that way until your fighter loads again. Use it if something looks wrong.");
    ImGui::SameLine(); HotkeyRow("Key", 49, &m.keyRestore, "Unassigned by default. Puts your normal moveset back without opening the overlay.");
    ImGui::Separator(); DrawMvsPresets(1);
    MvsDim("Offline (practice) Mokujin and choices are separate: MOVESETS > Library & swap > OFFLINE MOVESET CHANGER.");
    MvsDim("Both of you need: this mod, the same game version, the same 'animations' setting, the movesets built, and the file the other one picked in your library. If a file is missing, that fighter is left alone on both screens. Turn on the log (bottom of the page) and send t8moveset.log if something goes wrong.");
    ImGui::Dummy(ImVec2(0, 4)); ImGui::Separator();
    if (ImGui::Button("Reset this tab to defaults##mvsronline")) MvsResetOnline();
    Tip("Puts the online choices (Mokujin, chosen moveset, timing), the two allow ticks and the checking option back to their defaults. The offline changer is reset in Library & swap.");
}

// ---------------------------------------------------------------- tab: Setup & help
static std::string mvsSetupMsg;
static void DrawMvsSetupTab() {
    MvsCfg& m = Ex.mvs; std::error_code ec;
    if (ImGui::CollapsingHeader("MOVESET ENGINE", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::TextWrapped("Nothing to set up: the engine comes inside the mod package, in the MovesetEngine folder next to the mod, and is found automatically. Keep that folder together with the mod.");
        if (MvsExeOk()) ImGui::TextDisabled("In use: %s%s", mvsEffExe.c_str(), mvsUsingBundled ? "  (included with the mod)" : "  (your own copy)");
        else ImGui::TextColored(ImVec4(1, 0.45f, 0.4f, 1), "Not found. Reinstall the mod package so the MovesetEngine folder is back, or use your own copy below.");
        ImGui::TextDisabled("Advanced: use a different engine file (for example a newer one)");
        ImGui::TextDisabled("Your own copy: %s", m.exe.empty() ? "(none - using the included one)" : m.exe.c_str());
        ImGui::BeginDisabled(pickState.load() == 1);
        if (ImGui::Button("Choose another engine file...")) PickAsync(20, MvsExeOk() ? MvsExeDir() : std::wstring());
        ImGui::EndDisabled();
        Tip("Only if you want to use your own the engine instead of the included one. The choice is saved with your settings (never part of a preset).");
        ImGui::SameLine(); ImGui::BeginDisabled(m.exe.empty()); if (ImGui::Button("Use the included one")) { m.exe.clear(); SaveAllSettings(); mvsSetupMsg = "Using the the engine that comes with the mod."; } ImGui::EndDisabled();
        Tip("Forgets your own copy and goes back to the one that comes with the mod.");
        ImGui::BeginDisabled(!MvsExeOk() || MvsBusy());
        if (ImGui::Button("Test it")) MvsStart("Test the engine", [](mvs::Ctx& c) {
            mvs::Json j; if (!c.Run("asking the engine", {L"games"}, 30000, &j).ok) return;
            const mvs::Json* g = j.Get("games"); int n = 0; bool t8 = false;
            if (g && g->k == mvs::Json::K::Arr) { n = static_cast<int>(g->a.size()); for (const auto& it : g->a) if (mvs::Lower(it.Text("name")).find("tekken 8") != std::string::npos) t8 = true; }
            c.Say(std::string("the engine answered: ") + std::to_string(n) + " game profile(s)" + (t8 ? ", including Tekken 8." : ", but no Tekken 8 profile - wrong or too old a version?"));
            if (!t8) c.Fail("This the engine has no Tekken 8 support.");
        });
        ImGui::EndDisabled();
        Tip("Runs one harmless the engine command and shows what it says. It confirms the path works and the program has Tekken 8 support.");
        if (!mvsSetupMsg.empty()) ImGui::TextDisabled("%s", mvsSetupMsg.c_str());
        ImGui::TextDisabled("Names list: %s, %d characters", mvs::rosterFromFile ? "read from the engine" : "built in", static_cast<int>(mvs::roster.size()));
    }
    if (ImGui::CollapsingHeader("YOUR MOVESET LIBRARY FOLDER", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::TextDisabled("Folder: %s%s", Utf8(MvsLibDir()).c_str(), m.lib.empty() ? "  (default, next to the settings)" : "");
        ImGui::BeginDisabled(pickState.load() == 1); if (ImGui::Button("Choose folder...##mvslib")) PickAsync(21, MvsLibDir()); ImGui::EndDisabled();
        Tip("The folder where your moveset files live. Pick the folder the engine uses if you want to share files with it.");
        ImGui::SameLine(); ImGui::BeginDisabled(m.lib.empty()); if (ImGui::Button("Use default folder##mvslib")) { m.lib.clear(); SaveAllSettings(); mvsLibForce = true; } ImGui::EndDisabled();
        Tip("Back to the 'movesets' folder next to your settings.");
        ImGui::SameLine(); if (ImGui::Button("Open folder##mvslib")) { std::filesystem::create_directories(MvsLibDir(), ec); const std::wstring d = MvsLibDir(); ShellExecuteW(nullptr, L"open", d.c_str(), nullptr, nullptr, SW_SHOWNORMAL); }
        Tip("Opens the folder in Windows Explorer.");
    }
    if (ImGui::CollapsingHeader("GAME BUILD CHECK")) {
        ImGui::TextWrapped("The engine finds the game's data by addresses that belong to one game version. When Tekken 8 gets a patch they move. This page checks your installed game automatically when you open it, and if the game changed, the 'Update for this game version' button on top re-finds the addresses for your build (any Steam build whose code the engine's patterns can still recognise). These two buttons are the same thing, kept here for manual use.");
        ImGui::BeginDisabled(!MvsExeOk() || MvsBusy());
        if (ImGui::Button("Check the game build")) MvsStart("Check the game build", [](mvs::Ctx& c) {
            mvs::Json j; if (!c.Run("scanning the game's program", {L"scan-addresses-t8"}, 120000, &j).ok) return;
            const size_t changes = j.Count("changes"), failed = j.Count("failed");
            c.Say("Game program stamp: " + j.Text("pe_timestamp", "?") + ". Addresses that need a change: " + std::to_string(changes) + ". Not found: " + std::to_string(failed) + ".");
            c.Say(changes == 0 && failed == 0 ? "the engine's addresses match this game. All good." : "This game differs from what the engine knows. Try 'Update the addresses', or get a newer the engine.");
        });
        Tip("Only reads. Tells you whether the engine's built-in addresses match your installed game.");
        static uint64_t armed = 0; const bool isArmed = armed && GetTickCount64() - armed < 6000;
        ImGui::SameLine(); if (ImGui::Button(isArmed ? "Really update the addresses? Press again" : "Update the addresses")) { if (isArmed) { armed = 0; MvsStart("Update the addresses", [](mvs::Ctx& c) { mvs::Json j; if (c.Run("updating the addresses", {L"update-addresses-t8"}, 120000, &j).ok) c.Say("Addresses updated: " + std::to_string(j.Count("updated")) + " changed. Written: " + j.Text("written", "?") + "."); }); } else armed = GetTickCount64(); }
        Tip("Lets the engine look for its addresses in your game's program and writes what it finds into its own game_addresses.ini (next to MovesetEngine.exe). It changes nothing in the game and nothing in this mod. Press twice to confirm.");
        ImGui::EndDisabled();
    }
    if (ImGui::CollapsingHeader("HOW TO SWAP MOVESETS (STEP BY STEP)")) {
        ImGui::BulletText("1. Nothing to set up: the engine is included. After a Tekken 8 patch press the amber 'Update for this game version' button on top, if it shows.");
        ImGui::BulletText("2. Get movesets tab: press 'Build ... moveset file(s)' (once; takes a minute or more).");
        ImGui::BulletText("3. Start a practice or versus fight so both fighters are on screen.");
        ImGui::BulletText("4. Library & swap tab: tick the practice-only box, pick a character in the list, press 'Apply to Player 1' (or 2).");
        ImGui::BulletText("5. The moveset stays until the game loads the character again; then apply it again.");
        ImGui::BulletText("Put it back: 'Put Player 1 back to its own moveset', or just leave the fight.");
        ImGui::PushTextWrapPos(0.0f);
        ImGui::TextWrapped("Good to know: a moveset only exists on your game. Online, your opponent's game does not have it, so the match breaks (desync) and ranked does not allow it. That is why the buttons stay locked until you tick the practice-only box, and why swaps are refused during an online match. Swapping the same moveset for both players online would need both players to have this mod and agree; that is not built yet.");
        ImGui::PopTextWrapPos();
    }
    if (ImGui::CollapsingHeader("IT DOES NOT WORK: WHAT TO TRY")) {
        ImGui::BulletText("'Could not start the engine': the path is wrong, or an antivirus program blocked it. Choose it again.");
        ImGui::BulletText("'Not reachable / not running / no player': start Tekken 8 first and get both fighters on screen, then press 'Read the players now'.");
        ImGui::BulletText("It worked before but not after a game update: use 'Check the game build', then get a newer the engine.");
        ImGui::BulletText("The fighter looks odd or freezes: apply the character's own moveset again ('Put back'), or leave the fight and enter it again.");
        ImGui::BulletText("Still stuck: tick the log box at the bottom of this tab, repeat what failed once, and send me t8moveset.log together with a copy of the 'Details' box.");
    }
    DrawMvsLog();
    ImGui::Dummy(ImVec2(0, ImGui::GetTextLineHeight()));
    if (ImGui::Button("Reset this tab to defaults##mvsr4")) { MvsResetAll(); mvsSetupMsg.clear(); }
    Tip("Every option of this chapter back to its default and the log turned off. Your MovesetEngine.exe path and your library folder are kept.");
}

static void MvsHotkeyApply(int slot) {   // the keys that put the selected moveset on a fighter (offline practice only, same checks as the buttons)
    MvsLibRefresh();
    if (libPickMot) { const OfEnt* mf = nullptr; for (const auto& f : ofList) if (f.name == ofSel) mf = &f;
        if (mf) { if (!Ex.mvs.ack) Notify("MOVESETS", "Tick the practice-only box first (MOVESETS > Library & swap).", 4.0); else if (MvsOnlineNow()) Notify("MOVESETS", "Not allowed in an online match here (see the Online practice tab).", 4.0); else if (MvsMotLibBusy()) Notify("MOVESETS", "Still busy, try again in a moment.", 3.0); else MvsMotLibPut(*mf, slot); return; } }
    const mvs::Entry* e = MvsSelected();
    if (!e) { Notify("MOVESETS", "Pick a moveset in the list first (MOVESETS > Library & swap).", 4.0); return; }
    if (!mvs::GameCanApply(e->game)) { Notify("MOVESETS", "That file is for another game and cannot be put on a Tekken 8 fighter.", 4.0); return; }
    if (!MvsExeOk() || MvsBusy()) { Notify("MOVESETS", "Not ready: the engine is missing or another job is still running.", 4.0); return; }
    MvsApplyJob(e->path, e->label, slot);   // checks the practice-only box and refuses in an online match
}
static unsigned long long MvsEstimateBuild() {   // a rough size for a full build: the average of the files you already built, or a typical figure
    unsigned long long sum = 0; int n = 0; for (const auto& e : mvsLib) if (std::string(MvsSourceOf(e)) == "built") { sum += static_cast<unsigned long long>(e.size); ++n; }
    const unsigned long long per = n >= 5 ? sum / n : 30ull * 1048576ull;
    return per * static_cast<unsigned long long>((std::max)(static_cast<size_t>(1), mvs::roster.size()));
}
static bool mvsOfferSnoozed = false;
static void DrawMvsOffer() {   // a first-run question across the top of the page: build the movesets now?
    MvsCfg& m = Ex.mvs; if (!m.offer || m.autoBuild || mvsOfferSnoozed || MvsBusy()) return;
    const MvsTkInfo tk = MvsTk(); if (!tk.ok || !MvsExeOk() || mvsMadeState != 1) return;
    MvsLibRefresh(); const MvsStore& st = MvsStorage(); const unsigned long long need = MvsEstimateBuild(); const bool tight = st.freeB > 0 && st.freeB < need + 2ull * 1073741824ull;
    ImGui::BeginChild("##mvsoffer", ImVec2(0, ImGui::GetTextLineHeightWithSpacing() * 6.2f), true);
    ImGui::PushTextWrapPos(0.0f);
    ImGui::TextUnformatted(mvsLib.empty() ? "You have no movesets yet. Build one for every character from the game's own files now?" : "Not every character is built from the game's files yet. Build them now?");
    ImGui::TextDisabled("This needs roughly %s of disk space (more with the 'fast' or 'no compression' file sizes). %s free on this drive.", MvsSizeText(static_cast<long long>(need)).c_str(), st.freeB ? MvsSizeText(static_cast<long long>(st.freeB)).c_str() : "unknown");
    ImGui::PopTextWrapPos();
    if (tight) ImGui::TextColored(ImVec4(1, 0.8f, 0.3f, 1), "There may not be enough free space on this drive.");
    ImGui::BeginDisabled(tight);
    if (ImGui::Button("Build now")) MvsBuildAll(false, false);
    ImGui::EndDisabled();
    Tip("Builds the movesets with the choices on the Get movesets tab (default: everything, small files). It takes a while, shows progress, can be cancelled, and the game keeps running.");
    ImGui::SameLine(); if (ImGui::Button("Not now")) mvsOfferSnoozed = true;
    Tip("Hides this until you start the game again.");
    ImGui::SameLine(); if (ImGui::Button("Don't ask again")) { m.offer = false; SaveAllSettings(); }
    Tip("Never shows this question again. You can turn it back on with the tick on the Get movesets tab.");
    ImGui::EndChild();
}


// ---- asset packs (.pak + .utoc + .ucas): models, effects, voices and animation files the game loads by itself from Polaris\Content\Paks\Mods (v0.68_133). Listed, turned off / on by renaming, and copied in from a moveset folder's "paks" subfolder.
struct PkEnt { std::string stem; uint64_t pak = 0, utoc = 0, ucas = 0; bool off = false; std::vector<std::filesystem::path> files; std::string from; };
static std::vector<PkEnt> pkGame, pkKept; static uint64_t pkAt = 0; static std::mutex pkMx; static std::string pkStatus; static std::atomic<bool> pkBusy{false};
static std::filesystem::path PkGameDir() { const std::wstring exe = MvsGameExe(); if (exe.empty()) return {}; return std::filesystem::path(exe).parent_path().parent_path().parent_path() / L"Content" / L"Paks" / L"Mods"; }
static void PkScanDir(const std::filesystem::path& dir, const std::string& from, std::vector<PkEnt>& out) {
    std::error_code ec; if (dir.empty()) return; std::map<std::string, PkEnt> m;
    for (std::filesystem::directory_iterator it(dir, std::filesystem::directory_options::skip_permission_denied, ec), end; !ec && it != end; it.increment(ec)) {
        std::error_code e2; if (!it->is_regular_file(e2)) continue; std::string n = Utf8(it->path().filename().wstring()); bool off = false;
        if (n.size() > 4 && mvs::Lower(n.substr(n.size() - 4)) == ".off") { off = true; n.resize(n.size() - 4); }
        const size_t dot = n.find_last_of('.'); if (dot == std::string::npos) continue; const std::string ext = mvs::Lower(n.substr(dot)); if (ext != ".pak" && ext != ".utoc" && ext != ".ucas") continue;
        const uint64_t sz = it->file_size(e2); PkEnt& e = m[mvs::Lower(n.substr(0, dot))]; if (e.stem.empty()) { e.stem = n.substr(0, dot); e.from = from; } e.off = e.off || off; e.files.push_back(it->path());
        if (ext == ".pak") e.pak = sz; else if (ext == ".utoc") e.utoc = sz; else e.ucas = sz; }
    for (auto& kv : m) out.push_back(std::move(kv.second));
}
static void PkScan() {
    std::vector<PkEnt> g, k; PkScanDir(PkGameDir(), std::string(), g);
    for (const auto& f : ofList) PkScanDir(f.p / L"paks", f.name, k);
    pkGame.swap(g); pkKept.swap(k);
}
static void PkToggle(const PkEnt& e) {   // turn a pack off / on by adding / removing ".off" on its files (the game ignores a file that does not end in .pak / .utoc / .ucas)
    int bad = 0; for (const auto& f : e.files) { std::error_code ec; std::filesystem::path to = f; if (e.off) { const std::string n = Utf8(f.filename().wstring()); to = f.parent_path() / WidenUtf8(n.substr(0, n.size() - 4)); } else to = f.wstring() + L".off"; std::filesystem::rename(f, to, ec); if (ec) ++bad; }
    { std::lock_guard lk(pkMx); pkStatus = bad ? "Could not rename " + std::to_string(bad) + " file(s). Close the game and try again." : std::string("'") + e.stem + (e.off ? "' is on again." : "' is turned off. Restart the game for it to take effect."); }
    pkAt = 0;
}
static void PkInstallThread(std::vector<std::filesystem::path> files, std::filesystem::path dest, std::string stem) {
    int ok = 0, bad = 0; std::error_code ec; std::filesystem::create_directories(dest, ec);
    for (const auto& f : files) { std::error_code e2; const auto to = dest / f.filename(); const std::filesystem::path tmp = to.wstring() + L".part";
        std::filesystem::copy_file(f, tmp, std::filesystem::copy_options::overwrite_existing, e2); if (!e2) { std::filesystem::rename(tmp, to, e2); } if (e2) { ++bad; std::error_code e3; std::filesystem::remove(tmp, e3); } else ++ok; }
    { std::lock_guard lk(pkMx); pkStatus = bad ? "Copying '" + stem + "' failed for " + std::to_string(bad) + " file(s) (disk full, or the game is using the file)." : "Copied '" + stem + "' into the game's Paks\\Mods folder. Restart the game for it to take effect."; }
    pkAt = 0; pkBusy = false;
}
static void DrawMvsPackSection() {
    const uint64_t now = GetTickCount64(); if (!pkAt || now - pkAt > 5000) { PkScan(); pkAt = now; }
    if (!ImGui::CollapsingHeader("ASSET PACKS (models, effects, voices, animation files)##pk")) return;
    Tip("These are separate from the moveset files. A pack is three files with the same name (.pak, .utoc, .ucas). The game loads them by itself from its Paks\\Mods folder, so a custom character looks and sounds right.");
    ImGui::TextWrapped("A moveset folder can come with a pack for its character (for example a new model and its effects). The pack is not part of moveset.anmbin. To keep a pack with a moveset, put its three files in a folder named 'paks' inside the moveset folder.");
    const std::filesystem::path gd = PkGameDir(); ImGui::TextDisabled("Game folder: %s", gd.empty() ? "(not found)" : Utf8(gd.wstring()).c_str());
    if (ImGui::SmallButton("Open the game's pack folder##pkopen")) { std::error_code ec; if (!gd.empty()) { std::filesystem::create_directories(gd, ec); const std::wstring d = gd.wstring(); ShellExecuteW(nullptr, L"open", d.c_str(), nullptr, nullptr, SW_SHOWNORMAL); } }
    Tip("Opens Paks\\Mods in Windows.");
    { std::string st; { std::lock_guard lk(pkMx); st = pkStatus; } if (!st.empty()) ImGui::TextWrapped("%s", st.c_str()); }
    const auto row = [&](const PkEnt& e, bool kept) {
        ImGui::PushID(&e); ImGui::BulletText("%s", e.stem.c_str());
        if (ImGui::IsItemHovered()) { ImGui::BeginTooltip(); ImGui::TextUnformatted(e.stem.c_str()); for (const auto& pf : e.files) ImGui::TextDisabled("%s", Utf8(pf.filename().wstring()).c_str()); ImGui::TextDisabled("Right-click for more."); ImGui::EndTooltip(); }
        if (ImGui::BeginPopupContextItem("##pkctx")) {   // the right-click menu of an asset pack
            ImGui::TextDisabled("%s (asset pack)", e.stem.c_str()); ImGui::Separator();
            if (!kept) { if (ImGui::MenuItem(e.off ? "Turn on (restart the game)" : "Turn off (restart the game)")) PkToggle(e); }
            else { bool here = false; for (const auto& g : pkGame) if (mvs::Lower(g.stem) == mvs::Lower(e.stem)) here = true; if (ImGui::MenuItem("Copy into the game", nullptr, false, !here && !pkBusy.load() && e.pak && e.utoc && e.ucas && !gd.empty())) { pkBusy = true; { std::lock_guard lk(pkMx); pkStatus = "Copying '" + e.stem + "'..."; } std::thread(PkInstallThread, e.files, gd, e.stem).detach(); } }
            ImGui::Separator();
            if (ImGui::MenuItem("Show in folder", nullptr, false, !e.files.empty())) MvsReveal(e.files[0].wstring());
            if (ImGui::MenuItem("Copy name")) ImGui::SetClipboardText(e.stem.c_str());
            if (ImGui::MenuItem("Copy folder path", nullptr, false, !e.files.empty())) ImGui::SetClipboardText(Utf8(e.files[0].parent_path().wstring()).c_str());
            ImGui::EndPopup(); }
        ImGui::SameLine();
        const bool full = e.pak && e.utoc && e.ucas; ImGui::TextDisabled("%s  %s%s%s", MvsSizeText(static_cast<long long>(e.pak + e.utoc + e.ucas)).c_str(), full ? "all 3 files" : "NOT all 3 files (it will not load)", kept && !e.from.empty() ? "  - kept with " : "", kept ? e.from.c_str() : "");
        ImGui::SameLine();
        if (!kept) { if (ImGui::SmallButton(e.off ? "Turn on" : "Turn off")) PkToggle(e); Tip(e.off ? "Gives the files their normal names again. Restart the game." : "Adds .off to the three file names so the game ignores the pack. Nothing is deleted. Restart the game."); }
        else { bool here = false; for (const auto& g : pkGame) if (mvs::Lower(g.stem) == mvs::Lower(e.stem)) here = true;
            ImGui::BeginDisabled(here || pkBusy.load() || !full || gd.empty()); if (ImGui::SmallButton("Copy into the game")) { pkBusy = true; { std::lock_guard lk(pkMx); pkStatus = "Copying '" + e.stem + "'..."; } std::thread(PkInstallThread, e.files, gd, e.stem).detach(); } ImGui::EndDisabled();
            Tip(here ? "Already in the game's pack folder." : "Copies the three files into the game's Paks\\Mods folder (in the background; the original stays here)."); }
        ImGui::PopID(); };
    ImGui::TextDisabled("In the game now: %d", static_cast<int>(pkGame.size())); for (const auto& e : pkGame) row(e, false);
    if (!pkKept.empty()) { ImGui::Spacing(); ImGui::TextDisabled("Kept with movesets: %d", static_cast<int>(pkKept.size())); for (const auto& e : pkKept) row(e, true); }
}


// ---- CHECK A MOTBIN FOLDER AGAINST THE FIGHTER IN THE GAME (v0.68_134). READ ONLY: nothing is written to the game or to the files.
// Finds the player table and the "moveset pointer" place in the game's program by byte patterns (the same patterns another public tool uses), reads the fighter that is loaded, and compares it with the folder.
struct MotLiveAddr { bool scanned = false; uintptr_t p1Off = 0, motOff = 0; std::string note; };
static MotLiveAddr motAddr; static std::atomic<bool> motScanBusy{false}; static std::mutex motMx; static std::vector<std::pair<int, std::string>> motRes;   // int: 1 good, 0 note, -1 problem
static bool MotAob(const char* pat, uintptr_t lo, uintptr_t hi, uintptr_t& out) {
    std::vector<int> pb; for (const char* c = pat; *c;) { while (*c == ' ') ++c; if (!*c) break; if (c[0] == '?') { pb.push_back(-1); while (*c && *c != ' ') ++c; } else { pb.push_back(static_cast<int>(strtoul(std::string(c, 2).c_str(), nullptr, 16))); c += 2; } }
    if (pb.empty()) return false; const size_t chunk = 1u << 20; std::vector<uint8_t> buf(chunk + pb.size());
    for (uintptr_t a = lo; a < hi; a += chunk) {
        const size_t n = static_cast<size_t>((std::min)(static_cast<uintptr_t>(chunk + pb.size()), hi - a)); if (n < pb.size()) break; if (!rs::Rd(a, buf.data(), n)) continue;
        for (size_t i = 0; i + pb.size() <= n; ++i) { size_t j = 0; for (; j < pb.size(); ++j) if (pb[j] >= 0 && buf[i + j] != static_cast<uint8_t>(pb[j])) break; if (j == pb.size()) { out = a + i; return true; } }
    }
    return false;
}
static void MotScanThread() {
    MotLiveAddr r; const uintptr_t base = rs::ModBase(); uintptr_t m = 0; int32_t disp = 0; uint32_t off = 0;
    if (MotAob("4C 89 35 ?? ?? ?? ?? 41 88 5E 28 66 41 89 9E 88 00 00 00 E8 ?? ?? ?? ?? 41 88 86 8A 00 00 00", base + 0x5A00000, base + 0x6F00000, m) && rs::Rd(m + 3, &disp, 4)) r.p1Off = static_cast<uintptr_t>(static_cast<intptr_t>(m + 7) + disp) - base; else r.note = "The player table was not found in this version of the game.";
    m = 0; if (MotAob("48 89 91 ?? ?? ?? 00 4C 8B D9 48 89 91 ?? ?? ?? 00 48 8B DA 48 89 91 ?? ?? ?? 00 48 89 91 ?? ?? ?? 00 0F B7 02 89 81 ?? ?? ?? 00 B8 01 80 00 80", base + 0x1800000, base + 0x2800000, m) && rs::Rd(m + 3, &off, 4)) r.motOff = off; else if (r.note.empty()) r.note = "The place where a fighter keeps its moveset was not found in this version of the game.";
    r.scanned = true; { std::lock_guard lk(motMx); motAddr = r; }
    gfx::LogLine(mvs::logMvs, "motbin check: player table offset 0x%llX, moveset pointer offset 0x%llX %s", static_cast<unsigned long long>(r.p1Off), static_cast<unsigned long long>(r.motOff), r.note.c_str());
    motScanBusy = false;
}
static int MotSlotRoster(int slot) {
    MotLiveAddr a; { std::lock_guard lk(motMx); a = motAddr; }
    if (!a.scanned) { if (!motScanBusy.exchange(true)) std::thread(MotScanThread).detach(); return -1; }
    if (!a.p1Off) return -1;
    uintptr_t root = 0, player = 0; uint32_t ch = 0; const uintptr_t base = rs::ModBase();
    if (!rs::Rd(base + a.p1Off, &root, 8) || !root || !rs::Rd(root + 0x30 + static_cast<uintptr_t>(slot) * 8, &player, 8) || !player || !rs::Rd(player + 0x168, &ch, 4)) return -1;
    for (size_t i = 0; i < mvs::roster.size(); ++i) if (mvs::roster[i].runtime >= 0 && mvs::roster[i].runtime == static_cast<int>(ch)) return static_cast<int>(i);
    for (size_t i = 0; i < mvs::roster.size(); ++i) if (mvs::roster[i].runtime < 0 && mvs::roster[i].id == static_cast<int>(ch)) return static_cast<int>(i);
    return -1;
}
static void MotCheck(const OfEnt& f, int slot) {
    std::vector<std::pair<int, std::string>> out; const auto add = [&](int k, const std::string& t) { out.push_back({k, t}); gfx::LogLine(mvs::logMvs, "motbin check [%s, player %d]: %s", f.name.c_str(), slot + 1, t.c_str()); };
    // 1. the file
    uint8_t h[0x240] = {}; uint64_t fileMoves = 0; bool fileOk = false;
    { std::ifstream in(f.p / L"moveset.motbin", std::ios::binary); in.read(reinterpret_cast<char*>(h), sizeof h); fileOk = in.gcount() == static_cast<std::streamsize>(sizeof h) && h[8] == 'T' && h[9] == 'E' && h[10] == 'K'; if (fileOk) memcpy(&fileMoves, h + 0x238, 8); }
    if (!fileOk) add(-1, "moveset.motbin is missing, too small, or is not a Tekken 8 moveset (no TEK mark).");
    else add(1, "moveset.motbin looks right: " + MvsSizeText(static_cast<long long>(f.motbin)) + ", " + std::to_string(fileMoves) + " moves.");
    if (!f.anmbin) add(0, "No moveset.anmbin in this folder: the animations would stay the fighter's own."); else add(1, "moveset.anmbin: " + MvsSizeText(static_cast<long long>(f.anmbin)) + ".");
    // 2. the game
    MotLiveAddr a; { std::lock_guard lk(motMx); a = motAddr; }
    if (!a.scanned) { add(0, "Looking up the game's addresses first. Press the button again in a moment."); if (!motScanBusy.exchange(true)) std::thread(MotScanThread).detach(); std::lock_guard lk(motMx); motRes = out; return; }
    if (!a.p1Off || !a.motOff) { add(-1, a.note.empty() ? "The game's addresses were not found." : a.note); std::lock_guard lk(motMx); motRes = out; return; }
    const uintptr_t base = rs::ModBase(); uintptr_t root = 0, player = 0, mot = 0; uint32_t chara = 0; uint8_t written = 0; char sig[4] = {}; uint64_t liveMoves = 0;
    if (!rs::Rd(base + a.p1Off, &root, 8) || !root || !rs::Rd(root + 0x30 + static_cast<uintptr_t>(slot) * 8, &player, 8) || !player) { add(-1, "No fighter is loaded in player " + std::to_string(slot + 1) + ". Start an offline Practice fight first."); std::lock_guard lk(motMx); motRes = out; return; }
    rs::Rd(player + 0x168, &chara, 4); rs::Rd(player + a.motOff, &mot, 8);
    if (!mot || !rs::Rd(mot + 8, sig, 3) || sig[0] != 'T' || sig[1] != 'E' || sig[2] != 'K') { add(-1, "The fighter's moveset in the game does not look right (no TEK mark). Nothing was changed."); std::lock_guard lk(motMx); motRes = out; return; }
    rs::Rd(mot + 2, &written, 1); rs::Rd(mot + 0x238, &liveMoves, 8);
    add(1, "Player " + std::to_string(slot + 1) + " in the game: " + MvsCharText(chara) + ", moveset loaded (" + std::to_string(liveMoves) + " moves).");
    bool same = false; for (const auto& r : mvs::roster) if (mvs::Lower(r.code) == mvs::Lower(f.code) && (r.id == static_cast<int>(chara) || r.runtime == static_cast<int>(chara))) same = true;
    if (f.code.empty()) add(0, "moveset.ini has no OriginalCharacter, so the character cannot be compared.");
    else if (same) add(1, "Same character: the folder is for " + (f.charName.empty() ? f.code : f.charName) + " and so is the fighter.");
    else add(-1, "Different character: the folder is for " + (f.charName.empty() ? f.code : f.charName) + ", the fighter is " + MvsCharText(chara) + ". The animations would not fit.");
    if (fileOk && same) add(0, fileMoves == liveMoves ? "Same number of moves as the game's own moveset (an unchanged copy, or a small edit)." : "The folder has " + std::to_string(fileMoves) + " moves, the game's own has " + std::to_string(liveMoves) + " (a changed moveset).");
    add(0, "This was only a check: nothing was written to the game or to your files. Putting a moveset on a fighter comes in the next step.");
    std::lock_guard lk(motMx); motRes = out;
}


static std::atomic<bool> motApplyBusy{false}; static bool motAck = false;
static void MotSetRes(std::vector<std::pair<int, std::string>> v) { std::lock_guard lk(motMx); motRes = std::move(v); }
static void MotApplyThread(OfEnt f, int slot, bool restore) {   // runs on its own thread: reading a 4 to 7 MB file and converting it must not stall a frame
    std::vector<std::pair<int, std::string>> out; const auto done = [&](int k, const std::string& t) { out.push_back({k, t}); gfx::LogLine(mvs::logMvs, "motbin %s [%s, player %d]: %s", restore ? "restore" : "put on", f.name.c_str(), slot + 1, t.c_str()); MotSetRes(out); motApplyBusy = false; };
    MotLiveAddr a; { std::lock_guard lk(motMx); a = motAddr; }
    if (!a.p1Off || !a.motOff) { done(-1, "The game's addresses were not found, so nothing was changed."); return; }
    const uintptr_t base = rs::ModBase(); uintptr_t root = 0, player = 0; uint32_t chara = 0;
    if (!rs::Rd(base + a.p1Off, &root, 8) || !root || !rs::Rd(root + 0x30 + static_cast<uintptr_t>(slot) * 8, &player, 8) || !player) { done(-1, "No fighter is loaded in player " + std::to_string(slot + 1) + ". Start an offline Practice fight first."); return; }
    rs::Rd(player + 0x168, &chara, 4); std::string msg;
    if (restore) { const bool ok = motbridge::Restore(slot, player, a.motOff, msg); done(ok ? 1 : -1, msg); return; }
    bool same = false; for (const auto& r : mvs::roster) if (mvs::Lower(r.code) == mvs::Lower(f.code) && (r.id == static_cast<int>(chara) || r.runtime == static_cast<int>(chara))) same = true;
    if (!same) { done(-1, "Not the same character (the folder is for " + (f.charName.empty() ? f.code : f.charName) + ", the fighter is " + MvsCharText(chara) + "). Nothing was changed."); return; }
    const bool ok = motbridge::Inject(Utf8(f.p.wstring()), slot, player, a.motOff, msg); done(ok ? 1 : -1, msg);
}

static bool MvsMotLibBusy() { return motApplyBusy.load(); }
static std::vector<std::pair<int, std::string>> MvsMotLibRes() { std::lock_guard lk(motMx); return motRes; }
static void MvsMotLibPut(const OfEnt& f, int which) {
    if (motApplyBusy.exchange(true)) return;
    const OfEnt copy = f; OfEnt none;
    if (which <= 1) std::thread(MotApplyThread, copy, which, false).detach();
    else if (which == 2) std::thread([copy] { MotApplyThread(copy, 0, false); motApplyBusy = true; MotApplyThread(copy, 1, false); }).detach();
    else std::thread(MotApplyThread, none, which - 3, true).detach();
}
// ---- online: put a motbin folder on my fighter (or on the opponent's fighter on my screen), or undo it. Runs on its own thread; the result is picked up by the changer loop.
static std::atomic<int> motOnBusy{0}; static std::atomic<int> motOnRes[2]; static std::string motOnMsg[2];   // result: 0 none, 1 done, 2 failed (try again), 3 refused (tell the player, no retry)
static bool MvsMotOnBusy() { return motOnBusy.load() != 0; }
static int MvsMotOnTake(int s) { return motOnRes[s].exchange(0); }
static std::string MvsMotOnMsg(int s) { std::lock_guard lk(motMx); return motOnMsg[s]; }
static void MvsMotOnlineThread(int s, std::wstring folder, std::string code, bool restore) {
    struct G { ~G() { motOnBusy = 0; } } g; int res = 2; std::string msg;
    do {
        { bool sc; { std::lock_guard lk(motMx); sc = motAddr.scanned; } if (!sc) { if (!motScanBusy.exchange(true)) MotScanThread(); else for (int i = 0; i < 50 && motScanBusy.load(); ++i) Sleep(100); } }
        MotLiveAddr a; { std::lock_guard lk(motMx); a = motAddr; }
        if (!a.p1Off || !a.motOff) { msg = "The game's addresses were not found."; break; }
        const uintptr_t base = rs::ModBase(); uintptr_t root = 0, player = 0; uint32_t chara = 0;
        if (!rs::Rd(base + a.p1Off, &root, 8) || !root || !rs::Rd(root + 0x30 + static_cast<uintptr_t>(s) * 8, &player, 8) || !player) { msg = "No fighter is loaded in player " + std::to_string(s + 1) + " yet."; break; }
        rs::Rd(player + 0x168, &chara, 4);
        if (restore) { const bool ok = motbridge::Restore(s, player, a.motOff, msg); res = ok ? 1 : 2; break; }
        bool same = false; for (const auto& r : mvs::roster) if (mvs::Lower(r.code) == mvs::Lower(code) && (r.id == static_cast<int>(chara) || r.runtime == static_cast<int>(chara))) same = true;
        if (!same) { msg = "A motbin moveset only fits the character it was made for (" + code + "); the fighter on player " + std::to_string(s + 1) + " is " + MvsCharText(chara) + ", so it keeps its normal moveset."; res = 3; break; }
        const bool ok = motbridge::Inject(Utf8(folder), s, player, a.motOff, msg); res = ok ? 1 : 2;
    } while (false);
    gfx::LogLine(mvs::logMvs, "motbin online %s [player %d]: %s", restore ? "restore" : "put on", s + 1, msg.c_str());
    { std::lock_guard lk(motMx); motOnMsg[s] = msg; } motOnRes[s] = res;
}
static void MvsMotOnlineStart(int s, const std::wstring& folder, const std::string& code, bool restore) { motOnBusy = 1; std::thread(MvsMotOnlineThread, s, folder, code, restore).detach(); }

// ---- CONVERTERS (v0.68_141). Both go through the running game, offline Practice only, and put the fighter's normal moveset back afterwards.
//   motbin folder -> .tkmvst : the folder's moves are put on a fighter, the engine saves that fighter as a .tkmvst, the normal moveset is put back.
//   .tkmvst -> motbin folder : the engine puts the .tkmvst on a fighter, the moves are read from the game into a folder, the normal moveset is put back.
static bool MotSlotInfo(int slot, uintptr_t& player, uint32_t& chara, MotLiveAddr& a, std::string& why) {
    { bool sc; { std::lock_guard lk(motMx); sc = motAddr.scanned; } if (!sc) { if (!motScanBusy.exchange(true)) MotScanThread(); else for (int i = 0; i < 50 && motScanBusy.load(); ++i) Sleep(100); } }
    { std::lock_guard lk(motMx); a = motAddr; }
    if (!a.p1Off || !a.motOff) { why = "The game's addresses were not found. Start the game and an offline Practice fight first."; return false; }
    const uintptr_t base = rs::ModBase(); uintptr_t root = 0; player = 0; chara = 0;
    if (!rs::Rd(base + a.p1Off, &root, 8) || !root || !rs::Rd(root + 0x30 + static_cast<uintptr_t>(slot) * 8, &player, 8) || !player) { why = "No fighter is loaded in Player " + std::to_string(slot + 1) + ". Start an offline Practice fight first."; return false; }
    rs::Rd(player + 0x168, &chara, 4); return true;
}
static const mvs::Fighter* ConvRoster(uint32_t chara) { for (const auto& r : mvs::roster) if (r.runtime >= 0 && r.runtime == static_cast<int>(chara)) return &r; for (const auto& r : mvs::roster) if (r.runtime < 0 && r.id == static_cast<int>(chara)) return &r; return nullptr; }
static std::string ConvFirstWord(std::string n) { n = n.substr(0, n.find(' ')); std::string r; for (char ch : n) if (std::isalnum(static_cast<unsigned char>(ch))) r += static_cast<char>(std::toupper(static_cast<unsigned char>(ch))); return r.empty() ? std::string("FIGHTER") : r; }
static void ConvMotToTk(const OfEnt& fo, int slot) {
    if (!MvsSwapAllowed() || MvsBusy()) return; const OfEnt f = fo;
    const std::wstring lib = MvsLibDir(); const std::wstring stamp = mvs::TimeStamp4(); const std::string cats = kMvsCatsArg[std::clamp(Ex.mvs.cats, 0, 2)]; const bool noArch = Ex.mvs.noArchive;
    MvsStart("Convert a motbin folder to a .tkmvst", [=](mvs::Ctx& c) {
        uintptr_t player = 0; uint32_t chara = 0; MotLiveAddr a; std::string why;
        if (!MotSlotInfo(slot, player, chara, a, why)) { c.Fail(why); return; }
        const mvs::Fighter* fr = ConvRoster(chara); if (!fr || mvs::Lower(fr->code) != mvs::Lower(f.code)) { c.Fail("The folder is for " + (f.charName.empty() ? f.code : f.charName) + " but the fighter on Player " + std::to_string(slot + 1) + " is " + MvsCharText(chara) + ". Pick that character in Practice first."); return; }
        std::error_code ec; std::filesystem::create_directories(lib, ec); const std::filesystem::path tmp = std::filesystem::path(lib) / (L"_conv_" + stamp + L"_p" + std::to_wstring(slot + 1));
        c.Status("putting the folder's moves on the fighter"); std::string msg; if (!motbridge::Inject(Utf8(f.p.wstring()), slot, player, a.motOff, msg)) { c.Fail(msg); return; } c.Say(msg);
        std::vector<std::wstring> args = {L"export-t8", tmp.wstring(), std::to_wstring(slot), mvs::W(cats)}; if (noArch) args.push_back(L"no-archive");
        const mvs::Outcome o = c.Run("saving the fighter as a .tkmvst", args, 300000, nullptr);
        std::string rm; motbridge::Restore(slot, player, a.motOff, rm); c.Say(rm);   // always put the normal moveset back
        if (!o.ok) { std::filesystem::remove_all(tmp, ec); return; }
        const auto file = mvs::FirstTkmvst(tmp); if (file.empty()) { c.Fail("The engine said it saved the file, but no file was found."); std::filesystem::remove_all(tmp, ec); return; }
        std::wstring stem = mvs::SafeName(WidenUtf8(f.charName.empty() ? f.name : f.charName)) + L" (converted " + stamp.substr(0, 4) + L")";
        const auto dst = mvs::UniquePath(lib, stem, L".tkmvst"); std::filesystem::rename(file, dst, ec); std::filesystem::remove_all(tmp, ec);
        if (ec) c.Fail("The new file could not be moved into the library: " + ec.message()); else { c.Say("Made: " + mvs::U8(dst.filename().wstring()) + ". It holds the folder's moves with this fighter's own animations."); mvsLibForce = true; }
    });
}
static void ConvTkToMot(const mvs::Entry& eo, int slot) {
    if (!MvsSwapAllowed() || MvsBusy()) return; const mvs::Entry e = eo; const std::wstring stamp = mvs::TimeStamp4(); const std::wstring file = e.path;
    const std::filesystem::path root = OfDir(); const std::string ver = mvs::TkdataStamp(mvs::TkdataPath());
    MvsStart("Convert a .tkmvst to a motbin folder", [=](mvs::Ctx& c) {
        if (root.empty()) { c.Fail("The game's Mods\\Movesets folder was not found."); return; }
        uintptr_t player = 0; uint32_t chara = 0; MotLiveAddr a; std::string why;
        if (!MotSlotInfo(slot, player, chara, a, why)) { c.Fail(why); return; }
        const mvs::Fighter* fr = ConvRoster(chara); if (!fr) { c.Fail("I do not know this character (" + MvsCharText(chara) + ")."); return; }
        const std::string own = fr->name; const std::wstring ownFile = MvsFindOwn(own);
        mvs::Json j; if (!c.Run("putting the .tkmvst on the fighter", {L"import-t8", file, std::to_wstring(slot)}, 240000, &j).ok) return;
        const std::string sc = j.Text("source_character"); bool same = true; if (!sc.empty() && sc.find_first_not_of("0123456789") == std::string::npos) same = static_cast<uint32_t>(atoll(sc.c_str())) == chara;
        std::string folderName, msg; uint64_t mv = 0; bool ok = false;
        if (!same) c.Fail("This .tkmvst is for another character than the fighter on Player " + std::to_string(slot + 1) + " (" + MvsCharText(chara) + "), so nothing was saved. Pick the right character in Practice.");
        else {
            c.Status("reading the moves out of the game"); std::error_code ec; const std::string base = "TK8_" + ConvFirstWord(own) + "_CONVERTED"; std::filesystem::path dir = root / mvs::W(base);
            for (int i = 2; std::filesystem::exists(dir, ec) && i < 100; ++i) dir = root / mvs::W(base + "_" + std::to_string(i));
            ok = motbridge::Extract(player, a.motOff, Utf8(dir.wstring()), fr->code, own, ver.empty() ? "converted from a .tkmvst" : ver, mv, msg);
            if (ok) { std::ofstream sf(dir / L"moveset.source", std::ios::trunc); sf << "converted\n"; folderName = Utf8(dir.filename().wstring()); ofAt = 0; } else c.Fail(msg);
        }
        if (!ownFile.empty()) c.Run("putting the normal moveset back", {L"import-t8", ownFile, std::to_wstring(slot)}, 240000, nullptr, false); else c.Say("The normal moveset could not be put back automatically (no built file for " + own + "). Use 'Put Player " + std::to_string(slot + 1) + " back' or start a new fight.");
        if (ok) c.Say("Made the folder " + folderName + " (" + std::to_string(mv) + " moves). It has the moves only: no animations file, so it uses the character's own animations. " + msg);
    });
}

static void DrawMvsOtherTab() {
    MvsCfg& m = Ex.mvs;
    ImGui::TextWrapped("Some movesets come as a folder that holds moveset.motbin (the moves), moveset.anmbin (the animations), moveset.mvl (the move list shown in the game) and moveset.ini. This tab finds those folders and shows what each one contains.");
    ImGui::TextDisabled("These are listed only. The Library & swap tab cannot play this kind of file yet. Nothing here changes your files or the game.");
    const std::filesystem::path root = OfDir(); const std::string rootS = root.empty() ? std::string() : Utf8(root.wstring());
    OfRefresh();
    { bool sc; { std::lock_guard lk(motMx); sc = motAddr.scanned; } if (!sc && !motScanBusy.exchange(true)) std::thread(MotScanThread).detach(); }   // the game addresses are looked up once, in the background, the first time this tab is opened
    ImGui::TextWrapped("Folder: %s", rootS.empty() ? "(not found)" : rootS.c_str());
    Tip("Default: the game's own Polaris\\Content\\Binary\\Mods\\Movesets folder. The list looks at this folder every few seconds while this tab is open.");
    if (ImGui::SmallButton("Look again##ofscan")) ofAt = 0;
    Tip("Scans the folder now.");
    ImGui::SameLine(); if (ImGui::SmallButton("Open the folder##ofopen")) { std::error_code ec; if (!root.empty()) { std::filesystem::create_directories(root, ec); const std::wstring d = root.wstring(); ShellExecuteW(nullptr, L"open", d.c_str(), nullptr, nullptr, SW_SHOWNORMAL); } }
    Tip("Opens the folder in Windows so you can drop moveset folders in.");
    ImGui::SameLine(); ImGui::BeginDisabled(m.polDir.empty()); if (ImGui::SmallButton("Use the game's folder again##ofdef")) { m.polDir.clear(); SaveAllSettings(); ofAt = 0; } ImGui::EndDisabled();
    Tip("Goes back to the default folder inside the game.");
    static char buf[520]; static bool init = false; if (!init) { snprintf(buf, sizeof buf, "%s", m.polDir.c_str()); init = true; }
    ImGui::SetNextItemWidth(ImGui::GetFontSize() * 30); ImGui::InputTextWithHint("##ofdir", "or type another folder here", buf, sizeof buf);
    ImGui::SameLine(); if (ImGui::SmallButton("Use this folder##ofuse")) { m.polDir = buf; SaveAllSettings(); ofAt = 0; }
    Tip("Looks in the folder you typed instead of the game's folder. Leave it empty for the default.");
    ImGui::Separator();
    if (ofList.empty()) { ImGui::TextDisabled("No moveset folders found here yet."); ImGui::Spacing(); DrawMvsPackSection(); return; }
    ImGui::TextDisabled("%d folder(s) found", static_cast<int>(ofList.size()));
    if (ImGui::BeginTable("oftbl", 5, ImGuiTableFlags_RowBg | ImGuiTableFlags_Borders | ImGuiTableFlags_SizingStretchProp)) {
        ImGui::TableSetupColumn("Folder", ImGuiTableColumnFlags_WidthStretch, 2.0f); ImGui::TableSetupColumn("Character", ImGuiTableColumnFlags_WidthStretch, 1.4f); ImGui::TableSetupColumn("Version", ImGuiTableColumnFlags_WidthStretch, 1.0f); ImGui::TableSetupColumn("Contains", ImGuiTableColumnFlags_WidthStretch, 3.0f); ImGui::TableSetupColumn("State", ImGuiTableColumnFlags_WidthStretch, 2.2f); ImGui::TableHeadersRow();
        for (size_t i = 0; i < ofList.size(); ++i) {
            const OfEnt& e = ofList[i]; ImGui::TableNextRow(); ImGui::PushID(static_cast<int>(i));
            ImGui::TableNextColumn(); if (ImGui::Selectable(e.name.c_str(), ofSel == e.name)) ofSel = e.name;
            Tip("Click to select this folder for the check below.");
            ImGui::TableNextColumn(); if (e.code.empty()) ImGui::TextDisabled("-"); else ImGui::Text("%s%s%s", e.charName.c_str(), e.charName.empty() ? "" : " ", ("(" + e.code + ")").c_str());
            ImGui::TableNextColumn(); if (e.version.empty()) ImGui::TextDisabled("-"); else ImGui::TextUnformatted(e.version.c_str());
            ImGui::TableNextColumn();
            { std::string c; const auto add = [&](const char* n, uint64_t s) { if (!s) return; if (!c.empty()) c += ", "; c += n; c += " "; c += MvsSizeText(static_cast<long long>(s)); };
              add("moves", e.motbin); add("animations", e.anmbin); add("move list", e.mvl); add("small file", e.stll); if (c.empty()) c = "only moveset.ini"; ImGui::TextWrapped("%s", c.c_str()); }
            ImGui::TableNextColumn();
            if (e.motbin && e.anmbin && e.motOk) ImGui::TextColored(ImVec4(0.45f, 0.9f, 0.55f, 1), "Complete: moves and animations");
            else if (e.motbin && !e.motOk) ImGui::TextColored(ImVec4(1, 0.55f, 0.3f, 1), "moveset.motbin does not look right");
            else if (e.motbin) ImGui::TextColored(ImVec4(1, 0.8f, 0.3f, 1), "Moves only, no animations");
            else ImGui::TextColored(ImVec4(1, 0.8f, 0.3f, 1), "Incomplete: no move data");
            ImGui::PopID();
        }
        ImGui::EndTable();
    }
    ImGui::Spacing();
    if (ImGui::CollapsingHeader("CHECK A FOLDER AGAINST THE GAME (read only)##motchk", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::TextWrapped("Click a folder in the table above (or in the Library & swap list), then press a button. The mod looks at the fighter that is loaded in an offline Practice fight and tells you if the folder fits it. Nothing is written.");
        const OfEnt* sel = nullptr; for (const auto& e : ofList) if (e.name == ofSel) sel = &e;
        ImGui::TextDisabled("Selected folder: %s", sel ? sel->name.c_str() : "(none: click one in the table)");
        ImGui::BeginDisabled(!sel || motScanBusy.load());
        if (ImGui::Button("Check against Player 1##motc1") && sel) MotCheck(*sel, 0);
        Tip("Reads the fighter on the left side (player 1) and compares it with the selected folder. Only reads.");
        ImGui::SameLine(); if (ImGui::Button("Check against Player 2##motc2") && sel) MotCheck(*sel, 1);
        Tip("Same for player 2.");
        ImGui::EndDisabled();
        std::vector<std::pair<int, std::string>> rr; { std::lock_guard lk(motMx); rr = motRes; }
        for (const auto& r : rr) ImGui::TextColored(r.first > 0 ? ImVec4(0.45f, 0.9f, 0.55f, 1) : r.first < 0 ? ImVec4(1, 0.5f, 0.4f, 1) : ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled), "%s %s", r.first > 0 ? "OK:" : r.first < 0 ? "Problem:" : "Note:", r.second.c_str());
    }
    if (ImGui::CollapsingHeader("PUT A FOLDER'S MOVES ON A FIGHTER (offline Practice only)##motput")) {
        const OfEnt* sel = nullptr; for (const auto& e : ofList) if (e.name == ofSel) sel = &e;
        ImGui::TextWrapped("Replaces the moves of the fighter that is loaded with the moves from the selected folder. Only the moves change: the fighter keeps its own animations, so this fits best a changed version of the SAME character. The folder must be for the same character as the fighter. Offline only; it is refused during an online match.");
        ImGui::TextDisabled("To undo: press the 'put the normal moveset back' button, or restart the fight.");
        ImGui::Checkbox("I understand: offline Practice only##motack", &motAck);
        Tip("Tick this to unlock the buttons. Putting moves on a fighter is for practice against the computer or a friend on the same game. It is never used online.");
        const bool busy = motApplyBusy.load() || motScanBusy.load(); const bool online = MvsOnlineNow();
        ImGui::BeginDisabled(!sel || !motAck || busy || online || !(sel && sel->motbin && sel->motOk));
        if (ImGui::Button("Put on Player 1##motp1") && sel && !motApplyBusy.exchange(true)) std::thread(MotApplyThread, *sel, 0, false).detach();
        Tip("Puts the selected folder's moves on the fighter on the left. Same character only.");
        ImGui::SameLine(); if (ImGui::Button("Put on Player 2##motp2") && sel && !motApplyBusy.exchange(true)) std::thread(MotApplyThread, *sel, 1, false).detach();
        Tip("Same for the fighter on the right.");
        ImGui::EndDisabled();
        ImGui::BeginDisabled(busy || online);
        if (ImGui::Button("Put the normal moveset back: Player 1##motr1") && !motApplyBusy.exchange(true)) { OfEnt none; std::thread(MotApplyThread, none, 0, true).detach(); }
        Tip("Gives player 1 the game's own moveset again.");
        ImGui::SameLine(); if (ImGui::Button("Player 2##motr2") && !motApplyBusy.exchange(true)) { OfEnt none; std::thread(MotApplyThread, none, 1, true).detach(); }
        Tip("Gives player 2 the game's own moveset again.");
        ImGui::EndDisabled();
        if (online) ImGui::TextColored(ImVec4(1, 0.8f, 0.3f, 1), "An online match is running: these buttons are off.");
        if (busy) ImGui::TextDisabled("Working...");
    }
    if (ImGui::CollapsingHeader("CONVERT BETWEEN A .tkmvst FILE AND A MOTBIN FOLDER (uses the running game, offline Practice only)##conv")) {
        ImGui::TextWrapped("Both directions go through a fighter in the running game: the moveset is put on the fighter, saved in the other format, and the fighter's normal moveset is put back. The fighter must be the same character as the moveset. MOVES ONLY: animations are not converted (a motbin folder's animations file and a .tkmvst's own animations stay where they are). Custom animations come with an asset pack, see the section below.");
        static int cslot = 0; static const char* sl[] = {"Player 1's fighter", "Player 2's fighter"}; ImGui::SetNextItemWidth(260.0f); ImGui::Combo("Use##convslot", &cslot, sl, 2);
        Tip("Which fighter in your Practice fight is used for the conversion. It must be the character the moveset is for.");
        const OfEnt* mf = nullptr; for (const auto& f : ofList) if (f.name == ofSel) mf = &f; const mvs::Entry* te = MvsSelected(); const bool online = MvsOnlineNow(); const bool idle = !MvsBusy() && !MvsMotLibBusy() && !online && Ex.mvs.ack;
        ImGui::TextDisabled("Motbin folder selected: %s", mf ? mf->name.c_str() : "none (click one in this tab or in Library & swap)"); ImGui::TextDisabled(".tkmvst file selected: %s", te ? te->label.c_str() : "none (click one in Library & swap)");
        ImGui::BeginDisabled(!idle || !mf || !mf->motOk);
        if (ImGui::Button("Motbin folder  ->  .tkmvst file##c2t")) ConvMotToTk(*mf, cslot);
        ImGui::EndDisabled(); Tip("Makes a .tkmvst in your library from the selected motbin folder. It holds the folder's moves with the fighter's own animations (the folder's own animations file is not copied into it).");
        ImGui::BeginDisabled(!idle || !te || te->game != "T8");
        if (ImGui::Button(".tkmvst file  ->  motbin folder##t2c")) ConvTkToMot(*te, cslot);
        ImGui::EndDisabled(); Tip("Makes a motbin folder in Mods\\Movesets from the selected .tkmvst. It holds the moves only (no animations file), named like TK8_KAZUYA_CONVERTED. Move names are not kept, which does not change how it plays.");
        if (!Ex.mvs.ack) ImGui::TextColored(ImVec4(1, 0.8f, 0.3f, 1), "Tick the practice-only box (Library & swap) to unlock the buttons."); else if (online) ImGui::TextColored(ImVec4(1, 0.8f, 0.3f, 1), "An online match is running: the buttons are off.");
        ImGui::TextDisabled("Progress and the result show at the top of the page. You can also right-click a file or folder in Library & swap.");
    }
    ImGui::Spacing(); DrawMvsPackSection();
}

static void DrawMovesetPage() {
    MvsRunStartup();   // 'when I open this chapter' (and a safety net for the other choices)
    { static bool autoChecked = false; if (!autoChecked && MvsExeOk() && !MvsBusy() && mvsBuildState.load() == 0) { autoChecked = true; MvsCheckBuildJob(false); } }
    DrawTabPresets(8);
    ImGui::PushTextWrapPos(0.0f);
    ImGui::TextWrapped("Give a character another character's moveset: for example Jin with Kazuya's moves, for practice. This page drives your own copy of the engine. Nothing happens until you press a button; swaps are for offline practice.");
    ImGui::PopTextWrapPos();
    ImGui::TextDisabled("Having a problem? Turn on the log box at the bottom of any tab, repeat it once and send t8moveset.log.");
    DrawMvsStatus();
    DrawMvsOffer();
    DrawMvsDupDialog(); DrawMvsContentsWindow();
    ImGui::Separator();
    if (ImGui::BeginTabBar("MovesetTabs")) {
        if (ImGui::BeginTabItem("Library & swap")) { DrawMvsSwapTab(); ImGui::EndTabItem(); }
        if (LwTabItem("Get movesets")) { DrawMvsGetTab(); ImGui::EndTabItem(); }
        if (ImGui::BeginTabItem("Other formats")) { DrawMvsOtherTab(); ImGui::EndTabItem(); }
        if (ImGui::BeginTabItem("Preview, convert & edit")) { DrawMvsToolsTab(); ImGui::EndTabItem(); }
        if (ImGui::BeginTabItem("Game data")) { DrawMvsDataTab(); ImGui::EndTabItem(); }
        if (ImGui::BeginTabItem("Check & profile")) { DrawMvsProfileTab(); ImGui::EndTabItem(); }
        if (ImGui::BeginTabItem("Online practice")) { DrawMvsOnlineTab(); ImGui::EndTabItem(); }
        if (ImGui::BeginTabItem("Research")) { DrawMvsResearchTab(); ImGui::EndTabItem(); }
        if (LwTabItem("Setup & help", mvsGoSetup ? ImGuiTabItemFlags_SetSelected : ImGuiTabItemFlags_None)) { mvsGoSetup = false; DrawMvsSetupTab(); ImGui::EndTabItem(); }
        ImGui::EndTabBar();
    }
    ImGui::Dummy(ImVec2(0.0f, ImGui::GetTextLineHeight() * 3.0f));
    ImGui::Separator();
    ImGui::TextDisabled("Every Moveset selector setting at once:");
    if (ImGui::Button("Reset the whole Moveset selector page##mvsall")) { MvsResetAll(); mvsSetupMsg.clear(); }
    Tip("Every option of this page back to its default (practice-only box unticked, log off). Your MovesetEngine.exe path, your library folder and your moveset files are kept.");
}
