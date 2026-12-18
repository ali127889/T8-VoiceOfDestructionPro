#pragma once
// Live camera pictures as DX12 textures for the overlay (slot 0 = my camera, slot 1 = the opponent's, slot 2 = the user's own scene-preview screenshot).
// Used only from the render hook (d3d12hook.cpp). A texture is created the first time a picture is wanted, and a new picture is copied
// in only when it changed AND the overlay drew that slot in the last second - nothing happens while no camera window is visible.
// The overlay waits for its previous command list before recording a new one, so the upload buffers can be rewritten safely.
#include <d3d12.h>
#include "imgui/imgui.h"
#include <cstdint>
#include <cstring>
#include <memory>
#include <mutex>
#include "VoiceChat/CamShare.h"

namespace camtex {
constexpr int kSlots = 9;   // 3 = sample opponent picture of the on-screen preview, 4 = of the scene preview, 5 / 6 = my camera 2 / 3, 7 / 8 = the opponent's camera 2 / 3
constexpr UINT kMaxW = 640, kMaxH = 360;
constexpr UINT kSlotW[kSlots] = {640, 640, 1280, 640, 640, 640, 640, 640, 640}, kSlotH[kSlots] = {360, 360, 720, 360, 360, 360, 360, 360, 360};
constexpr UINT kFirstDescriptor = 1;   // descriptor 0 belongs to the ImGui font texture
// slots 0-6 use descriptors 1-7, slots 7 and 8 use descriptors 24 and 25 (8-23 belong to the browser windows)
inline UINT DescriptorOf(int slot) { return slot <= 6 ? kFirstDescriptor + static_cast<UINT>(slot) : 24u + static_cast<UINT>(slot - 7); }

struct Slot {
    ID3D12Resource* tex = nullptr;
    ID3D12Resource* upload = nullptr;
    uint8_t* mapped = nullptr;
    UINT rowPitch = 0;
    uint64_t uploadedId = 0;
    int w = 0, h = 0;
    bool valid = false;                 // the texture holds a picture and its view exists in the current heap
    bool viewReady = false;
    uint64_t wantedAt = 0;              // last time the overlay drew this slot
    D3D12_GPU_DESCRIPTOR_HANDLE gpu{};
};
inline Slot slots[kSlots];
inline ID3D12Device* device = nullptr;
inline ID3D12DescriptorHeap* heap = nullptr;

// ---- called by the overlay while drawing
inline void Want(int slot, uint64_t now) { if (slot >= 0 && slot < kSlots) slots[slot].wantedAt = now; }
inline bool Ready(int slot) { return slot >= 0 && slot < kSlots && slots[slot].valid; }
inline ImU64 Id(int slot) { return static_cast<ImU64>(slots[slot].gpu.ptr); }
inline int Width(int slot) { return slots[slot].w; }
inline int Height(int slot) { return slots[slot].h; }

inline void CreateView(int i) {
    Slot& s = slots[i];
    if (!device || !heap || !s.tex) { s.viewReady = false; return; }
    const UINT inc = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
    D3D12_CPU_DESCRIPTOR_HANDLE cpu = heap->GetCPUDescriptorHandleForHeapStart(); cpu.ptr += static_cast<SIZE_T>(inc) * DescriptorOf(i);
    s.gpu = heap->GetGPUDescriptorHandleForHeapStart(); s.gpu.ptr += static_cast<UINT64>(inc) * DescriptorOf(i);
    D3D12_SHADER_RESOURCE_VIEW_DESC srv{};
    srv.Format = DXGI_FORMAT_R8G8B8A8_UNORM; srv.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
    srv.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING; srv.Texture2D.MipLevels = 1;
    device->CreateShaderResourceView(s.tex, &srv, cpu);
    s.viewReady = true;
}
// The descriptor heap was (re)created: remake the views (the textures themselves survive a resize).
inline void OnHeap(ID3D12Device* dev, ID3D12DescriptorHeap* h) {
    device = dev; heap = h;
    for (int i = 0; i < kSlots; ++i) { slots[i].viewReady = false; if (slots[i].tex) CreateView(i); }
}
inline void DetachHeap() { heap = nullptr; for (auto& s : slots) { s.viewReady = false; s.valid = false; s.uploadedId = 0; } }

inline bool CreateResources(int i) {
    Slot& s = slots[i];
    if (!device) return false;
    D3D12_HEAP_PROPERTIES defHeap{}; defHeap.Type = D3D12_HEAP_TYPE_DEFAULT;
    D3D12_RESOURCE_DESC desc{};
    desc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D; desc.Width = kSlotW[i]; desc.Height = kSlotH[i]; desc.DepthOrArraySize = 1; desc.MipLevels = 1;
    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM; desc.SampleDesc.Count = 1; desc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN; desc.Flags = D3D12_RESOURCE_FLAG_NONE;
    if (FAILED(device->CreateCommittedResource(&defHeap, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, nullptr, IID_PPV_ARGS(&s.tex)))) return false;
    D3D12_PLACED_SUBRESOURCE_FOOTPRINT fp{}; UINT rows = 0; UINT64 rowSize = 0, total = 0;
    device->GetCopyableFootprints(&desc, 0, 1, 0, &fp, &rows, &rowSize, &total);
    s.rowPitch = fp.Footprint.RowPitch;
    D3D12_HEAP_PROPERTIES upHeap{}; upHeap.Type = D3D12_HEAP_TYPE_UPLOAD;
    D3D12_RESOURCE_DESC buf{};
    buf.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER; buf.Width = total; buf.Height = 1; buf.DepthOrArraySize = 1; buf.MipLevels = 1;
    buf.Format = DXGI_FORMAT_UNKNOWN; buf.SampleDesc.Count = 1; buf.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    if (FAILED(device->CreateCommittedResource(&upHeap, D3D12_HEAP_FLAG_NONE, &buf, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&s.upload)))) {
        s.tex->Release(); s.tex = nullptr; return false;
    }
    void* mapped = nullptr; D3D12_RANGE none{0, 0};
    if (FAILED(s.upload->Map(0, &none, &mapped)) || !mapped) { s.upload->Release(); s.upload = nullptr; s.tex->Release(); s.tex = nullptr; return false; }
    s.mapped = static_cast<uint8_t*>(mapped);
    return true;
}

