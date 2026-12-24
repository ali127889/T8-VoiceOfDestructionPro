#pragma once
// DIAGNOSTICS & UPDATES page (left menu, near the bottom). Included INSIDE namespace menu, after ExtrasUI.h and MovesetUI.h.
// Tab "Updates" is the existing update page; tab "Diagnostics" bundles the log files into one zip to send, and backs up the settings file.
#include <map>
#include "DiagZip.h"

static const char* const kZipModes[] = {"None (default)", "Only the logs that have something in them", "All logs, even empty ones", "Logs + my lists (.ini, .tsv: players, matches)", "Everything found (also the settings file)"};
struct DiagFile { std::filesystem::path path; std::string label; uint64_t size = 0; bool bin = false; bool settings = false; bool known = false; std::string key; };
static std::mutex diagMutex; static std::string diagStatus, diagZipPath; static std::atomic<bool> diagBusy{false};
static std::vector<DiagFile> diagFiles; static uint64_t diagFilesAt = 0;
static std::map<std::string, bool> diagPick;   // per file: true = in the zip. Files not in the map use the default (logs on; .bin and the settings file off)
static bool diagShowAll = true;   // ON by default: the list shows every file in the mod's folders
static bool DiagIsOn(const DiagFile& f) { auto it = diagPick.find(f.key); return it != diagPick.end() ? it->second : !(f.bin || f.settings); }

static std::string DiagStamp() {
    std::time_t t = std::time(nullptr); std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    char b[32]; strftime(b, sizeof b, "%Y%m%d-%H%M%S", &tm); return b;
}
static std::string DiagSizeText(uint64_t b) { char t[32]; if (b >= 1048576) snprintf(t, sizeof t, "%.1f MB", b / 1048576.0); else snprintf(t, sizeof t, "%llu KB", static_cast<unsigned long long>((b + 1023) / 1024)); return t; }
static std::string ucLast;   // the time of the last 'Check everything now' (UPDATE CHECK section, UpdWarnUI.h)
static void DrawUpdateCheckSection();   // defined in UpdWarnUI.h
static void DrawGameCheckPage();   // defined in GameCheckUI.h
static std::string GcDiagText();
static std::filesystem::path DiagOutDir() { return SettingsDir() / "diagnostics"; }
static std::filesystem::path DiagBackupDir() { return SettingsDir() / "backups"; }
static std::string DiagLower(std::string s) { for (char& c : s) c = static_cast<char>(tolower(static_cast<unsigned char>(c))); return s; }

