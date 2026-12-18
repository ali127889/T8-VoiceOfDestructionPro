#include "stdafx.h"
#include <intrin.h>
#include <mmsystem.h>

// Keyboard state seen by the GAME while the chat box is open (option "Ignore game keys while chatting"). Calls made from this
// module itself (the chat box, hotkeys, ImGui) pass straight through, so only the game is blinded. Cost: one comparison per call.
extern "C" IMAGE_DOS_HEADER __ImageBase;
static bool CalledFromThisModule(void* ret) {
    static const auto base = reinterpret_cast<uintptr_t>(&__ImageBase);
    static const auto size = [] { auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(base + __ImageBase.e_lfanew); return static_cast<uintptr_t>(nt->OptionalHeader.SizeOfImage); }();
    const auto a = reinterpret_cast<uintptr_t>(ret);
    return a >= base && a < base + size;
}
namespace mousehooks { std::atomic<int> maskedOffscreen{0}, frozenCalls{0}, swallowedSetCursor{0}, swallowedClip{0}; }
static inline bool BlockGameKeys() { return (menu::chatOpen && menu::chatBlockMode >= 1) || menu::webLiveKeys || menu::webBlockKeys; }
static inline bool BlockGameMouse() { return menu::webBlockMouse; }
static inline bool BlockGamePads() { return (menu::chatOpen && menu::chatBlockMode >= 2) || menu::webBlockPads; }
using GetAsyncKeyState_t = SHORT (WINAPI*)(int);
using GetKeyState_t = SHORT (WINAPI*)(int);
using GetKeyboardState_t = BOOL (WINAPI*)(PBYTE);
static GetAsyncKeyState_t oGetAsyncKeyState = nullptr;
static GetKeyState_t oGetKeyState = nullptr;
static GetKeyboardState_t oGetKeyboardState = nullptr;
SHORT WINAPI hookGetAsyncKeyState(int vk) {
    if (vk > 6 && BlockGameKeys() && !CalledFromThisModule(_ReturnAddress())) return 0;
    if (vk >= 1 && vk <= 6 && BlockGameMouse() && !CalledFromThisModule(_ReturnAddress())) return 0;   // vk 1-6 are mouse buttons
    return oGetAsyncKeyState(vk);
}
SHORT WINAPI hookGetKeyState(int vk) {
    if (vk > 6 && BlockGameKeys() && !CalledFromThisModule(_ReturnAddress())) return 0;
    if (vk >= 1 && vk <= 6 && BlockGameMouse() && !CalledFromThisModule(_ReturnAddress())) return 0;
    return oGetKeyState(vk);
}
BOOL WINAPI hookGetKeyboardState(PBYTE state) {
    const BOOL ok = oGetKeyboardState(state);
    if (ok && state && BlockGameKeys() && !CalledFromThisModule(_ReturnAddress())) memset(state + 7, 0, 256 - 7);
    return ok;
}

using SetCursorPos_t = BOOL (WINAPI*)(int,int);
static SetCursorPos_t oSetCursorPos = nullptr;
BOOL WINAPI hookSetCursorPos(int x,int y) {
    if (menu::isOpen) { ++mousehooks::swallowedSetCursor; return TRUE; }
    return oSetCursorPos(x,y);
}

using GetCursorPos_t = BOOL (WINAPI*)(LPPOINT);
static GetCursorPos_t oGetCursorPos = nullptr;
BOOL WINAPI hookGetCursorPos(LPPOINT p) {   // while the overlay blocks the mouse, the game keeps seeing the pointer where it was (menus under the overlay stop highlighting / scrolling); the mod's own calls are untouched
    static POINT frozen{}; static bool have = false;
    const BOOL ok = oGetCursorPos(p);
    if (!ok || !p) return ok;
    if (!BlockGameMouse() || CalledFromThisModule(_ReturnAddress())) { if (!BlockGameMouse()) have = false; return ok; }
    if (!menu::isOpen) {
        if (!menu::webHoverMask) return ok;   // the overlay has only just been closed and the "block" flags are still from the open overlay (they are cleared a moment later): the game must see the real pointer, not a pointer far off the screen
        ++mousehooks::maskedOffscreen; p->x = -32000; p->y = -32000; return ok;
    }   // menu closed, pointer on a window: to the game the pointer is off its screen (nothing under the window lights up)
    if (!have) { frozen = *p; have = true; }
    ++mousehooks::frozenCalls; *p = frozen; return ok;
}

