// ChatLogUI.h - TEXT CHAT > Logs tab (saved conversations, shown like a chat app) and Settings tab (word filter, how much is saved).
// Included from ExtrasUI.h inside namespace menu, just before DrawChatSection. Nothing here touches the disk on the game's frame (see ChatLogCore.h).

static const int kClWordSteps[] = {500, 1000, 2000, 5000, 10000, 20000, 50000, 100000, 0};   // 0 = no limit
static const char* const kClWordNames[] = {"500 words", "1,000 words", "2,000 words", "5,000 words (default)", "10,000 words", "20,000 words", "50,000 words", "100,000 words", "No limit"};
static int clAsk = 0, clAskKind = 0; static uint64_t clAskId = 0; static std::string clAskName;   // 1 one player, 2 everybody, 3 trim the list to the limit
static bool clAskOpen = false;

// The two "how much do I save" controls, shown on the Logs tab and on the Settings tab. Same variables in both places.
static void ClStorageBlock();   // defined in ChatLogStore.h (needs the file chooser)
static void ClSaveOptions(const char* idp) {
    ImGui::PushID(idp);
    XCheckT(204, "Save text chats to the log", Ex.clOn,
        "OFF by default. When ON, every text message you send or receive in a match or lobby is kept in the Logs tab, one chat per player, newest messages last.\n"
        "Only on your computer. Nothing is ever sent to anyone. Messages are kept in memory first and written to the player's own sml file a few seconds after the talk stops (end of the match, the warm-up), by a helper thread, so the game never waits for the disk.");
    XCheck("Ask other players not to save my messages", Ex.clNoSave,
        "OFF by default. Asks the other players not to keep your messages in their chat log.\n"
        "- It is a request. Players with this mod (this version or newer) follow it by themselves: their log shows a note 'asks not to be saved' instead of your words.\n"
        "- It only changes what THEY save. Your message still shows on their screen in the live chat box and the F2 chat.\n"
        "- It starts with your next message and stops the moment you untick it, at any time: before loading, in a match, after the loading screen or on a rematch.\n"
        "- Messages sent while it was ticked stay unsaved: nobody can get them back later.\n"
        "- It cannot stop a changed mod, a screenshot or copying the text by hand.\n"
        "- Your own log still keeps your messages (that is your choice above).");
    ImGui::BeginDisabled(!Ex.clOn);
    XCheck("Also save chats with console players (PlayStation / Xbox)", Ex.clConsole,
        "ON by default. Console players (PlayStation / Xbox) cannot receive or send this mod's text chat, so a chat with them only holds what YOU typed during the match, with their name and the game-controller picture. Console players have no mod, so they cannot ask not to be saved.\n"
        "Untick it if you do not want those kept. When it is OFF, what you type during a match against a console player is not saved at all, and it is never put into the chat with yourself.\n"
        "Matches against Steam players are always kept (while 'Save text chats to the log' is ticked), whether or not they have this mod.");
    XCheck("Save what I type when nobody is connected (talking to myself)", Ex.clSelf,
        "ON by default. When you open the chat box (F2) and send a message while NOBODY is there to read it (in the menus, the warm-up, or alone in a lobby), it is kept in a chat with yourself. Good for testing.\n"
        "OFF: those messages are not kept.\n"
        "This never affects real conversations: in a match your messages and your opponent's are always kept, and in a lobby with other players the whole conversation is kept in the shared Lobby chat (while 'Save text chats to the log' is ticked)."); 
    {   // words kept per player
        std::string pv; bool found = false; for (int i = 0; i < 9; ++i) if (kClWordSteps[i] == Ex.clWords) { pv = kClWordNames[i]; found = true; }
        if (!found) pv = std::to_string(Ex.clWords) + " words (custom)";
        ImGui::SetNextItemWidth(ImGui::GetFontSize() * 13);
        if (ImGui::BeginCombo("Words kept per player", pv.c_str())) {
            for (int i = 0; i < 9; ++i) if (ImGui::Selectable(kClWordNames[i], kClWordSteps[i] == Ex.clWords)) { Ex.clWords = kClWordSteps[i]; SaveAllSettings(); }
            ImGui::EndCombo();
        }
        Tip("How many words of chat are kept for each player (your messages and theirs together). Default 5,000. When a chat grows past it, the OLDEST messages of that player are dropped as new ones arrive.\n"
            "Lowering it never deletes anything at once: a player's chat is shortened the next time you get a message with them.");
    }
    {   // players kept
        ImGui::BeginDisabled(Ex.clNoLimit);
        int tens = std::clamp(Ex.clMax, 10, 10000) / 10; ImGui::SetNextItemWidth(ImGui::GetFontSize() * 13);
        if (ImGui::SliderInt("Players kept", &tens, 1, 1000, "%d0 players")) Ex.clMax = tens * 10;
        if (ImGui::IsItemDeactivatedAfterEdit()) SaveAllSettings();
        ImGui::EndDisabled();
        Tip("How many different players' chats are kept (10 to 10000, steps of 10). Default 500. When a NEW player's chat starts and the list is full, the oldest chat is removed.\n"
            "Friends (ticked 'Friend' in the people list) are never removed. If you lower the number, nothing is deleted until you press the button that appears below.");
        ImGui::SameLine(); XCheck("No limit", Ex.clNoLimit, "Never remove old players' chats. The list keeps growing.");
        ImGui::SameLine(); if (ImGui::SmallButton("Reset")) { Ex.clWords = 5000; Ex.clMax = 500; Ex.clNoLimit = false; SaveAllSettings(); }
        Tip("Back to 5,000 words per player and 500 players, limit on. Saved chats are not touched.");
    }
    ImGui::EndDisabled();
    ImGui::PopID();
}

