#pragma once
// THE DOCS PANEL: one folder ('docs' next to the settings by default, changeable, with a reset) holding the manual PDF, HOW-TO-INSTALL.txt, UPDATE-LOG.txt and the two ready Claude start messages as text files; buttons open each file and the folder.
// Two buttons show it: at the top of the RESEARCH LAB chapter and at the top of UPDATES & DIAGNOSTICS > Diagnostics. Both are the same block (same folder, same file).
// The manual is docs/manual/manual.md (tools/make_manual.py makes the PDFs). The Claude messages are dll/guide/claude_*.txt (tools/gen_guide.py makes GuideText.h). Nothing runs until a button is pressed.
// Included INSIDE namespace menu, after ExtrasUI.h, before DiagUI.h and LabUI.h.
#include "GuideText.h"
#include <ctime>
#include <fstream>

static std::atomic<int> guideState{0};   // folder chooser: 0 idle, 1 open, 2 chosen, 3 cancelled
static std::mutex guideMutex; static std::wstring guideChosen; static std::string guideStatus, guideLastPath;

static std::filesystem::path GuideDir() { return Ex.guideDir.empty() ? SettingsDir() / "docs" : std::filesystem::path(WidenUtf8(Ex.guideDir)); }   // the default is the 'docs' folder next to the settings; no window is needed

static bool GuideSettingOk(const std::string& key, const std::string& val) {   // only short plain values: flags, numbers, choices. Folders, names, files and free text stay out.
    if (val.empty() || val.size() > 40) return false;
    static const char* const skip[] = { "dir", "path", "folder", "name", "steam", "token", "pick", "file", "note", "label", "pre0", "pre1", "peer", "hist", "game_stamp", "off_warned", "watch_warned", "live_p", "roster", "my_key", "opp_key", "color", "colour", "_col", "_pos" };
    std::string k = key; for (char& c : k) c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
    for (const char* s : skip) if (k.find(s) != std::string::npos) return false;
    for (char c : val) if (!(isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '.' || c == ',' || c == '|' || c == '-')) return false;
    return true;
}

static std::string GuideSettingsText(const char* onlyContaining) {   // a copy of the saved settings, private items left out; onlyContaining filters the keys (nullptr = all)
    std::string out; int n = 0;
    if (!kv::userSettings) return "(no saved settings found yet)\n";
    for (const char* sec : { "VoiceChat", "FrameAdvantageHints", "HitRings", "HitEffects" }) {
        if (std::string(sec) != "VoiceChat" && std::string(sec) != "HitEffects" && globals::voiceOnly) continue;
        std::vector<std::string> keys = kv::userSettings->GetKeysInSection(sec); std::sort(keys.begin(), keys.end());
        std::string block;
        for (const std::string& key : keys) {
            if (onlyContaining && key.find(onlyContaining) == std::string::npos) continue;
            const std::string v = getValue(sec, key, "");
            if (!GuideSettingOk(key, v)) continue;
            block += "  " + key + " = " + v + "\n"; if (++n > 2500) break;
        }
        if (!block.empty()) out += std::string("[") + sec + "]\n" + block + "\n";
    }
    return n ? out : "(no saved settings found yet)\n";
}

static std::string GuideAnon(const std::filesystem::path& p) {   // a folder as text, with the Windows user name left out (C:\Users\Name\... becomes %USERPROFILE%\...)
    std::string t = Utf8(p.wstring());
    for (const char* var : { "LOCALAPPDATA", "APPDATA", "USERPROFILE" }) {
        wchar_t buf[MAX_PATH]{};
        const DWORD n = GetEnvironmentVariableW(WidenUtf8(var).c_str(), buf, MAX_PATH); if (n == 0 || n >= MAX_PATH) continue;
        const std::string base = Utf8(std::wstring(buf, n));
        if (!base.empty() && t.size() >= base.size() && _strnicmp(t.c_str(), base.c_str(), base.size()) == 0) { t = std::string("%") + var + "%" + t.substr(base.size()); break; }
    }
    return t;
}