static std::vector<DiagFile> DiagCollect(bool all, bool flush = true) {
    if (flush) FlushSettings();   // a settings change from the last moment is written first, so the zip has it (not for the list that is re-read every 10 s while the page is open: that must not write the settings file)   // every log and report file this mod writes (all=true: every .log/.txt/.ini/.json/.csv/.bin in the mod's own folders), plus the settings file and the logs a chapter would write but has not yet (known=true, size 0)
    const std::filesystem::path dll = std::filesystem::path(WidenUtf8(helper::GetCurrentDllDirectory()));
    std::vector<std::filesystem::path> dirs = {SettingsDir(), std::filesystem::path(MvsLogDir()), WebLogDir(), NetLogDir(), CamLogDir(), std::filesystem::path(GfxLogDir(Ex.gfx.logFxDir)), std::filesystem::path(GfxLogDir(Ex.gfx.logFramesDir)), std::filesystem::path(GfxLogDir(Ex.gfx.logSetupDir)), std::filesystem::path(GfxLogDir(Ex.gfx.logEngDir)), std::filesystem::path(WidenUtf8(AudioLogFolder())), dll};
    std::vector<DiagFile> out; std::vector<std::string> seenDirs; std::set<std::string> seenFiles;
    for (const auto& d : dirs) {
        if (d.empty()) continue; std::error_code ec; const std::string key = DiagLower(std::filesystem::weakly_canonical(d, ec).string());
        bool dup = false; for (const auto& s : seenDirs) if (s == key) dup = true; if (dup) continue; seenDirs.push_back(key);
        const bool isDll = DiagLower(std::filesystem::weakly_canonical(dll, ec).string()) == key;
        for (std::filesystem::directory_iterator it(d, std::filesystem::directory_options::skip_permission_denied, ec), end; !ec && it != end; it.increment(ec)) {
            std::error_code e2; if (!it->is_regular_file(e2)) continue;
            const std::string name = it->path().filename().string(), low = DiagLower(name), ext = DiagLower(it->path().extension().string());
            const bool ours = low.rfind("t8", 0) == 0 || low.rfind("voice", 0) == 0 || low.rfind("steam", 0) == 0 || low.rfind("audio", 0) == 0;
            const bool textual = ext == ".log" || ext == ".txt" || ext == ".csv" || ext == ".json" || ext == ".ini" || ext == ".tsv";
            bool take = false;
            if (all && !isDll) take = textual || ext == ".bin";
            else take = ours && (((ext == ".log" || ext == ".txt") && (low.find("log") != std::string::npos || low.find("report") != std::string::npos)) || ext == ".bin");
            if (!take) continue;
            DiagFile f; f.path = it->path(); f.label = name; f.size = it->file_size(e2); f.bin = ext == ".bin"; f.key = DiagLower(it->path().string());
            if (kv::userSettings && DiagLower(std::filesystem::path(kv::userSettings->GetPath()).string()) == f.key) f.settings = true;
            if (!seenFiles.insert(f.key).second) continue;
            out.push_back(f);
        }
    }
    if (kv::userSettings) {   // the settings file is always a row, so it can be ticked
        const std::filesystem::path sp(kv::userSettings->GetPath()); const std::string k = DiagLower(sp.string()); bool have = false; for (const auto& f : out) if (f.key == k) have = true;
        if (!have) { std::error_code e; DiagFile f; f.path = sp; f.label = sp.filename().string(); f.size = std::filesystem::file_size(sp, e); f.settings = true; f.key = k; out.push_back(f); }
    }
    const std::pair<const char*, bool> wanted[] = {{"t8moveset.log", Ex.mvs.log}, {"t8console.log", Ex.conLog}, {"t8framedata.log", Ex.fdn.log}, {"t8hiteffects.log", hitfx::cfg.log}, {"t8hud.log", Ex.hud.log}, {"t8visualeffects.log", vfx::cfg.log}, {"t8gfx_effects.log", Ex.gfx.logFx}, {"t8gfx_frames.log", Ex.gfx.logFrames}, {"t8gfx_setup.log", Ex.gfx.logSetup}, {"t8engine.log", Ex.gfx.logEng}, {"t8matches.log", Ex.mh.log}, {"t8research.log", Ex.mh.rsLog}, {"t8slow.log", Ex.diagSlow}, {"t8input.log", Ex.diagInput}, {"t8tournament.log", Ex.tt.log}, {"t8chatlog.log", Ex.clDiag}, {"t8chat_errors.log", true}};
    for (const auto& w : wanted) { bool have = false; for (const auto& f : out) if (DiagLower(f.label) == w.first) have = true;
        if (!have) { DiagFile f; f.label = w.first; f.known = true; f.key = std::string("(none)") + w.first; out.push_back(f); } }
    std::sort(out.begin(), out.end(), [](const DiagFile& a, const DiagFile& b) { if (a.known != b.known) return b.known; return a.label < b.label; });
    return out;
}
static std::string DiagWindowsVersion() {
    struct Osv { unsigned long size, major, minor, build, platform; wchar_t csd[128]; } v{}; v.size = sizeof v;
    using Fn = long (__stdcall*)(Osv*);
    const HMODULE nt = GetModuleHandleW(L"ntdll.dll"); Fn fn = nt ? reinterpret_cast<Fn>(GetProcAddress(nt, "RtlGetVersion")) : nullptr;
    if (fn && fn(&v) == 0) return "Windows " + std::to_string(v.major) + "." + std::to_string(v.minor) + " build " + std::to_string(v.build);
    return "unknown";
}
static std::string UpdIssuesText();   // UpdWarnUI.h
static std::string DiagInfoText() {   // what is in diagnostics.txt: versions and on/off states only, no names, no Steam IDs, no paths of other folders
    std::string t; auto line = [&](const std::string& s) { t += s + "\r\n"; };
    line("T8-VoiceOfDestruction Pro diagnostics, " + DiagStamp());
    line(EngNetStateText());
    line(FdNetStateText());
    { const auto lists = AddressLists::Entries(AddressLists::ActivePath()); const auto* cur = AddressLists::Current(lists);   // which address list is in use and whether it is made for this game build
      std::string l = "address-list: in use=" + std::string(cur ? cur->name : "none") + " fits-this-game=" + (cur && cur->fits ? "yes" : "no") + " game=" + AddressLists::GameBuildText() + " lists=" + std::to_string(lists.size());
      for (const auto& e : lists) if (e.failed) l += " failed=" + e.name; line(l); line("address-list at start: " + AddressLists::startupNote); }
    line("moveset-engine fighters: " + MvsProbePlayers());
    line(UpdIssuesText());
    line("Mod version: " + globals::appVersion + "  |  build: " + std::string(kBuildTag));
    line("Windows: " + DiagWindowsVersion());
    line(std::string("Mode: ") + (globals::voiceOnly ? "voice chat only" : globals::fdMutual ? "full overlay, frame data online only with an opponent who uses it (fixed)" : globals::hideOnlineCombatHints ? "full overlay, frame data and the lab held back in every online match (fixed)" : "full overlay"));
    line(std::string("Hit effects: ") + hitfx::StateLine());
    line(std::string("Visual effects: ") + vfx::StateLine());   // its own chapter and switch; works with frame data off and in every package
    line(std::string("Log options: switch on at start = ") + (Ex.logsAuto == 2 ? "every log" : Ex.logsAuto == 1 ? "light and medium" : "none") + ", zip at game close = " + (Ex.zipMode > 0 ? kZipModes[std::clamp(Ex.zipMode, 0, 4)] : "none") + ", guide folder = " + (Ex.guideDir.empty() ? "default docs folder next to the settings" : "chosen by the user"));
    { std::lock_guard lock(updateMutex); line("Update check: state " + std::to_string(updateState.load()) + ", latest known '" + updateLatest + "'"); }
    line("Game data (tkdata.bin) stamp: " + mvs::TkdataStamp(MvsTk().path));
    line("Moveset engine found: " + std::string(MvsExeOk() ? "yes" : "no") + ", library files listed: " + std::to_string(mvsLib.size()) + ", built state " + std::to_string(mvsMadeState));
    line("Moveset animations setting: " + std::to_string(Ex.mvs.cats) + ", practice-only box " + std::to_string(Ex.mvs.ack));
    line("Online moveset: play online " + std::to_string(Ex.mvs.onPlay) + ", online mode " + std::to_string(Ex.mvs.onlMode) + ", allowed games " + std::to_string(Ex.mvs.oppGames) + ", allow Mokujin " + std::to_string(Ex.mvs.allowMoku) + ", allow on the fly " + std::to_string(Ex.mvs.allowFly));
    line(std::string("Match label: ") + (Ex.mvs.badge ? "on" : "off") + ", shows: " + std::to_string(Ex.mvs.badgeWhen) + " (0 only when a change is possible, 1 whole fight, 2 always, 3 online only, 4 offline only), size " + std::to_string(Ex.mvs.badgeSize) + ", fight known by the engine part: " + (vfx::engineOk.load() ? (vfx::FightNow() ? "in a fight" : "no fight") : "engine not ready"));
    line("Offline changer: P1 mode " + std::to_string(Ex.mvs.chgMode[0]) + ", P2 mode " + std::to_string(Ex.mvs.chgMode[1]) + ", presets offline " + std::to_string(Ex.mvs.preN[0]) + ", online " + std::to_string(Ex.mvs.preN[1]));
    line(std::string("Logs ticked: moveset ") + (Ex.mvs.log ? "on" : "off") + ", graphics effects " + (Ex.gfx.logFx ? "on" : "off") + ", graphics frames " + (Ex.gfx.logFrames ? "on" : "off") + ", graphics setup " + (Ex.gfx.logSetup ? "on" : "off") + ", engine & FPS " + (Ex.gfx.logEng ? "on" : "off"));
    line("Engine & FPS: " + t8e::StatusLine());
    line("Engine & FPS switches: " + t8e::StateSummary());
    { std::string miss; for (const auto& a : t8e::AddressReport()) if (!a.second) { if (!miss.empty()) miss += ", "; miss += a.first; } line(std::string("Engine game functions not found: ") + (miss.empty() ? "none" : miss)); }
    line(std::string("Update check: by itself at start = ") + (Ex.ucAuto ? "ON" : "off") + ", last check in the Diagnostics section = " + (ucLast.empty() ? "not pressed" : ucLast) + ", engine search again = " + (t8e::SearchState() == 0 ? "not used" : t8e::SearchState() == 1 ? "running" : std::to_string(t8e::SearchNewlyFound().size()) + " newly found, " + std::to_string(t8e::SearchStillMissing()) + " still missing"));
    for (const std::string& l : t8e::LogRecent()) line("engine log: " + l);
    line("Matches: record " + std::to_string(Ex.mh.on) + ", keep max " + std::to_string(Ex.mh.keepMax) + ", label on " + std::to_string(Ex.mh.lab.on) + ", matches in memory " + std::to_string(mhList.size()) + ", log " + (Ex.mh.log ? "on" : "off"));
    line(LwSummaryText()); line(PwSummaryText()); line(SideSummaryText()); line(TileDiagText()); line(HudDiagText()); line(GcDiagText());
    line(std::string("Names under the life bars: online ") + (Ex.tt.lb[0][0].on ? "L" : "-") + (Ex.tt.lb[0][1].on ? "R" : "-") + ", offline " + (Ex.tt.lb[1][0].on ? "L" : "-") + (Ex.tt.lb[1][1].on ? "R" : "-") + "; my name pick online " + std::to_string(Ex.tt.myNamePick[0]) + " offline " + std::to_string(Ex.tt.myNamePick[1]));
    line("Tournament: first to " + std::to_string(Ex.tt.firstTo) + ", scoreboard " + std::to_string(Ex.tt.sb.on) + ", timer " + std::to_string(Ex.tt.tm.on) + ", notes " + std::to_string(Ex.tt.nt.on) + ", winner banner " + std::to_string(Ex.tt.wn.on) + ", set log " + std::to_string(Ex.tt.setLog) + ", stream files " + std::to_string(Ex.tt.obs) + ", log " + (Ex.tt.log ? "on" : "off"));
    { const ClStats cs = ClGetStats(); line("Text chat: enabled " + std::to_string(Ex.chat) + ", live chat box " + (Ex.liveChat ? "on (" + std::to_string(Ex.liveMax) + " messages, fade mode " + std::to_string(Ex.liveFade) + ")" : std::string("off")) + ", log saving " + (Ex.clOn ? "on" : "off") + ", save chats with myself " + (Ex.clSelf ? "on" : "off") + ", save console players " + (Ex.clConsole ? "on" : "off") + ", ask others not to save my messages " + (Ex.clNoSave ? "on" : "off") + ", folder " + (Ex.clDir.empty() ? "default" : "custom") + ", problems this session " + std::to_string(clErrCount.load()) + (clErrCount.load() ? " (last: " + ClErrLast() + ")" : std::string()) + ", words per player " + std::to_string(Ex.clWords) + ", players kept " + (Ex.clNoLimit ? std::string("no limit") : std::to_string(Ex.clMax)) + ", chats in memory " + std::to_string(cs.people) + " (" + std::to_string(cs.friends) + " friends), messages " + std::to_string(cs.msgs) + ", loaded " + (clLoaded.load() ? "yes" : "no") + ", files saved this session " + std::to_string(clSavedFiles) + ", log " + (Ex.clDiag ? "on" : "off"));   // counts only: no names, no message text
      line(std::string("Chat word filter: per-player choices ") + std::to_string(CfPlayerCount()) + ", " + (Ex.cfOn ? "on" : "off") + ", streamer-mode rule " + std::to_string(Ex.cfStreamer) + ", active now " + (CfActive() ? "yes" : "no") + ", style " + std::to_string(Ex.cfStyle) + ", built-in list " + (Ex.cfBuiltin ? "on" : "off") + ", tricks " + (Ex.cfTricks ? "on" : "off") + ", inside words " + (Ex.cfInside ? "on" : "off") + ", screen " + (Ex.cfScreen ? "on" : "off") + ", logs tab " + (Ex.cfLogs ? "on" : "off") + ", my messages " + (Ex.cfMine ? "on" : "off") + ", own words " + std::to_string(Ex.cfCustom.empty() ? 0 : 1 + static_cast<int>(std::count(Ex.cfCustom.begin(), Ex.cfCustom.end(), '|'))) + ", allowed words " + std::to_string(Ex.cfAllow.empty() ? 0 : 1 + static_cast<int>(std::count(Ex.cfAllow.begin(), Ex.cfAllow.end(), '|')))); }
    line("Settings folder: " + SettingsDir().string());
    return t;
}
static void DiagMakeZipThread(std::vector<DiagFile> files) {
    gfx::AppendFlush();   // the log lines still waiting for the helper thread go to disk first
    std::string msg; std::filesystem::path zp;
    do {
        std::error_code ec; std::filesystem::create_directories(DiagOutDir(), ec);
        zp = DiagOutDir() / ("T8VoD-diagnostics-" + DiagStamp() + ".zip");
        diagzip::Writer w; if (!w.Open(zp)) { msg = "Could not create the zip in " + DiagOutDir().string(); break; }
        w.Add("diagnostics.txt", DiagInfoText());
        w.Add("t8_blackbox_log.txt", BbText());   // the last events kept in memory (also when every log was off)
        std::vector<std::string> used; int added = 0, cut = 0; bool withSettings = false;
        for (const auto& f : files) {
            if (f.known) continue; if (f.settings) { withSettings = true; w.AddFile("settings/" + f.label, f.path, 2ull * 1048576); ++added; continue; }
            std::string name = f.label; int n = 2; while (std::find(used.begin(), used.end(), name) != used.end()) name = std::to_string(n++) + "_" + f.label; used.push_back(name);
            bool c = false; if (w.AddFile(name, f.path, f.bin ? 20ull * 1048576 : 8ull * 1048576, &c)) { ++added; if (c) ++cut; }
        }
        if (!w.Close()) { msg = "Writing the zip failed (disk full or no access?)."; break; }
        msg = "Done: " + std::to_string(added) + " file(s) and diagnostics.txt" + (cut ? " (" + std::to_string(cut) + " big log(s) cut to their last 8 MB)" : "") + (withSettings ? ", with your settings file" : "") + ".";
    } while (false);
    { std::lock_guard lock(diagMutex); diagStatus = msg; if (!zp.empty() && msg.rfind("Done", 0) == 0) diagZipPath = zp.string(); }
    diagBusy = false;
}
static void DiagBackupSettings() {
    std::string msg;
    if (!kv::userSettings) msg = "No settings file is loaded.";
    else { std::error_code ec; std::filesystem::create_directories(DiagBackupDir(), ec); const std::filesystem::path src(kv::userSettings->GetPath()), dst = DiagBackupDir() / (src.stem().string() + "-" + DiagStamp() + src.extension().string());
        std::filesystem::copy_file(src, dst, std::filesystem::copy_options::overwrite_existing, ec); msg = ec ? "Backup failed: " + ec.message() : "Backed up to " + dst.string(); }
    std::lock_guard lock(diagMutex); diagStatus = msg;
}
static void DiagOpenFolder(const std::filesystem::path& d) { std::error_code ec; std::filesystem::create_directories(d, ec); const std::wstring w = d.wstring(); ShellExecuteW(nullptr, L"open", w.c_str(), nullptr, nullptr, SW_SHOWNORMAL); }