static std::string ClShownName(uint64_t id, const std::string& saved) {
    if (id == 1) return "Lobby (everybody's messages)";
    if (id == 2) return (saved.empty() ? std::string("Me") : saved) + " (you)";   // my own name is never hidden by streamer mode
    std::string n = saved; if (n.empty()) { HistRow h; if (HistRead(id, h)) n = h.name; }
    if (n.empty()) { const std::string t = std::to_string(id); n = "Player " + t.substr(t.size() > 4 ? t.size() - 4 : 0); }
    return HideName(n);
}
struct ClRowV { uint64_t id = 0; std::string name, shown; long long last = 0, words = 0; int msgs = 0; bool fr = false, noSave = false; };
static std::vector<ClRowV> clRows; static unsigned clRowsVer = 0; static int clRowsSort = -1; static std::string clRowsFilter; static uint64_t clRowsAt = 0; static bool clRowsStreamer = false;
static uint64_t clSel = 0; static char clSearch[64] = "";
static std::vector<ClMsg> clView; static uint64_t clViewId = 0; static unsigned clViewVer = 0; static std::string clViewName;
struct ClLay { float y = 0, sepH = 0, nameH = 0, bh = 0, bw = 0, h = 0; };
static std::vector<ClLay> clLay; static std::vector<std::string> clShownText; static float clLayW = -1, clLayFs = -1, clLayTotal = 0; static unsigned clLayVer = 0; static uint64_t clLayId = 0; static std::string clLayFilterKey; static bool clScrollEnd = true;

static bool ClIsConsoleId(uint64_t id) { return id > 2 && (id >> 32) != 0x01100001ull; }   // Steam IDs always start with 0x0110 0001; the key of a console player does not
static void ClIcon(ImDrawList* dl, ImVec2 at, float s, uint64_t id) {   // the Steam profile picture, or the game controller for a console player (no picture is asked for in streamer mode)
    if (id <= 2) return;
    if (!ClIsConsoleId(id)) { if (!Ex.streamer) { VoiceChat::WantHistAvatar(id); DrawAvatar(dl, at, s, VoiceChat::HistAvatar(id)); } }
    else DrawConsoleIcon(dl, at, s);
}
static std::string ClLower(std::string s) { for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); return s; }
static void ClRefreshRows(uint64_t now) {
    const std::string flt = ClLower(clSearch);
    const unsigned v = clVer.load();
    if (v == clRowsVer && clRowsSort == Ex.clSort && flt == clRowsFilter && clRowsStreamer == Ex.streamer && now - clRowsAt < 3000) return;   // (every 3 s the friend marks are read again)
    clRowsVer = v; clRowsSort = Ex.clSort; clRowsFilter = flt; clRowsAt = now; clRowsStreamer = Ex.streamer;
    std::vector<ClRowV> rows;
    { std::lock_guard<std::mutex> lk(clMx); rows.reserve(clMap.size());
      for (const auto& [id, p] : clMap) { ClRowV r; r.id = id; r.name = p.name; r.last = p.last; r.words = p.words; r.msgs = static_cast<int>(p.msgs.size()); if (id > 2) { int look = 0; for (auto it = p.msgs.rbegin(); it != p.msgs.rend() && look < 30; ++it, ++look) if (!it->mine) { r.noSave = it->text == kClNoSave; break; } }   /* their latest message was kept as a note: they ask not to be saved (looks at the last few only; no scan of the whole chat) */ rows.push_back(std::move(r)); } }
    std::vector<ClRowV> keep; keep.reserve(rows.size());
    for (auto& r : rows) { r.shown = ClShownName(r.id, r.name); r.fr = r.id > 2 && IsFriend(r.id); if (!flt.empty() && ClLower(r.shown).find(flt) == std::string::npos) continue; keep.push_back(std::move(r)); }
    if (Ex.clSort == 1) std::sort(keep.begin(), keep.end(), [](const ClRowV& a, const ClRowV& b) { return ClLower(a.shown) < ClLower(b.shown); });
    else if (Ex.clSort == 2) std::sort(keep.begin(), keep.end(), [](const ClRowV& a, const ClRowV& b) { return a.msgs > b.msgs; });
    else std::sort(keep.begin(), keep.end(), [](const ClRowV& a, const ClRowV& b) { return a.last > b.last; });
    clRows = std::move(keep);
}
static std::string ClDayText(long long t) { std::time_t tt = static_cast<std::time_t>(t); std::tm tmv{}; localtime_s(&tmv, &tt); char b[40]; std::strftime(b, sizeof b, "%a %d %b %Y", &tmv); return b; }
static std::string ClClockText(long long t) { std::time_t tt = static_cast<std::time_t>(t); std::tm tmv{}; localtime_s(&tmv, &tt); char b[16]; std::strftime(b, sizeof b, "%H:%M", &tmv); return b; }
static long long ClDayKey(long long t) { std::time_t tt = static_cast<std::time_t>(t); std::tm tmv{}; localtime_s(&tmv, &tt); return static_cast<long long>(tmv.tm_year) * 400 + tmv.tm_yday; }

