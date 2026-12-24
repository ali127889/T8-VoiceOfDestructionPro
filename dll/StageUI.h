#pragma once
// THE STAGE EDITOR CHAPTER: give a stage another look (light colour and brightness, fog) and let the mod pick it for you.
// Included in menu.cpp after EngineInfoUI.h. Settings: Ex.stg (ExtrasState.h), saved as x_stl_* (see StageSave / StageLoad). OFF by default.
// Engine side: Engine/mods/StageWatch.cpp (which stage is on the stage select screen / loaded) and Engine/mods/StageLook.cpp (applies a look on the game thread).
// Visual only: nothing the fight is calculated from is touched, so it is local to this PC: the opponent does not see it and nothing is sent.
// Cost: nothing while the master switch is off. While on: the level name is read 4 times a second, the game's objects are searched only for a few seconds after a level
// change, and a look re-applies a few lights every third frame during a fight.

static uint64_t stgPromptUntil = 0, stgPreviewUntil = 0;
static std::string stgPromptTitle, stgPromptLine;
static uint32_t stgSeenFound = 0, stgProbeSeen = 0;
static int stgProbeNum = 0;                      // the loaded stage number the engine name probe was started for (0 none)
static std::set<int> stgAsked;                   // stage numbers the 'name this stage' prompt was shown for (once each)
static int stgCurStage = 0, stgCurLook = 0;      // what is applied now: the stage key (see StageKeyOfSel) and the look (0 = native)
static int stgCycle = 0;                         // where the key is in its round: 0 native, 1..10 a look, -1 random
static int stgEditStage = 100;                   // the stage shown in the editor (a stage key)
static uint64_t stgConfirmUsed = 0;              // the stage select confirmation that was already used for a level
static int stgLastPickedNum = 0;                 // the loaded stage number of the stage I picked myself last (a warm-up that returns after a match shows it again)
static bool stgDeleteArmed = false;
static uint64_t stgScanUntil = 0; static std::set<int> stgScanHit;   // the "scan for new stages" button

// ---- the stage names. The game gives no names, so they are listed here by the number the stage select screen uses (read from the game's own highlight).
// Key used for the settings: 100 + the stage select number (never 0); 1000 + n = loaded stage n that is not linked to a stage select number yet.
struct StageSelName { int sel; const char* name; };
static const StageSelName kStageSel[] = {
    {0, "Arena"}, {1, "Arena (Underground)"}, {5, "Urban Square"}, {4, "Urban Square (Evening)"}, {7, "Yakushima"}, {9, "Coliseum of Fate"}, {11, "Rebel Hangar"}, {13, "Fallen Destiny"},
    {21, "Descent into Subconscious"}, {23, "Sanctum"}, {25, "Into the Stratosphere"}, {27, "Ortiz Farm"}, {28, "Celebration on the Seine"}, {29, "Secluded Training Ground"}, {30, "Elegant Palace"},
    {31, "Midnight Siege"}, {33, "Seaside Resort"}, {34, "Genmaji Temple"}, {35, "Genmaji Temple (Daytime)"}, {45, "Phoenix Gate"}, {46, "Pac-Pixels"}, {47, "Baobab Horizon"} };
static const char* StageSelNameOf(int sel) { for (const auto& e : kStageSel) if (e.sel == sel) return e.name; return nullptr; }
static int StageKeyOfSel(int sel) { return 100 + sel; }
// A look made for a stage MOD (a mod that replaces a stage's files) is kept under its own key: the stage's key + 100000 * the mod's id (1..899, from its file name).
static int StageModId(const std::string& stem) { uint32_t h = 2166136261u; for (unsigned char ch : stem) { h ^= ch; h *= 16777619u; } return 1 + static_cast<int>(h % 899u); }
static int StageVariantKey(int baseKey, int modId) { return baseKey + 100000 * modId; }
static int StageBaseKey(int key) { return key >= 100000 ? key % 100000 : key; }
static int StageSelOfKey(int key) { return key >= 100 && key < 1000 ? key - 100 : -1; }
static int StageKeyOfLoaded(int num) { for (const auto& [sel, st] : Ex.stg.learned) if (st == num) return StageKeyOfSel(sel); return 1000 + num; }
static int StageLinkedNum(int key) { key = StageBaseKey(key); const int sel = StageSelOfKey(key); if (sel < 0) return key >= 1000 ? key - 1000 : 0; const auto it = Ex.stg.learned.find(sel); return it == Ex.stg.learned.end() ? 0 : it->second; }
static std::string StageTableName(int key) {   // the name without my own name
    if (key >= 100000) { const auto it = Ex.stg.modNames.find(key / 100000); const auto lb = Ex.stg.modLabel.find(key / 100000); return StageTableName(StageBaseKey(key)) + " [mod: " + (lb != Ex.stg.modLabel.end() ? lb->second : it == Ex.stg.modNames.end() ? std::string("?") : it->second) + "]"; }
    const int sel = StageSelOfKey(key);
    if (sel >= 0) { if (const char* n = StageSelNameOf(sel)) return n; return "New stage " + std::to_string(sel) + " (unnamed)"; }
    if (key >= 1000) return "Stage " + std::to_string(key - 1000);
    return "no stage";
}
static std::string StageNameOf(int key) {
    if (key <= 0) return "no stage";
    const auto it = Ex.stg.stages.find(key);
    if (it != Ex.stg.stages.end() && !it->second.name.empty()) return it->second.name;
    return StageTableName(key);
}
static std::string StageLookTitle(const StageEntry& e, int slot) {
    const StageLookCfg& l = e.look[slot];
    return "Look " + std::to_string(slot + 1) + (l.name.empty() ? "" : ": " + l.name);
}
static int StageUsedLooks(const StageEntry& e) { int n = 0; for (const auto& l : e.look) if (l.used) ++n; return n; }
static const int kStageSeed[][2] = { {1, 1}, {4, 2}, {9, 4}, {28, 13}, {30, 15}, {47, 22} };   // stage select number -> loaded stage number, learned on earlier tests (so these stages are recognised at once)
static int stgFollowKey = 0;
static void StageMerge() {   // an entry kept under a loaded stage number (1000 + n) moves to its stage select number (100 + sel) once the two are linked: no leftovers
    StageCfg& c = Ex.stg; bool changed = false;
    for (const auto& [sel, st] : std::map<int, int>(c.learned)) {
        const int oldK = 1000 + st, newK = 100 + sel;
        if (c.stages.count(oldK)) {
            StageEntry old = std::move(c.stages[oldK]); c.stages.erase(oldK);
            StageEntry& ne = c.stages[newK];
            if (ne.name.empty()) ne.name = old.name;
            for (int k = 0; k < 10; ++k) if (old.look[k].used) for (int j = 0; j < 10; ++j) if (!ne.look[j].used) { ne.look[j] = old.look[k]; break; }
            changed = true;
        }
        if (c.seen.erase(oldK)) { c.seen.insert(newK); changed = true; }
        if (stgEditStage == oldK) stgEditStage = newK;
        if (stgCurStage == oldK) stgCurStage = newK;
    }
    for (auto it = c.stages.begin(); it != c.stages.end();) { if (it->first >= 100000) { c.seen.erase(it->first); it = c.stages.erase(it); changed = true; } else ++it; }   // the old separate looks of stage mods are dropped
    for (auto it = c.stages.begin(); it != c.stages.end();) { if (it->first >= 1000 && it->first < 100000 && StageUsedLooks(it->second) == 0 && it->second.name.empty()) { c.seen.erase(it->first); it = c.stages.erase(it); changed = true; } else ++it; }   // an empty entry nobody made
    if (changed) SaveAllSettings();
}
static void StageSeedLinks() {
    StageCfg& c = Ex.stg; bool ch = false;
    for (const auto& p : kStageSeed) { bool used = false; for (const auto& [sel, st] : c.learned) if (st == p[1]) used = true; if (!used && !c.learned.count(p[0])) { c.learned[p[0]] = p[1]; ch = true; } }
    StageMerge(); if (ch) SaveAllSettings();
}
static const StageEntry* StageFind(int key) { const auto it = Ex.stg.stages.find(key); return it == Ex.stg.stages.end() ? nullptr : &it->second; }
static std::string StageChosenTitle(const StageEntry* e, int chosen) { if (chosen == -1) return "random (native or any look)"; return chosen > 0 && e ? StageLookTitle(*e, chosen - 1) : std::string("native look"); }

