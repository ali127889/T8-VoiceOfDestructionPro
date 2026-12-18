#pragma once
// Camera engine: finds cameras, captures pictures (Windows Media Foundation), applies the look effects, makes the small JPEG that is
// sent to the opponent and decodes the opponent's JPEG. Everything runs on two low-priority background threads: the game, the audio
// and the voice threads never wait for the camera. Included once, from menu.cpp.
#include <windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <mferror.h>
#include <wincodec.h>
#include <propidl.h>
#include <ocidl.h>
#include <wrl/client.h>
#include <thread>
#include <chrono>
#include <limits>
#include <cstdlib>
#include <algorithm>
#include "VoiceChat/CamProcess.h"

#pragma comment(lib, "mfplat.lib")
#pragma comment(lib, "mf.lib")
#pragma comment(lib, "mfreadwrite.lib")
#pragma comment(lib, "mfuuid.lib")
#pragma comment(lib, "windowscodecs.lib")

namespace camengine {
using Microsoft::WRL::ComPtr;
using namespace VoiceChat;

inline std::atomic<bool> quit{false};
inline std::thread captureThread, decodeThread, extraThread[2];
inline bool started = false;

inline uint64_t NowMs() { return GetTickCount64(); }
inline CamFx SnapshotFx(int idx = 0) { std::lock_guard lock(camFxMutex); return idx <= 0 ? camFxShared : camX[idx - 1].fx; }

// ---------------------------------------------------------------- device list
inline void ScanDevices() {
    std::vector<CamDeviceInfo> found;
    ComPtr<IMFAttributes> attrs;
    if (SUCCEEDED(MFCreateAttributes(&attrs, 1)) && SUCCEEDED(attrs->SetGUID(MF_DEVSOURCE_ATTRIBUTE_SOURCE_TYPE, MF_DEVSOURCE_ATTRIBUTE_SOURCE_TYPE_VIDCAP_GUID))) {
        IMFActivate** devices = nullptr; UINT32 count = 0;
        if (SUCCEEDED(MFEnumDeviceSources(attrs.Get(), &devices, &count)) && devices) {
            for (UINT32 i = 0; i < count; ++i) {
                CamDeviceInfo info; WCHAR* text = nullptr; UINT32 length = 0;
                if (SUCCEEDED(devices[i]->GetAllocatedString(MF_DEVSOURCE_ATTRIBUTE_FRIENDLY_NAME, &text, &length)) && text) { info.name = text; CoTaskMemFree(text); text = nullptr; }
                if (SUCCEEDED(devices[i]->GetAllocatedString(MF_DEVSOURCE_ATTRIBUTE_SOURCE_TYPE_VIDCAP_SYMBOLIC_LINK, &text, &length)) && text) { info.link = text; CoTaskMemFree(text); }
                if (info.name.empty()) info.name = L"Camera " + std::to_wstring(i + 1);
                if (!info.link.empty()) found.push_back(std::move(info));
                devices[i]->Release();
            }
            CoTaskMemFree(devices);
        }
    }
    for (auto& d : found) d.virt = CamIsPhoneOrVirtual(d.name);
    std::stable_partition(found.begin(), found.end(), [](const CamDeviceInfo& d) { return !d.virt; });   // real cameras first, phone / virtual last (this is also the "Camera 1, 2, ..." numbering)
    camAvailable = !found.empty();
    { std::lock_guard lock(camDeviceMutex); camDevices = std::move(found); }
    camScanDone = true; ++camScanSeq;
}

// ---------------------------------------------------------------- capture
struct Capture {
    ComPtr<IMFSourceReader> reader;
    int w = 0, h = 0, pitch = 0; bool bottomUp = false; int fps = 0;
};
// Which camera would be used right now (the same rule the capture thread uses; also used by the overlay to show the state without opening anything).
// Caller holds camDeviceMutex. Returns the symbolic link, empty = none; onlyVirtual = only phone / virtual cameras exist and they are not allowed.
inline std::wstring PickDeviceLocked(bool& onlyVirtual) {
    std::wstring link; onlyVirtual = false;
    for (const auto& d : camDevices) if (!camDeviceChoice.empty() && d.link == camDeviceChoice) link = d.link;
    if (link.empty() && !camDevices.empty()) {   // "Windows default" = the first camera in the list (real cameras first); phone / virtual ones are skipped unless allowed
        const bool allowV = camAllowVirtual.load();
        for (const auto& d : camDevices) if (allowV || !d.virt) { link = d.link; break; }
        if (link.empty()) onlyVirtual = true;
    }
    return link;
}
// The camera for camera 2 / 3 (idx 1 / 2): the one chosen for it, else the first camera not already used by a lower camera (phone / virtual only when allowed for it).
// Caller holds camDeviceMutex. Empty = none; onlyVirtual = only not-allowed phone / virtual cameras are left.
inline std::wstring PickDeviceForLocked(int idx, bool& onlyVirtual) {
    bool ov = false; std::wstring links[3];
    links[0] = PickDeviceLocked(ov);
    if (idx <= 0) { onlyVirtual = ov; return links[0]; }
    onlyVirtual = false;
    for (int j = 1; j <= idx && j <= 2; ++j) {
        const CamExtraState& Y = camX[j - 1]; std::wstring pick; bool skippedVirtual = false;
        if (Y.deviceChoice == kCamSameAsMain) pick = links[0];   // a copy of the main camera: no device of its own
        else for (const auto& d : camDevices) if (!Y.deviceChoice.empty() && d.link == Y.deviceChoice) pick = d.link;
        if (pick.empty()) {
            const bool allowV = Y.allowVirtual.load();
            for (const auto& d : camDevices) {
                bool used = false; for (int q = 0; q < j; ++q) if (links[q] == d.link) used = true;
                if (used) continue;
                if (d.virt && !allowV) { skippedVirtual = true; continue; }
                pick = d.link; break;
            }
        }
        links[j] = pick;
        if (j == idx) onlyVirtual = pick.empty() && skippedVirtual;
    }
    return links[idx];
}
inline int OpenCapture(Capture& cap, const CamFx& fx, int idx = 0) {   // returns 0 ok, 1 no camera, 2 cannot open, 3 format
    std::wstring link; bool any = false;
    {
        std::lock_guard lock(camDeviceMutex);
        any = !camDevices.empty();
        bool onlyV = false;
        link = PickDeviceForLocked(idx, onlyV);
        if (idx <= 0) { camOnlyVirtual = onlyV; camOpenLink = link; } else { camX[idx - 1].onlyVirtual = onlyV; camX[idx - 1].openLink = link; }
    }
    if (!any || link.empty()) return 1;
    ComPtr<IMFAttributes> attrs; ComPtr<IMFMediaSource> source;
    if (FAILED(MFCreateAttributes(&attrs, 2)) || FAILED(attrs->SetGUID(MF_DEVSOURCE_ATTRIBUTE_SOURCE_TYPE, MF_DEVSOURCE_ATTRIBUTE_SOURCE_TYPE_VIDCAP_GUID)) ||
        FAILED(attrs->SetString(MF_DEVSOURCE_ATTRIBUTE_SOURCE_TYPE_VIDCAP_SYMBOLIC_LINK, link.c_str())) || FAILED(MFCreateDeviceSource(attrs.Get(), &source))) return 2;
    ComPtr<IMFAttributes> readerAttrs;
    if (FAILED(MFCreateAttributes(&readerAttrs, 1))) return 2;
    readerAttrs->SetUINT32(MF_SOURCE_READER_ENABLE_VIDEO_PROCESSING, TRUE);   // lets Windows convert YUY2 / NV12 / MJPEG to plain RGB for us
    if (FAILED(MFCreateSourceReaderFromMediaSource(source.Get(), readerAttrs.Get(), &cap.reader))) return 2;
    // choose the camera mode closest to the wanted height and frame rate
    int bestScore = (std::numeric_limits<int>::max)(); ComPtr<IMFMediaType> best; UINT32 bw = 0, bh = 0, bfps = 0;
    for (DWORD i = 0;; ++i) {
        ComPtr<IMFMediaType> type;
        if (FAILED(cap.reader->GetNativeMediaType(MF_SOURCE_READER_FIRST_VIDEO_STREAM, i, &type))) break;
        UINT32 w = 0, h = 0, num = 0, den = 1;
        if (FAILED(MFGetAttributeSize(type.Get(), MF_MT_FRAME_SIZE, &w, &h)) || !w || !h) continue;
        MFGetAttributeRatio(type.Get(), MF_MT_FRAME_RATE, &num, &den);
        const int fps = den ? static_cast<int>(num / den) : 0;
        const int score = std::abs(static_cast<int>(h) - fx.capH) * 4 + std::abs(fps - fx.capFps) * 10 + (fps < 10 ? 2000 : 0);
        if (score < bestScore) { bestScore = score; best = type; bw = w; bh = h; bfps = static_cast<UINT32>(fps); }
    }
    if (!best) return 3;
    if (FAILED(cap.reader->SetCurrentMediaType(MF_SOURCE_READER_FIRST_VIDEO_STREAM, nullptr, best.Get()))) return 3;
    ComPtr<IMFMediaType> out;
    if (FAILED(MFCreateMediaType(&out))) return 3;
    out->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video); out->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_RGB32);
    MFSetAttributeSize(out.Get(), MF_MT_FRAME_SIZE, bw, bh);
    if (FAILED(cap.reader->SetCurrentMediaType(MF_SOURCE_READER_FIRST_VIDEO_STREAM, nullptr, out.Get()))) return 3;
    ComPtr<IMFMediaType> cur; INT32 stride = 0;
    if (SUCCEEDED(cap.reader->GetCurrentMediaType(MF_SOURCE_READER_FIRST_VIDEO_STREAM, &cur)) && cur) {
        UINT32 w = 0, h = 0;
        if (SUCCEEDED(MFGetAttributeSize(cur.Get(), MF_MT_FRAME_SIZE, &w, &h)) && w && h) { bw = w; bh = h; }
        UINT32 raw = 0;
        if (SUCCEEDED(cur->GetUINT32(MF_MT_DEFAULT_STRIDE, &raw))) stride = static_cast<INT32>(raw);
    }
    if (!stride) stride = -static_cast<INT32>(bw * 4);   // RGB32 is bottom-up unless the type says otherwise
    cap.w = static_cast<int>(bw); cap.h = static_cast<int>(bh); cap.fps = static_cast<int>(bfps);
    cap.pitch = std::abs(stride); cap.bottomUp = stride < 0;
    if (cap.pitch < cap.w * 4) return 3;
    return 0;
}

