#pragma once
// Runs AMD's FSR 4 DLL in place of the game's FSR 2, with the same inputs. Falls back to FSR 2 on any failure.

#include <windows.h>

#include <atomic>
#include <chrono>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include "Engine/render/Fsr2Types.h"

struct ID3D12GraphicsCommandList;
struct ID3D12QueryHeap;
struct ID3D12Resource;

namespace t8e {

class FsrUpscaler {
public:
    FsrUpscaler();
    ~FsrUpscaler();

    bool GameSupported() const;   // the game has the FSR 2 functions
    void SetEnabled(bool enabled);   // the first time it is switched on, the game's FSR 2 functions are hooked
    void SetRatio(float ratio) { m_ratio = ratio; }             // display size / render size, 1 = native AA
    void SetSharpness(float sharpness) { m_sharpness = sharpness; } // 0..1, 0 = no sharpening pass
    std::string Status(); // one line for the menu
    int RunningMajorVersion() const { return m_majorVersion; } // 4, 3, ...; 0 until it has run
    static int MajorVersion(const std::string& name);          // of "4.1.2" or "FSR 4.1.2 *"
    bool CalledWithin(std::chrono::milliseconds time) const; // whether the game used its FSR 2 that recently

private:
    struct Context {
        void* Game = nullptr; // the game's FSR 2 context this one stands in for
        void* Ffx = nullptr;  // ffxContext
        uint32_t Flags = 0;
        fsr2::Size MaxRenderSize {}, DisplaySize {};
        bool Failed = false;
    };
    struct Retired {
        void* Ffx;
        uint64_t Frame;
    };

    void OnCreate(void* game, const fsr2::ContextDescription& description);
    void OnDestroy(void* game);
    bool OnDispatch(void* game, const fsr2::DispatchDescription& d); // false = let FSR 2 run
    void Install();
    bool LoadDll();
    bool CreateContext(Context& context, const fsr2::DispatchDescription& d);
    void Retire(Context& context);
    void SetStatus(std::string status);
    void BeginTimer(ID3D12GraphicsCommandList* list); // diagnostics: FSR's GPU time
    void EndTimer(ID3D12GraphicsCommandList* list);

    std::atomic<bool> m_enabled { false };
    std::atomic<std::chrono::steady_clock::rep> m_lastCall { 0 };
    std::atomic<int> m_majorVersion { 0 };
    std::atomic<float> m_ratio { 1.0f }, m_sharpness { 0.0f };

    std::mutex m_mutex; // everything below: the game's render threads and the menu
    std::vector<Context> m_contexts;
    std::vector<Retired> m_retired; // destroyed once the GPU can't be using them any more
    uint64_t m_frame = 0;
    struct {
        ID3D12QueryHeap* Heap = nullptr;
        ID3D12Resource* Readback = nullptr;
        const uint64_t* Values = nullptr;
        double TicksPerMs = 0, Sum = 0, Max = 0;
        uint64_t Slot = 0, Samples = 0;
        std::chrono::steady_clock::time_point LastLog;
    } m_timer;
    HMODULE m_dll = nullptr;
    bool m_dllTried = false;
    bool m_installed = false;
    std::string m_status, m_version;

    std::shared_ptr<void> m_createHook, m_destroyHook, m_dispatchHook, m_ratioHook;
};

} // namespace t8e