static void StageApply(int stage, int look, const char* why) {   // stage = a stage key; look: 0 native, 1..10
    stgCurStage = stage; stgCurLook = look; stgCycle = look;
    t8e::Mods* m = t8e::GetMods(); if (!m || !m->stageLook) return;
    t8e::StageLook::Params p;
    if (stage > 0 && look > 0 && Ex.stg.on) {
        if (const StageEntry* e = StageFind(stage)) {
            const StageLookCfg& l = e->look[look - 1];
            if (l.used) {
                p.active = true; for (int c = 0; c < 3; ++c) p.tint[c] = l.tint[c] / 100.0f;
                if (l.fxOn) { p.fx = l.fx; p.fxAmt = l.fxAmt / 100.0f; p.fxSpd = l.fxSpd; }
                p.bright = l.bright / 100.0f; p.fog = l.fog / 100.0f; p.fogColorOn = l.fogCol; for (int c = 0; c < 3; ++c) p.fogColor[c] = l.fogRgb[c] / 255.0f;
            }
        }
    }
    m->stageLook->Set(p);
    static uint64_t lastEditLog = 0; const uint64_t nowMs = GetTickCount64();
    if (std::strcmp(why, "editing") != 0 || nowMs - lastEditLog > 2000) {   // dragging a slider re-applies every frame: that is logged at most every 2 s
        if (std::strcmp(why, "editing") == 0) lastEditLog = nowMs;
        LOG_F(INFO, "STAGE look: %s -> %s (%s)", StageNameOf(stage).c_str(), p.active ? ("look " + std::to_string(look)).c_str() : "native", why);
    }
}
static int StageRollRandom(const StageEntry* e) {   // native or any look of the stage, each with the same chance
    std::vector<int> v{0}; if (e) for (int s = 0; s < 10; ++s) if (e->look[s].used) v.push_back(s + 1);
    static std::mt19937 rng{ std::random_device{}() };
    return v[rng() % v.size()];
}
static int StageCycleNext(const StageEntry* e, int cur) {   // native -> each look -> random -> native
    if (!e) return 0;
    if (cur == -1) return 0;
    for (int s = cur < 0 ? 0 : cur; s < 10; ++s) if (e->look[s].used) return s + 1;
    return cur > 0 ? -1 : 0;
}
static void StageShowPrompt(int stage, int look, bool random = false) {
    if (!Ex.stg.box.on) return;
    const StageEntry* e = StageFind(stage);
    stgPromptTitle = StageNameOf(stage);
    stgPromptLine = std::string(random ? "Random: " : "") + (look > 0 && e ? StageLookTitle(*e, look - 1) : std::string("native look"));
    stgPromptUntil = GetTickCount64() + static_cast<uint64_t>(std::clamp(Ex.stg.hold, 2, 30)) * 1000;
}
static void StageApplyState(int stage, int state, const char* why) {   // state: the key's round (0 native, 1..10 a look, -1 random)
    const StageEntry* e = StageFind(stage);
    const int look = state == -1 ? StageRollRandom(e) : state;
    StageApply(stage, look, state == -1 ? "random" : why); stgCycle = state;
    StageShowPrompt(stage, look, state == -1);
}

// ---- STAGE MODS: the mods in the game's Mods folder that replace a stage (read only: the mod only reads file names and the asset names inside the .utoc, it never changes a file)
struct StageModInfo { std::string stem; std::wstring dir; std::vector<std::string> files; std::vector<int> stages; std::string pic; std::vector<std::string> sigs; int id = 0; unsigned long long bytes = 0; bool isStage = false, analysed = false; };
static std::vector<StageModInfo> stgMods; static std::mutex stgModsMutex; static std::atomic<int> stgModScan{0};   // 0 not yet, 1 scanning, 2 done
static std::string stgModScanText; static int stgModOthers = 0; static std::set<int> stgModLoaded;   // loaded = a match really used this mod's stage (this session)
static std::vector<std::filesystem::path> StageModDirs() {
    std::vector<std::filesystem::path> v; std::error_code ec;
    if (!Ex.stg.modsDir.empty()) { v.emplace_back(WidenUtf8(Ex.stg.modsDir)); return v; }
    wchar_t buf[1024]{}; GetModuleFileNameW(nullptr, buf, 1023); std::filesystem::path p = std::filesystem::path(buf).parent_path();
    for (int i = 0; i < 6 && !p.empty(); ++i, p = p.parent_path()) { const auto paks = p / L"Content" / L"Paks"; if (std::filesystem::exists(paks, ec)) { v.push_back(paks / L"Mods"); v.push_back(paks / L"~mods"); break; } }
    return v;
}
static std::string StagePicName(const std::string& nm, int* numOut) {   // "T_UI_Makuai_Stage_st02_NeoCity_Battle1" -> "Neo City", number 2
    std::string low = nm; for (char& ch : low) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    const size_t p = low.find("_stage_st"); if (p == std::string::npos) return "";
    size_t i = p + 9; int dg = 0, n = 0; while (i < nm.size() && std::isdigit(static_cast<unsigned char>(nm[i])) && dg < 3) { n = n * 10 + (nm[i] - '0'); ++i; ++dg; }
    if (dg == 0 || i >= nm.size() || nm[i] != '_') return "";
    std::string w = nm.substr(i + 1); const size_t us = w.find('_'); if (us != std::string::npos) w.resize(us);
    const size_t dot = w.find('.'); if (dot != std::string::npos) w.resize(dot);
    if (w.size() < 3 || w.size() > 40) return "";
    std::string out; for (size_t k = 0; k < w.size(); ++k) { if (k > 0 && std::isupper(static_cast<unsigned char>(w[k])) && !std::isupper(static_cast<unsigned char>(w[k - 1]))) out += ' '; out += w[k]; }
    for (char ch : out) if (!std::isalpha(static_cast<unsigned char>(ch)) && ch != ' ') return "";
    if (numOut) *numOut = n;
    return out;
}
static void StageModAnalyse(const std::filesystem::path& file, StageModInfo& m, bool tailOnly) {
    std::ifstream in(file, std::ios::binary); if (!in) return;
    in.seekg(0, std::ios::end); const std::streamoff size = in.tellg(); const std::streamoff cap = 24ll * 1024 * 1024;
    std::streamoff from = 0; if (tailOnly && size > cap / 3) from = size - cap / 3; else if (size > cap) { m.analysed = true; return; }
    in.seekg(from, std::ios::beg); std::string buf(static_cast<size_t>(size - from), '\0'); in.read(buf.data(), static_cast<std::streamsize>(buf.size()));
    std::map<int, int> cnt; std::vector<std::string> stems;
    for (size_t i = 0; i < buf.size();) {   // the printable runs of 4 or more letters (the asset names)
        size_t j = i; while (j < buf.size() && buf[j] >= 32 && buf[j] < 127) ++j;
        if (j - i >= 4 && j - i < 200) {
            const std::string r = buf.substr(i, j - i);
            if ((r[0] == 'S' || r[0] == 's') && (r[1] == 'T' || r[1] == 't') && std::isdigit(static_cast<unsigned char>(r[2])) && std::isdigit(static_cast<unsigned char>(r[3])) && (r.size() == 4 || r[4] == '_' || r[4] == '.')) ++cnt[(r[2] - '0') * 10 + (r[3] - '0')];
            int pn = 0; const std::string pic = StagePicName(r, &pn); if (!pic.empty() && m.pic.empty()) { m.pic = pic; ++cnt[pn]; }
            const size_t ua = r.rfind(".uasset"); if (ua != std::string::npos && ua + 7 == r.size() && ua >= 9) stems.push_back(r.substr(0, ua));
        }
        i = j + 1;
    }
    for (const auto& [n, c] : cnt) if (c >= 2 && n > 0 && std::find(m.stages.begin(), m.stages.end(), n) == m.stages.end()) m.stages.push_back(n);
    std::sort(stems.begin(), stems.end(), [](const std::string& a, const std::string& b) { return a.size() != b.size() ? a.size() > b.size() : a < b; });
    for (const auto& s : stems) {   // the longest asset names that carry no stage number: they exist in the game only while this mod's stage is loaded
        std::string low = s; for (char& ch : low) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
        bool hasSt = false; for (size_t k = 0; k + 3 < low.size(); ++k) if (low[k] == 's' && low[k + 1] == 't' && std::isdigit(static_cast<unsigned char>(low[k + 2])) && std::isdigit(static_cast<unsigned char>(low[k + 3]))) hasSt = true;
        if (hasSt || std::find(m.sigs.begin(), m.sigs.end(), low) != m.sigs.end()) continue;
        m.sigs.push_back(low); if (m.sigs.size() >= 12) break;
    }
    m.analysed = true;
}
static void StageModsScanThread() {
    std::vector<StageModInfo> out; std::error_code ec; std::map<std::wstring, StageModInfo> by; int other = 0; std::string where; int fileCount = 0;
    for (const auto& d : StageModDirs()) {
        if (!std::filesystem::is_directory(d, ec)) continue;
        where += (where.empty() ? "" : ", ") + d.filename().string();
        for (const auto& it : std::filesystem::directory_iterator(d, ec)) {
            if (!it.is_regular_file(ec)) continue;
            std::wstring ext = it.path().extension().wstring(); for (auto& ch : ext) ch = static_cast<wchar_t>(std::towlower(ch));
            if (ext != L".utoc" && ext != L".ucas" && ext != L".pak") continue;
            ++fileCount; StageModInfo& m = by[d.wstring() + L"|" + it.path().stem().wstring()];
            if (m.stem.empty()) { m.stem = it.path().stem().string(); m.dir = d.wstring(); m.id = StageModId(m.stem); }
            m.files.push_back(it.path().filename().string()); m.bytes += static_cast<unsigned long long>(it.file_size(ec));
        }
    }
    for (auto& [k, m] : by) {
        const std::filesystem::path base = std::filesystem::path(m.dir) / (std::filesystem::path(k.substr(k.find(L'|') + 1)));
        std::filesystem::path utoc = base; utoc += L".utoc"; std::filesystem::path pak = base; pak += L".pak";
        if (std::filesystem::exists(utoc, ec)) StageModAnalyse(utoc, m, false);
        else if (std::filesystem::exists(pak, ec)) StageModAnalyse(pak, m, true);   // an older kind of mod file: the names are in its index at the end
        m.isStage = !m.stages.empty(); std::sort(m.stages.begin(), m.stages.end());
        if (m.isStage) out.push_back(m); else ++other;
    }
    std::sort(out.begin(), out.end(), [](const StageModInfo& a, const StageModInfo& b) { return a.stem < b.stem; });
    { std::lock_guard<std::mutex> lock(stgModsMutex); stgMods = out; stgModOthers = other; }
    char t[300]; snprintf(t, sizeof t, "%s: %d mod file(s) in %s, %d stage mod(s), %d other mod(s)", where.empty() ? "no mods folder found" : "scan done", fileCount, where.empty() ? "(nothing)" : where.c_str(), static_cast<int>(out.size()), other);
    { std::lock_guard<std::mutex> lock(stgModsMutex); stgModScanText = t; }
    LOG_F(INFO, "STAGE mods: %s", t);
    for (const auto& m : out) { std::string st; for (int n : m.stages) st += (st.empty() ? "" : ", ") + std::to_string(n); LOG_F(INFO, "STAGE mods:   %s replaces stage %s (picture: %s, %d signature objects, %d file(s))", m.stem.c_str(), st.c_str(), m.pic.empty() ? "none" : m.pic.c_str(), static_cast<int>(m.sigs.size()), static_cast<int>(m.files.size())); }
    stgModScan = 2;
}
static void StageModsScan() { if (stgModScan.exchange(1) == 1) return; { std::lock_guard<std::mutex> lock(stgModsMutex); stgModScanText = "scanning..."; } std::thread(StageModsScanThread).detach(); }
static std::vector<StageModInfo> StageModsForNum(int num) { std::vector<StageModInfo> v; std::lock_guard<std::mutex> lock(stgModsMutex); for (const auto& m : stgMods) if (std::find(m.stages.begin(), m.stages.end(), num) != m.stages.end()) v.push_back(m); return v; }
static std::mutex stgBrowseMutex; static std::string stgBrowseResult; static std::atomic<bool> stgBrowseBusy{false};
static void StageModsBrowse() {   // the folder picker window, on its own thread so the game does not wait for it
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    wchar_t name[MAX_PATH]{}; BROWSEINFOW bi{}; bi.lpszTitle = L"Folder with your stage mods"; bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE; bi.pszDisplayName = name;
    if (PIDLIST_ABSOLUTE pidl = SHBrowseForFolderW(&bi)) { wchar_t path[MAX_PATH]{}; if (SHGetPathFromIDListW(pidl, path)) { const int n = WideCharToMultiByte(CP_UTF8, 0, path, -1, nullptr, 0, nullptr, nullptr); std::string o(n > 1 ? n - 1 : 0, '\0'); if (n > 1) WideCharToMultiByte(CP_UTF8, 0, path, -1, o.data(), n, nullptr, nullptr); std::lock_guard<std::mutex> lock(stgBrowseMutex); stgBrowseResult = o; } CoTaskMemFree(pidl); }
    CoUninitialize(); stgBrowseBusy = false;
}
static bool stgPendingOn = false; static int stgPendingKey = 0; static bool stgPendingMine = false; static uint64_t stgPendingAt = 0; static std::vector<StageModInfo> stgPendingMods;

