#pragma once
// Gets online matchmaking going again when the game waits forever for a failed session to be torn down.
// OFF by default. The game's function is only hooked the first time the switch is turned on, and unhooked again when it is turned off.

#include <atomic>
#include <chrono>
#include <cstdint>

#include "Engine/mods/Mod.h"

namespace t8e {

// The game's matchmaking state machine; only what is read here is named.
struct MatchmakingState {
    const uint8_t* const* VTable; // destroy, enter, update, event
    bool Done;                    // state 10: the session is gone
};
struct MatchmakingNode { // std::map<int, MatchmakingState*> of the MSVC runtime
    MatchmakingNode *Left, *Parent, *Right;
    bool Black, IsNil;
    alignas(8) int Id;
    MatchmakingState* State;
};
struct MatchmakingMachine {
    MatchmakingNode* Head;
    size_t Count;
    uint8_t Reserved[0x18]; // new in the Dec 2026 game build: three more fields sit here (the function reads Current at +0x28)
    int Current; // the state whose enter function has run
    bool HasCurrent;
};

class MatchmakingRecovery : public Mod {
public:
    using Clock = std::chrono::steady_clock;
    explicit MatchmakingRecovery(void* runState); // void run(machine, result, state, task), once per gameplay step
    ~MatchmakingRecovery() override;
    const char* SettingsKey() const override { return "matchmaking"; }
    void Load(const YAML::Node& section) override;
    void Save(YAML::Node section) const override;

    bool Available() const { return m_target != nullptr; }
    bool Enabled() const { return m_enabled.load(); }
    void SetEnabled(bool enabled);         // render thread
    int Fixes() const { return m_fixes.load(); } // how many stuck searches were restarted since the game started
    void OnState(MatchmakingMachine& machine, int state, Clock::time_point now); // before every run; on one of the game's fibers

private:
    bool Install();
    static constexpr int TearingDown = 10;
    void* m_target = nullptr;
    bool m_hooked = false;       // the hook exists (created on first use)
    std::atomic<bool> m_enabled { false };
    std::atomic<int> m_fixes { 0 };
    int m_state = -1;
    bool m_finishedEarly = false;
    Clock::time_point m_entered;
};

} // namespace t8e