using ClipCursor_t = BOOL (WINAPI*)(const RECT*);
static ClipCursor_t oClipCursor = nullptr;
BOOL WINAPI hookClipCursor(const RECT* rect) {
    if (menu::isOpen) { ++mousehooks::swallowedClip; return TRUE; }
    return oClipCursor(rect);
}


// Controllers (mode 2): the game gets a neutral pad (nothing pressed) instead of "disconnected", so no disconnect message appears.
using XInputGetState_t = DWORD (WINAPI*)(DWORD, void*);
static XInputGetState_t oXInput[3] = {};
template <int N> DWORD WINAPI hookXInput(DWORD index, void* state) {
    const DWORD r = oXInput[N](index, state);
    if (r == ERROR_SUCCESS && state && BlockGamePads() && !CalledFromThisModule(_ReturnAddress())) memset(static_cast<uint8_t*>(state) + 4, 0, 12);   // XINPUT_GAMEPAD
    return r;
}
using joyGetPosEx_t = MMRESULT (WINAPI*)(UINT, LPJOYINFOEX);
static joyGetPosEx_t oJoyGetPosEx = nullptr;
MMRESULT WINAPI hookJoyGetPosEx(UINT id, LPJOYINFOEX info) {
    const MMRESULT r = oJoyGetPosEx(id, info);
    if (r == JOYERR_NOERROR && info && BlockGamePads() && !CalledFromThisModule(_ReturnAddress())) {
        info->dwXpos = info->dwYpos = info->dwZpos = info->dwRpos = info->dwUpos = info->dwVpos = 32767;
        info->dwButtons = 0; info->dwButtonNumber = 0; info->dwPOV = JOY_POVCENTERED;
    }
    return r;
}

// Other ways a game can read the keyboard: Raw Input and DirectInput (device state). Set up once, the first time chat is opened.
using GetRawInputData_t = UINT (WINAPI*)(HRAWINPUT, UINT, LPVOID, PUINT, UINT);
using GetRawInputBuffer_t = UINT (WINAPI*)(PRAWINPUT, PUINT, UINT);
static GetRawInputData_t oGetRawInputData = nullptr;
static GetRawInputBuffer_t oGetRawInputBuffer = nullptr;
static void NeutraliseKeyboard(RAWINPUT* ri) {
    if (ri->header.dwType == RIM_TYPEKEYBOARD && BlockGameKeys()) { ri->data.keyboard.Flags = RI_KEY_BREAK; ri->data.keyboard.VKey = 0; ri->data.keyboard.MakeCode = 0; }
    if (ri->header.dwType == RIM_TYPEMOUSE && BlockGameMouse()) { ri->data.mouse.lLastX = 0; ri->data.mouse.lLastY = 0; ri->data.mouse.ulButtons = 0; ri->data.mouse.ulRawButtons = 0; }
}
UINT WINAPI hookGetRawInputData(HRAWINPUT h, UINT cmd, LPVOID data, PUINT size, UINT header) {
    const UINT r = oGetRawInputData(h, cmd, data, size, header);
    if (data && cmd == RID_INPUT && r != static_cast<UINT>(-1) && (BlockGameKeys() || BlockGameMouse()) && !CalledFromThisModule(_ReturnAddress())) NeutraliseKeyboard(static_cast<RAWINPUT*>(data));
    return r;
}
UINT WINAPI hookGetRawInputBuffer(PRAWINPUT data, PUINT size, UINT header) {
    const UINT r = oGetRawInputBuffer(data, size, header);
    if (data && r != 0 && r != static_cast<UINT>(-1) && (BlockGameKeys() || BlockGameMouse()) && !CalledFromThisModule(_ReturnAddress())) {
        PRAWINPUT p = data;
        for (UINT i = 0; i < r; ++i) { NeutraliseKeyboard(p); p = reinterpret_cast<PRAWINPUT>((reinterpret_cast<uintptr_t>(p) + p->header.dwSize + 7) & ~static_cast<uintptr_t>(7)); }
    }
    return r;
}
using DIGetDeviceState_t = HRESULT (WINAPI*)(void*, DWORD, LPVOID);
static DIGetDeviceState_t oDIGetDeviceState = nullptr;
HRESULT WINAPI hookDIGetDeviceState(void* self, DWORD cb, LPVOID data) {
    const HRESULT hr = oDIGetDeviceState(self, cb, data);
    if (SUCCEEDED(hr) && cb == 256 && data && BlockGameKeys() && !CalledFromThisModule(_ReturnAddress())) memset(data, 0, 256);   // 256 bytes = a keyboard
    if (SUCCEEDED(hr) && (cb == 80 || cb == 272) && data && BlockGamePads() && !CalledFromThisModule(_ReturnAddress())) {   // DIJOYSTATE / DIJOYSTATE2 = a DirectInput (non-XInput) controller: sticks centred, nothing pressed
        LONG* axes = static_cast<LONG*>(data); for (int i = 0; i < 8; ++i) axes[i] = 32767;
        DWORD* pov = reinterpret_cast<DWORD*>(axes + 8); for (int i = 0; i < 4; ++i) pov[i] = 0xFFFFFFFF;
        BYTE* buttons = reinterpret_cast<BYTE*>(pov + 4); memset(buttons, 0, cb == 80 ? 32 : 128);
        if (cb == 272) memset(buttons + 128, 0, 96);
    }
    return hr;
}

