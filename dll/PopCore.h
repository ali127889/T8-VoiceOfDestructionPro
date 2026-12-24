#pragma once
// PopCore.h - the filter for the on-screen messages (included at the top of namespace menu, right after TipCore.h, because Notify() uses it).
// Every on-screen message goes through Notify(). A message belongs to one of six GROUPS (by its title); the user can hide a whole group.
// "Problems" (a save that failed, a game update, an update or setup offer, test messages...) are never hidden. With nothing hidden (the default) the filter costs one atomic read.
inline std::atomic<unsigned> popHideMask{0};            // bit g set = group g is hidden
inline std::atomic<unsigned> popHiddenN[8] = {};         // how many messages of each group were hidden this session (diagnostics)
static const int kPopGroups = 6;
static const char* const kPopGroupName[kPopGroups] = {"Key and switch confirmations", "Match and opponent notices", "Chat, voice and camera messages", "Saved, copied and done messages", "Tool messages (Movesets, Research Lab, Stage editor, Windows...)", "Other messages"};
static const char* const kPopGroupSample[kPopGroups] = {"TEST - KEY CONFIRMATION", "TEST - MATCH NOTICE", "TEST - CHAT / VOICE / CAMERA", "TEST - SAVED", "TEST - TOOL MESSAGE", "TEST - OTHER"};
static int PopGroupOf(const char* title, bool voice, int microphone) {   // -1 = always shown
    std::string t(title ? title : ""); for (char& c : t) c = static_cast<char>(toupper(static_cast<unsigned char>(c)));
    const auto has = [&](const char* s) { return t.find(s) != std::string::npos; };
    const auto ends = [&](const char* s) { const size_t n = strlen(s); return t.size() >= n && t.compare(t.size() - n, n, s) == 0; };
    if (t.rfind("TEST", 0) == 0 || has("FAIL") || has("CANNOT") || has("UPDATE") || has("SETUP") || has("OFFSETS") || has("NO CHARACTER LIST") || has("BAD CONNECTION") || has("LOGS WERE LEFT") || has("POP-UP") || has("BACKGROUND FEATURES") || has("SHARING")) return -1;
    if (voice || microphone >= 0) return 2;
    if (ends(" ON") || ends(" OFF")) return 0;
    if (has("MOVESET") || has("RESEARCH") || has("STAGE") || has("LAB") || has("WINDOWS") || has("GRAPHICS") || has("EFFECTS") || has("SEARCH") || has("RANDOM LIST") || has("ADD A SET") || has("SET TAB")) return 4;
    if (has("SAVED") || has("COPIED") || has("RESET") || has("MARKED") || has("MARKER") || has("LOGS ON") || has("LOGS TURNED") || has("ALL LOGS") || has("SCREENSHOT") || has("REFRESHED") || has("REMOVED") || has("DELETED") || has("HIDDEN") || has("BLACK BOX")) return 3;
    if (has("VOICE") || has("MICROPHONE") || has("TEXT") || has("CHAT") || has("CAMERA") || has("LATENCY") || has("MUTE")) return 2;
    if (has("OPPONENT") || has("MATCH") || has("PLAYED BEFORE") || has("FRIEND") || has("SET FINISHED") || has("TIME IS UP") || has("NO PRO MOD") || has("SCOREBOARD") || has("TILE SIDE") || has("FIND MY SIDE")) return 1;
    return 5;
}
static bool PopAllowed(const char* title, bool voice, int microphone) {
    const unsigned m = popHideMask.load(std::memory_order_relaxed); if (!m) return true;   // nothing hidden: nothing to look at
    const int g = PopGroupOf(title, voice, microphone);
    if (g < 0 || !(m & (1u << g))) return true;
    popHiddenN[g].fetch_add(1, std::memory_order_relaxed); return false;
}
