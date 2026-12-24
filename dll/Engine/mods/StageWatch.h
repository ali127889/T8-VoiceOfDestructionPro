#pragma once
// STAGE WATCH: tells the rest of the mod which stage is highlighted on the stage select screen, and which stage a fight level has loaded.
// Only reads the game (never writes). Render thread only. Cheap: it looks through the engine's objects only for a few seconds after a level
// change (to find the stage select screen or the stage's manager object), never in a fight; the rest of the time it checks the level name 4 times a second.
//
// What the game shows (found with the stage research tool, game 3.03.06):
//   - the stage select screen is an object WBP_UI_StageSelect_C with SelectedId (the highlighted stage's number, 255 = the "?" random tile),
//     is_random and cursor_id (the tile position); it lives in the "Boot" level;
//   - a fight level (PolarisBattlePL) loads a manager object BP_ST<number>_Manager_C, 2 to 3 seconds after the level starts; <number> is the stage.

#include <cstdint>
#include <string>
#include <vector>

namespace t8e::StageWatch {

void OnPresent();   // once per rendered frame (does nothing while it is switched off)
void SetEnabled(bool on);   // off by default; switching it off forgets everything it found

// The stage select screen
bool SelectActive();                // the screen is open right now
int SelectedId();                   // the highlighted stage's number (-1 none, 255 the "?" tile); only meaningful while SelectActive()
int CursorId();                     // tile position, 0 = the first tile
bool RandomTile();                  // the "?" tile is highlighted
int ConfirmedId();                  // the number highlighted when the screen closed last (-1 none)
uint64_t ConfirmedAtMs();           // GetTickCount64() when it closed (0 none)

// The stage of the level that is loaded
int LoadedStage();                  // BP_ST<number> number of the last fight level (0 none yet)
uint32_t NoStageCounter();           // goes up each time a fight level ended its search without finding any stage
uint32_t FoundCounter();            // goes up by one every time a stage is found
uint64_t LevelStartMs();            // GetTickCount64() when that fight level started
uint64_t FoundAtMs();               // GetTickCount64() when its stage was found
std::string WorldName();            // the level the game is in now ("Boot", "PolarisBattlePL" ...)

// NAME PROBE: after a fight level has loaded a stage the mod cannot name, it looks (a slice per frame, about 2 seconds) through the engine's objects for
// objects whose name carries the stage's number the way the manager does ("...ST22..."). The names it finds are handed to the UI, which looks for a stage name in them.
bool StartNameProbe(int stageNumber, const std::vector<std::string>& signatures = {});   // begin (false = not started, e.g. another search is running). 'signatures' are object names to look for as well (lower case): the stage mod check
std::vector<std::string> NameProbeSigHits();   // which of the signatures were found (lower case)
bool NameProbeRunning();
uint32_t NameProbeDone();               // goes up by one each time a probe has finished
int NameProbeStage();                   // the stage number it looked for
std::vector<std::string> NameProbeNames();   // what it found (at most 300 names, once each)

std::string Status();               // one short line for the tab and the diagnostics

} // namespace t8e::StageWatch