// ---------------------------------------------------------------- JPEG (Windows Imaging Component)
inline bool EncodeJpeg(IWICImagingFactory* factory, const camproc::Img& img, float quality, std::vector<uint8_t>& out) {
    if (!factory || img.w < 2 || img.h < 2) return false;
    static thread_local std::vector<uint8_t> bgr;
    camproc::ToBgr24(img, bgr);
    ComPtr<IStream> stream; ComPtr<IWICBitmapEncoder> encoder; ComPtr<IWICBitmapFrameEncode> frame; ComPtr<IPropertyBag2> props;
    if (FAILED(CreateStreamOnHGlobal(nullptr, TRUE, &stream)) || FAILED(factory->CreateEncoder(GUID_ContainerFormatJpeg, nullptr, &encoder)) ||
        FAILED(encoder->Initialize(stream.Get(), WICBitmapEncoderNoCache)) || FAILED(encoder->CreateNewFrame(&frame, &props))) return false;
    PROPBAG2 option{}; option.pstrName = const_cast<LPOLESTR>(L"ImageQuality");
    VARIANT value; VariantInit(&value); value.vt = VT_R4; value.fltVal = quality;
    props->Write(1, &option, &value);
    WICPixelFormatGUID format = GUID_WICPixelFormat24bppBGR;
    if (FAILED(frame->Initialize(props.Get())) || FAILED(frame->SetSize(img.w, img.h)) || FAILED(frame->SetPixelFormat(&format)) ||
        format != GUID_WICPixelFormat24bppBGR || FAILED(frame->WritePixels(img.h, img.w * 3, static_cast<UINT>(bgr.size()), bgr.data())) ||
        FAILED(frame->Commit()) || FAILED(encoder->Commit())) return false;
    STATSTG stat{};
    if (FAILED(stream->Stat(&stat, STATFLAG_NONAME)) || stat.cbSize.QuadPart == 0 || stat.cbSize.QuadPart > 90000) return false;
    LARGE_INTEGER zero{}; ULONG read = 0;
    if (FAILED(stream->Seek(zero, STREAM_SEEK_SET, nullptr))) return false;
    out.resize(static_cast<size_t>(stat.cbSize.QuadPart));
    return SUCCEEDED(stream->Read(out.data(), static_cast<ULONG>(out.size()), &read)) && read == out.size();
}
inline bool DecodeJpeg(IWICImagingFactory* factory, const std::vector<uint8_t>& data, camproc::Img& img) {
    if (!factory || data.size() < 100 || data.size() > 90000) return false;
    ComPtr<IWICStream> stream; ComPtr<IWICBitmapDecoder> decoder; ComPtr<IWICBitmapFrameDecode> frame; ComPtr<IWICFormatConverter> converter;
    if (FAILED(factory->CreateStream(&stream)) || FAILED(stream->InitializeFromMemory(const_cast<BYTE*>(data.data()), static_cast<DWORD>(data.size()))) ||
        FAILED(factory->CreateDecoderFromStream(stream.Get(), nullptr, WICDecodeMetadataCacheOnDemand, &decoder)) || FAILED(decoder->GetFrame(0, &frame))) return false;
    UINT w = 0, h = 0;
    if (FAILED(frame->GetSize(&w, &h)) || w < 2 || h < 2 || w > 640 || h > 360) return false;   // never trust the size an opponent sends
    if (FAILED(factory->CreateFormatConverter(&converter)) ||
        FAILED(converter->Initialize(frame.Get(), GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom))) return false;
    img.w = static_cast<int>(w); img.h = static_cast<int>(h); img.rgba.resize(static_cast<size_t>(w) * h * 4);
    return SUCCEEDED(converter->CopyPixels(nullptr, w * 4, static_cast<UINT>(img.rgba.size()), img.rgba.data()));
}

