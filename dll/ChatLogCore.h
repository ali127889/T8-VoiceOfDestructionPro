// ChatLogCore.h - TEXT CHAT: the word filter and the saved chat log (no drawing here; the tabs are in ChatLogUI.h).
// Included from ExtrasUI.h inside namespace menu, so it includes nothing itself.
//
// Speed rules (nothing here may stall the game's frame):
//  * every message is kept in memory first; a file is only written by a helper thread (one queue for writes and deletes, so their order is kept)
//  * a person's file is written about 6 s after the last message (end of a match, the warm-up, a pause in the talk), or at the latest 45 s after the last write; at game exit everything is written once
//  * the files are read once, by a helper thread, never on the game's frame
//  * one file per person, so adding a message to a person you met before only rewrites that one small file
//  * the on-screen chat and the log never touch the disk on the game's frame; the log file for diagnostics holds counts only, never names or message text
static std::wstring HistDir(); static bool IsFriend(uint64_t id);   // defined further down (the people list)
inline gfx::LogCh logChat{L"t8chatlog.log", "TEXT CHAT LOG", "Text chat log"};
inline gfx::LogCh logChatErr{L"t8chat_errors.log", "TEXT CHAT ERRORS", "Text chat problems (saving, reading, export, import). Never holds names or messages."};   // always written when something goes wrong, whatever the diagnostics tickbox says

