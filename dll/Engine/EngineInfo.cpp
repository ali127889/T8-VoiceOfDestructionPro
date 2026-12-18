#include "Engine/EngineInfo.h"

#include <windows.h>

#include <dxgi1_4.h>
#include <psapi.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <mutex>
#include <thread>

#include "Engine/core/Paths.h"

#pragma comment(lib, "version.lib")
#pragma comment(lib, "psapi.lib")

namespace t8e::Info {

static std::atomic<bool> g_active { false };
static std::atomic<float> g_screenPct { 0.0f };
static std::atomic<uint64_t> g_gameTicks { 0 };

void SetActive(bool active)
{
    g_active.store(active, std::memory_order_relaxed);
}
bool Active()
{
    return g_active.load(std::memory_order_relaxed);
}
void SetScreenPercentage(float percent)
{
    g_screenPct.store(percent, std::memory_order_relaxed);
}
float ScreenPercentage()
{
    return g_screenPct.load(std::memory_order_relaxed);
}
void OnGameTick()
{
    g_gameTicks.fetch_add(1, std::memory_order_relaxed);
}

// ---- frame times -------------------------------------------------------------------------------------------------
constexpr int RingSize = 1024;
static float g_ring[RingSize];      // render thread only
static uint64_t g_ringCount = 0;
static double g_lastPresent = 0;

static double Seconds()
{
    static const double frequency = [] {
        LARGE_INTEGER f;
        QueryPerformanceFrequency(&f);
        return static_cast<double>(f.QuadPart);
    }();
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return static_cast<double>(t.QuadPart) / frequency;
}

void OnPresent()
{
    const double now = Seconds();
    if (g_lastPresent > 0.0) {
        const double gap = now - g_lastPresent;
        if (gap < 0.0005) // a second Present hook for the same frame
            return;
        if (gap < 2.0) // a long pause (loading, alt-tab) is not a frame time
            g_ring[g_ringCount++ % RingSize] = static_cast<float>(gap * 1000.0);
    }
    g_lastPresent = now;
}

FrameStats Frames()
{
    FrameStats s;
    const uint64_t have = (std::min<uint64_t>)(g_ringCount, RingSize);
    if (have < 5)
        return s;
    const double now = Seconds();
    if (g_lastPresent > 0.0 && now - g_lastPresent > 1.0) // no frames for a second: nothing to show
        return s;
    // the last second
    double sum = 0;
    int n = 0;
    for (uint64_t i = 0; i < have && sum < 1000.0; ++i) {
        sum += g_ring[(g_ringCount - 1 - i) % RingSize];
        ++n;
    }
    s.ms = static_cast<float>(sum / n);
    s.fps = s.ms > 0 ? 1000.0f / s.ms : 0;
    // the last few seconds (up to 600 frames)
    const int window = static_cast<int>((std::min<uint64_t>)(have, 600));
    static float copy[600];
    for (int i = 0; i < window; ++i)
        copy[i] = g_ring[(g_ringCount - 1 - i) % RingSize];
    const auto averageOfWorst = [&](double fraction) {
        const int k = (std::max)(1, static_cast<int>(std::ceil(window * fraction)));
        std::nth_element(copy, copy + (k - 1), copy + window, [](float a, float b) { return a > b; });
        double total = 0;
        for (int i = 0; i < k; ++i)
            total += copy[i];
        const double ms = total / k;
        return ms > 0 ? static_cast<float>(1000.0 / ms) : 0.0f;
    };
    s.low1 = averageOfWorst(0.01);
    s.low01 = averageOfWorst(0.001);
    s.worstMs = *std::max_element(copy, copy + window);
    // game ticks per second
    static uint64_t lastTicks = 0;
    static double lastAt = 0, rate = 0;
    if (lastAt == 0.0) {
        lastAt = now;
        lastTicks = g_gameTicks.load(std::memory_order_relaxed);
    } else if (now - lastAt >= 1.0) {
        const uint64_t ticks = g_gameTicks.load(std::memory_order_relaxed);
        rate = static_cast<double>(ticks - lastTicks) / (now - lastAt);
        lastTicks = ticks;
        lastAt = now;
    }
    s.ticksPerSec = static_cast<float>(rate);
    s.valid = true;
    return s;
}

int Graph(float* out, int max)
{
    const int n = static_cast<int>((std::min<uint64_t>)((std::min<uint64_t>)(g_ringCount, RingSize), static_cast<uint64_t>(max)));
    for (int i = 0; i < n; ++i)
        out[i] = g_ring[(g_ringCount - n + i) % RingSize];
    return n;
}

// ---- the computer ------------------------------------------------------------------------------------------------
static uint64_t FileTimeToU64(const FILETIME& t)
{
    return (static_cast<uint64_t>(t.dwHighDateTime) << 32) | t.dwLowDateTime;
}

static IDXGIAdapter3* PickAdapter()
{
    static std::mutex mutex; // the render thread and the version lookup thread both ask
    std::lock_guard lock(mutex);
    static IDXGIAdapter3* adapter = nullptr;
    static bool tried = false;
    if (tried)
        return adapter;
    tried = true;
    IDXGIFactory1* factory = nullptr;
    if (FAILED(CreateDXGIFactory1(__uuidof(IDXGIFactory1), reinterpret_cast<void**>(&factory))) || !factory)
        return nullptr;
    SIZE_T best = 0;
    for (UINT i = 0;; ++i) {
        IDXGIAdapter1* a = nullptr;
        if (factory->EnumAdapters1(i, &a) == DXGI_ERROR_NOT_FOUND)
            break;
        DXGI_ADAPTER_DESC1 d {};
        if (SUCCEEDED(a->GetDesc1(&d)) && !(d.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) && d.DedicatedVideoMemory >= best) {
            IDXGIAdapter3* a3 = nullptr;
            if (SUCCEEDED(a->QueryInterface(__uuidof(IDXGIAdapter3), reinterpret_cast<void**>(&a3))) && a3) {
                if (adapter)
                    adapter->Release();
                adapter = a3;
                best = d.DedicatedVideoMemory;
            }
        }
        a->Release();
    }
    factory->Release();
    return adapter;
}

Computer SampleComputer()
{
    Computer c;
    static uint64_t lastProc = 0;
    static double lastWall = 0;
    FILETIME create, exit, kernel, user;
    if (GetProcessTimes(GetCurrentProcess(), &create, &exit, &kernel, &user)) {
        const uint64_t proc = FileTimeToU64(kernel) + FileTimeToU64(user); // 100 ns units
        const double wall = Seconds();
        if (lastWall > 0.0 && wall > lastWall) {
            SYSTEM_INFO si;
            GetSystemInfo(&si);
            const double cores = (std::max<DWORD>)(1, si.dwNumberOfProcessors);
            c.cpuPct = static_cast<float>(std::clamp((static_cast<double>(proc - lastProc) / 1e7) / ((wall - lastWall) * cores) * 100.0, 0.0, 100.0));
            c.ok = true;
        }
        lastProc = proc;
        lastWall = wall;
    }
    PROCESS_MEMORY_COUNTERS pmc {};
    if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof pmc))
        c.memoryMb = static_cast<float>(pmc.WorkingSetSize / (1024.0 * 1024.0));
    if (IDXGIAdapter3* a = PickAdapter()) {
        DXGI_QUERY_VIDEO_MEMORY_INFO info {};
        if (SUCCEEDED(a->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &info))) {
            c.vramOk = true;
            c.vramUsedMb = static_cast<float>(info.CurrentUsage / (1024.0 * 1024.0));
            c.vramBudgetMb = static_cast<float>(info.Budget / (1024.0 * 1024.0));
        }
    }
    return c;
}