// A screenshot the user chose for the scene preview (PNG / JPEG / BMP). Runs on a short-lived thread, never the render thread.
inline bool LoadImageFile(const std::wstring& path, UINT maxW, UINT maxH, camproc::Img& img) {
    WIN32_FILE_ATTRIBUTE_DATA info{};
    if (!GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &info)) return false;
    if (info.nFileSizeHigh != 0 || info.nFileSizeLow > 60u * 1024 * 1024) return false;   // never read huge files
    ComPtr<IWICImagingFactory> factory;
    if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory)))) return false;
    ComPtr<IWICBitmapDecoder> decoder; ComPtr<IWICBitmapFrameDecode> frame; ComPtr<IWICBitmapScaler> scaler; ComPtr<IWICFormatConverter> converter;
    if (FAILED(factory->CreateDecoderFromFilename(path.c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &decoder)) || FAILED(decoder->GetFrame(0, &frame))) return false;
    UINT w = 0, h = 0;
    if (FAILED(frame->GetSize(&w, &h)) || w < 2 || h < 2 || static_cast<unsigned long long>(w) * h > 64ull * 1024 * 1024) return false;
    const double ratio = (std::min)(1.0, (std::min)(static_cast<double>(maxW) / w, static_cast<double>(maxH) / h));
    const UINT nw = (std::max)(2u, static_cast<UINT>(w * ratio)), nh = (std::max)(2u, static_cast<UINT>(h * ratio));
    if (FAILED(factory->CreateBitmapScaler(&scaler)) || FAILED(scaler->Initialize(frame.Get(), nw, nh, WICBitmapInterpolationModeFant)) ||
        FAILED(factory->CreateFormatConverter(&converter)) ||
        FAILED(converter->Initialize(scaler.Get(), GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom))) return false;
    img.w = static_cast<int>(nw); img.h = static_cast<int>(nh); img.rgba.resize(static_cast<size_t>(nw) * nh * 4);
    return SUCCEEDED(converter->CopyPixels(nullptr, nw * 4, static_cast<UINT>(img.rgba.size()), img.rgba.data()));
}

