#include "Engine/game/Gameplay.h"

#include <algorithm>
#include <cstring>

#include "Engine/core/Diagnostics.h"
#include "Engine/core/Hook.h"
#include "Engine/core/Memory.h"
#include "Engine/game/Unreal.h"

namespace t8e {

using TekkenTickHook = Hook<void(double deltaSeconds), 4>;
using FightStartHook = Hook<void(void*, void*, void*), 0>;

Gameplay::Gameplay(void* tekkenTick, void* fightStart, void* playersBase) : m_playersBase(playersBase)
{
    // 0x1800700d0
    m_tickHook = std::make_shared<TekkenTickHook>(tekkenTick, [this](TekkenTickHook::Function original, double dt) {
        Diagnostics::Fps().TekkenTicks++;
        if (!m_engaged.load(std::memory_order_relaxed)) { // nothing needs the fixed steps: the game runs exactly as it would without the mod
            m_wasEngaged = false;
            m_accumulator = 0.0;
            original(dt);
            m_playersValidCached.store(PlayersValid(), std::memory_order_relaxed);
            Frame.Emit(dt);
            return;
        }
        if (!m_wasEngaged) { // just switched on: start the steps from a clean state
            m_wasEngaged = true;
            m_accumulator = 0.0;
            m_world = nullptr;
        }
        dt = std::clamp(dt, 0.0, MaxStepsPerFrame * GameplayStepSeconds) * m_speed; // time beyond that is dropped
        if (const void* world = unreal::GetWorld(); world != m_world) {
            m_world = world;
            m_tick += 2; // new scene: interpolation histories restart
            dt = (std::min)(dt, GameplayStepSeconds);
        }
        m_accumulator += dt;
        if (m_accumulator >= GameplayStepSeconds)
            Publish(1.0f); // transforms written during a step are its end state
        while (m_accumulator >= GameplayStepSeconds) {
            if (m_active) {
                original(GameplayStepSeconds);
                m_playersValidCached.store(PlayersValid(), std::memory_order_relaxed);
                Diagnostics::Fps().GameplaySteps++;
                ++m_tick;
                Publish(1.0f);
                GameplayStep.Emit();
            }
            m_accumulator -= GameplayStepSeconds;
        }
        // The game clock's leftover time places this whole frame between the last two steps.
        Publish(static_cast<float>((std::min)(m_accumulator / GameplayStepSeconds, 1.0)));
        Frame.Emit(dt);
    });

    if (fightStart)
        m_fightStartHook = std::make_shared<FightStartHook>(
            fightStart, [this](FightStartHook::Function original, void* a, void* b, void* c) {
                original(a, b, c);
                if (PlayersValid()) // FUN_18006fec0
                    FightStart.Emit();
            });
}

Gameplay::~Gameplay() = default;

bool Gameplay::PlayersValid() const
{
    if (!m_playersBase)
        return false;
    for (int64_t offset : { 0x30, 0x38 }) {
        auto slot = FollowPointerChain(reinterpret_cast<uintptr_t>(m_playersBase), { 0, offset });
        auto player = slot ? SafeRead<uintptr_t>(*slot) : std::nullopt;
        if (!player || !*player || !IsReadable(reinterpret_cast<void*>(*player), 0x4000))
            return false;
    }
    return true;
}

void Gameplay::Publish(float alpha)
{
    uint32_t bits;
    std::memcpy(&bits, &alpha, sizeof bits);
    m_visual.store((static_cast<uint64_t>(m_tick) << 32) | bits, std::memory_order_release);
}

Gameplay::VisualFrame Gameplay::Visual() const
{
    const uint64_t packed = m_visual.load(std::memory_order_acquire);
    VisualFrame frame;
    frame.Tick = static_cast<uint32_t>(packed >> 32);
    const uint32_t bits = static_cast<uint32_t>(packed);
    std::memcpy(&frame.Alpha, &bits, sizeof bits);
    return frame;
}

} // namespace t8e
