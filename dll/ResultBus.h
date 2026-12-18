#pragma once
// A few numbers the combat overlay (d3d12hook.cpp) reads from the game every frame, handed over to the MATCHES & HISTORY chapter
// (results research log, automatic result detection, side-detect comparison). Nothing here is sent anywhere.
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <sstream>
#include <map>
#include <mutex>
#include <string>
#include <thread>
#include <cstdint>
namespace resbus {
    inline std::atomic<bool> wanted{false};                // the menu wants the readings (research log or automatic results are on)
    inline std::atomic<bool> valid{false};                 // both fighters were read this frame
    inline std::atomic<int> frame{-1}, ch[2] = {{-1}, {-1}}, mv[2] = {{-1}, {-1}}, dmg[2] = {{0}, {0}};
    inline std::atomic<int> memSlot{-1};                   // my side, from game memory (0 = P1, 1 = P2, -1 unknown), before any swap
    inline std::atomic<uint64_t> serial{0};                // goes up with every new sample
    inline void Publish(int fr, int c0, int m0, int d0, int c1, int m1, int d1) { frame = fr; ch[0] = c0; mv[0] = m0; dmg[0] = d0; ch[1] = c1; mv[1] = m1; dmg[1] = d1; valid = true; ++serial; }
}