static std::string GuideMessage(const char* const* lines, int count, const char* onlyContaining) {   // a Claude start message with the build, package, folders and settings filled in
    const char* package = globals::voiceOnly ? "voice package (no frame data)" : globals::hideOnlineCombatHints ? "offline_frames_only (frame data and the lab only offline)" : globals::fdMutual ? "restricted_online_use (online frame data only with an opponent who has it; lab offline only)" : "full";
    const std::string product = globals::voiceOnly ? "T8-VoiceOfDestruction Pro" : "T8-FrameOfDestruction Pro";
    char date[48]{}; { std::time_t t = std::time(nullptr); std::tm tm{}; localtime_s(&tm, &t); strftime(date, sizeof date, "%Y-%m-%d %H:%M", &tm); }
    const std::string build = std::string(kBuildTag) + " (mod version " + globals::appVersion + ")";
    const std::string sdir = GuideAnon(SettingsDir()), zdir = GuideAnon(SettingsDir() / "diagnostics");
    const std::pair<const char*, std::string> rep[] = { {"{{PRODUCT}}", product}, {"{{DATE}}", date}, {"{{BUILD}}", build}, {"{{PACKAGE}}", package}, {"{{SETTINGS_DIR}}", sdir}, {"{{ZIP_DIR}}", zdir} };
    std::string out; out.reserve(12000);
    for (int i = 0; i < count; ++i) {
        std::string line = lines[i];
        for (const auto& r : rep) for (size_t p = line.find(r.first); p != std::string::npos; p = line.find(r.first)) line.replace(p, std::strlen(r.first), r.second);
        out += line; out += "\n";
    }
    out += GuideSettingsText(onlyContaining);
    out += "\n(end of the message)\n";
    return out;
}

static const char* GuideManualName() { return globals::voiceOnly ? "T8-VoiceOfDestructionPro-Manual.pdf" : "T8-FrameOfDestruction-Manual.pdf"; }

static const char* const kGuideTexts[] = { "HOW-TO-INSTALL.txt", "UPDATE-LOG.txt" };   // built into the mod (GuideText.h)   // the readable files that come with the mod next to the manual
static const char* const kGuideMsgWhole = "Claude-start-message-whole-mod.txt";
static const char* const kGuideMsgLab = "Claude-start-message-research-lab.txt";

static std::filesystem::path GuideFindFile(const std::wstring& name) {   // one of the documents: next to the game program (where the zip puts them), next to the plug-in, or where the user pointed
    std::vector<std::filesystem::path> dirs; wchar_t buf[MAX_PATH]{};
    if (GetModuleFileNameW(nullptr, buf, MAX_PATH) > 0) dirs.push_back(std::filesystem::path(buf).parent_path());
    HMODULE self = nullptr;
    if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(&GuideFindFile), &self) && self && GetModuleFileNameW(self, buf, MAX_PATH) > 0) {
        const std::filesystem::path d = std::filesystem::path(buf).parent_path();
        dirs.push_back(d); dirs.push_back(d / L"T8FrameOfDestruction"); dirs.push_back(d / L"T8FrameOfDestruction" / L"docs"); dirs.push_back(d.parent_path());
    }
    dirs.push_back(SettingsDir());
    if (!Ex.guideSrc.empty()) dirs.push_back(std::filesystem::path(WidenUtf8(Ex.guideSrc)));
    // the NEWEST copy wins (an old unpacked source folder that was pointed at once must not beat the copy that came with the current build); the docs folder itself is only the last resort
    std::filesystem::path best; std::filesystem::file_time_type bestT{};
    for (const auto& d : dirs) { std::error_code ec; const std::filesystem::path p = d / name; if (!std::filesystem::exists(p, ec)) continue; const auto t = std::filesystem::last_write_time(p, ec); if (best.empty() || (!ec && t > bestT)) { best = p; bestT = t; } }
    if (!best.empty()) return best;
    { std::error_code ec; const std::filesystem::path p = GuideDir() / name; if (std::filesystem::exists(p, ec)) return p; }
    return {};
}

// What the chooser window is for: 1 = pick the folder, 2 = find the manual file. It runs on its own short thread so the game never waits for it.
static std::atomic<int> guideWhat{0};
static bool guideRowsDirty = true;   // the file list under the folder line is re-read only after an action (and every few seconds), never every frame

