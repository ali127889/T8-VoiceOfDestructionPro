#pragma once
// Logging for the engine part of the mod: LOG_F(level, "text %d", x).
// Lines go to a short list in memory (shown on the Engine & FPS tab) and, only when the ENGINE log is switched on, to t8engine.log
// through the mod's helper thread (never written on the game's own threads).
#include <string>
#include <vector>

namespace t8e {

void LogLine(const char* level, const char* fmt, ...);
std::vector<std::string> LogRecent();                         // newest last, at most 60 lines
extern void (*g_logSink)(const std::string& line);            // set by the mod: writes one line to the log file when that log is on

} // namespace t8e

#define LOG_F(level, ...) ::t8e::LogLine(#level, __VA_ARGS__)