// What a right-click on a player (in the list, on a name in the chat, or on a message) offers: the same commands as the PEOPLE list, plus the chat's own.
static void ClPlayerMenu(uint64_t chatId, uint64_t id, const std::string& realName, const std::string* messageText, const ClMsg* msg = nullptr) {   // chatId: the chat that is open (1 = shared Lobby chat, 2 = me); id: the player the click is about (the sender in the Lobby chat)
    if (messageText && ImGui::MenuItem("Copy this message")) ImGui::SetClipboardText(messageText->c_str());
    if (msg && ImGui::MenuItem(msg->mine ? "Delete this message (mine)" : "Delete this message")) ClDeleteMessage(chatId, msg->t, msg->mine, msg->text);   // one message, no question asked
    if (id == 1 || id == 2 || id == 0) {   // my own notes to myself / my messages to a whole lobby: there is no other player to befriend, block or look up
        ImGui::BeginDisabled(); ImGui::MenuItem(id == 2 ? (chatId == 1 ? "This is you" : "This is you: messages you sent while nobody was connected") : id == 1 ? "The shared chat of a lobby: everybody's messages" : "Sender not known"); ImGui::EndDisabled();
        if (id == 2 && ImGui::MenuItem("Copy my name") && !realName.empty()) ImGui::SetClipboardText(realName.c_str());
        ImGui::Separator();
    } else if (id > 2) {
        HistRow r; if (!HistRead(id, r)) { r = HistRow{}; r.id = id; r.name = realName; r.console = ClIsConsoleId(id); }
        if (ClIsConsoleId(id)) { ImGui::BeginDisabled(); ImGui::MenuItem("Console player: no Steam profile, and no text from them (they cannot use this mod)"); ImGui::EndDisabled(); }
        if (messageText) ImGui::Separator();
        PeopleExtraMenu(r);
        ImGui::Separator();
    }
    if (chatId != 2 && ImGui::MenuItem("Delete all MY messages in this chat...")) { clAsk = 4; clAskOpen = true; clAskId = chatId; clAskName = ClShownName(chatId, chatId == id ? realName : std::string()); }
    if (ImGui::MenuItem(chatId == 2 ? "Delete my notes to myself..." : chatId == 1 ? "Delete the shared Lobby chat..." : "Delete this chat...")) { clAsk = 1; clAskOpen = true; clAskId = chatId; clAskName = ClShownName(chatId, chatId == id ? realName : std::string()); }
}
static void ClBuildLayout(float W, float fs) {
    ImFont* font = ImGui::GetFont(); const float padX = fs * 0.7f, padY = fs * 0.4f, sml = fs * 0.78f, gap = fs * 0.3f, maxBub = (std::max)(fs * 6.0f, W * 0.74f);
    clLay.assign(clView.size(), ClLay{}); clShownText.assign(clView.size(), std::string());
    float y = fs * 0.4f; long long prevDay = -1; long long prevRun = -1; const float timeW = font->CalcTextSizeA(sml, FLT_MAX, 0.0f, "00:00").x;
    for (size_t i = 0; i < clView.size(); ++i) {
        const ClMsg& m = clView[i]; ClLay L; L.y = y;
        const long long dk = ClDayKey(m.t); if (dk != prevDay) { L.sepH = fs * 1.7f; prevDay = dk; prevRun = -1; }
        const long long run = m.mine ? 0 : (clViewId == 1 ? 2 + static_cast<long long>(m.sid & 0x3fffffffffffffffull) : 1);   // a run = the same speaker, one after another
        if (!m.mine && prevRun != run) L.nameH = sml * 1.45f; prevRun = run;
        clShownText[i] = m.text == kClNoSave ? std::string("This player asked not to have their messages saved, so this message is not kept here.") : ChatFilterFor(clViewId == 1 ? m.sid : clViewId, m.text, Ex.cfLogs);
        const ImVec2 ts = font->CalcTextSizeA(fs, FLT_MAX, maxBub - padX * 2.0f, clShownText[i].c_str());
        L.bw = (std::max)(ts.x, timeW) + padX * 2.0f; L.bh = padY * 2.0f + ts.y + sml * 1.1f; L.h = L.sepH + L.nameH + L.bh + gap; y += L.h;
        clLay[i] = L;   // (v155 / v156 forgot this line: every box had size 0 and ImGui stopped on its zero-size check)
    }
    clLayTotal = y + fs * 0.4f;
}
static void ClDrawConversation(float h) {
    ImGuiStyle& st = ImGui::GetStyle(); (void)st;
    ImGui::BeginChild("##clchat", ImVec2(0, h), true);
    const ImVec2 avail = ImGui::GetContentRegionAvail(); const float fs = ImGui::GetFontSize(), sml = fs * 0.78f, padX = fs * 0.7f, padY = fs * 0.4f, maxBub = (std::max)(fs * 6.0f, avail.x * 0.74f);
    // the selected chat is copied once per change (not every frame)
    { const unsigned v = clVer.load(); if (clViewId != clSel || clViewVer != v) {
          const bool same = clViewId == clSel; std::vector<ClMsg> copy; std::string nm; { std::lock_guard<std::mutex> lk(clMx); auto it = clMap.find(clSel); if (it != clMap.end()) { copy = it->second.msgs; nm = it->second.name; } }
          const bool grew = same && copy.size() > clView.size(); clView = std::move(copy); clViewName = nm; clViewId = clSel; clViewVer = v;
          if (!same) clScrollEnd = true; else if (grew && ImGui::GetScrollY() >= ImGui::GetScrollMaxY() - 6.0f) clScrollEnd = true; } }
    if (clView.empty()) { ImGui::TextDisabled(clSel ? "This chat is empty." : "Pick a player on the left to read your chat with them."); ImGui::EndChild(); return; }
    const std::string fkey = std::string(Ex.cfLogs && CfActive() ? "1" : "0") + std::to_string(Ex.cfStyle) + "/" + std::to_string(cfPlVer) + cfSets.key;
    const float qW = std::floor(avail.x / 8.0f) * 8.0f;   // the width in steps of 8 px: dragging the window edge does not rebuild every frame
    if (clLayW != qW || clLayFs != fs || clLayVer != clViewVer || clLayId != clViewId || clLayFilterKey != fkey || clLay.size() != clView.size()) { ClBuildLayout(qW, fs); clLayW = qW; clLayFs = fs; clLayVer = clViewVer; clLayId = clViewId; clLayFilterKey = fkey; }
    ImFont* font = ImGui::GetFont(); ImDrawList* dl = ImGui::GetWindowDrawList(); const ImVec2 origin = ImGui::GetCursorScreenPos();
    ImGui::Dummy(ImVec2(avail.x, clLayTotal));
    if (clScrollEnd) { ImGui::SetScrollHereY(1.0f); clScrollEnd = false; }
    const float sy = ImGui::GetScrollY(), vis0 = sy - fs * 3.0f, vis1 = sy + avail.y + fs * 3.0f;
    size_t lo = 0, hi = clLay.size(); while (lo < hi) { const size_t mid = (lo + hi) / 2; if (clLay[mid].y + clLay[mid].h < vis0) lo = mid + 1; else hi = mid; }
    const ImU32 cMine = IM_COL32(38, 120, 96, 255), cTheirs = IM_COL32(55, 66, 88, 255), cText = IM_COL32(255, 255, 255, 255), cTime = IM_COL32(255, 255, 255, 150), cName = IM_COL32(150, 205, 255, 255);
    const float right = origin.x + avail.x - fs * 0.5f, left = origin.x + fs * 0.5f; const std::string shownName = ClShownName(clViewId, clViewName);
    for (size_t i = lo; i < clView.size() && clLay[i].y < vis1; ++i) {
        const ClMsg& m = clView[i]; const ClLay& L = clLay[i]; float y = origin.y + L.y;
        if (L.sepH > 0) {   // the day
            const std::string d = ClDayText(m.t); const ImVec2 ds = font->CalcTextSizeA(sml, FLT_MAX, 0.0f, d.c_str()); const float cx = origin.x + avail.x * 0.5f;
            dl->AddRectFilled(ImVec2(cx - ds.x * 0.5f - fs * 0.6f, y + fs * 0.2f), ImVec2(cx + ds.x * 0.5f + fs * 0.6f, y + fs * 0.2f + sml * 1.4f), IM_COL32(20, 24, 32, 200), fs); dl->AddText(font, sml, ImVec2(cx - ds.x * 0.5f, y + fs * 0.2f + sml * 0.2f), cTime, d.c_str()); y += L.sepH;
        }
        if (L.nameH > 0) {   // the other player's name above the first message of a run: right-click for the player menu
            const std::string lbl = clViewId == 1 ? (m.sid ? HideName(m.from.empty() ? std::string("Player") : m.from) : std::string("Someone")) : shownName;   // in the shared Lobby chat every message says who sent it
            const ImVec2 ns = font->CalcTextSizeA(sml, FLT_MAX, 0.0f, lbl.c_str()); dl->AddText(font, sml, ImVec2(left + padX * 0.4f, y), cName, lbl.c_str());
            ImGui::SetCursorScreenPos(ImVec2(left, y)); ImGui::PushID(static_cast<int>(i * 2));
            ImGui::InvisibleButton("##nm", ImVec2((std::max)(ns.x + padX, 20.0f), sml * 1.3f));
            if (ImGui::IsItemHovered()) TipShow((clViewId > 2 || (clViewId == 1 && m.sid)) ? "Right-click: profile, friend, block, copy..." : "Your messages");
            if (ImGui::BeginPopupContextItem("##nmctx")) { ClPlayerMenu(clViewId, clViewId == 1 ? m.sid : clViewId, clViewId == 1 ? m.from : clViewName, nullptr); ImGui::EndPopup(); }
            ImGui::PopID(); y += L.nameH;
        }
        const float bx = m.mine ? right - L.bw : left; const ImVec2 b0(bx, y), b1(bx + L.bw, y + L.bh);
        dl->AddRectFilled(b0, b1, m.mine ? cMine : cTheirs, fs * 0.6f);
        dl->AddText(font, fs, ImVec2(b0.x + padX, b0.y + padY), cText, clShownText[i].c_str(), nullptr, maxBub - padX * 2.0f);
        const std::string tm = ClClockText(m.t); const ImVec2 tz = font->CalcTextSizeA(sml, FLT_MAX, 0.0f, tm.c_str()); dl->AddText(font, sml, ImVec2(b1.x - padX * 0.6f - tz.x, b1.y - padY * 0.6f - sml), cTime, tm.c_str());
        ImGui::SetCursorScreenPos(b0); ImGui::PushID(static_cast<int>(i * 2 + 1));
        ImGui::InvisibleButton("##msg", ImVec2(L.bw, L.bh));
        if (ImGui::BeginPopupContextItem("##msgctx")) { ClPlayerMenu(clViewId, clViewId == 1 ? (m.mine ? 2 : m.sid) : clViewId, clViewId == 1 ? m.from : clViewName, &clShownText[i], &m); ImGui::EndPopup(); }
        ImGui::PopID();
    }
    ImGui::EndChild();
}
static void ClDeleteModals() {
    if (clAskOpen) { ImGui::OpenPopup("Delete saved chats##clask"); clAskOpen = false; }
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    if (ImGui::BeginPopupModal("Delete saved chats##clask", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::PushTextWrapPos(ImGui::GetFontSize() * 28);
        if (clAsk == 1) ImGui::TextWrapped("Delete every saved message between you and %s? This cannot be undone.", clAskName.c_str());
        else if (clAsk == 2) { const ClStats s = ClGetStats(); ImGui::TextWrapped("Delete ALL saved chats (%d players, %lld messages)? Friends' chats are deleted too. This cannot be undone.", s.people, s.msgs); }
        else if (clAsk == 4) ImGui::TextWrapped("Delete every message YOU sent in the chat with %s? Their messages stay. This cannot be undone.", clAskName.c_str());
        else if (clAsk == 3) { const ClStats s = ClGetStats(); ImGui::TextWrapped("You keep %d players' chats but the limit is %d. Remove the oldest chats until the limit is met? Friends are never removed. This cannot be undone.", s.people, Ex.clMax); }
        ImGui::PopTextWrapPos();
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.65f, 0.15f, 0.15f, 1.0f));
        if (ImGui::Button(clAsk == 3 ? "Remove the oldest" : "Delete")) {
            if (clAsk == 1) { ClDeletePerson(clAskId); if (clSel == clAskId) clSel = 0; Notify("CHAT DELETED", ("The saved chat with " + clAskName + " was deleted.").c_str(), 3); }
            else if (clAsk == 2) { ClDeleteAll(); clSel = 0; Notify("ALL CHATS DELETED", "Every saved text chat was deleted.", 3); }
            else if (clAsk == 4) { const int n = ClDeleteMine(clAskId); Notify("MY MESSAGES DELETED", (std::to_string(n) + " message(s) deleted.").c_str(), 3); }
            else if (clAsk == 3) { const int n = ClTrimTo(Ex.clMax); Notify("OLD CHATS REMOVED", (std::to_string(n) + " chat(s) removed.").c_str(), 3); }
            clAsk = 0; ImGui::CloseCurrentPopup();
        }
        ImGui::PopStyleColor(); ImGui::SameLine();
        if (ImGui::Button("Cancel") || ImGui::IsKeyPressed(ImGuiKey_Escape)) { clAsk = 0; ImGui::CloseCurrentPopup(); }
        ImGui::EndPopup();
    }
}
static void DrawChatLogTab() {
    const uint64_t now = GetTickCount64(); ClEnsureLoaded();
    ImGui::TextWrapped("Your text chats with other players, saved on this computer only. Right-click a player or a message for the same commands as the people list (profile, friend, block, copy...).");
    ClSaveOptions("logsave");
    if (!Ex.clOn) ImGui::TextColored(ImVec4(1.0f, 0.7f, 0.3f, 1.0f), "Saving is OFF: new messages are not being kept. Tick 'Save text chats to the log' above. Chats saved earlier can still be read below.");
    static ClStats stats; static uint64_t statsAt = 0; static unsigned statsVer = 0;   // read about once a second, not every frame
    if (now - statsAt > 1000 || statsVer != clVer.load()) { stats = ClGetStats(); statsAt = now; statsVer = clVer.load(); }
    if (!clLoaded.load()) ImGui::TextDisabled("Reading your saved chats...");
    else ImGui::TextDisabled("%d player(s), %lld message(s), about %lld word(s) saved%s.", stats.people, stats.msgs, stats.words, stats.friends ? (" - " + std::to_string(stats.friends) + " of them friends").c_str() : "");
    ImGui::SameLine(); if (ImGui::SmallButton("Save now##logsn")) clForce = true;
    Tip("Writes the chats that are waiting to the files now (in the background). Folder, backup (export / import) and the problem list: Settings tab.");
    if (clLastSavedUnix) { ImGui::SameLine(); ImGui::TextDisabled("last saved %s", ClStampText(clLastSavedUnix).c_str() + 11); }
    if (clErrCount.load() > 0) ImGui::TextColored(ImVec4(1.0f, 0.7f, 0.3f, 1.0f), "%d problem(s) saving or reading chats. See the Settings tab.", clErrCount.load());
    if (!Ex.clNoLimit && stats.people > Ex.clMax && clLoaded.load()) {
        ImGui::TextColored(ImVec4(1.0f, 0.7f, 0.3f, 1.0f), "You keep %d players' chats, the limit is %d.", stats.people, Ex.clMax); ImGui::SameLine();
        if (ImGui::SmallButton("Remove the oldest...")) { clAsk = 3; clAskOpen = true; }
        Tip("Removes the oldest players' chats (never friends) until the limit is met. Asks first.");
    }
    ImGui::Separator();
    ClRefreshRows(now);
    ImGui::SetNextItemWidth(ImGui::GetFontSize() * 11); ImGui::InputTextWithHint("##clsearch", "Search a player...", clSearch, sizeof clSearch); Tip("Shows only the players whose name contains this text.");
    ImGui::SameLine(); { static const char* const sn[] = {"Newest first", "Name A-Z", "Most messages"}; ImGui::SetNextItemWidth(ImGui::GetFontSize() * 9); if (ImGui::Combo("##clsort", &Ex.clSort, sn, 3)) SaveAllSettings(); Tip("Order of the player list."); }
    ImGui::SameLine(); ImGui::BeginDisabled(!clSel || !clLoaded.load());
    if (ImGui::Button("Delete this chat...")) { clAsk = 1; clAskOpen = true; clAskId = clSel; for (const auto& r : clRows) if (r.id == clSel) clAskName = r.shown; }
    Tip("Deletes every saved message with the selected player (asks first).");
    ImGui::SameLine(); if (ImGui::Button("Copy the chat")) {
        std::string all; std::lock_guard<std::mutex> lk(clMx); auto it = clMap.find(clSel);
        if (it != clMap.end()) { const std::string nm = ClShownName(clSel, it->second.name); for (const auto& m : it->second.msgs) all += "[" + ClDayText(m.t) + " " + ClClockText(m.t) + "] " + (m.mine ? std::string("Me") : nm) + ": " + ChatFilter(m.text, Ex.cfLogs) + "\n"; }
        ImGui::SetClipboardText(all.c_str()); }
    Tip("Copies the whole chat with the selected player as plain text (with the word filter if it is on for the Logs tab).");
    ImGui::EndDisabled();
    ImGui::SameLine(); ImGui::BeginDisabled(!clLoaded.load() || stats.people == 0);
    if (ImGui::Button("Delete ALL chats...")) { clAsk = 2; clAskOpen = true; }
    Tip("Deletes every saved chat of every player (asks first).");
    ImGui::EndDisabled();
    // two panes: the players, and the conversation
    if (clSel == 0 && !clRows.empty()) clSel = clRows.front().id;
    else if (clSel != 0) { bool have = false; for (const auto& r : clRows) if (r.id == clSel) have = true; if (!have && !clRows.empty() && clSearch[0] == 0) clSel = clRows.front().id; }
    const float ph = (std::max)(ImGui::GetFontSize() * 22.0f, 300.0f), lw = (std::max)(ImGui::GetFontSize() * 14.0f, ImGui::GetContentRegionAvail().x * 0.30f);
    ImGui::BeginChild("##clpeople", ImVec2(lw, ph), true);
    if (clRows.empty()) ImGui::TextDisabled(Ex.clOn ? "No chats yet. Messages you send or receive appear here." : "No saved chats.");
    ImGuiListClipper clip; const float rowH = ImGui::GetFontSize() * 2.35f; clip.Begin(static_cast<int>(clRows.size()), rowH);
    while (clip.Step()) for (int i = clip.DisplayStart; i < clip.DisplayEnd; ++i) {
        const ClRowV& r = clRows[static_cast<size_t>(i)]; ImGui::PushID(i);
        const ImVec2 p0 = ImGui::GetCursorScreenPos();
        if (ImGui::Selectable("##row", clSel == r.id, 0, ImVec2(0, rowH - 2.0f))) { clSel = r.id; clScrollEnd = true; }
        if (ImGui::BeginPopupContextItem("##rowctx")) { ClPlayerMenu(r.id, r.id, r.name, nullptr); ImGui::EndPopup(); }
        if (ImGui::IsItemHovered() && !Ex.streamer && r.id > 2) TipShow("Right-click: profile, friend, block, copy, delete this chat...");
        else if (ImGui::IsItemHovered() && r.id <= 2) TipShow(r.id == 2 ? "This is you: the messages you sent while nobody was connected (you talking to yourself)." : "The shared chat of the lobbies you were in: everybody's messages, each with the name of who sent it.");
        ImDrawList* dl = ImGui::GetWindowDrawList(); const float fs = ImGui::GetFontSize(); float tx = p0.x + 6.0f;
        if (r.id > 2) { const float s = fs * 1.7f; ClIcon(dl, ImVec2(p0.x + 4.0f, p0.y + (rowH - 2.0f - s) * 0.5f), s, r.id); tx = p0.x + s + 10.0f; }   // picture or game controller
        dl->AddText(ImVec2(tx, p0.y + 2.0f), ImGui::GetColorU32(ImGuiCol_Text), (r.shown + (r.fr ? "  [friend]" : "")).c_str());
        char sub[176]; std::snprintf(sub, sizeof sub, "%s%d msg%s  -  %s%s", ClIsConsoleId(r.id) ? "console  -  " : "", r.msgs, r.msgs == 1 ? "" : "s", DateText(r.last).c_str(), r.noSave ? "  -  asks not to be saved" : "");
        dl->AddText(ImVec2(tx, p0.y + 2.0f + fs * 1.05f), ImGui::GetColorU32(ImGuiCol_TextDisabled), sub);
        ImGui::PopID();
    }
    ImGui::EndChild(); ImGui::SameLine();
    ImGui::BeginGroup();
    { std::string hn, hs; for (const auto& r : clRows) if (r.id == clSel) { hn = r.shown; char b[96]; std::snprintf(b, sizeof b, "%d message%s, about %lld word%s", r.msgs, r.msgs == 1 ? "" : "s", r.words, r.words == 1 ? "" : "s"); hs = b; }
      if (!hn.empty()) { if (clSel > 2) { const float s = ImGui::GetTextLineHeight(); ClIcon(ImGui::GetWindowDrawList(), ImGui::GetCursorScreenPos(), s, clSel); ImGui::Dummy(ImVec2(s, s)); ImGui::SameLine(0, 4); }
        ImGui::TextUnformatted(hn.c_str()); ImGui::SameLine(); ImGui::TextDisabled("  %s", hs.c_str()); } else ImGui::TextDisabled(" "); }
    ClDrawConversation(ph - ImGui::GetTextLineHeightWithSpacing());
    ImGui::EndGroup();
    PeopleExtraModals();   // the sml windows that some right-click commands open
    ClDeleteModals();
}