static void GuideChoose(int what) {
    int expect = 0; if (!guideState.compare_exchange_strong(expect, 1)) return;
    guideWhat = what; const HWND owner = GetForegroundWindow();
    std::thread([what, owner] {
        const HRESULT init = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
        int result = 3; std::wstring chosen;
        if (what == 1) {
            BROWSEINFOW info{}; wchar_t name[MAX_PATH]{}; info.hwndOwner = owner; info.pszDisplayName = name; info.lpszTitle = L"Choose the folder for the manual, the text files and the Claude messages (it is remembered)"; info.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
            if (PIDLIST_ABSOLUTE item = SHBrowseForFolderW(&info)) { wchar_t path[MAX_PATH]{}; if (SHGetPathFromIDListW(item, path)) { chosen = path; result = 2; } CoTaskMemFree(item); }
        } else {
            wchar_t file[MAX_PATH]{}; OPENFILENAMEW ofn{}; ofn.lStructSize = sizeof(ofn); ofn.hwndOwner = owner;
            ofn.lpstrFilter = L"The manual (*.pdf)\0*.pdf\0All files\0*.*\0"; ofn.lpstrFile = file; ofn.nMaxFile = MAX_PATH; ofn.lpstrTitle = L"Find the manual (the PDF that came in the zip)"; ofn.Flags = OFN_NOCHANGEDIR | OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;
            if (GetOpenFileNameW(&ofn) != 0) { chosen = file; result = 2; }
        }
        if (SUCCEEDED(init)) CoUninitialize();
        { std::lock_guard lock(guideMutex); guideChosen = chosen; }
        guideState = result;
    }).detach();
}

static void GuideWriteText(const std::filesystem::path& to, const std::string& text) { std::ofstream f(to, std::ios::binary | std::ios::trunc); if (f) f.write(text.data(), static_cast<std::streamsize>(text.size())); }

// Fills the folder: copies the manual from where the zip put it (always over the old copy), and writes HOW-TO-INSTALL.txt, UPDATE-LOG.txt (both built into the mod, so they never depend on where the zip was unpacked)
// and the two Claude start messages (with the current build and settings). The strings are made on the main thread; the file writes can run on a short thread (async) so nothing waits for the disk.
// Returns how many of the five files are in the folder afterwards (a good guess when async). Runs on a click and once per game start after an update (GuideAutoRefresh), never per frame.
struct GuideJob { std::filesystem::path to; std::vector<std::pair<std::filesystem::path, std::filesystem::path>> copies; std::vector<std::pair<std::filesystem::path, std::string>> writes; };
static std::string GuideDocText(const char* const* lines, int count) {   // a built-in text file: {{ProductName}} filled in, Windows line ends, a BOM so Notepad reads it right
    const std::string product = globals::voiceOnly ? "T8-VoiceOfDestruction Pro" : globals::hideOnlineCombatHints ? "T8-FrameOfDestruction (offline_frames_only)" : globals::fdMutual ? "T8-FrameOfDestruction (restricted_online_use)" : "T8-FrameOfDestruction";
    std::string out = "\xEF\xBB\xBF"; out.reserve(240000);
    for (int i = 0; i < count; ++i) { std::string line = lines[i]; for (size_t p = line.find("{{ProductName}}"); p != std::string::npos; p = line.find("{{ProductName}}")) line.replace(p, 15, product); out += line; out += "\r\n"; }
    return out;
}
static int GuideSaveDocs(bool& manualThere, bool async = false) {
    GuideJob job; job.to = GuideDir(); int have = 0; manualThere = false;
    { std::error_code ec; std::filesystem::create_directories(job.to, ec); }
    const std::wstring mname = WidenUtf8(GuideManualName()); const std::filesystem::path msrc = GuideFindFile(mname), mdst = job.to / mname; std::error_code e2;
    if (!msrc.empty() && !std::filesystem::equivalent(msrc, mdst, e2)) { job.copies.push_back({ msrc, mdst }); ++have; manualThere = true; }
    else if (std::filesystem::exists(mdst, e2)) { ++have; manualThere = true; }
    job.writes.push_back({ job.to / WidenUtf8(kGuideTexts[0]), GuideDocText(kDocInstall, kDocInstallCount) });
    job.writes.push_back({ job.to / WidenUtf8(kGuideTexts[1]), GuideDocText(kDocUpdate, kDocUpdateCount) });
    job.writes.push_back({ job.to / WidenUtf8(kGuideMsgWhole), GuideMessage(kClaudeWhole, kClaudeWholeCount, nullptr) });
    job.writes.push_back({ job.to / WidenUtf8(kGuideMsgLab), GuideMessage(kClaudeLab, kClaudeLabCount, "x_lab_") });
    have += static_cast<int>(job.writes.size());
    const auto run = [](const GuideJob& j) {
        for (const auto& [from, to] : j.copies) { std::error_code ec; std::filesystem::copy_file(from, to, std::filesystem::copy_options::overwrite_existing, ec); }
        for (const auto& [to, text] : j.writes) GuideWriteText(to, text);
    };
    if (async) std::thread([job = std::move(job), run] { run(job); }).detach(); else run(job);
    guideRowsDirty = true;
    return have;
}
static void GuideAutoRefresh(uint64_t now) {   // once per game start, 15 s after it began (never during the load): refill the docs folder after an update or when a file is missing
    static bool done = false; static uint64_t first = 0; if (done) return;
    if (!first) first = now; if (now - first < 15000) return;
    done = true; bool missing = false; { std::error_code ec; const std::filesystem::path d = GuideDir(); for (const char* n : { kGuideTexts[0], kGuideTexts[1], kGuideMsgWhole, kGuideMsgLab }) if (!std::filesystem::exists(d / WidenUtf8(n), ec)) missing = true; }
    if (Ex.guideBuild == kBuildTag && !missing) return;
    bool m = false; GuideSaveDocs(m, true); Ex.guideBuild = kBuildTag; SaveAllSettings();
}
static void GuideOpenPath(const std::filesystem::path& p) { ShellExecuteW(nullptr, L"open", p.wstring().c_str(), nullptr, nullptr, SW_SHOWNORMAL); }
static void GuideOpenDoc(const std::string& name) {   // open one file of the folder; the folder is filled first when the file is not there yet
    const std::filesystem::path f = GuideDir() / WidenUtf8(name); std::error_code ec;
    if (!std::filesystem::exists(f, ec)) { bool m = false; GuideSaveDocs(m); }   // a file that went missing is written again
    if (std::filesystem::exists(f, ec)) { GuideOpenPath(f); guideStatus = "Opened: " + Utf8(f.wstring()); }
    else guideStatus = name == GuideManualName() ? std::string("The manual was not found. It is the file ") + GuideManualName() + " that comes in the zip, next to Polaris-Win64-Shipping.exe. Press 'Find the manual file...' and choose it once; it is copied into the folder." : "That file was not found.";
}

