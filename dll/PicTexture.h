#pragma once
// The picture sheet of the HIT EFFECTS chapter (the user's own pictures, 8 x 8 cells of 128 px) as one DX12 texture for the overlay.
// Same pattern as CamTexture.h; used only from the render hook (d3d12hook.cpp). Descriptor 26 of the overlay heap.
// The texture is created only when hit effects are on AND the user has own pictures, copied in only when the sheet changed, and freed
// 30 seconds after nobody wanted it. If anything fails the pictures are simply not drawn (the built-in pictures are drawn by ImGui itself).
#include <d3d12.h>
#include "imgui/imgui.h"
#include <cstdint>
#include <cstring>
#include <memory>
#include "HitFxCore.h"

namespace pictex {
constexpr UINT kDescriptor = 26;
struct Slot { ID3D12Resource* tex = nullptr; ID3D12Resource* upload = nullptr; uint8_t* mapped = nullptr; UINT rowPitch = 0; unsigned uploadedVer = 0; bool valid = false, viewReady = false; D3D12_GPU_DESCRIPTOR_HANDLE gpu{}; };
inline Slot s;
inline ID3D12Device* device = nullptr;
inline ID3D12DescriptorHeap* heap = nullptr;
inline uint64_t wantedAt = 0;

inline void CreateView() {
    if (!device || !heap || !s.tex) { s.viewReady = false; return; }
    const UINT inc = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
    D3D12_CPU_DESCRIPTOR_HANDLE cpu = heap->GetCPUDescriptorHandleForHeapStart(); cpu.ptr += static_cast<SIZE_T>(inc) * kDescriptor;
    s.gpu = heap->GetGPUDescriptorHandleForHeapStart(); s.gpu.ptr += static_cast<UINT64>(inc) * kDescriptor;
    D3D12_SHADER_RESOURCE_VIEW_DESC srv{}; srv.Format = DXGI_FORMAT_R8G8B8A8_UNORM; srv.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D; srv.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING; srv.Texture2D.MipLevels = 1;
    device->CreateShaderResourceView(s.tex, &srv, cpu); s.viewReady = true;
}
inline void Free() {
    if (s.upload) { if (s.mapped) s.upload->Unmap(0, nullptr); s.upload->Release(); }
    if (s.tex) s.tex->Release();
    s = {}; hitfx::atlasId = 0;
}
inline void OnHeap(ID3D12Device* dev, ID3D12DescriptorHeap* h) { device = dev; heap = h; s.viewReady = false; if (s.tex) CreateView(); }
inline void DetachHeap() { heap = nullptr; s.viewReady = false; s.valid = false; s.uploadedVer = 0; hitfx::atlasId = 0; }
inline bool CreateResources() {
    if (!device) return false;
    D3D12_HEAP_PROPERTIES defHeap{}; defHeap.Type = D3D12_HEAP_TYPE_DEFAULT;
    D3D12_RESOURCE_DESC desc{}; desc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D; desc.Width = hitfx::kAtlas; desc.Height = hitfx::kAtlas; desc.DepthOrArraySize = 1; desc.MipLevels = 1;
    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM; desc.SampleDesc.Count = 1; desc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN; desc.Flags = D3D12_RESOURCE_FLAG_NONE;
    if (FAILED(device->CreateCommittedResource(&defHeap, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, nullptr, IID_PPV_ARGS(&s.tex)))) return false;
    D3D12_PLACED_SUBRESOURCE_FOOTPRINT fp{}; UINT rows = 0; UINT64 rowSize = 0, total = 0;
    device->GetCopyableFootprints(&desc, 0, 1, 0, &fp, &rows, &rowSize, &total); s.rowPitch = fp.Footprint.RowPitch;
    D3D12_HEAP_PROPERTIES upHeap{}; upHeap.Type = D3D12_HEAP_TYPE_UPLOAD;
    D3D12_RESOURCE_DESC buf{}; buf.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER; buf.Width = total; buf.Height = 1; buf.DepthOrArraySize = 1; buf.MipLevels = 1; buf.Format = DXGI_FORMAT_UNKNOWN; buf.SampleDesc.Count = 1; buf.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    if (FAILED(device->CreateCommittedResource(&upHeap, D3D12_HEAP_FLAG_NONE, &buf, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&s.upload)))) { s.tex->Release(); s.tex = nullptr; return false; }
    void* mapped = nullptr; D3D12_RANGE none{0, 0};
    if (FAILED(s.upload->Map(0, &none, &mapped)) || !mapped) { s.upload->Release(); s.upload = nullptr; s.tex->Release(); s.tex = nullptr; return false; }
    s.mapped = static_cast<uint8_t*>(mapped); return true;
}
// Called once per overlay frame with the command list open and BEFORE the render pass starts (the caller waited for the previous list).
inline void Record(ID3D12GraphicsCommandList* cl, uint64_t now) {
    if (!cl || !device || !heap) return;
    const bool want = now < hitfx::picsWantedUntil.load();
    if (want) wantedAt = now;
    if (!want && s.tex && (!wantedAt || now - wantedAt > 30000)) { Free(); return; }   // nobody needs it: give the memory back
    if (!want && !s.valid) return;
    if (!want) { hitfx::atlasId = s.valid && s.viewReady ? static_cast<ImU64>(s.gpu.ptr) : 0; return; }
    std::shared_ptr<std::vector<uint8_t>> sheet; unsigned ver = 0;
    { std::lock_guard<std::mutex> lk(hitfx::dataMx); sheet = hitfx::atlas; ver = hitfx::atlasVer.load(); }
    if (!sheet || sheet->size() < static_cast<size_t>(hitfx::kAtlas) * hitfx::kAtlas * 4) { hitfx::atlasId = 0; return; }
    if (!s.tex && !CreateResources()) { hitfx::atlasId = 0; return; }
    if (!s.viewReady) CreateView();
    if (!s.viewReady) { hitfx::atlasId = 0; return; }
    if (ver != s.uploadedVer || !s.valid) {
        for (int y = 0; y < hitfx::kAtlas; ++y) memcpy(s.mapped + static_cast<size_t>(y) * s.rowPitch, sheet->data() + static_cast<size_t>(y) * hitfx::kAtlas * 4, static_cast<size_t>(hitfx::kAtlas) * 4);
        D3D12_RESOURCE_BARRIER barrier{}; barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION; barrier.Transition.pResource = s.tex; barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
        barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE; barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_COPY_DEST; cl->ResourceBarrier(1, &barrier);
        D3D12_TEXTURE_COPY_LOCATION dst{}; dst.pResource = s.tex; dst.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX; dst.SubresourceIndex = 0;
        D3D12_TEXTURE_COPY_LOCATION src{}; src.pResource = s.upload; src.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT; src.PlacedFootprint.Offset = 0; src.PlacedFootprint.Footprint.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        src.PlacedFootprint.Footprint.Width = hitfx::kAtlas; src.PlacedFootprint.Footprint.Height = hitfx::kAtlas; src.PlacedFootprint.Footprint.Depth = 1; src.PlacedFootprint.Footprint.RowPitch = s.rowPitch;
        cl->CopyTextureRegion(&dst, 0, 0, 0, &src, nullptr);
        barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST; barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE; cl->ResourceBarrier(1, &barrier);
        s.uploadedVer = ver; s.valid = true;
    }
    hitfx::atlasId = static_cast<ImU64>(s.gpu.ptr);
}
inline void Shutdown() { Free(); device = nullptr; heap = nullptr; }
}  // namespace pictex