inline void Publish(std::shared_ptr<const CamFrame>& slot, camproc::Img& img, uint64_t id) {
    auto frame = std::make_shared<CamFrame>(); frame->w = img.w; frame->h = img.h; frame->id = id; frame->rgba = std::move(img.rgba);
    std::lock_guard lock(camMutex); slot = std::move(frame);
}

// Sample opponent picture of the previews: a copy of my picture (or the placeholder person) with the same receive-side effects as a real opponent
// picture (greyscale / pixelate) and the opponent-window blur, so every opponent setting shows on the preview.
inline void PublishSample(const camproc::Img& src, camproc::Img& a, camproc::Img& b, int ch) {
    const CamFx fx = SnapshotFx(); CamFx rx; rx.saturation = 100; rx.pixelate = fx.rxPixelate;
    if (src.h > 360) camproc::Downscale(src, 360, a); else a = src;
    camproc::ApplyFx(a, rx, fx.rxGrey);
    if (const int bl = (std::clamp)(camSampleBlur[ch].load(), 0, 3); bl > 0) {
        camproc::Downscale(a, (std::max)(8, a.h / (bl == 1 ? 3 : bl == 2 ? 6 : 12)), b); camproc::BoxBlur(b, 1);
        Publish(camSampleFrame[ch], b, ++camSampleId);
    } else Publish(camSampleFrame[ch], a, ++camSampleId);
}
// A drawn person (face and shoulders in front of a room with a window, a poster and a shelf) for when no camera picture is wanted.
// Plenty of colour, edges and fine detail on purpose, so blur, grey, pixelate and the other effects are easy to judge on it.
inline void MakePlaceholder(camproc::Img& img) {
    img.w = 320; img.h = 180; img.rgba.assign(static_cast<size_t>(img.w) * img.h * 4, 255);
    const auto mix = [](float& c, float v, float cov) { c += (v - c) * cov; };
    for (int y = 0; y < img.h; ++y) for (int x = 0; x < img.w; ++x) {
        const float fx = static_cast<float>(x) + 0.5f, fy = static_cast<float>(y) + 0.5f;
        float r = 206 - 28 * fy / img.h, g = 190 - 30 * fy / img.h, b = 164 - 30 * fy / img.h;   // warm wall
        const auto rect = [&](float x0, float y0, float x1, float y1, float cr, float cg, float cb) { if (fx >= x0 && fx < x1 && fy >= y0 && fy < y1) { r = cr; g = cg; b = cb; } };
        const auto ell = [&](float cx, float cy, float rx, float ry) {   // soft-edged ellipse coverage 0..1
            const float dx = (fx - cx) / rx, dy = (fy - cy) / ry, d = std::sqrt(dx * dx + dy * dy);
            return (std::clamp)((1.0f - d) * (std::min)(rx, ry) + 0.5f, 0.0f, 1.0f);
        };
        // window with a bright sky, cross bars and a frame (left)
        rect(14, 18, 84, 98, 90, 70, 50); rect(18, 22, 80, 94, 150, 205, 240); rect(18, 22, 80, 40, 120, 185, 235);
        rect(47, 22, 51, 94, 235, 235, 235); rect(18, 56, 80, 60, 235, 235, 235);
        // poster with colour blocks (right)
        rect(240, 22, 304, 88, 245, 245, 240); rect(246, 28, 270, 52, 215, 60, 55); rect(274, 28, 298, 52, 60, 160, 85);
        rect(246, 56, 270, 82, 60, 100, 200); rect(274, 56, 298, 82, 240, 190, 50);
        // shelf with books (right, low)
        rect(232, 112, 320, 116, 110, 80, 55);
        for (int k = 0; k < 7; ++k) rect(236.0f + k * 12.0f, 94.0f - (k % 3) * 4.0f, 244.0f + k * 12.0f, 112, 70 + k * 25 % 150, 90 + k * 40 % 140, 140 + k * 17 % 100);
        // shoulders / shirt
        { const float c = ell(160, 208, 98, 74); if (c > 0) { mix(r, 196, c); mix(g, 58, c); mix(b, 62, c); } }
        { const float c = ell(160, 206, 70, 52); if (c > 0) { mix(r, 168, c * 0.5f); mix(g, 42, c * 0.5f); mix(b, 48, c * 0.5f); } }
        // neck
        rect(146, 108, 174, 138, 205, 150, 120);
        { const float c = ell(160, 142, 24, 12); if (c > 0) { mix(r, 205, c); mix(g, 150, c); mix(b, 120, c); } }
        // collar (white V)
        if (fy > 128 && fy < 150 && std::fabs(fx - 160.0f) < (fy - 128.0f) * 0.9f + 3.0f && std::fabs(fx - 160.0f) > (fy - 128.0f) * 0.55f) { r = 240; g = 240; b = 244; }
        // ears
        { const float c = ell(125, 82, 6, 10) + ell(195, 82, 6, 10); if (c > 0) { const float k = (std::min)(1.0f, c); mix(r, 222, k); mix(g, 168, k); mix(b, 138, k); } }
        // head with simple shading (light from the left)
        { const float c = ell(160, 80, 35, 44); if (c > 0) { const float sh = 1.0f - 0.12f * (std::clamp)((fx - 140.0f) / 60.0f, 0.0f, 1.0f); mix(r, 238 * sh, c); mix(g, 188 * sh, c); mix(b, 152 * sh, c); } }
        // hair
        { const float h = ell(160, 80, 37, 46) * (fy < 62.0f + 6.0f * std::cos((fx - 160.0f) / 12.0f) ? 1.0f : 0.0f); if (h > 0) { mix(r, 58, h); mix(g, 40, h); mix(b, 30, h); } }
        // eyebrows, eyes (white + iris + pupil), nose shadow, mouth, cheeks
        { const float c = ell(147, 69, 10, 2.2f) + ell(173, 69, 10, 2.2f); if (c > 0) { const float k = (std::min)(1.0f, c); mix(r, 70, k); mix(g, 48, k); mix(b, 34, k); } }
        { const float c = ell(147, 77, 7, 4) + ell(173, 77, 7, 4); if (c > 0) { const float k = (std::min)(1.0f, c); mix(r, 250, k); mix(g, 250, k); mix(b, 250, k); } }
        { const float c = ell(148, 77, 3.4f, 3.4f) + ell(172, 77, 3.4f, 3.4f); if (c > 0) { const float k = (std::min)(1.0f, c); mix(r, 70, k); mix(g, 120, k); mix(b, 170, k); } }
        { const float c = ell(148, 77, 1.6f, 1.6f) + ell(172, 77, 1.6f, 1.6f); if (c > 0) { const float k = (std::min)(1.0f, c); mix(r, 15, k); mix(g, 15, k); mix(b, 20, k); } }
        { const float c = ell(160, 92, 5, 7); if (c > 0) { mix(r, 214, c * 0.55f); mix(g, 150, c * 0.55f); mix(b, 122, c * 0.55f); } }
        { const float c = ell(160, 106, 11, 3.0f); if (c > 0) { mix(r, 168, c); mix(g, 72, c); mix(b, 78, c); } }
        { const float c = ell(140, 96, 8, 5) + ell(180, 96, 8, 5); if (c > 0) { const float k = (std::min)(1.0f, c) * 0.35f; mix(r, 235, k); mix(g, 120, k); mix(b, 120, k); } }
        uint8_t* p = img.rgba.data() + (static_cast<size_t>(y) * img.w + x) * 4;
        p[0] = static_cast<uint8_t>((std::clamp)(r, 0.0f, 255.0f)); p[1] = static_cast<uint8_t>((std::clamp)(g, 0.0f, 255.0f)); p[2] = static_cast<uint8_t>((std::clamp)(b, 0.0f, 255.0f));
    }
}

