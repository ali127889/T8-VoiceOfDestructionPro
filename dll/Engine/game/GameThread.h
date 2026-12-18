#pragma once
// Runs tasks on the game thread, the only place engine objects may be changed (AGameModeBase::Tick hook).

#include <atomic>
#include <cstdint>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <string>

#include "Engine/core/Signal.h"

namespace t8e {

class GameThread {
public:
    explicit GameThread(void* gameModeTick);
    ~GameThread();

    void Run(std::function<void()> task);
    void ExecuteConsoleCommand(std::wstring command);

    void RunTasksIfPaused(); // the GameMode doesn't tick while the game is paused

    Signal<> PostTick;

private:
    void RunQueuedTasks();

    std::atomic<uint64_t> m_lastTick { 0 }; // GetTickCount64()
    std::mutex m_mutex;
    std::deque<std::function<void()>> m_tasks;
    std::shared_ptr<void> m_hook;
};

} // namespace t8e