// ---- versions and the graphics card (one lookup, on its own thread) ----------------------------------------------
static std::mutex g_versionMutex;
static Versions g_versions;
static std::atomic<bool> g_versionStarted { false };

static std::string Narrow(const wchar_t* text)
{
    const int n = WideCharToMultiByte(CP_UTF8, 0, text, -1, nullptr, 0, nullptr, nullptr);
    if (n <= 1)
        return {};
    std::string out(static_cast<size_t>(n - 1), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text, -1, out.data(), n, nullptr, nullptr);
    return out;
}

// "310.2.1.0" of a file, empty when it has no version.
static std::string FileVersion(const std::wstring& path)
{
    DWORD handle = 0;
    const DWORD size = GetFileVersionInfoSizeW(path.c_str(), &handle);
    if (!size)
        return {};
    std::vector<char> data(size);
    if (!GetFileVersionInfoW(path.c_str(), 0, size, data.data()))
        return {};
    VS_FIXEDFILEINFO* fixed = nullptr;
    UINT len = 0;
    if (!VerQueryValueW(data.data(), L"\\", reinterpret_cast<void**>(&fixed), &len) || !fixed)
        return {};
    char text[64];
    std::snprintf(text, sizeof text, "%u.%u.%u.%u", HIWORD(fixed->dwFileVersionMS), LOWORD(fixed->dwFileVersionMS),
                  HIWORD(fixed->dwFileVersionLS), LOWORD(fixed->dwFileVersionLS));
    return text;
}

static std::string LowerName(const std::wstring& path)
{
    std::string name = Narrow(std::filesystem::path(path).filename().wstring().c_str());
    for (char& ch : name)
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return name;
}

