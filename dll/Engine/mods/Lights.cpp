#include "Engine/mods/Lights.h"

#include <algorithm>
#include <cctype>
#include <string>

#include "Engine/core/Log.h"
#include "Engine/core/Memory.h"

namespace t8e {

using unreal::Field;
using unreal::FLinearColor;

constexpr uint32_t ScanSlice = 2048;
constexpr const char* ControllerClass = "BP_CharacterLightController_C";
static unreal::TArray<FLinearColor>* ReadableColors(unreal::UObject* controller, int offset)
{
    auto& colors = Field<unreal::TArray<FLinearColor>>(controller, offset);
    constexpr int MaxColors = 64;
    if (colors.Num <= 0 || colors.Num > MaxColors || colors.Num > colors.Max
        || !IsReadable(colors.Data, colors.Num * sizeof(FLinearColor)))
        return nullptr;
    return &colors;
}

Lights::Lights(Gameplay& gameplay) : m_gameplay(gameplay), m_scanner({ ControllerClass, "LightComponent" })
{
    gameplay.Frame.Connect([this](double) { Update(); });
}

void Lights::SetCharacterColor(bool enabled, const FLinearColor& color)
{
    std::lock_guard lock(m_colorMutex);
    m_color = color;
    m_wantColor = enabled;
}

void Lights::AddController(unreal::UObject* object, uint32_t index)
{
    Controller controller { object, index, {}, {} };
    const unreal::UClass* lightClass = unreal::FindClass("LightComponent");
    if (m_channelsOffset < 0)
        for (const unreal::PropertyInfo& p : unreal::PropertiesOf(lightClass, unreal::FindClass("SceneComponent")))
            if (p.Name == "LightingChannels")
                m_channelsOffset = p.Offset;
            else if (p.Name == "bAffectTranslucentLighting")
                m_translucentOffset = p.Offset;
    std::string parts, arrays;
    for (const unreal::PropertyInfo& p : unreal::PropertiesOf(Field<unreal::UClass*>(object, unreal::Offsets::ClassPrivate),
                                                              unreal::FindClass("Actor"))) {
        std::string name = p.Name;
        std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c) { return std::tolower(c); });
        if (p.Type == "ObjectProperty") {
            auto* light = Field<unreal::UObject*>(object, p.Offset);
            // Only its own lights: it also refers to the stage's main light.
            if (!IsReadable(light, 0x28) || !unreal::IsAlive(light, Field<uint32_t>(light, unreal::Offsets::InternalIndex))
                || !unreal::IsA(light, lightClass) || Field<unreal::UObject*>(light, unreal::Offsets::OuterPrivate) != object)
                continue;
            controller.Parts.push_back({ light, Field<uint32_t>(light, unreal::Offsets::InternalIndex), {} });
            parts += " " + p.Name;
        } else if (p.InnerType == "StructProperty" && p.InnerSize == sizeof(FLinearColor) && name.find("color") != std::string::npos) {
            controller.Arrays.push_back({ p.Offset, {} });
            arrays += " " + p.Name;
        }
    }
    LOG_F(INFO, "Character light controller: lights%s; colors%s", parts.c_str(), arrays.c_str());
    m_controllers.push_back(std::move(controller));
}

void Lights::Visit(unreal::UObject* object, uint32_t index, size_t which)
{
    if (which == 0) {
        for (const Controller& known : m_controllers)
            if (known.Object == object && known.Index == index)
                return;
        AddController(object, index);
        return;
    }
    if (!m_hidingOthers || !unreal::IsVisible(object))
        return;
    auto* owner = Field<unreal::UObject*>(object, unreal::Offsets::OuterPrivate);
    if (owner && unreal::GetName(Field<unreal::UClass*>(owner, unreal::Offsets::ClassPrivate)) == ControllerClass)
        return;
    unreal::SetVisibility(object, false, false);
    if (std::none_of(m_hiddenOthers.begin(), m_hiddenOthers.end(), [&](const Light& l) { return l.Object == object; }))
        m_hiddenOthers.push_back({ object, index, {} });
}