struct GuideRow { const char* label; std::string name; bool there = false; const char* tip; };
static std::vector<GuideRow> guideRows; static uint64_t guideRowsAt = 0;
static void GuideRefreshRows() {
    guideRows = {
        { "The manual (PDF)", GuideManualName(), false, "The manual: every chapter, the RESEARCH LAB step by step, the logs, the diagnostics zip, how to get and build a new version. It comes in the zip and is kept up to date with the mod." },
        { "How to install", kGuideTexts[0], false, "HOW-TO-INSTALL.txt: what is in the zip, where each file goes, the credits." },
        { "What changed", kGuideTexts[1], false, "UPDATE-LOG.txt: what changed in each version." },
        { "Claude message: whole mod", kGuideMsgWhole, false, "A ready message for Claude about the whole mod (what it is, how to read your diagnostics zip, how you want steps explained, your build, package and plain settings). Open it, select all, copy and paste it into a new chat at claude.ai. The file is written again after every update of the mod; the Copy button below always copies a fresh one." },
        { "Claude message: Research Lab", kGuideMsgLab, false, "The same, for the RESEARCH LAB: it explains the lab's tabs and steps to Claude and lists your lab settings." } };
    const std::filesystem::path d = GuideDir();
    for (auto& r : guideRows) { std::error_code ec; r.there = std::filesystem::exists(d / WidenUtf8(r.name), ec); }
    guideRowsDirty = false; guideRowsAt = GetTickCount64();
}

