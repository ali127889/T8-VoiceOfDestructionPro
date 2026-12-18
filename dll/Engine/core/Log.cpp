#include "Engine/core/Log.h"

#include <cstdarg>
#include <cstdio>
#include <deque>
#include <mutex>

namespace t8e {

void (*g_logSink)(const std::string& line) = nullptr;

static std::mutex g_logMutex;
static std::deque<std::string> g_recent;

void LogLine(const char* level, const char* fmt, ...)
{
    char text[600];
    va_list args;
    va_start(args, fmt);
    vsnprintf(text, sizeof text, fmt, args);
    va_end(args);
    text[sizeof text - 1] = 0;
    std::string line = std::string(level) + ": " + text;
    {
        std::lock_guard lock(g_logMutex);
        g_recent.push_back(line);
        while (g_recent.size() > 60)
            g_recent.pop_front();
    }
    if (auto sink = g_logSink)
        sink(line);
}

std::vector<std::string> LogRecent()
{
    std::lock_guard lock(g_logMutex);
    return { g_recent.begin(), g_recent.end() };
}

} // namespace t8e
