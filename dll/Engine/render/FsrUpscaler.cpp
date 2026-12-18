#include "Engine/render/FsrUpscaler.h"

#include <d3d12.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>

#include "Engine/core/Diagnostics.h"
#include "Engine/core/Hook.h"
#include "Engine/core/Log.h"
#include "Engine/core/Memory.h"
#include "Engine/core/Paths.h"
#include "third_party/fidelityfx/api/include/dx12/ffx_api_dx12.h"
#include "third_party/fidelityfx/upscalers/include/ffx_upscale.h"

namespace t8e {

using CreateHook = Hook<int(void* context, const fsr2::ContextDescription* description), 20>;
using DestroyHook = Hook<int(void* context), 21>;
using DispatchHook = Hook<int(void* context, const fsr2::DispatchDescription* description), 22>;
using RatioHook = Hook<float(int qualityMode), 23>;

constexpr uint64_t FramesBeforeDestroy = 16;
constexpr uint64_t TimerSlots = 16; // frames until a timestamp pair is read back
constexpr uint32_t SharedFlags = 0x7F; // the context flags FSR 2 and FSR 4 have in common

static struct {
    PfnFfxCreateContext Create;
    PfnFfxDestroyContext Destroy;
    PfnFfxQuery Query;
    PfnFfxDispatch Dispatch;
} g_ffx;

static void* GameExport(const char* name)
{
    return reinterpret_cast<void*>(GetProcAddress(GetModuleHandleW(nullptr), name));
}

// With the game's other FSR 2 backend these pointers are Unreal objects, whose vtables are in the game's exe.
static bool IsD3D12Object(const void* object)
{
    if (!object || !IsReadable(object, sizeof(void*)))
        return false;
    const auto vtable = *static_cast<const uintptr_t*>(object);
    const ModuleRange game = GetMainModule();
    return IsReadable(reinterpret_cast<void*>(vtable), 0x40) && (vtable < game.Base || vtable >= game.Base + game.Size);
}

static FfxApiResource ToFfx(const fsr2::Resource& resource)
{
    // FSR 2 state bits: 1 = UAV, 2 = compute read, 4 = copy source, 8 = copy destination.
    uint32_t state = 0;
    state |= resource.State & 1 ? FFX_API_RESOURCE_STATE_UNORDERED_ACCESS : 0;
    state |= resource.State & 2 ? FFX_API_RESOURCE_STATE_COMPUTE_READ : 0;
    state |= resource.State & 4 ? FFX_API_RESOURCE_STATE_COPY_SRC : 0;
    state |= resource.State & 8 ? FFX_API_RESOURCE_STATE_COPY_DEST : 0;
    return ffxApiGetResourceDX12(static_cast<ID3D12Resource*>(resource.Handle), state);
}

static void OnFfxMessage(uint32_t type, const wchar_t* message)
{
    if (type == FFX_API_MESSAGE_TYPE_ERROR)
        LOG_F(ERROR, "FSR: %ls", message);
    else
        LOG_F(WARNING, "FSR: %ls", message);
}

FsrUpscaler::FsrUpscaler()
{
    m_status = GameSupported() ? "Not switched on." : "The game's FSR 2 was not found.";
}

bool FsrUpscaler::GameSupported() const
{
    return GameExport("ffxFsr2ContextCreate") && GameExport("ffxFsr2ContextDestroy") && GameExport("ffxFsr2ContextDispatch")
           && GameExport("ffxFsr2GetUpscaleRatioFromQualityMode");
}

void FsrUpscaler::SetEnabled(bool enabled)
{
    if (enabled)
        Install();
    m_enabled = enabled && m_installed;
}

void FsrUpscaler::Install()
{
    if (m_installed)
        return;
    void* create = GameExport("ffxFsr2ContextCreate");
    void* destroy = GameExport("ffxFsr2ContextDestroy");
    void* dispatch = GameExport("ffxFsr2ContextDispatch");
    void* ratio = GameExport("ffxFsr2GetUpscaleRatioFromQualityMode");
    if (!create || !destroy || !dispatch || !ratio) {
        m_status = "The game's FSR 2 was not found.";
        LOG_F(WARNING, "FSR: the game doesn't export ffxFsr2*; FSR 4 is unavailable");
        return;
    }
    m_installed = true;
    m_createHook = std::make_shared<CreateHook>(
        create, [this](CreateHook::Function original, void* context, const fsr2::ContextDescription* description) {
            const int result = original(context, description);
            if (result == 0 && description)
                OnCreate(context, *description);
            return result;
        });
    m_destroyHook = std::make_shared<DestroyHook>(destroy, [this](DestroyHook::Function original, void* context) {
        OnDestroy(context);
        return original(context);
    });
    m_dispatchHook = std::make_shared<DispatchHook>(
        dispatch, [this](DispatchHook::Function original, void* context, const fsr2::DispatchDescription* description) {
            m_lastCall = std::chrono::steady_clock::now().time_since_epoch().count();
            if (m_enabled && context && description && OnDispatch(context, *description))
                return 0;
            return original(context, description);
        });
    m_ratioHook = std::make_shared<RatioHook>(ratio, [this](RatioHook::Function original, int qualityMode) {
        // The plugin uses mode 1 both as its quality setting and as the highest allowed resolution.
        return m_enabled && qualityMode == 1 ? m_ratio.load() : original(qualityMode);
    });
    m_status = "Waiting for the game to use FSR 2.";
}

FsrUpscaler::~FsrUpscaler()
{
    m_ratioHook.reset();
    m_dispatchHook.reset();
    m_destroyHook.reset();
    m_createHook.reset();
}

bool FsrUpscaler::CalledWithin(std::chrono::milliseconds time) const
{
    const auto last = std::chrono::steady_clock::time_point(std::chrono::steady_clock::duration(m_lastCall.load()));
    return m_lastCall != 0 && std::chrono::steady_clock::now() - last < time;
}

std::string FsrUpscaler::Status()
{
    std::lock_guard lock(m_mutex);
    if (m_status.rfind("Running", 0) == 0 && !CalledWithin(std::chrono::milliseconds(500)))
        return "Not running: the game isn't using FSR 2 right now.";
    return m_status;
}

void FsrUpscaler::SetStatus(std::string status)
{
    if (status == m_status)
        return;
    m_status = std::move(status);
    if (Diagnostics::IsEnabled() || m_status.rfind("Running", 0) != 0) // dynamic resolution changes this often
        LOG_F(INFO, "FSR: %s", m_status.c_str());
}

int FsrUpscaler::MajorVersion(const std::string& name)
{
    const size_t digit = name.find_first_of("0123456789");
    return digit == std::string::npos ? 0 : std::atoi(name.c_str() + digit);
}

bool FsrUpscaler::LoadDll()
{
    if (m_dllTried)
        return m_dll != nullptr;
    m_dllTried = true;
    const std::wstring path = Paths::FsrDll();
    if (GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES) {
        SetStatus("amd_fidelityfx_upscaler_dx12.dll was not found (put it in T8FrameOfDestruction\\engine, next to the mod).");
        return false;
    }
    HMODULE dll = LoadLibraryExW(path.c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
    if (dll) {
        g_ffx.Create = reinterpret_cast<PfnFfxCreateContext>(GetProcAddress(dll, "ffxCreateContext"));
        g_ffx.Destroy = reinterpret_cast<PfnFfxDestroyContext>(GetProcAddress(dll, "ffxDestroyContext"));
        g_ffx.Query = reinterpret_cast<PfnFfxQuery>(GetProcAddress(dll, "ffxQuery"));
        g_ffx.Dispatch = reinterpret_cast<PfnFfxDispatch>(GetProcAddress(dll, "ffxDispatch"));
    }
    if (!dll || !g_ffx.Create || !g_ffx.Destroy || !g_ffx.Query || !g_ffx.Dispatch) {
        SetStatus("amd_fidelityfx_upscaler_dx12.dll could not be loaded.");
        return false;
    }
    m_dll = dll;
    return true;
}

void FsrUpscaler::OnCreate(void* game, const fsr2::ContextDescription& description)
{
    std::lock_guard lock(m_mutex);
    std::erase_if(m_contexts, [&](Context& c) {
        if (c.Game == game)
            Retire(c);
        return c.Game == game;
    });
    Context context;
    context.Game = game;
    context.Flags = description.Flags;
    context.MaxRenderSize = description.MaxRenderSize;
    context.DisplaySize = description.DisplaySize;
    m_contexts.push_back(context);
    LOG_F(INFO, "FSR: game context %p, flags 0x%X, render up to %ux%u, display %ux%u, device %p", game, context.Flags,
          context.MaxRenderSize.Width, context.MaxRenderSize.Height, context.DisplaySize.Width,
          context.DisplaySize.Height, description.Device);
}

void FsrUpscaler::OnDestroy(void* game)
{
    std::lock_guard lock(m_mutex);
    std::erase_if(m_contexts, [&](Context& c) {
        if (c.Game == game)
            Retire(c);
        return c.Game == game;
    });
}

void FsrUpscaler::Retire(Context& context)
{
    if (context.Ffx)
        m_retired.push_back({ context.Ffx, m_frame });
    context.Ffx = nullptr;
}

bool FsrUpscaler::CreateContext(Context& context, const fsr2::DispatchDescription& d)
{
    ID3D12Device* device = nullptr;
    if (FAILED(static_cast<ID3D12GraphicsCommandList*>(d.CommandList)->GetDevice(IID_PPV_ARGS(&device))))
        return false;

    uint64_t count = 0;
    ffxQueryDescGetVersions versions {};
    versions.header.type = FFX_API_QUERY_DESC_TYPE_GET_VERSIONS;
    versions.createDescType = FFX_API_CREATE_CONTEXT_DESC_TYPE_UPSCALE;
    versions.device = device;
    versions.outputCount = &count;
    g_ffx.Query(nullptr, &versions.header);
    std::vector<uint64_t> ids(count);
    std::vector<const char*> names(count);
    versions.versionIds = ids.data();
    versions.versionNames = names.data();
    g_ffx.Query(nullptr, &versions.header);
    for (uint64_t i = 0; i < count; ++i)
        LOG_F(INFO, "FSR: version %s available", names[i]);

    context.MaxRenderSize = { (std::max)(context.MaxRenderSize.Width, d.RenderSize.Width),
                              (std::max)(context.MaxRenderSize.Height, d.RenderSize.Height) };
    ffxCreateBackendDX12Desc backend {};
    backend.header.type = FFX_API_CREATE_CONTEXT_DESC_TYPE_BACKEND_DX12;
    backend.device = device;
    ffxCreateContextDescUpscale description {};
    description.header.type = FFX_API_CREATE_CONTEXT_DESC_TYPE_UPSCALE;
    description.header.pNext = &backend.header;
    description.flags = context.Flags & SharedFlags;
    description.maxRenderSize = { context.MaxRenderSize.Width, context.MaxRenderSize.Height };
    description.maxUpscaleSize = { context.DisplaySize.Width, context.DisplaySize.Height };
    description.fpMessage = OnFfxMessage;
    // No version override: AMD picks the newest one for this GPU, which may come with the driver.
    const auto result = g_ffx.Create(&context.Ffx, &description.header, nullptr);
    device->Release();
    if (result != FFX_API_RETURN_OK || !context.Ffx) {
        context.Ffx = nullptr;
        LOG_F(ERROR, "FSR: creating the context failed (%u)", result);
        return false;
    }
    return true;
}

void FsrUpscaler::BeginTimer(ID3D12GraphicsCommandList* list)
{
    if (!Diagnostics::IsEnabled())
        return;
    if (!m_timer.Heap) {
        ID3D12Device* device = nullptr;
        ID3D12CommandQueue* queue = nullptr;
        if (FAILED(list->GetDevice(IID_PPV_ARGS(&device))))
            return;
        D3D12_QUERY_HEAP_DESC heap { D3D12_QUERY_HEAP_TYPE_TIMESTAMP, TimerSlots * 2, 0 };
        D3D12_HEAP_PROPERTIES properties { D3D12_HEAP_TYPE_READBACK };
        D3D12_RESOURCE_DESC buffer { D3D12_RESOURCE_DIMENSION_BUFFER, 0, TimerSlots * 16, 1, 1, 1, DXGI_FORMAT_UNKNOWN, { 1, 0 },
                                     D3D12_TEXTURE_LAYOUT_ROW_MAJOR, D3D12_RESOURCE_FLAG_NONE };
        D3D12_COMMAND_QUEUE_DESC queueDesc {};
        UINT64 frequency = 0;
        device->CreateQueryHeap(&heap, IID_PPV_ARGS(&m_timer.Heap));
        device->CreateCommittedResource(&properties, D3D12_HEAP_FLAG_NONE, &buffer, D3D12_RESOURCE_STATE_COPY_DEST, nullptr,
                                        IID_PPV_ARGS(&m_timer.Readback));
        if (SUCCEEDED(device->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&queue)))) {
            queue->GetTimestampFrequency(&frequency);
            queue->Release();
        }
        if (m_timer.Readback)
            m_timer.Readback->Map(0, nullptr, reinterpret_cast<void**>(const_cast<uint64_t**>(&m_timer.Values)));
        m_timer.TicksPerMs = static_cast<double>(frequency) / 1000.0;
        device->Release();
    }
    if (m_timer.Heap && m_timer.Values && m_timer.TicksPerMs > 0)
        list->EndQuery(m_timer.Heap, D3D12_QUERY_TYPE_TIMESTAMP, static_cast<UINT>(m_timer.Slot % TimerSlots) * 2);
}