struct DiagLogFlag { const char* name; bool* p; const char* where; };
static std::vector<DiagLogFlag> DiagLogFlags() {
    return {
        {"Slow steps (t8slow.log)", &Ex.diagSlow, "finds freezes"},
        {"Matches log", &Ex.mh.log, "MATCHES & HISTORY > Log file"},
        {"Results research log", &Ex.mh.rsLog, "MATCHES & HISTORY > Log file"},
        {"Moveset log", &Ex.mvs.log, "MOVESETS"},
        {"Tournament log", &Ex.tt.log, "TOURNAMENT TOOLS"},
        {"Camera log", &Ex.camLogOn, "VOICE, TEXT & CAMERA > Camera"},
        {"Graphics: effects log", &Ex.gfx.logFx, "GRAPHICS"},
        {"Graphics: frames log", &Ex.gfx.logFrames, "GRAPHICS"},
        {"Graphics: setup log", &Ex.gfx.logSetup, "GRAPHICS"},
        {"Graphics: engine & FPS log", &Ex.gfx.logEng, "FPS & ENGINE"},
        {"Mouse and controller (t8input.log)", &Ex.diagInput, "finds mouse / controller trouble"},
    };
}
static void DiagSetLogs(const std::vector<int>& which, bool all, bool on) {   // indexes into DiagLogFlags(); all=true touches every log (also the voice debug log)
    auto fl = DiagLogFlags();
    for (size_t i = 0; i < fl.size(); ++i) { const bool hit = all || std::find(which.begin(), which.end(), static_cast<int>(i)) != which.end(); if (hit) *fl[i].p = on; else if (!all && on == false) {} }
    if (all) VoiceChat::voiceDebugLog = on;
    SaveAllSettings();
}
static int diagPreset = 0, diagZipPreset = 0;
static void DrawDiagTestKit() {
    ImGui::TextUnformatted("TEST KIT");
    ImGui::TextWrapped("Pick what to test, press Apply, play, then make the zip below. Nothing here is on by default. Logs cost a little speed and disk space, so turn them off again when you are done (the first preset line does that).");
    const char* presets[] = {"Choose a set of logs...", "ALL logs ON (every chapter and section)", "ALL logs OFF", "Freeze hunt: slow steps + matches + camera + voice debug",
        "Match and result test: matches + research + slow steps + movesets", "Moveset test: moveset log + slow steps", "Graphics test: the three graphics logs + slow steps", "Tournament test: tournament + matches + slow steps", "Camera and voice test: camera + voice debug + slow steps"};
    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x * 0.72f); ImGui::Combo("##diagpreset", &diagPreset, presets, 9);
    Tip("A ready-made set of log files to switch on. 'ALL' means every log file the mod can write, in every chapter. 'Apply' ticks those logs and leaves your other settings alone. Logs you ticked yourself before stay on unless you choose 'ALL logs OFF'.");
    ImGui::SameLine(); if (ImGui::Button("Apply##diagpreset") && diagPreset > 0) {
        switch (diagPreset) {
            case 1: DiagSetLogs({}, true, true); break;
            case 2: DiagSetLogs({}, true, false); break;
            case 3: DiagSetLogs({0, 1, 5}, false, true); VoiceChat::voiceDebugLog = true; break;
            case 4: DiagSetLogs({0, 1, 2, 3}, false, true); break;
            case 5: DiagSetLogs({0, 3}, false, true); break;
            case 6: DiagSetLogs({0, 6, 7, 8}, false, true); break;
            case 7: DiagSetLogs({0, 1, 4}, false, true); break;
            case 8: DiagSetLogs({0, 5}, false, true); VoiceChat::voiceDebugLog = true; break;
        }
        diagFilesAt = 0; diagStatus = "Logs switched. Now play, then come back and make the zip.";
    }
    if (ImGui::TreeNode("Every log, one by one")) {
        auto fl = DiagLogFlags();
        for (auto& f : fl) { if (ImGui::Checkbox(f.name, f.p)) SaveAllSettings(); ImGui::SameLine(); ImGui::TextDisabled("(%s)", f.where); }
        bool vd = VoiceChat::voiceDebugLog.load(); if (ImGui::Checkbox("Detailed voice debug log (steam_diagnostics.log)", &vd)) { VoiceChat::voiceDebugLog = vd; SaveAllSettings(); } ImGui::SameLine(); ImGui::TextDisabled("(VOICE settings)");
        Tip("The same tickboxes as in each chapter, collected in one place. Ticking one here ticks it there too.");
        ImGui::TreePop();
    }
    ImGui::Spacing();
    ImGui::TextUnformatted("Test options (experimental features)");
    ImGui::TextUnformatted("How are results recorded?"); DrawResultModeCombo("diagkit");
    { int detect = globals::sideDetect; const char* names[] = {"Automatic (default): game memory, match info only while it is unknown", "Match info at the loading screen only", "Game memory only"}; ImGui::SetNextItemWidth(-1);
      if (ImGui::Combo("Find my side using##diagkit", &detect, names, 3)) { globals::sideDetect = detect; SaveAllSettings(); }
      Tip("The same setting as in the Voice tab. It decides which tile, camera window and scoreboard side is you. Automatic uses the match info of the loading screen during an online match (it knows which side of the screen you stand on) and the game memory otherwise. The research log prints what both methods say."); }
    { const char* sn[] = {"Only when I change a setting in the menu (default)", "Never", "Always, after every save (old behaviour)"}; ImGui::SetNextItemWidth(-1); if (ImGui::Combo("Show a notice when settings are saved##savenotice", &Ex.saveNotice, sn, 3)) SaveAllSettings();
      Tip("The notice lists what changed, for example 'Changed: Scoreboard (3), Voice chat'. Automatic saves (the live score, a new set, learned values) are always silent and still saved: your score is remembered after a restart. A failed save always shows a warning."); }
    ImGui::Spacing();
    ImGui::TextUnformatted("What goes in the zip");
    const char* zips[] = {"Choose...", "Only the logs that have something in them", "All logs, even empty ones", "Logs + my lists (.ini, .tsv: players, matches)", "Everything found (also the settings file)", "Nothing (clear all ticks)"};
    static const int kZipOrder[] = {0, 4, 3, 2, 1, 5};   // what is shown, top to bottom: 'Choose...' then Everything first (the value stays the same number as before)
    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x * 0.72f);
    if (ImGui::BeginCombo("##diagzip", zips[std::clamp(diagZipPreset, 0, 5)])) { for (const int v : kZipOrder) if (ImGui::Selectable(zips[v], diagZipPreset == v)) diagZipPreset = v; ImGui::EndCombo(); }
    Tip("Sets the ticks in the file list below. You can still change single files afterwards. The lists contain player names and IDs, so only include them when I ask for them. The settings file holds your options.");
    ImGui::SameLine(); if (ImGui::Button("Apply##diagzip") && diagZipPreset > 0) {
        if (!diagFilesAt) diagFiles = DiagCollect(true);
        for (const auto& f : diagFiles) {
            if (f.known) continue; const std::string n = DiagLower(f.path.extension().string()); const bool log = n == ".log" || n == ".txt";
            bool v = false;
            switch (diagZipPreset) {
                case 1: v = log && f.size > 400 && !f.settings; break;
                case 2: v = log && !f.settings; break;
                case 3: v = (log || n == ".ini" || n == ".tsv" || n == ".csv") && !f.bin && !f.settings; break;
                case 4: v = true; break;
                default: v = false; break;
            }
            diagPick[f.key] = v;
        }
        diagStatus = "Ticks set. Check the list below, then make the zip.";
    }
}


