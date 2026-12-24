#include "Engine/game/Unreal.h"

#include <map>
#include <mutex>
#include <string_view>

#include "Engine/core/Log.h"
#include "Engine/core/Memory.h"

namespace unreal {

using namespace Offsets;
using t8e::IsReadable;

EngineGlobals& Globals()
{
    static EngineGlobals globals;
    return globals;
}

void* GetEngine()
{
    return Globals().GEngine ? *Globals().GEngine : nullptr;
}

uint32_t ObjectCount()
{
    return Globals().GObjects ? Field<uint32_t>(Globals().GObjects, NumElements) : 0;
}

UObject* ObjectAt(uint32_t index)
{
    void* array = Globals().GObjects;
    if (!array)
        return nullptr;
    auto chunks = Field<uint8_t**>(array, ObjectsChunks);
    if (!chunks || index >= Field<uint32_t>(array, NumElements))
        return nullptr;
    if (index / ElementsPerChunk >= Field<uint32_t>(array, NumChunks))
        return nullptr;
    uint8_t* chunk = chunks[index / ElementsPerChunk];
    if (!chunk)
        return nullptr;
    return *reinterpret_cast<UObject**>(chunk + (index % ElementsPerChunk) * ObjectItemSize);
}

void ForEachObject(const std::function<bool(UObject*)>& visitor)
{
    if (!Globals().GObjects)
        return;
    const uint32_t count = Field<uint32_t>(Globals().GObjects, NumElements);
    for (uint32_t i = 0; i < count; ++i)
        if (UObject* object = ObjectAt(i); object && !visitor(object))
            return;
}

// A pre-sized buffer keeps FName::AppendString from using the engine allocator.
static std::string NameToString(const void* name)
{
    if (!name || !Globals().AppendString)
        return {};
    wchar_t buffer[1024];
    FString out;
    out.Data = buffer;
    out.Num = 0;
    out.Max = 1024;
    using AppendStringFn = void (*)(const void* name, FString& out);
    reinterpret_cast<AppendStringFn>(Globals().AppendString)(name, out);
    if (out.Data != buffer) // engine had to grow it; don't free engine memory
        return {};
    std::string result;
    for (int i = 0; i < out.Num && buffer[i]; ++i)
        result.push_back(static_cast<char>(buffer[i]));
    // FUN_1800062c0 returns the part after the last '/'.
    if (size_t slash = result.rfind('/'); slash != std::string::npos)
        result.erase(0, slash + 1);
    return result;
}

std::string NameToText(const void* fname)
{
    return NameToString(fname);
}

std::string GetName(const UObject* object)
{
    return object ? NameToString(reinterpret_cast<const uint8_t*>(object) + NamePrivate) : std::string();
}

bool IsAlive(const UObject* object, uint32_t index)
{
    return object && ObjectAt(index) == object;
}

bool IsTemplateOrDying(const UObject* object)
{
    // Default object, archetype, BeginDestroyed, FinishDestroyed, pending kill, garbage.
    return Field<uint32_t>(object, ObjectFlags) & 0x60018030;
}

// FField / FProperty member offsets; they moved in UE 5.3.
struct PropertyLayout {
    uintptr_t Next, Name, ElementSize, Offset, Inner[2];
};
constexpr PropertyLayout PropertyLayouts[] = {
    { 0x20, 0x28, 0x3C, 0x4C, { 0x78, 0x80 } },
    { 0x18, 0x20, 0x34, 0x44, { 0x70, 0x78 } },
};
constexpr uintptr_t FieldClassPrivate = 0x08; // FField::ClassPrivate; FFieldClass starts with its FName
constexpr size_t FieldReadSize = 0x88;

static std::string PropertyType(const void* property)
{
    const void* type = IsReadable(property, FieldReadSize) ? Field<void*>(property, FieldClassPrivate) : nullptr;
    return IsReadable(type, 8) ? NameToString(type) : std::string();
}

static bool IsPropertyType(const std::string& type)
{
    constexpr std::string_view suffix = "Property";
    return type.size() > suffix.size() && type.compare(type.size() - suffix.size(), suffix.size(), suffix) == 0;
}

static std::vector<PropertyInfo> ReadProperties(const UClass* cls, const PropertyLayout& layout)
{
    constexpr int MaxProperties = 2048;
    std::vector<PropertyInfo> result;
    const int size = Field<int32_t>(cls, PropertiesSize);
    const void* property = Field<void*>(cls, ChildProperties);
    for (int n = 0; property && n < MaxProperties; ++n, property = Field<void*>(property, layout.Next)) {
        PropertyInfo info;
        info.Type = PropertyType(property);
        if (!IsPropertyType(info.Type))
            return {};
        info.Name = NameToString(reinterpret_cast<const uint8_t*>(property) + layout.Name);
        info.Offset = Field<int32_t>(property, layout.Offset);
        info.ElementSize = Field<int32_t>(property, layout.ElementSize);
        if (info.Name.empty() || info.Offset < 0 || info.Offset >= size || info.ElementSize <= 0)
            return {};
        if (info.Type == "ArrayProperty")
            for (uintptr_t at : layout.Inner) {
                const void* inner = Field<void*>(property, at);
                if (std::string type = PropertyType(inner); IsPropertyType(type)) {
                    info.InnerType = std::move(type);
                    info.InnerSize = Field<int32_t>(inner, layout.ElementSize);
                    break;
                }
            }
        result.push_back(std::move(info));
    }
    return result;
}

static const PropertyLayout* FindPropertyLayout()
{
    static const PropertyLayout* const found = []() -> const PropertyLayout* {
        if (const UClass* engine = FindClass("Engine"))
            for (const PropertyLayout& layout : PropertyLayouts)
                for (const PropertyInfo& info : ReadProperties(engine, layout))
                    if (info.Name == "FixedFrameRate" && info.Type == "FloatProperty")
                        return &layout;
        LOG_F(WARNING, "Unknown FProperty layout: reflection is unavailable");
        return nullptr;
    }();
    return found;
}

std::vector<PropertyInfo> PropertiesOf(const UClass* cls, const UClass* end)
{
    std::vector<PropertyInfo> result;
    const PropertyLayout* layout = FindPropertyLayout();
    for (; layout && cls && cls != end; cls = Field<UClass*>(cls, SuperStruct))
        for (PropertyInfo& info : ReadProperties(cls, *layout))
            result.push_back(std::move(info));
    return result;
}

bool IsA(const UObject* object, const UClass* cls)
{
    for (auto current = Field<UClass*>(object, ClassPrivate); current; current = Field<UClass*>(current, SuperStruct))
        if (current == cls)
            return true;
    return false;
}

UClass* FindClass(const std::string& name, bool warnIfMissing)
{
    // Cached by slot and name, not pointer: Blueprint classes unload with their level and come back elsewhere.
    struct Entry {
        uint32_t Index;
        uint64_t Name;
    };
    static std::mutex mutex;
    static std::map<std::string, Entry> cache;
    std::lock_guard lock(mutex);
    if (auto it = cache.find(name); it != cache.end()) {
        if (UObject* object = ObjectAt(it->second.Index); object && Field<uint64_t>(object, NamePrivate) == it->second.Name)
            return object;
        cache.erase(it);
    }

    UClass* found = nullptr;
    ForEachObject([&](UObject* object) {
        UClass* cls = Field<UClass*>(object, ClassPrivate);
        if (cls && (Field<uint64_t>(cls, ClassCastFlags) & CASTCLASS_UClass) && GetName(object) == name) {
            found = object;
            return false;
        }
        return true;
    });
    if (found)
        cache[name] = { Field<uint32_t>(found, InternalIndex), Field<uint64_t>(found, NamePrivate) };
    else if (warnIfMissing)
        LOG_F(WARNING, "Class %s not found", name.c_str());
    return found;
}

UObject* GetDefaultObject(const UClass* cls)
{
    return cls ? Field<UObject*>(cls, ClassDefaultObject) : nullptr;
}

std::vector<UObject*> GetAllObjectsOfClass(const UClass* cls, bool skipDefaultObjects)
{
    std::vector<UObject*> result;
    if (!cls)
        return result;
    ForEachObject([&](UObject* object) {
        if (IsA(object, cls) && !(skipDefaultObjects && (Field<uint32_t>(object, ObjectFlags) & 0x10 /*RF_ClassDefaultObject*/)))
            result.push_back(object);
        return true;
    });
    return result;
}

std::vector<UObject*> ObjectsOf(const char* className)
{
    return GetAllObjectsOfClass(FindClass(className));
}

UFunction* FindFunction(const UClass* cls, const std::string& functionName)
{
    for (const UClass* current = cls; current; current = Field<UClass*>(current, SuperStruct))
        for (auto field = Field<UObject*>(current, Children); field; field = Field<UObject*>(field, FieldNext))
            if ((Field<uint64_t>(Field<UClass*>(field, ClassPrivate), ClassCastFlags) & 0x80000 /*CASTCLASS_UFunction*/)
                && GetName(field) == functionName)
                return field;
    return nullptr;
}

void ProcessEvent(UObject* object, UFunction* function, void* params)
{
    using ProcessEventFn = void (*)(UObject*, UFunction*, void*);
    auto vtable = *reinterpret_cast<ProcessEventFn**>(object);
    uint32_t& flags = Field<uint32_t>(function, FunctionFlags);
    const uint32_t saved = flags;
    flags |= FUNC_Native;
    vtable[ProcessEventIndex](object, function, params);
    flags = saved;
}

static UFunction* Resolve(FunctionRef& ref)
{
    if (ref.Resolved.load(std::memory_order_acquire))
        return ref.Function.load(std::memory_order_relaxed);

    static std::mutex mutex; // only taken until each call site has resolved once
    std::lock_guard lock(mutex);
    if (!ref.Resolved.load(std::memory_order_relaxed)) {
        // Like the original's per-wrapper globals, a miss is remembered (no repeated object walks).
        UClass* cls = FindClass(ref.ClassName);
        UFunction* function = cls ? FindFunction(cls, ref.FunctionName) : nullptr;
        if (!function)
            LOG_F(WARNING, "Function %s::%s not found", ref.ClassName, ref.FunctionName);
        ref.Function.store(function, std::memory_order_relaxed);
        ref.DefaultObject.store(GetDefaultObject(cls), std::memory_order_relaxed);
        ref.Resolved.store(true, std::memory_order_release);
    }
    return ref.Function.load(std::memory_order_relaxed);
}

bool CallFunction(UObject* object, FunctionRef& ref, void* params)
{
    UFunction* function = Resolve(ref);
    if (!function)
        return false;
    if (!object) {
        object = ref.DefaultObject.load(std::memory_order_relaxed);
        if (!object)
            return false;
    } else if (!IsReadable(object, 0x28)) {
        return false;
    }
    ProcessEvent(object, function, params);
    return true;
}

void* GetGameViewport()
{
    void* engine = GetEngine();
    return engine ? Field<void*>(engine, EngineGameViewport) : nullptr;
}

void* GetWorld()
{
    void* viewport = GetGameViewport();
    return viewport ? Field<void*>(viewport, ViewportWorld) : nullptr;
}

UObject* GetPlayerController(int index)
{
    struct {
        void* WorldContextObject;
        int32_t PlayerIndex;
        UObject* ReturnValue;
    } params { GetWorld(), index, nullptr };
    static FunctionRef ref { "GameplayStatics", "GetPlayerController" };
    CallFunction(nullptr, ref, &params);
    return params.ReturnValue;
}

bool IsGamePaused()
{
    struct {
        void* WorldContextObject;
        bool ReturnValue;
    } params { GetWorld(), false };
    static FunctionRef ref { "GameplayStatics", "IsGamePaused" };
    CallFunction(nullptr, ref, &params);
    return params.ReturnValue;
}

void ExecuteConsoleCommand(const std::wstring& command)
{
    struct {
        void* WorldContextObject;
        FString Command;
        UObject* SpecificPlayer;
    } params { GetWorld(), FString(command), GetPlayerController(0) };
    LOG_F(INFO, "Console: %ls", command.c_str());
    static FunctionRef ref { "KismetSystemLibrary", "ExecuteConsoleCommand" };
    CallFunction(nullptr, ref, &params);
}

int GetConsoleInt(const std::wstring& variable)
{
    struct {
        FString VariableName;
        int32_t ReturnValue;
    } params { FString(variable), 0 };
    static FunctionRef ref { "KismetSystemLibrary", "GetConsoleVariableIntValue" };
    CallFunction(nullptr, ref, &params);
    return params.ReturnValue;
}

float GetConsoleFloat(const std::wstring& variable)
{
    struct {
        FString VariableName;
        float ReturnValue;
    } params { FString(variable), 0.0f };
    static FunctionRef ref { "KismetSystemLibrary", "GetConsoleVariableFloatValue" };
    CallFunction(nullptr, ref, &params);
    return params.ReturnValue;
}

UObject* SpawnObject(UClass* cls, UObject* outer)
{
    struct {
        UClass* ObjectClass;
        UObject* Outer;
        UObject* ReturnValue;
    } params { cls, outer, nullptr };
    static FunctionRef ref { "GameplayStatics", "SpawnObject" };
    CallFunction(nullptr, ref, &params);
    return params.ReturnValue;
}

void SetVisibility(UObject* component, bool visible, bool propagate)
{
    struct {
        bool NewVisibility, PropagateToChildren;
    } params { visible, propagate };
    static FunctionRef ref { "SceneComponent", "SetVisibility" };
    CallFunction(component, ref, &params);
}

bool IsVisible(UObject* component)
{
    struct {
        bool ReturnValue;
    } params { false };
    static FunctionRef ref { "SceneComponent", "IsVisible" };
    CallFunction(component, ref, &params);
    return params.ReturnValue;
}

FLinearColor GetLightColor(UObject* light)
{
    struct {
        FLinearColor ReturnValue;
    } params;
    static FunctionRef ref { "LightComponentBase", "GetLightColor" };
    CallFunction(light, ref, &params);
    return params.ReturnValue;
}

void SetLightColor(UObject* light, const FLinearColor& color)
{
    struct {
        FLinearColor NewLightColor;
        bool SRGB;
    } params { color, true };
    static FunctionRef ref { "LightComponent", "SetLightColor" };
    CallFunction(light, ref, &params);
}

void SetLightingChannels(UObject* light, uint8_t channels)
{
    struct {
        bool Channel0, Channel1, Channel2;
    } params { (channels & 1) != 0, (channels & 2) != 0, (channels & 4) != 0 };
    static FunctionRef ref { "LightComponent", "SetLightingChannels" };
    CallFunction(light, ref, &params);
}

void SetAffectTranslucentLighting(UObject* light, bool affect)
{
    struct {
        bool Affect;
    } params { affect };
    static FunctionRef ref { "LightComponent", "SetAffectTranslucentLighting" };
    CallFunction(light, ref, &params);
}

float GetWidgetRenderOpacity(UObject* widget)
{
    struct {
        float ReturnValue;
    } params { -1.0f };
    static FunctionRef ref { "Widget", "GetRenderOpacity" };
    CallFunction(widget, ref, &params);
    return params.ReturnValue;
}

UObject* GetWidgetParent(UObject* widget)
{
    struct {
        UObject* ReturnValue;
    } params { nullptr };
    static FunctionRef ref { "Widget", "GetParent" };
    CallFunction(widget, ref, &params);
    return params.ReturnValue;
}

bool IsWidgetInViewport(UObject* userWidget)
{
    struct {
        bool ReturnValue;
    } params { false };
    static FunctionRef ref { "UserWidget", "IsInViewport" };
    CallFunction(userWidget, ref, &params);
    return params.ReturnValue;
}

void SetWidgetRenderOpacity(UObject* widget, float opacity)
{
    struct {
        float InOpacity;
    } params { opacity };
    static FunctionRef ref { "Widget", "SetRenderOpacity" };
    CallFunction(widget, ref, &params);
}

bool IsAnyWidgetAnimationPlaying(UObject* userWidget)
{
    struct {
        bool ReturnValue;
    } params { false };
    static FunctionRef ref { "UserWidget", "IsAnyAnimationPlaying" };
    CallFunction(userWidget, ref, &params);
    return params.ReturnValue;
}

ESlateVisibility GetWidgetVisibility(UObject* widget)
{
    struct {
        ESlateVisibility ReturnValue;
    } params { ESlateVisibility::Visible };
    static FunctionRef ref { "Widget", "GetVisibility" };
    CallFunction(widget, ref, &params);
    return params.ReturnValue;
}

void DestroyActor(UObject* actor)
{
    static FunctionRef ref { "Actor", "K2_DestroyActor" };
    CallFunction(actor, ref, nullptr);
}

int GetNumMaterials(UObject* component)
{
    struct {
        int32_t ReturnValue;
    } params { 0 };
    static FunctionRef ref { "PrimitiveComponent", "GetNumMaterials" };
    CallFunction(component, ref, &params);
    return params.ReturnValue;
}

UObject* GetMaterial(UObject* component, int index)
{
    struct {
        int32_t ElementIndex;
        UObject* ReturnValue;
    } params { index, nullptr };
    static FunctionRef ref { "PrimitiveComponent", "GetMaterial" };
    CallFunction(component, ref, &params);
    return params.ReturnValue;
}

void SetMaterial(UObject* component, int index, UObject* material)
{
    struct {
        int32_t ElementIndex;
        UObject* Material;
    } params { index, material };
    static FunctionRef ref { "PrimitiveComponent", "SetMaterial" };
    CallFunction(component, ref, &params);
}

void SetConstraintAspectRatio(UObject* camera, bool constrain)
{
    struct {
        bool Constrain;
    } params { constrain };
    static FunctionRef ref { "CameraComponent", "SetConstraintAspectRatio" };
    CallFunction(camera, ref, &params);
}

void SuspendClothingSimulation(UObject* component)
{
    static FunctionRef ref { "SkeletalMeshComponent", "SuspendClothingSimulation" };
    CallFunction(component, ref, nullptr);
}

void SetAllBodiesSimulatePhysics(UObject* component, bool simulate)
{
    struct {
        bool Simulate;
    } params { simulate };
    static FunctionRef ref { "SkeletalMeshComponent", "SetAllBodiesSimulatePhysics" };
    CallFunction(component, ref, &params);
}

} // namespace unreal
