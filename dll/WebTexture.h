#pragma once
// Browser-window pictures as DX12 textures (same pattern as CamTexture.h). Slot i uses descriptor kFirstDescriptor + i.
// A texture is made when the first picture of a window arrives, remade when the picture size changes, and a new picture is copied
// only when it changed AND the overlay drew that window in the last second. Freed 10 s after a window stops being drawn.
#include <d3d12.h>
#include "imgui/imgui.h"
#include <cstdint>
#include <cstring>
#include <memory>
#include "WebWindows.h"

namespace webtex {
constexpr int kSlots = webwin::kMax;
constexpr UINT kFirstDescriptor = 8;   // 0 font, 1-7 camera, 24-25 camera, 8-23 browser windows (16 slots)
struct Slot {
    ID3D12Resource* tex = nullptr; ID3D12Resource* upload = nullptr; uint8_t* mapped = nullptr;
    UINT rowPitch = 0, texW = 0, texH = 0; uint64_t uploadedId = 0; int w = 0, h = 0;
    bool valid = false, viewReady = false; uint64_t wantedAt = 0; D3D12_GPU_DESCRIPTOR_HANDLE gpu{};
};
inline Slot slots[kSlots];
inline ID3D12Device* device = nullptr;
inline ID3D12DescriptorHeap* heap = nullptr;

inline void Want(int slot, uint64_t now) { if (slot >= 0 && slot < kSlots) { slots[slot].wantedAt = now; webwin::wantedAt[slot] = now; } }
inline bool Ready(int slot) { return slot >= 0 && slot < kSlots && slots[slot].valid && slots[slot].viewReady; }
inline ImU64 Id(int slot) { return static_cast<ImU64>(slots[slot].gpu.ptr); }

inline void CreateView(int i) {
    Slot& s = slots[i];
    if (!device || !heap || !s.tex) { s.viewReady = false; return; }
    const UINT inc = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
    D3D12_CPU_DESCRIPTOR_HANDLE cpu = heap->GetCPUDescriptorHandleForHeapStart(); cpu.ptr += static_cast<SIZE_T>(inc) * (kFirstDescriptor + i);
    s.gpu = heap->GetGPUDescriptorHandleForHeapStart(); s.gpu.ptr += static_cast<UINT64>(inc) * (kFirstDescriptor + i);
    D3D12_SHADER_RESOURCE_VIEW_DESC srv{};
    srv.Format = DXGI_FORMAT_R8G8B8A8_UNORM; srv.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
    srv.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING; srv.Texture2D.MipLevels = 1;
    device->CreateShaderResourceView(s.tex, &srv, cpu);
    s.viewReady = true;
}
inline void OnHeap(ID3D12Device* dev, ID3D12DescriptorHeap* h) {
    device = dev; heap = h;
    for (int i = 0; i < kSlots; ++i) { slots[i].viewReady = false; if (slots[i].tex) CreateView(i); }
}
inline void DetachHeap() { heap = nullptr; for (auto& s : slots) { s.viewReady = false; s.valid = false; s.uploadedId = 0; } }
inline void Free(Slot& s) {
    if (s.upload) { if (s.mapped) s.upload->Unmap(0, nullptr); s.upload->Release(); }
    if (s.tex) s.tex->Release();
    s = {};
}
inline bool CreateResources(Slot& s, UINT w, UINT h) {
    if (!device) return false;
    D3D12_HEAP_PROPERTIES defHeap{}; defHeap.Type = D3D12_HEAP_TYPE_DEFAULT;
    D3D12_RESOURCE_DESC desc{};
    desc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D; desc.Width = w; desc.Height = h; desc.DepthOrArraySize = 1; desc.MipLevels = 1;
    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM; desc.SampleDesc.Count = 1; desc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
    if (FAILED(device->CreateCommittedResource(&defHeap, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, nullptr, IID_PPV_ARGS(&s.tex)))) return false;
    D3D12_PLACED_SUBRESOURCE_FOOTPRINT fp{}; UINT rows = 0; UINT64 rowSize = 0, total = 0;
    device->GetCopyableFootprints(&desc, 0, 1, 0, &fp, &rows, &rowSize, &total);
    s.rowPitch = fp.Footprint.RowPitch;
    D3D12_HEAP_PROPERTIES upHeap{}; upHeap.Type = D3D12_HEAP_TYPE_UPLOAD;
    D3D12_RESOURCE_DESC buf{};
    buf.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER; buf.Width = total; buf.Height = 1; buf.DepthOrArraySize = 1; buf.MipLevels = 1;
    buf.Format = DXGI_FORMAT_UNKNOWN; buf.SampleDesc.Count = 1; buf.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    if (FAILED(device->CreateCommittedResource(&upHeap, D3D12_HEAP_FLAG_NONE, &buf, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&s.upload)))) { s.tex->Release(); s.tex = nullptr; return false; }
    void* mapped = nullptr; D3D12_RANGE none{0, 0};
    if (FAILED(s.upload->Map(0, &none, &mapped)) || !mapped) { s.upload->Release(); s.upload = nullptr; s.tex->Release(); s.tex = nullptr; return false; }
    s.mapped = static_cast<uint8_t*>(mapped); s.texW = w; s.texH = h;
    return true;
}
// Called once per overlay frame with the command list open, before the render pass. The previous list has finished, so resources may be released here.
inline void Record(ID3D12GraphicsCommandList* cl, uint64_t now) {
    if (!cl || !device || !heap) return;
    for (int i = 0; i < kSlots; ++i) {
        Slot& s = slots[i];
        if (s.tex && (!s.wantedAt || now - s.wantedAt > 10000)) { Free(s); continue; }
        if (!s.wantedAt || now - s.wantedAt > 1000) continue;
        std::shared_ptr<const webwin::Frame> frame = webwin::GetFrame(i);
        if (!frame || frame->w < 2 || frame->h < 2) { s.valid = false; continue; }
        if (s.tex && (s.texW != static_cast<UINT>(frame->w) || s.texH != static_cast<UINT>(frame->h))) Free(s);   // size changed (quality or resize)
        if (!s.tex) { s.wantedAt = now; if (!CreateResources(s, static_cast<UINT>(frame->w), static_cast<UINT>(frame->h))) continue; }
        if (!s.viewReady) CreateView(i);
        if (!s.viewReady) continue;
        if (frame->id == s.uploadedId && s.valid) continue;
        for (int y = 0; y < frame->h; ++y) memcpy(s.mapped + static_cast<size_t>(y) * s.rowPitch, frame->rgba.data() + static_cast<size_t>(y) * frame->w * 4, static_cast<size_t>(frame->w) * 4);
        D3D12_RESOURCE_BARRIER barrier{};
        barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION; barrier.Transition.pResource = s.tex; barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
        barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE; barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_COPY_DEST;
        cl->ResourceBarrier(1, &barrier);
        D3D12_TEXTURE_COPY_LOCATION dst{}; dst.pResource = s.tex; dst.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
        D3D12_TEXTURE_COPY_LOCATION src{}; src.pResource = s.upload; src.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
        src.PlacedFootprint.Footprint.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        src.PlacedFootprint.Footprint.Width = static_cast<UINT>(frame->w); src.PlacedFootprint.Footprint.Height = static_cast<UINT>(frame->h);
        src.PlacedFootprint.Footprint.Depth = 1; src.PlacedFootprint.Footprint.RowPitch = s.rowPitch;
        cl->CopyTextureRegion(&dst, 0, 0, 0, &src, nullptr);
        barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST; barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
        cl->ResourceBarrier(1, &barrier);
        s.uploadedId = frame->id; s.w = frame->w; s.h = frame->h; s.valid = true;
    }
}
inline void Shutdown() { for (auto& s : slots) Free(s); device = nullptr; heap = nullptr; }
}  // namespace webtex
