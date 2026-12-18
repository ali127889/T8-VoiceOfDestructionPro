#include "Engine/game/GameThread.h"

#include <windows.h>

#include "Engine/core/Hook.h"
#include "Engine/core/Log.h"
#include "Engine/game/Unreal.h"

namespace t8e {

using GameModeTickHook = Hook<void(void* gameMode, float deltaSeconds), 1>;

GameThread::GameThread(void* gameModeTick)
{
    m_hook = std::make_shared<GameModeTickHook>(
        gameModeTick, [this](GameModeTickHook::Function original, void* gameMode, float deltaSeconds) {
            original(gameMode, deltaSeconds);
            m_lastTick = GetTickCount64();
            RunQueuedTasks();
            PostTick.Emit();
        });
}

GameThread::~GameThread() = default;

void GameThread::RunTasksIfPaused()
{
    constexpr uint64_t PausedAfterMs = 250;
    if (const uint64_t last = m_lastTick; last && GetTickCount64() - last > PausedAfterMs)
        RunQueuedTasks();
}

void GameThread::Run(std::function<void()> task)
{
    std::lock_guard lock(m_mutex);
    m_tasks.push_back(std::move(task));
}

void GameThread::ExecuteConsoleCommand(std::wstring command)
{
    Run([command = std::move(command)] { unreal::ExecuteConsoleCommand(command); });
}

void GameThread::RunQueuedTasks()
{
    std::deque<std::function<void()>> tasks;
    {
        std::lock_guard lock(m_mutex);
        tasks.swap(m_tasks);
    }
    for (auto& task : tasks) {
        try {
            task();
        } catch (const std::exception& e) {
            LOG_F(ERROR, "Game thread task failed: %s", e.what());
        }
    }
}

} // namespace t8e