namespace mousehooks {
    void EnsureKeyboardHooks() {
        static bool done = false; if (done) return; done = true;
        HMODULE user32 = GetModuleHandleA("user32.dll");
        if (user32) {
            if (auto addr = GetProcAddress(user32, "GetRawInputData"))
                if (MH_CreateHook(addr, reinterpret_cast<LPVOID>(hookGetRawInputData), reinterpret_cast<LPVOID*>(&oGetRawInputData)) == MH_OK) MH_EnableHook(addr);
            if (auto addr = GetProcAddress(user32, "GetRawInputBuffer"))
                if (MH_CreateHook(addr, reinterpret_cast<LPVOID>(hookGetRawInputBuffer), reinterpret_cast<LPVOID*>(&oGetRawInputBuffer)) == MH_OK) MH_EnableHook(addr);
        }
        // DirectInput 8 (only if the game already uses it): borrow the shared device function table from a throw-away keyboard object.
        HMODULE di = GetModuleHandleW(L"dinput8.dll");
        DebugLog("[chatblock] dinput8 %s\n", di ? "loaded" : "not loaded");
        if (!di) return;
        using Create_t = HRESULT (WINAPI*)(HINSTANCE, DWORD, REFIID, LPVOID*, LPVOID);
        const auto create = reinterpret_cast<Create_t>(GetProcAddress(di, "DirectInput8Create"));
        if (!create) return;
        static const GUID iidDI8W = {0xBF798031, 0x483A, 0x4DA2, {0xAA, 0x99, 0x5D, 0x64, 0xED, 0x36, 0x97, 0x00}};
        static const GUID sysKeyboard = {0x6F1D2B61, 0xD5A0, 0x11CF, {0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00}};
        void* dinput = nullptr;
        if (FAILED(create(GetModuleHandleW(nullptr), 0x0800, iidDI8W, &dinput, nullptr)) || !dinput) return;
        void** diTable = *static_cast<void***>(dinput);
        using CreateDevice_t = HRESULT (WINAPI*)(void*, REFGUID, void**, LPVOID);
        void* device = nullptr;
        if (SUCCEEDED(reinterpret_cast<CreateDevice_t>(diTable[3])(dinput, sysKeyboard, &device, nullptr)) && device) {
            void** devTable = *static_cast<void***>(device);
            void* target = devTable[9];   // IDirectInputDevice8::GetDeviceState
            if (MH_CreateHook(target, reinterpret_cast<LPVOID>(hookDIGetDeviceState), reinterpret_cast<LPVOID*>(&oDIGetDeviceState)) == MH_OK) {
                MH_EnableHook(target); DebugLog("[chatblock] hooked DirectInput GetDeviceState\n");
            }
            reinterpret_cast<ULONG (WINAPI*)(void*)>(devTable[2])(device);
        }
        reinterpret_cast<ULONG (WINAPI*)(void*)>(diTable[2])(dinput);
    }

