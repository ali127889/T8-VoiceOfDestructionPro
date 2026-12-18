#include "Engine/core/Paths.h"

#include <windows.h>

#include <filesystem>

namespace t8e::Paths {

static std::wstring g_directory;
static std::wstring g_modDirectory;

void Initialize(void* dllModule)
{
    wchar_t path[MAX_PATH];
    const DWORD length = GetModuleFileNameW(static_cast<HMODULE>(dllModule), path, MAX_PATH);
    std::wstring file(path, length);
    const size_t slash = file.find_last_of(L"\\/");
    g_modDirectory = slash == std::wstring::npos ? std::wstring() : file.substr(0, slash);
    g_directory = g_modDirectory + L"\\T8FrameOfDestruction\\engine";
    std::error_code ec;
    std::filesystem::create_directories(std::filesystem::path(g_directory), ec);
}

const std::wstring& EngineDirectory()
{
    return g_directory;
}

std::wstring PatternsCache()
{
    return g_directory + L"\\patterns.txt";
}

std::wstring FsrDll()
{
    // The engine folder first, then next to the mod itself.
    const std::wstring inEngine = g_directory + L"\\amd_fidelityfx_upscaler_dx12.dll";
    std::error_code ec;
    if (std::filesystem::exists(std::filesystem::path(inEngine), ec))
        return inEngine;
    return g_modDirectory + L"\\amd_fidelityfx_upscaler_dx12.dll";
}

std::string Narrow(const std::wstring& wide)
{
    if (wide.empty())
        return {};
    const int size = WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), static_cast<int>(wide.size()), nullptr, 0, nullptr, nullptr);
    std::string result(size, '\0');
    WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), static_cast<int>(wide.size()), result.data(), size, nullptr, nullptr);
    return result;
}

} // namespace t8e::Paths
