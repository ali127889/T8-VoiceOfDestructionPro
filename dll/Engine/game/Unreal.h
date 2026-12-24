#pragma once
// Finds Unreal objects and calls their functions. After a game patch, check Offsets.

#include <atomic>
#include <cstdint>
#include <cstring>
#include <functional>
#include <string>
#include <vector>

#include "Engine/game/UnrealMath.h" // FVector, FRotator, VLerp, RLerp (native)

namespace unreal {

namespace Offsets {
// UObjectBase
constexpr uintptr_t ObjectFlags = 0x08;
constexpr uintptr_t InternalIndex = 0x0C;
constexpr uintptr_t ClassPrivate = 0x10;
constexpr uintptr_t NamePrivate = 0x18;
constexpr uintptr_t OuterPrivate = 0x20;
// UStruct / UField / UFunction / UClass
constexpr uintptr_t SuperStruct = 0x40;
constexpr uintptr_t Children = 0x48;
constexpr uintptr_t ChildProperties = 0x50;
constexpr uintptr_t PropertiesSize = 0x58; // UStruct: instance size of the class (int32)
constexpr uintptr_t FieldNext = 0x28;
constexpr uintptr_t FunctionFlags = 0xB0;
constexpr uintptr_t ClassCastFlags = 0xD8;
constexpr uintptr_t ClassDefaultObject = 0x110;
// FChunkedFixedUObjectArray
constexpr uintptr_t ObjectsChunks = 0x00;
constexpr uintptr_t NumElements = 0x14;
constexpr uintptr_t NumChunks = 0x1C;
constexpr size_t ObjectItemSize = 0x18;
constexpr uint32_t ElementsPerChunk = 0x10000;
// Engine objects
constexpr uintptr_t EngineGameViewport = 0x9B8;
constexpr uintptr_t EngineFrameRateFlags = 0x9DC; // bit 0x40 cleared by the FPS unlocker
constexpr uintptr_t EngineFrameRate = 0x9E0;      // float written by the FPS unlocker
constexpr uintptr_t ViewportConsole = 0x40;
constexpr uintptr_t ViewportWorld = 0x78;
constexpr uintptr_t LocalPlayerAspectRatioAxisConstraint = 0xB8;
constexpr uintptr_t PlayerControllerCameraManager = 0x350;
constexpr uintptr_t CameraCachePOVLocation = 0x22D0; // FVector (doubles)
constexpr uintptr_t CameraCachePOVRotation = 0x22E8; // FRotator (doubles)
constexpr uintptr_t PolarisCharacterSide = 0x7AC;
constexpr int ProcessEventIndex = 77;
constexpr uint32_t FUNC_Native = 0x400;
constexpr uint64_t CASTCLASS_UClass = 0x20;
} // namespace Offsets

struct FLinearColor {
    float R = 1, G = 1, B = 1, A = 1;
};

template <typename T>
struct TArray {
    T* Data = nullptr;
    int32_t Num = 0;
    int32_t Max = 0;
};

struct FString : TArray<wchar_t> {
    FString() = default;
    explicit FString(const std::wstring& text)
    {
        Data = const_cast<wchar_t*>(text.c_str());
        Num = Max = static_cast<int32_t>(text.size() + 1);
    }
};

using UObject = void;
using UClass = void;
using UFunction = void;

template <typename T>
T& Field(const void* object, uintptr_t offset)
{
    return *reinterpret_cast<T*>(reinterpret_cast<uintptr_t>(object) + offset);
}

// Pointers resolved by the memory layer at startup.
struct EngineGlobals {
    void* GObjects = nullptr;     // FChunkedFixedUObjectArray*   "8B 02 4C 8B 0D" (+5)
    void** GEngine = nullptr;     // UEngine**                    "48 89 05 ... 48 8D 4D F8" (+3)
    void* AppendString = nullptr; // void FName::AppendString(const FName*, FString&)
};
EngineGlobals& Globals();

void* GetEngine();
std::string NameToText(const void* fname);    // the text of an FName value stored in memory (8 bytes at the address)
std::string GetName(const UObject* object);   // FName text, e.g. "Default__GameplayStatics"
bool IsA(const UObject* object, const UClass* cls);
UClass* FindClass(const std::string& name, bool warnIfMissing = true); // cached by index + FName
// Direct GObjects access: slot count and the object in a slot (null if empty or out of range).
uint32_t ObjectCount();
UObject* ObjectAt(uint32_t index);
bool IsAlive(const UObject* object, uint32_t index); // the GObjects slot still holds it
bool IsTemplateOrDying(const UObject* object);
UObject* GetDefaultObject(const UClass* cls);
std::vector<UObject*> GetAllObjectsOfClass(const UClass* cls, bool skipDefaultObjects = true);
std::vector<UObject*> ObjectsOf(const char* className);
void ForEachObject(const std::function<bool(UObject*)>& visitor);
UFunction* FindFunction(const UClass* cls, const std::string& functionName); // walks SuperStruct

// The properties of a class and its parents up to (not including) `end`, read from the engine's reflection data.
// Empty if this engine version's layout isn't recognised.
struct PropertyInfo {
    std::string Name;
    std::string Type; // "ArrayProperty", "ObjectProperty", ...
    int Offset = 0;
    int ElementSize = 0;
    std::string InnerType; // arrays
    int InnerSize = 0;
};
std::vector<PropertyInfo> PropertiesOf(const UClass* cls, const UClass* end);

// UObject::ProcessEvent with FUNC_Native temporarily set, exactly like the original.
void ProcessEvent(UObject* object, UFunction* function, void* params);

// A UFunction looked up once per call site: declare it `static` next to the call.
struct FunctionRef {
    const char* ClassName;
    const char* FunctionName;
    std::atomic<bool> Resolved { false };
    std::atomic<UFunction*> Function { nullptr };
    std::atomic<UObject*> DefaultObject { nullptr }; // class default object, used when object is null
};

// Calls a function on object, or on the class default object when object is null.
bool CallFunction(UObject* object, FunctionRef& function, void* params);

// Blueprint-library wrappers used by the mods (see features report 0.2).
void* GetGameViewport();
void* GetWorld();
UObject* GetPlayerController(int index = 0);
bool IsGamePaused();
void ExecuteConsoleCommand(const std::wstring& command);
int GetConsoleInt(const std::wstring& variable);
float GetConsoleFloat(const std::wstring& variable);
UObject* SpawnObject(UClass* cls, UObject* outer);
void SetVisibility(UObject* sceneComponent, bool visible, bool propagate);
bool IsVisible(UObject* sceneComponent);
FLinearColor GetLightColor(UObject* lightComponent);
void SetLightColor(UObject* lightComponent, const FLinearColor& color);
void SetLightingChannels(UObject* lightComponent, uint8_t channels); // bits 0..2
void SetAffectTranslucentLighting(UObject* lightComponent, bool affect);

// UMG (used by "Hide All HUD Elements"; not in the original overlay). Game thread only.
enum class ESlateVisibility : uint8_t { Visible, Collapsed, Hidden, HitTestInvisible, SelfHitTestInvisible };
ESlateVisibility GetWidgetVisibility(UObject* widget);
float GetWidgetRenderOpacity(UObject* widget);
UObject* GetWidgetParent(UObject* widget);
bool IsWidgetInViewport(UObject* userWidget);   // false for widgets that are not user widgets   // the panel a widget sits in (nullptr for the root of a widget tree)
void SetWidgetRenderOpacity(UObject* widget, float opacity);
bool IsAnyWidgetAnimationPlaying(UObject* userWidget);
void DestroyActor(UObject* actor);
int GetNumMaterials(UObject* primitiveComponent);
UObject* GetMaterial(UObject* primitiveComponent, int index);
void SetMaterial(UObject* primitiveComponent, int index, UObject* material);
void SetConstraintAspectRatio(UObject* cameraComponent, bool constrain);
void SuspendClothingSimulation(UObject* skeletalMeshComponent);
void SetAllBodiesSimulatePhysics(UObject* skeletalMeshComponent, bool simulate);

} // namespace unreal