// ---------------------------------------------------------------- capture thread
// One of these runs for each camera (idx 0 = camera 1 with the original globals, 1 / 2 = cameras 2 / 3). A thread for an extra camera does nothing
// (and holds no camera) while that camera is not in use.
inline void CaptureLoop(int idx) {
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
    const HRESULT com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    const bool mf = SUCCEEDED(MFStartup(MF_VERSION, MFSTARTUP_FULL));
    ComPtr<IWICImagingFactory> factory;
    CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory));
    const bool isMain = idx == 0;
    CamExtraState& X = camX[isMain ? 0 : idx - 1];
    std::atomic<bool>& liveR = isMain ? camLive : X.live;
    std::atomic<int>& errorR = isMain ? camError : X.error;
    std::atomic<int>& devReq = isMain ? camDeviceRequest : X.deviceRequest;
    std::atomic<uint64_t>& wantedUntil = isMain ? camLocalWantedUntil : X.localWantedUntil;
    std::atomic<uint64_t>& lastFrameR = isMain ? camLastFrameAt : X.lastFrameAt;
    std::atomic<int>& capW = isMain ? camCaptureW : X.captureW;
    std::atomic<int>& capHR = isMain ? camCaptureH : X.captureH;
    std::atomic<int>& capFpsR = isMain ? camCaptureFps : X.captureFps;
    std::atomic<int>& openSeqR = isMain ? camOpenSeq : X.openSeq;
    std::atomic<int>& cpuR = isMain ? camCpuUs : X.cpuUs;
    std::atomic<uint32_t>& txSeqR = isMain ? camTxSeq : X.txSeq;
    std::atomic<int>& txLevelR = isMain ? camTxLevel : X.txLevel;
    std::mutex& txMu = isMain ? camTxMutex : X.txMutex;
    std::vector<uint8_t>& txJ = isMain ? camTxJpeg : X.txJpeg;
    std::atomic<int>& effLevelR = isMain ? camEffLevel : X.effLevel;
    std::atomic<int>& effRankR = isMain ? camEffFpsRank : X.effFpsRank;
    std::atomic<int>& blurEffR = isMain ? camMineBlurEff : X.mineBlurEff;
    std::atomic<uint64_t>& serveUntilR = isMain ? camServeUntil : X.serveUntil;
    std::shared_ptr<const CamFrame>& localFrameR = isMain ? camLocalFrame : X.localFrame;
    Capture cap; bool open = false; int deviceSeen = -1, scanSeen = camScanSeq.load(); uint64_t retryAt = 0, nextLocal = 0, nextTx = 0, localId = 0, lastFpsAt = 0; int fpsCount = 0;
    uint64_t cpuAccum = 0, slowLogAt = 0; int cpuCount = 0; camproc::Img full, sendImg, shownImg, sampleA, sampleB;   // pictures reuse their memory: no allocation per frame
    uint64_t lastWanted = 0, lastRawAt = 0, lastRawId = 0; int lastErrLogged = 0;
    const std::string tag = isMain ? "ENGINE " : "ENGINE cam" + std::to_string(idx + 1) + " ";
    while (!quit.load() && mf) {
        const uint64_t now = NowMs();
        if (isMain) { if (camScanRequest.exchange(false)) { if (open) { cap = {}; open = false; liveR = false; } ScanDevices(); retryAt = 0; } }
        else if (scanSeen != camScanSeq.load()) { scanSeen = camScanSeq.load(); if (open) { cap = {}; open = false; liveR = false; } retryAt = 0; }
        const bool inUse = isMain || camCount.load() > idx || now < wantedUntil.load();   // an extra camera exists only while I use that many cameras
        const bool serving = isMain ? (camServeUntil.load() > now && camShare.load() && camLagState.load() != 2)
                                    : (inUse && serveUntilR.load() > now && camShare.load() && X.share.load() && camLagState.load() != 2);
        const bool wantLocal = now < wantedUntil.load();
        bool dup = false;   // camera 2 / 3 set to 'same camera as the main camera'
        if (!isMain) { std::lock_guard lock(camDeviceMutex); dup = X.deviceChoice == kCamSameAsMain; }
        const bool rawWanted = isMain && now < camRawWantedUntil.load();   // a copy camera needs the main camera's picture
        const bool wantNow = mf && inUse && (wantLocal || rawWanted || (camMaster.load() && camMyOn.load() && serving));   // wantLocal: an overlay window or the preview is showing this camera
        if (wantNow) lastWanted = now;
        const bool want = wantNow || (open && mf && inUse && camMaster.load() && now - lastWanted < 5000);   // stays open 5 s after the last need (back-to-back matches); never when cameras are switched off
        const int deviceTick = devReq.load();
        if (open && (!want || deviceTick != deviceSeen)) {   // switched off, or another camera / mode chosen: release the camera (its light goes out)
            cap = {}; open = false; liveR = false;
            CamLog(tag + std::string("camera released (") + (!want ? "nobody needs it" : "device or mode changed") + ")");
            std::lock_guard lock(camMutex); localFrameR.reset();
        }
        if (!want) { Sleep(isMain ? 120 : 200); continue; }
        if (dup && open) { cap = {}; open = false; CamLog(tag + "own camera released (now a copy of the main camera)"); }
        uint64_t t = 0; CamFx fx; bool needLocal = false, needTx = false;
        LARGE_INTEGER q0{}, q1{}, freq{};
        if (dup) {   // copy camera: no device of its own, it takes the main camera's picture and applies its own look and quality
            camRawWantedUntil = now + 1500;
            bool got = false;
            { std::lock_guard lock(camRawMutex); if (camRawId != lastRawId && camRawW > 1 && camRawH > 1) { full.w = camRawW; full.h = camRawH; full.rgba = camRawRgba; lastRawId = camRawId; got = true; } }
            if (!got) { if (now - lastRawAt > 1500) { liveR = false; errorR = camError.load(); } Sleep(10); continue; }
            t = NowMs(); lastRawAt = t; fx = SnapshotFx(idx);
            needLocal = t < wantedUntil.load() && t >= nextLocal;
            needTx = serving && t >= nextTx;
            liveR = true; errorR = 0; lastFrameR = t;
            if (!needLocal && !needTx) continue;
            QueryPerformanceCounter(&q0); QueryPerformanceFrequency(&freq);
        } else {
        if (!open) {
            if (deviceTick != deviceSeen) retryAt = 0;   // another camera / tickbox / Scan: look again straight away, not after the 3 s wait
            if (now < retryAt) { Sleep(100); continue; }
            deviceSeen = deviceTick;
            const int result = OpenCapture(cap, SnapshotFx(idx), idx);
            errorR = result;
            if (result != lastErrLogged && result != 0) CamLog(tag + "camera could not be opened, reason " + std::to_string(result) + " (1 none found, 2 busy / blocked, 3 format)");
            lastErrLogged = result;
            if (result != 0) { cap = {}; retryAt = now + (result == 1 ? 3000 : 2500); liveR = false; Sleep(100); continue; }
            open = true; ++openSeqR; capW = cap.w; capHR = cap.h; capFpsR = cap.fps; fpsCount = 0; lastFpsAt = now;
            CamLog(tag + "camera opened " + std::to_string(cap.w) + "x" + std::to_string(cap.h) + " @" + std::to_string(cap.fps) + " fps (asked for " + std::to_string(SnapshotFx(idx).capH) + "p)");
        }
        DWORD flags = 0; ComPtr<IMFSample> sample; LONGLONG stamp = 0;
        const HRESULT hr = cap.reader->ReadSample(MF_SOURCE_READER_FIRST_VIDEO_STREAM, 0, nullptr, &flags, &stamp, &sample);
        if (FAILED(hr) || (flags & (MF_SOURCE_READERF_ERROR | MF_SOURCE_READERF_ENDOFSTREAM))) {   // unplugged or taken by another program
            cap = {}; open = false; liveR = false; errorR = 2; retryAt = NowMs() + 2500; continue;
        }
        if (!sample) continue;
        t = NowMs();
        fx = SnapshotFx(idx);
        needLocal = t < wantedUntil.load() && t >= nextLocal;
        needTx = serving && t >= nextTx;
        liveR = true; errorR = 0; lastFrameR = t;
        const bool needRaw = isMain && t < camRawWantedUntil.load();   // a copy camera wants my picture
        if (!needLocal && !needTx && !needRaw) continue;   // nobody needs this picture: skip all the work
        QueryPerformanceCounter(&q0); QueryPerformanceFrequency(&freq);
        ComPtr<IMFMediaBuffer> buffer; BYTE* data = nullptr; DWORD max = 0, cur = 0;
        if (FAILED(sample->ConvertToContiguousBuffer(&buffer)) || FAILED(buffer->Lock(&data, &max, &cur))) continue;
        if (static_cast<size_t>(cur) >= static_cast<size_t>(cap.pitch) * cap.h) camproc::ScaleFromBgrx(data, cap.w, cap.h, cap.pitch, cap.bottomUp, fx.aspect, fx.displayH, full);
        else full = {};
        buffer->Unlock();
        if (full.w < 2) continue;
        if (needRaw) { std::lock_guard lock(camRawMutex); camRawRgba = full.rgba; camRawW = full.w; camRawH = full.h; ++camRawId; }   // before my own look is applied
        }
        if (full.w < 2) continue;
        camproc::ApplyFx(full, fx);
        if (needTx) {
            const int level = (std::clamp)(effLevelR.load(), 0, kCamLevelCount - 1);
            nextTx = t + 1000 / CamFpsOf(level, effRankR.load());
            camproc::Downscale(full, (std::min)(kCamLevels[level].h, full.h), sendImg);
            if (t < camBlurUntil.load()) { camproc::Pixelate(sendImg, sendImg.h <= 135 ? 2 : sendImg.h <= 240 ? 4 : 6); camproc::BoxBlur(sendImg, 1); }   // blurred start: only the picture that is SENT, only for the first seconds
            std::vector<uint8_t> jpeg;
            if (EncodeJpeg(factory.Get(), sendImg, kCamLevels[level].quality, jpeg)) {
                std::lock_guard lock(txMu); txJ = std::move(jpeg); txLevelR = level; ++txSeqR;
            }
        }
        if (needLocal) {
            nextLocal = t + 33;
            if (isMain) for (int ch = 0; ch < 2; ++ch) if (t < camSampleUntil[ch].load() && t - camSampleOwnAt[ch].load() < 1500) PublishSample(full, sampleA, sampleB, ch);   // sample opponent window shows my camera (before 'full' is handed over below)
            if (const int bl = blurEffR.load(); bl > 0) {   // blurred window (display only): a much smaller copy, blurred once; the screen stretches it smoothly
                camproc::Downscale(full, (std::max)(8, full.h / (bl == 1 ? 3 : bl == 2 ? 6 : 12)), shownImg); camproc::BoxBlur(shownImg, 1);
                Publish(localFrameR, shownImg, ++localId);
            } else Publish(localFrameR, full, ++localId);
        }
        QueryPerformanceCounter(&q1);
        cpuAccum += static_cast<uint64_t>((q1.QuadPart - q0.QuadPart) * 1000000 / freq.QuadPart); ++cpuCount; ++fpsCount;
        { const uint64_t spent = static_cast<uint64_t>((q1.QuadPart - q0.QuadPart) * 1000 / freq.QuadPart); if (spent > 40 && t - slowLogAt > 1000) { slowLogAt = t; CamLog(tag + "one camera picture took " + std::to_string(spent) + " ms to process (cpu busy or camera mode too big)"); } }
        if (t - lastFpsAt >= 1000) { cpuR = static_cast<int>(cpuAccum / (std::max)(1, cpuCount)); cpuAccum = 0; cpuCount = 0; fpsCount = 0; lastFpsAt = t; }
    }
    cap = {}; liveR = false;
    if (mf) MFShutdown();
    if (SUCCEEDED(com)) CoUninitialize();
}