static void StageApplyDecision(int key, bool mine) {
    const bool online = VoiceChat::onlineMatchOpen.load() || VoiceChat::matchVoicePair.present;
    const bool allowed = Ex.stg.on && (Ex.stg.when == 0 || (Ex.stg.when == 1 && !online) || (Ex.stg.when == 2 && online));
    int look = 0, state = 0; const char* why = "master switch or online / offline setting";
    if (allowed) {
        const StageEntry* e = StageFind(key);
        if (!e || StageUsedLooks(*e) == 0) why = "no looks made for this stage";
        else if (mine) {
            if (e->chosen == -1) { state = -1; look = StageRollRandom(e); why = "I picked this stage myself (random)"; }
            else { look = e->chosen; state = look; why = "I picked this stage myself"; }
        } else {
            std::vector<int> pool; for (int s = 0; s < 10; ++s) if (e->look[s].used && e->look[s].pool) pool.push_back(s + 1);
            static std::mt19937 rng{ std::random_device{}() };
            const int roll = static_cast<int>(rng() % 100);
            if (pool.empty()) why = "random pick: no look in the pool";
            else if (roll >= e->chance) why = "random pick: stayed native (chance)";
            else { look = pool[rng() % pool.size()]; state = look; why = "random pick"; }
        }
    }
    StageApply(key, look, why); stgCycle = state;
    if (allowed) StageShowPrompt(key, look, state == -1);
}
static int stgModPick = 0; static uint32_t stgNoStageSeen = 0; static bool stgScrollToEdit = false;
static void StageDecideNoManager() {   // the level has no stage manager and no level object (a stage mod can do that): the stage the player picked on the select screen is used, and the mods' own objects tell which version loaded
    const uint64_t cAt = t8e::StageWatch::ConfirmedAtMs(), lvl = t8e::StageWatch::LevelStartMs(); const int cId = t8e::StageWatch::ConfirmedId();
    if (!cAt || cAt == stgConfirmUsed || cId < 0 || cId == 255 || (lvl >= cAt ? lvl - cAt : cAt - lvl) >= 20000) return;
    stgConfirmUsed = cAt; stgLastPickedNum = 0;
    const int key = StageKeyOfSel(cId); Ex.stg.seen.insert(key);
    LOG_F(INFO, "STAGE look: no stage number found; using the stage picked on the select screen (%d)", cId);
    StageApplyDecision(key, true);   // the look of that tile (native and an installed stage mod share it)
}
static void StageDecide() {   // a fight level has just loaded its stage
    const int num = t8e::StageWatch::LoadedStage(); if (num <= 0) return;
    const bool online = VoiceChat::onlineMatchOpen.load() || VoiceChat::matchVoicePair.present;
    const uint64_t cAt = t8e::StageWatch::ConfirmedAtMs(), lvl = t8e::StageWatch::LevelStartMs(); const int cId = t8e::StageWatch::ConfirmedId();
    bool mine = false; int key = 0;
    if (cAt && cAt != stgConfirmUsed && (lvl >= cAt ? lvl - cAt : cAt - lvl) < 20000 && cId >= 0) {   // the stage select screen closed right before this level
        stgConfirmUsed = cAt;
        if (cId != 255) {
            mine = true; stgLastPickedNum = num; key = StageKeyOfSel(cId);
            if (Ex.stg.learned[cId] != num) { Ex.stg.learned[cId] = num; StageMerge(); SaveAllSettings(); LOG_F(INFO, "STAGE look: learned that stage select number %d is stage %d", cId, num); }
        } else stgLastPickedNum = 0;   // the "?" tile: the game picked
    } else if (num == stgLastPickedNum) mine = true;   // the warm-up that comes back after a match
    if (!key) key = StageKeyOfLoaded(num);
    stgPendingMods.clear(); stgPendingOn = false;
    if (Ex.stg.on && key >= 1000) {   // no name yet: look for it in the game's own object names (a few frames, a bit later)
        if (t8e::StageWatch::StartNameProbe(num, std::vector<std::string>())) stgProbeNum = num;
    }
    if (Ex.stg.seen.insert(key).second) SaveAllSettings();
    StageApplyDecision(key, mine);   // one look per stage tile: it is the same for the original stage and for an installed stage mod that replaces it
}
// The probe's object names (e.g. "ST22_BaobabHorizon") are compared with the mod's stage names (letters and digits only, no brackets); one clear match links the stage for good.
static std::string StageNorm(const std::string& s) { std::string r; for (char ch : s) if (std::isalnum(static_cast<unsigned char>(ch))) r += static_cast<char>(std::tolower(static_cast<unsigned char>(ch))); return r; }
static void StageResolveProbe() {
    const int num = stgProbeNum; stgProbeNum = 0; if (num <= 0) return;
    const bool noNumber = num == 99 && stgPendingOn;   // started from the select screen pick only: no stage number to name
    if (stgPendingOn && !stgPendingMods.empty()) {   // which version of the stage loaded: the original or a stage mod (its own objects are in the game only while it is loaded)
        const std::vector<std::string> hits = t8e::StageWatch::NameProbeSigHits();
        const StageModInfo* best = nullptr; int bestHits = 0;
        for (const auto& m : stgPendingMods) {
            int n = 0; for (const auto& s : m.sigs) if (std::find(hits.begin(), hits.end(), s) != hits.end()) ++n;
            const int need = (std::min)(2, static_cast<int>(m.sigs.size()));
            LOG_F(INFO, "STAGE mods: stage %d, mod %s: %d of %d signature objects found (%s)", num, m.stem.c_str(), n, static_cast<int>(m.sigs.size()), need == 0 ? "no way to tell" : n >= need ? "this is the modded stage" : "not loaded");
            if (need > 0 && n >= need && n > bestHits) { best = &m; bestHits = n; }
        }
        int key = stgPendingKey;
        if (best) {
            if (Ex.stg.modNames[best->id] != best->stem) { Ex.stg.modNames[best->id] = best->stem; SaveAllSettings(); }
            key = StageVariantKey(StageBaseKey(stgPendingKey), best->id); stgModLoaded.insert(best->id);
            { const int sel = StageSelOfKey(StageBaseKey(stgPendingKey)); if (sel >= 0 && Ex.stg.modSel[best->id] != sel) { Ex.stg.modSel[best->id] = sel; SaveAllSettings(); LOG_F(INFO, "STAGE mods: %s replaces the stage shown as select number %d", best->stem.c_str(), sel); } }
            LOG_F(INFO, "STAGE mods: stage %d is the modded version: %s", num, best->stem.c_str());
        } else LOG_F(INFO, "STAGE mods: stage %d is the original version", num);
        const bool mine = stgPendingMine; stgPendingOn = false; stgPendingMods.clear();
        StageApplyDecision(key, mine);
    }
    if (noNumber || StageKeyOfLoaded(num) < 1000) return;   // linked meanwhile (by hand or by a pick)
    const std::vector<std::string> names = t8e::StageWatch::NameProbeNames(); int best = -1, bestLen = 0; bool clash = false;
    for (const auto& n2 : kStageSel) {
        std::string base = n2.name; const size_t p = base.find(" ("); if (p != std::string::npos) base.resize(p);
        const std::string b = StageNorm(base); if (b.size() < 4) continue;
        const bool variant = std::strlen(n2.name) != base.size();   // "Urban Square (Evening)": the plain name is not enough to tell them apart
        if (variant) continue;
        for (const auto& nm : names) if (StageNorm(nm).find(b) != std::string::npos) { if (best >= 0 && best != n2.sel) clash = true; if (static_cast<int>(b.size()) > bestLen) { best = n2.sel; bestLen = static_cast<int>(b.size()); } break; }
    }
    if (best >= 0 && !clash && !Ex.stg.learned.count(best)) {
        Ex.stg.learned[best] = num; Ex.stg.how[best] = 1; StageMerge(); SaveAllSettings();
        LOG_F(INFO, "STAGE name: stage %d was named from the game's own object names: %s (stage select number %d)", num, StageNameOf(StageKeyOfSel(best)).c_str(), best);
        return;
    }
    {   // a picture / text name inside the game: T_UI_<..>_Stage_st12_InTheMist -> "In The Mist"
        std::string found;
        for (const auto& nm : names) {
            std::string low = nm; for (char& ch : low) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
            const size_t p = low.find("_stage_st"); if (p == std::string::npos) continue;
            size_t i = p + 9; int dg = 0; while (i < nm.size() && std::isdigit(static_cast<unsigned char>(nm[i]))) { ++i; ++dg; }
            if (dg == 0 || i >= nm.size() || nm[i] != '_') continue;
            std::string w = nm.substr(i + 1); const size_t us = w.find('_'); if (us != std::string::npos) w.resize(us);
            if (w.size() < 3 || w.size() > 40) continue;
            std::string out; for (size_t k = 0; k < w.size(); ++k) { if (k > 0 && std::isupper(static_cast<unsigned char>(w[k])) && !std::isupper(static_cast<unsigned char>(w[k - 1]))) out += ' '; out += w[k]; }
            bool bad = false; for (char ch : out) if (!std::isalpha(static_cast<unsigned char>(ch)) && ch != ' ') bad = true;
            { bool lower = false; for (char ch : out) if (std::islower(static_cast<unsigned char>(ch))) lower = true; if (!lower && out.size() <= 4) bad = true; }   // a code like 'OKM' is not a name
            if (!bad) { found = out; break; }
        }
        if (!found.empty()) {
            const std::string fn = StageNorm(found); int hit = -1, hits = 0;   // the picture's name is part of one known stage name ("Hangar" in "Rebel Hangar"): then it is that stage
            for (const auto& n2 : kStageSel) { if (Ex.stg.learned.count(n2.sel)) continue; const std::string b = StageNorm(n2.name); if (fn.size() >= 4 && (b.find(fn) != std::string::npos || fn.find(b) != std::string::npos)) { hit = n2.sel; ++hits; } }
            if (hits == 1) {
                Ex.stg.learned[hit] = num; Ex.stg.how[hit] = 1; StageMerge(); SaveAllSettings();
                LOG_F(INFO, "STAGE name: stage %d is %s (the game's stage picture says '%s'; stage select number %d)", num, StageNameOf(StageKeyOfSel(hit)).c_str(), found.c_str(), hit);
                stgPromptTitle = StageNameOf(StageKeyOfSel(hit)); stgPromptLine = "Recognised from the game"; stgPromptUntil = GetTickCount64() + static_cast<uint64_t>(std::clamp(Ex.stg.hold, 2, 30)) * 1000;
                return;
            }
            StageEntry& se = Ex.stg.stages[1000 + num];
            if (se.name.empty()) { se.name = StageCleanName(found.c_str()); SaveAllSettings(); }
            LOG_F(INFO, "STAGE name: stage %d was named from a stage picture inside the game: %s", num, se.name.c_str());
            stgPromptTitle = se.name; stgPromptLine = "Named from the game"; stgPromptUntil = GetTickCount64() + static_cast<uint64_t>(std::clamp(Ex.stg.hold, 2, 30)) * 1000;
            return;
        }
    }
    LOG_F(INFO, "STAGE name: stage %d could not be named from the game (%d object names with its number, %s)", num, static_cast<int>(names.size()), clash ? "more than one stage name matched" : "no stage name inside them");
    if (stgAsked.insert(num).second && Ex.stg.box.on) {   // small prompt, once per stage
        stgPromptTitle = "Stage " + std::to_string(num) + ": name not known";
        stgPromptLine = "Open STAGE EDITOR > \"This stage is actually\" to name it";
        stgPromptUntil = GetTickCount64() + static_cast<uint64_t>(std::clamp(Ex.stg.hold, 2, 30)) * 1000;
    }
}
static int StageEffectiveKey(int baseKey) { return StageBaseKey(baseKey); }   // one look per stage tile: no separate looks for stage mods any more
static int StageHighlightKey() { const int sel = t8e::StageWatch::SelectedId(); return sel >= 0 && sel != 255 ? StageEffectiveKey(StageKeyOfSel(sel)) : 0; }
static void StageKeyAction(int mode) {   // 0 next, 1 native, 2 random
    if (!Ex.stg.on) return;
    if (t8e::StageWatch::SelectActive()) {   // on the stage select screen: the look used when I pick the highlighted stage
        const int key = StageHighlightKey(); if (key <= 0) return;
        StageEntry& e = Ex.stg.stages[key]; e.chosen = mode == 0 ? StageCycleNext(&e, e.chosen) : mode == 1 ? 0 : -1; SaveAllSettings();
        return;
    }
    if (stgCurStage <= 0 || t8e::StageWatch::WorldName() != "PolarisBattlePL") { Notify("STAGE EDITOR", "No stage is loaded right now.", 2); return; }
    const StageEntry* e = StageFind(stgCurStage);
    if (mode != 1 && (!e || StageUsedLooks(*e) == 0)) { Notify("STAGE EDITOR", "This stage has no looks yet (STAGE EDITOR chapter).", 3); return; }
    const int state = mode == 0 ? StageCycleNext(e, stgCycle) : mode == 1 ? 0 : -1;
    StageApplyState(stgCurStage, state, mode == 1 ? "hotkey native" : "hotkey");
    Notify("STAGE LOOK", (StageNameOf(stgCurStage) + " - " + (state == -1 ? "random: " : "") + (stgCurLook > 0 && e ? StageLookTitle(*e, stgCurLook - 1) : std::string("native look"))).c_str(), 2);
}
static void StageToggleMaster() {   // the master switch from a key or a pad button (the same as the tickbox)
    Ex.stg.on = !Ex.stg.on; SaveAllSettings();
    if (!Ex.stg.on) { StageApply(0, 0, "switched off"); stgCurStage = 0; }
    Notify(Ex.stg.on ? "STAGE LOOKS: ON" : "STAGE LOOKS: OFF", Ex.stg.on ? "Looks are used from the next stage that loads." : "Every stage is native again.", 2);
}
static void StageKeyPress() { StageKeyAction(0); }
static void StageKeyNative() { StageKeyAction(1); }
static void StageKeyRandom() { StageKeyAction(2); }