void Lights::UpdateController(Controller& controller, bool hidden, bool waterOff, bool colored, const FLinearColor& color)
{
    std::erase_if(controller.Parts, [](const Light& l) { return !unreal::IsAlive(l.Object, l.Index); });
    constexpr uint8_t AllChannels = 7, AffectsTranslucentBit = 0x10;
    // Off every channel, not switched off: translucent materials such as water ignore channels and keep the light.
    if (m_channelsOffset >= 0)
        for (Light& light : controller.Parts) {
            const uint8_t channels = Field<uint8_t>(light.Object, m_channelsOffset) & AllChannels;
            if (hidden && channels) { // newly hidden, or the Blueprint set them again
                light.Channels = channels;
                unreal::SetLightingChannels(light.Object, 0);
            } else if (!hidden && controller.Hidden && light.Channels) {
                unreal::SetLightingChannels(light.Object, light.Channels);
                light.Channels = 0;
            }
        }
    controller.Hidden = hidden;

    if (m_translucentOffset >= 0)
        for (Light& light : controller.Parts) {
            const bool lit = Field<uint8_t>(light.Object, m_translucentOffset) & AffectsTranslucentBit;
            if (waterOff && lit) {
                light.WaterOff = true;
                unreal::SetAffectTranslucentLighting(light.Object, false);
            } else if (!waterOff && light.WaterOff) {
                light.WaterOff = false;
                unreal::SetAffectTranslucentLighting(light.Object, true);
            }
        }

    if (colored && !controller.Colored) {
        for (Light& light : controller.Parts)
            light.Original = unreal::GetLightColor(light.Object);
        for (ColorArray& array : controller.Arrays)
            if (const auto* colors = ReadableColors(controller.Object, array.Offset))
                array.Original.assign(colors->Data, colors->Data + colors->Num);
            else
                array.Original.clear();
    }
    if (colored) { // every frame: the Blueprint may set its own
        for (const Light& light : controller.Parts)
            unreal::SetLightColor(light.Object, color);
        for (const ColorArray& array : controller.Arrays)
            if (auto* colors = ReadableColors(controller.Object, array.Offset))
                std::fill(colors->Data, colors->Data + colors->Num, color);
    } else if (controller.Colored) {
        for (const Light& light : controller.Parts)
            unreal::SetLightColor(light.Object, light.Original);
        for (const ColorArray& array : controller.Arrays)
            if (auto* colors = ReadableColors(controller.Object, array.Offset))
                std::copy_n(array.Original.begin(), (std::min<size_t>)(array.Original.size(), colors->Num), colors->Data);
    }
    controller.Colored = colored;
}

void Lights::ShowOthers()
{
    for (const Light& light : m_hiddenOthers)
        if (unreal::IsAlive(light.Object, light.Index))
            unreal::SetVisibility(light.Object, true, false);
    m_hiddenOthers.clear();
}

void Lights::Update()
{
    const bool inFight = m_gameplay.PlayersValidCached();
    const bool hidden = m_wantHidden && inFight, colored = m_wantColor && inFight && !hidden, others = m_wantOthersHidden && inFight;
    const bool waterOff = m_wantWaterOff && inFight;
    const bool active = hidden || waterOff || colored || others;
    if (!active && !m_active)
        return;

    FLinearColor color;
    {
        std::lock_guard lock(m_colorMutex);
        color = m_color;
    }
    const void* world = unreal::GetWorld();
    const bool newWorld = world != m_world;
    if (newWorld) {
        m_world = world;
        m_controllers.clear();
        m_hiddenOthers.clear();
    }

    const bool fullPass = active && (!m_active || newWorld || (others && !m_hidingOthers));
    m_hidingOthers = others;
    if (active) {
        auto visit = [this](unreal::UObject* object, uint32_t index, size_t which) { Visit(object, index, which); };
        if (fullPass)
            m_scanner.FullPass(visit);
        else
            m_scanner.Step(ScanSlice, visit);
    }
    if (!others)
        ShowOthers();
    std::erase_if(m_controllers, [](const Controller& c) { return !unreal::IsAlive(c.Object, c.Index); });
    for (Controller& controller : m_controllers)
        UpdateController(controller, hidden, waterOff, colored, color);
    m_controllerCount = static_cast<int>(m_controllers.size());
    if (!active)
        m_controllers.clear();
    m_active = active;
}

} // namespace t8e
