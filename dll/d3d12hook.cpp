#include "stdafx.h"
#include "hotkey.h"
#include <atomic>
#include "VoiceChat/VoicePresentation.h"
#include "VoiceChat/MemoryLayout.h"
#include "TekkenBot/GameLog.h"
#include "TekkenBot/GameReader.h"
#include "helper.h"
#include "msdf_text.h"
#include "CamTexture.h"
#include "WebTexture.h"
#include "ProgWindows.h"
#include "GfxFx.h"
#include "ResultBus.h"
#include "HitFxCore.h"
#include "PicTexture.h"
#include "Engine/EngineCore.h"
#include <mutex>

// The font of the overlay boxes (chosen in the menu: Tournament > Overlays > Text font; the font list of the game is built once, so a change applies after a game restart).
// Families x styles: 0 normal, 1 bold, 2 italic, 3 bold italic, 4 thin / light, 5 extra bold. A missing style falls back to the nearest one that exists.
// Which side of the SCREEN I stand on. The game memory says which fighter is mine; online, the match info of the loading screen says where that fighter is shown (they can differ: a player can be fighter 2 and still stand on the left).
// sideDetect: 0 = automatic (default): the game memory, and the match info only while the game memory does not know; 1 = the match info only (old experimental choice); 2 = the game memory only.
static int ScreenSideFrom(int memBase) {
    const int mode = globals::sideDetect; const int info = VoiceChat::snapshotLocalSlot.load();
    const bool onlineNow = VoiceChat::onlineMatchOpen.load() || VoiceChat::matchVoicePair.present;
    if (mode == 2) return memBase;
    if (mode == 1) return info >= 0 ? info : memBase;
    // Automatic: the game memory is what the screen really shows (checked in logs: online the match info could say Player 1 while the fighter stood on the right), so it wins; the match info only fills in while the game memory does not know yet
    (void)onlineNow;
    return memBase >= 0 ? memBase : info;
}
static ImFont* LoadOverlayFont(ImGuiIO& io) {
    static const char* kFiles[][6] = {
        {"verdana.ttf", "verdanab.ttf", "verdanai.ttf", "verdanaz.ttf", nullptr, nullptr},                // 0 Verdana (default)
        {"segoeui.ttf", "segoeuib.ttf", "segoeuii.ttf", "segoeuiz.ttf", "segoeuil.ttf", "seguibl.ttf"},   // 1 Segoe UI
        {"arial.ttf", "arialbd.ttf", "ariali.ttf", "arialbi.ttf", nullptr, "ariblk.ttf"},                 // 2 Arial
        {"tahoma.ttf", "tahomabd.ttf", nullptr, nullptr, nullptr, nullptr},                               // 3 Tahoma
        {"calibri.ttf", "calibrib.ttf", "calibrii.ttf", "calibriz.ttf", "calibril.ttf", nullptr},         // 4 Calibri
        {"consola.ttf", "consolab.ttf", "consolai.ttf", "consolaz.ttf", nullptr, nullptr},                // 5 Consolas
    };
    int fam = 0, sty = 0;
    try { if (!kv::userSettings) kv::ReadAll(); if (kv::userSettings) { if (kv::userSettings->HasKey("x_ov_font", "VoiceChat")) fam = std::stoi(kv::userSettings->GetValue("x_ov_font", "VoiceChat")); if (kv::userSettings->HasKey("x_ov_fstyle", "VoiceChat")) sty = std::stoi(kv::userSettings->GetValue("x_ov_fstyle", "VoiceChat")); } } catch (...) {}
    fam = (std::clamp)(fam, 0, 5); sty = (std::clamp)(sty, 0, 5);
    static const int fall[6][4] = {{0, -1, -1, -1}, {1, 0, -1, -1}, {2, 0, -1, -1}, {3, 1, 0, -1}, {4, 0, -1, -1}, {5, 1, 0, -1}};   // style -> what to try next
    static const ImWchar ranges[] = {0x20, 0xFF, 0x100, 0x17F, 0x400, 0x4FF, 0};   // Latin, Latin Extended-A and Cyrillic
    const std::string dir = helper::GetWindowsDir() + "\\Fonts\\";
    for (int k = 0; k < 4; ++k) {
        const int st = fall[sty][k]; if (st < 0) break; const char* f = kFiles[fam][st]; if (!f) continue;
        const std::string p = dir + f; if (GetFileAttributesA(p.c_str()) == INVALID_FILE_ATTRIBUTES) continue;
        if (ImFont* r = io.Fonts->AddFontFromFileTTF(p.c_str(), 100.0f, NULL, ranges)) return r;
    }
    const std::string p = dir + "consolab.ttf"; return io.Fonts->AddFontFromFileTTF(p.c_str(), 100.0f, NULL, ranges);   // last resort: the old font
}


namespace hooks { void Remove(); }

namespace d3d12hook {
    std::shared_ptr<GameReader> gameReader = nullptr;
    GameLog gameLog;
    ImFont* overlayFont = NULL;
    ImFont* menuFont = nullptr;

