#pragma once
// An event: listeners are called in connection order and may disconnect while it is emitted.
// The list is copied only when a listener is added or removed, so emitting once per frame allocates nothing.

#include <functional>
#include <memory>
#include <mutex>
#include <vector>

namespace t8e {

template <typename... Args>
class Signal {
public:
    using Listener = std::function<void(Args...)>;

    int Connect(Listener listener)
    {
        std::lock_guard lock(m_mutex);
        auto next = std::make_shared<std::vector<Entry>>(*m_listeners);
        next->push_back({ ++m_nextId, std::move(listener) });
        m_listeners = std::move(next);
        return m_nextId;
    }

    void Disconnect(int id)
    {
        std::lock_guard lock(m_mutex);
        auto next = std::make_shared<std::vector<Entry>>(*m_listeners);
        std::erase_if(*next, [id](const auto& entry) { return entry.Id == id; });
        m_listeners = std::move(next);
    }

    void Emit(Args... args)
    {
        std::shared_ptr<const std::vector<Entry>> snapshot;
        {
            std::lock_guard lock(m_mutex);
            snapshot = m_listeners;
        }
        for (const auto& entry : *snapshot)
            entry.Function(args...);
    }

private:
    struct Entry {
        int Id;
        Listener Function;
    };
    std::mutex m_mutex;
    std::shared_ptr<const std::vector<Entry>> m_listeners = std::make_shared<std::vector<Entry>>();
    int m_nextId = 0;
};

} // namespace t8e