// ---- an Xbox-style controller (XInput): the same three actions on buttons. Only read while the master switch is on, the menu is closed, and a button is set.
static const struct { unsigned bit; const char* name; } kPadBits[] = { {0x1000, "A"}, {0x2000, "B"}, {0x4000, "X"}, {0x8000, "Y"}, {0x0100, "LB"}, {0x0200, "RB"}, {0x10000, "LT"}, {0x20000, "RT"}, {0x0020, "Back"}, {0x0010, "Start"}, {0x0040, "Left stick press"}, {0x0080, "Right stick press"}, {0x0001, "D-pad up"}, {0x0002, "D-pad down"}, {0x0004, "D-pad left"}, {0x0008, "D-pad right"} };
static std::string StagePadName(unsigned m) { if (!m) return "-"; std::string o; for (const auto& b : kPadBits) if (m & b.bit) { if (!o.empty()) o += " + "; o += b.name; } return o; }
static unsigned StagePadNow() {   // the buttons held on any connected pad; a disconnected slot is only asked again every 2 seconds (asking is slow)
    static bool conn[4] = {true, true, true, true}; static uint64_t nextProbe = 0; const uint64_t now = GetTickCount64(); const bool probe = now >= nextProbe; if (probe) nextProbe = now + 2000;
    const auto getState = GetXInputFn(); if (!getState) return 0;
    unsigned m = 0;
    for (int i = 0; i < 4; ++i) { if (!conn[i] && !probe) continue; XStateRec st{}; conn[i] = getState(static_cast<DWORD>(i), &st) == ERROR_SUCCESS; if (!conn[i]) continue;
        m |= st.Gamepad.wButtons; if (st.Gamepad.bLeftTrigger > 100) m |= 0x10000; if (st.Gamepad.bRightTrigger > 100) m |= 0x20000; }
    return m;
}
static int stgPadBind = 0; static unsigned stgPadPeak = 0; static uint64_t stgPadBindUntil = 0;   // 1 next, 2 native, 3 random: waiting for a button press on the controller
static void StagePadPoll() {   // once per frame (NewKeysPoll)
    unsigned* slots[4] = { &Ex.stg.padNext, &Ex.stg.padNative, &Ex.stg.padRandom, &Ex.stg.padOn };
    static bool was[4] = {false, false, false, false};
    if (stgPadBind) {   // assign: the buttons held together become the combination when they are let go
        const uint64_t now = GetTickCount64(); if (now > stgPadBindUntil) { stgPadBind = 0; stgPadPeak = 0; return; }
        const unsigned m = StagePadNow(); stgPadPeak |= m;
        if (!m && stgPadPeak) { *slots[stgPadBind - 1] = stgPadPeak; stgPadBind = 0; stgPadPeak = 0; SaveAllSettings(); }
        return;
    }
    const bool anyLook = Ex.stg.on && (*slots[0] || *slots[1] || *slots[2]);
    if (isOpen || (!anyLook && !*slots[3])) { for (bool& w : was) w = true; return; }   // held while the menu closes: not a press
    const unsigned m = StagePadNow();
    for (int i = 0; i < 4; ++i) {
        const unsigned want = (i < 3 && !Ex.stg.on) ? 0u : *slots[i]; const bool down = want && (m & want) == want;
        if (down && !was[i]) { if (i == 0) StageKeyPress(); else if (i == 1) StageKeyNative(); else if (i == 2) StageKeyRandom(); else StageToggleMaster(); }
        was[i] = down;
    }
}