#include "ResetUI.h"   // Reset settings to defaults (choose what), shown just above the delete block
// ------------------------------------------------------------------ DELETE MY SAVED DATA (v0.68_129)
// One block, shown on MASTER SAVE and on UPDATES & DIAGNOSTICS > Diagnostics. Same variables, so both places always show the same ticks.
// Only files inside the mod's own settings folder are ever touched (folders you chose yourself in the options are left alone). Nothing is deleted until the confirm window's red button is pressed.
struct DelEnt { std::filesystem::path p; int g = 8; uint64_t bytes = 0, files = 0; bool dir = false; };
static const char* const kDelLabel[9] = {"My settings file (user_settings.ini)", "Saved setups: Master save, presets, window layouts", "Match history, tournament files and saved text chats", "Logs and reports", "Diagnostics zips and settings backups", "Movesets library and game data", "Screenshots", "Browser window data (web logins and cookies)", "Anything else in the mod's folder"};
static const char* const kDelTip[9] = {
    "Every setting and hotkey you chose. After this the mod starts with its defaults. The mod will not write the file again in this game session, so close the game afterwards.",
    "Your saved Master save setups, the undo copy, camera presets, old voice_profile files and window layouts.",
    "The match history list (t8_matches.tsv), its exports, the tournament folder, saved avatars and the saved text chats (the chatlogs folder: every conversation you had with other players; a chat folder you chose yourself is never touched here, use TEXT CHAT > Logs > Delete ALL chats).",
    "Every .log file, report and recording the mod wrote.",
    "The zips made on the Diagnostics tab and the settings backups.",
    "Your moveset library and the game data the mod extracted. These can be big, and may hold files you made yourself.",
    "Screenshots the mod saved in its own folder.",
    "What the mod's web windows remember: logins, cookies and cache. You will have to log in again.",
    "Any other file or folder the mod left in its folder."};