static void GatherVersions()
{
    Versions v;
    // graphics card
    if (IDXGIAdapter3* a = PickAdapter()) {
        DXGI_ADAPTER_DESC1 d {};
        if (SUCCEEDED(a->GetDesc1(&d))) {
            v.gpu = Narrow(d.Description);
            v.vramMb = d.DedicatedVideoMemory / (1024ull * 1024ull);
            v.nvidia = d.VendorId == 0x10DE;
            v.vendor = d.VendorId == 0x10DE ? "NVIDIA" : d.VendorId == 0x1002 ? "AMD" : d.VendorId == 0x8086 ? "Intel" : "other";
        }
        LARGE_INTEGER umd {};
        if (SUCCEEDED(a->CheckInterfaceSupport(__uuidof(IDXGIDevice), &umd))) {
            const unsigned p1 = HIWORD(umd.HighPart), p2 = LOWORD(umd.HighPart), p3 = HIWORD(umd.LowPart), p4 = LOWORD(umd.LowPart);
            char text[96];
            if (v.nvidia)
                std::snprintf(text, sizeof text, "%u.%02u (Windows number %u.%u.%u.%u)", (p3 % 10) * 100 + p4 / 100, p4 % 100, p1, p2, p3, p4);
            else
                std::snprintf(text, sizeof text, "%u.%u.%u.%u", p1, p2, p3, p4);
            v.driver = text;
        }
    }
    // the game itself
    wchar_t exePath[MAX_PATH] {};
    GetModuleFileNameW(nullptr, exePath, MAX_PATH);
    {
        std::string ver = FileVersion(exePath);
        std::error_code ec;
        const auto when = std::filesystem::last_write_time(exePath, ec);
        std::string text = ver.empty() ? "no version in the file" : ver;
        if (!ec) {
            const auto sys = std::chrono::time_point_cast<std::chrono::seconds>(when - std::filesystem::file_time_type::clock::now() + std::chrono::system_clock::now());
            const std::time_t tt = std::chrono::system_clock::to_time_t(sys);
            std::tm tmv {};
            localtime_s(&tmv, &tt);
            char day[32];
            std::strftime(day, sizeof day, "%Y-%m-%d", &tmv);
            text += std::string(", file dated ") + day;
        }
        v.exe = text;
    }
    // files loaded in the game
    std::wstring dlssPath;
    {
        std::vector<HMODULE> mods(1024);
        DWORD needed = 0;
        if (EnumProcessModules(GetCurrentProcess(), mods.data(), static_cast<DWORD>(mods.size() * sizeof(HMODULE)), &needed)) {
            const size_t count = (std::min<size_t>)(mods.size(), needed / sizeof(HMODULE));
            for (size_t i = 0; i < count; ++i) {
                wchar_t path[MAX_PATH] {};
                if (!GetModuleFileNameW(mods[i], path, MAX_PATH))
                    continue;
                const std::string name = LowerName(path);
                const auto add = [&](std::string& to, const std::string& what) { to += (to.empty() ? "" : ", ") + what; };
                const std::string ver = FileVersion(path);
                const std::string label = name + (ver.empty() ? "" : " " + ver);
                if (name == "nvngx_dlss.dll") {
                    dlssPath = path;
                    v.dlssVersion = ver;
                    v.dlssWhere = 1;
                } else if (name.rfind("amd_fidelityfx", 0) == 0 || name.rfind("ffx_", 0) == 0)
                    add(v.ffx, label);
                else if (name.rfind("nvngx_", 0) == 0 || name.rfind("sl.", 0) == 0 || name.rfind("libxess", 0) == 0 || name.rfind("igxess", 0) == 0)
                    add(v.other, label);
            }
        }
    }
    // not loaded (DLSS loads only when it is used): look for the file in the game's folders, a few levels deep and for a short time
    if (dlssPath.empty()) {
        const auto stop = std::chrono::steady_clock::now() + std::chrono::seconds(4);
        std::error_code ec;
        std::filesystem::path root = std::filesystem::path(exePath).parent_path();
        for (int up = 0; up < 3 && root.has_parent_path(); ++up) // the exe sits in Binaries\Win64: go up to the game's main folder
            root = root.parent_path();
        size_t seen = 0;
        for (std::filesystem::recursive_directory_iterator it(root, std::filesystem::directory_options::skip_permission_denied, ec), end; !ec && it != end; it.increment(ec)) {
            if (++seen > 30000 || std::chrono::steady_clock::now() > stop || it.depth() > 9)
                break;
            if (it->is_regular_file(ec) && LowerName(it->path().wstring()) == "nvngx_dlss.dll") {
                dlssPath = it->path().wstring();
                break;
            }
        }
        if (!dlssPath.empty()) {
            v.dlssVersion = FileVersion(dlssPath);
            v.dlssWhere = 2;
        }
    }
    // this mod's AMD upscaler file
    {
        const std::wstring amd = Paths::FsrDll();
        std::error_code ec;
        if (!amd.empty() && std::filesystem::exists(amd, ec)) {
            const std::string ver = FileVersion(amd);
            v.amdFile = "found, version " + (ver.empty() ? std::string("unknown") : ver);
        } else
            v.amdFile = "not found (put amd_fidelityfx_upscaler_dx12.dll in T8FrameOfDestruction\\engine)";
    }
    v.ready = true;
    std::lock_guard lock(g_versionMutex);
    g_versions = std::move(v);
}

Versions GetVersions()
{
    if (!g_versionStarted.exchange(true))
        std::thread([] {
            try {
                GatherVersions();
            } catch (...) {
                std::lock_guard lock(g_versionMutex);
                g_versions.ready = true;
                g_versions.dlssVersion.clear();
            }
        }).detach();
    std::lock_guard lock(g_versionMutex);
    return g_versions;
}

} // namespace t8e::Info
