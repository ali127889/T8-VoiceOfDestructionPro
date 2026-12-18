#include "stdafx.h"

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

namespace inputhook {
    // Maps each hooked window handle to its original WndProc.
    // Using a map instead of a single static variable ensures that:
    //   - Each window correctly forwards messages to its own original WndProc.
    //   - Remove() restores every hooked window individually.
    //   - No window is left pointing to unloaded DLL code after removal.
    static std::map<HWND, WNDPROC> sOriginalWndProcs;

    void Init(HWND hWindow)
    {
        DebugLog("[inputhook] Initializing input hook for window %p\n", hWindow);

        // Skip if this window is already hooked
        if (sOriginalWndProcs.count(hWindow)) {
            DebugLog("[inputhook] Window %p is already hooked, skipping.\n", hWindow);
            return;
        }

        // Store window globally for later use during release
        globals::mainWindow = hWindow;

        WNDPROC original = (WNDPROC)SetWindowLongPtr(hWindow, GWLP_WNDPROC, (LONG_PTR)WndProc);
        if (!original) {
            DebugLog("[inputhook] Failed to set WndProc for window %p: %d\n", hWindow, GetLastError());
        }
        else {
            sOriginalWndProcs[hWindow] = original;
            DebugLog("[inputhook] WndProc hook set for window %p. Original WndProc=%p\n", hWindow, original);
        }
    }

    void Remove(HWND hWindow)
    {
        auto it = sOriginalWndProcs.find(hWindow);
        if (it == sOriginalWndProcs.end()) {
            DebugLog("[inputhook] WndProc hook for window %p was already removed or never set.\n", hWindow);
            return;
        }

        DebugLog("[inputhook] Removing input hook for window %p\n", hWindow);
        if (SetWindowLongPtr(hWindow, GWLP_WNDPROC, (LONG_PTR)it->second) == 0) {
            DebugLog("[inputhook] Failed to restore WndProc for window %p: %d\n", hWindow, GetLastError());
        }
        else {
            DebugLog("[inputhook] WndProc restored to %p for window %p\n", it->second, hWindow);
        }

        sOriginalWndProcs.erase(it);

        // Clear the global handle only if it matched this window
        if (globals::mainWindow == hWindow)
            globals::mainWindow = nullptr;
    }

    LRESULT APIENTRY WndProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
    {
        // Look up the original WndProc for this specific window
        auto it = sOriginalWndProcs.find(hwnd);
        WNDPROC original = (it != sOriginalWndProcs.end()) ? it->second : nullptr;
        if (uMsg == WM_CLOSE || uMsg == WM_DESTROY || uMsg == WM_ENDSESSION) menu::AutoZipOnExit();   // the game is closing: make the logs zip if the player chose that (once)

        if (menu::isOpen || menu::chatOpen)
        {
            ImGui_ImplWin32_WndProcHandler(hwnd, uMsg, wParam, lParam);
            ImGuiIO& io = ImGui::GetIO();
            if (io.WantCaptureMouse || io.WantCaptureKeyboard)
            {
                switch (uMsg)
                {
                case WM_KEYUP:
                case WM_SYSKEYUP:
                case WM_LBUTTONUP:
                case WM_RBUTTONUP:
                case WM_MBUTTONUP:
                case WM_XBUTTONUP:
                    if (original)
                        return CallWindowProc(original, hwnd, uMsg, wParam, lParam);
                    return DefWindowProc(hwnd, uMsg, wParam, lParam);
                default:
                    return TRUE;
                }
            }
            if (menu::isOpen)   // "stop the game's keyboard and mouse while the menu is open" (WINDOWS tab, default on): even where no menu window is under the pointer
            {
                const bool mouseMsg = uMsg >= WM_MOUSEMOVE && uMsg <= 0x020E;
                const bool keyMsg = uMsg == WM_KEYDOWN || uMsg == WM_SYSKEYDOWN || uMsg == WM_CHAR || uMsg == WM_SYSCHAR;
                const bool mouseUp = uMsg == WM_LBUTTONUP || uMsg == WM_RBUTTONUP || uMsg == WM_MBUTTONUP;
                if ((menu::webBlockMouse && mouseMsg && !mouseUp) || (menu::webBlockKeys && keyMsg))
                    return TRUE;
                if (uMsg == 0x00FF && menu::webBlockKeys && menu::webBlockMouse)   // WM_INPUT: games that read raw input never get it while the overlay blocks keyboard + mouse (the system still cleans up)
                    return DefWindowProc(hwnd, uMsg, wParam, lParam);
            }
        }

        else if (menu::webLiveCapture || menu::webLiveKeys || menu::webBlockKeys || menu::webBlockMouse)   // menu closed, but a browser window is being used (opt-in): feed the overlay and keep those inputs away from the game
        {
            ImGui_ImplWin32_WndProcHandler(hwnd, uMsg, wParam, lParam);
            const bool mouseMsg = uMsg >= WM_MOUSEMOVE && uMsg <= 0x020E;
            const bool keyMsg = uMsg == WM_KEYDOWN || uMsg == WM_SYSKEYDOWN || uMsg == WM_CHAR || uMsg == WM_SYSCHAR;
            const bool mouseUp = uMsg == WM_LBUTTONUP || uMsg == WM_RBUTTONUP || uMsg == WM_MBUTTONUP;
            if (((menu::webLiveCapture || menu::webBlockMouse) && mouseMsg && !mouseUp) || ((menu::webLiveKeys || menu::webBlockKeys) && keyMsg))
                return TRUE;
            if (uMsg == 0x00FF && menu::webBlockKeys && menu::webBlockMouse)   // WM_INPUT while the pointer is over a window: the game's raw input is kept away too
                return DefWindowProc(hwnd, uMsg, wParam, lParam);
        }

        if (original)
            return CallWindowProc(original, hwnd, uMsg, wParam, lParam);
        return DefWindowProc(hwnd, uMsg, wParam, lParam);
    }
}