// Called once per overlay frame, with the command list open and BEFORE the render pass starts.
inline void Record(ID3D12GraphicsCommandList* cl, uint64_t now) {
    if (!cl || !device || !heap) return;
    for (int i = 0; i < kSlots; ++i) {
        Slot& s = slots[i];
        if (i == 2 && s.tex && (!s.wantedAt || now - s.wantedAt > 15000)) {   // the screenshot texture is the big one: free it 15 s after the preview was last drawn
            if (s.upload) { if (s.mapped) s.upload->Unmap(0, nullptr); s.upload->Release(); }
            s.tex->Release(); s = {}; continue;
        }
        if (!s.wantedAt || now - s.wantedAt > 1000) continue;   // nobody is looking: no GPU work at all
        std::shared_ptr<const VoiceChat::CamFrame> frame;
        { std::lock_guard lock(VoiceChat::camMutex); frame = i == 0 ? VoiceChat::camLocalFrame : i == 1 ? VoiceChat::camRemoteFrame : i == 2 ? VoiceChat::camBgFrame : i <= 4 ? VoiceChat::camSampleFrame[i - 3] : i <= 6 ? VoiceChat::camX[i - 5].localFrame : VoiceChat::camX[i - 7].remoteFrame; }
        if (!frame || frame->w < 2 || frame->h < 2 || static_cast<UINT>(frame->w) > kSlotW[i] || static_cast<UINT>(frame->h) > kSlotH[i]) { s.valid = false; continue; }
        if (!s.tex && !CreateResources(i)) continue;
        if (!s.viewReady) CreateView(i);
        if (!s.viewReady) continue;
        if (frame->id == s.uploadedId && s.valid) continue;   // unchanged
        for (int y = 0; y < frame->h; ++y) memcpy(s.mapped + static_cast<size_t>(y) * s.rowPitch, frame->rgba.data() + static_cast<size_t>(y) * frame->w * 4, static_cast<size_t>(frame->w) * 4);
        D3D12_RESOURCE_BARRIER barrier{};
        barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION; barrier.Transition.pResource = s.tex; barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
        barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE; barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_COPY_DEST;
        cl->ResourceBarrier(1, &barrier);
        D3D12_TEXTURE_COPY_LOCATION dst{}; dst.pResource = s.tex; dst.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX; dst.SubresourceIndex = 0;
        D3D12_TEXTURE_COPY_LOCATION src{}; src.pResource = s.upload; src.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
        src.PlacedFootprint.Offset = 0; src.PlacedFootprint.Footprint.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        src.PlacedFootprint.Footprint.Width = static_cast<UINT>(frame->w); src.PlacedFootprint.Footprint.Height = static_cast<UINT>(frame->h);
        src.PlacedFootprint.Footprint.Depth = 1; src.PlacedFootprint.Footprint.RowPitch = s.rowPitch;
        cl->CopyTextureRegion(&dst, 0, 0, 0, &src, nullptr);
        barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST; barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
        cl->ResourceBarrier(1, &barrier);
        s.uploadedId = frame->id; s.w = frame->w; s.h = frame->h; s.valid = true;
    }
}

// The command list that used the textures must have finished (the caller waits for the overlay fence first).
inline void Shutdown() {
    for (auto& s : slots) {
        if (s.upload) { if (s.mapped) s.upload->Unmap(0, nullptr); s.upload->Release(); }
        if (s.tex) s.tex->Release();
        s = {};
    }
    device = nullptr; heap = nullptr;
}
}  // namespace camtex
