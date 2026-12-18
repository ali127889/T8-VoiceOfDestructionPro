#include "Engine/mods/Upscaling.h"

#include <algorithm>
#include <iterator>

#include "Engine/core/Log.h"
#include "Engine/core/Yaml.h"
#include "Engine/game/Unreal.h"

namespace t8e {

constexpr float QualityRatios[] = { 1.0f, 1.5f, 1.7f, 2.0f };
// The game skips FSR 2 at exactly full resolution, so native AA renders a hair below it; later steps only if needed.
constexpr float NativeRatios[] = { 1.005f, 1.02f, 1.05f };

static void SetVariable(const wchar_t* name, int value)
{
    unreal::ExecuteConsoleCommand(std::wstring(name) + L" " + std::to_wstring(value));
}

constexpr const wchar_t* ReactiveMask = L"r.FidelityFX.FSR2.CreateReactiveMask";

Upscaling::Upscaling(GameThread& gameThread, Gameplay& gameplay, std::shared_ptr<FsrUpscaler> upscaler)
    : m_gameThread(gameThread), m_gameplay(gameplay), m_upscaler(std::move(upscaler))
{
    gameplay.Frame.Connect([this](double) { CheckRunning(); });
}

void Upscaling::ApplyRatio()
{
    const int quality = m_quality;
    m_upscaler->SetRatio(quality == 0 ? NativeRatios[m_nativeStep] : QualityRatios[quality]);
}

// FSR 4 doesn't need the mask, which costs a GPU pass; FSR 3.1 uses it against ghosting.
void Upscaling::UpdateReactiveMask()
{
    const bool unneeded = m_enabled && !m_useDlss && m_upscaler->RunningMajorVersion() >= 4;
    if (unneeded && m_savedReactiveMask < 0) {
        m_savedReactiveMask = unreal::GetConsoleInt(ReactiveMask);
        if (m_savedReactiveMask != 0)
            SetVariable(ReactiveMask, 0);
    } else if (!unneeded && m_savedReactiveMask >= 0) {
        if (m_savedReactiveMask != 0)
            SetVariable(ReactiveMask, m_savedReactiveMask);
        m_savedReactiveMask = -1;
    }
}

void Upscaling::CheckRunning()
{
    UpdateReactiveMask();
    const bool settled = std::chrono::steady_clock::now() - m_applied > std::chrono::seconds(2);
    if (!m_enabled || m_useDlss || !m_upscaler->GameSupported() || m_saved.empty() || !settled
        || !m_gameplay.PlayersValidCached() || m_quality != 0
        || m_upscaler->CalledWithin(std::chrono::seconds(1)) || m_nativeStep + 1 >= std::size(NativeRatios))
        return;
    ++m_nativeStep;
    LOG_F(INFO, "FSR: the game isn't calling FSR 2; trying ratio %.4f", NativeRatios[m_nativeStep]);
    m_applied = std::chrono::steady_clock::now();
    ApplyRatio();
    Apply(true);
}

void Upscaling::Load(const YAML::Node& section)
{
    m_useDlss = Dlss::IsSupported();
    m_enabled = Get(section, "Enabled", false) && (m_useDlss || m_upscaler->GameSupported());
    m_quality = std::clamp(Get(section, "Quality", 0), 0, 3);
    m_sharpness = std::clamp(Get(section, "Sharpness", 0.0f), 0.0f, 1.0f);
    m_upscaler->SetSharpness(m_sharpness);
    ApplyRatio();
    m_upscaler->SetEnabled(m_enabled && !m_useDlss);
}

void Upscaling::Save(YAML::Node section) const
{
    section["Enabled"] = m_enabled.load();
    section["Quality"] = m_quality;
    section["Sharpness"] = m_sharpness;
}

void Upscaling::SetQuality(int quality)
{
    m_quality = std::clamp(quality, 0, 3);
    ApplyRatio();
    Apply(true);
}

void Upscaling::SetSharpness(float sharpness)
{
    m_sharpness = std::clamp(sharpness, 0.0f, 1.0f);
    m_upscaler->SetSharpness(m_sharpness);
}

std::string Upscaling::StatusText()
{
    return m_useDlss ? m_dlss.Status() : m_upscaler->Status();
}

void Upscaling::SetEnabled(bool enabled)
{
    if (enabled == m_enabled)
        return;
    m_enabled = enabled;
    m_upscaler->SetEnabled(enabled && !m_useDlss);
    if (enabled)
        Apply(true);
    else
        m_gameThread.Run([this] { m_useDlss ? m_dlss.Restore() : RestoreFsr(); });
}

void Upscaling::Apply(bool restart)
{
    if (!m_enabled)
        return;
    m_gameThread.Run([this, restart] {
        if (!m_enabled)
            return;
        if (m_useDlss)
            m_dlss.Apply(m_quality, restart);
        else
            ApplyFsr(restart);
    });
}

void Upscaling::RestoreFsr()
{
    for (const SavedVariable& v : m_saved)
        SetVariable(v.Name.c_str(), v.Value);
    m_saved.clear();
}

void Upscaling::ApplyFsr(bool restart)
{
    if (!restart && unreal::GetConsoleInt(L"r.FidelityFX.FSR2.Enabled") == 1 && !m_saved.empty())
        return;
    m_applied = std::chrono::steady_clock::now();
    if (m_saved.empty())
        for (const wchar_t* name : { L"r.FidelityFX.FSR2.Enabled", L"r.XeSS.Enabled", L"r.TemporalAA.Upsampling",
                                     L"r.TemporalAA.Upscaler", L"r.FidelityFX.FSR2.QualityMode" })
            m_saved.push_back({ name, unreal::GetConsoleInt(name) });
    SetVariable(L"r.XeSS.Enabled", 0);
    SetVariable(L"r.TemporalAA.Upsampling", 1);
    SetVariable(L"r.TemporalAA.Upscaler", 1);
    // The plugin recalculates the render resolution when these change, so make sure that they do.
    SetVariable(L"r.FidelityFX.FSR2.Enabled", 0);
    SetVariable(L"r.FidelityFX.FSR2.QualityMode", 2);
    SetVariable(L"r.FidelityFX.FSR2.QualityMode", 1);
    SetVariable(L"r.FidelityFX.FSR2.Enabled", 1);
}

} // namespace t8e