// ---------------------------------------------------------------- decode thread (opponent's pictures: camera 1 and, when they send them, cameras 2 and 3)
inline void DecodeLoop() {
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
    const HRESULT com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    ComPtr<IWICImagingFactory> factory;
    CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory));
    uint32_t seen[3] = {camRxSeq.load(), camX[0].rxSeq.load(), camX[1].rxSeq.load()}; uint64_t id[3] = {0, 0, 0}, fpsAt = NowMs(); int fpsCount[3] = {0, 0, 0};
    std::vector<uint8_t> jpeg; camproc::Img img, blurred;
    while (!quit.load()) {
        bool any = false;
        for (int k = 0; k < 3; ++k) {
            std::atomic<uint32_t>& seqR = k == 0 ? camRxSeq : camX[k > 0 ? k - 1 : 0].rxSeq;
            const uint32_t seq = seqR.load();
            if (seq == seen[k]) continue;
            seen[k] = seq; any = true;
            { std::mutex& mu = k == 0 ? camRxMutex : camX[k - 1].rxMutex; std::lock_guard lock(mu); jpeg = k == 0 ? camRxJpeg : camX[k - 1].rxJpeg; }
            if (!camMaster.load() || !camWatch.load() || (k > 0 && !camX[k - 1].watch.load()) || !DecodeJpeg(factory.Get(), jpeg, img)) continue;
            const CamFx fx = SnapshotFx(); CamFx rx; rx.saturation = 100; rx.pixelate = fx.rxPixelate;
            camproc::ApplyFx(img, rx, fx.rxGrey);
            std::shared_ptr<const CamFrame>& slot = k == 0 ? camRemoteFrame : camX[k - 1].remoteFrame;
            const int bl = k == 0 ? camOppBlurEff.load() : camX[k - 1].oppBlurEff.load();
            if (bl > 0) {
                camproc::Downscale(img, (std::max)(8, img.h / (bl == 1 ? 3 : bl == 2 ? 6 : 12)), blurred); camproc::BoxBlur(blurred, 1);
                Publish(slot, blurred, ++id[k]);
            } else Publish(slot, img, ++id[k]);
            (k == 0 ? camRemoteFrameAt : camX[k - 1].remoteFrameAt) = NowMs();
            ++fpsCount[k];
        }
        const auto t = NowMs();
        if (t - fpsAt >= 1000) { camRxFps = fpsCount[0]; camX[0].rxFps = fpsCount[1]; camX[1].rxFps = fpsCount[2]; fpsCount[0] = fpsCount[1] = fpsCount[2] = 0; fpsAt = t; }
        if (!any) Sleep(camMaster.load() && camWatch.load() ? 8 : 100);
    }
    if (SUCCEEDED(com)) CoUninitialize();
}

inline void Start() {
    if (started) return;
    started = true; quit = false;
    captureThread = std::thread(CaptureLoop, 0);
    extraThread[0] = std::thread(CaptureLoop, 1);
    extraThread[1] = std::thread(CaptureLoop, 2);
    decodeThread = std::thread(DecodeLoop);
}
inline void Stop() {
    if (!started) return;
    quit = true;
    if (captureThread.joinable()) captureThread.join();
    for (auto& th : extraThread) if (th.joinable()) th.join();
    if (decodeThread.joinable()) decodeThread.join();
    started = false;
}
}  // namespace camengine