// ---------------------------------------------------------------- the word filter
// Built-in list: ROT13 so the source file itself is not a list of insults. Whole words only (unless "inside words" is ticked); the user's own list and allow list are added to / taken from it.
static const char* const kCfBuiltin13 = "shpx shpxre shpxref shpxvat shpxrq zbgureshpxre fuvg fuvggl fuvgr ohyyfuvg ovgpu ovgpurf onfgneq nffubyr nefrubyr nff qvpx qvpxurnq pbpx phag cvff cvffrq chffl fyhg juber jnaxre gjng obyybpxf cevpx qbhpur qbhpuront qhzonff wnpxnff phz wvmm gvgf avttre avttn avttnf snttbg snt sntf ergneq ergneqrq xvxr puvax fcvp genaal pbba tbbx cnxv jrgonpx";
static std::string CfRot13(const std::string& s) { std::string o = s; for (char& c : o) { if (c >= 'a' && c <= 'z') c = static_cast<char>('a' + (c - 'a' + 13) % 26); else if (c >= 'A' && c <= 'Z') c = static_cast<char>('A' + (c - 'A' + 13) % 26); } return o; }
static bool CfTokCh(unsigned char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '@' || c == '$' || c == '*' || c == '!'; }
static char CfLeet(char c, bool tricks) {   // lower case; with "tricks" also 0 1 3 4 5 7 @ $ ! read as letters
    if (c >= 'A' && c <= 'Z') return static_cast<char>(c - 'A' + 'a');
    if (!tricks) return c;
    switch (c) { case '0': return 'o'; case '1': return 'i'; case '3': return 'e'; case '4': return 'a'; case '5': return 's'; case '7': return 't'; case '@': return 'a'; case '$': return 's'; case '!': return 'i'; default: return c; }
}
static std::string CfCollapse(const std::string& s) { std::string o; for (char c : s) if (o.empty() || o.back() != c) o += c; return o; }
struct CfSets { std::set<std::string> exact, collapsed, allow; std::vector<std::string> inside; std::string key; bool tricks = true, inside_on = false; };
static CfSets cfSets;
static void CfAddWords(const std::string& list, char sep, std::set<std::string>* exact, std::set<std::string>* collapsed, std::vector<std::string>* inside, bool tricks) {
    std::string cur; const auto flush = [&] {
        while (!cur.empty() && cur.back() == ' ') cur.pop_back(); size_t a0 = 0; while (a0 < cur.size() && cur[a0] == ' ') ++a0; cur.erase(0, a0);
        const bool phrase = cur.find(' ') != std::string::npos;   // one WORD per line: a phrase with spaces can never match a single word, so it is ignored
        std::string w; if (!phrase) for (char c : cur) w += CfLeet(c, false);
        cur.clear(); if (w.size() < 2 || w.size() > 32) return;
        if (exact) exact->insert(w);
        if (collapsed && w.size() >= 4) collapsed->insert(CfCollapse(w));   // short words only match exactly ("ass" must never become "as")
        if (inside && w.size() >= 4) inside->push_back(w);
        (void)tricks;
    };
    for (char c : list) { if (c == sep || c == '\n' || c == '\r' || c == ',' || c == '|') flush(); else cur += c; }
    flush();
}
static void CfRebuild() {
    const std::string key = std::string(Ex.cfBuiltin ? "1" : "0") + (Ex.cfTricks ? "1" : "0") + (Ex.cfInside ? "1" : "0") + "#" + Ex.cfCustom + "#" + Ex.cfAllow;
    if (key == cfSets.key) return;
    CfSets n; n.key = key; n.tricks = Ex.cfTricks; n.inside_on = Ex.cfInside;
    if (Ex.cfBuiltin) CfAddWords(CfRot13(kCfBuiltin13), ' ', &n.exact, &n.collapsed, &n.inside, n.tricks);
    CfAddWords(Ex.cfCustom, '|', &n.exact, &n.collapsed, &n.inside, n.tricks);
    CfAddWords(Ex.cfAllow, '|', &n.allow, nullptr, nullptr, n.tricks);
    cfSets = std::move(n);
}
static bool CfWordHit(const std::string& norm) {   // norm: lower case, tricks already applied
    if (norm.size() < 2) return false;
    if (cfSets.allow.count(norm)) return false;
    static const char* const suf[] = {"", "s", "es", "ed", "er", "ers", "ing", "y", "ier"};
    for (const char* sf : suf) {
        const size_t sl = std::strlen(sf); if (norm.size() < sl + 3 && sl) continue; if (norm.size() <= sl) continue;
        if (sl && norm.compare(norm.size() - sl, sl, sf) != 0) continue;
        const std::string stem = norm.substr(0, norm.size() - sl);
        if (cfSets.allow.count(stem)) return false;
        if (cfSets.exact.count(stem)) return true;
        if (cfSets.tricks && stem.size() >= 4 && cfSets.collapsed.count(CfCollapse(stem))) return true;
    }
    if (cfSets.inside_on && norm.size() >= 4) for (const auto& w : cfSets.inside) if (norm.find(w) != std::string::npos) return true;
    return false;
}
static bool CfBad(const std::string& tok) {
    bool letters = false; int stars = 0; for (char c : tok) { if (c == '*') ++stars; else if (std::isalnum(static_cast<unsigned char>(c))) letters = true; }
    if (!letters && !cfSets.tricks) return false;
    std::string norm; for (char c : tok) norm += CfLeet(c, cfSets.tricks);
    if (stars == 0) return CfWordHit(norm);
    if (!cfSets.tricks || stars > 2) return false;   // f*ck, sh*t: the star may stand for any vowel
    static const char vow[] = "aeiouy"; std::string t = norm; size_t p1 = t.find('*'), p2 = t.find('*', p1 + 1);
    for (char a : vow) { t[p1] = a; if (p2 == std::string::npos) { if (CfWordHit(t)) return true; } else for (char b : vow) { t[p2] = b; if (CfWordHit(t)) return true; } }
    return false;
}
static std::string CfMask(const std::string& tok, int style) {
    if (style == 1) return "[filtered]";
    if (style == 3) return "****";
    if (style == 2 && tok.size() > 1) return tok.substr(0, 1) + std::string(tok.size() - 1, '*');
    return std::string(tok.size(), '*');
}
// Is the filter in force right now? (its own switch, or "also while streamer mode is on")
static bool CfActive() { return Ex.cfOn || (Ex.cfStreamer == 1 && Ex.streamer); }
// Per-player choices (right-click menu): mode 0 = follow my settings, 1 = always filter this player, 2 = never filter this player; style -1 = follow my settings, 0-3 = this player's own replacement style.
struct CfPl { int mode = 0, style = -1; };
static std::vector<std::pair<uint64_t, CfPl>> cfPlList; static std::string cfPlSrc; static unsigned cfPlVer = 1;   // cfPlVer changes with every choice (the log view rebuilds itself)
static void CfPlSync() {
    if (cfPlSrc == Ex.cfPlayers) return;
    cfPlSrc = Ex.cfPlayers; cfPlList.clear(); ++cfPlVer;
    size_t i = 0; const std::string& s = cfPlSrc;
    while (i < s.size() && cfPlList.size() < 200) {
        size_t e = s.find(';', i); if (e == std::string::npos) e = s.size();
        unsigned long long id = 0; int mode = 0, style = -1;
        { const std::string part = s.substr(i, e - i); char* q = nullptr; id = std::strtoull(part.c_str(), &q, 10);   // "id:mode:style" (no sscanf: the Windows build treats it as an error)
          if (q && *q == ':') { mode = static_cast<int>(std::strtol(q + 1, &q, 10)); if (q && *q == ':') { style = static_cast<int>(std::strtol(q + 1, &q, 10)); if (id && mode >= 0 && mode <= 2 && style >= -1 && style <= 3) cfPlList.push_back({id, CfPl{mode, style}}); } } }
        i = e + 1;
    }
}
static CfPl CfPlayerGet(uint64_t id) { if (id <= 2) return CfPl{}; CfPlSync(); for (const auto& p : cfPlList) if (p.first == id) return p.second; return CfPl{}; }
static void CfPlayerSet(uint64_t id, int mode, int style) {   // the caller saves the settings
    if (id <= 2) return; CfPlSync();
    for (size_t k = 0; k < cfPlList.size(); ++k) if (cfPlList[k].first == id) { cfPlList.erase(cfPlList.begin() + k); break; }
    if (mode != 0 || style >= 0) { if (cfPlList.size() >= 200) cfPlList.erase(cfPlList.begin()); cfPlList.push_back({id, CfPl{mode, style}}); }
    std::string out; for (const auto& p : cfPlList) out += std::to_string(p.first) + ":" + std::to_string(p.second.mode) + ":" + std::to_string(p.second.style) + ";";
    Ex.cfPlayers = out; cfPlSrc = out; ++cfPlVer;
}
static int CfPlayerCount() { CfPlSync(); return static_cast<int>(cfPlList.size()); }
static std::string CfApplyAlways(const std::string& in, int style = -1) {   // the filter itself (used by the test box too)
    CfRebuild(); if (cfSets.exact.empty() && cfSets.inside.empty()) return in;
    std::string out; out.reserve(in.size() + 8); const size_t n = in.size(); size_t i = 0;
    while (i < n) {
        if (!CfTokCh(static_cast<unsigned char>(in[i]))) { out += in[i++]; continue; }
        size_t j = i; while (j < n && CfTokCh(static_cast<unsigned char>(in[j]))) ++j;
        size_t a = i, b = j; while (a < b && in[a] == '!') ++a; while (b > a && in[b - 1] == '!') --b;   // "shit!!" : the marks after the word are not part of it
        out.append(in, i, a - i);
        const std::string tok = in.substr(a, b - a);
        if (!tok.empty() && tok.size() <= 40 && CfBad(tok)) out += CfMask(tok, style >= 0 ? style : Ex.cfStyle); else out += tok;
        out.append(in, b, j - b); i = j;
    }
    return out;
}
static std::string ChatFilter(const std::string& s, bool wanted) { return (wanted && CfActive()) ? CfApplyAlways(s) : s; }
// The same for a message from one player: that player's own choice (right-click menu) wins over the general settings.
static std::string ChatFilterFor(uint64_t id, const std::string& s, bool wanted) {
    const CfPl p = CfPlayerGet(id);
    if (p.mode == 2) return s;
    if (p.mode == 1) return CfApplyAlways(s, p.style);
    return (wanted && CfActive()) ? CfApplyAlways(s, p.style) : s;
}