static std::mutex delMx; static std::vector<DelEnt> delEnts; static std::string delStatus;
static std::atomic<bool> delScanBusy{false}, delRunBusy{false}, delReload{false};
static bool delScanned = false, delAsk = false; static bool delPick[9]{}; static int delQuick = 0;

static int DelGroupOf(const std::string& low, bool dir, const std::string& settingsLow) {
    if (dir) { if (low == "tournament" || low == "avatars" || low == "chatlogs") return 2; if (low == "diagnostics" || low == "backups") return 4; if (low == "movesets" || low == "game_data") return 5; if (low == "screenshots") return 6; if (low == "webview2") return 7; return 8; }
    const auto starts = [&](const char* p) { return low.rfind(p, 0) == 0; };
    const size_t dot = low.find_last_of('.'); const std::string ext = dot == std::string::npos ? std::string() : low.substr(dot);
    if (low == settingsLow) return 0;
    if (starts("voice_master_") || starts("voice_profile_") || starts("voice_camera_") || low == "web_layouts.txt") return 1;
    if (starts("t8_matches") || low == "t8lab_notes.tsv") return 2;
    if (low == "voice_moveset_memory.txt") return 5;
    if (ext == ".log" || ext == ".bin" || (ext == ".txt" && (low.find("log") != std::string::npos || low.find("report") != std::string::npos))) return 3;
    return 8;
}
static bool DelInside(const std::filesystem::path& p, const std::filesystem::path& root) {   // a path is only deleted when it is really inside the settings folder
    std::error_code ec; const std::string a = DiagLower(std::filesystem::weakly_canonical(p, ec).string()), b = DiagLower(std::filesystem::weakly_canonical(root, ec).string());
    return !b.empty() && a.size() > b.size() + 1 && a.compare(0, b.size(), b) == 0 && (a[b.size()] == '\\' || a[b.size()] == '/');
}
static void DelScanThread(std::filesystem::path root, std::string settingsLow) {
    std::vector<DelEnt> out; std::error_code ec;
    for (std::filesystem::directory_iterator it(root, std::filesystem::directory_options::skip_permission_denied, ec), end; !ec && it != end; it.increment(ec)) {
        std::error_code e2; DelEnt e; e.p = it->path(); const bool link = it->is_symlink(e2); e.dir = !link && it->is_directory(e2);
        e.g = DelGroupOf(DiagLower(e.p.filename().string()), e.dir, settingsLow);
        if (e.dir) { std::error_code e3; for (std::filesystem::recursive_directory_iterator r(e.p, std::filesystem::directory_options::skip_permission_denied, e3), re; !e3 && r != re; r.increment(e3)) { std::error_code e4; if (r->is_regular_file(e4)) { const uint64_t sz = r->file_size(e4); ++e.files; if (!e4) e.bytes += sz; } } }
        else { e.files = 1; if (!link) { const uint64_t sz = it->file_size(e2); if (!e2) e.bytes = sz; } }
        out.push_back(std::move(e));
    }
    std::sort(out.begin(), out.end(), [](const DelEnt& a, const DelEnt& b) { return a.g != b.g ? a.g < b.g : DiagLower(a.p.filename().string()) < DiagLower(b.p.filename().string()); });
    { std::lock_guard lock(delMx); delEnts.swap(out); }
    delScanBusy = false;
}
static void DelRunThread(std::vector<DelEnt> items, std::filesystem::path root, bool settingsGone) {
    uint64_t okFiles = 0, okBytes = 0, failFiles = 0; std::vector<std::string> failed;
    for (const auto& e : items) {
        if (!DelInside(e.p, root)) { ++failFiles; failed.push_back(e.p.filename().string()); continue; }
        if (e.dir) {   // file by file, so one file that is in use does not stop the rest
            std::vector<std::filesystem::path> files; std::error_code ec;
            for (std::filesystem::recursive_directory_iterator r(e.p, std::filesystem::directory_options::skip_permission_denied, ec), re; !ec && r != re; r.increment(ec)) { std::error_code e2; if (!r->is_directory(e2)) files.push_back(r->path()); }
            for (const auto& f : files) { std::error_code e3; std::filesystem::remove(f, e3); if (!e3) ++okFiles; else { ++failFiles; if (failed.size() < 8) failed.push_back(f.filename().string()); } }
            std::error_code e4; std::filesystem::remove_all(e.p, e4);
        } else { std::error_code ec; std::filesystem::remove(e.p, ec); if (!ec) { ++okFiles; okBytes += e.bytes; } else { ++failFiles; if (failed.size() < 8) failed.push_back(e.p.filename().string()); } }
    }
    std::string msg = "Deleted " + std::to_string(okFiles) + " file(s).";
    if (failFiles) { msg += " " + std::to_string(failFiles) + " file(s) could not be deleted (the game is probably using them). Close the game and delete them by hand, or press the button again later. First ones: "; for (size_t i = 0; i < failed.size() && i < 5; ++i) msg += (i ? ", " : "") + failed[i]; msg += "."; }
    if (settingsGone) msg += " Your settings file is deleted and will not be written again in this game session. Close the game now; the next start uses the default settings.";
    { std::lock_guard lock(delMx); delStatus = msg; }
    delReload = true; delRunBusy = false;
}
static void DelApplyQuick() {
    for (bool& b : delPick) b = false;
    switch (delQuick) { case 1: delPick[3] = true; break; case 2: delPick[0] = delPick[1] = true; break; case 3: delPick[0] = delPick[1] = delPick[2] = true; break; case 4: for (bool& b : delPick) b = true; break; default: break; }
}
static void DrawDeleteDataSection() {
    if (!ImGui::CollapsingHeader("Delete my saved data from this PC (careful)##deldata")) return;
    Tip("Removes files this mod saved on your PC. Nothing is deleted until you press the red button and say yes in the window that opens.");
    const std::filesystem::path root = SettingsDir();
    if (root.empty()) { ImGui::TextDisabled("The mod's folder is not known yet."); return; }
    if (delReload.exchange(false)) { msDirty = true; delScanned = false; diagFilesAt = 0; }
    if (!delScanned && !delScanBusy.load() && !delRunBusy.load()) { delScanned = true; delScanBusy = true; std::string sl; if (kv::userSettings) sl = DiagLower(std::filesystem::path(kv::userSettings->GetPath()).filename().string()); std::thread(DelScanThread, root, sl).detach(); }
    ImGui::TextWrapped("Folder: %s", Utf8(root.wstring()).c_str());
    ImGui::TextDisabled("Only files inside this folder are deleted. Folders you picked yourself in the options are never touched.");
    uint64_t cnt[9]{}, byt[9]{}; { std::lock_guard lock(delMx); for (const auto& e : delEnts) { cnt[e.g] += e.files; byt[e.g] += e.bytes; } }
    static const char* const quick[] = {"Nothing ticked", "Logs and reports only", "Settings and saved setups (keeps match history)", "All save data: settings, saved setups, match history", "Everything in the mod's folder (all of the lines below)", "Ticked by hand"};
    ImGui::SetNextItemWidth(ImGui::GetFontSize() * 26);
    if (ImGui::Combo("Quick choice##delq", &delQuick, quick, 6)) DelApplyQuick();
    Tip("Ticks the lines below for you. You can still tick or untick lines yourself.");
    for (int g = 0; g < 9; ++g) {
        ImGui::BeginDisabled(cnt[g] == 0);
        if (ImGui::Checkbox((std::string(kDelLabel[g]) + "##delg" + std::to_string(g)).c_str(), &delPick[g])) delQuick = 5;
        ImGui::EndDisabled();
        Tip(kDelTip[g]);
        ImGui::SameLine(); if (cnt[g]) ImGui::TextDisabled("%llu file(s), %s", static_cast<unsigned long long>(cnt[g]), DiagSizeText(byt[g]).c_str()); else ImGui::TextDisabled("nothing there");
    }
    int nPick = 0; for (int g = 0; g < 9; ++g) if (delPick[g] && cnt[g]) ++nPick;
    const bool busy = delRunBusy.load() || delScanBusy.load();
    if (ImGui::SmallButton("Scan again##delscan")) delScanned = false;
    Tip("Looks at the mod's folder again and updates the counts above.");
    ImGui::SameLine(); if (ImGui::SmallButton("Open the mod's folder##delopen")) DiagOpenFolder(root);
    ImGui::BeginDisabled(nPick == 0 || busy);
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.62f, 0.16f, 0.13f, 1)); ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.78f, 0.22f, 0.18f, 1));
    if (ImGui::Button("Delete the ticked files...##delgo")) delAsk = true;
    ImGui::PopStyleColor(2);
    ImGui::EndDisabled();
    Tip("Opens a window that lists exactly what will be deleted. Nothing is deleted before you confirm there.");
    { std::string st; { std::lock_guard lock(delMx); st = delStatus; } if (!st.empty()) ImGui::TextWrapped("%s", st.c_str()); }
    if (delAsk) { ImGui::OpenPopup("Delete saved data?##delconfirm"); delAsk = false; }
    bool pOpen = true; ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f)); ImGui::SetNextWindowSize(ImVec2(ImGui::GetFontSize() * 38, ImGui::GetFontSize() * 30), ImGuiCond_Appearing);
    if (ImGui::BeginPopupModal("Delete saved data?##delconfirm", &pOpen, ImGuiWindowFlags_NoSavedSettings)) {
        ImGui::TextColored(ImVec4(1, 0.75f, 0.3f, 1), "Are you sure? This cannot be undone.");
        ImGui::TextWrapped("The files below are deleted for good. They do not go to the Recycle Bin. Click a title to see the files. Press Esc, the X or the menu key to cancel.");
        ImGui::BeginChild("##dellist", ImVec2(0, -ImGui::GetFrameHeightWithSpacing() * 1.6f), true);
        int shown = 0; uint64_t total = 0, totalBytes = 0;
        for (int g = 0; g < 9; ++g) {
            if (!delPick[g] || !cnt[g]) continue;
            total += cnt[g]; totalBytes += byt[g];
            ImGui::SetNextItemOpen(shown < 2, ImGuiCond_Appearing); ++shown;
            const std::string head = std::string(kDelLabel[g]) + "  -  " + std::to_string(cnt[g]) + " file(s), " + DiagSizeText(byt[g]) + "##delc" + std::to_string(g);
            if (ImGui::TreeNode(head.c_str())) {
                int rows = 0; std::lock_guard lock(delMx);
                for (const auto& e : delEnts) { if (e.g != g) continue; if (++rows > 300) { ImGui::TextDisabled("... and more"); break; } if (e.dir) ImGui::BulletText("%s\\   (folder: %llu file(s), %s)", e.p.filename().string().c_str(), static_cast<unsigned long long>(e.files), DiagSizeText(e.bytes).c_str()); else ImGui::BulletText("%s   (%s)", e.p.filename().string().c_str(), DiagSizeText(e.bytes).c_str()); }
                ImGui::TreePop();
            }
        }
        ImGui::EndChild();
        ImGui::TextDisabled("%llu file(s), %s in total", static_cast<unsigned long long>(total), DiagSizeText(totalBytes).c_str()); ImGui::SameLine();
        bool close = !pOpen;
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.62f, 0.16f, 0.13f, 1));
        if (ImGui::Button("Yes, delete these files##delyes") && total && !delRunBusy.load()) {
            std::vector<DelEnt> items; { std::lock_guard lock(delMx); for (const auto& e : delEnts) if (delPick[e.g]) items.push_back(e); }
            if (delPick[0]) noSettingsSave = true;   // stop the mod writing the settings file back
            if (delPick[2]) { mhList.clear(); mhLoaded = true; }
            if (delPick[1]) msList.clear();
            { std::lock_guard lock(delMx); delStatus = "Deleting..."; }
            delRunBusy = true; const bool sg = delPick[0]; for (bool& b : delPick) b = false; delQuick = 0;
            std::thread(DelRunThread, std::move(items), root, sg).detach(); close = true;
        }
        ImGui::PopStyleColor();
        ImGui::SameLine(); if (ImGui::Button("Cancel##delno")) close = true;
        if (ImGui::IsKeyPressed(ImGuiKey_Escape, false)) close = true;
        if (close) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
}