void FsrUpscaler::EndTimer(ID3D12GraphicsCommandList* list)
{
    if (!Diagnostics::IsEnabled() || !m_timer.Heap || !m_timer.Values || m_timer.TicksPerMs <= 0)
        return;
    const UINT slot = static_cast<UINT>(m_timer.Slot % TimerSlots);
    list->EndQuery(m_timer.Heap, D3D12_QUERY_TYPE_TIMESTAMP, slot * 2 + 1);
    list->ResolveQueryData(m_timer.Heap, D3D12_QUERY_TYPE_TIMESTAMP, slot * 2, 2, m_timer.Readback, slot * 16);
    ++m_timer.Slot;
    if (m_timer.Slot > TimerSlots) { // the slot about to be reused was written long ago
        const uint64_t* pair = m_timer.Values + (m_timer.Slot % TimerSlots) * 2;
        const double ms = pair[1] > pair[0] ? static_cast<double>(pair[1] - pair[0]) / m_timer.TicksPerMs : 0.0;
        m_timer.Sum += ms;
        m_timer.Max = (std::max)(m_timer.Max, ms);
        ++m_timer.Samples;
    }
    const auto now = std::chrono::steady_clock::now();
    if (now - m_timer.LastLog >= std::chrono::seconds(5) && m_timer.Samples > 0) {
        LOG_F(INFO, "[fps-diag] FSR GPU time avg %.2f ms, max %.2f ms (%s)", m_timer.Sum / static_cast<double>(m_timer.Samples),
              m_timer.Max, m_status.c_str());
        m_timer.LastLog = now;
        m_timer.Sum = m_timer.Max = 0;
        m_timer.Samples = 0;
    }
}

