#pragma once
// STAGE RESEARCH (a tool, not a feature): finds out how the game's stage select works. While it runs it looks for engine objects with "stage" in their
// class or name, and writes what it finds, and every later change of their numbers, to the engine log (t8engine.log, lines start with "STAGE").
// Nothing is changed in the game: it only reads. OFF at every game start, never saved. Render thread only (the stage select screen has no game-thread tick).

#include <string>

namespace t8e::StageProbe {

void Start();            // begin watching (also does one dump)
void Stop();
bool Running();
void DumpNow();          // one full report of the stage objects and their classes, even when not watching
void OnPresent();        // once per rendered frame; does nothing when off
std::string Status();    // one short line for the tab and the diagnostics

} // namespace t8e::StageProbe