static OvLine StageLine(const std::string& t, float scale = 1.0f) { OvLine l; l.text = t; l.scale = scale; return l; }
static void StageDrawPrompt(const std::vector<OvLine>& lines, bool preview) {   // the shared overlay box (drag, toolbar, colours): moving with the menu closed only when the tickbox is ticked
    OvCfg& c = Ex.stg.box; const bool d = c.drag; if (!isOpen && !Ex.stg.liveDrag) c.drag = false;
    // other prompts that were drawn last frame: this box slides below them when they are in its way (its own place when nothing is there)
    static ImVec2 mineA(0, 0), mineB(0, 0); const ImVec2 ds = ImGui::GetIO().DisplaySize; float y = ds.y * c.y / 100.0f; const float hh = ds.y * 0.09f, x0 = ds.x * c.x / 100.0f - ds.x * 0.16f, x1 = x0 + ds.x * 0.32f;
    for (int pass = 0; pass < 6; ++pass) { bool moved = false;
        for (const auto& r : ovBusyPrev) { if (r.first.x == mineA.x && r.first.y == mineA.y && r.second.x == mineB.x) continue; if (r.second.x < x0 || r.first.x > x1 || r.second.y - r.first.y > ds.y * 0.4f) continue;
            if (y < r.second.y && y + hh > r.first.y) { y = r.second.y + 4.0f; moved = true; } }
        if (!moved) break; }
    if (ds.y > 0 && y > ds.y * 0.8f) y = ds.y * c.y / 100.0f;
    const float topY = y; const bool slid = std::fabs(y - ds.y * c.y / 100.0f) > 0.5f;
    OvDraw(c, lines, preview, (slid && !c.drag) ? &topY : nullptr); c.drag = d;
    if (!ovBusy.empty()) { mineA = ovBusy.back().first; mineB = ovBusy.back().second; }
}

static void EngStageDraw(const ImGuiIO& io, ImFont* font) {   // once per frame (menu.cpp)
    const bool on = Ex.stg.on; const uint64_t now = GetTickCount64(); const bool scanning = now < stgScanUntil;
    t8e::StageWatch::SetEnabled(on || scanning);
    if (on || scanning) {   // every number the stage select screen highlights is remembered: a number that is not in the name list shows up as a new stage
        if (t8e::StageWatch::SelectActive()) { const int k = StageHighlightKey(); if (k > 0) { if (Ex.stg.seen.insert(StageBaseKey(k)).second) SaveAllSettings(); if (scanning) stgScanHit.insert(StageBaseKey(k) - 100); } }
    }
    static bool seeded = false; if (!seeded) { seeded = true; StageSeedLinks(); }
    if (!on) { if (stgCurStage != 0) { StageApply(0, 0, "switched off"); stgCurStage = 0; } return; }
    if (io.DisplaySize.x <= 0 || io.DisplaySize.y <= 0 || !font) return;
    if (stgSeenFound != t8e::StageWatch::FoundCounter()) { stgSeenFound = t8e::StageWatch::FoundCounter(); StageDecide(); }
    if (stgNoStageSeen != t8e::StageWatch::NoStageCounter()) { stgNoStageSeen = t8e::StageWatch::NoStageCounter(); StageDecideNoManager(); }
    if (stgProbeSeen != t8e::StageWatch::NameProbeDone()) { stgProbeSeen = t8e::StageWatch::NameProbeDone(); StageResolveProbe(); }
    if (stgPendingOn && (now - stgPendingAt > 10000 || (now - stgPendingAt > 1500 && !t8e::StageWatch::NameProbeRunning()) || t8e::StageWatch::WorldName() != "PolarisBattlePL")) {   // the check ended without an answer: the original version's looks
        LOG_F(INFO, "STAGE mods: no answer about which version of stage %d loaded; the original's looks are used", StageLinkedNum(stgPendingKey));
        stgPendingOn = false; stgPendingMods.clear(); if (t8e::StageWatch::WorldName() == "PolarisBattlePL") StageApplyDecision(stgPendingKey, stgPendingMine);
    }
    if (stgCurStage != 0) { const std::string w = t8e::StageWatch::WorldName(); if (!w.empty() && w != "PolarisBattlePL") { StageApply(0, 0, "the fight level ended"); stgCurStage = 0; } }
    { const int det = (stgCurStage > 0 && t8e::StageWatch::WorldName() == "PolarisBattlePL") ? stgCurStage : StageHighlightKey();   // the editor follows the stage that is detected, once when it changes (you can still pick another one by hand)
      if (det <= 0) stgFollowKey = 0; else if (det != stgFollowKey) { stgFollowKey = det; stgEditStage = det; } }
    const bool selectScreen = t8e::StageWatch::SelectActive();
    const bool preview = now < stgPreviewUntil && !selectScreen;
    if (preview) StageDrawPrompt({ StageLine("STAGE LOOK (preview)"), StageLine("Look 2: Sunset", 0.8f) }, true);
    else if (Ex.stg.box.on && now < stgPromptUntil) StageDrawPrompt({ StageLine(stgPromptTitle), StageLine(stgPromptLine, 0.8f) }, false);
    if (selectScreen && Ex.stg.panel) {
        const int sel = t8e::StageWatch::SelectedId(); std::vector<OvLine> L;
        if (sel == 255) { L.push_back(StageLine("Random stage (?)")); L.push_back(StageLine("The game picks the stage: your random looks apply.", 0.8f)); }
        else if (sel >= 0) {
            const int key = StageKeyOfSel(sel); const StageEntry* e = StageFind(key);
            L.push_back(StageLine(StageNameOf(key)));
            L.push_back(StageLine("When I pick it: " + StageChosenTitle(e, e ? e->chosen : 0), 0.8f));
            L.push_back(StageLine(Ex.stg.key ? "Key " + HotkeyName(Ex.stg.key) + ": next look" : "Assign a key in the STAGE EDITOR chapter to change it here.", 0.8f));
            if (!StageSelNameOf(sel)) L.push_back(StageLine("New stage: stage select number " + std::to_string(sel), 0.8f));
        } else L.push_back(StageLine("no stage highlighted"));
        OvCfg pc = Ex.stg.box; pc.x = 50; pc.y = 57; pc.drag = false;   // the same look as the prompt, in its own place
        OvDraw(pc, L, false);
    }
}

