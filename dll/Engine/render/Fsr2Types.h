#pragma once
// The game's FSR 2.2 structures (it exports ffxFsr2* by name); only the fields the overlay reads are named.

#include <cstddef>
#include <cstdint>

namespace t8e::fsr2 {

struct Size {
    uint32_t Width, Height;
};

struct Resource {
    void* Handle; // ID3D12Resource* (native DX12 backend)
    wchar_t Name[64];
    uint32_t Description[7];
    uint32_t State;
    bool IsDepth;
    uint64_t DescriptorData;
};
#ifdef _MSC_VER   // the layout checks only make sense with the Windows compiler (2-byte wchar_t)
static_assert(sizeof(wchar_t) == 2 && sizeof(Resource) == 0xB8);
#endif

struct ContextDescription {
    uint32_t Flags;
    Size MaxRenderSize, DisplaySize;
    void* Callbacks[12];
    size_t ScratchBufferSize;
    void* Device;
};
#ifdef _MSC_VER
static_assert(offsetof(ContextDescription, Callbacks) == 0x18);
#endif

struct DispatchDescription {
    void* CommandList; // ID3D12GraphicsCommandList*
    Resource Color, Depth, MotionVectors, Exposure, Reactive, Transparency, Output;
    float JitterX, JitterY, MotionVectorScaleX, MotionVectorScaleY;
    Size RenderSize;
    bool EnableSharpening;
    float Sharpness, FrameTimeDelta, PreExposure;
    bool Reset;
    float CameraNear, CameraFar, CameraFovVertical, ViewSpaceToMeters;
};
#ifdef _MSC_VER
static_assert(offsetof(DispatchDescription, Color) == 0x8 && offsetof(DispatchDescription, Output) == 0x458);
static_assert(offsetof(DispatchDescription, JitterX) == 0x510 && offsetof(DispatchDescription, RenderSize) == 0x520);
static_assert(offsetof(DispatchDescription, Sharpness) == 0x52C && offsetof(DispatchDescription, PreExposure) == 0x534);
static_assert(offsetof(DispatchDescription, Reset) == 0x538 && offsetof(DispatchDescription, ViewSpaceToMeters) == 0x548);
#endif

} // namespace t8e::fsr2