static void ClFilterRegion() {
    ImGui::TextWrapped("Hides bad words in text chat. OFF by default. The saved log keeps the real text; the filter only changes what you SEE (and, if you tick it, what you send).");
    XCheck("Filter bad words in text chat", Ex.cfOn,
        "OFF by default. When ON, bad words in chat messages are replaced (see 'Replace a bad word with'). Works on messages on the game screen and, if ticked below, in the Logs tab.");
    { static const char* const names[] = {"Streamer mode does not change the filter (default)", "Also filter while streamer mode is ON"}; ImGui::SetNextItemWidth(ImGui::GetFontSize() * 22);
      if (ImGui::Combo("Streamer mode and the filter", &Ex.cfStreamer, names, 2)) { ExtrasApplyRuntime(); SaveAllSettings(); }
      Tip("Default: streamer mode has no effect on the filter (it follows the tickbox above only).\nAlso filter while streamer mode is ON: the filter switches on by itself while streamer mode is on, even if the tickbox above is off. When streamer mode goes off again, the tickbox decides."); }
    ImGui::TextDisabled("The filter is %s right now.", CfActive() ? "ON" : "OFF");
    { static const char* const names[] = {"Stars of the same length  (f***)", "[filtered]", "First letter and stars  (f***)", "Four stars  (****)"}; ImGui::SetNextItemWidth(ImGui::GetFontSize() * 18);
      if (ImGui::Combo("Replace a bad word with", &Ex.cfStyle, names, 4)) SaveAllSettings(); Tip("What is shown in place of a bad word."); }
    ImGui::Spacing(); ImGui::TextUnformatted("Where it works:");
    XCheck("Messages on the game screen", Ex.cfScreen, "ON by default (when the filter is on). Messages that pop up over the game.");
    XCheck("Messages in the Logs tab", Ex.cfLogs, "ON by default (when the filter is on). The saved file is never changed, so you can turn the filter off later and read the real text.");
    XCheck("Also clean what I type, before it is sent", Ex.cfMine, "OFF by default. Your own message is filtered BEFORE it leaves, so your opponent receives the cleaned text.");
    ImGui::Spacing(); ImGui::TextUnformatted("What it catches:");
    XCheck("Use the built-in list of common bad words", Ex.cfBuiltin, "ON by default. A built-in list of common swear words and slurs (English). Whole words only, so ordinary words are left alone.");
    XCheck("Catch simple tricks (f*ck, sh1t, fuuuck)", Ex.cfTricks, "ON by default. Numbers and symbols that stand for letters (0 1 3 4 5 7 @ $ !), a * that stands for a vowel, and stretched letters.");
    XCheck("Also catch bad words inside longer words", Ex.cfInside, "OFF by default. Catches a bad word even when it is glued to other letters. This can also hide innocent words that happen to contain one.");
}
static void ClWordBox(const char* id, const char* label, std::string& store, const char* tip) {
    static std::map<std::string, std::string> bufs; static std::map<std::string, std::string> last; std::string& buf = bufs[id]; std::string& lst = last[id];
    if (lst != store) { buf = store; for (char& c : buf) if (c == '|') c = '\n'; lst = store; }   // follows a change from elsewhere (Master save, reset)
    ImGui::TextUnformatted(label); Tip(tip);
    char tmp[4001]; std::snprintf(tmp, sizeof tmp, "%s", buf.c_str());
    if (ImGui::InputTextMultiline(id, tmp, sizeof tmp, ImVec2(ImGui::GetFontSize() * 20, ImGui::GetFontSize() * 5.5f))) {
        buf = tmp; std::string out; std::string cur; const auto flush = [&] { while (!cur.empty() && cur.back() == ' ') cur.pop_back(); size_t a = 0; while (a < cur.size() && cur[a] == ' ') ++a; if (cur.size() > a) { if (!out.empty()) out += '|'; out += cur.substr(a, 32); } cur.clear(); };
        for (char c : buf) { if (c == '\n' || c == '\r' || c == '|' || c == ',') flush(); else cur += c; } flush();
        store = out.substr(0, 4000); lst = store; SaveAllSettings(); }
    Tip(tip);
}
static void DrawChatSettingsTab() {
    ImGui::SeparatorText("Saving, folder, backup and problems");
    ClStorageBlock();
    ImGui::Spacing();
    ImGui::SeparatorText("Word filter");
    ClFilterRegion();
    ImGui::Spacing();
    ClWordBox("##cfcustom", "My own bad words (one per line, added to the list)", Ex.cfCustom, "Words you want hidden as well. One per line. Not case sensitive. Up to 32 letters each.");
    ClWordBox("##cfallow", "Words that must never be hidden (one per line)", Ex.cfAllow, "Words that are always left alone, even if the built-in list or your own list would hide them. One per line.");
    { static char test[121] = ""; ImGui::SetNextItemWidth(ImGui::GetFontSize() * 20); ImGui::InputTextWithHint("##cftest", "Type a test message here...", test, sizeof test);
      Tip("Try the filter with the current settings. This box always filters, whatever the tickboxes say.");
      if (test[0]) ImGui::TextDisabled("Shown as: %s", CfApplyAlways(test).c_str()); }
    if (ImGui::SmallButton("Reset filter options")) { const ExtrasCfg d; Ex.cfOn = d.cfOn; Ex.cfStreamer = d.cfStreamer; Ex.cfStyle = d.cfStyle; Ex.cfBuiltin = d.cfBuiltin; Ex.cfTricks = d.cfTricks; Ex.cfInside = d.cfInside; Ex.cfScreen = d.cfScreen; Ex.cfLogs = d.cfLogs; Ex.cfMine = d.cfMine; ExtrasApplyRuntime(); SaveAllSettings(); }
    Tip("Puts the filter options back to their defaults (filter off). Your own word lists are not touched.");
    ImGui::SameLine(); if (ImGui::SmallButton("Forget the per-player filter choices")) { Ex.cfPlayers.clear(); SaveAllSettings(); }
    Tip("Removes every choice made with right-click > 'Word filter for this player'. Everybody follows the settings above again.");
    ImGui::SameLine(); if (ImGui::SmallButton("Clear my word lists")) { Ex.cfCustom.clear(); Ex.cfAllow.clear(); SaveAllSettings(); }
    Tip("Empties 'My own bad words' and 'Words that must never be hidden'.");
    ImGui::Spacing();
    ImGui::SeparatorText("Saved chat log");
    ClSaveOptions("setsave");
    XCheck("Write a diagnostics log for chat saving", Ex.clDiag, "OFF by default. Writes t8chatlog.log with counts only (how many chats were loaded, saved, trimmed or deleted). It never contains names or message text, so it is safe to send in a diagnostics zip."); LwHere(7, Ex.clDiag);
    ImGui::TextDisabled("Chats are saved in the folder 'chatlogs' next to your settings file (one sml file per player).");
    if (ImGui::SmallButton("Open the folder")) { const std::wstring d = ClDir(); if (!d.empty()) { std::error_code ec; std::filesystem::create_directories(std::filesystem::path(d), ec); ShellExecuteW(nullptr, L"open", d.c_str(), nullptr, nullptr, SW_SHOWNORMAL); } }
    Tip("Opens the chat folder in Windows Explorer.");
    ImGui::SameLine(); if (ImGui::SmallButton("Delete ALL chats...")) { clAsk = 2; clAskOpen = true; }
    Tip("Deletes every saved chat (asks first). The same button is on the Logs tab.");
    ClDeleteModals();
}