    void EnsurePadHooks() {
        static bool done = false; if (done) return; done = true;
        const wchar_t* dlls[] = {L"xinput1_4.dll", L"xinput1_3.dll"};
        LPVOID dets[] = {reinterpret_cast<LPVOID>(hookXInput<0>), reinterpret_cast<LPVOID>(hookXInput<1>)};
        for (int i = 0; i < 2; ++i)
            if (HMODULE mod = GetModuleHandleW(dlls[i]))
                if (auto addr = GetProcAddress(mod, "XInputGetState"))
                    if (MH_CreateHook(addr, dets[i], reinterpret_cast<LPVOID*>(&oXInput[i])) == MH_OK) MH_EnableHook(addr);
        if (HMODULE mod = GetModuleHandleW(L"xinput1_4.dll"))
            if (auto addr = GetProcAddress(mod, MAKEINTRESOURCEA(100)))   // XInputGetStateEx
                if (MH_CreateHook(addr, reinterpret_cast<LPVOID>(hookXInput<2>), reinterpret_cast<LPVOID*>(&oXInput[2])) == MH_OK) MH_EnableHook(addr);
        if (HMODULE winmm = GetModuleHandleW(L"winmm.dll"))
            if (auto addr = GetProcAddress(winmm, "joyGetPosEx"))
                if (MH_CreateHook(addr, reinterpret_cast<LPVOID>(hookJoyGetPosEx), reinterpret_cast<LPVOID*>(&oJoyGetPosEx)) == MH_OK) MH_EnableHook(addr);
    }

    void Init() {
        HMODULE user32 = GetModuleHandleA("user32.dll");
        if (!user32)
            return;

        if (auto addr = GetProcAddress(user32, "SetCursorPos")) {
            if (MH_CreateHook(addr, reinterpret_cast<LPVOID>(hookSetCursorPos), reinterpret_cast<LPVOID*>(&oSetCursorPos)) == MH_OK) {
                MH_EnableHook(addr);
                DebugLog("[mousehooks] Hooked SetCursorPos@%p\n", addr);
            }
        }

        if (auto addr = GetProcAddress(user32, "GetCursorPos")) {
            if (MH_CreateHook(addr, reinterpret_cast<LPVOID>(hookGetCursorPos), reinterpret_cast<LPVOID*>(&oGetCursorPos)) == MH_OK) MH_EnableHook(addr);
        }
        if (auto addr = GetProcAddress(user32, "ClipCursor")) {
            if (MH_CreateHook(addr, reinterpret_cast<LPVOID>(hookClipCursor), reinterpret_cast<LPVOID*>(&oClipCursor)) == MH_OK) {
                MH_EnableHook(addr);
                DebugLog("[mousehooks] Hooked ClipCursor@%p\n", addr);
            }
        }
        struct KeyHook { const char* name; LPVOID hook; LPVOID* original; };
        const KeyHook keyHooks[] = {
            {"GetAsyncKeyState", reinterpret_cast<LPVOID>(hookGetAsyncKeyState), reinterpret_cast<LPVOID*>(&oGetAsyncKeyState)},
            {"GetKeyState", reinterpret_cast<LPVOID>(hookGetKeyState), reinterpret_cast<LPVOID*>(&oGetKeyState)},
            {"GetKeyboardState", reinterpret_cast<LPVOID>(hookGetKeyboardState), reinterpret_cast<LPVOID*>(&oGetKeyboardState)},
        };
        for (const auto& k : keyHooks)
            if (auto addr = GetProcAddress(user32, k.name))
                if (MH_CreateHook(addr, k.hook, k.original) == MH_OK) { MH_EnableHook(addr); DebugLog("[mousehooks] Hooked %s@%p\n", k.name, addr); }
    }

    void Remove() {
        HMODULE user32 = GetModuleHandleA("user32.dll");
        if (!user32)
            return;

        if (auto addr = GetProcAddress(user32, "SetCursorPos")) {
            MH_DisableHook(addr);
            MH_RemoveHook(addr);
        }

        if (auto addr = GetProcAddress(user32, "GetCursorPos")) { MH_DisableHook(addr); MH_RemoveHook(addr); }
        if (auto addr = GetProcAddress(user32, "ClipCursor")) {
            MH_DisableHook(addr);
            MH_RemoveHook(addr);
        }
        for (const char* name : {"GetAsyncKeyState", "GetKeyState", "GetKeyboardState"})
            if (auto addr = GetProcAddress(user32, name)) { MH_DisableHook(addr); MH_RemoveHook(addr); }
    }
}

