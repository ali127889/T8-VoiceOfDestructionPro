#include "Engine/mods/GlassFix.h"

#include <algorithm>
#include <chrono>
#include <cstring>

#include "Engine/core/Log.h"
#include "Engine/core/Memory.h"

namespace t8e {

using unreal::Field;
using unreal::FLinearColor;
using unreal::UObject;

namespace {

constexpr uint32_t FirstPassSlice = 4096, LaterSlice = 512;   // game objects looked at per frame
constexpr int MaxSlots = 64, MaxParameters = 256, MaxLogged = 30;
constexpr uint16_t ThinTranslucent = 1u << 11;                // EMaterialShadingModel MSM_ThinTranslucent
constexpr int ValueAt = 16;                                   // an array element: FMaterialParameterInfo (16 bytes), then the value

struct Layout {
    int Parent = -1, Vectors = -1, VectorSize = 0, ShadingModels = -1;
    bool Ok() const { return Parent >= 0 && Vectors >= 0 && VectorSize >= ValueAt + 16 && VectorSize <= 128 && ShadingModels >= 0; }
};

const Layout& Offsets()
{
    static const Layout layout = [] {
        Layout o;
        const unreal::UClass* base = unreal::FindClass("MaterialInterface", false);
        const unreal::UClass* inst = unreal::FindClass("MaterialInstance", false);
        const unreal::UClass* mat = unreal::FindClass("Material", false);
        if (base && inst && mat) {
            for (const unreal::PropertyInfo& p : unreal::PropertiesOf(inst, base)) {
                if (p.Name == "Parent")
                    o.Parent = p.Offset;
                else if (p.Name == "VectorParameterValues")
                    o.Vectors = p.Offset, o.VectorSize = p.InnerSize;
            }
            for (const unreal::PropertyInfo& p : unreal::PropertiesOf(mat, base))
                if (p.Name == "ShadingModels")
                    o.ShadingModels = p.Offset;
        }
        LOG_F(INFO, "Glass fix: material layout parent +0x%X, vectors +0x%X (%d bytes each), shading models +0x%X%s", o.Parent, o.Vectors,
              o.VectorSize, o.ShadingModels, o.Ok() ? "" : " (not usable: the glass fix stays off)");
        return o;
    }();
    return layout;
}

bool IsKind(const UObject* object, const char* cls)
{
    const unreal::UClass* c = unreal::FindClass(cls, false);
    return object && c && unreal::IsA(object, c);
}

UObject* ParentOf(const UObject* instance)
{
    const int at = Offsets().Parent;
    if (at < 0 || !IsReadable(reinterpret_cast<const uint8_t*>(instance) + at, sizeof(void*)))
        return nullptr;
    return Field<UObject*>(instance, at);
}

// The base material at the end of the parent chain.
UObject* BaseOf(UObject* material)
{
    for (int depth = 0; material && depth < 16; ++depth) {
        if (IsReadable(material, 0x40) && IsKind(material, "Material"))
            return material;
        if (!IsKind(material, "MaterialInstance"))
            return nullptr;
        material = ParentOf(material);
    }
    return nullptr;
}

bool IsThinTranslucent(UObject* material)
{
    UObject* base = BaseOf(material);
    const int at = Offsets().ShadingModels;
    return base && IsReadable(reinterpret_cast<const uint8_t*>(base) + at, 2) && (Field<uint16_t>(base, at) & ThinTranslucent);
}

FLinearColor SafeTint(const FLinearColor& t)
{
    const float mx = (std::max)({ t.R, t.G, t.B });
    const float k = mx > 1.0f ? 1.0f / mx : 1.0f;   // brightest channel exactly 1.0, hue kept
    return { t.R * k, t.G * k, t.B * k, t.A };
}

struct Tint {
    uint64_t Name;
    FLinearColor Value;
};

bool SetVector(UObject* dynamic, uint64_t name, const FLinearColor& value)
{
    static unreal::FunctionRef ref { "MaterialInstanceDynamic", "SetVectorParameterValue" };
    static const std::vector<unreal::PropertyInfo> params = [] {
        const unreal::UClass* owner = unreal::FindClass("MaterialInstanceDynamic", false);
        const unreal::UFunction* f = owner ? unreal::FindFunction(owner, "SetVectorParameterValue") : nullptr;
        return f ? unreal::PropertiesOf(f, nullptr) : std::vector<unreal::PropertyInfo> {};
    }();
    int nameAt = -1, valueAt = -1;
    for (const auto& p : params) {
        if (p.Name == "ParameterName" && p.ElementSize == 8)
            nameAt = p.Offset;
        else if (p.Name == "Value" && p.ElementSize == 16)
            valueAt = p.Offset;
    }
    if (nameAt < 0 || valueAt < 0 || nameAt + 8 > 64 || valueAt + 16 > 64)
        return false;
    alignas(16) uint8_t buf[64] {};
    std::memcpy(buf + nameAt, &name, 8);
    std::memcpy(buf + valueAt, &value, 16);
    return unreal::CallFunction(dynamic, ref, buf);
}

UObject* MakeCopy(UObject* mesh, int slot, UObject* source)
{
    static unreal::FunctionRef ref { "PrimitiveComponent", "CreateDynamicMaterialInstance" };
    static const std::vector<unreal::PropertyInfo> params = [] {
        const unreal::UClass* owner = unreal::FindClass("PrimitiveComponent", false);
        const unreal::UFunction* f = owner ? unreal::FindFunction(owner, "CreateDynamicMaterialInstance") : nullptr;
        return f ? unreal::PropertiesOf(f, nullptr) : std::vector<unreal::PropertyInfo> {};
    }();
    int index = -1, material = -1, result = -1;
    for (const auto& p : params) {
        if (p.Name == "ElementIndex" && p.ElementSize == 4) index = p.Offset;
        else if (p.Name == "SourceMaterial" && p.ElementSize == 8) material = p.Offset;
        else if (p.Name == "ReturnValue" && p.ElementSize == 8) result = p.Offset;
    }
    if (index < 0 || material < 0 || result < 0 || index + 4 > 128 || material + 8 > 128 || result + 8 > 128)
        return nullptr;
    alignas(16) uint8_t buf[128] {};   // OptionalName stays "none" (all zero)
    std::memcpy(buf + index, &slot, 4);
    std::memcpy(buf + material, &source, 8);
    if (!unreal::CallFunction(mesh, ref, buf))
        return nullptr;
    UObject* created = nullptr;
    std::memcpy(&created, buf + result, 8);
    return created;
}

} // namespace

GlassFix::GlassFix(Gameplay& gameplay) : m_gameplay(gameplay), m_scanner({ "MeshComponent" })
{
    gameplay.Frame.Connect([this](double) { Update(); });
}

std::string GlassFix::Status() const
{
    if (!m_wanted)
        return "glass fix off";
    if (m_unavailable)
        return "glass fix on, but this game version's material layout was not recognised (nothing is changed)";
    char b[160];
    snprintf(b, sizeof b, "glass fix on: %d glass slot(s) toned down in this fight, scan cost %.2f ms per frame", m_count.load(),
             m_costUs100.load() / 100.0);
    return b;
}

void GlassFix::Visit(UObject* mesh, uint32_t index)
{
    const int n = (std::min)(unreal::GetNumMaterials(mesh), MaxSlots);
    for (int slot = 0; slot < n; ++slot) {
        UObject* material = unreal::GetMaterial(mesh, slot);
        if (!material || !IsReadable(material, 0x40))
            continue;
        const auto key = std::make_pair(mesh, slot);
        if (auto it = m_fixed.find(key); it != m_fixed.end()) {
            if (it->second.Copy == material)
                continue;   // still ours
            m_fixed.erase(it);   // the game put another material there: look again
        }
        if (!IsKind(material, "MaterialInstance") || IsKind(material, "MaterialInstanceDynamic"))
            continue;
        if (!IsThinTranslucent(material))
            continue;

        // The nearest instance in the parent chain that sets a parameter decides its value.
        std::vector<Tint> tints;
        std::vector<uint64_t> decided;
        for (UObject* m = material; m && IsKind(m, "MaterialInstance") && decided.size() < MaxParameters; m = ParentOf(m)) {
            const auto& arr = Field<unreal::TArray<uint8_t>>(m, Offsets().Vectors);
            if (!arr.Data || arr.Num <= 0 || arr.Num > MaxParameters || !IsReadable(arr.Data, size_t(arr.Num) * Offsets().VectorSize))
                continue;
            for (int i = 0; i < arr.Num; ++i) {
                const uint8_t* e = arr.Data + size_t(i) * Offsets().VectorSize;
                Tint t;
                std::memcpy(&t.Name, e, 8);
                std::memcpy(&t.Value, e + ValueAt, 16);
                if (std::find(decided.begin(), decided.end(), t.Name) != decided.end())
                    continue;
                decided.push_back(t.Name);
                auto [nit, added] = m_tintNames.try_emplace(t.Name, false);
                if (added)
                    nit->second = unreal::NameToText(&t.Name).find("TintColor") != std::string::npos;
                if (nit->second && (std::max)({ t.Value.R, t.Value.G, t.Value.B }) > 1.0f)
                    tints.push_back(t);
            }
        }
        if (tints.empty())
            continue;
        UObject* copy = MakeCopy(mesh, slot, material);
        if (!copy || !IsKind(copy, "MaterialInstanceDynamic")) {
            if (m_logged++ < MaxLogged)
                LOG_F(WARNING, "Glass fix: no private copy of %s", unreal::GetName(material).c_str());
            continue;
        }
        for (const Tint& t : tints) {
            const FLinearColor safe = SafeTint(t.Value);
            SetVector(copy, t.Name, safe);
            if (m_logged++ < MaxLogged)
                LOG_F(INFO, "Glass fix: %s slot %d, %s %s: (%g,%g,%g) -> (%g,%g,%g)", unreal::GetName(mesh).c_str(), slot,
                      unreal::GetName(material).c_str(), unreal::NameToText(&t.Name).c_str(), t.Value.R, t.Value.G, t.Value.B,
                      safe.R, safe.G, safe.B);
        }
        m_fixed[key] = { material, Field<uint32_t>(material, unreal::Offsets::InternalIndex), copy, index };
        m_count = static_cast<int>(m_fixed.size());
    }
}

void GlassFix::Restore()
{
    const unreal::UClass* materialClass = unreal::FindClass("MaterialInterface", false);
    int restored = 0;
    for (const auto& [key, e] : m_fixed) {
        if (!unreal::IsAlive(key.first, e.MeshIndex) || unreal::IsTemplateOrDying(key.first))
            continue;
        if (unreal::GetMaterial(key.first, key.second) != e.Copy)
            continue;   // the game already changed it
        if (unreal::IsAlive(e.Original, e.OriginalIndex) && !unreal::IsTemplateOrDying(e.Original) && materialClass
            && unreal::IsA(e.Original, materialClass)) {
            unreal::SetMaterial(key.first, key.second, e.Original);
            ++restored;
        }
    }
    LOG_F(INFO, "Glass fix off: put %d of %zu glass materials back", restored, m_fixed.size());
    m_fixed.clear();
    m_count = 0;
}

void GlassFix::Update()
{
    const bool wanted = m_wanted;
    if (!wanted && m_fixed.empty() && !m_scanning)
        return;   // off and nothing to undo: no work at all
    const void* world = unreal::GetWorld();
    if (world != m_world) {   // the old meshes are gone with their world
        m_fixed.clear();
        m_count = 0;
        m_scanning = false;
        m_logged = 0;
        m_world = world;
    }
    if (!wanted) {
        if (!m_fixed.empty())
            Restore();
        m_scanning = false;
        return;
    }
    if (!m_gameplay.PlayersValidCached()) {
        m_scanning = false;
        return;
    }
    if (!Offsets().Ok()) {
        m_unavailable = true;
        return;
    }
    m_unavailable = false;
    const auto t0 = std::chrono::steady_clock::now();
    const auto visit = [this](UObject* mesh, uint32_t index, size_t) { Visit(mesh, index); };
    m_scanner.Step(m_scanning ? LaterSlice : FirstPassSlice, visit);
    if (!m_scanning) {
        m_scanning = true;
        LOG_F(INFO, "Glass fix: scanning the stage");
    }
    const int us100 = static_cast<int>(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - t0).count() / 10);
    m_costUs100 = (m_costUs100 * 15 + us100) / 16;
}

} // namespace t8e