// ---- the zip made by itself when the game closes, and the console / chapter switches (shown on the Diagnostics tab and in SETTINGS)
static std::string diagAutoZipLast;
void AutoZipOnExit() {   // runs once, on the window thread, while the game is closing. Only when the player chose a mode.
    static bool done = false; if (done || Ex.zipMode <= 0) return; done = true;
    try {
        std::vector<DiagFile> all = DiagCollect(Ex.zipMode >= 3), pick;
        for (const auto& f : all) {
            if (f.known) continue; if (globals::voiceOnly && (DiagLower(f.label) == "t8console.log" || DiagLower(f.label) == "t8framedata.log")) continue;   // the Voice of Destruction zip has no frame-data console log
            const std::string n = DiagLower(f.path.extension().string()); const bool log = n == ".log" || n == ".txt"; bool v = false;
            switch (Ex.zipMode) { case 1: v = log && f.size > 400 && !f.settings; break; case 2: v = log && !f.settings; break;
                case 3: v = (log || n == ".ini" || n == ".tsv" || n == ".csv") && !f.bin && !f.settings; break; case 4: v = true; break; default: break; }
            if (v) pick.push_back(f);
        }
        if (!globals::voiceOnly && Ex.zipMode >= 3) {   // the frame-data side: its address file and move table are part of the full zips
            const std::filesystem::path cfg = std::filesystem::path(helper::GetCurrentDllDirectory()) / "T8FrameOfDestruction" / "config";
            for (const char* nm : {"memory_address.ini", "actionable_frames.json", "launch_options.ini"}) { std::error_code ec; if (std::filesystem::is_regular_file(cfg / nm, ec)) { DiagFile f; f.path = cfg / nm; f.label = std::string("frame-data_") + nm; f.size = std::filesystem::file_size(cfg / nm, ec); f.key = DiagLower((cfg / nm).string()); pick.push_back(f); } }
        }
        gfx::AppendFlush();
        std::error_code ec; std::filesystem::create_directories(DiagOutDir(), ec);
        const std::filesystem::path zp = DiagOutDir() / ("T8VoD-session-" + DiagStamp() + ".zip");
        diagzip::Writer w; if (!w.Open(zp)) return;
        w.Add("diagnostics.txt", DiagInfoText()); w.Add("t8_blackbox_log.txt", BbText());
        std::vector<std::string> used;
        for (const auto& f : pick) { std::string name = f.settings ? "settings/" + f.label : f.label; int k = 2; while (std::find(used.begin(), used.end(), name) != used.end()) name = std::to_string(k++) + "_" + f.label; used.push_back(name);
            if (f.settings) w.AddFile(name, f.path, 2ull * 1048576); else w.AddFile(name, f.path, f.bin ? 20ull * 1048576 : 8ull * 1048576, nullptr); }
        w.Close(); diagAutoZipLast = zp.string();
    } catch (...) {}
}
static void DrawConsoleSwitches() {   // top of the CONSOLE chapter
    ImGui::PushID("consw");
    if (ImGui::Checkbox("Console on", &Ex.conOn)) SaveAllSettings();
    Tip("ON (default): the console collects its messages (reader problems, address problems, command answers) so you can look back at them when something goes wrong.\nOFF: it stops collecting new text and this page is greyed out. Nothing is written to the console log file either.\nIt costs practically nothing: a few messages now and then, never anything every frame, and only the last 1000 lines are kept.");
    ImGui::SameLine(); ImGui::TextDisabled("Please leave this on: it costs nothing and helps a lot when something goes wrong.");
    if (ImGui::Checkbox("Also save the console text to our own log file (t8console.log)", &Ex.conLog)) SaveAllSettings(); LwHere(17, Ex.conLog);
    Tip("Default OFF. Writes a copy of every console line into t8console.log next to your settings. This is OUR file: the original mod's own files are never touched. Same switch as in Diagnostics and in the log list (log icon next to the F1 key).");
    ImGui::Separator();
    ImGui::PopID();
}
static void DrawLogSessionControls(const char* idp) {   // the first thing on the Diagnostics tab: the two log drop-downs
    ImGui::PushID(idp);
    ImGui::TextDisabled("LOGS");
    {   // 1. every log on, chosen here; applied now and again at every game start
        static const char* const kAuto[] = {"None (default)", "Light and medium logs", "Every log, including the heavy ones"};
        ImGui::AlignTextToFramePadding(); ImGui::TextUnformatted("Switch logs on when the game starts:");
        ImGui::SameLine(); ImGui::SetNextItemWidth(ImGui::GetFontSize() * 22.0f);
        if (ImGui::BeginCombo("##logsauto", kAuto[std::clamp(Ex.logsAuto, 0, 2)])) {
            for (int i = 0; i < 3; ++i) if (ImGui::Selectable(kAuto[i], i == Ex.logsAuto)) {
                Ex.logsAuto = i;
                if (i > 0) { const int n = LwApplyAll(i); LwArm(); Notify("LOGS ON", n ? (std::to_string(n) + " log(s) switched on now, and again every time the game starts. Choose None when you are done.").c_str() : "Those logs were already on. They come back on every time the game starts. Choose None when you are done.", 5.0); }
                SaveAllSettings();
            }
            ImGui::EndCombo();
        }
        Tip("None (default): the mod does not touch your logs. Only the logs you ticked yourself run.\n"
            "Light and medium logs: switches those on right now, and again a few seconds after every game start. They are cheap.\n"
            "Every log, including the heavy ones: switches every log in the list on right now, and again a few seconds after every game start, so a diagnostics zip has everything. The heavy logs write many lines and can add lag on a slower PC: use it for one test session, then choose None here and switch the logs off in the list below.\n"
            "Choosing None does not switch off logs that are already on; use the log list for that.");
    }
    {   // 2. the zip made when the game closes: everything first, none (default) last
        ImGui::AlignTextToFramePadding(); ImGui::TextUnformatted("When the game closes, make a zip of the logs:");
        ImGui::SameLine(); ImGui::SetNextItemWidth(ImGui::GetFontSize() * 26.0f);
        if (ImGui::BeginCombo("##zipmode", kZipModes[std::clamp(Ex.zipMode, 0, 4)])) { for (int k = 0; k < 5; ++k) { const int i = 4 - k; if (ImGui::Selectable(kZipModes[i], i == Ex.zipMode)) { Ex.zipMode = i; SaveAllSettings(); } } ImGui::EndCombo(); }
        Tip("None (default). When you close the game (the window is closed or the game quits normally) the mod makes the same zip as the 'Make the diagnostics zip' button, by itself, into the 'diagnostics' folder next to your settings (file name T8VoD-session-<date>.zip).\n"
            "- Everything found: the logs, your lists and also your settings file.\n- Logs + my lists: also the .ini / .tsv lists (player names, matches); the full build adds the frame-data address file and move table.\n- All logs, even empty ones.\n- Only the logs that have something in them: the logs that wrote something this time.\n"
            "Only logs that are switched on contain anything: use the drop-down above, or the log list below. If the game crashes or is killed from the task manager no zip can be made; use the button then.");
    }
    if (ImGui::Checkbox("Save the CONSOLE text to our own log file (t8console.log)", &Ex.conLog)) SaveAllSettings(); LwHere(17, Ex.conLog);
    Tip("Default OFF. Writes a copy of every line the CONSOLE shows (frame-data reader messages, address problems, commands) into t8console.log next to your settings. This is OUR file: the original mod's own files are never touched. It goes into the diagnostics zips of the full (frame data) build.");
    if (!diagAutoZipLast.empty()) ImGui::TextDisabled("Last zip made at game close: %s", diagAutoZipLast.c_str());
    ImGui::PopID();
}
static void DrawDiagTab() {
    DrawGuideButton("diagguide");   // the docs panel (the same block is at the top of RESEARCH LAB)
    DrawUpdateCheckSection();   // closed until clicked: which chapters are fine after a game update, and what to fix
    DrawLogSessionControls("diagsess");   // the two log drop-downs, right at the top
    ImGui::Separator();
    ImGui::TextWrapped("Something not working? This makes one zip with the files you tick below, plus a short diagnostics.txt (versions and which options are on; no names or Steam IDs). Send that zip. Logs are only written when their log box is ticked in each chapter (MOVESETS, GRAPHICS, WINDOWS, MATCHES, TOURNAMENT, VOICE / TEXT / CAMERA): tick the ones you need, repeat the problem once, press Scan, then make the zip.");
    AlDrawBar("diagal", false);
    ImGui::Separator();
    DrawProcWatchSection();   // "Background features: what is working" (closed until opened)
    DrawLogWatchSection();   // "Logs: what is running" (closed until opened)
    DrawDiagTestKit();
    if (ImGui::Checkbox("Log mouse and controller (to find a missing pointer or a stuck direction)", &Ex.diagInput)) SaveAllSettings(); LwHere(12, Ex.diagInput);
    Tip("Default OFF. Writes t8input.log (next to your settings) twice a second only when something changes (and every 5 s): is the overlay open, what the mod blocks, whether Windows shows the pointer, the pointer's screen area and monitor, which monitor the game is on, and what each Xbox-style controller reports (buttons and sticks). Tick it, make the problem happen (and also leave the overlay closed for a while), then send the zip made below.");
    if (ImGui::Checkbox("Log slow steps of the mod (to find freezes)", &Ex.diagSlow)) SaveAllSettings(); LwHere(13, Ex.diagSlow);
    Tip("Default OFF. Writes t8slow.log (next to your settings): a line whenever one part of the mod (voice, camera, tiles, matches, movesets, graphics, saving a list) takes 20 ms or more in one frame, or the whole mod frame does. Tick it, play until a freeze happens, then send the zip made below. It shows whether the freezes come from the mod or from the game. No names are written.");
    ImGui::Separator();
    if (ImGui::Button("Scan")) diagFilesAt = 0;
    Tip("Looks through all the mod's folders again for log and report files. It also scans by itself every few seconds while this tab is open.");
    ImGui::SameLine(); if (ImGui::Button("Tick all")) { for (const auto& f : diagFiles) if (!f.known) diagPick[f.key] = true; }
    ImGui::SameLine(); if (ImGui::Button("Tick none")) { for (const auto& f : diagFiles) diagPick[f.key] = false; }
    ImGui::SameLine(); if (ImGui::Button("Default ticks")) diagPick.clear();
    Tip("Back to the default: log files ticked, the settings file and the .bin recordings not ticked.");
    if (ImGui::Checkbox("Show every file in the mod's folders (not only the logs)", &diagShowAll)) diagFilesAt = 0;
    Tip("Default OFF. Also lists other .txt, .csv, .json, .ini and .bin files found in the log and settings folders, so you can tick exactly what you want to send.");
    const uint64_t now = GetTickCount64(); if (!diagFilesAt || now - diagFilesAt > 10000) { diagFiles = DiagCollect(diagShowAll, false); diagFilesAt = now; }
    int nOn = 0; uint64_t bytes = 0; for (const auto& f : diagFiles) if (!f.known && DiagIsOn(f)) { ++nOn; bytes += f.size; }
    ImGui::TextDisabled("%d file(s) found, %d ticked (%s). Right-click a file to include or leave it out. Green tick = in the zip.", static_cast<int>(std::count_if(diagFiles.begin(), diagFiles.end(), [](const DiagFile& f) { return !f.known; })), nOn, DiagSizeText(bytes).c_str());
    ImGui::BeginChild("diagfiles", ImVec2(0, ImGui::GetTextLineHeightWithSpacing() * 10), true);
    if (ImGui::BeginTable("diagtbl", 4, ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp)) {
        ImGui::TableSetupColumn("In zip", ImGuiTableColumnFlags_WidthFixed, 70.0f * (ImGui::GetFontSize() / 16.0f));
        ImGui::TableSetupColumn("File", ImGuiTableColumnFlags_WidthStretch, 3.0f);
        ImGui::TableSetupColumn("Size", ImGuiTableColumnFlags_WidthFixed, 80.0f * (ImGui::GetFontSize() / 16.0f));
        ImGui::TableSetupColumn("What it is", ImGuiTableColumnFlags_WidthStretch, 2.0f);
        ImGui::TableHeadersRow();
        for (size_t i = 0; i < diagFiles.size(); ++i) {
            DiagFile& f = diagFiles[i]; ImGui::TableNextRow(); ImGui::PushID(static_cast<int>(i));
            const bool on = !f.known && DiagIsOn(f);
            ImGui::TableSetColumnIndex(0);
            if (f.known) ImGui::TextDisabled("  -");
            else { bool v = on; if (ImGui::Checkbox("##pick", &v)) diagPick[f.key] = v; if (on) { ImGui::SameLine(); ImGui::TextColored(ImVec4(0.45f, 0.9f, 0.55f, 1), "OK"); } }
            ImGui::TableSetColumnIndex(1);
            if (f.known) ImGui::TextDisabled("%s", f.label.c_str()); else ImGui::TextUnformatted(f.label.c_str());
            if (!f.known && ImGui::BeginPopupContextItem("##diagctx")) {
                if (ImGui::MenuItem("Include in the zip", nullptr, false, !on)) diagPick[f.key] = true;
                if (ImGui::MenuItem("Leave out of the zip", nullptr, false, on)) diagPick[f.key] = false;
                if (ImGui::MenuItem("Copy the file's path")) ImGui::SetClipboardText(f.path.string().c_str());
                ImGui::EndPopup();
            }
            ImGui::TableSetColumnIndex(2); if (f.known) ImGui::TextDisabled("-"); else ImGui::TextDisabled("%s", DiagSizeText(f.size).c_str());
            ImGui::TableSetColumnIndex(3);
            if (f.known) ImGui::TextDisabled("not written yet (its log box is off or nothing happened)");
            else if (f.settings) ImGui::TextDisabled("your settings (can hold folders)");
            else if (f.bin) ImGui::TextDisabled("recording (can be big)");
            else ImGui::TextDisabled("log / report");
            ImGui::PopID();
        }
        ImGui::EndTable();
    }
    ImGui::EndChild();
    ImGui::BeginDisabled(diagBusy.load());
    if (ImGui::Button("Make the diagnostics zip")) { FlushSettings(); diagBusy = true; { std::lock_guard lock(diagMutex); diagStatus = "Working..."; } { std::vector<DiagFile> pick; for (const auto& f : diagFiles) if (!f.known && DiagIsOn(f)) pick.push_back(f); std::thread(DiagMakeZipThread, std::move(pick)).detach(); } }
    ImGui::EndDisabled();
    Tip("Writes T8VoD-diagnostics-<date>.zip into a 'diagnostics' folder next to your settings. Big logs are cut to their last 8 MB. Nothing is sent anywhere: you send the zip yourself.");
    ImGui::SameLine(); if (ImGui::Button("Open the zip folder")) DiagOpenFolder(DiagOutDir());
    ImGui::SameLine(); if (ImGui::Button("Open the settings folder")) DiagOpenFolder(SettingsDir());
    { std::string st, zp; { std::lock_guard lock(diagMutex); st = diagStatus; zp = diagZipPath; }
      if (!st.empty()) ImGui::TextWrapped("%s", st.c_str());
      if (!zp.empty()) { ImGui::TextDisabled("Last zip: %s", zp.c_str()); if (ImGui::SmallButton("Copy the zip's path")) ImGui::SetClipboardText(zp.c_str()); } }
    ImGui::Separator();
    ImGui::TextUnformatted("BACK UP MY SETTINGS");
    ImGui::TextWrapped("Copies your settings file to a 'backups' folder next to it, with the date in its name. To go back to a backup: close the game, then copy that file over user_settings.ini.");
    if (ImGui::Button("Back up my settings now")) DiagBackupSettings();
    Tip("Makes a dated copy of user_settings.ini. Nothing else is changed.");
    ImGui::SameLine(); if (ImGui::Button("Open the backups folder")) DiagOpenFolder(DiagBackupDir());
    ImGui::Dummy(ImVec2(0, ImGui::GetTextLineHeight()));
    if (ImGui::Button("Reset this tab to defaults##diagreset")) { diagPick.clear(); diagShowAll = true; diagFilesAt = 0; std::lock_guard lock(diagMutex); diagStatus.clear(); diagZipPath.clear(); }
    Tip("Goes back to the default ticks and clears the messages. Your files and zips are kept.");
    ImGui::Spacing(); DrawResetSection(); ImGui::Spacing(); DrawDeleteDataSection();
}
static void DrawDiagPage() {
    if (ImGui::BeginTabBar("DiagTabs")) {
        const bool upd = updateState.load() == 3;
        if (ImGui::BeginTabItem(upd ? "Updates  *###diagupd" : "Updates###diagupd", nullptr, LwTabFlag("Updates###diagupd"))) { DrawUpdatesPage(); ImGui::EndTabItem(); }
        if (LwTabItem("Diagnostics###diagdiag")) { DrawDiagTab(); ImGui::EndTabItem(); }
        if (LwTabItem("Game check###diaggc")) { DrawGameCheckPage(); ImGui::EndTabItem(); }
        ImGui::EndTabBar();
    }
}