static void DrawGuideButton(const char* idp) {   // the same panel at the top of RESEARCH LAB and of the Diagnostics tab
    ImGui::PushID(idp);
    if (const int st = guideState.load(); st == 2 || st == 3) {
        std::wstring chosen; { std::lock_guard lock(guideMutex); chosen = guideChosen; }
        const int what = guideWhat.load(); guideState = 0;
        if (st == 3) guideStatus = what == 1 ? "No folder was chosen. Nothing changed." : "No file was chosen.";
        else if (what == 1 && !chosen.empty()) { Ex.guideDir = Utf8(chosen); SaveAllSettings(); bool m = false; const int n = GuideSaveDocs(m); guideStatus = "New folder: " + Utf8(chosen) + " (" + std::to_string(n) + " file(s) put there)."; }
        else if (what == 2 && !chosen.empty()) { Ex.guideSrc = Utf8(std::filesystem::path(chosen).parent_path().wstring()); SaveAllSettings(); bool m = false; GuideSaveDocs(m); guideStatus = m ? "Found the manual and copied it into the folder." : "That file could not be copied."; }
        guideRowsDirty = true;
    }
    if (guideRowsDirty || GetTickCount64() - guideRowsAt > 5000) GuideRefreshRows();
    const bool busy = guideState.load() == 1;
    ImGui::TextUnformatted("MANUAL, TEXT FILES AND CLAUDE MESSAGES");
    ImGui::TextDisabled("Folder: %s%s", Utf8(GuideDir().wstring()).c_str(), Ex.guideDir.empty() ? "   (the default 'docs' folder)" : "   (your own folder)");
    Tip("All the documents live in this one folder: the manual PDF, the two text files and the two Claude messages as text files. By default it is the 'docs' folder inside your settings folder. The files are filled in again by themselves after every update of the mod. Nothing is sent anywhere.");
    ImGui::BeginDisabled(busy);
    if (ImGui::Button("Open the folder")) { std::error_code ec; std::filesystem::create_directories(GuideDir(), ec); bool m = false; if (!std::filesystem::exists(GuideDir() / WidenUtf8(GuideManualName()), ec)) GuideSaveDocs(m); GuideOpenPath(GuideDir()); guideStatus = "Opened the folder in Windows Explorer."; }
    Tip("Opens the folder in Windows Explorer. All the files below are in it.");
    ImGui::SameLine(); if (ImGui::SmallButton("Change folder...")) GuideChoose(1);
    Tip("Pick another folder for these files. It is remembered, and the files are put there straight away. The files in the old folder stay where they are.");
    ImGui::SameLine(); ImGui::BeginDisabled(Ex.guideDir.empty()); if (ImGui::SmallButton("Use the default folder")) { Ex.guideDir.clear(); SaveAllSettings(); bool m = false; GuideSaveDocs(m); guideStatus = "Back to the default folder: " + Utf8(GuideDir().wstring()); } ImGui::EndDisabled();
    Tip("Goes back to the default 'docs' folder inside your settings folder. Greyed out when you are already using it.");
    ImGui::SameLine(); if (ImGui::SmallButton("Copy the folder's path")) ImGui::SetClipboardText(Utf8(GuideDir().wstring()).c_str());
    Tip("Copies the folder's path to the clipboard.");
    ImGui::EndDisabled();
    if (ImGui::BeginTable("guidefiles", 3, ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH)) {
        for (const auto& r : guideRows) {
            ImGui::TableNextRow(); ImGui::TableSetColumnIndex(0); ImGui::TextUnformatted(r.label); Tip(r.tip);
            ImGui::TableSetColumnIndex(1); ImGui::TextDisabled("%s", r.name.c_str());
            ImGui::TableSetColumnIndex(2); ImGui::PushID(r.name.c_str());
            if (r.there) { if (ImGui::SmallButton("Open")) GuideOpenDoc(r.name); } else ImGui::TextDisabled("missing");
            ImGui::PopID();
        }
        ImGui::EndTable();
    }
    if (!guideRows.empty() && !guideRows[0].there) {
        ImGui::BeginDisabled(busy); if (ImGui::SmallButton("Find the manual file...")) GuideChoose(2); ImGui::EndDisabled();
        Tip("Only needed when the manual was not found. Choose the manual PDF from the zip once; it is remembered and copied into the folder.");
    }
    if (ImGui::Button("Copy: Claude start message (whole mod)")) {
        const std::string t = GuideMessage(kClaudeWhole, kClaudeWholeCount, nullptr); ImGui::SetClipboardText(t.c_str());
        guideStatus = "Copied. Open a new chat at claude.ai, paste it (Ctrl + V), write your request where it says, and attach the diagnostics zip, screenshots and (if code must change) the source zip."; Notify("COPIED", "Claude start message (whole mod). Paste it into a new chat at claude.ai.", 4.0);
    }
    Tip("Copies the same message as the text file above straight to the clipboard, freshly made: what this mod is, how to read your diagnostics zip, how to treat the source zip you attach, how you want steps explained, plus your build, package and a list of your plain settings (folders, names, colours and positions are left out).");
    ImGui::SameLine(); if (ImGui::Button("Copy: Claude start message (Research Lab)")) {
        const std::string t = GuideMessage(kClaudeLab, kClaudeLabCount, "x_lab_"); ImGui::SetClipboardText(t.c_str());
        guideStatus = "Copied. Paste it into a new chat at claude.ai, write what you are looking for and what you did in the lab, and attach the diagnostics zip (it holds the lab files) and screenshots."; Notify("COPIED", "Claude start message (Research Lab). Paste it into a new chat at claude.ai.", 4.0);
    }
    Tip("The same, for the RESEARCH LAB: it explains the lab's tabs and steps to Claude so it can tell you which address follows what you did, and it lists your lab settings.");
    if (!guideStatus.empty()) { ImGui::PushTextWrapPos(ImGui::GetFontSize() * 44.0f); ImGui::TextUnformatted(guideStatus.c_str()); ImGui::PopTextWrapPos(); }
    ImGui::Separator();
    ImGui::PopID();
}