// ---------------------------------------------------------------- the saved chat log
static const char* const kClNoSave = "[[no-save]]";   // saved in place of the text of a message whose sender asked not to be saved
struct ClMsg { long long t = 0; bool mine = false; std::string text; int words = 0; uint64_t sid = 0; std::string from; };   // sid / from: who said it, only used in the shared Lobby chat (id 1)
struct ClPerson { uint64_t id = 0; std::string name; long long first = 0, last = 0; std::vector<ClMsg> msgs; long long words = 0; bool dirty = false; };
struct ClOp { int kind = 0; std::wstring path; std::string data; };   // 0 write, 1 delete one file, 2 delete every .t8chat file in the folder (path = folder)
static std::mutex clMx; static std::map<uint64_t, ClPerson> clMap; static std::atomic<bool> clLoaded{false}, clLoadStarted{false}; static std::atomic<unsigned> clVer{1};
static bool clAnyDirty = false; static uint64_t clLastMsgAt = 0, clLastFlush = 0; static long long clAdded = 0, clSavedFiles = 0;
static std::mutex clQMx; static std::condition_variable clQCv, clQDone; static std::deque<ClOp> clQ; static bool clWorkerOn = false, clBusy = false;
static std::wstring ClDefaultDir() { const std::wstring d = HistDir(); return d.empty() ? std::wstring() : d + L"\\chatlogs"; }
static std::wstring ClDir() { return Ex.clDir.empty() ? ClDefaultDir() : WidenUtf8(Ex.clDir); }   // the folder the user chose, or the default one
// problems are noted from any thread (a count, the last one, and a short queue); the main thread writes them to t8chat_errors.log (see ClTick)
static std::mutex clErrMx; static std::deque<std::string> clErrQ; static std::string clErrLast; static std::atomic<int> clErrCount{0};
static void ClErr(const std::string& msg) { std::lock_guard<std::mutex> lk(clErrMx); ++clErrCount; clErrLast = msg; if (clErrQ.size() < 30) clErrQ.push_back(msg); BbAdd("text chat problem: %.120s", msg.c_str()); }
static std::string ClErrLast() { std::lock_guard<std::mutex> lk(clErrMx); return clErrLast; }
static void ClDrainErrors() { std::deque<std::string> q; { std::lock_guard<std::mutex> lk(clErrMx); if (clErrQ.empty()) return; q.swap(clErrQ); } gfx::LogSet(logChatErr, true, SettingsDir().wstring()); for (const auto& m : q) gfx::LogLine(logChatErr, "%s", m.c_str()); }
static std::mutex clIoMx; static std::string clIoStatus; static std::atomic<bool> clIoBusy{false};
static void ClIoSay(const std::string& s) { std::lock_guard<std::mutex> lk(clIoMx); clIoStatus = s; }
static std::string ClIoGet() { std::lock_guard<std::mutex> lk(clIoMx); return clIoStatus; }
static long long clLastSavedUnix = 0;   // when the last save was started (unix time)
static std::atomic<bool> clForce{false}, clReloadDirty{false}, clEnforcePending{false};   // clEnforcePending: the players limit is applied on the main thread (it looks at the friends list) static long long clLastSavedUnix = 0;   // clForce: the "Save now" button
static std::wstring ClFile(uint64_t id) { return ClDir() + L"\\" + std::to_wstring(id) + L".t8chat"; }
static void ClLog(const char* fmt, long long a = 0, long long b = 0) { if (Ex.clDiag && logChat.on.load()) gfx::LogLine(logChat, fmt, a, b); }
static void ClWorker() {
    for (;;) {
        ClOp op;
        { std::unique_lock<std::mutex> lk(clQMx); clBusy = false; clQDone.notify_all(); clQCv.wait(lk, [] { return !clQ.empty(); }); op = std::move(clQ.front()); clQ.pop_front(); clBusy = true; }
        std::error_code ec;
        if (op.kind == 0) {
            std::filesystem::create_directories(std::filesystem::path(op.path).parent_path(), ec);
            if (ec) { ClErr("cannot create the chat folder (error " + std::to_string(ec.value()) + ")"); continue; }
            const std::wstring tmp = op.path + L".tmp";
            { std::ofstream f(std::filesystem::path(tmp), std::ios::binary | std::ios::trunc); if (!f) { ClErr("cannot write a chat file (the folder may be read-only, missing or blocked)"); continue; }
              f.write(op.data.data(), static_cast<std::streamsize>(op.data.size())); f.flush(); if (!f) { f.close(); std::filesystem::remove(tmp, ec); ClErr("writing a chat file failed (is the disk full?)"); continue; } }
            if (!MoveFileExW(tmp.c_str(), op.path.c_str(), MOVEFILE_REPLACE_EXISTING)) { const unsigned long err = GetLastError(); std::filesystem::remove(tmp, ec); ClErr("cannot replace a chat file (it may be in use), Windows error " + std::to_string(err)); }
        } else if (op.kind == 1) std::filesystem::remove(std::filesystem::path(op.path), ec);
        else if (op.kind == 2) {
            std::vector<std::filesystem::path> del;
            for (std::filesystem::directory_iterator it(std::filesystem::path(op.path), std::filesystem::directory_options::skip_permission_denied, ec), end; !ec && it != end; it.increment(ec)) { std::error_code e2; if (it->is_regular_file(e2) && it->path().extension() == L".t8chat") del.push_back(it->path()); }
            for (const auto& p : del) { std::error_code e3; std::filesystem::remove(p, e3); }
        }
    }
}
static void ClEnqueue(ClOp op) {
    { std::lock_guard<std::mutex> lk(clQMx); clQ.push_back(std::move(op)); if (!clWorkerOn) { clWorkerOn = true; std::thread(ClWorker).detach(); } }
    clQCv.notify_one();
}
static bool ClQueueIdle() { std::lock_guard<std::mutex> lk(clQMx); return clQ.empty() && !clBusy; }
static std::string ClClean(std::string s, size_t cap) { for (char& c : s) if (c == '\t' || c == '\r' || c == '\n' || static_cast<unsigned char>(c) < 32) c = ' '; if (s.size() > cap) { size_t k = cap; while (k > 0 && (static_cast<unsigned char>(s[k]) & 0xC0) == 0x80) --k; s.resize(k); } return s; }
static int ClCountWords(const std::string& s) { int n = 0; bool in = false; for (char c : s) { const bool sp = c == ' '; if (!sp && !in) ++n; in = !sp; } return n; }
static std::string ClBuild(const ClPerson& p) {
    const bool v2 = p.id == 1;   // the shared Lobby chat also keeps who said each message
    std::string o = std::string(v2 ? "T8CHAT2" : "T8CHAT1") + "\nname\t" + ClClean(p.name, 80) + "\n"; o.reserve(o.size() + p.msgs.size() * 64);
    for (const auto& m : p.msgs) { o += std::to_string(m.t); o += m.mine ? "\tM\t" : "\tO\t"; if (v2) { o += std::to_string(m.sid); o += '\t'; o += ClClean(m.from, 80); o += '\t'; } o += m.text; o += '\n'; }
    return o;
}
static bool ClParse(const std::string& data, uint64_t id, ClPerson& p) {
    p = ClPerson{}; p.id = id; size_t pos = 0; bool head = false, v2 = false;
    while (pos < data.size()) {
        size_t e = data.find('\n', pos); if (e == std::string::npos) e = data.size();
        std::string line = data.substr(pos, e - pos); pos = e + 1; if (!line.empty() && line.back() == '\r') line.pop_back();
        if (!head) { if (line != "T8CHAT1" && line != "T8CHAT2") return false; head = true; v2 = line == "T8CHAT2"; continue; }
        if (line.rfind("name\t", 0) == 0) { p.name = line.substr(5); continue; }
        const size_t t1 = line.find('\t'); if (t1 == std::string::npos || t1 + 2 >= line.size() || line[t1 + 2] != '\t') continue;
        ClMsg m; m.t = std::atoll(line.c_str()); m.mine = line[t1 + 1] == 'M';
        if (v2) { const size_t a = t1 + 3, b = line.find('\t', a); if (b == std::string::npos) continue; const size_t c = line.find('\t', b + 1); if (c == std::string::npos) continue; m.sid = std::strtoull(line.substr(a, b - a).c_str(), nullptr, 10); m.from = line.substr(b + 1, c - b - 1); m.text = line.substr(c + 1); }
        else m.text = line.substr(t1 + 3);
        m.words = ClCountWords(m.text);
        p.words += m.words; p.msgs.push_back(std::move(m));
    }
    if (!head) return false;
    if (!p.msgs.empty()) { p.first = p.msgs.front().t; p.last = p.msgs.back().t; }
    return true;
}
static void ClTrimWords(ClPerson& p); static void ClDropOldest(size_t keep, uint64_t except);
static std::string ClMsgKey(const ClMsg& m) { return std::to_string(m.t) + (m.mine ? "M" : "O") + std::to_string(m.sid) + "|" + m.text; }
// Adds one saved chat to what is in memory. The same message (same time, side and text) is never added twice, so loading a folder again,
// importing a backup twice or switching folders cannot double anything. Called from helper threads (clMx is taken here).
static void ClMergeOne(ClPerson&& p, bool markDirty, long long& newMsgs) {
    std::lock_guard<std::mutex> lk(clMx);
    auto it = clMap.find(p.id);
    if (it == clMap.end()) { newMsgs += static_cast<long long>(p.msgs.size()); if (markDirty) { p.dirty = true; clAnyDirty = true; } ClTrimWords(p); clMap.emplace(p.id, std::move(p)); return; }
    ClPerson& cur = it->second; std::set<std::string> have; for (const auto& m : cur.msgs) have.insert(ClMsgKey(m));
    std::vector<ClMsg> add; for (auto& m : p.msgs) if (have.insert(ClMsgKey(m)).second) add.push_back(std::move(m));
    if (cur.name.empty() && !p.name.empty()) cur.name = p.name;
    if (add.empty()) { if (markDirty) { cur.dirty = true; clAnyDirty = true; } return; }
    newMsgs += static_cast<long long>(add.size());
    cur.msgs.insert(cur.msgs.end(), std::make_move_iterator(add.begin()), std::make_move_iterator(add.end()));
    std::stable_sort(cur.msgs.begin(), cur.msgs.end(), [](const ClMsg& x, const ClMsg& y) { return x.t < y.t; });
    cur.words = 0; for (const auto& m : cur.msgs) cur.words += m.words;
    if (!cur.msgs.empty()) { cur.first = cur.msgs.front().t; cur.last = cur.msgs.back().t; }
    ClTrimWords(cur); cur.dirty = true; clAnyDirty = true;
}
static int ClEnforceMax() { std::lock_guard<std::mutex> lk(clMx); const int before = static_cast<int>(clMap.size()); if (!Ex.clNoLimit && before > Ex.clMax) ClDropOldest(static_cast<size_t>(Ex.clMax), 0); clVer.fetch_add(1); return before - static_cast<int>(clMap.size()); }
static void ClLoadThread(std::wstring dir) {   // reads every saved chat once, away from the game's frame
    std::vector<ClPerson> got; std::error_code ec; int big = 0, bad = 0;
    for (std::filesystem::directory_iterator it(std::filesystem::path(dir), std::filesystem::directory_options::skip_permission_denied, ec), end; !ec && it != end; it.increment(ec)) {
        std::error_code e2; if (!it->is_regular_file(e2) || it->path().extension() != L".t8chat") continue;
        const uint64_t id = std::strtoull(it->path().stem().string().c_str(), nullptr, 10); if (!id) continue;
        const auto sz = it->file_size(e2); if (e2) continue; if (sz > 8ull * 1048576) { ++big; continue; }
        std::ifstream f(it->path(), std::ios::binary); if (!f) { ++bad; continue; } std::string data(static_cast<size_t>(sz), '\0'); f.read(data.data(), static_cast<std::streamsize>(sz)); data.resize(static_cast<size_t>(f.gcount()));
        ClPerson p; if (ClParse(data, id, p)) { if (!p.msgs.empty()) got.push_back(std::move(p)); } else ++bad;
    }
    if (big) ClErr(std::to_string(big) + " saved chat file(s) are bigger than 8 MB and were not read");
    if (bad) ClErr(std::to_string(bad) + " saved chat file(s) could not be read (damaged or blocked) and were skipped");
    long long newMsgs = 0; const bool dirty = clReloadDirty.exchange(false);   // dirty = a new folder was chosen: everything is written there again
    for (auto& p : got) ClMergeOne(std::move(p), dirty, newMsgs);
    clEnforcePending = true;
    clLoaded = true; ClLog("loaded %lld saved chat file(s)", static_cast<long long>(got.size()));
}
static void ClEnsureLoaded() {
    if (clLoadStarted.exchange(true)) return;
    const std::wstring dir = ClDir(); if (dir.empty()) { clLoaded = true; return; }
    std::thread(ClLoadThread, dir).detach();
}
static void ClTrimWords(ClPerson& p) {   // oldest messages go first; the newest message always stays
    size_t cut = 0; long long w = p.words;
    if (Ex.clWords > 0) while (w > Ex.clWords && cut + 1 < p.msgs.size()) { w -= p.msgs[cut].words; ++cut; }
    while (p.msgs.size() - cut > 20000 && cut + 1 < p.msgs.size()) { w -= p.msgs[cut].words; ++cut; }   // even with "No limit" one chat file stays below a few MB
    if (cut) { p.msgs.erase(p.msgs.begin(), p.msgs.begin() + static_cast<std::ptrdiff_t>(cut)); p.words = w; if (!p.msgs.empty()) p.first = p.msgs.front().t; }
}
static void ClDropOldest(size_t keep, uint64_t except) {   // remove the oldest NON-friend players until only 'keep' remain (called with clMx held)
    while (clMap.size() > keep) {
        uint64_t victim = 0; long long best = (std::numeric_limits<long long>::max)();
        for (const auto& [id, p] : clMap) if (id != except && !IsFriend(id) && p.last < best) { best = p.last; victim = id; }
        if (!victim) break;   // only friends left: they are never removed
        clMap.erase(victim); ClOp op; op.kind = 1; op.path = ClFile(victim); ClEnqueue(std::move(op));
    }
}
static void ClAdd(uint64_t id, const std::string& name, bool mine, const std::string& text, long long unixT, uint64_t sid = 0, const std::string& from = std::string()) {
    if (!Ex.clOn || text.empty()) return; if (id == 2 && !Ex.clSelf) return;   // "Save what I type when nobody is connected" is off
    if (!id) id = 2;   // 1 = the shared Lobby chat (everybody's messages in a lobby with other players); 2 = me talking to myself (nobody connected)
    ClEnsureLoaded();
    const std::string clean = ClClean(text, 400); if (clean.empty()) return;
    std::lock_guard<std::mutex> lk(clMx);
    const bool fresh = clMap.find(id) == clMap.end();
    ClPerson& p = clMap[id]; if (fresh) { p.id = id; p.first = unixT; }
    const std::string nm = ClClean(name, 80); if (!nm.empty() && nm != "Opponent") p.name = nm;
    ClMsg m; m.t = unixT; m.mine = mine; m.text = clean; m.words = clean == kClNoSave ? 0 : ClCountWords(clean); m.sid = sid; m.from = ClClean(from, 80);
    p.words += m.words; p.msgs.push_back(std::move(m)); p.last = unixT; p.dirty = true; ClTrimWords(p);
    clAnyDirty = true; clLastMsgAt = GetTickCount64(); ++clAdded; clVer.fetch_add(1);
    if (fresh && !Ex.clNoLimit && static_cast<int>(clMap.size()) > Ex.clMax) ClDropOldest(static_cast<size_t>(Ex.clMax), id);   // normal growth: one new person pushes the oldest non-friend out
}
static bool ClFlushNow() {   // writes the chats that changed (builds the text here, the helper thread writes it). At most 6 chats per call, so a big batch (new folder, import) is spread over several frames. true = nothing is left waiting
    if (!clLoaded.load()) return false;
    std::vector<ClOp> ops; bool more = false;
    { std::lock_guard<std::mutex> lk(clMx); if (!clAnyDirty) return true;
      for (auto& [id, p] : clMap) if (p.dirty) { if (ops.size() >= 6) { more = true; break; } p.dirty = false; ClOp op; op.kind = 0; op.path = ClFile(id); op.data = ClBuild(p); ops.push_back(std::move(op)); }
      if (!more) clAnyDirty = false; }
    for (auto& op : ops) ClEnqueue(std::move(op));
    if (!ops.empty()) { clSavedFiles += static_cast<long long>(ops.size()); clLastSavedUnix = static_cast<long long>(std::time(nullptr)); ClLog("saved %lld chat file(s)", static_cast<long long>(ops.size())); }
    if (!more) clLastFlush = GetTickCount64();
    return !more;
}
static void ClTick(uint64_t now) {   // every frame: a few compares unless something is waiting to be saved
    { static int lastDiag = -1; if (lastDiag != (Ex.clDiag ? 1 : 0)) { lastDiag = Ex.clDiag ? 1 : 0; gfx::LogSet(logChat, Ex.clDiag, Ex.clDiag ? SettingsDir().wstring() : std::wstring()); } }   // the diagnostics log (counts only)
    { static int seen = 0; const int c = clErrCount.load(); if (c != seen) { seen = c; ClDrainErrors(); } }   // problems found by the helper threads go to t8chat_errors.log from here
    if (Ex.clOn && !clLoadStarted.load()) ClEnsureLoaded();
    if (clLoaded.load() && clEnforcePending.exchange(false)) { const int d = ClEnforceMax(); if (d > 0) { const std::string cur = ClIoGet(); ClIoSay((cur.empty() ? std::string() : cur + " ") + "Your limit of " + std::to_string(Ex.clMax) + " players removed the oldest " + std::to_string(d) + " (friends are never removed)."); } }
    if (!clAnyDirty) { if (clForce.exchange(false)) clLastSavedUnix = static_cast<long long>(std::time(nullptr)); return; }
    if (clForce.load() || (clLastMsgAt && now - clLastMsgAt > 6000) || now - clLastFlush > 45000) { const bool done = ClFlushNow(); if (done) clForce = false; }
}
static void ChatLogFlushNow() {   // game exit / unload: write what is left and wait (at most 3 s) for the helper thread
    if (clLoaded.load()) for (int i = 0; i < 5000 && !ClFlushNow(); ++i) {}
    const uint64_t t0 = GetTickCount64(); while (!ClQueueIdle() && GetTickCount64() - t0 < 3000) Sleep(20);
}
static void ClDeletePerson(uint64_t id) {
    { std::lock_guard<std::mutex> lk(clMx); if (!clMap.erase(id)) return; clVer.fetch_add(1); }
    ClOp op; op.kind = 1; op.path = ClFile(id); ClEnqueue(std::move(op)); ClLog("deleted one player's chat");
}
static void ClAfterEdit(ClPerson& p, uint64_t id) {   // (clMx held) a chat that lost messages: saved again, or its file removed when it is empty
    if (p.msgs.empty()) { clMap.erase(id); ClOp op; op.kind = 1; op.path = ClFile(id); ClEnqueue(std::move(op)); }
    else { p.first = p.msgs.front().t; p.last = p.msgs.back().t; p.dirty = true; clAnyDirty = true; }
    clVer.fetch_add(1);
}
static void ClDeleteMessage(uint64_t id, long long t, bool mine, const std::string& text) {   // one message (mine or theirs)
    std::lock_guard<std::mutex> lk(clMx); auto it = clMap.find(id); if (it == clMap.end()) return; ClPerson& p = it->second;
    for (size_t i = p.msgs.size(); i-- > 0;) if (p.msgs[i].t == t && p.msgs[i].mine == mine && p.msgs[i].text == text) { p.words -= p.msgs[i].words; p.msgs.erase(p.msgs.begin() + static_cast<std::ptrdiff_t>(i)); ClAfterEdit(p, id); ClLog("deleted one message"); return; }
}
static int ClDeleteMine(uint64_t id) {   // every message I sent in this chat
    std::lock_guard<std::mutex> lk(clMx); auto it = clMap.find(id); if (it == clMap.end()) return 0; ClPerson& p = it->second; int n = 0;
    for (size_t i = p.msgs.size(); i-- > 0;) if (p.msgs[i].mine) { p.words -= p.msgs[i].words; p.msgs.erase(p.msgs.begin() + static_cast<std::ptrdiff_t>(i)); ++n; }
    if (n) { ClAfterEdit(p, id); ClLog("deleted %lld of my messages from one chat", n); } return n;
}
static void ClDeleteAll() {
    int n = 0; { std::lock_guard<std::mutex> lk(clMx); n = static_cast<int>(clMap.size()); clMap.clear(); clAnyDirty = false; clVer.fetch_add(1); }
    ClOp op; op.kind = 2; op.path = ClDir(); ClEnqueue(std::move(op)); ClLog("deleted ALL saved chats (%lld players)", n);
}
static int ClTrimTo(int keep) {   // the "remove the oldest" button: only non-friends
    int before, after; { std::lock_guard<std::mutex> lk(clMx); before = static_cast<int>(clMap.size()); ClDropOldest(static_cast<size_t>((std::max)(keep, 0)), 0); after = static_cast<int>(clMap.size()); clVer.fetch_add(1); }
    ClLog("trimmed the chat list by %lld", before - after); return before - after;
}
struct ClStats { int people = 0, friends = 0; long long msgs = 0, words = 0; };
static ClStats ClGetStats() { ClStats s; std::lock_guard<std::mutex> lk(clMx); for (const auto& [id, p] : clMap) { ++s.people; if (IsFriend(id)) ++s.friends; s.msgs += static_cast<long long>(p.msgs.size()); s.words += p.words; } return s; }
// ---------------------------------------------------------------- folder, export, import (all on helper threads; the game never waits)
static bool ClWriteFileAtomic(const std::wstring& path, const std::string& data) {
    std::error_code ec; std::filesystem::create_directories(std::filesystem::path(path).parent_path(), ec);
    const std::wstring tmp = path + L".tmp";
    { std::ofstream f(std::filesystem::path(tmp), std::ios::binary | std::ios::trunc); if (!f) return false; f.write(data.data(), static_cast<std::streamsize>(data.size())); f.flush(); if (!f) { f.close(); std::filesystem::remove(tmp, ec); return false; } }
    if (!MoveFileExW(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING)) { std::filesystem::remove(tmp, ec); return false; }
    return true;
}
static std::string ClStampText(long long t) { std::tm tmv{}; const std::time_t tt = static_cast<std::time_t>(t); localtime_s(&tmv, &tt); char b[32]; std::strftime(b, sizeof b, "%Y-%m-%d %H:%M", &tmv); return b; }
static void ClWaitLoaded() { for (int i = 0; i < 500 && !clLoaded.load(); ++i) Sleep(20); }
// "backup" file: T8CHATS1, then for every chat: "#CHAT<TAB>id<TAB>bytes" and the chat's own file text. "readable": a plain text file to read or share.
static void ClExportThread(std::wstring path, bool readable) {
    ClWaitLoaded();
    std::vector<uint64_t> ids; { std::lock_guard<std::mutex> lk(clMx); for (const auto& [id, p] : clMap) ids.push_back(id); }
    std::string out = readable ? std::string("T8-VoiceOfDestruction Pro - saved text chats\nexported ") + ClStampText(static_cast<long long>(std::time(nullptr))) + "\n\n" : std::string("T8CHATS1\n");
    long long people = 0, msgs = 0;
    for (const uint64_t id : ids) {
        ClPerson c; { std::lock_guard<std::mutex> lk(clMx); const auto it = clMap.find(id); if (it == clMap.end()) continue; c = it->second; }
        if (readable) {
            std::string nm = c.name.empty() ? std::string("Player") : c.name; if (id == 1) nm = "Lobby chat"; else if (id == 2) nm = "Me (talking to myself)";
            out += "=== " + nm + (id > 2 ? " (" + std::to_string(id) + ")" : std::string()) + " ===\n";
            for (const auto& m : c.msgs) out += "[" + ClStampText(m.t) + "] " + (m.mine ? std::string("Me") : (id == 1 ? (m.from.empty() ? std::string("Player") : m.from) : nm)) + ": " + (m.text == kClNoSave ? std::string("(this player asked not to have their messages saved: not kept)") : m.text) + "\n";
            out += "\n";
        } else { const std::string block = ClBuild(c); out += "#CHAT\t" + std::to_string(id) + "\t" + std::to_string(block.size()) + "\n" + block; }
        ++people; msgs += static_cast<long long>(c.msgs.size());
    }
    if (ClWriteFileAtomic(path, out)) ClIoSay("Exported " + std::to_string(people) + " chat(s), " + std::to_string(msgs) + " message(s)" + (readable ? " as readable text." : " to a backup file you can import again."));
    else { ClIoSay("Export FAILED: the file could not be written there (read-only, full or blocked)."); ClErr("export failed: the file could not be written"); }
    clIoBusy = false;
}
static void ClImportThread(std::wstring path) {
    ClWaitLoaded();
    std::string data; { std::error_code ec; const auto sz = std::filesystem::file_size(std::filesystem::path(path), ec);
      if (ec) { ClIoSay("Import FAILED: the file cannot be read."); ClErr("import failed: the file cannot be read"); clIoBusy = false; return; }
      if (sz > 64ull * 1048576) { ClIoSay("Import FAILED: the file is bigger than 64 MB, which is not a chat backup of this mod."); ClErr("import refused: file bigger than 64 MB"); clIoBusy = false; return; }
      std::ifstream f(std::filesystem::path(path), std::ios::binary); if (!f) { ClIoSay("Import FAILED: the file cannot be opened."); ClErr("import failed: the file cannot be opened"); clIoBusy = false; return; }
      data.resize(static_cast<size_t>(sz)); f.read(data.data(), static_cast<std::streamsize>(sz)); data.resize(static_cast<size_t>(f.gcount())); }
    std::vector<ClPerson> got; int bad = 0;
    if (data.rfind("T8CHATS1", 0) == 0) {
        size_t pos = data.find('\n'); pos = pos == std::string::npos ? data.size() : pos + 1;
        while (pos < data.size()) {
            size_t e = data.find('\n', pos); if (e == std::string::npos) break;
            const std::string head = data.substr(pos, e - pos); unsigned long long id = 0, len = 0;
            bool headOk = head.rfind("#CHAT\t", 0) == 0;   // "#CHAT<TAB>id<TAB>bytes"
            if (headOk) { char* q = nullptr; id = std::strtoull(head.c_str() + 6, &q, 10); if (q && *q == '\t') len = std::strtoull(q + 1, &q, 10); else headOk = false; }
            if (!headOk || !id || e + 1 + len > data.size()) { ++bad; break; }
            ClPerson p; if (ClParse(data.substr(e + 1, static_cast<size_t>(len)), id, p)) { if (!p.msgs.empty()) got.push_back(std::move(p)); } else ++bad;
            pos = e + 1 + static_cast<size_t>(len);
        }
    } else if (data.rfind("T8CHAT", 0) == 0) {   // one chat file copied out of a chat folder: the player's number is its file name
        const unsigned long long id = std::strtoull(std::filesystem::path(path).stem().string().c_str(), nullptr, 10); ClPerson p;
        if (id && ClParse(data, id, p)) { if (!p.msgs.empty()) got.push_back(std::move(p)); } else ++bad;
    } else { ClIoSay("Import FAILED: this is not a chat file made by this mod."); ClErr("import refused: not a chat file of this mod"); clIoBusy = false; return; }
    long long newMsgs = 0; for (auto& p : got) ClMergeOne(std::move(p), true, newMsgs);
    std::string msg = "Imported " + std::to_string(got.size()) + " chat(s): " + std::to_string(newMsgs) + " new message(s) added (messages you already had were skipped).";
    if (bad) { msg += " " + std::to_string(bad) + " part(s) of the file were damaged and skipped."; ClErr(std::to_string(bad) + " part(s) of an imported file were damaged and skipped"); }
    ClIoSay(msg); clEnforcePending = true; ClLog("imported %lld chat(s)", static_cast<long long>(got.size())); clIoBusy = false;
}
// Moves the saving to another folder. Everything in memory is written there again (a few chats per frame); chats that are already in that
// folder are read and merged without doubling. The old files stay where they were (a backup you can delete yourself).
static bool ClSwitchDir(const std::string& newUtf8, std::string& why) {
    if (!clLoaded.load()) { why = "The saved chats are still being read. Try again in a moment."; return false; }
    if (clIoBusy.load()) { why = "Wait until the export or import has finished."; return false; }
    const std::wstring nd = newUtf8.empty() ? ClDefaultDir() : WidenUtf8(newUtf8);
    if (nd.empty()) { why = "The folder is not known yet."; return false; }
    if (nd == ClDir()) { why = "The chats are already saved in that folder."; return false; }
    std::error_code ec; std::filesystem::create_directories(std::filesystem::path(nd), ec);
    { const std::filesystem::path probe = std::filesystem::path(nd) / L".t8probe.tmp"; std::ofstream f(probe, std::ios::binary | std::ios::trunc);
      if (!f) { why = "Cannot write in that folder. Pick another one."; ClErr("a chosen chat folder cannot be written"); return false; } f << "x"; f.close(); std::filesystem::remove(probe, ec); }
    Ex.clDir = newUtf8; clReloadDirty = true;
    { std::lock_guard<std::mutex> lk(clMx); for (auto& [id, p] : clMap) p.dirty = true; clAnyDirty = !clMap.empty(); }
    clLoaded = false; clLoadStarted = false; clForce = true; ClEnsureLoaded();
    ClLog("chat folder changed (custom: %lld)", newUtf8.empty() ? 0 : 1);
    return true;
}