bool FsrUpscaler::OnDispatch(void* game, const fsr2::DispatchDescription& d)
{
    std::lock_guard lock(m_mutex);
    ++m_frame;
    std::erase_if(m_retired, [this](Retired& r) {
        if (m_frame - r.Frame < FramesBeforeDestroy)
            return false;
        g_ffx.Destroy(&r.Ffx, nullptr);
        return true;
    });

    auto it = std::find_if(m_contexts.begin(), m_contexts.end(), [&](const Context& c) { return c.Game == game; });
    if (it == m_contexts.end()) {
        SetStatus("Waiting for the game to restart FSR 2 (change the quality, or start a fight).");
        return false;
    }
    Context& context = *it;
    if (context.Failed || !LoadDll())
        return false;
    if (!IsD3D12Object(d.CommandList) || !IsD3D12Object(d.Color.Handle) || !IsD3D12Object(d.Depth.Handle)
        || !IsD3D12Object(d.MotionVectors.Handle) || !IsD3D12Object(d.Output.Handle)) {
        context.Failed = true;
        SetStatus("The game's FSR 2 isn't using native DirectX 12.");
        return false;
    }
    if (context.Ffx && (d.RenderSize.Width > context.MaxRenderSize.Width || d.RenderSize.Height > context.MaxRenderSize.Height))
        Retire(context);
    const bool created = !context.Ffx;
    if (created && !CreateContext(context, d)) {
        context.Failed = true;
        SetStatus("FSR could not start; the game's FSR 2 is used (see the ENGINE log).");
        return false;
    }

    ffxDispatchDescUpscale out {};
    out.header.type = FFX_API_DISPATCH_DESC_TYPE_UPSCALE;
    out.commandList = d.CommandList;
    out.color = ToFfx(d.Color);
    out.depth = ToFfx(d.Depth);
    out.motionVectors = ToFfx(d.MotionVectors);
    out.exposure = ToFfx(d.Exposure);
    out.reactive = ToFfx(d.Reactive);
    out.transparencyAndComposition = ToFfx(d.Transparency);
    out.output = ToFfx(d.Output);
    out.jitterOffset = { d.JitterX, d.JitterY };
    out.motionVectorScale = { d.MotionVectorScaleX, d.MotionVectorScaleY };
    out.renderSize = { d.RenderSize.Width, d.RenderSize.Height };
    out.upscaleSize = { context.DisplaySize.Width, context.DisplaySize.Height };
    out.sharpness = m_sharpness;
    out.enableSharpening = out.sharpness > 0.0f;
    out.frameTimeDelta = d.FrameTimeDelta;
    out.preExposure = d.PreExposure;
    out.reset = d.Reset || created;
    out.cameraNear = d.CameraNear;
    out.cameraFar = d.CameraFar;
    out.cameraFovAngleVertical = d.CameraFovVertical;
    out.viewSpaceToMetersFactor = d.ViewSpaceToMeters > 0.0f ? d.ViewSpaceToMeters : 0.01f; // Unreal units are cm
    if (created)
        LOG_F(INFO,
              "FSR: first frame: render %ux%u, jitter %.3f %.3f, mv scale %.1f %.1f, dt %.2f ms, pre-exposure %.3f, "
              "near %g far %g fov %.3f, meters %g, exposure %p reactive %p transparency %p",
              d.RenderSize.Width, d.RenderSize.Height, d.JitterX, d.JitterY, d.MotionVectorScaleX, d.MotionVectorScaleY,
              d.FrameTimeDelta, d.PreExposure, d.CameraNear, d.CameraFar, d.CameraFovVertical, d.ViewSpaceToMeters,
              d.Exposure.Handle, d.Reactive.Handle, d.Transparency.Handle);
    auto* list = static_cast<ID3D12GraphicsCommandList*>(d.CommandList);
    BeginTimer(list);
    const auto result = g_ffx.Dispatch(&context.Ffx, &out.header);
    EndTimer(list);
    if (result != FFX_API_RETURN_OK) {
        context.Failed = true;
        Retire(context);
        LOG_F(ERROR, "FSR: dispatch failed (%u)", result);
        SetStatus("FSR failed; the game's FSR 2 is used (see the ENGINE log).");
        return false;
    }

    ffxQueryGetProviderVersion provider {};
    provider.header.type = FFX_API_QUERY_DESC_TYPE_GET_PROVIDER_VERSION;
    const bool known = created && g_ffx.Query(&context.Ffx, &provider.header) == FFX_API_RETURN_OK && provider.versionName;
    if (known) {
        m_version = provider.versionName;
        m_majorVersion = MajorVersion(m_version);
        LOG_F(INFO, "FSR: running version %s", m_version.c_str());
    }
    char text[128];
    std::snprintf(text, sizeof text, "Running FSR %s, %ux%u to %ux%u", m_version.c_str(), d.RenderSize.Width,
                  d.RenderSize.Height, context.DisplaySize.Width, context.DisplaySize.Height);
    SetStatus(text);
    return true;
}

} // namespace t8e
