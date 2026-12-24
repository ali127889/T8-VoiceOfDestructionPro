#pragma once
// GLASS FIX: some stage glass (for example the second floor of Descent into Subconscious) has a tint colour above 1.0, which overflows
// the picture with FSR 4 and other anti-aliasing methods (a white glow, black squares or shimmering). While a fight runs, a private
// copy of such a glass material is made for the mesh that uses it and its tint is scaled down to 1.0 (hue kept). Visual only: nothing
// the fight is calculated from is touched. Switching it off puts the game's own materials back. Game thread only (Gameplay::Frame).

#include <atomic>
#include <cstdint>
#include <map>
#include <string>
#include <unordered_map>

#include "Engine/game/Gameplay.h"
#include "Engine/game/ObjectScanner.h"
#include "Engine/game/Unreal.h"

namespace t8e {

class GlassFix {
public:
    explicit GlassFix(Gameplay& gameplay);
    void SetWanted(bool on) { m_wanted = on; }   // any thread
    std::string Status() const;                   // any thread: one short line

private:
    struct Entry {
        unreal::UObject* Original;  // the material the mesh had
        uint32_t OriginalIndex;
        unreal::UObject* Copy;      // our private copy now on the mesh
        uint32_t MeshIndex;
    };

    void Update();   // game thread, every rendered frame
    void Visit(unreal::UObject* mesh, uint32_t index);
    void Restore();

    Gameplay& m_gameplay;
    std::atomic<bool> m_wanted { false };
    std::atomic<int> m_count { 0 };
    std::atomic<int> m_costUs100 { 0 };   // average cost of one frame's scan, in 1/100 ms
    std::atomic<bool> m_unavailable { false };

    ObjectScanner m_scanner;   // everything below belongs to the game thread
    std::map<std::pair<unreal::UObject*, int>, Entry> m_fixed;
    std::unordered_map<uint64_t, bool> m_tintNames;
    const void* m_world = nullptr;
    bool m_scanning = false;
    int m_logged = 0;
};

} // namespace t8e
