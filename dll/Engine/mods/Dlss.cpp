#include "Engine/mods/Dlss.h"

#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>

#include "Engine/core/Log.h"
#include "Engine/game/Unreal.h"

namespace t8e {

constexpr const wchar_t* DlssEnable = L"r.NGX.DLSS.Enable";
constexpr const wchar_t* ScreenPercentage = L"r.ScreenPercentage";
constexpr uint8_t ModeOff = 0;
constexpr struct {
    uint8_t Mode; // UDLSSMode
    const char* Name;
} Qualities[] = { { 2, "DLAA" }, { 4, "Quality" }, { 5, "Balanced" }, { 6, "Performance" } };

// Only what differs.
static void SetVariable(const std::wstring& name, float value)
{
    if (std::fabs(unreal::GetConsoleFloat(name) - value) > 0.05f)
        unreal::ExecuteConsoleCommand(name + L" " + std::to_wstring(value));
}

static void SetMode(uint8_t mode)
{
    struct {
        void* WorldContextObject;
        uint8_t Mode;
    } params { unreal::GetWorld(), mode };
    static unreal::FunctionRef ref { "DLSSLibrary", "SetDLSSMode" };
    unreal::CallFunction(nullptr, ref, &params);
}

static bool IsModeSupported(uint8_t mode)
{
    struct {
        uint8_t Mode;
        bool ReturnValue;
    } params { mode, false };
    static unreal::FunctionRef ref { "DLSSLibrary", "IsDLSSModeSupported" };
    unreal::CallFunction(nullptr, ref, &params);
    return params.ReturnValue;
}

static std::atomic<bool> g_checked { false }, g_present { false };
static std::atomic<int> g_reason { -1 };
bool Dlss::PluginChecked() { return g_checked.load(); }
bool Dlss::PluginPresent() { return g_present.load(); }
int Dlss::SupportReason() { return g_reason.load(); }

bool Dlss::IsSupported()
{
    g_checked = true;
    if (!unreal::FindClass("DLSSLibrary", false)) {
        g_present = false;
        return false;
    }
    g_present = true;
    struct {
        bool ReturnValue;
    } supported { false };
    static unreal::FunctionRef isSupported { "DLSSLibrary", "IsDLSSSupported" };
    unreal::CallFunction(nullptr, isSupported, &supported);
    struct {
        uint8_t ReturnValue;
    } reason { 0 };
    static unreal::FunctionRef query { "DLSSLibrary", "QueryDLSSSupport" };
    unreal::CallFunction(nullptr, query, &reason);
    g_reason = reason.ReturnValue;
    LOG_F(INFO, "DLSS %s (UDLSSSupport %d)", supported.ReturnValue ? "is supported" : "is not supported", reason.ReturnValue);
    return supported.ReturnValue;
}

void Dlss::Apply(int quality, bool restart)
{
    if (!restart && !m_saved.empty() && unreal::GetConsoleInt(DlssEnable) == 1
        && std::fabs(unreal::GetConsoleFloat(ScreenPercentage) - m_screenPercentage) < 0.05f)
        return;
    if (m_saved.empty())
        for (const wchar_t* name : { L"r.FidelityFX.FSR2.Enabled", L"r.XeSS.Enabled", L"r.TemporalAA.Upsampling",
                                     L"r.TemporalAA.Upscaler", DlssEnable, ScreenPercentage })
            m_saved.push_back({ name, unreal::GetConsoleFloat(name) });

    const auto& wanted = Qualities[quality];
    std::string status;
    if (!IsModeSupported(wanted.Mode)) {
        status = std::string("DLSS ") + wanted.Name + " is not supported on this GPU.";
    } else {
        SetVariable(L"r.FidelityFX.FSR2.Enabled", 0);
        SetVariable(L"r.XeSS.Enabled", 0);
        SetVariable(L"r.TemporalAA.Upsampling", 1);
        SetVariable(L"r.TemporalAA.Upscaler", 1);
        SetMode(wanted.Mode); // also sets r.ScreenPercentage
        SetVariable(DlssEnable, 1);
        m_screenPercentage = unreal::GetConsoleFloat(ScreenPercentage);
        char text[96];
        std::snprintf(text, sizeof text, "DLSS %s, rendering at %.0f%%", wanted.Name, m_screenPercentage);
        status = text;
    }
    LOG_F(INFO, "%s", status.c_str());
    std::lock_guard lock(m_statusMutex);
    m_status = status;
}

void Dlss::Restore()
{
    if (m_saved.empty())
        return;
    SetMode(ModeOff);
    for (const SavedVariable& v : m_saved)
        SetVariable(v.Name, v.Value);
    m_saved.clear();
}

std::string Dlss::Status()
{
    std::lock_guard lock(m_statusMutex);
    return m_status;
}

} // namespace t8e
