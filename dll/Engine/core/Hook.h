#pragma once
// A MinHook detour that calls a listener, which may call the original. Id keeps hooks with equal signatures apart.

#include "minhook/include/MinHook.h"

#include <functional>
#include <stdexcept>
#include <string>

#include "Engine/core/Log.h"

namespace t8e {

inline void EnsureMinHookInitialized()
{
    static bool initialized = [] {
        MH_STATUS status = MH_Initialize();
        if (status != MH_OK && status != MH_ERROR_ALREADY_INITIALIZED)
            LOG_F(ERROR, "MH_Initialize failed: %s", MH_StatusToString(status));
        return true;
    }();
    (void)initialized;
}

template <typename Signature, int Id = 0>
class Hook;

template <typename Ret, typename... Args, int Id>
class Hook<Ret(Args...), Id> {
public:
    using Function = Ret (*)(Args...);
    using Listener = std::function<Ret(Function original, Args... args)>;

    Hook(void* target, Listener listener) : m_target(target)
    {
        if (s_instance)
            throw std::logic_error("Can't create the same hook two times");
        if (!target)
            throw std::invalid_argument("Hook target is null");

        EnsureMinHookInitialized();
        s_instance = this;
        m_listener = std::move(listener);

        MH_STATUS status = MH_CreateHook(target, reinterpret_cast<void*>(&Detour),
                                         reinterpret_cast<void**>(&s_original));
        if (status == MH_OK)
            status = MH_EnableHook(target);
        if (status != MH_OK) {
            s_instance = nullptr;
            throw std::runtime_error(std::string("MinHook: ") + MH_StatusToString(status));
        }
    }

    ~Hook()
    {
        MH_DisableHook(m_target);
        MH_RemoveHook(m_target);
        s_instance = nullptr;
    }

    Hook(const Hook&) = delete;
    Hook& operator=(const Hook&) = delete;

    Function Original() const { return s_original; }

private:
    static Ret Detour(Args... args)
    {
        if (s_instance && s_instance->m_listener)
            return s_instance->m_listener(s_original, args...);
        return s_original(args...);
    }

    void* m_target;
    Listener m_listener;
    static inline Hook* s_instance = nullptr;
    static inline Function s_original = nullptr;
};

} // namespace t8e