    static bool HideCombatHints() {
        if (globals::voiceOnly) return true;
        if (!globals::hideOnlineCombatHints) return false;

        static ULONGLONG lastCheckTick = 0;
        static bool cachedHide = false;
        const ULONGLONG nowTick = GetTickCount64();
        const ULONGLONG pollMs = static_cast<ULONGLONG>(globals::identityPollIntervalMs > 0 ? globals::identityPollIntervalMs : 50);
        if (lastCheckTick != 0 && (nowTick - lastCheckTick) < pollMs) {
            return cachedHide;
        }
        lastCheckTick = nowTick;

        static const auto config = std::filesystem::path(helper::GetCurrentDllDirectory()) /
            "T8FrameOfDestruction" / "config";

        static const auto identities = [] {
            VoiceChat::MemoryLayout layout;
            std::string error;
            VoiceChat::LoadMemoryLayout(config / "memory_address.ini", layout, error);
            return VoiceChat::PlayerIdentityReader(reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)), layout.identity);
        }();
        const auto snapshot = identities.Read();
        if (snapshot.status != VoiceChat::IdentityReadStatus::Ok) {
            cachedHide = true;
            return true;
        }
        // Role 0 is a placeholder, 1 is local. Hide for remote or unknown roles.
        cachedHide = std::any_of(snapshot.players.begin(), snapshot.players.end(),
            [](const auto& player) { return player.rawWords[0] > 1; });
        return cachedHide;
    }

    // HIT EFFECTS: reads only what the fighters are doing (hit result, damage, move state): no frame data, no frame numbers.
    // Works with the frame data switched off and in the voice and restricted packages. Costs nothing while its master switch is OFF.
    static void HitFxTick(bool fromLog, const std::optional<CameraSnapshot>& logCam) {
        if ((!hitfx::cfg.on && !hitfx::cfg.sndOn) || !gameReader) { hitfx::Idle(); return; }
        try {
            std::shared_ptr<PlayerSnapshot> a, b; int frame = 0; std::optional<CameraSnapshot> cam;
            if (fromLog) { a = gameLog.get(true, 0); b = gameLog.get(false, 0); frame = gameLog.last_frame(); cam = logCam; }
            else { const auto s = gameReader->get_updated_state(0); if (!s || !s->p1 || !s->p2) { hitfx::Idle(); return; } a = s->p1; b = s->p2; frame = s->frame_count; cam = s->camera; }
            if (!a || !b) { hitfx::Idle(); return; }
            const auto mk = [](const std::shared_ptr<PlayerSnapshot>& p) {
                hitfx::F f; f.ok = true; f.dmg = p->damage_taken; f.outcome = static_cast<int>(p->hit_outcome); f.simple = static_cast<int>(p->simple_state);
                f.moveId = p->move_id; f.atk = static_cast<long long>(p->attack_type);
                if (p->body_position && p->body_position->valid()) { f.pos = true; f.p = *p->body_position; }
                return f; };
            hitfx::F f[2] = { mk(a), mk(b) };
            int me = 0; if (hitfx::cfg.who == 2) me = 1; else if (hitfx::cfg.who == 0) { const int m = resbus::memSlot.load(); me = m == 1 ? 1 : 0; }
            hitfx::SetCamera(cam);
            if (hitfx::picCount.load() > 0) hitfx::picsWantedUntil = GetTickCount64() + 1500;   // keep the sheet of the user's own pictures on the GPU while hit effects are on
            hitfx::Feed(frame, f, me);
        } catch (const std::exception& e) { hitfx::Idle(); static int shown = 0; if (shown++ < 3) console::AddLogError(std::format("hit effects read: {}", e.what())); }
    }

    static void DrawCombatOverlay(ImGuiIO& io) {
        if (!overlayFont) return;
        if (globals::voiceOnly) {
            // Voice-only: no frame data / camera, but the voice avatars in battle still need to know
            // which side (P1/P2) the local player is on, otherwise the tiles are never drawn.
            overlay::SetCamera(std::nullopt);
            static ULONGLONG lastSlotTick = 0;
            static int cachedSlot = -1, cachedScreen = -1;
            const ULONGLONG nowTick = GetTickCount64();
            if (!gameReader) { cachedSlot = -1; cachedScreen = -1; }
            else if (lastSlotTick == 0 || nowTick - lastSlotTick >= 50) {
                lastSlotTick = nowTick;
                try {
                    const auto localP1 = gameReader->read_local_is_p1();
                    int base = localP1 ? (*localP1 ? 0 : 1) : -1;
                    resbus::memSlot = base;
                    const int screenBase = ScreenSideFrom(base);
                    if (resbus::wanted.load()) {   // voice-only mode does not read the fighters for frame data; only when the research log / automatic results ask, read them here
                        const auto snap = gameReader->get_updated_state(0);
                        if (snap && snap->p1 && snap->p2) resbus::Publish(snap->frame_count, static_cast<int>(snap->p1->char_id), snap->p1->move_id, snap->p1->damage_taken, static_cast<int>(snap->p2->char_id), snap->p2->move_id, snap->p2->damage_taken); else resbus::valid = false;
                    } else resbus::valid = false;
                    if (globals::sideDetect == 1 && VoiceChat::snapshotLocalSlot.load() >= 0) base = VoiceChat::snapshotLocalSlot.load();   // loading-screen match info
                    cachedSlot = base >= 0 ? (base ^ (globals::swapTileSides ? 1 : 0)) : -1;
                    cachedScreen = screenBase >= 0 ? (screenBase ^ (globals::swapTileSides ? 1 : 0)) : -1;
                } catch (const std::exception& e) {
                    console::AddLogError(std::format("gameReader update: {}", e.what()));
                    cachedSlot = -1; cachedScreen = -1;
                }
            }
            VoiceChat::localPlayerSlot = cachedSlot; VoiceChat::localScreenSide = cachedScreen;
            HitFxTick(false, std::nullopt);   // the hit effects work in the voice package too (their own switch)
            overlay::Init(io, overlayFont, true);
            return;
        }
        const bool hidden = HideCombatHints();
        static bool previouslyHidden = false;
        if (hidden && !previouslyHidden) {
            gameLog = GameLog{};
            console::p1.reset();
            console::p2.reset();
        }
        previouslyHidden = hidden;
        // FA revisions need the same camera as the draw that follows them (the engine corrects numbers during gameLog.update).
        std::optional<CameraSnapshot> camNow;
        try { camNow = gameReader && !hidden ? gameReader->read_camera() : std::nullopt; } catch (...) { camNow = std::nullopt; }
        overlay::SetCamera(camNow);
        if (gameReader) {
            try {
                if (!hidden) {
                    gameLog.update(gameReader);
                    const auto a = gameLog.get(true, 0), b = gameLog.get(false, 0);
                    if (a && b) resbus::Publish(gameLog.last_frame(), static_cast<int>(a->char_id), a->move_id, a->damage_taken, static_cast<int>(b->char_id), b->move_id, b->damage_taken); else resbus::valid = false;
                } else resbus::valid = false;
                const auto localP1 = gameReader->read_local_is_p1();
                VoiceChat::localPlayerSlot = localP1 ? (*localP1 ? 0 : 1) : -1;
                resbus::memSlot = VoiceChat::localPlayerSlot.load();
                { const int sb = ScreenSideFrom(VoiceChat::localPlayerSlot.load()); VoiceChat::localScreenSide = sb >= 0 ? (sb ^ (globals::swapTileSides ? 1 : 0)) : -1; }
            } catch (const std::exception& e) {
                console::AddLogError(std::format("gameReader update: {}", e.what()));
                VoiceChat::localPlayerSlot = -1; VoiceChat::localScreenSide = -1;
            }
        }
        HitFxTick(!hidden, camNow);   // hit effects: own switch, independent of the frame data switch
        overlay::Init(io, overlayFont, hidden);
    }

    PresentD3D12            oPresentD3D12 = nullptr;
    Present1Fn              oPresent1D3D12 = nullptr;
    ExecuteCommandListsFn   oExecuteCommandListsD3D12 = nullptr;
    ResizeBuffersFn         oResizeBuffersD3D12 = nullptr;

    static ID3D12Device* gDevice = nullptr;
    static ID3D12CommandQueue* gCommandQueue = nullptr;
    static ID3D12DescriptorHeap* gHeapRTV = nullptr;
    static ID3D12DescriptorHeap* gHeapSRV = nullptr;
    static ID3D12GraphicsCommandList* gCommandList = nullptr;
    static ID3D12Fence* gOverlayFence = nullptr;
    static HANDLE                   gFenceEvent = nullptr;
    static UINT64                  gOverlayFenceValue = 0;
    static uintx_t                 gBufferCount = 0;

    struct FrameContext {
        ID3D12CommandAllocator* allocator;
        ID3D12Resource* renderTarget;
        D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle;
    };
    static FrameContext* gFrameContexts = nullptr;
    static bool                   gInitialized = false;
    static bool                   gShutdown = false;
    static std::mutex gQueueMutex;

    static bool HasCommandQueue(IDXGISwapChain3* swapChain) {
        std::lock_guard lock(gQueueMutex);
        if (!gDevice) {
            const HRESULT hr = swapChain->GetDevice(IID_PPV_ARGS(&gDevice));
            if (FAILED(hr)) DebugLog("[d3d12hook] GetDevice: hr=0x%08X\n", hr);
        }
        return gCommandQueue != nullptr;
    }

    void release();

    // MSDF upload/vertex resources are shared across frames and must outlive submissions.
    bool WaitForOverlayGPU() {
        if (!gOverlayFence || gOverlayFence->GetCompletedValue() >= gOverlayFenceValue) return true;
        if (gDevice && FAILED(gDevice->GetDeviceRemovedReason())) return true;
        if (!gFenceEvent || FAILED(gOverlayFence->SetEventOnCompletion(gOverlayFenceValue, gFenceEvent))) return false;
        return WaitForSingleObject(gFenceEvent, INFINITE) == WAIT_OBJECT_0;
    }

    // Utility to log HRESULTs
    inline void LogHRESULT(const char* label, HRESULT hr) {
        DebugLog("[d3d12hook] %s: hr=0x%08X\n", label, hr);
    }

    // Menu key: reads whether the key is held now and compares with the previous frame (the same way as F2 / F3), so another program asking about the key can never swallow a press.
    // One shared state for both Present hooks; it only reacts while Tekken is the active window; changing the menu key resets it so nothing toggles by accident.
    static bool MenuKeyPressed() {
        static bool prevDown = false; static int prevKey = 0;
        const int key = globals::openMenuKey;
        if (!hk::Valid(key)) return false;
        const bool down = (GetAsyncKeyState(hk::Vk(key)) & 0x8000) != 0;
        if (key != prevKey) { prevKey = key; prevDown = down; return false; }
        const bool edge = down && !prevDown; prevDown = down;
        if (!edge || !hk::ModsExact(key)) return false;   // the menu key can have Ctrl / Alt / Shift too
        DWORD pid = 0; GetWindowThreadProcessId(GetForegroundWindow(), &pid);
        return pid == GetCurrentProcessId();
    }

    long __fastcall hookPresentD3D12(IDXGISwapChain3* pSwapChain, UINT SyncInterval, UINT Flags) {
        gfx::FrameTick();   // frame statistics and the optional frame rate limit
        t8e::OnPresent();   // Engine & FPS tab: its own frame limiter (only when switched on)
        if (MenuKeyPressed()) {
            menu::isOpen = !menu::isOpen;
            console::isOpen = !console::isOpen;
            if (!menu::isOpen) menu::closeAllPopups = true;
            DebugLog("[d3d12hook] Toggle menu: isOpen=%d\n", menu::isOpen);
        }

        if (!HasCommandQueue(pSwapChain)) {
            return oPresentD3D12(pSwapChain, SyncInterval, Flags);
        }

        if (!gInitialized) {
            DebugLog("[d3d12hook] Initializing ImGui on first Present.\n");

            DXGI_SWAP_CHAIN_DESC desc = {};
            pSwapChain->GetDesc(&desc);
            gBufferCount = desc.BufferCount;
            DebugLog("[d3d12hook] BufferCount=%u\n", gBufferCount);

            D3D12_DESCRIPTOR_HEAP_DESC heapDesc = {};
            heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
            heapDesc.NumDescriptors = gBufferCount;
            if (FAILED(gDevice->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&gHeapRTV)))) {
                LogHRESULT("CreateDescriptorHeap RTV", E_FAIL);
                return oPresentD3D12(pSwapChain, SyncInterval, Flags);
            }

            heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
            heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
            heapDesc.NumDescriptors = 27;   // 0 = ImGui font, 1-7 = camera pictures, 8-23 = browser windows, 24-25 = the opponent's cameras 2 and 3, 26 = the hit effects picture sheet
            if (FAILED(gDevice->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&gHeapSRV)))) {
                LogHRESULT("CreateDescriptorHeap SRV", E_FAIL);
                return oPresentD3D12(pSwapChain, SyncInterval, Flags);
            }
            camtex::OnHeap(gDevice, gHeapSRV);
            pictex::OnHeap(gDevice, gHeapSRV);
            webtex::OnHeap(gDevice, gHeapSRV);

            gFrameContexts = new FrameContext[gBufferCount];
            ZeroMemory(gFrameContexts, sizeof(FrameContext) * gBufferCount);

            for (UINT i = 0; i < gBufferCount; ++i) {
                if (FAILED(gDevice->CreateCommandAllocator(
                        D3D12_COMMAND_LIST_TYPE_DIRECT,
                        IID_PPV_ARGS(&gFrameContexts[i].allocator)))) {
                    LogHRESULT("CreateCommandAllocator", E_FAIL);
                    return oPresentD3D12(pSwapChain, SyncInterval, Flags);
                }
            }

            UINT rtvSize = gDevice->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
            auto rtvHandle = gHeapRTV->GetCPUDescriptorHandleForHeapStart();
            for (UINT i = 0; i < gBufferCount; ++i) {
                ID3D12Resource* back;
                pSwapChain->GetBuffer(i, IID_PPV_ARGS(&back));
                gDevice->CreateRenderTargetView(back, nullptr, rtvHandle);
                gFrameContexts[i].renderTarget = back;
                gFrameContexts[i].rtvHandle = rtvHandle;
                rtvHandle.ptr += rtvSize;
            }

            ImGui::CreateContext();
            ImGuiIO& io = ImGui::GetIO(); (void)io;
            io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
            ImGui::StyleColorsDark();
            ImGui_ImplWin32_Init(desc.OutputWindow);
            ImGui_ImplDX12_Init(gDevice, gBufferCount,
                desc.BufferDesc.Format,
                gHeapSRV,
                gHeapSRV->GetCPUDescriptorHandleForHeapStart(),
                gHeapSRV->GetGPUDescriptorHandleForHeapStart());

            io.Fonts->AddFontDefault();
            overlayFont = LoadOverlayFont(io);   // Verdana by default (see Tournament > Overlays > Text font)
            const std::string fontPath = helper::GetWindowsDir() + "\\Fonts\\consolab.ttf";   // the combat-hint text (MSDF) keeps its own font
            if (!overlayFont) overlayFont = io.Fonts->Fonts[0];
            const std::string menuFontPath = helper::GetWindowsDir() + "\\Fonts\\consola.ttf";
            menuFont = io.Fonts->AddFontFromFileTTF(menuFontPath.c_str(), 100.0f, nullptr, io.Fonts->GetGlyphRangesCyrillic());
            if (!menuFont) menuFont = io.Fonts->Fonts[0];
            {   // optional extra chat fonts (only the ones this Windows has)
                const char* files[4] = {"impact.ttf", "ariblk.ttf", "segoeuib.ttf", "verdanab.ttf"};
                for (int i = 0; i < 4; ++i) {
                    const std::string path = helper::GetWindowsDir() + "\\Fonts\\" + files[i];
                    menu::chatExtraFonts[i] = GetFileAttributesA(path.c_str()) != INVALID_FILE_ATTRIBUTES ? io.Fonts->AddFontFromFileTTF(path.c_str(), 100.0f, nullptr) : nullptr;
                }
            }
            msdftext::Initialize(gDevice, desc.BufferDesc.Format, fontPath);

            try {
                gameReader = std::make_shared<GameReader>();
            }
            catch (const std::exception& e) {
                console::AddLogError(std::format("gameReader init: {}", e.what()));
            }

            try {
                kv::ReadAll();
                menu::LoadSettings();
            }
            catch (const std::exception& e) {
                console::AddLogError(std::format("kv::ReadAll init: {}", e.what()));
            }

            DebugLog("[d3d12hook] ImGui initialized.\n");

            inputhook::Init(desc.OutputWindow);

            if (!gOverlayFence) {
                if (FAILED(gDevice->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&gOverlayFence)))) {
                    LogHRESULT("CreateFence", E_FAIL);
                    return oPresentD3D12(pSwapChain, SyncInterval, Flags);
                }
            }

            if (!gFenceEvent) {
                gFenceEvent = CreateEvent(nullptr, FALSE, FALSE, nullptr);
                if (!gFenceEvent) {
                    DebugLog("[d3d12hook] Failed to create fence event: %lu\n", GetLastError());
                }
            }

            gInitialized = true;
        }

        if (!gShutdown) {
            ImGui_ImplDX12_NewFrame();
            ImGui_ImplWin32_NewFrame();
            ImGui::NewFrame();

            ImGuiIO& io = ImGui::GetIO();

            io.MouseDrawCursor = false;
            menu::Init(io, menuFont);
            DrawCombatOverlay(io);
            menu::DrawWebTop();

            UINT frameIdx = pSwapChain->GetCurrentBackBufferIndex();
            FrameContext& ctx = gFrameContexts[frameIdx];

            bool canRender = true;
            if (!gOverlayFence || !gFenceEvent) {
                canRender = false;
            } else if (gOverlayFence->GetCompletedValue() < gOverlayFenceValue) {
                HRESULT hr = gOverlayFence->SetEventOnCompletion(gOverlayFenceValue, gFenceEvent);
                if (SUCCEEDED(hr)) {
                    const DWORD waitTimeoutMs = 2000;
                    DWORD waitRes = WaitForSingleObject(gFenceEvent, waitTimeoutMs);
                    if (waitRes == WAIT_TIMEOUT) {
                        DebugLog("[d3d12hook] WaitForSingleObject timeout\n");
                        canRender = false;
                    } else if (waitRes != WAIT_OBJECT_0) {
                        DebugLog("[d3d12hook] WaitForSingleObject failed: %lu\n", GetLastError());
                        canRender = false;
                    }
                } else {
                    LogHRESULT("SetEventOnCompletion", hr);
                    canRender = false;
                }
            }

            if (!canRender) {
                DebugLog("[d3d12hook] Skipping ImGui render for this frame\n");
                ImGui::EndFrame();
                return oPresentD3D12(pSwapChain, SyncInterval, Flags);
            }

            HRESULT hr = ctx.allocator->Reset();
            if (FAILED(hr)) {
                LogHRESULT("CommandAllocator->Reset", hr);
                return oPresentD3D12(pSwapChain, SyncInterval, Flags);
            }

            if (!gCommandList) {
                hr = gDevice->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT,
                    ctx.allocator, nullptr, IID_PPV_ARGS(&gCommandList));
                if (FAILED(hr)) {
                    LogHRESULT("CreateCommandList", hr);
                    return oPresentD3D12(pSwapChain, SyncInterval, Flags);
                }
                gCommandList->Close();
            }
            hr = gCommandList->Reset(ctx.allocator, nullptr);
            if (FAILED(hr)) {
                LogHRESULT("CommandList->Reset", hr);
                return oPresentD3D12(pSwapChain, SyncInterval, Flags);
            }

            pictex::Record(gCommandList, GetTickCount64());
            camtex::Record(gCommandList, GetTickCount64());   // camera pictures (only when a camera window is visible)
            webtex::Record(gCommandList, GetTickCount64());
            D3D12_RESOURCE_BARRIER barrier = {};
            barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
            barrier.Transition.pResource = ctx.renderTarget;
            barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_PRESENT;
            barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_RENDER_TARGET;
            // Graphics chapter: with effects on (or a screenshot waiting) this draws the effects / copies the picture and leaves the back buffer ready to draw on; otherwise nothing changes.
            if (!gfx::Apply(gDevice, gCommandList, ctx.renderTarget, ctx.rtvHandle, gHeapSRV)) gCommandList->ResourceBarrier(1, &barrier);

            gCommandList->OMSetRenderTargets(1, &ctx.rtvHandle, FALSE, nullptr);
            ID3D12DescriptorHeap* heaps[] = { gHeapSRV };
            gCommandList->SetDescriptorHeaps(1, heaps);

            ImGui::Render();
            menu::LiftWebLists(ImGui::GetDrawData());
            msdftext::Render(gCommandList, io.DisplaySize);
            gCommandList->SetDescriptorHeaps(1, heaps);
            ImGui_ImplDX12_RenderDrawData(ImGui::GetDrawData(), gCommandList);

            barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET;
            barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_PRESENT;
            gCommandList->ResourceBarrier(1, &barrier);
            gCommandList->Close();

            if (!gCommandQueue) {
                DebugLog("[d3d12hook] CommandQueue not set, skipping ExecuteCommandLists.\n");
            }
            else {
                oExecuteCommandListsD3D12(gCommandQueue, 1, reinterpret_cast<ID3D12CommandList* const*>(&gCommandList));
                if (gOverlayFence) {
                    HRESULT hr = gCommandQueue->Signal(gOverlayFence, ++gOverlayFenceValue);
                    if (FAILED(hr)) {
                        LogHRESULT("Signal", hr);
                        if (gDevice) {
                            HRESULT reason = gDevice->GetDeviceRemovedReason();
                            DebugLog("[d3d12hook] DeviceRemovedReason=0x%08X\n", reason);
                            if (reason != S_OK) {
                                DebugLog("[d3d12hook] Device lost. Releasing resources.\n");
                                release();
                            }
                        }
                    }
                }
            }
        }

        return oPresentD3D12(pSwapChain, SyncInterval, Flags);
    }

    long __fastcall hookPresent1D3D12(IDXGISwapChain3* pSwapChain, UINT SyncInterval, UINT Flags, const DXGI_PRESENT_PARAMETERS* pParams) {
        gfx::FrameTick();
        t8e::OnPresent();
        if (MenuKeyPressed()) {
            menu::isOpen = !menu::isOpen;
            console::isOpen = !console::isOpen;
            if (!menu::isOpen) menu::closeAllPopups = true;
            DebugLog("[d3d12hook] Toggle menu: isOpen=%d\n", menu::isOpen);
        }

        if (GetAsyncKeyState(globals::uninjectKey) & 1) {
            Uninject();
            return oPresent1D3D12(pSwapChain, SyncInterval, Flags, pParams);
        }

        if (!HasCommandQueue(pSwapChain)) {
            return oPresent1D3D12(pSwapChain, SyncInterval, Flags, pParams);
        }

        if (!gInitialized) {
            try {
                gameReader = std::make_shared<GameReader>();
            }
            catch (const std::exception& e) {
                console::AddLogError(std::format("gameReader init: {}", e.what()));
            }

            DebugLog("[d3d12hook] Initializing ImGui on first Present1.\n");

            DXGI_SWAP_CHAIN_DESC desc = {};
            pSwapChain->GetDesc(&desc);
            gBufferCount = desc.BufferCount;
            DebugLog("[d3d12hook] BufferCount=%u\n", gBufferCount);

            D3D12_DESCRIPTOR_HEAP_DESC heapDesc = {};
            heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
            heapDesc.NumDescriptors = gBufferCount;
            if (FAILED(gDevice->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&gHeapRTV)))) {
                LogHRESULT("CreateDescriptorHeap RTV", E_FAIL);
                return oPresent1D3D12(pSwapChain, SyncInterval, Flags, pParams);
            }

            heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
            heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
            heapDesc.NumDescriptors = 27;   // 0 = ImGui font, 1-7 = camera pictures, 8-23 = browser windows, 24-25 = the opponent's cameras 2 and 3, 26 = the hit effects picture sheet
            if (FAILED(gDevice->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&gHeapSRV)))) {
                LogHRESULT("CreateDescriptorHeap SRV", E_FAIL);
                return oPresent1D3D12(pSwapChain, SyncInterval, Flags, pParams);
            }
            camtex::OnHeap(gDevice, gHeapSRV);
            pictex::OnHeap(gDevice, gHeapSRV);
            webtex::OnHeap(gDevice, gHeapSRV);

            gFrameContexts = new FrameContext[gBufferCount];
            ZeroMemory(gFrameContexts, sizeof(FrameContext) * gBufferCount);

            for (UINT i = 0; i < gBufferCount; ++i) {
                if (FAILED(gDevice->CreateCommandAllocator(
                        D3D12_COMMAND_LIST_TYPE_DIRECT,
                        IID_PPV_ARGS(&gFrameContexts[i].allocator)))) {
                    LogHRESULT("CreateCommandAllocator", E_FAIL);
                    return oPresent1D3D12(pSwapChain, SyncInterval, Flags, pParams);
                }
            }

            UINT rtvSize = gDevice->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
            auto rtvHandle = gHeapRTV->GetCPUDescriptorHandleForHeapStart();
            for (UINT i = 0; i < gBufferCount; ++i) {
                ID3D12Resource* back;
                pSwapChain->GetBuffer(i, IID_PPV_ARGS(&back));
                gDevice->CreateRenderTargetView(back, nullptr, rtvHandle);
                gFrameContexts[i].renderTarget = back;
                gFrameContexts[i].rtvHandle = rtvHandle;
                rtvHandle.ptr += rtvSize;
            }

            ImGui::CreateContext();
            ImGuiIO& io = ImGui::GetIO(); (void)io;
            io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
            ImGui::StyleColorsDark();
            ImGui_ImplWin32_Init(desc.OutputWindow);
            ImGui_ImplDX12_Init(gDevice, gBufferCount,
                desc.BufferDesc.Format,
                gHeapSRV,
                gHeapSRV->GetCPUDescriptorHandleForHeapStart(),
                gHeapSRV->GetGPUDescriptorHandleForHeapStart());
            DebugLog("[d3d12hook] ImGui initialized.\n");

            io.Fonts->AddFontDefault();
            overlayFont = LoadOverlayFont(io);   // Verdana by default (see Tournament > Overlays > Text font)
            const std::string fontPath = helper::GetWindowsDir() + "\\Fonts\\consolab.ttf";   // the combat-hint text (MSDF) keeps its own font
            if (!overlayFont) overlayFont = io.Fonts->Fonts[0];
            const std::string menuFontPath = helper::GetWindowsDir() + "\\Fonts\\consola.ttf";
            menuFont = io.Fonts->AddFontFromFileTTF(menuFontPath.c_str(), 100.0f, nullptr, io.Fonts->GetGlyphRangesCyrillic());
            if (!menuFont) menuFont = io.Fonts->Fonts[0];
            {   // optional extra chat fonts (only the ones this Windows has)
                const char* files[4] = {"impact.ttf", "ariblk.ttf", "segoeuib.ttf", "verdanab.ttf"};
                for (int i = 0; i < 4; ++i) {
                    const std::string path = helper::GetWindowsDir() + "\\Fonts\\" + files[i];
                    menu::chatExtraFonts[i] = GetFileAttributesA(path.c_str()) != INVALID_FILE_ATTRIBUTES ? io.Fonts->AddFontFromFileTTF(path.c_str(), 100.0f, nullptr) : nullptr;
                }
            }
            msdftext::Initialize(gDevice, desc.BufferDesc.Format, fontPath);

            inputhook::Init(desc.OutputWindow);

            if (!gOverlayFence) {
                if (FAILED(gDevice->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&gOverlayFence)))) {
                    LogHRESULT("CreateFence", E_FAIL);
                    return oPresent1D3D12(pSwapChain, SyncInterval, Flags, pParams);
                }
            }

            if (!gFenceEvent) {
                gFenceEvent = CreateEvent(nullptr, FALSE, FALSE, nullptr);
                if (!gFenceEvent) {
                    DebugLog("[d3d12hook] Failed to create fence event: %lu\n", GetLastError());
                }
            }

            gInitialized = true;
        }

        if (!gShutdown) {
            ImGui_ImplDX12_NewFrame();
            ImGui_ImplWin32_NewFrame();
            ImGui::NewFrame();

            ImGuiIO& io = ImGui::GetIO();

            io.MouseDrawCursor = false;
            if (globals::voiceOnly) menu::Init(io, menuFont);
            else if (console::isOpen) console::Init(io);
            DrawCombatOverlay(io);
            menu::DrawWebTop();

            UINT frameIdx = pSwapChain->GetCurrentBackBufferIndex();
            FrameContext& ctx = gFrameContexts[frameIdx];

            bool canRender = true;
            if (!gOverlayFence || !gFenceEvent) {
                canRender = false;
            } else if (gOverlayFence->GetCompletedValue() < gOverlayFenceValue) {
                HRESULT hr = gOverlayFence->SetEventOnCompletion(gOverlayFenceValue, gFenceEvent);
                if (SUCCEEDED(hr)) {
                    const DWORD waitTimeoutMs = 2000;
                    DWORD waitRes = WaitForSingleObject(gFenceEvent, waitTimeoutMs);
                    if (waitRes == WAIT_TIMEOUT) {
                        DebugLog("[d3d12hook] WaitForSingleObject timeout\n");
                        canRender = false;
                    } else if (waitRes != WAIT_OBJECT_0) {
                        DebugLog("[d3d12hook] WaitForSingleObject failed: %lu\n", GetLastError());
                        canRender = false;
                    }
                } else {
                    LogHRESULT("SetEventOnCompletion", hr);
                    canRender = false;
                }
            }

            if (!canRender) {
                DebugLog("[d3d12hook] Skipping ImGui render for this frame\n");
                ImGui::EndFrame();
                return oPresent1D3D12(pSwapChain, SyncInterval, Flags, pParams);
            }

            HRESULT hr = ctx.allocator->Reset();
            if (FAILED(hr)) {
                LogHRESULT("CommandAllocator->Reset", hr);
                return oPresent1D3D12(pSwapChain, SyncInterval, Flags, pParams);
            }

            if (!gCommandList) {
                hr = gDevice->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT,
                    ctx.allocator, nullptr, IID_PPV_ARGS(&gCommandList));
                if (FAILED(hr)) {
                    LogHRESULT("CreateCommandList", hr);
                    return oPresent1D3D12(pSwapChain, SyncInterval, Flags, pParams);
                }
                gCommandList->Close();
            }
            hr = gCommandList->Reset(ctx.allocator, nullptr);
            if (FAILED(hr)) {
                LogHRESULT("CommandList->Reset", hr);
                return oPresent1D3D12(pSwapChain, SyncInterval, Flags, pParams);
            }

            pictex::Record(gCommandList, GetTickCount64());
            camtex::Record(gCommandList, GetTickCount64());   // camera pictures (only when a camera window is visible)
            webtex::Record(gCommandList, GetTickCount64());
            D3D12_RESOURCE_BARRIER barrier = {};
            barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
            barrier.Transition.pResource = ctx.renderTarget;
            barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_PRESENT;
            barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_RENDER_TARGET;
            // Graphics chapter: with effects on (or a screenshot waiting) this draws the effects / copies the picture and leaves the back buffer ready to draw on; otherwise nothing changes.
            if (!gfx::Apply(gDevice, gCommandList, ctx.renderTarget, ctx.rtvHandle, gHeapSRV)) gCommandList->ResourceBarrier(1, &barrier);

            gCommandList->OMSetRenderTargets(1, &ctx.rtvHandle, FALSE, nullptr);
            ID3D12DescriptorHeap* heaps[] = { gHeapSRV };
            gCommandList->SetDescriptorHeaps(1, heaps);

            ImGui::Render();
            menu::LiftWebLists(ImGui::GetDrawData());
            msdftext::Render(gCommandList, io.DisplaySize);
            gCommandList->SetDescriptorHeaps(1, heaps);
            ImGui_ImplDX12_RenderDrawData(ImGui::GetDrawData(), gCommandList);

            barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET;
            barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_PRESENT;
            gCommandList->ResourceBarrier(1, &barrier);
            gCommandList->Close();

            if (!gCommandQueue) {
                DebugLog("[d3d12hook] CommandQueue not set, skipping ExecuteCommandLists.\n");
            }
            else {
                oExecuteCommandListsD3D12(gCommandQueue, 1, reinterpret_cast<ID3D12CommandList* const*>(&gCommandList));
                if (gOverlayFence) {
                    HRESULT hr = gCommandQueue->Signal(gOverlayFence, ++gOverlayFenceValue);
                    if (FAILED(hr)) {
                        LogHRESULT("Signal", hr);
                        if (gDevice) {
                            HRESULT reason = gDevice->GetDeviceRemovedReason();
                            DebugLog("[d3d12hook] DeviceRemovedReason=0x%08X\n", reason);
                            if (reason != S_OK) {
                                DebugLog("[d3d12hook] Device lost. Releasing resources.\n");
                                release();
                            }
                        }
                    }
                }
            }
        }

        return oPresent1D3D12(pSwapChain, SyncInterval, Flags, pParams);
    }

    void STDMETHODCALLTYPE hookExecuteCommandListsD3D12(
        ID3D12CommandQueue* _this,
        UINT                          NumCommandLists,
        ID3D12CommandList* const* ppCommandLists) {
        {
            std::lock_guard lock(gQueueMutex);
            if (!gCommandQueue && gDevice && _this->GetDesc().Type == D3D12_COMMAND_LIST_TYPE_DIRECT) {
                ID3D12Device* queueDevice = nullptr;
                if (SUCCEEDED(_this->GetDevice(IID_PPV_ARGS(&queueDevice)))) {
                    if (queueDevice == gDevice) {
                        _this->AddRef();
                        gCommandQueue = _this;
                        DebugLog("[d3d12hook] Captured CommandQueue=%p\n", _this);
                    }
                    queueDevice->Release();
                }
            }
        }
        oExecuteCommandListsD3D12(_this, NumCommandLists, ppCommandLists);
    }

    HRESULT STDMETHODCALLTYPE hookResizeBuffersD3D12(
        IDXGISwapChain3* pSwapChain,
        UINT BufferCount,
        UINT Width,
        UINT Height,
        DXGI_FORMAT NewFormat,
        UINT SwapChainFlags)
    {
        DebugLog("[d3d12hook] ResizeBuffers called: %ux%u Buffers=%u\n",
            Width, Height, BufferCount);

        if (gInitialized)
        {
            DebugLog("[d3d12hook] Releasing resources for resize\n");

            if (!WaitForOverlayGPU()) return DXGI_ERROR_WAS_STILL_DRAWING;
            camtex::DetachHeap();
            pictex::DetachHeap();
            webtex::DetachHeap();
            gfx::Detach();
            msdftext::Shutdown();
            overlayFont = nullptr;
            menuFont = nullptr;

            ImGui_ImplDX12_Shutdown();
            ImGui_ImplWin32_Shutdown();
            ImGui::DestroyContext();
            inputhook::Remove(globals::mainWindow);

            if (gCommandList)
            {
                gCommandList->Release();
                gCommandList = nullptr;
            }
            if (gHeapRTV)
            {
                gHeapRTV->Release();
                gHeapRTV = nullptr;
            }
            if (gHeapSRV)
            {
                gHeapSRV->Release();
                gHeapSRV = nullptr;
            }

            for (UINT i = 0; i < gBufferCount; ++i)
            {
                if (gFrameContexts[i].renderTarget)
                {
                    gFrameContexts[i].renderTarget->Release();
                    gFrameContexts[i].renderTarget = nullptr;
                }
                if (gFrameContexts[i].allocator)
                {
                    gFrameContexts[i].allocator->Release();
                    gFrameContexts[i].allocator = nullptr;
                }
            }

            delete[] gFrameContexts;
            gFrameContexts = nullptr;
            gBufferCount = 0;

            gInitialized = false;
        }

        return oResizeBuffersD3D12(
            pSwapChain, BufferCount, Width, Height, NewFormat, SwapChainFlags);
    }

    void release() {
        { static std::atomic<bool> released{false}; if (released.exchange(true)) return; }   // unload thread and DLL_PROCESS_DETACH can both get here
        DebugLog("[d3d12hook] Releasing resources and hooks.\n");
        gShutdown = true;
        if (!WaitForOverlayGPU()) {
            DebugLog("[d3d12hook] Cannot synchronize overlay shutdown\n");
            return;
        }
        menu::CamShutdown();
        camtex::Shutdown();
        pictex::Shutdown();
        webtex::Shutdown();
        progwin::Stop();
        webwin::Stop();
        gfx::Shutdown();
        msdftext::Shutdown();
        overlayFont = nullptr;
        menuFont = nullptr;
        if (globals::mainWindow) {
            inputhook::Remove(globals::mainWindow);
        }

        if (gInitialized && ImGui::GetCurrentContext())
        {
            ImGui_ImplDX12_Shutdown();
            ImGui_ImplWin32_Shutdown();
            ImGui::DestroyContext();
            gInitialized = false;
        }

        if (gCommandList) gCommandList->Release();
        if (gHeapRTV) gHeapRTV->Release();
        if (gHeapSRV) gHeapSRV->Release();

        for (UINT i = 0; i < gBufferCount; ++i) {
            if (gFrameContexts[i].renderTarget) gFrameContexts[i].renderTarget->Release();
        }
        if (gOverlayFence)
        {
            gOverlayFence->Release();
            gOverlayFence = nullptr;
        }

        if (gFenceEvent)
        {
            CloseHandle(gFenceEvent);
            gFenceEvent = nullptr;
        }

        if (gCommandQueue)
        {
            gCommandQueue->Release();
            gCommandQueue = nullptr;
        }

        if (gDevice) gDevice->Release();
        delete[] gFrameContexts;

        hooks::Remove();
    }

    bool IsInitialized()
    {
        return gInitialized;
    }
}