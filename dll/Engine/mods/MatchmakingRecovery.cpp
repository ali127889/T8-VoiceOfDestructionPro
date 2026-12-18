#include "Engine/mods/MatchmakingRecovery.h"

#include <windows.h>

#include <cstddef>
#include <cstring>

#include "Engine/core/Hook.h"
#include "Engine/core/Log.h"
#include "Engine/core/Yaml.h"

namespace t8e {

static_assert(offsetof(MatchmakingState, Done) == 0x8 && offsetof(MatchmakingNode, IsNil) == 0x19
              && offsetof(MatchmakingNode, Id) == 0x20 && offsetof(MatchmakingNode, State) == 0x28
              && offsetof(MatchmakingMachine, Current) == 0x28 && offsetof(MatchmakingMachine, HasCurrent) == 0x2C);

constexpr auto TearDownTimeout = std::chrono::seconds(8); // it takes well under 3 s when it works
constexpr size_t UpdateSlot = 2;
// if (Done) { Done = false; ... return event 21; }
constexpr uint8_t TearDownUpdate[] = { 0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x80, 0x79, 0x08, 0x00,
                                       0x48, 0x8B, 0xDA, 0x74, 0x21, 0xC6, 0x41, 0x08, 0x00 };

static MatchmakingRecovery* g_instance;
static void* g_original = nullptr; // the game's function (set by MinHook)

// Called from the stub below with the game's own first three arguments.
static void __cdecl BeforeState(MatchmakingMachine* machine, void*, int state)
{
    if (MatchmakingRecovery* self = g_instance; self && machine)
        self->OnState(*machine, state, MatchmakingRecovery::Clock::now());
}

// The game cancels tasks by throwing through this function, so no frame of ours may stay on the stack: the stub
// calls BeforeState and then JUMPS to the game's function. Visual Studio has no inline assembly for x64,
// so the few instructions are written as bytes into a small block of memory.
static void* MakeStub()
{
    uint8_t* p = static_cast<uint8_t*>(VirtualAlloc(nullptr, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
    if (!p)
        return nullptr;
    size_t n = 0;
    auto put = [&](std::initializer_list<uint8_t> bytes) { for (uint8_t b : bytes) p[n++] = b; };
    auto put64 = [&](uint64_t v) { std::memcpy(p + n, &v, 8); n += 8; };
    put({ 0x51, 0x52, 0x41, 0x50, 0x41, 0x51 });       // push rcx, rdx, r8, r9
    put({ 0x48, 0x83, 0xEC, 0x28 });                   // sub rsp, 28h (shadow space, keeps the stack aligned)
    put({ 0x48, 0xB8 }); put64(reinterpret_cast<uint64_t>(&BeforeState)); // mov rax, BeforeState
    put({ 0xFF, 0xD0 });                               // call rax
    put({ 0x48, 0x83, 0xC4, 0x28 });                   // add rsp, 28h
    put({ 0x41, 0x59, 0x41, 0x58, 0x5A, 0x59 });       // pop r9, r8, rdx, rcx
    put({ 0x48, 0xB8 }); put64(reinterpret_cast<uint64_t>(&g_original)); // mov rax, &g_original
    put({ 0xFF, 0x20 });                               // jmp [rax]
    FlushInstructionCache(GetCurrentProcess(), p, n);
    return p;
}

static MatchmakingState* FindState(const MatchmakingMachine& machine, int id)
{
    constexpr int MaxDepth = 16;
    if (!machine.Head)
        return nullptr;
    const MatchmakingNode* node = machine.Head->Parent; // the root
    for (int depth = 0; node && !node->IsNil && depth < MaxDepth; ++depth) {
        if (node->Id == id)
            return node->State;
        node = node->Id < id ? node->Right : node->Left;
    }
    return nullptr;
}

static bool IsTearDown(const MatchmakingState* state)
{
    return state && std::memcmp(state->VTable[UpdateSlot], TearDownUpdate, sizeof TearDownUpdate) == 0;
}

MatchmakingRecovery::MatchmakingRecovery(void* runState) : m_target(runState) {}

MatchmakingRecovery::~MatchmakingRecovery()
{
    if (m_hooked) {
        MH_DisableHook(m_target);
        MH_RemoveHook(m_target);
    }
    if (g_instance == this)
        g_instance = nullptr;
}

// Hooked only once the switch is turned on for the first time.
bool MatchmakingRecovery::Install()
{
    if (m_hooked)
        return true;
    if (!m_target)
        return false;
    EnsureMinHookInitialized();
    void* stub = MakeStub();
    if (!stub)
        return false;
    g_instance = this;
    if (MH_CreateHook(m_target, stub, &g_original) != MH_OK) {
        LOG_F(WARNING, "Matchmaking fix could not be installed");
        g_instance = nullptr;
        return false;
    }
    m_hooked = true; // created disabled; SetEnabled switches it
    return true;
}

void MatchmakingRecovery::SetEnabled(bool enabled)
{
    if (enabled && !Install())
        enabled = false;
    if (m_hooked) {
        if (enabled)
            MH_EnableHook(m_target);
        else
            MH_DisableHook(m_target);
    }
    if (enabled != m_enabled.load())
        LOG_F(INFO, "Matchmaking fix %s", enabled ? "on" : "off");
    m_enabled = enabled;
}

void MatchmakingRecovery::Load(const YAML::Node& section)
{
    SetEnabled(Get(section, "Enabled", false));
}

void MatchmakingRecovery::Save(YAML::Node section) const
{
    section["Enabled"] = m_enabled.load();
}

void MatchmakingRecovery::OnState(MatchmakingMachine& machine, int state, Clock::time_point now)
{
    if (!m_enabled.load(std::memory_order_relaxed))
        return;
    const bool entering = !machine.HasCurrent || machine.Current != state;
    m_state = state;
    if (state != TearingDown)
        return;

    MatchmakingState* tearDown = FindState(machine, TearingDown);
    if (!IsTearDown(tearDown))
        return;
    if (entering) {
        m_finishedEarly = tearDown->Done; // the state is about to forget this
        m_entered = now;
        return;
    }
    if (tearDown->Done || !(m_finishedEarly || now - m_entered > TearDownTimeout))
        return;
    LOG_F(INFO, "Matchmaking was stuck after a failed connection (%s); searching again",
          m_finishedEarly ? "the session ended before the game waited for it" : "the session never reported its end");
    tearDown->Done = true; // what the missing event would have done
    ++m_fixes;
    m_finishedEarly = false;
    m_entered = now;
}

} // namespace t8e