// ---------------------------------------------------------------- the chapter
static std::vector<int> StageListKeys() {   // every stage of the name list in the game's order, then the stages the mod found that are not in it
    std::vector<int> v; for (const auto& e : kStageSel) v.push_back(StageKeyOfSel(e.sel));
    std::set<int> extra; for (const auto& [k, e] : Ex.stg.stages) extra.insert(k); for (int k : Ex.stg.seen) extra.insert(k); for (const auto& [sel, st] : Ex.stg.learned) extra.insert(StageKeyOfSel(sel));
    for (int k : extra) if (std::find(v.begin(), v.end(), k) == v.end()) v.push_back(k);
    return v;
}
static std::string StageComboLabel(int key) {
    std::string s = StageNameOf(key);
    if (const StageEntry* e = StageFind(key)) if (const int k = StageUsedLooks(*e)) s += "  (" + std::to_string(k) + (k == 1 ? " look)" : " looks)");
    return s;
}
static void StageDefaultLook(StageLookCfg& l, int slot) { const std::string keep = l.name; l = StageLookCfg(); l.used = true; l.name = keep.empty() ? "Look " + std::to_string(slot + 1) : keep; }
static void StageEditLook(StageEntry& e, int stage, int slot) {
    StageLookCfg& l = e.look[slot]; bool ch = false;
    char nb[32]; snprintf(nb, sizeof nb, "%s", l.name.c_str());
    ImGui::SetNextItemWidth(ImGui::GetFontSize() * 14.0f);
    if (ImGui::InputText("Name##stlname", nb, sizeof nb)) { l.name = StageCleanName(nb); SaveAllSettings(); }
    Tip("Your own name for this look, for example Sunset or Neon. Up to 24 letters and numbers.");
    {   // one-click presets: they only set the sliders below (the name is kept); nothing moves, so no extra cost
        struct Pre { const char* n; int r, g, b, br, fog; bool fc; int fr, fg, fb; const char* tip; };
        static const Pre pre[] = {
            {"Sunset", 160, 100, 60, 110, 120, true, 230, 120, 70, "Warm orange light with an orange haze."},
            {"Neon", 80, 60, 220, 130, 100, false, 0, 0, 0, "Blue and violet light, a bit brighter."},
            {"Night", 50, 70, 130, 45, 130, true, 20, 30, 70, "Dark blue night."},
            {"Horror", 170, 40, 40, 40, 220, true, 90, 10, 10, "Dim red light and thick dark-red fog."},
            {"Underwater", 40, 150, 170, 80, 260, true, 20, 100, 120, "Teal light and thick teal fog."},
            {"Golden hour", 190, 140, 60, 120, 100, false, 0, 0, 0, "Soft golden light."},
            {"Ice", 90, 150, 220, 115, 140, true, 180, 210, 240, "Cold blue-white light and a pale haze."},
            {"Toxic", 60, 200, 60, 80, 200, true, 40, 110, 30, "Green light and green fog."} };
        ImGui::TextDisabled("Presets:"); ImGui::SameLine();
        for (int i = 0; i < 8; ++i) {
            if (i) ImGui::SameLine(); const Pre& q = pre[i];
            if (ImGui::SmallButton((std::string(q.n) + "##stlpre" + std::to_string(i)).c_str())) { l.tint[0] = q.r; l.tint[1] = q.g; l.tint[2] = q.b; l.bright = q.br; l.fog = q.fog; l.fogCol = q.fc; if (q.fc) { l.fogRgb[0] = q.fr; l.fogRgb[1] = q.fg; l.fogRgb[2] = q.fb; } ch = true; }
            Tip((std::string(q.tip) + " It sets the sliders below; change them afterwards if you like. Use Reset to undo.").c_str());
        }
    }
    ch |= OvRSlider("Light colour: red##stlr", &l.tint[0], 0, 300, 100, "%d%%"); Tip("How much of each light's own red there is. 100% = as the stage has it, 0% = no red, more than 100% = stronger.");
    ch |= OvRSlider("Light colour: green##stlg", &l.tint[1], 0, 300, 100, "%d%%"); Tip("How much of each light's own green there is. 100% = as the stage has it.");
    ch |= OvRSlider("Light colour: blue##stlb", &l.tint[2], 0, 300, 100, "%d%%"); Tip("How much of each light's own blue there is. 100% = as the stage has it.");
    ch |= OvRSlider("Light brightness##stlbr", &l.bright, 10, 400, 100, "%d%%"); Tip("How bright the stage lights are. 100% = as the stage has it. The fighters' own lights are not changed.");
    ch |= OvRSlider("Fog thickness##stlfog", &l.fog, 0, 500, 100, "%d%%"); Tip("How thick the fog is. 100% = as the stage has it, 0% = no fog, more than 100% = thicker. Stages without fog ignore it.");
    if (ImGui::Checkbox("Own fog colour##stlfc", &l.fogCol)) ch = true;
    Tip("Replace the colour of the fog. Stages without fog ignore it.");
    ImGui::BeginDisabled(!l.fogCol);
    float col[3] = { l.fogRgb[0] / 255.0f, l.fogRgb[1] / 255.0f, l.fogRgb[2] / 255.0f };
    ImGui::SameLine(); if (ImGui::ColorEdit3("##stlfcol", col, ImGuiColorEditFlags_NoInputs)) { for (int c = 0; c < 3; ++c) l.fogRgb[c] = std::clamp(static_cast<int>(col[c] * 255.0f + 0.5f), 0, 255); ch = true; }
    ImGui::EndDisabled();
    ImGui::Separator();
    if (ImGui::Checkbox("Moving effect##stlfxon", &l.fxOn)) ch = true;
    Tip("OFF by default. Makes the stage lights move (pulse, flicker or colour cycle). It only changes how the stage looks on your screen; it is never sent to the opponent.");
    ImGui::TextDisabled("May use a little more of your PC while it is on. If the game stutters, switch it off.");
    ImGui::BeginDisabled(!l.fxOn);
    { const char* names[] = {"Pulse (light gets brighter and darker)", "Flicker (light jitters)", "Colour cycle (colours drift)"}; int cur = std::clamp(l.fx, 1, 3) - 1; ImGui::SetNextItemWidth(ImGui::GetFontSize() * 18.0f);
      if (ImGui::Combo("Effect##stlfxk", &cur, names, 3)) { l.fx = cur + 1; ch = true; } Tip("Which movement. Pulse = slow breathing. Flicker = quick random dips, like a broken lamp. Colour cycle = the light colour slowly drifts."); }
    ch |= OvRSlider("Effect strength##stlfxa", &l.fxAmt, 5, 80, 30, "%d%%"); Tip("How strong the movement is.");
    { const char* sp[] = {"Slow", "Medium", "Fast"}; ImGui::SetNextItemWidth(ImGui::GetFontSize() * 8.0f); if (ImGui::Combo("Effect speed##stlfxs", &l.fxSpd, sp, 3)) ch = true; Tip("How fast it moves."); }
    ImGui::EndDisabled();
    if (ImGui::Checkbox("May be picked at random##stlpool", &l.pool)) SaveAllSettings();
    Tip("ON: a random pick (quick match, ranked, rematch, the '?' stage) can use this look. OFF: only when you pick it yourself or press the key.");
    if (ch) { SaveAllSettings(); if (Ex.stg.on && stgCurStage == stage) StageApply(stage, slot + 1, "editing"); }   // you see the change in the game while the menu is open
    if (ImGui::SmallButton("Show it now##stlnow")) {
        if (!Ex.stg.on) Notify("STAGE EDITOR", "Switch on 'Use stage looks' first (MASTER SWITCH section).", 3);
        else if (stgCurStage <= 0 || t8e::StageWatch::WorldName() != "PolarisBattlePL") Notify("STAGE EDITOR", "No stage is loaded right now. Start a fight or a warm-up first.", 3);
        else if (stgCurStage != stage) Notify("STAGE EDITOR", ("The loaded stage is " + StageNameOf(stgCurStage) + ", not " + StageNameOf(stage) + ". Press 'Edit the detected stage' above the list.").c_str(), 5);
        else { StageApply(stage, slot + 1, "button"); StageShowPrompt(stage, slot + 1); }
    }
    Tip("Shows this look on the stage that is loaded right now. It only works when the loaded stage is the one you are editing (the yellow line above the list says which one is loaded).");
    ImGui::SameLine(); if (ImGui::SmallButton("Copy##stlcopy")) { for (int s = 0; s < 10; ++s) if (!e.look[s].used) { e.look[s] = l; e.look[s].name = StageCleanName(l.name + " 2"); SaveAllSettings(); break; } }
    Tip("Copies this look into the next free place of this stage.");
    ImGui::SameLine(); if (ImGui::SmallButton("Reset##stlrst")) { StageDefaultLook(l, slot); SaveAllSettings(); if (Ex.stg.on && stgCurStage == stage && stgCurLook == slot + 1) StageApply(stage, slot + 1, "reset"); }
    Tip("Puts this look back to the stage's own colours (everything 100%, no own fog colour). The name is kept.");
    ImGui::SameLine(); if (ImGui::SmallButton("Delete##stldel")) {
        l = StageLookCfg(); if (e.chosen == slot + 1) e.chosen = 0; if (stgCurStage == stage && stgCurLook == slot + 1) StageApply(stage, 0, "deleted"); SaveAllSettings();
    }
    Tip("Deletes this look.");
}
static void StagePadRow(const char* label, int which, unsigned* mask, const char* tip) {   // an Xbox-style controller button for one action
    ImGui::PushID(which + 900);
    ImGui::TextDisabled("%s: %s", label, StagePadName(*mask).c_str());
    ImGui::SameLine(); if (ImGui::SmallButton(stgPadBind == which ? "Hold the button(s), then let go (waits 10 s)" : "Assign")) { stgPadBind = which; stgPadPeak = 0; stgPadBindUntil = GetTickCount64() + 10000; }
    Tip(tip);
    ImGui::SameLine(); if (ImGui::SmallButton("Clear")) { *mask = 0; if (stgPadBind == which) stgPadBind = 0; SaveAllSettings(); }
    ImGui::PopID();
}
static void DrawStagesPage() {
    t8e::Mods* m = t8e::GetMods(); StageCfg& s = Ex.stg; const uint64_t now = GetTickCount64();
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 44.0f);
    ImGui::TextWrapped("Give a stage another look: the colour and brightness of its lights and its fog. The mod can pick a look for you (at random or the one you chose) and shows a prompt on the loading screen that says which one it turned into. Visual only, on your PC only: the floor, walls and fighters are not touched, and your opponent does not see it.");
    ImGui::PopTextWrapPos();
    if (!m) ImGui::TextColored(ImVec4(1.0f, 0.75f, 0.3f, 1.0f), "The engine part is not ready yet (it starts a few seconds after the main menu).");

    if (ImGui::CollapsingHeader("MASTER SWITCH, WHEN, KEYS", ImGuiTreeNodeFlags_DefaultOpen)) {
        if (ImGui::Checkbox("Use stage looks##stlon", &s.on)) { SaveAllSettings(); if (!s.on) { StageApply(0, 0, "switched off"); stgCurStage = 0; } }
        Tip("OFF by default. ON: the mod watches the stage select screen and the stage that loads, and applies your looks. OFF: nothing is watched and every stage is native.");
        HotkeyRow("Key: stage looks on / off", 357, &s.keyOn, "Unassigned by default. The same switch as 'Use stage looks' above. It works at any time, also when the switch is off. Pick a key the game does not use, or one with Ctrl / Alt / Shift.");
        StagePadRow("Pad: stage looks on / off", 4, &s.padOn, "Assign a button or a combination on an Xbox-style pad for the same switch. Read while this menu is closed. Unassigned by default; choose buttons the game does not use.");
        static const char* const whenNames[] = {"Online and offline matches (default)", "Offline only", "Online only"};
        ImGui::SetNextItemWidth(ImGui::GetFontSize() * 22.0f);
        if (ImGui::Combo("Use looks in##stlwhen", &s.when, whenNames, 3)) SaveAllSettings();
        Tip("Where looks are used. Online, the look is only on your side: your opponent keeps the native look and nothing is sent to them. Changes are picked up when the next stage loads.");
        ImGui::TextDisabled("KEYBOARD KEYS (Ctrl, Alt and Shift can be part of a key)");
        ImGui::TextColored(ImVec4(1.0f, 0.78f, 0.2f, 1.0f), "Choose keys the game does not use (not the punch, kick, block or movement keys), or a key with Ctrl / Alt / Shift. Otherwise every time you fight, the stage look changes too.");
        HotkeyRow("Key: next look of this stage", 354, &s.key, "Unassigned by default. During a fight or warm-up: native, then each look of this stage in order, then a random look, then native again. On the stage select screen: changes the look used when you pick the highlighted stage.");
        HotkeyRow("Key: back to the native look", 355, &s.keyNative, "Unassigned by default. Puts the stage back to its own look at once.");
        HotkeyRow("Key: a random look", 356, &s.keyRandom, "Unassigned by default. Picks the native look or any of this stage's looks at random, each with the same chance.");
        ImGui::TextDisabled("XBOX-STYLE CONTROLLER BUTTONS (XInput pads; other pads are not read)");
        ImGui::TextColored(ImVec4(1.0f, 0.78f, 0.2f, 1.0f), "Choose buttons the game does not use (not the punch, kick, block or movement buttons), or a combination such as LB + RB + a face button. Otherwise every time you press that button in a fight, the stage look changes too.");
        StagePadRow("Pad: next look", 1, &s.padNext, "Press 'Assign', then hold the button or buttons (for example LB + A) and let go. A single button or a combination. Only read while this menu is closed. Unassigned by default.");
        StagePadRow("Pad: back to native", 2, &s.padNative, "Same as the next-look button, but puts the stage back to its own look.");
        StagePadRow("Pad: a random look", 3, &s.padRandom, "Same, but picks the native look or a random look.");
        ImGui::TextDisabled("ON-SCREEN BUTTONS (same actions, pressed with the mouse in this menu)");
        if (ImGui::Button("Next look now##stlbn")) StageKeyPress(); Tip("Same as the next-look key.");
        ImGui::SameLine(); if (ImGui::Button("Back to native now##stlbnat")) StageKeyNative(); Tip("Same as the native key.");
        ImGui::SameLine(); if (ImGui::Button("Random look now##stlbr")) StageKeyRandom(); Tip("Same as the random key.");
        if (ImGui::Checkbox("Show the panel on the stage select screen##stlpanel", &s.panel)) SaveAllSettings();
        Tip("A small panel on the stage select screen: the highlighted stage, the look used when you pick it, and the key. It uses the same colours and text style as the prompt below.");
        ImGui::TextDisabled("%s", t8e::StageWatch::Status().c_str());
        if (m && m->stageLook) ImGui::TextDisabled("%s", m->stageLook->Status().c_str());
        ImGui::TextDisabled("Now: %s%s", stgCurStage > 0 ? StageNameOf(stgCurStage).c_str() : "no stage loaded", stgCurStage > 0 ? (stgCurLook > 0 ? (", look " + std::to_string(stgCurLook)).c_str() : ", native") : "");
    }
    if (ImGui::CollapsingHeader("PROMPT ON THE LOADING SCREEN")) {
        OvCfg def = OvCfg(50, 62, 200); def.bgAlpha = 80;
        DrawOvEditor("stgbox", s.box, def, "The box that names the stage and the look. The same style is used for the panel on the stage select screen.", "Show a prompt when the stage has loaded",
            "ON by default. About 3 seconds after the fight level starts, while the loading screen is still up, a box names the stage and says which look it turned into (or 'native look'). Only while the master switch is on and looks are allowed for this match.", &stgPreviewUntil, nullptr, 0, "the prompt");
        if (OvRSlider("It stays for##stlhold", &s.hold, 2, 30, 8, "%d s")) SaveAllSettings(); Tip("Seconds the prompt stays. Default 8.");
        if (ImGui::Checkbox("Also let me move and resize it while the menu is closed##stllive", &s.liveDrag)) SaveAllSettings();
        Tip("OFF by default. When ON you can drag the prompt with the mouse while it is on screen with the menu closed. It uses the 'Mouse on camera windows and overlay boxes' option of the Camera tab (it must be on its live setting).");
        if (s.liveDrag && Ex.ovMouseMode != 1) { ImGui::TextColored(ImVec4(1.0f, 0.7f, 0.3f, 1.0f), "This needs the live mouse option."); ImGui::SameLine(); if (ImGui::SmallButton("Turn it on##stllivemouse")) { Ex.ovMouseMode = 1; ExtrasApplyRuntime(); SaveAllSettings(); } Tip("Sets 'Mouse on camera windows and overlay boxes' (Camera tab) to its live setting."); }
    }
    if (stgScrollToEdit) { ImGui::SetNextItemOpen(true); ImGui::SetScrollHereY(0.0f); stgScrollToEdit = false; }
    if (ImGui::CollapsingHeader("MY STAGES AND LOOKS", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::PushTextWrapPos(ImGui::GetFontSize() * 44.0f);
        ImGui::TextWrapped("1. Pick a stage. 2. Add a look (up to 10 per stage) and move the sliders: while that stage is loaded and the master switch is on, you see the change in the game with this menu open. 3. Choose which look is used when YOU pick the stage, and how often a random pick uses a look.");
        ImGui::PopTextWrapPos();
        const int loaded = stgCurStage > 0 && t8e::StageWatch::WorldName() == "PolarisBattlePL" ? stgCurStage : 0;
        const int hl = t8e::StageWatch::SelectActive() ? StageHighlightKey() : 0;
        if (loaded) { ImGui::TextColored(ImVec4(1.0f, 0.9f, 0.2f, 1.0f), "Stage detected now: %s", StageNameOf(loaded).c_str()); ImGui::SameLine(); if (ImGui::SmallButton("Edit this stage##stledload")) stgEditStage = loaded; Tip("Switches the list below to the stage that is loaded now."); }
        else if (hl) { ImGui::TextColored(ImVec4(1.0f, 0.9f, 0.2f, 1.0f), "Highlighted on the stage select screen: %s", StageNameOf(hl).c_str()); ImGui::SameLine(); if (ImGui::SmallButton("Edit this stage##stledsel")) stgEditStage = hl; Tip("Switches the list below to the highlighted stage."); }
        else ImGui::TextDisabled("No stage detected now (load a fight or a warm-up, or open the stage select screen).");
        ImGui::SetNextItemWidth(ImGui::GetFontSize() * 24.0f);
        const std::vector<int> keys = StageListKeys();
        if (ImGui::BeginCombo("Stage##stlsel", StageComboLabel(stgEditStage).c_str())) {
            for (int k : keys) { ImGui::PushID(k); if (ImGui::Selectable(StageComboLabel(k).c_str(), k == stgEditStage)) stgEditStage = k; ImGui::PopID(); }
            ImGui::EndCombo();
        }
        Tip("The names are the game's own stage names, listed by the number the stage select screen uses. A stage the mod does not know yet shows up as 'New stage N (unnamed)' once you highlight it or play it: give it a name below. A stage shown as 'not linked' is linked after you pick it yourself once.");
        StageEntry& e = s.stages[stgEditStage];
        { const int num = StageLinkedNum(stgEditStage);
          if (stgEditStage >= 100000) ImGui::TextDisabled("These looks belong to the stage mod and are used only when the modded stage loads."); else if (num > 0) ImGui::TextDisabled("Linked: this stage is loaded as stage %d.%s", num, s.seen.count(stgEditStage) ? " Seen." : ""); else ImGui::TextDisabled("Not linked yet: pick this stage yourself once (with the master switch on) so the mod learns which loaded stage it is."); }
        if (stgEditStage >= 1000 && stgEditStage < 100000) {   // a stage the game loaded without the stage select screen (online): say which stage it is, by hand
            const int num = stgEditStage - 1000;
            ImGui::PushTextWrapPos(ImGui::GetFontSize() * 44.0f);
            if (const StageEntry* se0 = StageFind(stgEditStage); se0 && !se0->name.empty()) ImGui::TextDisabled("This is stage number %d inside the game. The name '%s' was read from the game. It has no stage select number yet (online matches skip that screen); you can link it below.", num, se0->name.c_str());
            else ImGui::TextColored(ImVec4(1.0f, 0.78f, 0.2f, 1.0f), "This is stage number %d inside the game and the mod does not know its name yet (online matches skip the stage select screen). Choose which stage it is:", num);
            ImGui::PopTextWrapPos();
            ImGui::SetNextItemWidth(ImGui::GetFontSize() * 18.0f);
            if (ImGui::BeginCombo("This stage is actually##stllink", "Choose the name...")) {
                for (const auto& n2 : kStageSel) { if (s.learned.count(n2.sel)) continue; if (ImGui::Selectable(n2.name)) { s.learned[n2.sel] = num; StageMerge(); stgEditStage = StageKeyOfSel(n2.sel); SaveAllSettings(); LOG_F(INFO, "STAGE look: stage %d linked by hand to stage select number %d", num, n2.sel); break; } }
                ImGui::EndCombo();
            }
            Tip("Links this loaded stage number to a stage name for good. Only names that are not linked yet are listed. The looks you made for it move to that stage.");
        }
        { char nb[32]; snprintf(nb, sizeof nb, "%s", e.name.c_str()); ImGui::SetNextItemWidth(ImGui::GetFontSize() * 14.0f); if (ImGui::InputText("My name for this stage##stlsn", nb, sizeof nb)) { e.name = StageCleanName(nb); SaveAllSettings(); }
          Tip("Optional. Shown in the lists and in the prompt. Empty = the name from the mod's list."); }
        { const std::string cur = StageChosenTitle(&e, e.chosen == -1 || (e.chosen > 0 && e.look[e.chosen - 1].used) ? e.chosen : 0); ImGui::SetNextItemWidth(ImGui::GetFontSize() * 22.0f);
          if (ImGui::BeginCombo("When I pick this stage myself, use##stlchosen", cur.c_str())) {
              if (ImGui::Selectable("Native stage", e.chosen == 0)) { e.chosen = 0; SaveAllSettings(); }
              for (int k = 0; k < 10; ++k) if (e.look[k].used && ImGui::Selectable(StageLookTitle(e, k).c_str(), e.chosen == k + 1)) { e.chosen = k + 1; SaveAllSettings(); }
              if (ImGui::Selectable("Random (native or any look)", e.chosen == -1)) { e.chosen = -1; SaveAllSettings(); }
              ImGui::EndCombo();
          }
          Tip("Used when you choose this stage yourself on the stage select screen (also the warm-up that comes back after an online match). Random = the native look or any look, each with the same chance."); }
        if (OvRSlider("Chance that a random pick uses a look##stlchance", &e.chance, 0, 100, 50, "%d%%")) SaveAllSettings();
        Tip("When the game picks the stage (quick match, ranked, rematch, or the '?' tile): the chance that one of the looks 'may be picked at random' is used. 50% = every second time. 0% = never.");
        ImGui::Spacing();
        int shown = 0;
        for (int k = 0; k < 10; ++k) {
            if (!e.look[k].used) continue; ++shown;
            ImGui::PushID(k);
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(ImGui::GetStyle().FramePadding.x, 1.0f));
            const std::string t = StageLookTitle(e, k) + (stgCurStage == stgEditStage && stgCurLook == k + 1 ? "   (showing now)" : "") + "   (click to open and edit)###stlnode";
            const bool open = ImGui::CollapsingHeader(t.c_str());
            ImGui::PopStyleVar();
            if (open) { StageEditLook(e, stgEditStage, k); ImGui::Spacing(); }
            ImGui::PopID();
        }
        if (!shown) ImGui::TextDisabled("This stage has no looks yet.");
        if (shown < 10) {
            if (ImGui::Button("Add a look##stladd")) for (int k = 0; k < 10; ++k) if (!e.look[k].used) { e.look[k] = StageLookCfg(); StageDefaultLook(e.look[k], k); SaveAllSettings(); break; }
            Tip("Adds a look to this stage (up to 10). It starts with the stage's own colours; move the sliders to change it.");
        }
    }
    if (ImGui::CollapsingHeader("NEW STAGES AND SCAN")) {
        ImGui::PushTextWrapPos(ImGui::GetFontSize() * 44.0f);
        ImGui::TextWrapped("If the game gets an update with new stages, they appear here by themselves: every stage you highlight on the stage select screen, or play, that is not in the mod's name list is listed as 'New stage N (unnamed)'. You can name it in MY STAGES AND LOOKS.");
        ImGui::PopTextWrapPos();
        const bool scanning = now < stgScanUntil;
        if (ImGui::Button(scanning ? "Stop scanning##stlscan" : "Scan the stage select screen for new stages (90 s)##stlscan")) { stgScanUntil = scanning ? 0 : now + 90000; stgScanHit.clear(); }
        Tip("Starts the stage watcher for 90 seconds even when the master switch is off. Open the stage select screen and move the cursor over every tile, including the new ones. Every number it sees is listed below; numbers that are not in the name list are new stages.");
        if (scanning) ImGui::TextDisabled("Scanning: %d more seconds. Move over every tile on the stage select screen.", static_cast<int>((stgScanUntil - now) / 1000));
        if (!stgScanHit.empty()) { int nw = 0; for (int sel : stgScanHit) if (!StageSelNameOf(sel)) ++nw;
            ImGui::TextDisabled("Found %d stage numbers, %d not in the name list:", static_cast<int>(stgScanHit.size()), nw);
            for (int sel : stgScanHit) if (!StageSelNameOf(sel)) ImGui::BulletText("New stage %d", sel); }
        { int ng = 0; for (const auto& kv : s.how) (void)kv, ++ng; ImGui::TextDisabled("Stages named from the game's own object names: %d", ng);
          if (ng > 0) { for (const auto& [sel, h] : s.how) ImGui::BulletText("%s = loaded stage %d (named from the game)", StageNameOf(StageKeyOfSel(sel)).c_str(), s.learned.count(sel) ? s.learned.at(sel) : 0);
            if (ImGui::SmallButton("Forget the names found automatically##stlforgethow")) { for (const auto& kv : s.how) s.learned.erase(kv.first); s.how.clear(); SaveAllSettings(); }
            Tip("Removes only the links the mod made by itself from the game's object names. Links you made by hand or by picking a stage are kept."); } }
        { std::vector<int> nu; for (int k : StageListKeys()) { const int sel = StageSelOfKey(k); if (sel >= 0 && !StageSelNameOf(sel)) nu.push_back(k); else if (k >= 1000 && k < 100000) nu.push_back(k); }
          ImGui::TextDisabled("Stages the mod found that are not in its name list: %d", static_cast<int>(nu.size()));
          for (int k : nu) { ImGui::PushID(k); ImGui::BulletText("%s", StageNameOf(k).c_str()); ImGui::SameLine(); if (ImGui::SmallButton("Edit##stlnu")) stgEditStage = k; ImGui::PopID(); } }
    }
    if (ImGui::CollapsingHeader("STAGE NUMBERS THE MOD HAS LEARNED")) {
        ImGui::TextDisabled("Each time you pick a stage yourself, the mod links the stage select number to the stage that loaded.");
        if (s.learned.empty()) ImGui::TextDisabled("Nothing learned yet.");
        for (const auto& [sel, st] : s.learned) ImGui::BulletText("stage select number %d (%s) = loaded stage %d", sel, StageNameOf(StageKeyOfSel(sel)).c_str(), st);
        if (ImGui::SmallButton("Forget what was learned##stlforget")) { s.learned.clear(); s.how.clear(); s.seen.clear(); SaveAllSettings(); }
        Tip("Empties this list and the 'seen' marks. Your looks are not touched.");
    }
    const bool logOpen = ImGui::CollapsingHeader("LOG"); LwBarDot("LOG");
    if (logOpen) {
        DrawGfxLogBox(3, "Save a log file of the engine part (also covers the stages)",
            "ON: the stage lines are written to t8engine.log together with the engine part: the level changes, the stage that was found, the stage select numbers it learned, which look was picked and why, and how many lights and fog parts were found. OFF: no file. It is the same switch as on the FPS & ENGINE tab and in the diagnostics.",
            "Use it for one test and send the file if a look does not show.");
    }
    ImGui::Spacing();
    EngDrawStageResearch();   // the old test tool, moved here from FPS & ENGINE
    ImGui::Spacing();
    if (GfxResetButton("Reset the stage settings##stlreset", "Switch, where, prompt, panel and positions back to their defaults. Your looks, learned stage numbers, keys and controller buttons are kept.")) {
        StageApply(0, 0, "reset"); stgCurStage = 0;
        const int k1 = s.key, k2 = s.keyNative, k3 = s.keyRandom, k4 = s.keyOn; const unsigned p1 = s.padNext, p2 = s.padNative, p3 = s.padRandom, p4 = s.padOn; auto st = std::move(s.stages); auto lr = std::move(s.learned); auto se = std::move(s.seen);
        s = StageCfg(); s.key = k1; s.keyNative = k2; s.keyRandom = k3; s.padNext = p1; s.padNative = p2; s.padRandom = p3; s.keyOn = k4; s.padOn = p4; s.stages = std::move(st); s.learned = std::move(lr); s.seen = std::move(se); SaveAllSettings();
    }
    if (!stgDeleteArmed) { if (ImGui::Button("Delete all my looks...##stldelall")) stgDeleteArmed = true; Tip("Deletes every look you made, the stage names you typed and what was learned. Asks once more."); }
    else {
        ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.3f, 1.0f), "Really delete every look and stage name?");
        if (ImGui::Button("Yes, delete##stldely")) { StageApply(0, 0, "all deleted"); stgCurStage = 0; s.stages.clear(); s.modNames.clear(); s.modLabel.clear(); s.modSel.clear(); s.learned.clear(); s.how.clear(); s.seen.clear(); SaveAllSettings(); stgDeleteArmed = false; }
        ImGui::SameLine(); if (ImGui::Button("Cancel##stldeln")) stgDeleteArmed = false;
    }
}
