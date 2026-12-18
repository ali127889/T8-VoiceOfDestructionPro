#include "Engine/game/GameAddresses.h"

#include "Engine/core/Log.h"

namespace t8e {

using namespace t8e;

// The address of a static variable, read from the rip-relative operand at `offset`.
static Descriptor Static(const char* name, const char* pattern, int64_t offset)
{
    try {
        return { true, ResolveAddress(pattern, { offset, 0 }) };
    } catch (const std::exception& e) {
        LOG_F(WARNING, "%s: %s", name, e.what());
        return {};
    }
}

// FunctionPointerDescriptor (FUN_18003f9c0): the match is the function's first byte.
static Descriptor Function(const char* name, const char* pattern)
{
    try {
        return { true, ResolvePattern(pattern) };
    } catch (const std::exception& e) {
        LOG_F(WARNING, "%s: %s", name, e.what());
        return {};
    }
}

GameAddresses ResolveGameAddresses()
{
    GameAddresses a;

    // descriptor 0x1801710f0 -> UEngine** (chain [0, 0] is applied at use: *GEngine)
    a.GEngine = Static("GEngine", "48 89 05 ?? ?? ?? ?? 48 85 C9 74 05 E8 ?? ?? ?? ?? 48 8D 4D F8", 3);
    // descriptor 0x1801710d0 -> float** (chain [0, 0])
    a.FPSVariable = Static("FPSVariable",
                           "48 8B 3D ?? ?? ?? ?? E8 ?? ?? ?? ?? 84 C0 75 09 E8 ?? ?? ?? ?? 84 C0 74 02 33 DB F3 0F 10 04 1F", 3);
    // descriptor 0x180171130 -> FChunkedFixedUObjectArray (mov r9, [rip+disp] at +5)
    a.GObjects = Static("GObjects", "8B 02 4C 8B 0D", 5);

    a.Players = Static("Players", "4C 89 35 ?? ?? ?? ?? 41 88 5E 28", 3);
    a.AppendString = Function("FName::AppendString",
                              "48 89 5C 24 10 48 89 74 24 18 57 48 83 EC 20 80 3D ?? ?? ?? ?? ?? 48 8B F2");
    a.FightStart = Function("FightStart",
                            "48 89 5C 24 ?? 55 56 57 41 54 41 55 41 56 41 57 48 8D AC 24 ?? ?? ?? ?? 48 81 EC ?? ?? ?? ?? "
                            "48 8B 05 ?? ?? ?? ?? 48 33 C4 48 89 85 ?? ?? ?? ?? ?? 8B ?? 48 89 54 24 ?? 4C 8B ?? 48 89 4C "
                            "24 ?? 45 33 ??");
    a.GameModeTick = Function("AGameModeBase::Tick", "48 89 5C 24 10 57 48 83 EC 20 48 8B F9 E8 ?? ?? ?? ?? 48 8B 87");
    a.TekkenTick = Function("Tekken8Tick", "48 8B 0D ?? ?? ?? ?? 48 85 C9 74 0A 48 8B 01 0F 28 C8");
    a.RunMatchmakingState = Function("RunMatchmakingState",
                                     "48 89 5C 24 18 4C 89 4C 24 20 48 89 54 24 10 55 56 57 41 54 41 55 41 56 41 57 48 83 EC 40 "
                                     "45 8B F8 48 8B F9 4C 8B 01 49 8B 40 08 49 8B C8 80 78 19 00 75 18");   // game build 0x6B180FFF (the older build had a shorter version: machine fields moved by 0x18)
    a.StaticLoadObject = Function("StaticLoadObject",
                                  "40 55 53 56 57 41 54 41 55 41 56 41 57 48 8D AC 24 A8 FE FF FF 48 81 EC 58 02 00 00 48 "
                                  "8B 05 ?? ?? ?? ?? 48 33 C4 48 89 85 48");
    a.DoUpdateCamera = Function("APlayerCameraManager::DoUpdateCamera", "48 8B C4 48 89 58 18 55 56 57 48 81 EC 50");
    a.SetActorLocationAndRotation = Function("AActor::SetActorLocationAndRotation",
                                             "48 81 EC 68 01 00 00 48 8B 89 A0 01 00 00 48 85 C9 74 71");
    // descriptor 0x1801712b0 (slot 0x1801612c0), hooked by Interpolation for bone blending
    a.PerformAnimationProcessing = Function("USkeletalMeshComponent::PerformAnimationProcessing", "48 85 D2 0F 84 49 07");
    a.ApplyViewMode = Function("ApplyViewMode", "48 89 5C 24 ?? 4C 63 D1");
    a.CalculateProjectionMatrixGivenView = Function("CalculateProjectionMatrixGivenView",
                                                    "48 8B C4 48 89 58 ?? 57 48 81 EC ?? ?? ?? ?? F6 41");

    // descriptor 0x180171330: E8 rel32 at +1 -> int GetInputLag(InputLag*, int)
    a.InputLagGetter = Static("InputLagGetter", "E8 ?? ?? ?? ?? 89 46 ?? E8 ?? ?? ?? ?? 8B 88", 1);

    // UGameViewportClient offsets: hard-coded constants in this build (static init 0x180001420/0x180001430).
    a.ViewModeIndexOffset = { true, 0xB0 };
    a.EngineShowFlagsOffset = { true, 0xB8 };

    BytePatternsCache::Instance().Save();
    return a;
}

} // namespace t8e
