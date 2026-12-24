#include "stdafx.h"
#include "hotkey.h"
#include "AddressLists.h"
#include "VoiceChat/LoungeReader.h"
#include "VoiceChat/PlayerIdentityReader.h"
#include "VoiceChat/VoiceAudio.h"
#include "VoiceChat/MicMeter.h"
#include "VoiceChat/VoicePresentation.h"
#include "VoiceChat/PeerPreferences.h"
#include "VoiceChat/VoiceParticipantRows.h"
#include "VoiceChat/VoiceMixer.h"
#include <shellapi.h>
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "winhttp.lib")
#include <fstream>
#include <string>
#include <windows.h>
#include <shlobj.h>
#include "Emoji.h"
#include "HitFxCore.h" // для SHGetFolderPath
#include "VfxCore.h"
#include <mmsystem.h>
#include <commdlg.h>
#include <wincodec.h>            // the user's own hit effect pictures are decoded by Windows itself
#include <condition_variable>
#include <chrono>
#include <thread>
#pragma comment(lib, "windowscodecs.lib")
#pragma comment(lib, "winmm.lib")
#pragma comment(lib, "comdlg32.lib")
#include "VoiceChat/CamShare.h"
#include "imgui/imgui_internal.h"   // table internals: detect a manual column resize, set a column width
#include "CamEngine.h"
#include "CamTexture.h"
#include "Engine/EngineCore.h"
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "winmm.lib")
#pragma comment(lib, "comdlg32.lib")
#include <sstream>
#include "helper.h"
#include <format>
#include <vector>
#include <cstring>
#include <chrono>
#include <mutex>
#include <limits>
#include <winhttp.h>
#include <thread>
#include <cctype>
#include <cmath>
#include <atomic>
#include <deque>
#include <condition_variable>
#include <chrono>
#include <mutex>
#include <set>
#include <map>
#include <random>
#include <functional>
#include <filesystem>
#include <fstream>
#include <ctime>
#include <cctype>
#include "WebWindows.h"   // WRL / WebView2 / Direct3D headers must be included here, outside namespace menu
#include "WebTexture.h"
#include "ProgWindows.h"   // programs shown in windows (WINDOWS page); fills the same window slots
#include "ResultBus.h"
#include "GfxCore.h"   // Graphics chapter (shared part); included here, outside namespace menu
#include "MovesetCore.h"   // Moveset selector chapter (shared part); also outside namespace menu
#include "motbin/MotbinBridge.h"   // puts a moveset.motbin on a fighter (offline Practice); plain types only, outside namespace menu
#include <cwctype>

namespace menu {
#include "TipCore.h"   // hover tips (wrapped) and the "?" panel for long ones: used by every part of the overlay
#include "PopCore.h"   // which on-screen messages are shown (the user can hide a whole group)
static void HotkeyRow(const char* label, int id, int* key, const char* tip);   // defined in ExtrasUI.h
    bool isOpen = false;
    bool closeAllPopups = false;   // set when the overlay is closed with the menu key; the next frame closes every pop-up window
    bool chatOpen = false;
    bool webLiveCapture = false, webLiveKeys = false, webBlockKeys = false, webBlockMouse = false, webBlockPads = false, webHoverMask = false;
    int chatBlockMode = 1;
    ImFont* chatExtraFonts[4] = {};
    float test = 0.0f;
    static bool tabRestore = true, pageReopen = false;   // tabRestore: the next tab bar draw selects the remembered tab; pageReopen: the overlay was closed since the last draw
    static void AlDrawBar(const char* id, bool full);   // address lists: defined in LabUI.h, used by the banner, diagnostics, movesets and the lab
    static void AlDrawToast(const ImGuiIO& io);
    static void AlDrawFind();
    static int currentSection = 1; // Settings first; console is a diagnostic tool.
#ifdef T8_MENU_LAYOUT_TEST
    void ShowVoiceSectionForTest() { currentSection = 2; }
#endif
    static bool bindingMicrophoneKey = false;
    static std::string nameShown; // scratch for streamer-mode name masking in the player list
    static std::string HideName(const std::string& s); // defined in ExtrasState.h
    static std::string voiceSlots[3], diagSlots[3]; // saved "My custom presets for this tab" (comma separated integers)
    static bool bindingMenuKey = false;
    static float TblHpx(float basePx);   // defined in ExtrasUI.h (list height from the "Table height" choice)
    static void DrawSpeakingTilesSettings(); // defined in ExtrasUI.h
    static void OverlayKeysUI();   // defined in ExtrasUI.h
    static void DrawTabPresets(int tab);   // defined in ExtrasUI.h (preset bar at the top of a tab)
    static void DrawChatSection();
    static void ResetChat();
    static bool RequestAssignKey(int target, int key);
    static bool IsUsableMenuKey(int key) {
        const int v = hk::Vk(key);   // a plain key code, or one with Ctrl / Alt / Shift bits (hotkey.h)
        return key >= 8 && key <= hk::kMax && v >= 8 && v <= 254 && v != VK_F11 && v != VK_ESCAPE && v != VK_SHIFT && v != VK_CONTROL && v != VK_MENU &&
               !(v >= VK_LSHIFT && v <= VK_RMENU) && v != VK_LWIN && v != VK_RWIN && v != VK_LBUTTON && v != VK_RBUTTON && v != VK_BACK && !hk::Forbidden(key);
    }
    static float OverlayScale() { return std::clamp(globals::overlayScalePercent, 10, 500) / 100.0f; }
    static bool IsClipping(uint64_t clipAt, uint64_t now) { return clipAt && now >= clipAt && now - clipAt < 1500; }
    static ImVec2 voiceHudReference(16.50f, 162.50f);
    static ImVec2 FighterVoicePosition(const ImGuiIO& io, int slot, float size) {
        const float scale = std::min(io.DisplaySize.x / 1920.0f, io.DisplaySize.y / 1080.0f);
        const float left = (io.DisplaySize.x - 1920 * scale) * .5f + voiceHudReference.x * scale;
        return {slot == 0 ? left : io.DisplaySize.x - left - size, voiceHudReference.y * scale};
    }

    struct Notification {
        std::string title;
        std::string detail;
        double started;
        double refreshed;
        double duration;
        std::shared_ptr<const VoiceChat::Avatar> avatar;
        bool voice = false;
        int microphone = -1; // -1 normal notice, 0 enabled, 1 muted.
    };
    static std::vector<Notification> notifications;
    static std::mutex notificationMutex;
    static std::vector<Notification> pendingNotifications;

    void QueueNotification(std::string title, std::string detail, double duration) {
        if (!std::isfinite(duration) || duration <= 0.0) duration = 8.0;
        std::lock_guard lock(notificationMutex);
        if (pendingNotifications.size() == 32) pendingNotifications.erase(pendingNotifications.begin());
        pendingNotifications.push_back({std::move(title), std::move(detail), 0, 0, duration});
    }

    static double NotificationTime() {
        return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
    }

    static void Notify(const char* title, const char* detail, double duration = 4.5,
        std::shared_ptr<const VoiceChat::Avatar> avatar = {}, bool voice = false, int microphone = -1) {
        if (!ImGui::GetCurrentContext()) return;
        if (!PopAllowed(title, voice, microphone)) return;   // the user hid this kind of message (problems are never hidden)
        for (auto& item : notifications) {
            if (item.title == title && item.detail == detail) {
                item.refreshed = NotificationTime();
                item.detail = detail;
                item.duration = duration;
                return;
            }
        }
        if (notifications.size() == 3) notifications.erase(notifications.begin());
        const double now = NotificationTime();
        notifications.push_back({ title, detail, now, now, duration, std::move(avatar), voice, microphone });
    }

    // Friends list helpers (defined in ExtrasUI.h): add / remove a player met in the lobby. key = Steam ID, or the record number for console players.
    static bool LobbyIsFriend(uint64_t key);
    static void TableSetMute(uint64_t id, const std::string& name, int bits, bool on);   // session mute of a player (defined in ExtrasUI.h)
    static void SetMyTextMute(bool on);
    static void ToggleMyCam();
    static std::string PlayerNoteGet(uint64_t key);
    static void PlayerNoteSet(uint64_t key, bool console, int platform, const std::string& name, const std::string& platId, const std::string& note);
    static std::string LobbyHistoryTip(uint64_t key);   // "Last played ... / played N times" lines for the participants hover
    static void LobbySetFriend(uint64_t key, bool console, int platform, const std::string& name, const std::string& platId, bool friendOn);
    // Console players (PlayStation / Xbox) have no Steam profile, so no picture can be shown: a small gamepad icon is drawn instead.
    static void DrawConsoleIcon(ImDrawList* draw, ImVec2 at, float size) {
        const ImU32 bg = IM_COL32(65, 65, 80, 255), fg = IM_COL32(165, 165, 180, 255);
        draw->AddRectFilled(at, ImVec2(at.x + size, at.y + size), bg);
        const ImVec2 c(at.x + size * .5f, at.y + size * .52f);
        draw->AddRectFilled(ImVec2(c.x - size * .36f, c.y - size * .16f), ImVec2(c.x + size * .36f, c.y + size * .2f), fg, size * .14f);
        draw->AddCircleFilled(ImVec2(c.x - size * .3f, c.y + size * .12f), size * .13f, fg);
        draw->AddCircleFilled(ImVec2(c.x + size * .3f, c.y + size * .12f), size * .13f, fg);
        draw->AddRectFilled(ImVec2(c.x - size * .24f, c.y - size * .04f), ImVec2(c.x - size * .1f, c.y + size * .02f), bg);
        draw->AddRectFilled(ImVec2(c.x - size * .17f, c.y - size * .1f), ImVec2(c.x - size * .13f, c.y + size * .08f), bg);
        draw->AddCircleFilled(ImVec2(c.x + size * .14f, c.y - size * .02f), size * .035f, bg);
        draw->AddCircleFilled(ImVec2(c.x + size * .24f, c.y + size * .04f), size * .035f, bg);
    }
    // Steam small avatars are 32x32. Row runs render the exact RGBA bitmap
    // through ImGui's existing atlas without additional DX12 resources or
    // descriptor lifetimes during resize/unload. CPU images survive notifications.
    static void DrawAvatar(ImDrawList* draw, ImVec2 at, float size,
        const std::shared_ptr<const VoiceChat::Avatar>& avatar, float alpha = 1.0f) {
        if (!avatar) {
            draw->AddRectFilled(at, ImVec2(at.x + size, at.y + size), IM_COL32(65, 65, 80, int(alpha * 255)));
            draw->AddCircleFilled(ImVec2(at.x + size * .5f, at.y + size * .35f), size * .16f, IM_COL32(165, 165, 180, int(alpha * 255)));
            draw->AddRectFilled(ImVec2(at.x + size * .2f, at.y + size * .58f), ImVec2(at.x + size * .8f, at.y + size * .85f), IM_COL32(165, 165, 180, int(alpha * 255)), size * .12f);
            return;
        }
        const int resolution = std::min(avatar->resolution, std::max(1, static_cast<int>(size)));
        const auto pixelAt = [&](int x, int y) {
            return avatar->rgba.data() + ((y * avatar->resolution / resolution) * avatar->resolution + x * avatar->resolution / resolution) * 4;
        };
        const float step = size / resolution;
        for (int y = 0; y < resolution; ++y) for (int x = 0; x < resolution;) {
            const auto* pixel = pixelAt(x, y);
            int end = x + 1;
            while (end < resolution && !memcmp(pixel, pixelAt(end, y), 4)) ++end;
            draw->AddRectFilled(ImVec2(at.x + x * step, at.y + y * step), ImVec2(at.x + end * step, at.y + (y + 1) * step),
                IM_COL32(pixel[0], pixel[1], pixel[2], int(pixel[3] * alpha)));
            x = end;
        }
    }

    // ---------------------------------------------------------------- themes
    struct ThemeDef { const char* name; ImVec4 window, child, frame, text, textDim, accent, button, buttonHover, buttonActive, header, border; };
    static const ThemeDef kThemes[] = {
        // name, window, child, frame, text, dim, accent, button, hover, active, header, border
        {"Dark (default)", {0.09f,0.10f,0.11f,1}, {0.12f,0.13f,0.14f,1}, {0.17f,0.18f,0.19f,1}, {0.88f,0.90f,0.89f,1}, {0.62f,0.66f,0.64f,1}, {0.40f,0.78f,0.58f,1}, {0.18f,0.34f,0.27f,1}, {0.24f,0.44f,0.34f,1}, {0.30f,0.54f,0.42f,1}, {0.20f,0.36f,0.29f,1}, {0.26f,0.29f,0.28f,1}},
        {"Soft Sage", {0.80f,0.83f,0.81f,1}, {0.86f,0.88f,0.87f,1}, {0.92f,0.93f,0.92f,1}, {0.12f,0.15f,0.14f,1}, {0.33f,0.38f,0.36f,1}, {0.20f,0.45f,0.34f,1}, {0.62f,0.76f,0.68f,1}, {0.54f,0.70f,0.61f,1}, {0.46f,0.64f,0.54f,1}, {0.66f,0.78f,0.71f,1}, {0.62f,0.67f,0.65f,1}},
        {"Light", {0.93f,0.94f,0.94f,1}, {0.97f,0.97f,0.97f,1}, {1.00f,1.00f,1.00f,1}, {0.10f,0.12f,0.12f,1}, {0.38f,0.42f,0.42f,1}, {0.17f,0.52f,0.34f,1}, {0.72f,0.86f,0.78f,1}, {0.60f,0.80f,0.69f,1}, {0.48f,0.73f,0.60f,1}, {0.76f,0.88f,0.81f,1}, {0.68f,0.72f,0.71f,1}},
        {"Warm Sand", {0.84f,0.81f,0.75f,1}, {0.89f,0.86f,0.80f,1}, {0.94f,0.92f,0.87f,1}, {0.16f,0.13f,0.10f,1}, {0.40f,0.36f,0.30f,1}, {0.30f,0.48f,0.30f,1}, {0.70f,0.76f,0.60f,1}, {0.62f,0.70f,0.52f,1}, {0.54f,0.64f,0.45f,1}, {0.74f,0.78f,0.64f,1}, {0.66f,0.62f,0.54f,1}},
        {"Ocean", {0.13f,0.17f,0.21f,1}, {0.16f,0.21f,0.26f,1}, {0.20f,0.26f,0.32f,1}, {0.86f,0.91f,0.94f,1}, {0.58f,0.66f,0.72f,1}, {0.42f,0.76f,0.72f,1}, {0.20f,0.40f,0.42f,1}, {0.26f,0.50f,0.52f,1}, {0.32f,0.60f,0.62f,1}, {0.22f,0.42f,0.45f,1}, {0.28f,0.36f,0.42f,1}},
        {"Nord", {0.18f,0.20f,0.25f,1}, {0.23f,0.26f,0.32f,1}, {0.26f,0.30f,0.37f,1}, {0.90f,0.91f,0.94f,1}, {0.62f,0.67f,0.75f,1}, {0.53f,0.75f,0.82f,1}, {0.26f,0.35f,0.44f,1}, {0.32f,0.43f,0.54f,1}, {0.37f,0.50f,0.62f,1}, {0.28f,0.38f,0.48f,1}, {0.30f,0.35f,0.42f,1}},
        {"Forest", {0.10f,0.15f,0.12f,1}, {0.13f,0.19f,0.15f,1}, {0.17f,0.24f,0.19f,1}, {0.89f,0.93f,0.88f,1}, {0.62f,0.70f,0.62f,1}, {0.55f,0.80f,0.45f,1}, {0.22f,0.38f,0.24f,1}, {0.28f,0.47f,0.30f,1}, {0.34f,0.56f,0.36f,1}, {0.24f,0.40f,0.26f,1}, {0.26f,0.34f,0.27f,1}},
        {"Dusk Purple", {0.14f,0.12f,0.18f,1}, {0.18f,0.15f,0.23f,1}, {0.22f,0.19f,0.28f,1}, {0.92f,0.90f,0.95f,1}, {0.66f,0.62f,0.74f,1}, {0.72f,0.60f,0.92f,1}, {0.31f,0.24f,0.46f,1}, {0.39f,0.30f,0.56f,1}, {0.47f,0.37f,0.66f,1}, {0.33f,0.26f,0.48f,1}, {0.32f,0.28f,0.40f,1}},
        {"Rose", {0.90f,0.82f,0.84f,1}, {0.94f,0.88f,0.89f,1}, {0.97f,0.93f,0.94f,1}, {0.20f,0.11f,0.14f,1}, {0.46f,0.34f,0.38f,1}, {0.66f,0.25f,0.38f,1}, {0.86f,0.69f,0.74f,1}, {0.80f,0.60f,0.67f,1}, {0.73f,0.52f,0.60f,1}, {0.88f,0.74f,0.78f,1}, {0.74f,0.62f,0.66f,1}},
        {"Graphite", {0.15f,0.15f,0.15f,1}, {0.19f,0.19f,0.19f,1}, {0.24f,0.24f,0.24f,1}, {0.92f,0.92f,0.92f,1}, {0.66f,0.66f,0.66f,1}, {0.95f,0.67f,0.30f,1}, {0.34f,0.30f,0.24f,1}, {0.44f,0.38f,0.28f,1}, {0.54f,0.45f,0.31f,1}, {0.36f,0.32f,0.26f,1}, {0.32f,0.32f,0.32f,1}},
        {"High Contrast", {0.00f,0.00f,0.00f,1}, {0.05f,0.05f,0.05f,1}, {0.10f,0.10f,0.10f,1}, {1.00f,1.00f,1.00f,1}, {0.78f,0.78f,0.78f,1}, {1.00f,0.92f,0.20f,1}, {0.20f,0.20f,0.20f,1}, {0.32f,0.32f,0.32f,1}, {0.45f,0.45f,0.45f,1}, {0.22f,0.22f,0.22f,1}, {0.70f,0.70f,0.70f,1}},
        {"Midnight Blue", {0.06f,0.08f,0.14f,1}, {0.09f,0.11f,0.19f,1}, {0.12f,0.15f,0.25f,1}, {0.88f,0.92f,0.98f,1}, {0.58f,0.64f,0.76f,1}, {0.45f,0.65f,1.00f,1}, {0.16f,0.26f,0.50f,1}, {0.22f,0.35f,0.64f,1}, {0.28f,0.44f,0.78f,1}, {0.12f,0.18f,0.34f,1}, {0.22f,0.28f,0.45f,1}},
        {"Mint Light", {0.88f,0.95f,0.92f,1}, {0.93f,0.97f,0.95f,1}, {0.98f,1.00f,0.99f,1}, {0.08f,0.16f,0.13f,1}, {0.32f,0.42f,0.38f,1}, {0.10f,0.55f,0.42f,1}, {0.66f,0.86f,0.78f,1}, {0.56f,0.80f,0.70f,1}, {0.46f,0.72f,0.62f,1}, {0.74f,0.90f,0.83f,1}, {0.60f,0.74f,0.68f,1}},
        {"Amber Terminal", {0.05f,0.05f,0.03f,1}, {0.08f,0.08f,0.05f,1}, {0.12f,0.11f,0.06f,1}, {1.00f,0.78f,0.30f,1}, {0.70f,0.55f,0.22f,1}, {1.00f,0.70f,0.15f,1}, {0.30f,0.22f,0.06f,1}, {0.42f,0.31f,0.08f,1}, {0.55f,0.40f,0.10f,1}, {0.20f,0.15f,0.05f,1}, {0.40f,0.30f,0.10f,1}},
        {"Slate", {0.17f,0.19f,0.22f,1}, {0.21f,0.23f,0.27f,1}, {0.26f,0.29f,0.33f,1}, {0.90f,0.92f,0.94f,1}, {0.64f,0.68f,0.73f,1}, {0.60f,0.72f,0.88f,1}, {0.30f,0.36f,0.44f,1}, {0.38f,0.45f,0.55f,1}, {0.45f,0.54f,0.66f,1}, {0.25f,0.29f,0.35f,1}, {0.36f,0.41f,0.48f,1}},
    };
    static constexpr int kThemeCount = static_cast<int>(sizeof(kThemes) / sizeof(kThemes[0]));
    static const ThemeDef& Theme() { return kThemes[std::clamp(globals::uiTheme, 0, kThemeCount - 1)]; }
    static ImVec4 Shade(ImVec4 c, float k, float a = 1.0f) { return ImVec4(std::clamp(c.x * k, 0.f, 1.f), std::clamp(c.y * k, 0.f, 1.f), std::clamp(c.z * k, 0.f, 1.f), a); }
    static ImVec4 MixCol(ImVec4 a, ImVec4 b, float k) { return ImVec4(a.x + (b.x - a.x) * k, a.y + (b.y - a.y) * k, a.z + (b.z - a.z) * k, 1.0f); }   // k = 0 gives a, 1 gives b
    static ImU32 ThemeU32(ImVec4 c, float alpha) { c.w *= alpha; return ImGui::ColorConvertFloat4ToU32(c); }
    static void ApplyTheme() {
        const auto& t = Theme();
        ImGui::StyleColorsDark();
        ImVec4* c = ImGui::GetStyle().Colors;
        const float opacity = 1.0f - std::clamp(globals::menuTransparencyPercent, 0, 100) / 100.0f;
        c[ImGuiCol_WindowBg] = ImVec4(t.window.x, t.window.y, t.window.z, std::min(0.99f, opacity));
        c[ImGuiCol_ChildBg] = ImVec4(t.child.x, t.child.y, t.child.z, opacity);
        c[ImGuiCol_PopupBg] = ImVec4(t.child.x, t.child.y, t.child.z, std::max(opacity, 0.92f));
        c[ImGuiCol_Text] = t.text; c[ImGuiCol_TextDisabled] = t.textDim; c[ImGuiCol_Border] = t.border;
        c[ImGuiCol_Button] = t.button; c[ImGuiCol_ButtonHovered] = t.buttonHover; c[ImGuiCol_ButtonActive] = t.buttonActive;
        c[ImGuiCol_FrameBg] = t.frame; c[ImGuiCol_FrameBgHovered] = t.buttonHover; c[ImGuiCol_FrameBgActive] = t.buttonActive;
        c[ImGuiCol_CheckMark] = t.accent; c[ImGuiCol_SliderGrab] = t.accent; c[ImGuiCol_SliderGrabActive] = Shade(t.accent, 1.15f);
        c[ImGuiCol_Header] = t.header; c[ImGuiCol_HeaderHovered] = t.buttonHover; c[ImGuiCol_HeaderActive] = t.buttonActive;
        c[ImGuiCol_Tab] = Shade(t.header, 0.9f); c[ImGuiCol_TabHovered] = t.buttonHover; c[ImGuiCol_TabSelected] = MixCol(t.button, t.accent, 0.6f);   // the tab you are on is clearly brighter than the others, in the colour of the chosen theme
        c[ImGuiCol_TabSelectedOverline] = Shade(t.accent, 1.2f); c[ImGuiCol_TabDimmed] = Shade(t.header, 0.9f); c[ImGuiCol_TabDimmedSelected] = MixCol(t.button, t.accent, 0.6f);
        c[ImGuiCol_Separator] = t.border; c[ImGuiCol_TableHeaderBg] = t.header; c[ImGuiCol_TableBorderStrong] = t.border;
        c[ImGuiCol_TableBorderLight] = Shade(t.border, 1.0f, 0.6f); c[ImGuiCol_TableRowBgAlt] = ImVec4(0, 0, 0, 0.05f);
        c[ImGuiCol_ScrollbarBg] = t.child; c[ImGuiCol_ScrollbarGrab] = t.button;
        c[ImGuiCol_ScrollbarGrabHovered] = t.buttonHover; c[ImGuiCol_ScrollbarGrabActive] = t.buttonActive;
        c[ImGuiCol_ResizeGrip] = ImVec4(t.accent.x, t.accent.y, t.accent.z, 0.30f);
        c[ImGuiCol_ResizeGripHovered] = t.buttonHover; c[ImGuiCol_ResizeGripActive] = t.buttonActive;
        auto& style = ImGui::GetStyle();
        style.WindowPadding = ImVec2(16, 16); style.FramePadding = ImVec2(10, 7); style.ItemSpacing = ImVec2(10, 10);
        style.WindowRounding = style.ChildRounding = 4.0f; style.FrameRounding = style.GrabRounding = 4.0f;
    }

    static void OvBusyAdd(ImVec2 a, ImVec2 b);   // defined in ExtrasState.h
    static void DrawNotifications(const ImGuiIO& io, ImFont* font) {
        std::vector<Notification> pending;
        {
            std::lock_guard lock(notificationMutex);
            pending.swap(pendingNotifications);
        }
        for (const auto& item : pending) Notify(item.title.c_str(), item.detail.c_str(), item.duration);
        std::vector<VoiceChat::VoiceNotice> voiceEvents;
        {
            std::lock_guard lock(VoiceChat::presentationMutex);
            voiceEvents.swap(VoiceChat::voiceNotices);
        }
        for (const auto& event : voiceEvents) {
            const std::string detail = HideName(event.peer.name) + (event.connected ? "\nOpponent joined voice chat." : "\nOpponent left voice chat.");
            if (globals::notifyVoice) Notify("VOICE CHAT", detail.c_str(), static_cast<double>(std::clamp(globals::notifySeconds, 2, 15)), event.peer.avatar, true);
        }
        if (!font) font = ImGui::GetFont();
        const double now = NotificationTime();
        std::erase_if(notifications, [now](const Notification& item) { return now - item.refreshed >= item.duration; });
        auto* draw = ImGui::GetForegroundDrawList();
        const float scale = std::clamp(io.DisplaySize.y / 1080.0f, 0.75f, 1.5f) * OverlayScale();
        const float width = std::min(360.0f * scale, io.DisplaySize.x - 24.0f);
        const bool atRight = globals::notifyCorner % 2 == 0, atBottom = globals::notifyCorner >= 2;
        float cursor = atBottom ? io.DisplaySize.y - 24.0f * scale : 24.0f * scale;
        float savedY = io.DisplaySize.y * 0.125f;   // the "SAVED" notices: right side, high up, just under the player name plate
        for (const auto& item : notifications) {
            if (item.title == "SAVED") {   // the "settings saved" notice: small, a little see-through, in the middle of the screen (not in the corner stack)
                const float ageC = static_cast<float>(now - item.refreshed);
                const float al = std::min(std::clamp(static_cast<float>(now - item.started) / 0.18f, 0.0f, 1.0f), std::clamp((static_cast<float>(item.duration) - ageC) / 0.5f, 0.0f, 1.0f));
                const float slideS = (1.0f - al) * 20.0f * scale, wS = std::min(340.0f * scale, io.DisplaySize.x - 24.0f), wrapS = std::max(1.0f, wS - 36.0f * scale);
                const float dH = font->CalcTextSizeA(14 * scale, (std::numeric_limits<float>::max)(), wrapS, item.detail.c_str()).y, hS = 27.0f * scale + dH + 6.0f * scale;   // thin card
                const float xS = io.DisplaySize.x - wS - 24.0f * scale + slideS;
                const auto& th = Theme();
                draw->AddRectFilled(ImVec2(xS, savedY), ImVec2(xS + wS, savedY + hS), ThemeU32(th.window, al * 0.88f), 4 * scale);   // a little see-through, still easy to read
                draw->AddRect(ImVec2(xS, savedY), ImVec2(xS + wS, savedY + hS), ThemeU32(th.border, al), 4 * scale);
                draw->AddRectFilled(ImVec2(xS, savedY), ImVec2(xS + 4 * scale, savedY + hS), ThemeU32(th.accent, al));
                draw->AddText(font, 17 * scale, ImVec2(std::round(xS + 18 * scale), std::round(savedY + 4 * scale)), ThemeU32(th.text, al), item.title.c_str());
                draw->AddText(font, 14 * scale, ImVec2(std::round(xS + 18 * scale), std::round(savedY + 24 * scale)), ThemeU32(th.textDim, al), item.detail.c_str(), nullptr, wrapS);
                savedY += hS + 8 * scale; continue;
            }
            const float age = static_cast<float>(now - item.refreshed);
            const float alpha = std::min(std::clamp(static_cast<float>(now - item.started) / 0.18f, 0.0f, 1.0f), std::clamp((static_cast<float>(item.duration) - age) / 0.5f, 0.0f, 1.0f));
            const float slide = (1.0f - alpha) * 20.0f * scale;
            const float x = atRight ? io.DisplaySize.x - width - 24.0f * scale + slide : 24.0f * scale - slide;
            const float inset = (item.voice || item.microphone >= 0 ? 78.0f : 20.0f) * scale;
            const float wrapWidth = std::max(1.0f, width - inset - 20 * scale);
            const float detailHeight = font->CalcTextSizeA(14 * scale, (std::numeric_limits<float>::max)(), wrapWidth, item.detail.c_str()).y;
            const float height = std::max(86 * scale, 46 * scale + detailHeight + 18 * scale);
            const float y = atBottom ? cursor - height : cursor;
            const auto color = [alpha](int r, int g, int b, int a = 255) { return IM_COL32(r, g, b, static_cast<int>(a * alpha)); };
            const auto& theme = Theme();
            OvBusyAdd(ImVec2(x, y), ImVec2(x + width, y + height));
            draw->AddRectFilled(ImVec2(x, y), ImVec2(x + width, y + height), ThemeU32(theme.window, alpha * 0.97f * (1.0f - std::clamp(globals::notifyTransparencyPercent, 0, 100) / 100.0f)), 4 * scale);
            draw->AddRect(ImVec2(x, y), ImVec2(x + width, y + height), ThemeU32(theme.border, alpha), 4 * scale);
            draw->AddRectFilled(ImVec2(x, y), ImVec2(x + 4 * scale, y + height), ThemeU32(theme.accent, alpha));
            draw->PushClipRect(ImVec2(x + 10 * scale, y), ImVec2(x + width - 10 * scale, y + height), true);
            if (item.voice) DrawAvatar(draw, ImVec2(x + 16 * scale, y + 20 * scale), 48 * scale, item.avatar, alpha);
            if (item.microphone >= 0) {
                const auto ink = item.microphone ? color(255, 75, 85) : color(70, 235, 130);
                const auto p = [&](float dx, float dy) { return ImVec2(x + dx * scale, y + dy * scale); };
                draw->AddRectFilled(p(33, 24), p(45, 47), ink, 6 * scale);
                draw->PathArcTo(p(39, 45), 12 * scale, 0, 3.14159265f);
                draw->PathStroke(ink, 0, 2 * scale);
                draw->AddLine(p(39, 57), p(39, 65), ink, 2 * scale);
                draw->AddLine(p(31, 65), p(47, 65), ink, 2 * scale);
                if (item.microphone) draw->AddLine(p(23, 67), p(55, 23), ink, 3 * scale);
            }
            draw->AddText(font, 17 * scale, ImVec2(std::round(x + inset), std::round(y + 18 * scale)), ThemeU32(theme.text, alpha), item.title.c_str());
            draw->AddText(font, 14 * scale, ImVec2(std::round(x + inset), std::round(y + 46 * scale)), ThemeU32(theme.textDim, alpha), item.detail.c_str(), nullptr, wrapWidth);
            draw->PopClipRect();
            draw->AddRectFilled(ImVec2(x, y + height - 2 * scale), ImVec2(x + width * (1.0f - age / static_cast<float>(item.duration)), y + height), ThemeU32(theme.accent, alpha));
            cursor += atBottom ? -(height + 12 * scale) : (height + 12 * scale);
        }
    }

    // Данные для разных разделов
    FrameAdvantageHints frameAdvantageHints;


    // Дефолтные значения для FrameAdvantageHints
    const FrameAdvantageHints defaultFrameAdvantageHints{};

    float DefaultFontSize() {
        if (!ImGui::GetCurrentContext()) return 0.0f;
        const float height = ImGui::GetIO().DisplaySize.y;
        return std::isfinite(height) && height > 0.0f ? height / 18.0f : 0.0f;
    }

    // Look presets for the frame-advantage numbers: size relative to the screen, outline, boldness, how long they stay, how long they fade.
    struct LookDef { float size, outline, bold, hold, fade; bool legacy; };
    static const LookDef kLooks[5] = {
        { 1.25f, 3.0f, 1.0f, 1.8f, 1.2f, false },   // 0 bold and long (default)
        { 1.00f, 1.5f, 0.0f, 0.0f, 0.0f, true  },   // 1 the original look
        { 1.50f, 4.0f, 1.6f, 3.0f, 1.5f, false },   // 2 extra bold and long
        { 1.80f, 5.0f, 2.2f, 4.5f, 2.0f, false },   // 3 maximum
        { 0.85f, 1.2f, 0.0f, 0.5f, 0.5f, false },   // 4 subtle and short
    };
    float LookSizeScale(int look) { return look >= 0 && look < 5 ? kLooks[look].size : 1.0f; }
    void ApplyLook(int look) {
        if (look < 0 || look > 4) return;   // 5 = custom keeps what the sliders say
        const LookDef& d = kLooks[look];
        auto& h = frameAdvantageHints;
        h.look = look; h.fontSize = std::clamp(DefaultFontSize() * d.size, 0.0f, 400.0f); h.outlineThickness = d.outline; h.boldness = d.bold;
        h.holdSeconds = d.hold; h.fadeSeconds = d.fade; h.legacyFade = d.legacy; h.flySpeed = 1.0f; h.fadeSpeed = 0.015f; h.fontShadow = true;
    }

    std::string getValue(const std::string& section, const std::string& key, const std::string& defaultVal) {
        if (kv::userSettings->HasKey(key, section)) {
            return kv::userSettings->GetValue(key, section);
        }

        return defaultVal;
    }

    void setKey(const std::string& section, const std::string& key, const std::string& value) {
        kv::userSettings->SetKey(key, value, section);
    }
#include "ExtrasState.h"
#include "SideCore.h"   // which side of the screen each overlay puts MY piece on (Auto / left / right)
#include "LogWatchCore.h"   // the yellow "log running" dots and "Go there" helpers (used by the audio section below; no std headers inside)

    // Сохранение всех настроек в INI файл
    // What changed since the last save, for the "SAVED" notice: only keys that already existed and got another value, and not the automatic ones (the live score, set state, learned values, version stamps).
    static std::map<std::string, std::string> savedSnapshot; static bool savedSnapshotReady = false;
    static bool IsAutoSettingKey(const std::string& k) {
        static const char* autoKeys[] = {"x_tt_live_", "x_tt_over", "x_game_stamp", "x_off_warned", "x_watch_warned", "x_mh_rounds_learned", "x_last_", "x_warn_", "x_pre_warn", "x_cam_hidden_warn", "x_mvs_warn_old", "x_tt_picks", "microphone_muted"};
        for (const char* a : autoKeys) if (k.find(a) != std::string::npos) return true; return false;
    }
    static const char* SettingAreaOf(const std::string& k) {
        const struct { const char* part; const char* area; } map[] = {{"x_tt_sb", "Scoreboard"}, {"x_tt_pic", "Scoreboard pictures"}, {"x_tt_", "Tournament"}, {"x_lab", "Research Lab"}, {"x_mh_", "Match history"}, {"x_mvs", "Moveset"}, {"x_cam", "Camera"}, {"x_gfx", "Graphics"}, {"x_fx", "Graphics"}, {"x_web", "Web windows"}, {"x_ov_", "Overlay font"}, {"x_save_notice", "Notices"}, {"hotkey", "Hotkeys"}, {"x_key", "Hotkeys"}, {"x_", "Extras"}};
        for (const auto& m : map) if (k.find(m.part) != std::string::npos) return m.area; return "Voice chat";
    }
    static std::string SettingsChangedText() {   // "Scoreboard (3), Voice chat (1)" or "" when no real setting changed; also refreshes the snapshot
        std::map<std::string, int> areas; std::map<std::string, std::string> now;
        for (const auto& key : kv::userSettings->GetKeys()) { const std::string v = kv::userSettings->GetValue(key, ""); now[key] = v;
            if (!savedSnapshotReady) continue; const auto it = savedSnapshot.find(key); if (it == savedSnapshot.end() || it->second == v) continue; if (IsAutoSettingKey(key)) continue; ++areas[SettingAreaOf(key)]; }
        savedSnapshot.swap(now); savedSnapshotReady = true;
        std::string o; int shown = 0, more = 0; for (const auto& a : areas) { if (shown >= 4) { more += a.second; continue; } if (!o.empty()) o += ", "; o += a.first + (a.second > 1 ? " (" + std::to_string(a.second) + ")" : ""); ++shown; }
        if (more) o += " +" + std::to_string(more) + " more"; return o;
    }
    static bool SaveSettings(bool notify) {
        static std::mutex saveMx; std::lock_guard<std::mutex> saveLk(saveMx);   // one save at a time (the unload thread and the render thread can both ask)
        if (noSettingsSave.load()) return true;   // "Delete my saved data" removed the settings file: it is not written again in this session
        if (!savedSnapshotReady) (void)SettingsChangedText();   // the first save only remembers what the file held
        if (kv::userSettings->HasKey("microphone_test", "VoiceChat"))
            kv::userSettings->RemoveKey("microphone_test", "VoiceChat");
        setKey("VoiceChat", "microphone_hotkey", std::to_string(VoiceChat::microphoneHotkey.load()));
        setKey("VoiceChat", "enabled", VoiceChat::voiceEnabled ? "true" : "false");
        setKey("VoiceChat", "microphone_muted", VoiceChat::microphoneMuted ? "true" : "false");
        setKey("VoiceChat", "debug_log", VoiceChat::voiceDebugLog ? "true" : "false");
        setKey("VoiceChat", "pre_accept_check", VoiceChat::researchScanEnabled ? "true" : "false");
        setKey("VoiceChat", "microphone_gain", std::to_string(VoiceChat::microphoneGain.load()));
        setKey("VoiceChat", "menu_key", std::to_string(globals::openMenuKey));
        setKey("VoiceChat", "device_check_ms", std::to_string(VoiceChat::deviceCheckMs.load()));
        setKey("VoiceChat", "pitch", std::to_string(VoiceChat::micPitch.load()));
        setKey("VoiceChat", "eq_low", std::to_string(VoiceChat::micEqLow.load()));
        setKey("VoiceChat", "eq_mid", std::to_string(VoiceChat::micEqMid.load()));
        setKey("VoiceChat", "eq_high", std::to_string(VoiceChat::micEqHigh.load()));
        setKey("VoiceChat", "noise_reduction", std::to_string(VoiceChat::micNoiseReduction.load()));
        setKey("VoiceChat", "voice_preset", std::to_string(VoiceChat::micVoicePreset.load()));
        setKey("VoiceChat", "voice_effect", std::to_string(VoiceChat::micEffect.load()));
        setKey("VoiceChat", "voice_effect_mix", std::to_string(VoiceChat::micEffectMix.load()));
        setKey("VoiceChat", "lounge_avatar_distance", std::to_string(VoiceChat::loungeAvatarDistance.load()));
        setKey("VoiceChat", "jitter_start_delay_ms_v2", std::to_string(globals::jitterStartDelayMs));
        setKey("VoiceChat", "jitter_stale_timeout_ms_v2", std::to_string(globals::jitterStaleTimeoutMs));
        setKey("VoiceChat", "identity_poll_interval_ms", std::to_string(globals::identityPollIntervalMs));
        setKey("VoiceChat", "overlay_scale_percent", std::to_string(globals::overlayScalePercent));
        setKey("VoiceChat", "auto_gain", std::to_string(VoiceChat::micAutoGain.load()));
        setKey("VoiceChat", "opponent_auto_gain", std::to_string(VoiceChat::micOpponentAutoGain.load()));
        setKey("VoiceChat", "matchup_icon", globals::matchupIconEnabled ? "true" : "false");
        setKey("VoiceChat", "matchup_icon_y_percent_v2", std::to_string(globals::matchupIconYPercent));
        setKey("VoiceChat", "menu_scale_percent", std::to_string(globals::menuScalePercent));
        setKey("VoiceChat", "ui_theme_v2", std::to_string(globals::uiTheme));
        setKey("VoiceChat", "menu_transparency_percent_v2", std::to_string(globals::menuTransparencyPercent));
        setKey("VoiceChat", "notify_transparency_percent", std::to_string(globals::notifyTransparencyPercent));
        {
            std::lock_guard lock(VoiceChat::debugLogDirMutex);
            const auto& wide = VoiceChat::debugLogDir;
            std::string utf8(static_cast<size_t>(WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), static_cast<int>(wide.size()), nullptr, 0, nullptr, nullptr)), '\0');
            if (!utf8.empty()) WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), static_cast<int>(wide.size()), utf8.data(), static_cast<int>(utf8.size()), nullptr, nullptr);
            setKey("VoiceChat", "debug_log_dir", utf8);
        }
        setKey("VoiceChat", "preview_side", std::to_string(globals::previewSide));
        setKey("VoiceChat", "swap_tile_sides_v3", globals::swapTileSides ? "true" : "false");
        setKey("VoiceChat", "side_detect", std::to_string(globals::sideDetect));
        setKey("VoiceChat", "mic_gate", std::to_string(VoiceChat::micGate.load()));
        setKey("VoiceChat", "mic_low_cut", std::to_string(VoiceChat::micLowCut.load()));
        setKey("VoiceChat", "mic_limiter", VoiceChat::micLimiter ? "true" : "false");
        setKey("VoiceChat", "mic_tone", std::to_string(VoiceChat::micTone.load()));
        setKey("VoiceChat", "mic_loud_guard", std::to_string(VoiceChat::micLoudGuard.load()));
        setKey("VoiceChat", "rx_eq", std::to_string(VoiceChat::rxEq.load()));
        setKey("VoiceChat", "rx_limiter", VoiceChat::rxLimiter ? "true" : "false");
        setKey("VoiceChat", "ptt_enabled", VoiceChat::pttEnabled ? "true" : "false");
        setKey("VoiceChat", "ptt_hold_ms", std::to_string(VoiceChat::pttHoldMs.load()));
        setKey("VoiceChat", "notify_voice", globals::notifyVoice ? "true" : "false");
        setKey("VoiceChat", "notify_corner", std::to_string(globals::notifyCorner));
        setKey("VoiceChat", "notify_seconds", std::to_string(globals::notifySeconds));
        setKey("VoiceChat", "rx_pitch", std::to_string(VoiceChat::rxPitch.load()));
        setKey("VoiceChat", "rx_eq_low", std::to_string(VoiceChat::rxEqLow.load()));
        setKey("VoiceChat", "rx_eq_mid", std::to_string(VoiceChat::rxEqMid.load()));
        setKey("VoiceChat", "rx_eq_high", std::to_string(VoiceChat::rxEqHigh.load()));
        setKey("VoiceChat", "rx_noise", std::to_string(VoiceChat::rxNoise.load()));
        setKey("VoiceChat", "rx_preset", std::to_string(VoiceChat::rxPreset.load()));
        setKey("VoiceChat", "rx_effect", std::to_string(VoiceChat::rxEffect.load()));
        setKey("VoiceChat", "rx_effect_mix", std::to_string(VoiceChat::rxEffectMix.load()));
        setKey("VoiceChat", "matchup_icon_x_percent", std::to_string(globals::matchupIconXPercent));
        setKey("VoiceChat", "early_icon_x_percent", std::to_string(globals::earlyIconXPercent));
        setKey("VoiceChat", "early_icon_y_percent", std::to_string(globals::earlyIconYPercent));
        for (int i = 0; i < 3; ++i) {
            setKey("VoiceChat", "voice_slot_" + std::to_string(i + 1), voiceSlots[i]);
            setKey("VoiceChat", "diag_slot_" + std::to_string(i + 1), diagSlots[i]);
        }
        setKey("VoiceChat", "tile_x", std::to_string(static_cast<int>(std::lround(voiceHudReference.x))));
        setKey("VoiceChat", "tile_y", std::to_string(static_cast<int>(std::lround(voiceHudReference.y))));
        setKey("VoiceChat", "update_check_url", globals::updateCheckUrl);
        setKey("VoiceChat", "update_page_url", globals::updatePageUrl);
        {
            std::lock_guard lock(VoiceChat::voiceMutex);
            setKey("VoiceChat", "microphone_name", VoiceChat::preferredMicrophone);
            setKey("VoiceChat", "speaker_name", VoiceChat::preferredOutput);
        }
        // Секция [FrameAdvantageHints]
        setKey("FrameAdvantageHints", "enabled", frameAdvantageHints.enabled ? "true" : "false");
        setKey("FrameAdvantageHints", "when", std::to_string(frameAdvantageHints.when));
        { const auto& q = frameAdvantageHints; const auto b = [](bool v) { return v ? "true" : "false"; }; const auto t = [](int v) { return std::to_string(v); };
          setKey("FrameAdvantageHints", "frontFly", b(q.frontFly)); setKey("FrameAdvantageHints", "frontThrow", b(q.frontThrow)); setKey("FrameAdvantageHints", "frontBox", b(q.frontBox)); setKey("FrameAdvantageHints", "ringShape", t(q.ringShape)); setKey("FrameAdvantageHints", "ringShape2", t(q.ringShape2));
        }
        hitfx::SaveTo([&](const std::string& k, const std::string& v) { setKey("HitEffects", k, v); });
        vfx::SaveTo([&](const std::string& k, const std::string& v) { setKey("HitEffects", k, v); });
        setKey("FrameAdvantageHints", "numOffX", std::to_string(frameAdvantageHints.numOffX)); setKey("FrameAdvantageHints", "numOffY", std::to_string(frameAdvantageHints.numOffY));
        setKey("FrameAdvantageHints", "numFx", std::to_string(frameAdvantageHints.numFx)); setKey("FrameAdvantageHints", "ringFx", std::to_string(frameAdvantageHints.ringFx)); setKey("FrameAdvantageHints", "fxStrength", std::to_string(frameAdvantageHints.fxStrength)); setKey("FrameAdvantageHints", "numFx2", std::to_string(frameAdvantageHints.numFx2)); setKey("FrameAdvantageHints", "ringFx2", std::to_string(frameAdvantageHints.ringFx2)); setKey("FrameAdvantageHints", "fxStrength2", std::to_string(frameAdvantageHints.fxStrength2));
        setKey("FrameAdvantageHints", "throwSize", std::to_string(frameAdvantageHints.throwSize)); setKey("FrameAdvantageHints", "throwOffX", std::to_string(frameAdvantageHints.throwOffX)); setKey("FrameAdvantageHints", "throwOffY", std::to_string(frameAdvantageHints.throwOffY));
        setKey("FrameAdvantageHints", "throwOpacity", std::to_string(frameAdvantageHints.throwOpacity)); setKey("FrameAdvantageHints", "throwBg", std::to_string(frameAdvantageHints.throwBg));
        setKey("FrameAdvantageHints", "throwTimeline", frameAdvantageHints.throwTimeline ? "true" : "false");
        setKey("FrameAdvantageHints", "throwCardStyle", std::to_string(frameAdvantageHints.throwCardStyle));
        setKey("FrameAdvantageHints", "throwCardDuration", std::to_string(frameAdvantageHints.throwCardDuration));
        setKey("FrameAdvantageHints", "throwCardFade", std::to_string(frameAdvantageHints.throwCardFade));
        setKey("FrameAdvantageHints", "startPositionMode", std::to_string(frameAdvantageHints.startPositionMode));
        setKey("FrameAdvantageHints", "lockToWorld", frameAdvantageHints.lockToWorld ? "true" : "false");
        setKey("FrameAdvantageHints", "fontSize", std::to_string(frameAdvantageHints.fontSize));
        setKey("FrameAdvantageHints", "fontShadow", frameAdvantageHints.fontShadow ? "true" : "false");
        setKey("FrameAdvantageHints", "outlineThickness", std::to_string(frameAdvantageHints.outlineThickness));
        setKey("FrameAdvantageHints", "outlineColor_r", std::to_string(frameAdvantageHints.outlineColor[0]));
        setKey("FrameAdvantageHints", "outlineColor_g", std::to_string(frameAdvantageHints.outlineColor[1]));
        setKey("FrameAdvantageHints", "outlineColor_b", std::to_string(frameAdvantageHints.outlineColor[2]));
        setKey("FrameAdvantageHints", "flySpeed", std::to_string(frameAdvantageHints.flySpeed));
        setKey("FrameAdvantageHints", "fadeSpeed", std::to_string(frameAdvantageHints.fadeSpeed));
        setKey("FrameAdvantageHints", "debugInfo", frameAdvantageHints.debugInfo ? "true" : "false");
        {
            const auto& h = frameAdvantageHints;
            const auto b = [](bool v) { return v ? "true" : "false"; };
            setKey("FrameAdvantageHints", "master", b(h.master));
            setKey("FrameAdvantageHints", "look", std::to_string(h.look));
            setKey("FrameAdvantageHints", "boldness", std::to_string(h.boldness));
            setKey("FrameAdvantageHints", "holdSeconds", std::to_string(h.holdSeconds));
            setKey("FrameAdvantageHints", "fadeSeconds", std::to_string(h.fadeSeconds));
            setKey("FrameAdvantageHints", "legacyFade", b(h.legacyFade));
            setKey("FrameAdvantageHints", "centre", b(h.centre));
            setKey("FrameAdvantageHints", "cx", std::to_string(h.cx));
            setKey("FrameAdvantageHints", "cy", std::to_string(h.cy));
            setKey("FrameAdvantageHints", "cscale", std::to_string(h.cscale));
            setKey("FrameAdvantageHints", "cHold", std::to_string(h.cHold));
            setKey("FrameAdvantageHints", "cBoxMode", std::to_string(h.cBoxMode)); setKey("FrameAdvantageHints", "cDetailMode", std::to_string(h.cDetailMode));
            setKey("FrameAdvantageHints", "cDetail", b(h.cDetail));
            setKey("FrameAdvantageHints", "cDrag", b(h.cDrag));
            setKey("FrameAdvantageHints", "cFont", std::to_string(h.cFont)); setKey("FrameAdvantageHints", "cTag", std::to_string(h.cTag));
            setKey("FrameAdvantageHints", "cBg", std::to_string(h.cBg));
            setKey("FrameAdvantageHints", "cSame", b(h.cSame)); setKey("FrameAdvantageHints", "cFromStart", b(h.cFromStart)); setKey("FrameAdvantageHints", "cCols", std::to_string(h.cCols)); setKey("FrameAdvantageHints", "onlyWithOpp", b(h.onlyWithOpp)); setKey("FrameAdvantageHints", "allowOpp", b(h.allowOpp));
            const char* ax[3] = { "r", "g", "b" };
            for (int i = 0; i < 3; ++i) {
                setKey("FrameAdvantageHints", std::string("cFill_") + ax[i], std::to_string(h.cFill[i]));
                setKey("FrameAdvantageHints", std::string("cLabelFill_") + ax[i], std::to_string(h.cLabelFill[i]));
                setKey("FrameAdvantageHints", std::string("cText_") + ax[i], std::to_string(h.cText[i]));
            }
        }

        // Сохраняем цвета
        setKey("FrameAdvantageHints", "color0_r", std::to_string(frameAdvantageHints.color0[0]));
        setKey("FrameAdvantageHints", "color0_g", std::to_string(frameAdvantageHints.color0[1]));
        setKey("FrameAdvantageHints", "color0_b", std::to_string(frameAdvantageHints.color0[2]));

        setKey("FrameAdvantageHints", "colorLargePlus_r", std::to_string(frameAdvantageHints.colorLargePlus[0]));
        setKey("FrameAdvantageHints", "colorLargePlus_g", std::to_string(frameAdvantageHints.colorLargePlus[1]));
        setKey("FrameAdvantageHints", "colorLargePlus_b", std::to_string(frameAdvantageHints.colorLargePlus[2]));

        setKey("FrameAdvantageHints", "colorMedimPlus_r", std::to_string(frameAdvantageHints.colorMediumPlus[0]));
        setKey("FrameAdvantageHints", "colorMedimPlus_g", std::to_string(frameAdvantageHints.colorMediumPlus[1]));
        setKey("FrameAdvantageHints", "colorMedimPlus_b", std::to_string(frameAdvantageHints.colorMediumPlus[2]));

        setKey("FrameAdvantageHints", "colorSmallPlus_r", std::to_string(frameAdvantageHints.colorSmallPlus[0]));
        setKey("FrameAdvantageHints", "colorSmallPlus_g", std::to_string(frameAdvantageHints.colorSmallPlus[1]));
        setKey("FrameAdvantageHints", "colorSmallPlus_b", std::to_string(frameAdvantageHints.colorSmallPlus[2]));

        setKey("FrameAdvantageHints", "colorLargeMinus_r", std::to_string(frameAdvantageHints.colorLargeMinus[0]));
        setKey("FrameAdvantageHints", "colorLargeMinus_g", std::to_string(frameAdvantageHints.colorLargeMinus[1]));
        setKey("FrameAdvantageHints", "colorLargeMinus_b", std::to_string(frameAdvantageHints.colorLargeMinus[2]));

        setKey("FrameAdvantageHints", "colorMediumMinus_r", std::to_string(frameAdvantageHints.colorMediumMinus[0]));
        setKey("FrameAdvantageHints", "colorMediumMinus_g", std::to_string(frameAdvantageHints.colorMediumMinus[1]));
        setKey("FrameAdvantageHints", "colorMediumMinus_b", std::to_string(frameAdvantageHints.colorMediumMinus[2]));

        setKey("FrameAdvantageHints", "colorSmallMinus_r", std::to_string(frameAdvantageHints.colorSmallMinus[0]));
        setKey("FrameAdvantageHints", "colorSmallMinus_g", std::to_string(frameAdvantageHints.colorSmallMinus[1]));
        setKey("FrameAdvantageHints", "colorSmallMinus_b", std::to_string(frameAdvantageHints.colorSmallMinus[2]));

        const auto& ring = frameAdvantageHints.hitRing;
        setKey("HitRings", "enabled", ring.enabled ? "true" : "false");
        setKey("HitRings", "thickness", std::to_string(ring.thickness));
        const char* channels[] = { "r", "g", "b" };
        for (int i = 0; i < 5; ++i) for (int c = 0; c < 3; ++c) {
            setKey("HitRings", std::string(HitRingSettings::types[i]) + "_" + channels[c],
                std::to_string(ring.colors[i][c]));
        }

        ExtrasSave();
        if (!kv::userSettings->Save()) {
            if (notify) Notify("SAVE FAILED", "Could not write the settings file.");
            DebugLog("[menu] Failed to save settings\n");
            return false;
        }
        { const std::string changed = SettingsChangedText();   // always computed, so the next save compares with this one
          if (notify && Ex.saveNotice != 1 && (Ex.saveNotice == 2 || (isOpen && !changed.empty()))) Notify("SAVED", (changed.empty() ? std::string("Your settings") : "Changed: " + changed).c_str()); }

        DebugLog("[menu] Settings saved\n");
        return true;
    }
    // Saving is coalesced: sliders call SaveAllSettings() on every frame while they are dragged, and every call used to rewrite the whole settings file on the render thread.
    // Now a call only marks the settings as changed; the file is written once, 350 ms after the last change (and at once when the game closes the mod or a diagnostics zip is made).
    static std::atomic<bool> settingsDirty{false}; static std::atomic<uint64_t> settingsDirtyAt{0};
    void SaveAllSettings() { settingsDirtyAt = GetTickCount64(); settingsDirty = true; }
    static void SettingsFlush(bool force) { if (!settingsDirty.load()) return; if (!force && static_cast<int64_t>(GetTickCount64() - settingsDirtyAt.load()) < 350) return; if (settingsDirty.exchange(false)) { if (!SaveSettings(true)) { settingsDirtyAt = GetTickCount64() + 2000; settingsDirty = true; } } }   // a failed write (file locked by a scanner) is tried again in a couple of seconds
    void FlushSettings() { if (kv::userSettings && settingsDirty.exchange(false)) { if (!SaveSettings(false)) { settingsDirtyAt = GetTickCount64() + 2000; settingsDirty = true; } } }   // no toast: may run on another thread
    // Menu size presets (Extra small .. Huge). The same choice is in the bar at the top of the overlay and in VOICE CHAT > Latency & Diagnostics > APPEARANCE (one setting, two places).
    struct SizePreset { int percent; const char* label; };
    static constexpr SizePreset kMenuSizes[] = { {65, "Extra small"}, {80, "Small"}, {100, "Medium (default)"}, {125, "Large"}, {150, "Extra large"}, {175, "Huge"} };
    static constexpr int kMenuSizeCount = static_cast<int>(sizeof(kMenuSizes) / sizeof(kMenuSizes[0]));
    static int SnapMenuSize(int v) {   // older free-form values snap to the nearest preset
        int best = 0; for (int i = 1; i < kMenuSizeCount; ++i) if (std::abs(kMenuSizes[i].percent - v) < std::abs(kMenuSizes[best].percent - v)) best = i;
        return kMenuSizes[best].percent;
    }
    static std::string ShortLabel(const char* s) { std::string t = s; const size_t p = t.find(" ("); if (p != std::string::npos) t.resize(p); return t; }   // "Medium (default)" -> "Medium"
    static void MenuSizeCombo(const char* id, float width, bool shortText = false) {
        const int cur = SnapMenuSize(globals::menuScalePercent); const char* label = kMenuSizes[2].label; for (const auto& s : kMenuSizes) if (s.percent == cur) label = s.label;
        if (width > 0) ImGui::SetNextItemWidth(width);
        if (ImGui::BeginCombo(id, shortText ? ShortLabel(label).c_str() : label)) {
            for (const auto& s : kMenuSizes) if (ImGui::Selectable(s.label, s.percent == cur)) { globals::menuScalePercent = s.percent; SaveAllSettings(); }
            ImGui::EndCombo();
        }
    }
    static void MenuThemeCombo(const char* id, float width, bool shortText = false) {
        if (width > 0) ImGui::SetNextItemWidth(width);
        if (ImGui::BeginCombo(id, shortText ? ShortLabel(Theme().name).c_str() : Theme().name)) {
            for (int i = 0; i < kThemeCount; ++i) if (ImGui::Selectable(kThemes[i].name, globals::uiTheme == i)) { globals::uiTheme = i; SaveAllSettings(); }
            ImGui::EndCombo();
        }
    }
    static void SetMicrophoneMuted(bool muted) {
        VoiceChat::microphoneMuted = muted;
        SaveAllSettings();
        std::erase_if(notifications, [](const auto& item) { return item.microphone >= 0; });
        Notify("MICROPHONE", muted ? "Microphone muted" : "Microphone enabled", 3, {}, false, muted ? 1 : 0);
    }

    // Загрузка настроек
    void LoadSettings() {
        VoiceChat::voiceEnabled = getValue("VoiceChat", "enabled", "true") == "true";
        VoiceChat::microphoneMuted = getValue("VoiceChat", "microphone_muted", "false") == "true";
        VoiceChat::voiceDebugLog = getValue("VoiceChat", "debug_log", "false") == "true";
        VoiceChat::researchScanEnabled = getValue("VoiceChat", "pre_accept_check", "true") != "false";
        VoiceChat::microphoneTest = false;
        int avatarDistance = static_cast<int>(VoiceChat::LoungeAvatarMaxDistance);
        VoiceChat::ParseLoungeAvatarDistance(getValue("VoiceChat", "lounge_avatar_distance", "2000"), avatarDistance);
        VoiceChat::loungeAvatarDistance = avatarDistance;
        try {
            const int startDelay = std::stoi(getValue("VoiceChat", "jitter_start_delay_ms_v2", "40"));
            globals::jitterStartDelayMs = (startDelay == 20 || startDelay == 30 || startDelay == 40 || startDelay == 60) ? startDelay : 40;
        } catch (...) { globals::jitterStartDelayMs = 40; }
        try {
            const int staleMs = std::stoi(getValue("VoiceChat", "jitter_stale_timeout_ms_v2", "200"));
            globals::jitterStaleTimeoutMs = (staleMs == 120 || staleMs == 160 || staleMs == 200 || staleMs == 300) ? staleMs : 200;
        } catch (...) { globals::jitterStaleTimeoutMs = 200; }
        try {
            const int pollMs = std::stoi(getValue("VoiceChat", "identity_poll_interval_ms", "50"));
            globals::identityPollIntervalMs = (pollMs == 25 || pollMs == 50 || pollMs == 100 || pollMs == 250) ? pollMs : 50;
        } catch (...) { globals::identityPollIntervalMs = 50; }
        try {
            VoiceChat::microphoneGain = std::clamp(std::stoi(getValue("VoiceChat", "microphone_gain", "100")), 0, 400);
        } catch (...) { VoiceChat::microphoneGain = 100; }
        {
            std::lock_guard lock(VoiceChat::voiceMutex);
            VoiceChat::preferredMicrophone = getValue("VoiceChat", "microphone_name", "");
            if (!VoiceChat::microphones.empty()) VoiceChat::ResolveMicrophone();
            VoiceChat::preferredOutput = getValue("VoiceChat", "speaker_name", "");
            if (!VoiceChat::outputs.empty()) VoiceChat::ResolveOutput();
        }
        const auto fxValue = [&](const char* key, int fallback, int low, int high) {
            try { return std::clamp(std::stoi(getValue("VoiceChat", key, std::to_string(fallback))), low, high); }
            catch (...) { return fallback; }
        };
        globals::openMenuKey = IsUsableMenuKey(fxValue("menu_key", VK_F1, 0, 2047)) ? fxValue("menu_key", VK_F1, 0, 2047) : VK_F1;
        VoiceChat::micPitch = fxValue("pitch", 0, -100, 100);
        VoiceChat::micAutoGain = fxValue("auto_gain", 0, 0, VoiceChat::fx::kAutoGainLevels - 1);
        VoiceChat::micOpponentAutoGain = fxValue("opponent_auto_gain", 0, 0, VoiceChat::fx::kAutoGainLevels - 1);
        globals::matchupIconEnabled = getValue("VoiceChat", "matchup_icon", "true") != "false";
        globals::matchupIconYPercent = fxValue("matchup_icon_y_percent_v2", 6, 5, 90);
        globals::overlayScalePercent = fxValue("overlay_scale_percent", 100, 10, 500);
        {   // Size presets: Small 80%, Medium 100% (default), Large 125%. Older free-form values snap to the nearest preset.
            const int stored = fxValue("menu_scale_percent", 100, 10, 500);
            globals::menuScalePercent = SnapMenuSize(stored);
        }
        globals::menuTransparencyPercent = fxValue("menu_transparency_percent_v2", 10, 0, 100);
        globals::notifyTransparencyPercent = fxValue("notify_transparency_percent", 0, 0, 100);
        {
            const std::string utf8 = getValue("VoiceChat", "debug_log_dir", "");
            std::wstring wide(static_cast<size_t>(MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), static_cast<int>(utf8.size()), nullptr, 0)), L'\0');
            if (!wide.empty()) MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), static_cast<int>(utf8.size()), wide.data(), static_cast<int>(wide.size()));
            std::lock_guard lock(VoiceChat::debugLogDirMutex);
            if (VoiceChat::debugLogDir != wide) { VoiceChat::debugLogDir = wide; ++VoiceChat::debugLogDirGen; }
        }
        globals::uiTheme = fxValue("ui_theme_v2", 0, 0, kThemeCount - 1);
        globals::previewSide = fxValue("preview_side", 0, 0, 1);
        globals::swapTileSides = getValue("VoiceChat", "swap_tile_sides_v3", "false") == "true";
        globals::sideDetect = std::clamp(fxValue("side_detect", 0, 0, 2), 0, 2);
        VoiceChat::micGate = fxValue("mic_gate", 0, 0, VoiceChat::fx::kGateLevels - 1);
        VoiceChat::micLowCut = fxValue("mic_low_cut", 0, 0, VoiceChat::fx::kLowCutLevels - 1);
        VoiceChat::micLimiter = getValue("VoiceChat", "mic_limiter", "false") == "true";
        VoiceChat::micTone = fxValue("mic_tone", 0, 0, VoiceChat::fx::kMicToneLevels - 1);
        VoiceChat::micLoudGuard = fxValue("mic_loud_guard", 0, 0, VoiceChat::fx::kLoudGuardLevels - 1);
        VoiceChat::rxEq = fxValue("rx_eq", 0, 0, VoiceChat::fx::kRxEqLevels - 1);
        VoiceChat::rxLimiter = getValue("VoiceChat", "rx_limiter", "false") == "true";
        VoiceChat::pttEnabled = getValue("VoiceChat", "ptt_enabled", "false") == "true";
        VoiceChat::pttHoldMs = fxValue("ptt_hold_ms", 250, 0, 1000);
        globals::notifyVoice = getValue("VoiceChat", "notify_voice", "true") != "false";
        VoiceChat::deviceCheckMs = fxValue("device_check_ms", 3000, 1000, 60000);
        globals::notifyCorner = fxValue("notify_corner", 0, 0, 3);
        globals::notifySeconds = fxValue("notify_seconds", 6, 2, 15);
        VoiceChat::rxPitch = fxValue("rx_pitch", 0, -100, 100);
        VoiceChat::rxEqLow = fxValue("rx_eq_low", 0, -12, 12);
        VoiceChat::rxEqMid = fxValue("rx_eq_mid", 0, -12, 12);
        VoiceChat::rxEqHigh = fxValue("rx_eq_high", 0, -12, 12);
        VoiceChat::rxNoise = fxValue("rx_noise", 0, 0, VoiceChat::fx::kNoiseLevels - 1);
        VoiceChat::rxPreset = fxValue("rx_preset", 0, 0, VoiceChat::fx::kPresetCount - 1);
        VoiceChat::rxEffect = fxValue("rx_effect", 0, 0, static_cast<int>(VoiceChat::fx::EffCount) - 1);
        VoiceChat::rxEffectMix = fxValue("rx_effect_mix", 100, 0, 100);
        globals::matchupIconXPercent = fxValue("matchup_icon_x_percent", 50, 0, 100);
        globals::earlyIconXPercent = fxValue("early_icon_x_percent", 50, 0, 100);
        globals::earlyIconYPercent = fxValue("early_icon_y_percent", 6, 5, 90);
        for (int i = 0; i < 3; ++i) {
            voiceSlots[i] = getValue("VoiceChat", "voice_slot_" + std::to_string(i + 1), "");
            diagSlots[i] = getValue("VoiceChat", "diag_slot_" + std::to_string(i + 1), "");
        }
        voiceHudReference.x = static_cast<float>(fxValue("tile_x", 16, 0, 960));
        voiceHudReference.y = static_cast<float>(fxValue("tile_y", 162, 0, 1080));
        {   // an older settings file holds these two as empty text: an empty address means "use the built-in one" (a saved, non-empty address still wins)
            static const std::string defCheck = globals::updateCheckUrl, defPage = globals::updatePageUrl;
            std::string c = getValue("VoiceChat", "update_check_url", ""), p = getValue("VoiceChat", "update_page_url", "");
            globals::updateCheckUrl = c.empty() ? defCheck : c;
            globals::updatePageUrl = p.empty() ? defPage : p;
        }
        VoiceChat::micEqLow = fxValue("eq_low", 0, -12, 12);
        VoiceChat::micEqMid = fxValue("eq_mid", 0, -12, 12);
        VoiceChat::micEqHigh = fxValue("eq_high", 0, -12, 12);
        VoiceChat::micNoiseReduction = fxValue("noise_reduction", 0, 0, VoiceChat::fx::kNoiseLevels - 1);
        VoiceChat::micVoicePreset = fxValue("voice_preset", 0, 0, VoiceChat::fx::kPresetCount - 1);
        VoiceChat::micEffect = fxValue("voice_effect", 0, 0, VoiceChat::fx::EffCount - 1);
        VoiceChat::micEffectMix = fxValue("voice_effect_mix", 100, 0, 100);
        try {
            const int key = std::stoi(getValue("VoiceChat", "microphone_hotkey", "0"));
            VoiceChat::microphoneHotkey = key >= 8 && key <= hk::kMax && hk::Vk(key) >= 8 && hk::Vk(key) <= 254 && !hk::IsModifierVk(hk::Vk(key)) && !hk::Forbidden(key) && key != globals::openMenuKey && hk::Vk(key) != VK_F11 ? key : 0;
        } catch (...) { VoiceChat::microphoneHotkey = 0; }
        frameAdvantageHints.enabled = getValue("FrameAdvantageHints", "enabled", defaultFrameAdvantageHints.enabled ? "true" : "false") == "true";
        { const auto iv = [&](const char* k, int lo, int hi) { int v = 0; try { v = std::stoi(getValue("FrameAdvantageHints", k, "0")); } catch (...) {} return std::clamp(v, lo, hi); };
          { const auto bv = [&](const char* k, bool def) { return getValue("FrameAdvantageHints", k, def ? "true" : "false") == "true"; };
            const auto id = [&](const char* k, int def, int lo, int hi) { int v = def; try { v = std::stoi(getValue("FrameAdvantageHints", k, std::to_string(def))); } catch (...) {} return std::clamp(v, lo, hi); };
            auto& q = frameAdvantageHints; q.frontFly = bv("frontFly", true); q.frontThrow = bv("frontThrow", true); q.frontBox = bv("frontBox", true); q.ringShape = id("ringShape", 0, 0, 11); q.ringShape2 = id("ringShape2", 0, 0, 11);
          }
          hitfx::LoadFrom([&](const std::string& k, const std::string& d) { return getValue("HitEffects", k, d); });
          vfx::LoadFrom([&](const std::string& k, const std::string& d) { return getValue("HitEffects", k, d); });   // the hit effects chapter (its own section)
          frameAdvantageHints.when = iv("when", 0, 2); frameAdvantageHints.numOffX = iv("numOffX", -400, 400); frameAdvantageHints.numOffY = iv("numOffY", -400, 400);
          frameAdvantageHints.numFx = iv("numFx", 0, 14); frameAdvantageHints.ringFx = iv("ringFx", 0, 10); frameAdvantageHints.numFx2 = iv("numFx2", 0, 14); frameAdvantageHints.ringFx2 = iv("ringFx2", 0, 10);
          { int v = 100; try { v = std::stoi(getValue("FrameAdvantageHints", "fxStrength2", "100")); } catch (...) {} frameAdvantageHints.fxStrength2 = std::clamp(v, 10, 300); }
          { int v = 100; try { v = std::stoi(getValue("FrameAdvantageHints", "fxStrength", "100")); } catch (...) {} frameAdvantageHints.fxStrength = std::clamp(v, 10, 300); }
          const auto ivd = [&](const char* k, int def, int lo, int hi) { int v = def; try { v = std::stoi(getValue("FrameAdvantageHints", k, std::to_string(def))); } catch (...) {} return std::clamp(v, lo, hi); };
          frameAdvantageHints.throwSize = ivd("throwSize", 100, 40, 300); frameAdvantageHints.throwOffX = ivd("throwOffX", 0, -50, 50); frameAdvantageHints.throwOffY = ivd("throwOffY", 0, -50, 50);
          frameAdvantageHints.throwOpacity = ivd("throwOpacity", 100, 5, 100); frameAdvantageHints.throwBg = ivd("throwBg", 88, 0, 100); }
        frameAdvantageHints.throwTimeline = getValue("FrameAdvantageHints", "throwTimeline", "true") == "true";
        const auto throwSetting = [&](const char* key, float fallback, float low, float high) {
            try {
                const float value = std::stof(getValue("FrameAdvantageHints", key, std::to_string(fallback)));
                return std::isfinite(value) ? std::clamp(value, low, high) : fallback;
            } catch (...) { return fallback; }
        };
        frameAdvantageHints.throwCardStyle = static_cast<int>(throwSetting("throwCardStyle", static_cast<float>(defaultFrameAdvantageHints.throwCardStyle), 0, 2));
        frameAdvantageHints.throwCardDuration = throwSetting("throwCardDuration", 5, 1, 15);
        frameAdvantageHints.throwCardFade = throwSetting("throwCardFade", 1, 0, 3);
        frameAdvantageHints.startPositionMode = getValue("FrameAdvantageHints", "startPositionMode",
            std::to_string(defaultFrameAdvantageHints.startPositionMode)) == "0" ? 0 : 1;
        frameAdvantageHints.lockToWorld = getValue("FrameAdvantageHints", "lockToWorld",
            defaultFrameAdvantageHints.lockToWorld ? "true" : "false") == "true";
        frameAdvantageHints.fontSize = std::stof(getValue("FrameAdvantageHints", "fontSize", std::to_string(DefaultFontSize())));
        frameAdvantageHints.fontShadow = getValue("FrameAdvantageHints", "fontShadow", defaultFrameAdvantageHints.fontShadow ? "true" : "false") == "true";
        frameAdvantageHints.outlineThickness = throwSetting("outlineThickness", defaultFrameAdvantageHints.outlineThickness, 0, 12);
        frameAdvantageHints.outlineColor[0] = throwSetting("outlineColor_r", defaultFrameAdvantageHints.outlineColor[0], 0, 1);
        frameAdvantageHints.outlineColor[1] = throwSetting("outlineColor_g", defaultFrameAdvantageHints.outlineColor[1], 0, 1);
        frameAdvantageHints.outlineColor[2] = throwSetting("outlineColor_b", defaultFrameAdvantageHints.outlineColor[2], 0, 1);
        frameAdvantageHints.flySpeed = std::stof(getValue("FrameAdvantageHints", "flySpeed", std::to_string(defaultFrameAdvantageHints.flySpeed)));
        frameAdvantageHints.fadeSpeed = std::stof(getValue("FrameAdvantageHints", "fadeSpeed", std::to_string(defaultFrameAdvantageHints.fadeSpeed)));
        {
            auto& h = frameAdvantageHints;
            const auto flag = [&](const char* k, bool d) { return getValue("FrameAdvantageHints", k, d ? "true" : "false") == "true"; };
            h.master = flag("master", true);
            h.boldness = throwSetting("boldness", defaultFrameAdvantageHints.boldness, 0, 3);
            h.holdSeconds = throwSetting("holdSeconds", defaultFrameAdvantageHints.holdSeconds, 0, 10);
            h.fadeSeconds = throwSetting("fadeSeconds", defaultFrameAdvantageHints.fadeSeconds, 0.05f, 10);
            h.legacyFade = flag("legacyFade", false);
            h.centre = flag("centre", false);
            h.cx = throwSetting("cx", 0.5f, 0.05f, 0.95f); h.cy = throwSetting("cy", 0.17f, 0.02f, 0.95f);
            h.cscale = throwSetting("cscale", 1.0f, 0.3f, 4.0f); h.cHold = throwSetting("cHold", 5.0f, 0.5f, 20.0f);
            h.cBoxMode = static_cast<int>(throwSetting("cBoxMode", flag("cKeep", false) ? 1.0f : 0.0f, 0, 2)); h.cDetailMode = static_cast<int>(throwSetting("cDetailMode", 0, 0, 1)); h.cDetail = flag("cDetail", false); h.cDrag = true;
            h.cFont = static_cast<int>(throwSetting("cFont", 0, 0, 4)); h.cTag = static_cast<int>(throwSetting("cTag", 0, 0, 2)); h.cBg = throwSetting("cBg", 0.92f, 0.1f, 1.0f);
            const char* ax[3] = { "r", "g", "b" };
            for (int i = 0; i < 3; ++i) {
                h.cFill[i] = throwSetting((std::string("cFill_") + ax[i]).c_str(), defaultFrameAdvantageHints.cFill[i], 0, 1);
                h.cLabelFill[i] = throwSetting((std::string("cLabelFill_") + ax[i]).c_str(), defaultFrameAdvantageHints.cLabelFill[i], 0, 1);
                h.cText[i] = throwSetting((std::string("cText_") + ax[i]).c_str(), defaultFrameAdvantageHints.cText[i], 0, 1);
            }
            h.cSame = flag("cSame", true); h.cFromStart = flag("cFromStart", true); h.cCols = static_cast<int>(throwSetting("cCols", 63, 0, 63)); h.onlyWithOpp = flag("onlyWithOpp", true); h.allowOpp = flag("allowOpp", false); if (globals::fdMutual) h.onlyWithOpp = true;   // fixed in the Mutual package, whatever the file says
            if (getValue("FrameAdvantageHints", "cSame", "") == "") {   // first start of v0.68_201: the middle numbers take the new smaller size and colours (hover colours, dark boxes)
                const FrameAdvantageHints d{}; h.cscale = d.cscale; h.cBg = d.cBg; for (int i = 0; i < 3; ++i) { h.cFill[i] = d.cFill[i]; h.cLabelFill[i] = d.cLabelFill[i]; h.cText[i] = d.cText[i]; }
            }
            if (getValue("FrameAdvantageHints", "look", "-1") == "-1") ApplyLook(0);   // first start of this version: the bolder, longer-lasting look
            else h.look = static_cast<int>(throwSetting("look", 0, 0, 5));
        }

        // Загружаем цвета
        frameAdvantageHints.color0[0] = std::stof(getValue("FrameAdvantageHints", "color0_r", std::to_string(defaultFrameAdvantageHints.color0[0])));
        frameAdvantageHints.color0[1] = std::stof(getValue("FrameAdvantageHints", "color0_g", std::to_string(defaultFrameAdvantageHints.color0[1])));
        frameAdvantageHints.color0[2] = std::stof(getValue("FrameAdvantageHints", "color0_b", std::to_string(defaultFrameAdvantageHints.color0[2])));

        frameAdvantageHints.colorLargePlus[0] = std::stof(getValue("FrameAdvantageHints", "colorLargePlus_r", std::to_string(defaultFrameAdvantageHints.colorLargePlus[0])));
        frameAdvantageHints.colorLargePlus[1] = std::stof(getValue("FrameAdvantageHints", "colorLargePlus_g", std::to_string(defaultFrameAdvantageHints.colorLargePlus[1])));
        frameAdvantageHints.colorLargePlus[2] = std::stof(getValue("FrameAdvantageHints", "colorLargePlus_b", std::to_string(defaultFrameAdvantageHints.colorLargePlus[2])));

        frameAdvantageHints.colorMediumPlus[0] = std::stof(getValue("FrameAdvantageHints", "colorMedimPlus_r", std::to_string(defaultFrameAdvantageHints.colorMediumPlus[0])));
        frameAdvantageHints.colorMediumPlus[1] = std::stof(getValue("FrameAdvantageHints", "colorMedimPlus_g", std::to_string(defaultFrameAdvantageHints.colorMediumPlus[1])));
        frameAdvantageHints.colorMediumPlus[2] = std::stof(getValue("FrameAdvantageHints", "colorMedimPlus_b", std::to_string(defaultFrameAdvantageHints.colorMediumPlus[2])));

        frameAdvantageHints.colorSmallPlus[0] = std::stof(getValue("FrameAdvantageHints", "colorSmallPlus_r", std::to_string(defaultFrameAdvantageHints.colorSmallPlus[0])));
        frameAdvantageHints.colorSmallPlus[1] = std::stof(getValue("FrameAdvantageHints", "colorSmallPlus_g", std::to_string(defaultFrameAdvantageHints.colorSmallPlus[1])));
        frameAdvantageHints.colorSmallPlus[2] = std::stof(getValue("FrameAdvantageHints", "colorSmallPlus_b", std::to_string(defaultFrameAdvantageHints.colorSmallPlus[2])));

        frameAdvantageHints.colorLargeMinus[0] = std::stof(getValue("FrameAdvantageHints", "colorLargeMinus_r", std::to_string(defaultFrameAdvantageHints.colorLargeMinus[0])));
        frameAdvantageHints.colorLargeMinus[1] = std::stof(getValue("FrameAdvantageHints", "colorLargeMinus_g", std::to_string(defaultFrameAdvantageHints.colorLargeMinus[1])));
        frameAdvantageHints.colorLargeMinus[2] = std::stof(getValue("FrameAdvantageHints", "colorLargeMinus_b", std::to_string(defaultFrameAdvantageHints.colorLargeMinus[2])));

        frameAdvantageHints.colorMediumMinus[0] = std::stof(getValue("FrameAdvantageHints", "colorMediumMinus_r", std::to_string(defaultFrameAdvantageHints.colorMediumMinus[0])));
        frameAdvantageHints.colorMediumMinus[1] = std::stof(getValue("FrameAdvantageHints", "colorMediumMinus_g", std::to_string(defaultFrameAdvantageHints.colorMediumMinus[1])));
        frameAdvantageHints.colorMediumMinus[2] = std::stof(getValue("FrameAdvantageHints", "colorMediumMinus_b", std::to_string(defaultFrameAdvantageHints.colorMediumMinus[2])));

        frameAdvantageHints.colorSmallMinus[0] = std::stof(getValue("FrameAdvantageHints", "colorSmallMinus_r", std::to_string(defaultFrameAdvantageHints.colorSmallMinus[0])));
        frameAdvantageHints.colorSmallMinus[1] = std::stof(getValue("FrameAdvantageHints", "colorSmallMinus_g", std::to_string(defaultFrameAdvantageHints.colorSmallMinus[1])));
        frameAdvantageHints.colorSmallMinus[2] = std::stof(getValue("FrameAdvantageHints", "colorSmallMinus_b", std::to_string(defaultFrameAdvantageHints.colorSmallMinus[2])));

        frameAdvantageHints.debugInfo = getValue("FrameAdvantageHints", "debugInfo", defaultFrameAdvantageHints.debugInfo ? "true" : "false") == "true";

        auto& ring = frameAdvantageHints.hitRing;
        const auto& ringDefaults = defaultFrameAdvantageHints.hitRing;
        ring.enabled = getValue("HitRings", "enabled", ringDefaults.enabled ? "true" : "false") == "true";
        auto readRingFloat = [&](const std::string& key, float fallback, float low, float high) {
            try {
                const float value = std::stof(getValue("HitRings", key, std::to_string(fallback)));
                return std::isfinite(value) ? std::clamp(value, low, high) : fallback;
            }
            catch (const std::exception&) { return fallback; }
        };
        ring.thickness = readRingFloat("thickness", ringDefaults.thickness, 1.0f, 12.0f);
        const char* channels[] = { "r", "g", "b" };
        for (int i = 0; i < 5; ++i) for (int c = 0; c < 3; ++c) {
            ring.colors[i][c] = readRingFloat(std::string(HitRingSettings::types[i]) + "_" + channels[c],
                ringDefaults.colors[i][c], 0.0f, 1.0f);
        }

        ExtrasLoad();
        DebugLog("[menu] Settings loaded\n");
    }

    // Функция сброса настроек к дефолтным значениям
    void ResetToDefaults() {
        frameAdvantageHints = defaultFrameAdvantageHints;
        frameAdvantageHints.fontSize = DefaultFontSize();
        ApplyLook(0);

        SaveAllSettings(); // Автоматически сохраняем после сброса

        DebugLog("[menu] Settings reset to default values\n");
    }

    // Обертки для автоматического сохранения при изменениях
    void SetFrameAdvantageEnabled(bool value) {
        if (frameAdvantageHints.enabled != value) {
            frameAdvantageHints.enabled = value;
            SaveAllSettings();
        }
    }

    void SetFrameAdvantageFontSize(float value) {
        if (frameAdvantageHints.fontSize != value) {
            frameAdvantageHints.fontSize = value;
            SaveAllSettings();
        }
    }

    void SetFrameAdvantageFontShadow(bool value) {
        if (frameAdvantageHints.fontShadow != value) {
            frameAdvantageHints.fontShadow = value;
            SaveAllSettings();
        }
    }

    void SetFrameAdvantageFlySpeed(float value) {
        if (frameAdvantageHints.flySpeed != value) {
            frameAdvantageHints.flySpeed = value;
            SaveAllSettings();
        }
    }

    void SetFrameAdvantageFadeSpeed(float value) {
        if (frameAdvantageHints.fadeSpeed != value) {
            frameAdvantageHints.fadeSpeed = value;
            SaveAllSettings();
        }
    }

    void SetColor(float oldColor[3], const float newColor[3]) {
        if (oldColor[0] != newColor[0] || oldColor[1] != newColor[1] || oldColor[2] != newColor[2]) {
            oldColor[0] = newColor[0];
            oldColor[1] = newColor[1];
            oldColor[2] = newColor[2];
            SaveAllSettings();
        }
    }

    static std::string HotkeyName(int key) {   // "F7", or with modifiers "Ctrl + Alt + F7"
        if (!key) return "Not assigned";
        std::string pre; if (key & hk::kCtrl) pre += "Ctrl + "; if (key & hk::kAlt) pre += "Alt + "; if (key & hk::kShift) pre += "Shift + ";
        key = hk::Vk(key);
        wchar_t wide[64]{}; char text[256]{};
        UINT scan = MapVirtualKeyW(key, MAPVK_VK_TO_VSC);
        if (key == VK_LEFT || key == VK_RIGHT || key == VK_UP || key == VK_DOWN || key == VK_INSERT || key == VK_DELETE || key == VK_HOME || key == VK_END || key == VK_PRIOR || key == VK_NEXT || key == VK_DIVIDE || key == VK_NUMLOCK) scan |= 0x100;
        if (GetKeyNameTextW(static_cast<LONG>(scan << 16), wide, 64)) {
            WideCharToMultiByte(CP_UTF8, 0, wide, -1, text, sizeof(text), nullptr, nullptr);
            return pre + text;
        }
        return pre + "Key " + std::to_string(key);
    }
    static void PollMicrophoneKey(const ImGuiIO& io) {
        static std::array<bool, 256> previous{};
        DWORD process = 0;
        GetWindowThreadProcessId(GetForegroundWindow(), &process);
        const bool focused = process == GetCurrentProcessId();
        for (int key = 8; key < 255; ++key) {
            const bool down = (GetAsyncKeyState(key) & 0x8000) != 0;
            const bool pressed = down && !previous[key];
            previous[key] = down;
            if (!pressed || !focused) continue;
            if (bindingMicrophoneKey && isOpen) {
                if (key == VK_ESCAPE) { bindingMicrophoneKey = false; continue; }
                if (key == VK_F11 || key == VK_SHIFT || key == VK_CONTROL || key == VK_MENU ||
                    (key >= VK_LSHIFT && key <= VK_RMENU) || key == VK_LWIN || key == VK_RWIN) continue;
                if (key == VK_BACK) { VoiceChat::microphoneHotkey = 0; SaveAllSettings(); }
                else if (!hk::Forbidden(key | hk::HeldMods())) RequestAssignKey(10, key | hk::HeldMods());   // asks first when the key is already used (Ctrl / Alt / Shift held now become part of the hotkey)
                bindingMicrophoneKey = false;
            } else if (bindingMenuKey && isOpen) {
                if (key == VK_ESCAPE) { bindingMenuKey = false; continue; }
                if (!IsUsableMenuKey(key)) continue;
                if (hk::Forbidden(key | hk::HeldMods())) continue;
                RequestAssignKey(0, key | hk::HeldMods());   // asks first when the key is already used by another action
                bindingMenuKey = false;
            } else if (!io.WantTextInput && !VoiceChat::pttEnabled.load() && hk::Vk(VoiceChat::microphoneHotkey.load()) == key && hk::ModsExact(VoiceChat::microphoneHotkey.load())) { // with push-to-talk the same key is held to talk instead of toggling mute
                SetMicrophoneMuted(!VoiceChat::microphoneMuted.load());
            }
        }
        if (!isOpen || !focused) { bindingMicrophoneKey = false; bindingMenuKey = false; }
    }
    static bool ProfileIconButton(const char* id, bool copy, float scale) {
        const bool clicked = ImGui::Button(id, ImVec2(30 * scale, 28 * scale));
        const ImVec2 at = ImGui::GetItemRectMin();
        auto* draw = ImGui::GetWindowDrawList();
        const auto p = [&](float x, float y) { return ImVec2(at.x + x * scale, at.y + y * scale); };
        const auto color = ImGui::GetColorU32(ImGuiCol_Text);
        draw->AddRect(p(7, 10), p(19, 22), color, 1, 0, scale);
        if (copy) draw->AddRect(p(11, 6), p(23, 18), color, 1, 0, scale);
        else {
            draw->AddLine(p(13, 16), p(23, 6), color, 2 * scale);
            draw->AddLine(p(16, 6), p(23, 6), color, 2 * scale);
            draw->AddLine(p(23, 6), p(23, 13), color, 2 * scale);
        }
        if (ImGui::IsItemHovered()) TipShow("%s", copy ? "Copy profile link" : "Open Steam profile in overlay");
        return clicked;
    }
    // Red warning triangle: the voice reached full scale (clipping / distortion).
    static void DrawClipWarning(ImDrawList* draw, ImVec2 at, float size, ImFont* font) {
        if (!font) font = ImGui::GetFont();
        const float s = size / 42.0f, r = 9 * s;
        const ImVec2 c(at.x + r, at.y + r);
        draw->AddTriangleFilled(ImVec2(c.x, c.y - r), ImVec2(c.x - r, c.y + r * 0.8f), ImVec2(c.x + r, c.y + r * 0.8f), IM_COL32(235, 35, 45, 255));
        draw->AddText(font, 12 * s, ImVec2(c.x - 2.5f * s, c.y - 4 * s), IM_COL32(255, 255, 255, 255), "!");
    }
    struct VoiceBadges { bool flagsKnown = false, mutedYou = false, disabled = false, micMuted = false, chatOn = false; int chatState = 0; int camState = 0; };   // chatState: 0 no text chat (no Pro build), 1 on, 2 turned off
    // What the other side tells us about its voice state (new clients only). For yourself it is read locally.
    static VoiceBadges BadgesFor(bool self, const VoiceChat::PeerView& p, uint64_t now) {
        VoiceBadges b;
        if (self) {
            b.flagsKnown = true; b.disabled = !VoiceChat::voiceEnabled; b.micMuted = VoiceChat::microphoneMuted || VoiceChat::microphoneTest;
            b.chatState = VoiceChat::ChatAdvertised() ? 1 : 2; b.camState = VoiceChat::camMaster.load() ? 1 : 2;
            return b;
        }
        if (p.flags >= 0 && p.flagsAt && now >= p.flagsAt && now - p.flagsAt < 2500) {
            b.flagsKnown = true; b.mutedYou = (p.flags & 1) != 0; b.disabled = (p.flags & 2) != 0; b.micMuted = (p.flags & 4) != 0; b.chatOn = (p.flags & 8) != 0; b.chatState = b.chatOn ? 1 : 2; b.camState = (p.flags & 16) ? 1 : 2;
        }
        return b;
    }
    static void DrawChatIcon(ImDrawList* draw, ImVec2 c, float s, ImU32 col, bool slash) {   // speech bubble
        const ImVec2 a(c.x - 0.38f * s, c.y - 0.28f * s), b(c.x + 0.38f * s, c.y + 0.16f * s);
        draw->AddRect(a, b, col, 0.10f * s, 0, 0.07f * s);
        draw->AddTriangleFilled(ImVec2(c.x - 0.20f * s, c.y + 0.16f * s), ImVec2(c.x - 0.04f * s, c.y + 0.16f * s), ImVec2(c.x - 0.24f * s, c.y + 0.34f * s), col);
        if (!slash) for (int i = -1; i <= 1; ++i) draw->AddCircleFilled(ImVec2(c.x + i * 0.18f * s, c.y - 0.06f * s), 0.04f * s, col);
        else draw->AddLine(ImVec2(c.x - 0.42f * s, c.y + 0.36f * s), ImVec2(c.x + 0.42f * s, c.y - 0.34f * s), col, 0.07f * s);
    }
    static void DrawCamIcon(ImDrawList* draw, ImVec2 c, float s, ImU32 col, bool slash) {   // video camera
        draw->AddRect(ImVec2(c.x - 0.40f * s, c.y - 0.20f * s), ImVec2(c.x + 0.10f * s, c.y + 0.20f * s), col, 0.08f * s, 0, 0.07f * s);
        draw->AddTriangleFilled(ImVec2(c.x + 0.14f * s, c.y), ImVec2(c.x + 0.40f * s, c.y - 0.18f * s), ImVec2(c.x + 0.40f * s, c.y + 0.18f * s), col);
        draw->AddCircleFilled(ImVec2(c.x - 0.15f * s, c.y), 0.06f * s, col);
        if (slash) draw->AddLine(ImVec2(c.x - 0.42f * s, c.y + 0.34f * s), ImVec2(c.x + 0.42f * s, c.y - 0.34f * s), col, 0.07f * s);
    }
    static void DrawFdIcon(ImDrawList* draw, ImVec2 c, float s, ImU32 col, bool slash) {   // frame data: a small box with a plus and a minus
        draw->AddRect(ImVec2(c.x - 0.38f * s, c.y - 0.24f * s), ImVec2(c.x + 0.38f * s, c.y + 0.24f * s), col, 0.08f * s, 0, 0.07f * s);
        draw->AddLine(ImVec2(c.x - 0.26f * s, c.y), ImVec2(c.x - 0.06f * s, c.y), col, 0.07f * s); draw->AddLine(ImVec2(c.x - 0.16f * s, c.y - 0.10f * s), ImVec2(c.x - 0.16f * s, c.y + 0.10f * s), col, 0.07f * s);
        draw->AddLine(ImVec2(c.x + 0.08f * s, c.y), ImVec2(c.x + 0.28f * s, c.y), col, 0.07f * s);
        if (slash) draw->AddLine(ImVec2(c.x - 0.42f * s, c.y + 0.34f * s), ImVec2(c.x + 0.42f * s, c.y - 0.34f * s), col, 0.07f * s);
    }
    static void DrawSpeakerIcon(ImDrawList* draw, ImVec2 c, float s, ImU32 col, bool slash) {
        draw->AddRectFilled(ImVec2(c.x - 0.36f * s, c.y - 0.14f * s), ImVec2(c.x - 0.18f * s, c.y + 0.14f * s), col);
        draw->AddTriangleFilled(ImVec2(c.x - 0.18f * s, c.y - 0.14f * s), ImVec2(c.x + 0.10f * s, c.y - 0.36f * s), ImVec2(c.x + 0.10f * s, c.y + 0.36f * s), col);
        draw->AddTriangleFilled(ImVec2(c.x - 0.18f * s, c.y + 0.14f * s), ImVec2(c.x - 0.18f * s, c.y - 0.14f * s), ImVec2(c.x + 0.10f * s, c.y + 0.36f * s), col);
        if (!slash) {
            draw->PathArcTo(ImVec2(c.x + 0.10f * s, c.y), 0.18f * s, -0.9f, 0.9f);
            draw->PathStroke(col, 0, 0.06f * s);
            draw->PathArcTo(ImVec2(c.x + 0.10f * s, c.y), 0.32f * s, -0.9f, 0.9f);
            draw->PathStroke(col, 0, 0.06f * s);
        } else draw->AddLine(ImVec2(c.x - 0.38f * s, c.y + 0.40f * s), ImVec2(c.x + 0.38f * s, c.y - 0.40f * s), col, 0.08f * s);
    }
    static void DrawDisabledIcon(ImDrawList* draw, ImVec2 c, float s, ImU32 col) {
        draw->AddCircle(c, 0.34f * s, col, 24, 0.07f * s);
        draw->AddLine(ImVec2(c.x - 0.24f * s, c.y + 0.24f * s), ImVec2(c.x + 0.24f * s, c.y - 0.24f * s), col, 0.08f * s);
    }
    static void DrawMicIcon(ImDrawList* draw, ImVec2 c, float s, ImU32 col, bool slash);
    static void DrawVoiceTile(ImDrawList* draw, ImVec2 at, float size, ImFont* font,
        const VoiceChat::PeerView& peer, bool known, bool muted, bool blocked, bool speaking, bool clipping = false,
        VoiceBadges badges = {}) {
        const float scale = size / 42.0f;
        if (speaking) for (int glow = 4; glow >= 1; --glow)
            draw->AddRect(ImVec2(at.x - glow * scale, at.y - glow * scale),
                ImVec2(at.x + size + glow * scale, at.y + size + glow * scale),
                IM_COL32(70, 255, 130, 150 / glow), 3 * scale, 0, 2 * scale);
        DrawAvatar(draw, at, size, peer.avatar);
        if (clipping) DrawClipWarning(draw, ImVec2(at.x + size + 3 * scale, at.y), size, font);
        // Status badges along the bottom edge, right to left:
        //   unknown (?) / speaker-slash = you muted them / mic-slash = their mic muted,
        //   orange speaker-slash = they muted you, red circle-slash = they disabled voice chat.
        enum class Badge { Unknown, MicMuted, YouMutedThem, TheyMutedYou, Disabled };
        std::array<Badge, 4> list{}; size_t count = 0;
        if (badges.disabled) list[count++] = Badge::Disabled;
        if (blocked) list[count++] = Badge::YouMutedThem;
        else if (muted && !badges.disabled) list[count++] = Badge::MicMuted;
        else if (!known && !badges.flagsKnown) list[count++] = Badge::Unknown;
        if (badges.mutedYou && !badges.disabled) list[count++] = Badge::TheyMutedYou;
        if (Ex.chatPrompt) {   // text-chat status, top-right corner
            const ImVec2 cb(at.x + size - 7 * scale, at.y + 6 * scale);
            draw->AddCircleFilled(cb, 10 * scale, IM_COL32(22, 23, 30, 240));
            DrawChatIcon(draw, cb, 20 * scale * 0.95f, badges.chatState == 1 ? IM_COL32(70, 255, 130, 255) : badges.chatState == 2 ? IM_COL32(255, 170, 40, 255) : IM_COL32(150, 155, 170, 255), badges.chatState != 1);
        }
        for (size_t i = 0; i < count; ++i) {
            const ImVec2 badge(at.x + size - 7 * scale - static_cast<float>(i) * 21 * scale, at.y + size - 6 * scale);
            draw->AddCircleFilled(badge, 10 * scale, IM_COL32(22, 23, 30, 240));
            const float icon = 20 * scale;
            switch (list[i]) {
            case Badge::Unknown:
                if (!font) font = ImGui::GetFont();
                draw->AddText(font, 14 * scale, ImVec2(badge.x - 4 * scale, badge.y - 8 * scale), IM_COL32(190, 195, 205, 255), "?"); break;
            case Badge::MicMuted: DrawMicIcon(draw, badge, icon * 0.95f, IM_COL32(255, 75, 85, 255), true); break;
            case Badge::YouMutedThem: DrawSpeakerIcon(draw, badge, icon * 0.95f, IM_COL32(255, 75, 85, 255), true); break;
            case Badge::TheyMutedYou: DrawSpeakerIcon(draw, badge, icon * 0.95f, IM_COL32(255, 170, 40, 255), true); break;
            case Badge::Disabled: DrawDisabledIcon(draw, badge, icon, IM_COL32(255, 75, 85, 255)); break;
            }
        }
    }

    static void DrawMicIcon(ImDrawList* draw, ImVec2 c, float s, ImU32 col, bool slash) {
        draw->AddRectFilled(ImVec2(c.x - 0.14f * s, c.y - 0.42f * s), ImVec2(c.x + 0.14f * s, c.y + 0.08f * s), col, 0.14f * s);
        draw->PathArcTo(ImVec2(c.x, c.y + 0.05f * s), 0.26f * s, 0.0f, 3.14159265f);
        draw->PathStroke(col, 0, 0.06f * s);
        draw->AddLine(ImVec2(c.x, c.y + 0.31f * s), ImVec2(c.x, c.y + 0.45f * s), col, 0.06f * s);
        draw->AddLine(ImVec2(c.x - 0.16f * s, c.y + 0.45f * s), ImVec2(c.x + 0.16f * s, c.y + 0.45f * s), col, 0.06f * s);
        if (slash) draw->AddLine(ImVec2(c.x - 0.32f * s, c.y + 0.42f * s), ImVec2(c.x + 0.32f * s, c.y - 0.42f * s), col, 0.08f * s);
    }
    // Small box "OPPONENT CAMERA RULES" (locked / limited camera window, blurred start). It is placed in a corner or low at a side, never near the middle of the
    // screen, and never over the main prompt panel or the pop-up corner.
    static std::pair<ImVec2, ImVec2> DrawCamRulesPanel(const ImGuiIO& io, ImFont* font, const std::vector<std::string>& lines, ImVec2 avoidMin, ImVec2 avoidMax, int style,
                                                       const char* title = "Opponent camera options:", bool crossed = false, bool topRight = false, ImVec2 avoid2Min = ImVec2(0, 0), ImVec2 avoid2Max = ImVec2(0, 0)) {
        if (lines.empty() || io.DisplaySize.x <= 0 || io.DisplaySize.y <= 0) return {ImVec2(0, 0), ImVec2(0, 0)};
        if (!font) font = ImGui::GetFont();
        const float W = io.DisplaySize.x, H = io.DisplaySize.y;
        const float scale = std::clamp(H / 1080.0f, .75f, 1.5f) * OverlayScale();
        const float body = 15 * scale, head = 13 * scale, icon = 30 * scale, pad = 10 * scale, gap = 4 * scale, margin = 16 * scale;
        float textW = font->CalcTextSizeA(head, (std::numeric_limits<float>::max)(), 0.0f, title).x;
        for (const auto& l : lines) textW = (std::max)(textW, font->CalcTextSizeA(body, (std::numeric_limits<float>::max)(), 0.0f, l.c_str()).x);
        const float w = pad * 3 + icon + textW, h = pad * 2 + head + gap + static_cast<float>(lines.size()) * (body + gap);
        std::vector<ImVec2> candidates;   // corners first, then the lower part of the sides
        const bool noteRight = globals::notifyCorner % 2 == 0, noteBottom = globals::notifyCorner >= 2;
        const float noteW = (std::min)(360.0f * scale, W - 24.0f) + 24.0f * scale, noteH = 260.0f * scale;
        const ImVec2 noteMin(noteRight ? W - noteW : 0.0f, noteBottom ? H - noteH : 0.0f), noteMax(noteRight ? W : noteW, noteBottom ? H : noteH);
        const auto overlaps = [](ImVec2 a0, ImVec2 a1, ImVec2 b0, ImVec2 b1) { return a0.x < b1.x && a1.x > b0.x && a0.y < b1.y && a1.y > b0.y; };
        if (topRight) {   // top right first; if something is there, directly underneath it, then to the left of it
            const ImVec2 mins[3] = {avoidMin, avoid2Min, noteMin}, maxs[3] = {avoidMax, avoid2Max, noteMax};
            candidates.push_back({W - margin - w, margin});
            for (int i = 0; i < 3; ++i) if (maxs[i].x > mins[i].x) candidates.push_back({W - margin - w, maxs[i].y + margin * 0.5f});
            for (int i = 0; i < 3; ++i) if (maxs[i].x > mins[i].x) candidates.push_back({mins[i].x - margin * 0.5f - w, margin});
        }
        candidates.push_back({margin, H - margin - h}); candidates.push_back({W - margin - w, H - margin - h}); candidates.push_back({margin, margin}); candidates.push_back({W - margin - w, margin});
        candidates.push_back({margin, H * 0.70f - h * 0.5f}); candidates.push_back({W - margin - w, H * 0.70f - h * 0.5f});
        ImVec2 at = candidates[0];
        for (const auto& c : candidates) {
            const ImVec2 c1(c.x + w, c.y + h);
            if (c.x < 0 || c.y < 0 || c1.x > W || c1.y > H) continue;
            if (overlaps(c, c1, avoidMin, avoidMax) || overlaps(c, c1, noteMin, noteMax) || (avoid2Max.x > avoid2Min.x && overlaps(c, c1, avoid2Min, avoid2Max))) continue;
            at = c; break;
        }
        at.x = std::round(at.x); at.y = std::round(at.y);
        auto* draw = ImGui::GetForegroundDrawList();
        static const ImU32 mainCol[4] = {IM_COL32(255, 170, 40, 255), IM_COL32(255, 90, 90, 255), IM_COL32(240, 215, 70, 255), IM_COL32(150, 185, 230, 255)};
        static const ImU32 headCol[4] = {IM_COL32(255, 205, 120, 255), IM_COL32(255, 170, 170, 255), IM_COL32(250, 235, 150, 255), IM_COL32(200, 220, 245, 255)};
        const int st = std::clamp(style, 0, 3);
        const ImU32 orange = mainCol[st];
        OvBusyAdd(at, ImVec2(at.x + w, at.y + h));
        draw->AddRectFilled(at, ImVec2(at.x + w, at.y + h), IM_COL32(15, 16, 23, 225), 6 * scale);
        draw->AddRect(at, ImVec2(at.x + w, at.y + h), orange, 6 * scale, 0, 1.5f * scale);
        DrawCamIcon(draw, ImVec2(at.x + pad + icon * .5f, at.y + h * .5f), icon, orange, crossed);
        const float tx = at.x + pad * 2 + icon;
        draw->AddText(font, head, ImVec2(tx, at.y + pad), headCol[st], title);
        float y = at.y + pad + head + gap;
        for (const auto& l : lines) { draw->AddText(font, body, ImVec2(tx, y), orange, l.c_str()); y += body + gap; }
        return {at, ImVec2(at.x + w, at.y + h)};
    }
    // Online match-found screen: voice status icons for the opponent only (no profile, name or avatar).
    static void DrawMatchupMic(const ImGuiIO& io, ImFont* font) {
        const auto now = GetTickCount64();
        const auto previewUntil = VoiceChat::matchupPreviewUntil.load();
        const auto earlyPreviewUntil = VoiceChat::earlyPreviewUntil.load();
        const bool earlyPreview = now < earlyPreviewUntil;
        const bool preview = now < previewUntil && !earlyPreview;
        bool atEarly = earlyPreview;   // true: position settings of the Opponent found screen
        if (io.DisplaySize.x <= 0 || io.DisplaySize.y <= 0) return;
        if (now < VoiceChat::camRulesPreviewUntil.load()) {   // "Preview" button in the Camera tab: the rules box exactly where a real one would appear
            const float ps = std::clamp(io.DisplaySize.y / 1080.0f, .75f, 1.5f) * OverlayScale();
            const float cx = io.DisplaySize.x * std::clamp(globals::matchupIconXPercent, 0, 100) / 100.0f, top = io.DisplaySize.y * std::clamp(globals::matchupIconYPercent, 5, 90) / 100.0f;
            const int phase = std::clamp(static_cast<int>((10000 - (VoiceChat::camRulesPreviewUntil.load() - now)) / 2500), 0, 3);   // sample cases, like the other prompt previews
            const std::vector<std::string> sample = phase == 0 ? VoiceChat::CamRestrictionLines(1, 1, 0, 0) : phase == 1 ? VoiceChat::CamRestrictionLines(0, 0, 2, 0)
                : phase == 2 ? VoiceChat::CamRestrictionLines(1, 1, 2, 5) : VoiceChat::CamRestrictionLines(1, 1, 1, 5);
            DrawCamRulesPanel(io, font, sample, ImVec2(cx - 260 * ps, top), ImVec2(cx + 260 * ps, top + 215 * ps), Ex.camRulesStyle);   // the main prompt panel is assumed at its usual place
        }
        if (now < VoiceChat::camHiddenMsgPreviewUntil.load()) {   // "Preview" button for the 'my window is hidden' note: shown together with a sample rules box, to see how they sit side by side
            const float ps = std::clamp(io.DisplaySize.y / 1080.0f, .75f, 1.5f) * OverlayScale();
            const float cx = io.DisplaySize.x * std::clamp(globals::matchupIconXPercent, 0, 100) / 100.0f, top = io.DisplaySize.y * std::clamp(globals::matchupIconYPercent, 5, 90) / 100.0f;
            const ImVec2 mainMin(cx - 260 * ps, top), mainMax(cx + 260 * ps, top + 215 * ps);
            const auto r = DrawCamRulesPanel(io, font, VoiceChat::CamRestrictionLines(1, 1, 0, 0), mainMin, mainMax, Ex.camRulesStyle);
            DrawCamRulesPanel(io, font, std::vector<std::string>{"Your opponent can still see you.", "Change it: Camera tab > SHARING AND SAFETY > Who sees whose camera."}, mainMin, mainMax, Ex.camRulesStyle,
                "Your camera window is hidden:", true, true, r.first, r.second);
        }
        enum Kind { Checking, NoMod, Legacy, Rich };
        Kind kind = Checking;
        int fdOpp = -1, fdMine = 0;   // frame data on the "Opponent found" screen: 1 on, 2 off, 3 a Pro build without frame data, 4 off but they allow mine; fdMine 1 = mine is off and I allow them theirs
        int camOpp = -1, camMine = -1; bool camLine = false;   // camera lines: camOpp 0 checking, 1 on, 2 off, 3 no camera, 4 not shared, 5 no Pro build; camMine 1 they see mine, 2 they hid it
        bool legacyMuted = false, allowChat = false;   // allowChat: loading-screen chat line (not before the match is accepted)
        std::vector<std::string> warnLines;    // "my window is hidden but they can see me" (separate small box, top right if free)
        std::vector<std::string> rulesLines;   // what the opponent locked / limited / announced (drawn as a separate small box)
        uint64_t oppKey = 0;   // set only after the match was accepted: used for the 'you blocked this player' line (shown to me only)
        VoiceBadges b;
        if (earlyPreview) {
            const uint64_t earlyLeft = earlyPreviewUntil - now;   // more than 10 s left = "keep the preview on": cycle without end
            const int phase = earlyLeft > 10000 ? static_cast<int>((now / 2500) % 4) : std::clamp(static_cast<int>((10000 - earlyLeft) / 2500), 0, 3);
            kind = Rich; b.flagsKnown = true;
            if (phase == 1) b.mutedYou = true;
            else if (phase == 2) { b.mutedYou = true; b.micMuted = true; }
            else if (phase == 3) b.disabled = true;
            allowChat = true; b.chatOn = phase == 0 || phase == 2;   // the preview shows the chat line too, alternating on / off
            camLine = true; camOpp = (phase == 1 || phase == 3) ? 2 : 1;
            if (Ex.fdn.preAccept && !globals::voiceOnly && !globals::hideOnlineCombatHints) { fdOpp = phase == 0 ? 1 : phase == 1 ? 2 : phase == 2 ? 4 : 3; fdMine = phase >= 2 ? 1 : 0; }
        } else if (preview) {
            const int phase = std::clamp(static_cast<int>((12500 - (previewUntil - now)) / 2500), 0, 4);
            switch (phase) {
            case 0: kind = Rich; b.flagsKnown = true; b.chatOn = true; break;
            case 1: kind = Rich; b.flagsKnown = true; b.mutedYou = true; break;
            case 2: kind = Rich; b.flagsKnown = true; b.mutedYou = true; b.micMuted = true; break;
            case 3: kind = Rich; b.flagsKnown = true; b.disabled = true; break;
            default: kind = NoMod; break;
            }
            allowChat = true; if (phase == 2) b.chatOn = true;
            camLine = true; camOpp = phase == 0 ? 1 : phase == 1 ? 2 : phase == 2 ? 4 : phase == 3 ? 3 : 5; camMine = phase == 0 ? 1 : phase == 2 ? 2 : -1;
        } else {
            if (!Ex.statusBox) return;   // the master switch of this box (VOICE, TEXT, CAMERA > voice settings)
            VoiceChat::MatchVoicePair pair;
            VoiceChat::PeerView peer;
            {
                std::lock_guard lock(VoiceChat::presentationMutex);
                if (VoiceChat::FreshLounge(VoiceChat::loungeView, now)) return;
                pair = VoiceChat::matchVoicePair; peer = VoiceChat::peerView;
            }
            if (pair.present && now >= pair.presentAt && now - pair.presentAt <= 500 && !globals::matchupIconEnabled) return;
            if (!pair.present || now < pair.presentAt || now - pair.presentAt > 500) {
                // Before the match is accepted ("Opponent found!"): voice status only, from the early voice check.
                VoiceChat::EarlyVoiceView early;
                { std::lock_guard lock(VoiceChat::presentationMutex); early = VoiceChat::earlyVoice; }
                if (!VoiceChat::researchScanEnabled.load() || !early.active || now < early.updatedAt || now - early.updatedAt > 1500) return;
                atEarly = true;
                if (!early.heardAt) return;   // opponent has not answered (original mod / no mod): say nothing here, the loading-screen check handles it
                kind = Rich; b.flagsKnown = true;
                b.mutedYou = (early.flags & 1) != 0; b.disabled = (early.flags & 2) != 0; b.micMuted = (early.flags & 4) != 0;
                b.chatOn = (early.flags & 8) != 0; allowChat = true;   // only a status flag, same as the voice status
                if (Ex.camFoundPrompt && VoiceChat::camMaster.load()) { camLine = true; camOpp = (early.flags & 16) ? 1 : 2; }
                if (Ex.fdn.preAccept && !globals::voiceOnly && !globals::hideOnlineCombatHints) { fdOpp = (early.flags & 32) ? ((early.flags & 64) ? 1 : ((early.flags & 128) ? 4 : 2)) : 3; fdMine = (!frameAdvantageHints.master && frameAdvantageHints.allowOpp) ? 1 : 0; }   // frame data builds only   // only "has the camera feature on", never a picture
                goto show_rows;
            }
            // Hide once the fight itself has started (side known) and the match-found screen is long gone.
            if (VoiceChat::localPlayerSlot.load() >= 0 && now - pair.since > 12000) return;
            allowChat = true;
            oppKey = pair.steam ? pair.remote : pair.remoteKey;
            const bool hasMod = pair.steam && peer.steamId == pair.remote && peer.connected;
            camLine = Ex.camLoadPrompt && VoiceChat::camMaster.load();
            if (camLine) {
                const int rs = VoiceChat::camRemoteStatus.load();
                if (!hasMod) camOpp = 5;
                else if (rs >= 0) {
                    camOpp = !(rs & VoiceChat::CamStatMaster) ? 2 : !(rs & VoiceChat::CamStatLive) ? 3 : !(rs & VoiceChat::CamStatSharing) ? 4 : 1;
                    if (VoiceChat::camShare.load() && VoiceChat::camMyOn.load() && (rs & VoiceChat::CamStatMaster)) camMine = (rs & VoiceChat::CamStatWatching) ? 1 : 2;
                } else camOpp = (peer.flags >= 0 && (peer.flags & 16)) ? 0 : 2;
            }
            if (hasMod) {
                b = BadgesFor(false, peer, now);
                if (b.flagsKnown) kind = Rich;
                else { kind = Legacy; legacyMuted = VoiceChat::remoteMicState.load() == 1; }
            }
            else if (pair.steam && now - pair.since < 8000) kind = Checking;
            else kind = NoMod;
        }
        show_rows:
        struct Row { int icon; const char* text; ImU32 color; };  // icon: 0 mic, 1 mic slash, 2 speaker, 3 speaker slash, 4 disabled
        const ImU32 green = IM_COL32(70, 255, 130, 255), red = IM_COL32(255, 75, 85, 255), orange = IM_COL32(255, 170, 40, 255), grey = IM_COL32(190, 195, 205, 255);
        Row rows[14]; int count = 0;
        const bool chatLine = allowChat && (Ex.chatPrompt || preview || earlyPreview);   // the preview always shows the chat line
        if (kind == Checking) rows[count++] = {0, "CHECKING VOICE", grey};
        else if (kind == NoMod) rows[count++] = {1, camLine ? "NO VOICE, CHAT OR CAMERA MOD" : chatLine ? "NO VOICE AND CHAT MOD" : "NO VOICE MOD", red};
        else if (kind == Legacy) rows[count++] = legacyMuted ? Row{1, "OPPONENT MIC IS MUTED", red} : Row{0, "OPPONENT MIC ON", green};
        else if (b.disabled) rows[count++] = {4, "OPPONENT DISABLED VOICE CHAT", red};
        else {
            rows[count++] = b.mutedYou ? Row{3, "OPPONENT MUTED YOU", orange} : Row{2, "OPPONENT LISTENING TO YOU", green};
            rows[count++] = b.micMuted ? Row{1, "OPPONENT MIC IS MUTED", red} : Row{0, "OPPONENT MIC ON", green};
        }
        if (chatLine && (kind == Legacy || kind == Rich)) {   // text chat status under the voice status
            if (kind == Legacy) rows[count++] = {6, "NO TEXT CHAT (ORIGINAL MOD)", red};
            else rows[count++] = b.chatOn ? Row{5, "TEXT CHAT ACTIVE", green} : Row{6, "OPPONENT DISABLED TEXT CHAT", orange};
        }
        if (camLine && kind != NoMod && kind != Checking) {   // camera status (icons 7 camera, 8 camera crossed out)
            switch (camOpp) {
            case 0: rows[count++] = {7, "CHECKING CAMERA", grey}; break;
            case 1: rows[count++] = {7, "OPPONENT CAMERA ON", green}; break;
            case 2: rows[count++] = {8, "OPPONENT CAMERA OFF", grey}; break;
            case 3: rows[count++] = {8, "OPPONENT HAS NO CAMERA", orange}; break;
            case 4: rows[count++] = {8, "OPPONENT CAMERA NOT SHARED", orange}; break;
            case 5: rows[count++] = {8, "NO CAMERA MOD (ORIGINAL)", red}; break;
            default: break;
            }
            if (camMine == 1) rows[count++] = {7, "THEY SEE YOUR CAMERA", green};
            else if (camMine == 2) rows[count++] = {8, "THEY HID YOUR CAMERA", orange};
        }
        if (fdOpp > 0 && kind != NoMod && kind != Checking) {   // frame data status (icons 9 on, 10 off)
            if (fdOpp == 1) rows[count++] = {9, "OPPONENT FRAME DATA ON", green};
            else if (fdOpp == 2) rows[count++] = {10, "OPPONENT FRAME DATA OFF", orange};
            else if (fdOpp == 4) rows[count++] = {9, "OPPONENT FRAME DATA OFF - THEY ALLOW YOURS", green};
            else rows[count++] = {10, "NO FRAME DATA (PRO VOICE BUILD)", grey};
            if (fdMine == 1) rows[count++] = {10, "YOUR FRAME DATA OFF - YOU ALLOW THEIRS", orange};
        }
        static char blockLine[96];
        if (oppKey && Ex.camBlockPrompt) {   // only I see this; the opponent is never told
            const int blocked = VoiceChat::BlockOf(oppKey);
            if (blocked) {
                std::string kinds;
                if (blocked & VoiceChat::BlockVoice) kinds += "VOICE";
                if (blocked & VoiceChat::BlockText) kinds += std::string(kinds.empty() ? "" : ", ") + "TEXT";
                if (blocked & VoiceChat::BlockCamera) kinds += std::string(kinds.empty() ? "" : ", ") + "CAMERA";
                snprintf(blockLine, sizeof(blockLine), "YOU BLOCKED THIS PLAYER: %s", kinds.c_str());
                rows[count++] = {4, blockLine, orange};
            }
        }
        static char muteLine[96];
        if (oppKey && Ex.camBlockPrompt) {   // session mutes from the player list or the mute keys (only I see this)
            const int tb = VoiceChat::TempMuteOf(oppKey) & ~VoiceChat::BlockOf(oppKey);   // kinds already shown as blocked are not repeated
            if (tb) {
                std::string kinds;
                if (tb & VoiceChat::BlockVoice) kinds += "VOICE";
                if (tb & VoiceChat::BlockText) kinds += std::string(kinds.empty() ? "" : ", ") + "TEXT";
                if (tb & VoiceChat::BlockCamera) kinds += std::string(kinds.empty() ? "" : ", ") + "CAMERA";
                snprintf(muteLine, sizeof(muteLine), "YOU MUTED THIS PLAYER: %s", kinds.c_str());
                rows[count++] = {3, muteLine, orange};
            }
        }
        if (oppKey && chatLine && (!VoiceChat::chatEnabled.load() || VoiceChat::chatSendMuted.load()))   // my own text is off: they would wonder why nobody answers
            rows[count++] = {6, "YOU TURNED OFF TEXT CHAT", orange};
        if (oppKey && Ex.camHiddenWarn && !Ex.camShowMine && VoiceChat::camMaster.load() && VoiceChat::camShare.load() && VoiceChat::camMyOn.load() && !(VoiceChat::BlockOf(oppKey) & VoiceChat::BlockCamera)) {   // my window is hidden but a Pro opponent can watch me
            const int rsw = VoiceChat::camRemoteStatus.load();
            if (rsw >= 0 && (rsw & VoiceChat::CamStatMaster) && (rsw & VoiceChat::CamStatWatching)) {
                warnLines = {"Your opponent can still see you.", "Change it: Camera tab > SHARING AND SAFETY > Who sees whose camera."};
            }
        }
        if (oppKey && Ex.camResizePrompt && VoiceChat::camMaster.load() && kind != NoMod && kind != Checking && VoiceChat::camRemoteStatus.load() >= 0 && (VoiceChat::camRemoteStatus.load() & VoiceChat::CamStatMaster)) {
            rulesLines = VoiceChat::CamRestrictionLines(VoiceChat::camRemoteMode.load(), VoiceChat::camRemoteAlphaMode.load(), VoiceChat::camRemoteWinBlurMode.load(), VoiceChat::camRemoteBlurStart.load(), Ex.camRulesLocked, Ex.camRulesLimited, Ex.camRulesBlurStart);   // drawn as its own small box after the main panel
        }
        if (oppKey && Ex.camResizePrompt && VoiceChat::camMaster.load() && kind != NoMod && kind != Checking && VoiceChat::camRemoteStatus.load() >= 0 && (VoiceChat::camRemoteStatus.load() & VoiceChat::CamStatMaster)) {   // how many cameras each side shows
            for (const std::string& cl : VoiceChat::CamCountLines()) rulesLines.push_back(cl);
        }
        if (!font) font = ImGui::GetFont();
        const float scale = std::clamp(io.DisplaySize.y / 1080.0f, .75f, 1.5f) * OverlayScale();
        const float textSize = 17 * scale, icon = 34 * scale, pad = 12 * scale, rowH = icon + 6 * scale;
        float textWidth = 0;
        for (int i = 0; i < count; ++i)
            textWidth = (std::max)(textWidth, font->CalcTextSizeA(textSize, (std::numeric_limits<float>::max)(), 0.0f, rows[i].text).x);
        const float width = pad * 3 + icon + textWidth, height = rowH * count + pad;
        const ImVec2 min(std::round(std::clamp(io.DisplaySize.x * std::clamp(atEarly ? globals::earlyIconXPercent : globals::matchupIconXPercent, 0, 100) / 100.0f - width * .5f, 0.0f, (std::max)(0.0f, io.DisplaySize.x - width))), std::round(io.DisplaySize.y * std::clamp(atEarly ? globals::earlyIconYPercent : globals::matchupIconYPercent, 5, 90) / 100.0f));
        auto* draw = ImGui::GetForegroundDrawList();
        if (earlyPreview) PreviewDrag(min, ImVec2(min.x + width, min.y + height), globals::earlyIconXPercent, globals::earlyIconYPercent, 5);
        else if (preview) PreviewDrag(min, ImVec2(min.x + width, min.y + height), globals::matchupIconXPercent, globals::matchupIconYPercent, 5);
        OvBusyAdd(min, ImVec2(min.x + width, min.y + height));
        draw->AddRectFilled(min, ImVec2(min.x + width, min.y + height), IM_COL32(15, 16, 23, 225), 6 * scale);
        draw->AddRect(min, ImVec2(min.x + width, min.y + height), rows[0].color, 6 * scale, 0, 1.5f * scale);
        for (int i = 0; i < count; ++i) {
            const float cy = min.y + pad * .5f + rowH * (static_cast<float>(i) + .5f);
            const ImVec2 c(min.x + pad + icon * .5f, cy);
            const auto& row = rows[i];
            if (row.icon <= 1) DrawMicIcon(draw, c, icon, row.color, row.icon == 1);
            else if (row.icon <= 3) DrawSpeakerIcon(draw, c, icon, row.color, row.icon == 3);
            else if (row.icon >= 9) DrawFdIcon(draw, c, icon, row.color, row.icon == 10);
            else if (row.icon >= 7) DrawCamIcon(draw, c, icon, row.color, row.icon == 8);
            else if (row.icon >= 5) DrawChatIcon(draw, c, icon, row.color, row.icon == 6);
            else DrawDisabledIcon(draw, c, icon, row.color);
            draw->AddText(font, textSize, ImVec2(min.x + pad * 2 + icon, cy - textSize * .5f), row.color, row.text);
        }
        std::pair<ImVec2, ImVec2> rulesRect{ImVec2(0, 0), ImVec2(0, 0)};
        if (!rulesLines.empty()) rulesRect = DrawCamRulesPanel(io, font, rulesLines, min, ImVec2(min.x + width, min.y + height), Ex.camRulesStyle);
        if (!warnLines.empty()) DrawCamRulesPanel(io, font, warnLines, min, ImVec2(min.x + width, min.y + height), Ex.camRulesStyle, "Your camera window is hidden:", true, true, rulesRect.first, rulesRect.second);
    }

    static void DrawLoungeVoiceHUD(const ImGuiIO& io, ImFont* font) {
        VoiceChat::LoungeView view;
        { std::lock_guard lock(VoiceChat::presentationMutex); view = VoiceChat::loungeView; }
        const auto now = GetTickCount64();
        if (!VoiceChat::FreshLounge(view, now) || !VoiceChat::voiceEnabled || io.DisplaySize.x <= 0 || io.DisplaySize.y <= 0) return;
        if (view.customRoom) {
            if (!VoiceChat::voiceEnabled) return;
            if (!font) font = ImGui::GetFont();
            VoiceChat::MatchVoicePair fighters;
            { std::lock_guard lock(VoiceChat::presentationMutex); fighters = VoiceChat::matchVoicePair; }
            const auto rows = VoiceChat::CustomRoomHudRows(view, now, fighters);
            const bool fighting = VoiceChat::FreshMatchVoicePair(fighters, now);
            const int localSlot = SideFor(kSideTile);
            auto* draw = ImGui::GetBackgroundDrawList();
            for (size_t i = 0; i < rows.size(); ++i) {
                const auto& member = rows[i];
                auto tile = VoiceChat::CustomRoomHudTile(io.DisplaySize.x, io.DisplaySize.y, rows.size(), i);
                if (fighting) {
                    if (localSlot < 0) continue;
                    tile.size = 42 * std::clamp(io.DisplaySize.y / 1080.0f, .75f, 1.5f) * OverlayScale();
                    const auto at = FighterVoicePosition(io, member.peer.steamId == fighters.local ? localSlot : 1 - localSlot, tile.size);
                    tile.x = at.x; tile.y = at.y;
                }
                if (tile.size <= 0) continue;
                if (!fighting) tile.size *= OverlayScale();
                const auto preference = VoiceChat::peerPreferences.Get(member.peer.steamId);
                const bool known = member.self || (member.peer.micState >= 0 && now - member.peer.micStateAt < 2500);
                const bool muted = member.self ? (VoiceChat::microphoneMuted || VoiceChat::microphoneTest) : known && member.peer.micState == 1;
                const bool blocked = !member.self && (preference.is_mute || preference.volume == 0);
                const auto spoke = member.self ? VoiceChat::localSpokeAt.load() : member.peer.spokeAt;
                const auto clipAt = member.self ? VoiceChat::microphoneClipAt.load() : member.peer.clipAt;
                const auto badges = BadgesFor(member.self, member.peer, now);
                const bool shownMuted = (!member.self && badges.flagsKnown) ? badges.micMuted : muted;
                DrawVoiceTile(draw, ImVec2(tile.x, tile.y), tile.size, font, member.peer, known, shownMuted, blocked,
                    !shownMuted && !blocked && !badges.disabled && spoke && now >= spoke && now - spoke < 180, !fighting && IsClipping(clipAt, now), badges);
            }
            return;
        }
        const auto read = [](void*, uintptr_t address, void* output, size_t size) -> bool {
            SIZE_T copied = 0;
            return ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(address), output, size, &copied) && copied == size;
        };
        const auto base = reinterpret_cast<uintptr_t>(GetModuleHandleW(L"Polaris-Win64-Shipping.exe"));
        const auto camera = VoiceChat::ReadLoungeCamera(base, view.world, view.camera, read, nullptr);
        if (!camera) return;
        if (!font) font = ImGui::GetFont();
        const float scale = std::clamp(io.DisplaySize.y / 1080.0f, .75f, 1.5f);
        const float size = 36 * scale * OverlayScale();
        auto* draw = ImGui::GetBackgroundDrawList(); // World markers are below all menu/console windows.
        struct Marker { const VoiceChat::LoungeMemberView* member; ImVec2 at; double cameraDistance; };
        std::vector<Marker> markers;
        for (const auto& member : view.members) {
            // Steam profiles only; console avatars have no compatible voice endpoint.
            if (!member.peer.steamId || !member.peer.connected) continue;
            uintptr_t root = 0;
            uint64_t cosmos = 0;
            if (!member.self && (!read(nullptr, member.actor + 0x390, &cosmos, sizeof(cosmos)) || cosmos != member.cosmosId)) continue;
            if (!read(nullptr, member.actor + 0x1A0, &root, sizeof(root)) || root < 0x10000 || root > 0x00007FFFFFFEFFFFULL) continue;
            VoiceChat::LoungePosition point;
            if (!read(nullptr, root + 0x260, &point, sizeof(point))) continue;
            // Root origin is near the capsule centre. Keep the icon above the avatar.
            point.z += 110.0;
            const auto screen = camera->Project(point);
            if (!screen || !VoiceChat::LoungeMarkerInRange(*screen)) continue;
            const ImVec2 at((screen->x + 1) * .5f * io.DisplaySize.x - size * .5f,
                (1 - screen->y) * .5f * io.DisplaySize.y - size);
            if (at.x < 0 || at.y < 0 || at.x + size > io.DisplaySize.x || at.y + size > io.DisplaySize.y) continue;
            markers.push_back({&member, at, screen->cameraDistance});
        }
        // Painter's order: nearby avatars cover far-away avatars, independent of roster order.
        std::stable_sort(markers.begin(), markers.end(), [](const auto& a, const auto& b) {
            return a.cameraDistance > b.cameraDistance;
        });
        for (const auto& marker : markers) {
            const auto& member = *marker.member;
            const auto at = marker.at;
            const auto preference = VoiceChat::peerPreferences.Get(member.peer.steamId);
            const bool known = member.self || (member.peer.connected && member.peer.micState >= 0 && now - member.peer.micStateAt < 2500);
            const bool muted = member.self ? (!VoiceChat::voiceEnabled || VoiceChat::microphoneMuted || VoiceChat::microphoneTest) : known && member.peer.micState == 1;
            const bool blocked = !member.self && (preference.is_mute || preference.volume == 0 || !VoiceChat::voiceEnabled);
            const auto spoke = member.self ? VoiceChat::localSpokeAt.load() : member.peer.spokeAt;
            const auto clipAt = member.self ? VoiceChat::microphoneClipAt.load() : member.peer.clipAt;
            const auto badges = BadgesFor(member.self, member.peer, now);
            const bool shownMuted = (!member.self && badges.flagsKnown) ? badges.micMuted : muted;
            DrawVoiceTile(draw, at, size, font, member.peer, known, shownMuted, blocked,
                !shownMuted && !blocked && !badges.disabled && (member.self || member.peer.connected) && spoke && (spoke > now || now - spoke < 180), IsClipping(clipAt, now), badges);
        }
    }

    // Overlay list: speaker (are they listening to me), microphone (is their mic on), disabled-voice circle.
    // Small drawn icon buttons for the Note column: 0 tick (save), 1 cross (cancel), 2 pencil (edit / add), 3 bin (delete).
    static bool NoteIconButton(const char* id, int kind, float sz, const char* tip) {
        const ImVec2 p = ImGui::GetCursorScreenPos();
        const bool clicked = ImGui::InvisibleButton(id, ImVec2(sz, sz));
        const bool hov = ImGui::IsItemHovered();
        if (hov) TipShow("%s", tip);
        auto* dl = ImGui::GetWindowDrawList();
        if (hov) dl->AddRectFilled(p, ImVec2(p.x + sz, p.y + sz), IM_COL32(255, 255, 255, 30), 4.0f);
        const ImU32 col = kind == 0 ? IM_COL32(80, 230, 130, 255) : kind == 1 ? IM_COL32(255, 100, 100, 255) : kind == 2 ? IM_COL32(150, 200, 255, 255) : IM_COL32(255, 170, 60, 255);
        const float th = (std::max)(1.6f, sz * 0.1f);
        const auto P = [&](float x, float y) { return ImVec2(p.x + x * sz, p.y + y * sz); };
        switch (kind) {
        case 0: dl->AddLine(P(.2f, .55f), P(.42f, .76f), col, th); dl->AddLine(P(.42f, .76f), P(.8f, .28f), col, th); break;
        case 1: dl->AddLine(P(.26f, .26f), P(.74f, .74f), col, th); dl->AddLine(P(.74f, .26f), P(.26f, .74f), col, th); break;
        case 2: dl->AddLine(P(.3f, .7f), P(.76f, .24f), col, th * 1.6f); dl->AddTriangleFilled(P(.16f, .84f), P(.2f, .62f), P(.38f, .8f), col); break;
        default: dl->AddLine(P(.22f, .3f), P(.78f, .3f), col, th); dl->AddLine(P(.4f, .2f), P(.6f, .2f), col, th); dl->AddRect(P(.3f, .36f), P(.7f, .84f), col, 2.0f, 0, th); break;
        }
        return clicked;
    }
    // A small mute tickbox under a status icon. state = what is shown; disabled boxes still show their hover.
    static bool MuteBox(const char* id, bool& state, bool disabled, const std::string& tip, float scale) {
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(2 * scale, 1 * scale));
        const float w = ImGui::GetFrameHeight(), avail = ImGui::GetContentRegionAvail().x;
        if (avail > w) ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (avail - w) * 0.5f);
        bool v = state;
        ImGui::BeginDisabled(disabled);
        const bool changed = ImGui::Checkbox(id, &v);
        ImGui::EndDisabled();
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) TipShow("%s", tip.c_str());
        ImGui::PopStyleVar();
        if (changed) state = v;
        return changed;
    }
    static void DrawVoiceStatusCell(bool self, const VoiceChat::PeerView& p, uint64_t now, float scale) {
        if (!self && !p.connected) {
            if (!p.steamId) { ImGui::TextDisabled("--"); return; }
            // Steam player we have no voice connection with: no voice mod (or voice switched off / not started yet).
            const float s = 22 * scale;
            const ImVec2 at = ImGui::GetCursorScreenPos();
            DrawDisabledIcon(ImGui::GetWindowDrawList(), ImVec2(at.x + s * 0.5f, at.y + s * 0.5f + 2 * scale), s, IM_COL32(150, 152, 165, 255));
            ImGui::Dummy(ImVec2(s, s));
            if (ImGui::IsItemHovered()) TipShow("No voice mod detected\n(not connected to voice chat: they may not have the mod, or it has just started)");
            return;
        }
        const auto b = BadgesFor(self, p, now);
        const bool micFresh = p.micState >= 0 && p.micStateAt && now >= p.micStateAt && now - p.micStateAt < 2500;
        const bool micKnown = self || b.flagsKnown || micFresh;
        const bool micMuted = b.flagsKnown ? b.micMuted : (micFresh && p.micState == 1);
        const float s = 22 * scale;
        const ImVec2 at = ImGui::GetCursorScreenPos();
        auto* draw = ImGui::GetWindowDrawList();
        const ImU32 green = IM_COL32(70, 255, 130, 255), red = IM_COL32(255, 75, 85, 255), orange = IM_COL32(255, 170, 40, 255);
        int slot = 0;
        const auto next = [&]() { return ImVec2(at.x + s * 0.5f + static_cast<float>(slot++) * (s + 2 * scale), at.y + s * 0.5f + 2 * scale); };
        std::string tip;
        if (b.disabled) {
            DrawDisabledIcon(draw, next(), s, red);
            tip = self ? "You disabled voice chat" : "Disabled voice chat (cannot hear or speak)";
        } else {
            if (!self && b.flagsKnown) {
                DrawSpeakerIcon(draw, next(), s, b.mutedYou ? orange : green, b.mutedYou);
                tip += b.mutedYou ? "Muted you (cannot hear you)\n" : "Listening to you\n";
            }
            if (micKnown) {
                DrawMicIcon(draw, next(), s, micMuted ? red : green, micMuted);
                tip += micMuted ? "Microphone muted" : "Microphone on";
            }
        }
        if (!self && !b.flagsKnown) tip += (tip.empty() ? "" : "\n") + std::string("Original voice mod (no extra status information)");
        if (slot == 0) { ImGui::TextDisabled("--"); if (ImGui::IsItemHovered() && !tip.empty()) TipShow("%s", tip.c_str()); return; }
        ImGui::Dummy(ImVec2(static_cast<float>(slot) * (s + 2 * scale), s));
        if (ImGui::IsItemHovered() && !tip.empty()) TipShow("%s", tip.c_str());
    }

    // Everything we know about a player's voice state, for the hover text on their picture.
    static std::string PeerStateText(bool self, const VoiceChat::PeerView& p, uint64_t now) {
        if (self) return std::string("You\n") + (!VoiceChat::voiceEnabled ? "Voice chat disabled" : VoiceChat::microphoneMuted ? "Microphone muted" : "Microphone on");
        if (!p.connected) return "No voice mod detected (not connected to voice chat)";
        const auto b = BadgesFor(false, p, now);
        std::string t = "Connected to voice chat";
        if (!b.flagsKnown) t += "\nOriginal voice mod (limited status)";
        if (b.disabled) t += "\nVoice chat turned off (cannot hear or speak)";
        else {
            if (b.flagsKnown) t += b.micMuted ? "\nTheir microphone is muted" : "\nTheir microphone is on";
            if (b.flagsKnown) t += b.mutedYou ? "\nThey have muted you" : "\nThey can hear you";
        }
        const auto pref = VoiceChat::peerPreferences.Get(p.steamId);
        if (pref.is_mute) t += "\nYou muted them"; else t += "\nTheir volume for you: " + std::to_string(pref.volume) + "%";
        if (p.ping >= 0) t += "\nPing " + std::to_string(p.ping) + " ms";
        return t;
    }
    static void DrawVoiceParticipants(float scale) {
        VoiceChat::LoungeView lounge;
        VoiceChat::PeerView peer, local;
        { std::lock_guard lock(VoiceChat::presentationMutex); lounge = VoiceChat::loungeView; peer = VoiceChat::peerView; local = VoiceChat::localView; }
        // Match audio arrives faster than connection-statistics updates.
        peer.level = VoiceChat::opponentLevel.load(); peer.levelAt = VoiceChat::remoteLevelAt.load();
        const auto now = GetTickCount64();
        const auto rows = VoiceChat::VoiceParticipantRows(lounge, peer, local, now);
        const bool inLounge = VoiceChat::FreshLounge(lounge, now);
        ImGui::TextUnformatted(inLounge ? (lounge.customRoom ? "CUSTOM ROOM PARTICIPANTS" : "LOUNGE PARTICIPANTS") : "VOICE PARTICIPANTS");
        if (rows.empty()) { ImGui::TextDisabled("No participants"); return; }
        static char filterText[48] = ""; static int sortMode = 0; static bool hideMuted = false; static int layoutGen = 0; static bool colsApplied = false; static int appliedFrames = 0;
        const auto levelOf = [&](const VoiceChat::LoungeMemberView& m) -> float {
            return m.self ? ((VoiceChat::microphoneLevelAt.load() > now || now - VoiceChat::microphoneLevelAt.load() < 250) ? VoiceChat::microphoneLevel.load() : 0.0f) : VoiceChat::FreshVoiceLevel(m.peer, now);
        };
        const auto isMutedRow = [&](const VoiceChat::LoungeMemberView& m) {
            return !m.self && m.peer.steamId && (VoiceChat::peerPreferences.Get(m.peer.steamId).is_mute || (VoiceChat::MuteOf(m.peer.steamId) & 6));
        };
        {   // search / sort / hide muted / reset layout (display only: nothing here changes any voice, text or camera behaviour)
            ImGui::SetWindowFontScale(0.85f);   // a smaller font for this one bar so it takes little room
            ImGui::SetNextItemWidth(150 * scale);
            ImGui::InputTextWithHint("##pfilter", "Search name...", filterText, sizeof(filterText));
            if (ImGui::IsItemHovered()) TipShow("Type part of an in-game name or Steam name to show only matching players. Clear it to show everybody.");
            ImGui::SameLine(); ImGui::SetNextItemWidth(150 * scale);
            { static const char* modes[] = {"Sort: default", "Sort: name", "Sort: ping", "Sort: speaking"}; ImGui::Combo("##psort", &sortMode, modes, 4); }
            if (ImGui::IsItemHovered()) TipShow("Order of the list. Default = the order the game gives. Speaking = whoever is loudest right now first. You always stay on top.");
            ImGui::SameLine();
            ImGui::BeginGroup();   // two tickboxes, one on top of the other (both OFF by default)
            if (ImGui::Checkbox("Grey muted##pgm", &Ex.partGreyMuted)) SaveAllSettings();
            if (ImGui::IsItemHovered()) TipShow("Default OFF. Tints the whole row of a player you have muted (voice, text or camera) grey, so you can see at a glance who is muted without hiding them.");
            ImGui::Checkbox("Hide muted##phm", &hideMuted);
            if (ImGui::IsItemHovered()) TipShow("Default OFF. Players you have muted (voice, text or camera) shrink to one thin line that says \"hidden\" in the Name column,\nso the list stays short but you can still see that someone is hidden. Untick to show them fully again.\n(Hover a hidden line to see who it is. The number of hidden players is shown under the list.)");
            ImGui::EndGroup();
            ImGui::SameLine();
            if (ImGui::Checkbox("Size ALL columns to fit##pfit", &Ex.partFit)) { ++layoutGen; colsApplied = false; appliedFrames = 0; SaveAllSettings(); }   // a fresh table: widths start again (fitted, or the normal defaults)
            if (ImGui::IsItemHovered()) TipShow("ON by default: every column is sized so all its text fits (the Name and Note columns grow with their text).\nUntick to go back to the normal column widths.\nIt unticks by itself when you drag a column edge or hide / show a column, because then your own layout is in charge.");
            ImGui::SameLine();
            if (ImGui::SmallButton("Reset layout")) { Ex.partHidden = 0; Ex.partFit = true; colsApplied = false; appliedFrames = 0; ++layoutGen; filterText[0] = 0; sortMode = 0; hideMuted = false; Ex.partGreyMuted = false; SaveAllSettings(); }
            if (ImGui::IsItemHovered()) TipShow("Puts the player list back to normal: columns sized to fit, all columns shown, no search, default sort.");
            ImGui::SetWindowFontScale(1.0f);
        }
        std::vector<int> order;
        {
            std::string needle = filterText; for (auto& ch : needle) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
            const auto lower = [](std::string t) { for (auto& ch : t) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch))); return t; };
            std::vector<int> others;
            for (int i = 0; i < static_cast<int>(rows.size()); ++i) {
                const auto& m = rows[i];
                if (!m.self) {
                    if (!needle.empty() && lower(m.peer.gameName).find(needle) == std::string::npos && lower(m.peer.name).find(needle) == std::string::npos) continue;
                    others.push_back(i);
                } else order.push_back(i);
            }
            const auto nameOf = [&](int i) { return lower(rows[i].peer.gameName.empty() ? rows[i].peer.name : rows[i].peer.gameName); };
            if (sortMode == 1) std::stable_sort(others.begin(), others.end(), [&](int a, int b) { return nameOf(a) < nameOf(b); });
            else if (sortMode == 2) std::stable_sort(others.begin(), others.end(), [&](int a, int b) { const int pa = rows[a].peer.ping < 0 ? 99999 : rows[a].peer.ping, pb = rows[b].peer.ping < 0 ? 99999 : rows[b].peer.ping; return pa < pb; });
            else if (sortMode == 3) std::stable_sort(others.begin(), others.end(), [&](int a, int b) { return levelOf(rows[a]) > levelOf(rows[b]); });
            order.insert(order.end(), others.begin(), others.end());
        }
        if (order.empty()) { ImGui::TextDisabled("No players match your search / filter."); return; }
        int hiddenN = 0; if (hideMuted) for (const int i : order) if (isMutedRow(rows[i])) ++hiddenN;
        const float height = std::min(TblHpx(222.0f) * scale, (static_cast<float>(static_cast<int>(order.size()) - hiddenN) * 66 + hiddenN * 24 + 38) * scale);   // about 4 players visible, scroll for more
        ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(5 * scale, 4 * scale));
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(4 * scale, 3 * scale));
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(4 * scale, 2 * scale));
        // NoSavedSettings: widths from an older build kept in imgui.ini must not override the defaults below (that cut the titles off).
        const auto flags = ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY | ImGuiTableFlags_ScrollX | ImGuiTableFlags_BordersInnerH |
            ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_Resizable | ImGuiTableFlags_NoSavedSettings;   // columns can be dragged wider / narrower by their title borders
        // every column is at least as wide as its title, so no title is cut off; the whole table scrolls sideways when the window is narrower
        const auto colW = [&](const char* title, float minW) { return (std::max)(minW * scale, ImGui::CalcTextSize(title).x + 22 * scale); };
        const float wAvatar = 38 * scale, wName = (std::max)(190 * scale, colW("Name", 0)), wPing = colW("Ping", 64), wVoice = colW("Voice", 68), wText = colW("Text", 52),
            wCam = colW("Cam", 52), wAll = colW("Mute all", 84), wTill = colW("Muted till", 96), wMic = (std::max)(200 * scale, colW("Mic Volume", 0)), wNote = 230 * scale;
        float useName = wName, useNote = wNote, useMic = wMic;
        if (Ex.partFit) {   // "Size columns to fit": Name and Note get as wide as their longest text (within reason)
            float nm = 0, nt = 0;
            for (const int idx : order) {
                const auto& m = rows[idx];
                nm = (std::max)({nm, ImGui::CalcTextSize(m.peer.gameName.c_str()).x, ImGui::CalcTextSize(m.peer.name.c_str()).x});
                if (!m.self) { const std::string n = PlayerNoteGet(m.peer.steamId ? m.peer.steamId : m.cosmosId); if (!n.empty()) nt = (std::max)(nt, ImGui::CalcTextSize(n.c_str()).x); }
            }
            // tight fit: no big fixed minimums any more (the old 190 / 230 / 200 pixel minimums were the big gaps); every column only as wide as its title or content needs
            useName = std::clamp(nm + 20 * scale, (std::max)(110 * scale, colW("Name", 0)), 380 * scale);
            useNote = std::clamp(nt + 70 * scale, 150 * scale, 520 * scale);
            useMic = (std::max)(150 * scale, colW("Mic Volume", 0));
        }
        const float innerW = wAvatar + useName + wPing + wVoice + wText + wCam + wAll + wTill + useMic + useNote;
        const float barRoom = ImGui::GetStyle().ScrollbarSize + 6 * scale;   // room for the sideways scroll bar under the rows
        ImGui::PushID(layoutGen);   // "Reset layout" changes this number, so the table starts again with the default widths
        if (ImGui::BeginTable("VoiceParticipants", 10, flags | ImGuiTableFlags_Hideable, ImVec2(0, height + barRoom), innerW)) {
            ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_NoHide, wAvatar);
            ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_NoHide, useName);
            ImGui::TableSetupColumn("Ping", ImGuiTableColumnFlags_WidthFixed, wPing);
            ImGui::TableSetupColumn("Voice", ImGuiTableColumnFlags_WidthFixed, wVoice);
            ImGui::TableSetupColumn("Text", ImGuiTableColumnFlags_WidthFixed, wText);
            ImGui::TableSetupColumn("Cam", ImGuiTableColumnFlags_WidthFixed, wCam);
            ImGui::TableSetupColumn("Mute all", ImGuiTableColumnFlags_WidthFixed, wAll);
            ImGui::TableSetupColumn("Muted till", ImGuiTableColumnFlags_WidthFixed, wTill);
            ImGui::TableSetupColumn("Mic Volume", ImGuiTableColumnFlags_WidthFixed, useMic);
            ImGui::TableSetupColumn("Note", ImGuiTableColumnFlags_WidthFixed, useNote);
            ImGui::TableSetupScrollFreeze(2, 1);   // picture + name stay in view while you scroll sideways
            if (Ex.partFit) {
                ImGuiTable* tbl = ImGui::GetCurrentTable();
                if (tbl && tbl->LastResizedColumn != -1) { Ex.partFit = false; SaveAllSettings(); }   // the user dragged a column edge: their layout now
                else if (tbl) {
                    if (tbl->Columns[1].WidthMax > 1.0f) ImGui::TableSetColumnWidth(1, useName);
                    if (tbl->Columns[8].WidthMax > 1.0f) ImGui::TableSetColumnWidth(8, useMic);
                    if (!((Ex.partHidden >> 9) & 1) && tbl->Columns[9].WidthMax > 1.0f) ImGui::TableSetColumnWidth(9, useNote);
                }
            }
            if (!colsApplied) { for (int c = 2; c < 10; ++c) ImGui::TableSetColumnEnabled(c, !((Ex.partHidden >> c) & 1)); colsApplied = true; appliedFrames = 0; }
            {   // title row with a hover on every title (right-click a title to hide / show columns)
                static const char* const titleTips[10] = {"", "The in-game name; the grey line under it is the Steam name. Hover a name for last played / times played.",
                    "Voice connection ping. Green = good, amber = so-so, red = high.",
                    "Voice status icon. The box under it mutes their voice for you (your own row: your microphone).",
                    "Text chat status icon. The box under it mutes their text for you (your own row: your messages are not sent).",
                    "Camera status icon. The box under it hides their camera (your own row: turns your camera off).",
                    "Mutes their voice, text and camera together, just for you.",
                    "How long your mutes on this player last: unticked = until the next match loads, ticked = until you restart Tekken.",
                    "Their volume for you (0-400%, 100% = normal) with Reset, and a live level meter underneath. On your own row this is your microphone gain (0-400%): the same setting as \"Microphone gain\" in AUDIO SETTINGS; moving one moves the other.",
                    "Your private note about this player. It is the same note as in the Extras tab > PEOPLE: FRIENDS, MATCH HISTORY, STREAMER MODE list (saved in your match history file), so edits show in both places. Only you see it; it is never sent to anyone. Pencil = add / edit, tick = save, cross = cancel, bin = delete."};
                ImGui::TableNextRow(ImGuiTableRowFlags_Headers);
                for (int c = 0; c < 10; ++c) {
                    if (!ImGui::TableSetColumnIndex(c)) continue;
                    ImGui::PushID(c); ImGui::TableHeader(ImGui::TableGetColumnName(c)); ImGui::PopID();
                    if (c > 0 && ImGui::IsItemHovered()) TipShow("%s\n(Right-click a title to hide or show columns. Drag a title edge to resize.)", titleTips[c]);
                }
                if (++appliedFrames > 3) {   // remember which columns the user hid (only after the first frames, when the table has applied the saved choice)
                    appliedFrames = 3; int mask = 0;
                    for (int c = 2; c < 10; ++c) if (!(ImGui::TableGetColumnFlags(c) & ImGuiTableColumnFlags_IsEnabled)) mask |= 1 << c;
                    if (mask != Ex.partHidden) { Ex.partHidden = mask; Ex.partFit = false; SaveAllSettings(); }   // hiding / showing a column = the user's own layout
                }
            }
            ImGuiListClipper clipper;
            if (hiddenN == 0) clipper.Begin(static_cast<int>(order.size()), 66 * scale);   // rows all the same height: only the visible ones are built
            bool onePass = true;   // with hidden (thin) rows the heights differ, so every row is built (the list is short)
            while (hiddenN == 0 ? clipper.Step() : (onePass ? (onePass = false, true) : false)) for (int index = hiddenN == 0 ? clipper.DisplayStart : 0; index < (hiddenN == 0 ? clipper.DisplayEnd : static_cast<int>(order.size())); ++index) {
                const auto& member = rows[order[index]];
                const auto& p = member.peer;
                const auto key = member.self ? "self" : std::to_string(p.steamId ? p.steamId : member.cosmosId);
                ImGui::PushID(key.c_str());
                if (hideMuted && isMutedRow(member)) {   // hidden player: a thin row, the word "hidden" in the Name column and plain lines in the rest
                    ImGui::TableNextRow(ImGuiTableRowFlags_None, 24 * scale);
                    ImGui::TableSetColumnIndex(1);
                    ImGui::AlignTextToFramePadding(); ImGui::TextDisabled("hidden");
                    if (ImGui::IsItemHovered()) TipShow("Hidden (muted): %s\nUntick \"Hide muted\" above to show this player again.", (p.gameName.empty() ? p.name : p.gameName).c_str());
                    for (int c = 2; c < 10; ++c) {
                        if (!ImGui::TableSetColumnIndex(c)) continue;
                        const ImVec2 a = ImGui::GetCursorScreenPos(); const float w = ImGui::GetContentRegionAvail().x, y = a.y + ImGui::GetFrameHeight() * 0.5f;
                        ImGui::GetWindowDrawList()->AddLine(ImVec2(a.x + 4 * scale, y), ImVec2(a.x + (std::max)(8.0f, w - 4 * scale), y), IM_COL32(150, 150, 155, 110), 1.0f);
                    }
                    ImGui::PopID(); continue;
                }
                ImGui::TableNextRow(ImGuiTableRowFlags_None, 66 * scale);
                const float rowLevel = levelOf(member);
                if (rowLevel > 0.06f) ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg1, IM_COL32(50, 200, 110, 40));   // soft green while this player is speaking
                else if (Ex.partGreyMuted && !member.self && isMutedRow(member)) ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg1, IM_COL32(125, 125, 130, 90));   // muted player: the whole row greyed
                ImGui::TableSetColumnIndex(0);
                if (!p.steamId && !member.self) DrawConsoleIcon(ImGui::GetWindowDrawList(), ImGui::GetCursorScreenPos(), 34 * scale);   // console players have no Steam picture
                else DrawAvatar(ImGui::GetWindowDrawList(), ImGui::GetCursorScreenPos(), 34 * scale, p.avatar);
                const bool clipping = IsClipping(member.self ? VoiceChat::microphoneClipAt.load() : p.clipAt, now);
                if (clipping) {
                    const ImVec2 avatarAt = ImGui::GetCursorScreenPos();
                    DrawClipWarning(ImGui::GetWindowDrawList(), ImVec2(avatarAt.x + 34 * scale - 14 * scale, avatarAt.y - 3 * scale), 42 * scale, nullptr);
                }
                const bool consoleRow = !p.steamId && !member.self && member.cosmosId;
                const uint64_t friendKey = p.steamId ? p.steamId : member.cosmosId;
                ImGui::BeginDisabled(!p.steamId && !consoleRow);
                if (ImGui::InvisibleButton("##avatar_profile", ImVec2(34 * scale, 34 * scale)) && p.steamId) VoiceChat::openProfileRequest = p.steamId;
                ImGui::EndDisabled();
                if (consoleRow && ImGui::IsItemHovered()) TipShow("Console player - no Steam profile.\nRight-click to add them to your friends list.");
                else if (ImGui::IsItemHovered()) {
                    ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
                    TipShow("Open Steam profile (right-click for more options)\n%s%s", PeerStateText(member.self, p, now).c_str(),
                        clipping ? "\nCLIPPING: voice is too loud and distorting. Lower the gain / volume." : "");
                }
                if (p.steamId && ImGui::BeginPopupContextItem("Profile")) {
                    if (ImGui::MenuItem("Open Steam profile")) VoiceChat::openProfileRequest = p.steamId;
                    if (ImGui::MenuItem("Copy profile link")) ImGui::SetClipboardText(("https://steamcommunity.com/profiles/" + std::to_string(p.steamId)).c_str());
                    if (ImGui::MenuItem("Copy Steam ID")) ImGui::SetClipboardText(std::to_string(p.steamId).c_str());
                    if (!member.self) {
                        ImGui::Separator();
                        const int mb = VoiceChat::MuteOf(p.steamId) | (VoiceChat::peerPreferences.Get(p.steamId).is_mute ? 1 : 0);
                        const bool allMuted = (mb & 7) == 7;
                        if (ImGui::MenuItem(allMuted ? "Unmute all (voice, text, camera)" : "Mute all (voice, text, camera)", nullptr, false, (VoiceChat::BlockOf(p.steamId) & 7) != 7)) TableSetMute(p.steamId, p.gameName.empty() ? p.name : p.gameName, 7, !allMuted);
                        if (ImGui::MenuItem("Reset volume to 100%")) { auto pf = VoiceChat::peerPreferences.Get(p.steamId); pf.volume = 100; VoiceChat::peerPreferences.Set(p.steamId, pf); }
                        ImGui::TextDisabled("Blocking: Extras > PEOPLE (?)");
                        if (ImGui::IsItemHovered()) TipShow("Where to block someone:\nExtras tab > section \"PEOPLE: FRIENDS, MATCH HISTORY, STREAMER MODE\" > find the player > Block (voice, text, camera).\nThe same list is also in the Camera tab.");
                    }
                    ImGui::Separator();
                    const bool isFr = LobbyIsFriend(friendKey);
                    if (ImGui::MenuItem(isFr ? "Remove from friends" : "Add to friends")) LobbySetFriend(friendKey, false, 0, p.name, "", !isFr);
                    ImGui::EndPopup();
                }
                if (consoleRow && ImGui::BeginPopupContextItem("ConsoleLobby")) {
                    const bool isFr = LobbyIsFriend(friendKey);
                    if (ImGui::MenuItem(isFr ? "Remove from friends" : "Add to friends")) LobbySetFriend(friendKey, true, member.platform, p.gameName, member.platformId, !isFr);
                    if (ImGui::MenuItem("Copy name")) ImGui::SetClipboardText(p.gameName.c_str());
                    ImGui::EndPopup();
                }
                ImGui::TableSetColumnIndex(1);
                {   // in-game name: while the game has not shown it yet, "Loading player info..." for a few seconds, then nothing
                    static std::unordered_map<uint64_t, uint64_t> firstSeen;
                    const uint64_t seenKey = p.steamId ? p.steamId : member.cosmosId;
                    if (firstSeen.size() > 256) firstSeen.clear();
                    const uint64_t seenAt = firstSeen.try_emplace(seenKey, now).first->second;
                    const bool noName = p.gameName.empty() && !member.self;
                    if (!noName) ImGui::TextUnformatted(p.gameName.empty() ? "You" : (nameShown = HideName(p.gameName)).c_str());
                    else if (now - seenAt < 5000) ImGui::TextDisabled("Loading player info...");
                    else ImGui::Dummy(ImVec2(ImGui::GetContentRegionAvail().x, ImGui::GetTextLineHeight()));
                    if (ImGui::IsItemHovered() && !member.self) {
                        std::string tip = noName ? "The game has not shown this player's in-game name (yet).\nThe line below is their Steam name." : p.gameName;
                        if (Ex.streamer && !noName) tip = "Player";
                        tip += LobbyHistoryTip(seenKey);
                        TipShow("%s", tip.c_str());
                    }
                }
                ImGui::TextDisabled("%s", !p.steamId ? (member.self ? "Steam not ready" : "Console player") :
                    (p.name.empty() || p.name == "Opponent") ? "Steam profile loading..." : (nameShown = HideName(p.name)).c_str());
                if (ImGui::IsItemHovered()) TipShow("%s", p.connected ? "Connected" : member.self ? "Local player" : "Not connected to voice chat");
                if (!member.self && friendKey && LobbyIsFriend(friendKey)) {   // small star under the name: this player is in my friends list
                    const ImVec2 at = ImGui::GetCursorScreenPos(); const float r = 7 * scale;
                    ImVec2 pts[10];
                    for (int k = 0; k < 10; ++k) { const float ang = -1.5708f + k * 0.62832f, rad = (k & 1) ? r * 0.45f : r; pts[k] = ImVec2(at.x + r + std::cos(ang) * rad, at.y + r + 1 * scale + std::sin(ang) * rad); }
                    ImGui::GetWindowDrawList()->AddConvexPolyFilled(pts, 10, IM_COL32(255, 205, 60, 255));
                    ImGui::Dummy(ImVec2(r * 2, r * 2 + 2 * scale));
                    if (ImGui::IsItemHovered()) TipShow("In your friends list.\nTo remove: right-click their picture > Remove from friends\n(or Extras tab > PEOPLE: FRIENDS, MATCH HISTORY, STREAMER MODE).");
                }
                ImGui::TableSetColumnIndex(2);
                if (!member.self && p.connected && p.ping >= 0)
                    ImGui::TextColored(p.ping < 80 ? ImVec4(.35f, .9f, .5f, 1) : p.ping < 150 ? ImVec4(1, .72f, .25f, 1) : ImVec4(1, .4f, .4f, 1), "%d ms", p.ping);
                else ImGui::TextDisabled("--");
                if (ImGui::IsItemHovered()) TipShow("%s", member.self ? "Local player" : "Voice connection round-trip time; unavailable until connected");
                if (Ex.loungeShowDist && !member.self && member.distance > 0) {   // optional: how far away this lobby player is, red when outside the distance limit
                    const bool outside = Ex.loungeLimit && member.distance > std::clamp(Ex.loungeRadius, 200, 10000);
                    ImGui::TextColored(outside ? ImVec4(1, .45f, .4f, 1) : ImVec4(.62f, .66f, .64f, 1), "%d u%s", static_cast<int>(member.distance), outside ? " (far)" : "");
                    if (ImGui::IsItemHovered()) TipShow("Distance to this player in game units. Red = outside your lobby voice distance, so you do not hear them (unless they are a friend and 'Friends are always in range' is on).");
                }
                auto preference = VoiceChat::peerPreferences.Get(p.steamId);
                // session mutes (mute boxes): never saved, a block always wins. self row: voice = my mic, text = my messages, cam = my camera.
                const uint64_t pid = member.self ? 0 : p.steamId;
                const int blockedBits = pid ? VoiceChat::BlockOf(pid) : 0, tempBits = pid ? VoiceChat::TempMuteOf(pid) : 0;
                const std::string whoName = p.gameName.empty() ? p.name : p.gameName;
                const bool consoleOpp = !member.self && !pid;
                const std::string when = pid && VoiceChat::TempMuteUntilRestart(pid) ? "until you restart the game" : "until the next match loads";
                const auto oppTip = [&](int bit, const char* what, bool shownMuted) -> std::string {
                    if (consoleOpp) return "Console player: no Steam voice, text or camera, so there is nothing to mute here.";
                    if (blockedBits & bit) return std::string("Blocked: you blocked their ") + what + ", so it stays muted. To change it, remove them from the block list (Extras tab > PEOPLE: FRIENDS, MATCH HISTORY, STREAMER MODE).";
                    if (shownMuted && !(tempBits & bit)) return std::string("Their ") + what + " is muted by your saved player settings. Untick to unmute.";
                    if (shownMuted) return std::string("Their ") + what + " is muted for you, " + when + ". Untick to unmute.";
                    return std::string("Mute their ") + what + " for you. It lasts until the next match loads, or until you restart the game if 'Muted till' is ticked. Your block list is not changed.";
                };
                ImGui::TableSetColumnIndex(3);
                DrawVoiceStatusCell(member.self, p, now, scale);
                {
                    bool st = member.self ? VoiceChat::microphoneMuted.load() : preference.is_mute;
                    const std::string tip = member.self ? "Mutes your microphone: nobody hears you. Same as your microphone mute key. Lasts until you change it." : oppTip(1, "voice", st);
                    if (MuteBox("##mv", st, consoleOpp || (!member.self && (blockedBits & 1)), tip, scale)) { if (member.self) SetMicrophoneMuted(st); else TableSetMute(pid, whoName, 1, st); }
                }
                ImGui::TableSetColumnIndex(4);
                {   // text chat status
                    const auto badges = BadgesFor(member.self, p, now);
                    const ImVec2 at = ImGui::GetCursorScreenPos(); const float sz = 26 * scale;
                    const bool mutedHere = !member.self && ((blockedBits | tempBits) & 2);   // I muted their text: the icon turns orange and crossed
                    DrawChatIcon(ImGui::GetWindowDrawList(), ImVec2(at.x + sz * .5f, at.y + sz * .5f + 2 * scale), sz,
                        mutedHere ? IM_COL32(255, 170, 40, 255) : badges.chatState == 1 ? IM_COL32(70, 255, 130, 255) : badges.chatState == 2 ? IM_COL32(255, 170, 40, 255) : IM_COL32(150, 155, 170, 255), mutedHere || badges.chatState != 1);
                    ImGui::Dummy(ImVec2(sz, sz));
                    if (mutedHere && ImGui::IsItemHovered()) TipShow("You muted their text chat");
                    else if (ImGui::IsItemHovered()) TipShow("%s", badges.chatState == 1 ? "Text chat is ON (Pro build)" : badges.chatState == 2 ? "Text chat is turned OFF (Pro build)" : "No text chat: original mod, no mod, or not connected");
                    bool st = member.self ? VoiceChat::chatSendMuted.load() : ((blockedBits | tempBits) & 2) != 0;
                    const std::string tip = member.self ? "Mute my text: your messages are not sent (you still see theirs) and Pro opponents see that your chat is off. Same as the 'Mute / unmute MY text chat' key (Voice, Effects & Text tab). Lasts until you restart the game."
                                                        : oppTip(2, "text chat", st);
                    if (MuteBox("##mt", st, consoleOpp || (!member.self && (blockedBits & 2)), tip, scale)) { if (member.self) SetMyTextMute(st); else TableSetMute(pid, whoName, 2, st); }
                }
                ImGui::TableSetColumnIndex(5);
                {   // camera status (Pro build): feature on / off
                    const auto badges = BadgesFor(member.self, p, now);
                    const ImVec2 at = ImGui::GetCursorScreenPos(); const float sz = 26 * scale;
                    const bool on = badges.camState == 1;
                    const bool noDevice = false;
                    DrawCamIcon(ImGui::GetWindowDrawList(), ImVec2(at.x + sz * .5f, at.y + sz * .5f + 2 * scale), sz,
                        on ? (noDevice ? IM_COL32(255, 170, 40, 255) : IM_COL32(70, 255, 130, 255)) : IM_COL32(150, 155, 170, 255), !on);
                    ImGui::Dummy(ImVec2(sz, sz));
                    if (ImGui::IsItemHovered()) TipShow("%s", member.self ? (on ? "Your camera feature is ON (F3 turns it off)" : "Your camera feature is OFF (F3 turns it on)") :
                        on ? "Their camera feature is ON (Pro build)" : badges.flagsKnown ? "Their camera feature is OFF (Pro build)" : "No camera: original mod, no mod, or not connected");
                }
                {
                    bool st = member.self ? (VoiceChat::camMaster.load() && !VoiceChat::camMyOn.load()) : ((blockedBits | tempBits) & 4) != 0;
                    const bool camsOff = member.self && !VoiceChat::camMaster.load();
                    const std::string tip = member.self ? (camsOff ? "Cameras are off (master switch, F3). Turn them on first." : "Turn my camera off: opponents stop seeing it. Same as the 'my camera' key. Lasts until you change it.")
                                                        : oppTip(4, "camera", st);
                    if (MuteBox("##mc", st, camsOff || consoleOpp || (!member.self && (blockedBits & 4)), tip, scale)) { if (member.self) ToggleMyCam(); else TableSetMute(pid, whoName, 4, st); }
                }
                ImGui::TableSetColumnIndex(6);
                if (!member.self && pid) {
                    bool all = ((blockedBits | tempBits | (preference.is_mute ? 1 : 0)) & 7) == 7;
                    if (MuteBox("##ma", all, blockedBits == 7, blockedBits == 7 ? "All three are blocked (voice, text, camera). Remove them from the block list (Extras tab > PEOPLE: FRIENDS, MATCH HISTORY, STREAMER MODE) to change it."
                        : "Mute all: their voice, text chat and camera, just for you. Untick to unmute all three. Your block list is not changed.", scale))
                        TableSetMute(pid, whoName, 7, all);
                } else if (member.self) ImGui::TextDisabled("-");
                ImGui::TableSetColumnIndex(7);
                if (!member.self && pid) {
                    bool till = VoiceChat::TempMuteUntilRestart(pid);
                    ImGui::BeginDisabled(!(tempBits));
                    bool c = MuteBox("##mu", till, !tempBits, "Muted till: untick (default) = mutes end when the next match loads. Tick = they stay muted until you restart Tekken. Only for mutes made with these boxes; nothing is saved.", scale);
                    ImGui::EndDisabled();
                    if (c) VoiceChat::TempMuteSetUntilRestart(pid, till);
                } else if (member.self) ImGui::TextDisabled("-");
                ImGui::TableSetColumnIndex(8);   // Mic Volume: their volume for me (0-200%) + Reset, and the live level meter under it
                if (member.self) {   // my row: the SAME setting as "Microphone gain" in AUDIO SETTINGS (0-400%)
                    int gain = VoiceChat::microphoneGain.load();
                    ImGui::SetNextItemWidth(-1);
                    if (ImGui::SliderInt("##micgainrow", &gain, 0, 400, "%d%%")) VoiceChat::microphoneGain = gain;
                    if (ImGui::IsItemDeactivatedAfterEdit()) SaveAllSettings();
                    if (ImGui::IsItemHovered()) TipShow("Your microphone gain: 0-400%% (100%% = original level). Same setting as \"Microphone gain\" in AUDIO SETTINGS, so moving one moves the other. Higher gain can clip loud speech.");
                    if (ImGui::SmallButton("Reset##micgainrow")) { VoiceChat::microphoneGain = 100; SaveAllSettings(); }
                    if (ImGui::IsItemHovered()) TipShow("Reset your microphone gain to 100%%");
                    ImGui::SameLine();
                    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 4 * scale);
                } else {
                    ImGui::BeginDisabled(!p.steamId);
                    ImGui::SetNextItemWidth(-1);
                    if (ImGui::SliderInt("##volume", &preference.volume, 0, 400, "%d%%")) VoiceChat::peerPreferences.Set(p.steamId, preference);
                    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) TipShow("Their volume for you: 0-400%% (100%% = normal, above 100%% boosts a quiet player; very high values can distort). Only for you; nobody else hears the change.");
                    if (ImGui::SmallButton("Reset##volume")) { preference.volume = 100; VoiceChat::peerPreferences.Set(p.steamId, preference); }
                    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) TipShow("Reset this player's volume to 100%%");
                    ImGui::EndDisabled();
                    ImGui::SameLine();
                    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 4 * scale);
                }
                ImGui::PushStyleColor(ImGuiCol_PlotHistogram, ImVec4(.25f, .9f, .5f, 1));
                ImGui::ProgressBar(std::clamp(rowLevel, 0.0f, 1.0f), ImVec2(-1, 10 * scale), "");
                ImGui::PopStyleColor();
                if (ImGui::IsItemHovered()) TipShow("%s", member.self ? "Your microphone level right now." : "How loud this player is right now (before your volume setting).");
                ImGui::TableSetColumnIndex(9);   // Note: the same note as in the Extras tab > PEOPLE list (match history file)
                if (member.self || !friendKey) ImGui::TextDisabled("-");
                else {
                    static uint64_t noteEditKey = 0; static char noteBuf[121]; static bool noteFocus = false;
                    const std::string saved = PlayerNoteGet(friendKey);
                    const float isz = 20 * scale;
                    if (noteEditKey != friendKey) {
                        if (saved.empty()) ImGui::TextDisabled("No note");
                        else {
                            ImGui::TextUnformatted(Ex.streamer ? "(hidden: streamer mode)" : saved.c_str());
                            if (!Ex.streamer && ImGui::IsItemHovered()) TipShow("%s", saved.c_str());
                        }
                        if (NoteIconButton("##ne", 2, isz, saved.empty() ? "Add a note about this player.\nSaved in your match history (Extras tab > PEOPLE: FRIENDS, MATCH HISTORY, STREAMER MODE). Only you see it." : "Edit this note.\nIt is the same note as in the Extras tab > PEOPLE list.")) {
                            noteEditKey = friendKey; snprintf(noteBuf, sizeof(noteBuf), "%s", saved.c_str()); noteFocus = true;
                        }
                        if (!saved.empty()) {
                            ImGui::SameLine();
                            if (NoteIconButton("##nd", 3, isz, "Delete this note (it is removed from the Extras tab > PEOPLE list too).")) PlayerNoteSet(friendKey, consoleRow, member.platform, whoName, member.platformId, "");
                        }
                    } else {
                        if (noteFocus) { ImGui::SetKeyboardFocusHere(); noteFocus = false; }
                        ImGui::SetNextItemWidth(-1);
                        bool save = ImGui::InputTextWithHint("##noteedit", "Write a note...", noteBuf, sizeof(noteBuf), ImGuiInputTextFlags_EnterReturnsTrue);
                        if (ImGui::IsItemHovered()) TipShow("Up to 120 characters. Enter or the tick saves it, the cross cancels.");
                        if (NoteIconButton("##ns", 0, isz, "Save the note (goes into the Extras tab > PEOPLE: FRIENDS, MATCH HISTORY, STREAMER MODE list). Saving an empty note deletes it.")) save = true;
                        ImGui::SameLine();
                        const bool cancel = NoteIconButton("##nc", 1, isz, "Cancel: keep the old note.");
                        if (save) { PlayerNoteSet(friendKey, consoleRow, member.platform, whoName, member.platformId, noteBuf); noteEditKey = 0; }
                        else if (cancel) noteEditKey = 0;
                    }
                }
                ImGui::PopID();
            }
            ImGui::EndTable();
        }
        ImGui::PopID();   // layout generation
        {   // one summary line (replaces the old tip)
            int mutedN = 0, speakN = 0;
            for (const auto& m : rows) { if (isMutedRow(m)) ++mutedN; if (!m.self && levelOf(m) > 0.06f) ++speakN; }
            ImGui::TextDisabled("%d of %d players shown  |  you muted %d  |  %d speaking now  |  right-click a title to hide columns%s", static_cast<int>(order.size()), static_cast<int>(rows.size()), mutedN, speakN, hiddenN ? (std::string("  |  ") + std::to_string(hiddenN) + " hidden (muted)").c_str() : "");
        }
        ImGui::PopStyleVar(3);
        const auto error = VoiceChat::peerPreferences.Error();
        if (!error.empty()) ImGui::TextWrapped("%s", error.c_str());
    }

    // Small picture tabs, one per other player (opponent in a match, everybody in a lobby): how THAT player sounds to you.
    // Local only, lasts for this game session, off until you switch it on for a player. It adds to the global listening settings above.
    // Editor for one player's custom listening (used for lobby players; an opponent with custom settings shows it too).
    static void DrawPeerFxEditor(uint64_t id, const std::string& who) {
        auto s = VoiceChat::peerFx.Get(id);
        ImGui::PushID(static_cast<int>(id & 0x7fffffff));
        bool changed = false;
        bool on = s.on;
        if (ImGui::Checkbox("Customise their voice effects", &on)) { s.on = on; changed = true; }
        if (ImGui::IsItemHovered()) TipShow("Off (default): this player sounds like everybody else.\nOn: the settings below change only how %s sounds to you.\nOnly you hear this. It lasts until you close the game and follows the player if they become your opponent.", who.c_str());
        ImGui::BeginDisabled(!s.on);
        ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x * .60f);
        if (ImGui::BeginCombo("Voice preset##pp", VoiceChat::fx::kPresets[std::clamp(s.preset, 0, VoiceChat::fx::kPresetCount - 1)].name)) {
            for (int i = 0; i < VoiceChat::fx::kPresetCount; ++i) if (ImGui::Selectable(VoiceChat::fx::kPresets[i].name, i == s.preset)) {
                const auto& r = VoiceChat::fx::kPresets[i];
                s.preset = i; s.pitch = r.pitch; s.eqLow = r.low; s.eqMid = r.mid; s.eqHigh = r.high; s.effect = r.effect; s.mix = r.mix; changed = true;
            }
            ImGui::EndCombo();
        }
        if (ImGui::IsItemHovered()) TipShow("Make this player sound like a robot, a giant, a chipmunk... Clean = off. Only you hear it.");
        if (ImGui::SliderInt("Pitch##pp", &s.pitch, -100, 100, "%d")) changed = true;
        if (ImGui::IsItemHovered()) TipShow("0 = normal. -100 = one octave lower, +100 = one octave higher.");
        if (ImGui::SliderInt("Low##pp", &s.eqLow, -12, 12, "%+d dB")) changed = true;
        if (ImGui::SliderInt("Medium##pp", &s.eqMid, -12, 12, "%+d dB")) changed = true;
        if (ImGui::SliderInt("High##pp", &s.eqHigh, -12, 12, "%+d dB")) changed = true;
        if (ImGui::Combo("Noise reduction##pp", &s.noise, VoiceChat::fx::kNoiseNames, VoiceChat::fx::kNoiseLevels)) changed = true;
        if (ImGui::IsItemHovered()) TipShow("Reduces steady background noise (fans, hiss) in this player's voice.");
        if (s.effect != VoiceChat::fx::EffNone && ImGui::SliderInt("Effect amount##pp", &s.mix, 0, 100, "%d%%")) changed = true;
        ImGui::PopItemWidth();
        ImGui::EndDisabled();
        if (ImGui::Button("Reset this player##pp")) { VoiceChat::peerFx.Clear(id); changed = false; }
        if (ImGui::IsItemHovered()) TipShow("Puts this player back to normal (custom listening off).");
        ImGui::SameLine();
        if (ImGui::Button("Reset all players##pp")) { VoiceChat::peerFx.ClearAll(); changed = false; }
        if (ImGui::IsItemHovered()) TipShow("Switches custom listening off for every player.");
        if (changed) VoiceChat::peerFx.Set(id, s);
        ImGui::PopID();
    }
    // Who is the opponent right now (0 = none / lobby), and everybody else we can tab through. Rescanned every frame, so a new loading
    // screen simply re-sorts people: the opponent gets the opponent-only section, the rest become tabs.
    struct ListeningWho { uint64_t opponent = 0; std::vector<VoiceChat::LoungeMemberView> rows; bool lounge = false; };
    static ListeningWho ScanListening() {
        ListeningWho w;
        VoiceChat::LoungeView lounge; VoiceChat::PeerView peer, local; VoiceChat::MatchVoicePair pair;
        { std::lock_guard lock(VoiceChat::presentationMutex); lounge = VoiceChat::loungeView; peer = VoiceChat::peerView; local = VoiceChat::localView; pair = VoiceChat::matchVoicePair; }
        const auto now = GetTickCount64();
        w.lounge = VoiceChat::FreshLounge(lounge, now);
        if (!w.lounge && pair.present && pair.remote) w.opponent = pair.remote;
        for (const auto& r : VoiceChat::VoiceParticipantRows(lounge, peer, local, now)) if (!r.self && r.peer.steamId) w.rows.push_back(r);
        return w;
    }
    static std::string PlayerLabel(const VoiceChat::LoungeMemberView& m) { return HideName(m.peer.gameName.empty() ? m.peer.name : m.peer.gameName); }
    static void DrawOpponentOnlyHeader(const ListeningWho& w, float scale) {
        const VoiceChat::LoungeMemberView* opp = nullptr;
        for (const auto& r : w.rows) if (r.peer.steamId == w.opponent) opp = &r;
        const float pic = 40 * scale;
        const ImVec2 at = ImGui::GetCursorScreenPos();
        if (opp) DrawAvatar(ImGui::GetWindowDrawList(), at, pic, opp->peer.avatar);
        else ImGui::GetWindowDrawList()->AddRectFilled(at, ImVec2(at.x + pic, at.y + pic), IM_COL32(45, 47, 58, 255), 3 * scale);
        ImGui::Dummy(ImVec2(pic, pic));
        ImGui::SameLine();
        ImGui::BeginGroup();
        ImGui::TextUnformatted("OPPONENT ONLY");
        if (ImGui::IsItemHovered()) TipShow("The voice settings right below change only how your current opponent sounds to you.\nIn a lobby there is no opponent: everybody is in the OTHER PLAYERS tabs further down.");
        ImGui::TextDisabled("%s", opp ? PlayerLabel(*opp).c_str() : "No opponent right now");
        ImGui::EndGroup();
    }
    static void DrawOtherPlayersTabs(const ListeningWho& w, float scale) {
        std::vector<const VoiceChat::LoungeMemberView*> others;
        for (const auto& r : w.rows) if (r.peer.steamId != w.opponent) others.push_back(&r);
        ImGui::Separator();
        ImGui::TextUnformatted("OTHER PLAYERS");
        if (ImGui::IsItemHovered()) TipShow("Pick a player's picture, then change how only THEY sound to you (voice preset, pitch, equalizer, noise reduction).\nOnly you hear this; it lasts until you close the game.");
        if (others.empty()) { ImGui::TextDisabled("Other lobby players appear here as small picture tabs."); return; }
        static uint64_t selected = 0;
        if (std::none_of(others.begin(), others.end(), [&](const auto* m) { return m->peer.steamId == selected; })) selected = others.front()->peer.steamId;
        const float tab = 34 * scale;
        const int perRow = (std::max)(1, static_cast<int>(ImGui::GetContentRegionAvail().x / (tab + 6 * scale)));
        const VoiceChat::LoungeMemberView* current = nullptr;
        for (size_t i = 0; i < others.size(); ++i) {
            const auto& m = *others[i];
            if (i % perRow) ImGui::SameLine(0, 6 * scale);
            ImGui::PushID(static_cast<int>(i));
            const ImVec2 at = ImGui::GetCursorScreenPos();
            auto* draw = ImGui::GetWindowDrawList();
            DrawAvatar(draw, at, tab, m.peer.avatar);
            if (ImGui::InvisibleButton("##ptab", ImVec2(tab, tab))) selected = m.peer.steamId;
            const bool sel = m.peer.steamId == selected;
            if (sel) current = &m;
            draw->AddRect(ImVec2(at.x - 1, at.y - 1), ImVec2(at.x + tab + 1, at.y + tab + 1), sel ? IM_COL32(90, 170, 255, 255) : IM_COL32(60, 62, 75, 255), 2 * scale, 0, sel ? 3.0f : 1.0f);
            if (VoiceChat::peerFx.Get(m.peer.steamId).on) draw->AddCircleFilled(ImVec2(at.x + tab - 5 * scale, at.y + 5 * scale), 4 * scale, IM_COL32(90, 255, 140, 255));
            if (ImGui::IsItemHovered()) TipShow("%s%s", PlayerLabel(m).c_str(), VoiceChat::peerFx.Get(m.peer.steamId).on ? "\nCustom listening: ON" : "");
            ImGui::PopID();
        }
        if (!current) return;
        const std::string who = PlayerLabel(*current);
        ImGui::Text("Settings for: %s", who.c_str());
        DrawPeerFxEditor(current->peer.steamId, who);
    }

    // ---------------------------------------------------------------- update check
    // Runs only when the button is pressed, on its own short-lived thread. Never touches voice or game threads.
    static std::atomic<int> updateState{0};   // 0 idle, 1 checking, 2 up to date, 3 available, 4 failed, 5 not configured
    static std::mutex updateMutex;
    static std::string updateLatest, updateNotes, updateWhen;   // updateWhen: local time of the last finished check
    static uint64_t updateBadgeUntil = 0;   // preview of the little star on the UPDATES button (10 s)
    static std::vector<int> ParseVersion(const std::string& text) {
        std::vector<int> parts; size_t i = 0;
        while (i < text.size() && !std::isdigit(static_cast<unsigned char>(text[i]))) ++i;
        while (i < text.size() && parts.size() < 4) {
            if (!std::isdigit(static_cast<unsigned char>(text[i]))) break;
            int v = 0; while (i < text.size() && std::isdigit(static_cast<unsigned char>(text[i]))) { v = (std::min)(v * 10 + (text[i] - '0'), 100000); ++i; }
            parts.push_back(v);
            if (i < text.size() && text[i] == '.') ++i; else break;
        }
        return parts;
    }
    static bool Newer(const std::vector<int>& a, const std::vector<int>& b) { // a newer than b
        for (size_t i = 0; i < (std::max)(a.size(), b.size()); ++i) {
            const int x = i < a.size() ? a[i] : 0, y = i < b.size() ? b[i] : 0;
            if (x != y) return x > y;
        }
        return false;
    }
    static bool HttpsGet(const std::string& url, std::string& body) {
        std::wstring wide(url.begin(), url.end());
        URL_COMPONENTSW parts{}; parts.dwStructSize = sizeof(parts);
        wchar_t host[256]{}, path[2048]{};
        parts.lpszHostName = host; parts.dwHostNameLength = 255; parts.lpszUrlPath = path; parts.dwUrlPathLength = 2047;
        if (!WinHttpCrackUrl(wide.c_str(), 0, 0, &parts) || parts.nScheme != INTERNET_SCHEME_HTTPS) return false;
        HINTERNET session = WinHttpOpen(L"T8-VoiceOfDestructionPro-update-check", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, nullptr, nullptr, 0);
        if (!session) return false;
        WinHttpSetTimeouts(session, 5000, 5000, 5000, 8000);
        bool ok = false;
        if (HINTERNET connect = WinHttpConnect(session, host, parts.nPort, 0)) {
            std::wstring target = std::wstring(path) + std::wstring(parts.lpszExtraInfo ? parts.lpszExtraInfo : L"", parts.lpszExtraInfo ? parts.dwExtraInfoLength : 0);
            if (HINTERNET request = WinHttpOpenRequest(connect, L"GET", target.c_str(), nullptr, nullptr, nullptr, WINHTTP_FLAG_SECURE)) {
                if (WinHttpSendRequest(request, L"User-Agent: T8-VoiceOfDestructionPro\r\n", static_cast<DWORD>(-1), nullptr, 0, 0, 0) &&
                    WinHttpReceiveResponse(request, nullptr)) {
                    DWORD status = 0, size = sizeof(status);
                    WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, nullptr, &status, &size, nullptr);
                    if (status == 200) {
                        ok = true; char buffer[4096]; DWORD read = 0;
                        while (body.size() < 262144 && WinHttpReadData(request, buffer, sizeof(buffer), &read) && read) body.append(buffer, read);
                    }
                }
                WinHttpCloseHandle(request);
            }
            WinHttpCloseHandle(connect);
        }
        WinHttpCloseHandle(session);
        return ok;
    }
    static void StartUpdateCheck() {
        int expected = updateState.load();
        if (expected == 1) return;
        if (globals::updateCheckUrl.empty()) { updateState = 5; return; }
        updateState = 1;
        const std::string url = globals::updateCheckUrl, current = globals::appVersion;
        std::thread([url, current]() {
            std::string body;
            if (!HttpsGet(url, body)) { updateState = 4; return; }
            std::string version = body;
            const auto tag = body.find("\"tag_name\"");   // GitHub releases API
            if (tag != std::string::npos) {
                const auto q1 = body.find('"', body.find(':', tag) + 1);
                const auto q2 = q1 == std::string::npos ? q1 : body.find('"', q1 + 1);
                if (q2 != std::string::npos) version = body.substr(q1 + 1, q2 - q1 - 1);
            }
            const auto latest = ParseVersion(version);
            if (latest.empty()) { updateState = 4; return; }
            std::string text = "v";
            for (size_t i = 0; i < latest.size(); ++i) text += (i ? "." : "") + std::to_string(latest[i]);
            std::string notes;   // release notes (GitHub "body"), first ~300 characters, for the optional update pop-up
            if (const auto bodyAt = body.find("\"body\""); bodyAt != std::string::npos) {
                const auto q = body.find('"', body.find(':', bodyAt) + 1);
                for (size_t i = q == std::string::npos ? body.size() : q + 1; i < body.size() && notes.size() < 300; ++i) {
                    char c = body[i];
                    if (c == '"') break;
                    if (c == '\\' && i + 1 < body.size()) { const char n = body[++i]; c = n == 'n' ? '\n' : n == 'r' ? ' ' : n == 't' ? ' ' : n; if (c == 'u') { i += 4; c = '?'; } }
                    notes += c;
                }
            }
            { char when[32] = ""; const std::time_t tt = std::time(nullptr); std::tm lt{}; localtime_s(&lt, &tt); std::strftime(when, sizeof when, "%H:%M", &lt);
              std::lock_guard lock(updateMutex); updateLatest = text; updateNotes = notes; updateWhen = when; }
            updateState = Newer(latest, ParseVersion(current)) ? 3 : 2;
        }).detach();
    }
    static bool UpdateBadgeShown(uint64_t now) {   // the little star on the UPDATES button
        if (now < updateBadgeUntil) return true;
        if (!Ex.updateBadge || updateState.load() != 3) return false;
        std::string v; { std::lock_guard lock(updateMutex); v = updateLatest; }
        return v.empty() || v != Ex.updateSkip;
    }
    static void AudioLogTick(uint64_t now);   // defined with the Audio state section
    static bool TileFightPair(const VoiceChat::MatchVoicePair& p, uint64_t now) {   // a 1v1 fight with an identified opponent: a PC player (both Steam IDs known) OR a console player (no Steam ID, but the verified opponent record is present)
        return VoiceChat::FreshMatchVoicePair(p, now) || (p.present && now >= p.presentAt && now - p.presentAt < 500);
    }
    static std::string TileStatusText() {   // "why is my preview tile not showing?": the first condition that is not met right now
        if (!Ex.tileAlways) return {};
        VoiceChat::PeerView peer; VoiceChat::MatchVoicePair pair; bool lounge = false; const auto now = GetTickCount64();
        { std::lock_guard lock(VoiceChat::presentationMutex); peer = VoiceChat::peerView; pair = VoiceChat::matchVoicePair; lounge = VoiceChat::FreshLounge(VoiceChat::loungeView, now); }
        if (peer.connected) return "Tile status: your opponent has a voice mod, so the real tile is used.";
        if (!TileFightPair(pair, now)) return "Tile status: waiting for an online 1v1 opponent. Offline practice and CPU fights have none, so nothing shows there.";
        if (pair.steam && (!pair.since || now < pair.since || now - pair.since < 8000)) return "Tile status: waiting for the loading-screen check (about 8 seconds after the opponent is found).";
        if (VoiceChat::localPlayerSlot.load() < 0) return "Tile status: waiting for the game to tell the mod which side you are on.";
        return lounge ? "Tile status: showing (you are in a lobby or room)." : "Tile status: showing.";
    }
    static void SlowNote(const char* name, double ms);   // defined after ExtrasUI.h (the slow-step log lives there)
    struct HudSlow { const char* n; std::chrono::steady_clock::time_point t0 = std::chrono::steady_clock::now(); explicit HudSlow(const char* x) : n(x) {} ~HudSlow() { SlowNote(n, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count()); } };
    // Why my tile is (not) drawn right now: set by DrawVoiceHUD (a pointer and three numbers per frame, nothing more), shown in Diagnostics, and written to the log when it changes (at most once every 2 s).
    static const char* tileWhy = "not checked yet"; static float tileDbgX = -1.0f, tileDbgY = -1.0f; static int tileDbgSide = -1;
    static void TileWhySet(const char* why, uint64_t now) {
        static const char* last = nullptr; static uint64_t lastAt = 0;
        tileWhy = why;
        if (why != last && (now - lastAt >= 2000 || !lastAt) && Ex.tileAlways) { last = why; lastAt = now; console::AddLog(std::format("[Tile] {} (side {}, at {:.0f},{:.0f})", why, tileDbgSide, tileDbgX, tileDbgY)); }
    }
    static std::string TileDiagText() { return std::string("My tile: ") + (Ex.tileAlways ? "'show even if my opponent has no mod' ON" : "'show even if my opponent has no mod' off") + " | now: " + tileWhy + " | side " + std::to_string(tileDbgSide) + " | at " + std::to_string(static_cast<int>(tileDbgX)) + "," + std::to_string(static_cast<int>(tileDbgY)); }
    static void DrawVoiceHUD(const ImGuiIO& io, ImFont* font) {
        { HudSlow sgA("  part: DrawVoiceHUD audio log tick"); AudioLogTick(GetTickCount64()); }
        VoiceChat::PeerView peer, local; VoiceChat::MatchVoicePair fightPair;
        { HudSlow sgL("  part: DrawVoiceHUD wait for the voice lock"); std::lock_guard lock(VoiceChat::presentationMutex); peer = VoiceChat::peerView; local = VoiceChat::localView; fightPair = VoiceChat::matchVoicePair; }
        const auto now = GetTickCount64();
        const auto previewUntil = VoiceChat::avatarPreviewUntil.load();
        const bool timedPreview = now < previewUntil;
        const bool preview = timedPreview || (Ex.tilePreviewKeep && isOpen);   // the 10 s button, or the tickbox (menu open)
        if (!preview) {
            std::lock_guard lock(VoiceChat::presentationMutex);
            const bool dummyWanted = Ex.tileAlways && !peer.connected && TileFightPair(fightPair, now);   // a fight with a no-mod opponent in a lobby still gets the preview tile
            if (VoiceChat::FreshLounge(VoiceChat::loungeView, now) && !dummyWanted) { TileWhySet("not drawn: in a lobby / room (the lobby tiles are used)", now); return; }
        }
        static bool wasPreview = false;
        static int dragging = -1;
        static ImVec2 dragOffset{};
        auto& reference = voiceHudReference;
        if (io.DisplaySize.x <= 0 || io.DisplaySize.y <= 0) return;
        const float hudScale = std::min(io.DisplaySize.x / 1920.0f, io.DisplaySize.y / 1080.0f);
        const float scale = std::clamp(io.DisplaySize.y / 1080.0f, .75f, 1.5f);
        const float size = 42 * scale * OverlayScale();
        const float origin = (io.DisplaySize.x - 1920 * hudScale) * .5f;
        float left = origin + reference.x * hudScale, top = reference.y * hudScale;
        if (wasPreview && !preview) {
            console::AddLog(std::format("[Voice preview] Avatar top-left coordinates: P1=({:.1f}, {:.1f}), P2=({:.1f}, {:.1f}), size={:.1f}px, viewport={:.0f}x{:.0f}",
                left, top, io.DisplaySize.x - left - size, top, size, io.DisplaySize.x, io.DisplaySize.y));
            console::AddLog(std::format("[Voice preview] Reference 1920x1080: x={:.2f}, y={:.2f}; P2 mirrored. Position retained for this session.", reference.x, reference.y));
            dragging = -1;
            SaveAllSettings();
        }
        wasPreview = preview;
        const bool liveDrag = !preview && isOpen;   // the real tile can be moved too while the overlay is open (it only changes where I draw it on my own screen; nothing is sent)
        if (preview || liveDrag) {
            if (preview) ImGui::GetIO().MouseDrawCursor = true;
            if (liveDrag) for (int side = 0; side < 2; ++side) { const ImVec2 at(side == 0 ? left : io.DisplaySize.x - left - size, top); if (io.MousePos.x >= at.x && io.MousePos.x <= at.x + size && io.MousePos.y >= at.y && io.MousePos.y <= at.y + size) tileHotFrame = ImGui::GetFrameCount(); }
            if (!sideMenuOpen && ImGui::IsMouseClicked(ImGuiMouseButton_Left) && (preview || !io.WantCaptureMouse)) {
                for (int side = 0; side < 2; ++side) {
                    const ImVec2 at(side == 0 ? left : io.DisplaySize.x - left - size, top);
                    if (io.MousePos.x >= at.x && io.MousePos.x <= at.x + size && io.MousePos.y >= at.y && io.MousePos.y <= at.y + size) {
                        dragging = side;
                        dragOffset = ImVec2(io.MousePos.x - at.x, io.MousePos.y - at.y);
                        break;
                    }
                }
            }
            if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) { if (dragging >= 0 && liveDrag) SaveAllSettings(); dragging = -1; }
            if (dragging >= 0) tileHotFrame = ImGui::GetFrameCount();
            if (dragging >= 0 && ImGui::IsMousePosValid()) {
                const float x = io.MousePos.x - dragOffset.x;
                left = std::clamp(dragging == 0 ? x : io.DisplaySize.x - x - size, 0.0f, std::max(0.0f, io.DisplaySize.x * .5f - size));
                top = std::clamp(io.MousePos.y - dragOffset.y, 0.0f, std::max(0.0f, io.DisplaySize.y - size));
                reference = ImVec2((left - origin) / hudScale, top / hudScale);
            }
        }
        const int phase = preview ? (timedPreview ? static_cast<int>((10000 - (previewUntil - now)) / 2000) : 0) : -1;
        // Preview tile ("show my tile even if my opponent has no mod"): only after the loading-screen voice check has finished (8 s after the opponent record appeared, or at once for console opponents),
        // and only while there is no real voice connection. When the real tile appears (opponent with the original or Pro mod) this one disappears; the option stays ticked.
        const bool dummyTile = !peer.connected && !preview && Ex.tileAlways && TileFightPair(fightPair, now)
            && (!fightPair.steam || (fightPair.since && now >= fightPair.since && now - fightPair.since >= 8000));
        if ((!peer.connected && !preview && !dummyTile) || io.DisplaySize.x <= 0 || io.DisplaySize.y <= 0) {
            TileWhySet(!Ex.tileAlways ? "not drawn: no opponent with a voice mod and the option is off" : !TileFightPair(fightPair, now) ? "not drawn: no online 1v1 opponent found yet" : "not drawn: waiting for the 8 s loading-screen check", now);
            return;
        }
        const int localSlot = SideFor(kSideTile, preview ? globals::previewSide : -1);   // Auto: my real side (previews: the preview side); a chosen side always wins
        tileDbgSide = localSlot;
        if (localSlot < 0) { TileWhySet("not drawn: my side is not known yet", now); return; } // Wait for a known game side rather than mislabel players.
        if (dummyTile) {   // the preview tile's green glow: level read from Windows (no stream), or the old microphone method for comparison
            HudSlow sgM("  part: DrawVoiceHUD microphone meter start"); if (VoiceChat::micMeterMethod.load() == 1) VoiceChat::RequestBtProbe(now);   // "listener unless Bluetooth": needs to know the microphone type first
            if (VoiceChat::micMeterMethod.load() < 3) VoiceChat::WantMicMeter(now); else VoiceChat::micOpenMicUntil = now + 1500;
        }
        if (!font) font = ImGui::GetFont();
        auto* draw = ImGui::GetForegroundDrawList();
        const auto preference = VoiceChat::peerPreferences.Get(peer.steamId);
        ImVec2 selfAt(-1.0f, -1.0f);
        for (int side = 0; side < 2; ++side) {
            const bool self = VoiceChat::IsLocalHudSlot(side, localSlot);
            if (!self && !peer.connected && !preview) continue;   // no mod on the other side: only my own tile (when the option is on)
            const ImVec2 at(side == 0 ? left : io.DisplaySize.x - left - size, top);
            if (self) { selfAt = at; tileDbgX = at.x; tileDbgY = at.y; }
            const bool known = preview ? phase != 4 : self || (VoiceChat::remoteMicState.load() >= 0 && (VoiceChat::remoteMicStateAt.load() > now || now - VoiceChat::remoteMicStateAt.load() < 2500));
            const bool muted = preview ? phase == 2 : self ? (!VoiceChat::voiceEnabled || VoiceChat::microphoneMuted || VoiceChat::microphoneTest || !(VoiceChat::captureActive || VoiceChat::micMeterActive)) : known && VoiceChat::remoteMicState.load() == 1;
            const bool blocked = preview ? phase == 3 : !self && (preference.is_mute || preference.volume == 0 || !VoiceChat::voiceEnabled);
            const auto spoke = self ? VoiceChat::localSpokeAt.load() : VoiceChat::remoteSpokeAt.load();
            VoiceBadges badges;
            if (preview) badges.chatState = phase <= 1 ? 1 : phase <= 3 ? 2 : 0;   // preview cycles the text-chat icon too: on, on, off, off, no Pro build
            else badges = BadgesFor(self, self ? local : peer, now);
            const bool shownMuted = (!preview && !self && badges.flagsKnown) ? badges.micMuted : muted;
            const bool speaking = preview ? phase == 1 : !shownMuted && !blocked && !badges.disabled && spoke && (spoke > now || now - spoke < 180);
            DrawVoiceTile(draw, at, size, font, preview && !self ? VoiceChat::PeerView{} : (self ? local : peer), preview && !self ? false : known, shownMuted, blocked, speaking, false, badges);
        }
        TileWhySet(selfAt.x >= 0.0f ? (preview ? "drawn (preview)" : peer.connected ? "drawn (real tile)" : "drawn (my tile, opponent has no mod)") : "not drawn: no tile for my side", now);
        if (selfAt.x >= 0.0f) SideHoverIcon(kSideTile, "tile", selfAt, ImVec2(selfAt.x + size, selfAt.y + size));   // the menu is open: a small side icon appears above my tile when the mouse is near
    }

    static void AtomicCombo(const char* label, std::atomic<int>& value, const char* const* names, int count, const char* tip) {
        const int current = std::clamp(value.load(), 0, count - 1);
        if (ImGui::BeginCombo(label, names[current])) {
            for (int i = 0; i < count; ++i)
                if (ImGui::Selectable(names[i], i == current)) { value = i; SaveAllSettings(); }
            ImGui::EndCombo();
        }
        if (tip && ImGui::IsItemHovered()) TipShow("%s", tip);
    }
    static std::string JoinInts(const std::vector<int>& v) {
        std::string out;
        for (size_t i = 0; i < v.size(); ++i) out += (i ? "," : "") + std::to_string(v[i]);
        return out;
    }
    static bool SplitInts(const std::string& text, size_t count, std::vector<int>& out) {
        out.clear(); size_t i = 0;
        while (i < text.size() && out.size() <= count) {
            size_t e = text.find(',', i); if (e == std::string::npos) e = text.size();
            try { out.push_back(std::stoi(text.substr(i, e - i))); } catch (...) { return false; }
            i = e + 1;
        }
        return out.size() == count;
    }
    static void ResetListening() {
        VoiceChat::rxPitch = 0; VoiceChat::rxEqLow = 0; VoiceChat::rxEqMid = 0; VoiceChat::rxEqHigh = 0; VoiceChat::rxNoise = 0;
        VoiceChat::rxPreset = 0; VoiceChat::rxEffect = 0; VoiceChat::rxEffectMix = 100; VoiceChat::rxEq = 0; VoiceChat::rxLimiter = false;
    }
    // Everything on the Voice & Effects tab except device choices and hotkeys.
    static constexpr size_t kVoiceSlotFields = 28;   // slots saved with 26 fields (before outgoing tone / loud guard) still load
    static std::string VoiceTabText() {
        namespace V = VoiceChat;
        return JoinInts({V::microphoneGain.load(), V::micAutoGain.load(), V::micOpponentAutoGain.load(), V::micVoicePreset.load(),
            V::micPitch.load(), V::micEqLow.load(), V::micEqMid.load(), V::micEqHigh.load(), V::micEffect.load(), V::micEffectMix.load(),
            V::micNoiseReduction.load(), V::micGate.load(), V::micLowCut.load(), V::micLimiter.load() ? 1 : 0, V::rxEq.load(),
            V::rxLimiter.load() ? 1 : 0, V::pttEnabled.load() ? 1 : 0, V::pttHoldMs.load(), V::rxPreset.load(), V::rxPitch.load(),
            V::rxEqLow.load(), V::rxEqMid.load(), V::rxEqHigh.load(), V::rxNoise.load(), V::rxEffect.load(), V::rxEffectMix.load(), V::micTone.load(), V::micLoudGuard.load()});
    }
    static bool ApplyVoiceTabText(const std::string& text) {
        namespace V = VoiceChat;
        std::vector<int> v;
        if (!SplitInts(text, kVoiceSlotFields, v)) {
            if (!SplitInts(text, 26, v)) return false;
            v.push_back(0); v.push_back(0);
        }
        const auto c = [](int x, int lo, int hi) { return std::clamp(x, lo, hi); };
        const int effects = static_cast<int>(V::fx::EffCount) - 1;
        V::microphoneGain = c(v[0], 0, 400); V::micAutoGain = c(v[1], 0, V::fx::kAutoGainLevels - 1);
        V::micOpponentAutoGain = c(v[2], 0, V::fx::kAutoGainLevels - 1); V::micVoicePreset = c(v[3], 0, V::fx::kPresetCount - 1);
        V::micPitch = c(v[4], -100, 100); V::micEqLow = c(v[5], -12, 12); V::micEqMid = c(v[6], -12, 12); V::micEqHigh = c(v[7], -12, 12);
        V::micEffect = c(v[8], 0, effects); V::micEffectMix = c(v[9], 0, 100); V::micNoiseReduction = c(v[10], 0, V::fx::kNoiseLevels - 1);
        V::micGate = c(v[11], 0, V::fx::kGateLevels - 1); V::micLowCut = c(v[12], 0, V::fx::kLowCutLevels - 1); V::micLimiter = v[13] != 0;
        V::rxEq = c(v[14], 0, V::fx::kRxEqLevels - 1); V::rxLimiter = v[15] != 0; V::pttEnabled = v[16] != 0; V::pttHoldMs = c(v[17], 0, 1000);
        V::rxPreset = c(v[18], 0, V::fx::kPresetCount - 1); V::rxPitch = c(v[19], -100, 100);
        V::rxEqLow = c(v[20], -12, 12); V::rxEqMid = c(v[21], -12, 12); V::rxEqHigh = c(v[22], -12, 12);
        V::rxNoise = c(v[23], 0, V::fx::kNoiseLevels - 1); V::rxEffect = c(v[24], 0, effects); V::rxEffectMix = c(v[25], 0, 100);
        V::micTone = c(v[26], 0, V::fx::kMicToneLevels - 1); V::micLoudGuard = c(v[27], 0, V::fx::kLoudGuardLevels - 1);
        return true;
    }
    // Everything on the Latency & Diagnostics tab except the debug-log switch.
    static constexpr size_t kDiagSlotFields = 20;   // slots saved with 17 fields still load
    static std::string DiagTabText() {
        return JoinInts({globals::jitterStartDelayMs, globals::jitterStaleTimeoutMs, globals::identityPollIntervalMs, globals::overlayScalePercent,
            globals::menuScalePercent, globals::menuTransparencyPercent, globals::uiTheme, globals::notifyVoice ? 1 : 0, globals::notifyCorner,
            globals::notifySeconds, static_cast<int>(std::lround(voiceHudReference.x)), static_cast<int>(std::lround(voiceHudReference.y)),
            globals::swapTileSides ? 1 : 0, globals::matchupIconEnabled ? 1 : 0, globals::matchupIconYPercent, globals::matchupIconXPercent,
            globals::previewSide, VoiceChat::researchScanEnabled.load() ? 1 : 0, globals::earlyIconYPercent, globals::earlyIconXPercent});
    }
    static bool ApplyDiagTabText(const std::string& text) {
        std::vector<int> v;
        if (!SplitInts(text, kDiagSlotFields, v)) {
            if (!SplitInts(text, 17, v)) return false;
            v.push_back(1); v.push_back(6); v.push_back(50);
        }
        const auto c = [](int x, int lo, int hi) { return std::clamp(x, lo, hi); };
        globals::jitterStartDelayMs = c(v[0], 10, 100); globals::jitterStaleTimeoutMs = c(v[1], 40, 500); globals::identityPollIntervalMs = c(v[2], 25, 250);
        globals::overlayScalePercent = c(v[3], 10, 500); const int size = c(v[4], 10, 500); globals::menuScalePercent = SnapMenuSize(size);
        globals::menuTransparencyPercent = c(v[5], 0, 100); globals::uiTheme = c(v[6], 0, kThemeCount - 1); globals::notifyVoice = v[7] != 0;
        globals::notifyCorner = c(v[8], 0, 3); globals::notifySeconds = c(v[9], 2, 15);
        voiceHudReference = ImVec2(static_cast<float>(c(v[10], 0, 960)), static_cast<float>(c(v[11], 0, 1080)));
        globals::swapTileSides = v[12] != 0; globals::matchupIconEnabled = v[13] != 0; globals::matchupIconYPercent = c(v[14], 5, 90);
        globals::matchupIconXPercent = c(v[15], 0, 100); globals::previewSide = c(v[16], 0, 1);
        VoiceChat::researchScanEnabled = v[17] != 0; globals::earlyIconYPercent = c(v[18], 5, 90); globals::earlyIconXPercent = c(v[19], 0, 100);
        return true;
    }
    static void DrawSlotSection(const char* header, std::string (&slots)[3], std::string (*capture)(), bool (*apply)(const std::string&)) {
        if (!ImGui::CollapsingHeader(header)) return;
        ImGui::TextDisabled("Save every option on this tab into a slot, then load it back later. Other tabs are not affected.");
        for (int slot = 0; slot < 3; ++slot) {
            ImGui::PushID(slot);
            ImGui::Text("Slot %d: %s", slot + 1, slots[slot].empty() ? "(empty)" : "saved");
            ImGui::SameLine();
            if (ImGui::SmallButton("Save current")) { slots[slot] = capture(); SaveAllSettings(); }
            ImGui::SameLine();
            ImGui::BeginDisabled(slots[slot].empty());
            if (ImGui::SmallButton("Load")) { if (apply(slots[slot])) SaveAllSettings(); }
            ImGui::SameLine();
            if (ImGui::SmallButton("Clear")) { slots[slot].clear(); SaveAllSettings(); }
            ImGui::EndDisabled();
            ImGui::PopID();
        }
    }
    static void ResetVoiceTab() {
        {
            std::lock_guard lock(VoiceChat::voiceMutex);
            VoiceChat::preferredMicrophone.clear(); VoiceChat::preferredOutput.clear();
            if (!VoiceChat::microphones.empty()) VoiceChat::ResolveMicrophone();
            if (!VoiceChat::outputs.empty()) VoiceChat::ResolveOutput();
        }
        VoiceChat::microphoneGain = 100;
        VoiceChat::micAutoGain = 0; VoiceChat::micOpponentAutoGain = 0;
        VoiceChat::ApplyVoicePreset(0);
        VoiceChat::micPitch = 0; VoiceChat::micEqLow = 0; VoiceChat::micEqMid = 0; VoiceChat::micEqHigh = 0;
        VoiceChat::micEffect = 0; VoiceChat::micEffectMix = 100; VoiceChat::micNoiseReduction = 0;
        VoiceChat::micGate = 0; VoiceChat::micLowCut = 0; VoiceChat::micLimiter = false;
        VoiceChat::micTone = 0; VoiceChat::micLoudGuard = 0;
        VoiceChat::rxEq = 0; VoiceChat::rxLimiter = false;
        VoiceChat::pttEnabled = false; VoiceChat::pttHoldMs = 250;
        ResetListening();
        globals::openMenuKey = VK_F1;
        SaveAllSettings();
    }
    static void ResetLatencyDefaults() {   // latency options only
        globals::jitterStartDelayMs = 40;
        globals::jitterStaleTimeoutMs = 200;
        globals::identityPollIntervalMs = 50;
        SaveAllSettings();
    }
    // ---- debug-log folder (default: next to the DLL)
    static std::string Utf8(const std::wstring& wide) {
        std::string out(static_cast<size_t>(WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), static_cast<int>(wide.size()), nullptr, 0, nullptr, nullptr)), '\0');
        if (!out.empty()) WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), static_cast<int>(wide.size()), out.data(), static_cast<int>(out.size()), nullptr, nullptr);
        return out;
    }
    static std::wstring WidenUtf8(const std::string& utf8) {
        std::wstring out(static_cast<size_t>(MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), static_cast<int>(utf8.size()), nullptr, 0)), L'\0');
        if (!out.empty()) MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), static_cast<int>(utf8.size()), out.data(), static_cast<int>(out.size()));
        return out;
    }
    static void SetDebugLogDir(const std::wstring& dir) {
        {
            std::lock_guard lock(VoiceChat::debugLogDirMutex);
            if (VoiceChat::debugLogDir == dir) return;
            VoiceChat::debugLogDir = dir;
        }
        ++VoiceChat::debugLogDirGen;
        SaveAllSettings();
    }
    static void ResetDebugLogDir() { SetDebugLogDir(L""); }
    static std::atomic<int> logPickState{0};   // 0 idle, 1 dialog open, 2 folder chosen
    static std::mutex logPickMutex;
    static std::wstring logPickResult;
    static void PickLogFolder() {   // the folder dialog runs on its own thread so the game never waits for it
        if (logPickState.exchange(1) != 0) return;
        std::thread([] {
            const HRESULT init = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
            BROWSEINFOW info{}; wchar_t name[MAX_PATH]{};
            info.pszDisplayName = name; info.lpszTitle = L"Choose the folder for the voice debug log"; info.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
            int result = 0;
            if (PIDLIST_ABSOLUTE item = SHBrowseForFolderW(&info)) {
                wchar_t path[MAX_PATH]{};
                if (SHGetPathFromIDListW(item, path)) { std::lock_guard lock(logPickMutex); logPickResult = path; result = 2; }
                CoTaskMemFree(item);
            }
            if (SUCCEEDED(init)) CoUninitialize();
            logPickState = result;
        }).detach();
    }
    // ---- latency profiles (shared by the drop-down, its reset button and the cycle hotkey)
    struct LatencyProfile { const char* name; int start, stale; };
    static constexpr LatencyProfile kLatencyProfiles[] = {
        {"Original (default)", 40, 200}, {"Low latency", 20, 120}, {"Balanced", 30, 160},
        {"Stable (unreliable connection)", 60, 300}, {"Very stable (bad connection)", 100, 500}
    };
    static constexpr int kLatencyProfileCount = static_cast<int>(sizeof(kLatencyProfiles) / sizeof(kLatencyProfiles[0]));
    static void CycleLatencyProfile() {
        int current = -1;
        for (int i = 0; i < kLatencyProfileCount; ++i)
            if (kLatencyProfiles[i].start == globals::jitterStartDelayMs && kLatencyProfiles[i].stale == globals::jitterStaleTimeoutMs) current = i;
        const auto& next = kLatencyProfiles[(current + 1) % kLatencyProfileCount];
        globals::jitterStartDelayMs = next.start; globals::jitterStaleTimeoutMs = next.stale;
        SaveAllSettings();
        Notify("LATENCY PROFILE", (std::string(next.name) + "\nStart delay " + std::to_string(next.start) + " ms, packet gap " + std::to_string(next.stale) + " ms").c_str(), 3);
    }
    static void HotkeyRow(const char* label, int id, int* key, const char* tip);   // defined in ExtrasUI.h
    static void ResetDiagnosticsTab() {    // everything on the Latency & Diagnostics tab
        globals::jitterStartDelayMs = 40;
        globals::jitterStaleTimeoutMs = 200;
        globals::identityPollIntervalMs = 50;
        globals::overlayScalePercent = 100;
        globals::menuScalePercent = 100;
        globals::menuTransparencyPercent = 10;
        globals::notifyTransparencyPercent = 0;
        globals::uiTheme = 0;
        Ex.latencyKey = 0; ResetDebugLogDir();
        globals::previewSide = 0;
        VoiceChat::deviceCheckMs = 3000;
        globals::notifyVoice = true; globals::notifyCorner = 0; globals::notifySeconds = 6;
        globals::swapTileSides = false; globals::sideDetect = 0; Ex.sideTile = Ex.sideCam = Ex.sideCtrl = Ex.sideScore = Ex.sideHud = Ex.sideFd = 0; Ex.sideCustom = false;
        globals::matchupIconEnabled = true;
        globals::matchupIconYPercent = 6; globals::matchupIconXPercent = 50;
        globals::earlyIconYPercent = 6; globals::earlyIconXPercent = 50; VoiceChat::researchScanEnabled = true;
        voiceHudReference = ImVec2(16.5f, 162.5f);
        VoiceChat::voiceDebugLog = false;
        SaveAllSettings();
    }

    // ---- AUDIO STATE (diagnostic): what audio the mod has open, shown live and optionally written to a log file (off by default)
    #pragma comment(lib, "advapi32.lib")
    static std::atomic<int> audPickState{0};   // 0 idle, 1 dialog open, 2 folder chosen
    static std::mutex audPickMutex;
    static std::wstring audPickResult;
    static void PickAudioLogFolder() {
        if (audPickState.exchange(1) != 0) return;
        std::thread([] {
            const HRESULT init = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
            BROWSEINFOW info{}; wchar_t name[MAX_PATH]{};
            info.pszDisplayName = name; info.lpszTitle = L"Choose the folder for the audio state log"; info.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
            int result = 0;
            if (PIDLIST_ABSOLUTE item = SHBrowseForFolderW(&info)) {
                wchar_t path[MAX_PATH]{};
                if (SHGetPathFromIDListW(item, path)) { std::lock_guard lock(audPickMutex); audPickResult = path; result = 2; }
                CoTaskMemFree(item);
            }
            if (SUCCEEDED(init)) CoUninitialize();
            audPickState = result;
        }).detach();
    }
    static std::string AudioLogFolder() { return Ex.audioLogDir.empty() ? helper::GetCurrentDllDirectory() : Ex.audioLogDir; }
    static const char* WindowsDuckingText() {   // Windows Sound settings > Communications: what Windows does to other sounds when it sees a call
        DWORD value = 0, size = sizeof(value);
        if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Multimedia\\Audio", L"UserDuckingPreference", RRF_RT_REG_DWORD, nullptr, &value, &size) != ERROR_SUCCESS) return "not set (Windows default: reduce other sounds by 80%)";
        switch (value) { case 0: return "mute all other sounds"; case 1: return "reduce other sounds by 80%"; case 2: return "reduce other sounds by 50%"; case 3: return "do nothing"; default: return "unknown"; }
    }
    static void AudioAppendAsync(const std::wstring& folder, std::string line) {   // queue one line; a helper thread creates the folder and appends it
        static std::mutex m; static std::condition_variable cv; static std::deque<std::pair<std::wstring, std::string>> q; static bool started = false;
        {
            std::lock_guard<std::mutex> lock(m);
            if (q.size() > 200) q.pop_front();
            q.emplace_back(folder, std::move(line));
            if (!started) {
                started = true;
                std::thread([] {
                    for (;;) {
                        std::pair<std::wstring, std::string> item;
                        { std::unique_lock<std::mutex> lock(m); cv.wait(lock, [] { return !q.empty(); }); item = std::move(q.front()); q.pop_front(); }
                        std::error_code ec; const std::filesystem::path dir(item.first); std::filesystem::create_directories(dir, ec);
                        std::ofstream file(dir / L"audio_state.log", std::ios::app); if (file) file << item.second;
                    }
                }).detach();
            }
        }
        cv.notify_one();
    }
    static std::string AudioStateLine(bool withLevel) {
        using namespace VoiceChat;
        static std::string lastMic = "system default", lastSpk = "system default";   // the frame never waits for the voice thread: if it is busy, the last names are used
        { std::unique_lock<std::mutex> lock(voiceMutex, std::try_to_lock); if (lock.owns_lock()) { lastMic = preferredMicrophone.empty() ? "system default" : preferredMicrophone; lastSpk = preferredOutput.empty() ? "system default" : preferredOutput; } }
        const std::string mic = lastMic, spk = lastSpk;
        std::string bound; { std::lock_guard lock(micMeterNameMutex); bound = micMeterName; }
        const auto btNow = BtProbeNow();
        char text[1500];
        snprintf(text, sizeof(text),
            "mic_stream=%s speaker_stream=%s mic_test=%s voice=%s mic_muted=%s tile_meter=%s(%s) mic='%s' speaker='%s' mic_gain=%d%% "
            "rx_tone=%d rx_limiter=%d rx_pitch=%d rx_preset=%d rx_effect=%d(mix %d) rx_eq=%+d/%+d/%+d rx_noise=%d per_player_fx=%s "
            "tx_noise_red=%d tx_gate=%d tx_lowcut=%d tx_limiter=%d tx_tone=%d tx_loud_guard=%d hear_myself_buffers=%llu windows_ducking='%s' bluetooth_mic=%s bluetooth_speaker=%s%s",
            captureActive.load() ? "OPEN" : "closed", playbackActive.load() ? "OPEN" : "closed", microphoneTest.load() ? "ON" : "off", voiceEnabled.load() ? "on" : "OFF", microphoneMuted.load() ? "YES" : "no",
            micMeterMethod.load() == 0 ? "windows-level-meter" : micMeterMethod.load() == 1 ? "mic-listener-unless-bluetooth" : micMeterMethod.load() == 2 ? "mic-listener-always" : "open-microphone-old", micMeterActive.load() ? ("bound to '" + bound + "'").c_str() : "not running", mic.c_str(), spk.c_str(), microphoneGain.load(),
            rxEq.load(), rxLimiter.load() ? 1 : 0, rxPitch.load(), rxPreset.load(), rxEffect.load(), rxEffectMix.load(), rxEqLow.load(), rxEqMid.load(), rxEqHigh.load(), rxNoise.load(), peerFx.Any() ? "ON" : "off",
            micNoiseReduction.load(), micGate.load(), micLowCut.load(), micLimiter.load() ? 1 : 0, micTone.load(), micLoudGuard.load(), static_cast<unsigned long long>(monitorPlays.load()), WindowsDuckingText(), btNow.micBt ? "YES" : "no", btNow.spkBt ? "YES" : "no",
            withLevel ? (" mic_level=" + std::to_string(static_cast<int>(std::clamp(microphoneLevel.load(), 0.0f, 1.0f) * 100)) + "% meter_peak=" + std::to_string(static_cast<int>(micMeterPeak.load() * 100)) + "%").c_str() : "");
        return text;
    }
    static void AudioLogTick(uint64_t now) {   // called every frame by the in-battle HUD; does nothing unless the box is ticked
        static uint64_t nextCheck = 0, nextBeat = 0; static std::string last;
        if (!Ex.audioLog) { last.clear(); nextBeat = 0; return; }
        if (now < nextCheck) return;
        VoiceChat::RequestBtProbe(now);
        nextCheck = now + 250;
        const std::string state = AudioStateLine(false);
        const bool changed = state != last;
        if (!changed && now < nextBeat) return;
        last = state; nextBeat = now + 10000;
        time_t t = time(nullptr); tm local{}; localtime_s(&local, &t); char stamp[32]; strftime(stamp, sizeof(stamp), "%Y-%m-%d %H:%M:%S", &local);
        AudioAppendAsync(WidenUtf8(AudioLogFolder()), std::string(stamp) + (changed ? "  CHANGE  " : "  still   ") + AudioStateLine(true) + "\n");   // the file is written by a helper thread: a slow disk never stops the game's frame
    }
    static void DrawAudioStateSection() {
        ImGui::SetNextItemOpen(false, ImGuiCond_Once);   // collapsed by default
        LwHeader("AUDIO STATE (diagnostic: what audio the mod has open)");
        const bool open = ImGui::CollapsingHeader("AUDIO STATE (diagnostic: what audio the mod has open)"); LwBarDot("AUDIO STATE (diagnostic: what audio the mod has open)");
        if (ImGui::IsItemHovered()) TipShow("Shows live which audio the mod has open: microphone and speaker streams, the hear-myself test, your voice settings, and what Windows does to other sounds while a call is active.\nUse it when the game audio sounds wrong (for example muffled): open this while it happens.\nNothing here changes your audio. Collapsed by default.");
        if (!open) return;
        ImGui::Indent();
        bool logOn = Ex.audioLog;
        if (ImGui::Checkbox("Write the audio state to a log file", &logOn)) { Ex.audioLog = logOn; SaveAllSettings(); }
        LwHere(10, Ex.audioLog);
        if (ImGui::IsItemHovered()) TipShow("OFF by default. When on, one line is written to audio_state.log every time something changes (and every 10 seconds as a heartbeat), also while this menu is closed.\nIt contains settings and on/off states only. It does not record audio.");
        if (audPickState.load() == 2) {
            std::wstring chosen; { std::lock_guard lock(audPickMutex); chosen = audPickResult; }
            audPickState = 0; Ex.audioLogDir = Utf8(chosen); SaveAllSettings();
        }
        ImGui::TextDisabled("Log file: %s\\audio_state.log", AudioLogFolder().c_str());
        if (ImGui::Button(audPickState.load() == 1 ? "Choose folder (window open)...##aud" : "Choose folder...##aud")) PickAudioLogFolder();
        if (ImGui::IsItemHovered()) TipShow("Pick the folder where audio_state.log is written. Default: next to the mod.");
        ImGui::SameLine();
        ImGui::BeginDisabled(Ex.audioLogDir.empty());
        if (ImGui::Button("Reset folder##aud")) { Ex.audioLogDir.clear(); SaveAllSettings(); }
        ImGui::EndDisabled();
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) TipShow("Puts the log back next to the mod (the default folder).");
        ImGui::SameLine();
        if (ImGui::Button("Open folder##aud")) { const std::wstring dir = WidenUtf8(AudioLogFolder()); ShellExecuteW(nullptr, L"open", dir.c_str(), nullptr, nullptr, SW_SHOWNORMAL); }
        static char folderText[300]{};
        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x * .60f);
        if (ImGui::InputTextWithHint("##audfolder", "...or type / paste a folder path and press Enter", folderText, sizeof(folderText), ImGuiInputTextFlags_EnterReturnsTrue)) { Ex.audioLogDir = folderText; folderText[0] = 0; SaveAllSettings(); }
        if (ImGui::IsItemHovered()) TipShow("Alternative to the button: paste a folder path and press Enter. The folder is created if it does not exist.");
        ImGui::Spacing();
        int method = Ex.meterMethod;
        const char* methods[] = {"Windows level meter (default, opens no audio)", "Microphone listener, but not with a Bluetooth microphone", "Microphone listener always (muffles Bluetooth headsets)", "Open microphone + speakers (old, muffles Bluetooth headsets)"};
        ImGui::SetNextItemWidth((std::min)(ImGui::GetContentRegionAvail().x * .6f, 460.0f));
        if (ImGui::Combo("Preview tile level source", &method, methods, 4)) { Ex.meterMethod = method; VoiceChat::micMeterMethod = method; SaveAllSettings(); }
        if (ImGui::IsItemHovered()) TipShow("Only for the preview tile (\"Show my tile even if my opponent has no mod\"), to make its green glow work.\nWindows level meter (default): reads the level Windows keeps for the microphone without opening any stream. This is the only source that did NOT muffle the game audio in testing. On many PCs it reports nothing unless a program is recording, so the green glow may not move.\nMicrophone listener, but not with a Bluetooth microphone: the green glow works with a normal (PC, USB, webcam) microphone. If your microphone is a Bluetooth headset, or the type is not known yet, it uses the Windows level meter instead, so Bluetooth earbuds are never switched to call mode by the preview tile.\nMicrophone listener always: listens to your microphone while the preview tile is on screen (no speakers, nothing sent). With a Bluetooth headset Windows switches it to low-quality call mode and ALL sound is muffled (it does the same for any recording program).\nOpen microphone + speakers: the old way, like a real voice match. It muffles Bluetooth headsets in the same way.\nThis choice only affects the preview tile. In a real match with an opponent who has the original or Pro mod, the voice audio works exactly as in the original mod, whatever is selected here.");
        ImGui::Spacing();
        using namespace VoiceChat;
        const ImVec4 good(.45f, 1.f, .55f, 1.f), warn(1.f, .65f, .25f, 1.f), plain(.85f, .87f, .9f, 1.f);
        const auto onOff = [](bool v) { return std::string(v ? "ON" : "off"); };
        struct AudRow { std::string label, value; ImVec4 colour; };
        const auto group = [&](const char* title, const char* id, const std::vector<AudRow>& rows) {   // two columns: the label column fits its longest label, long values wrap
            ImGui::TextUnformatted(title);
            if (ImGui::BeginTable(id, 2, ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_PadOuterX)) {
                ImGui::TableSetupColumn("a", ImGuiTableColumnFlags_WidthFixed);
                ImGui::TableSetupColumn("b", ImGuiTableColumnFlags_WidthStretch);
                for (const auto& row : rows) {
                    ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(0); ImGui::TextDisabled("%s", row.label.c_str());
                    ImGui::TableSetColumnIndex(1); ImGui::PushStyleColor(ImGuiCol_Text, row.colour); ImGui::TextWrapped("%s", row.value.c_str()); ImGui::PopStyleColor();
                }
                ImGui::EndTable();
            }
            ImGui::Spacing();
        };
        std::string bound; { std::lock_guard lock(micMeterNameMutex); bound = micMeterName; }
        std::string mic, spk; { std::lock_guard lock(voiceMutex); mic = preferredMicrophone.empty() ? "system default" : preferredMicrophone; spk = preferredOutput.empty() ? "system default" : preferredOutput; }
        VoiceChat::RequestBtProbe(GetTickCount64()); const auto bt = VoiceChat::BtProbeNow();
        const int m = micMeterMethod.load();
        const bool listening = (m == 2 || (m == 1 && bt.known && !bt.micBt));
        const std::string tileMic = m >= 3 ? "old method selected (opens the voice-chat streams above)" : micMeterActive.load() ? std::string(listening ? "listening (microphone only) on " : "Windows level meter on ") + bound : "not running (no preview tile on screen)";
        group("STREAMS NOW", "##aud1", {
            {"Microphone stream (voice chat)", captureActive.load() ? "OPEN" : "closed", captureActive.load() ? warn : plain},
            {"Speaker stream (voice chat)", playbackActive.load() ? "OPEN" : "closed", playbackActive.load() ? warn : plain},
            {"Hear myself / mic test", microphoneTest.load() ? "ON" : "off", microphoneTest.load() ? warn : good},
            {"Voice chat", voiceEnabled.load() ? "on" : "OFF (disabled)", voiceEnabled.load() ? plain : warn},
            {"My microphone muted", microphoneMuted.load() ? "YES" : "no", plain},
            {"Preview tile microphone", tileMic, micMeterActive.load() ? good : plain},
            {"Windows 'communications' option", WindowsDuckingText(), plain},
            {"Bluetooth headset", !bt.known ? std::string("checking...") : std::string("microphone: ") + (bt.micBt ? "YES" : "no") + " (" + bt.micName + ")   speaker: " + (bt.spkBt ? "YES" : "no") + " (" + bt.spkName + ")", bt.micBt ? warn : plain}});
        if (bt.known && bt.micBt) {
            ImGui::PushStyleColor(ImGuiCol_Text, warn);
            ImGui::TextWrapped("Your microphone looks like a Bluetooth headset. Windows switches Bluetooth headsets to low-quality call mode whenever a program opens their microphone, which muffles ALL sound. The Windows level meter source opens no microphone, so it avoids this. To stop it for good: choose a non-Bluetooth microphone in the Voice tab, or disable \"Hands-Free Telephony\" for the earbuds in Windows Bluetooth device properties (Services).");
            ImGui::PopStyleColor();
        }
        ImGui::TextDisabled("'communications' option = Windows Sound settings > Communications: what Windows does to other sounds while it thinks a call is active.");
        ImGui::Spacing();
        group("MICROPHONE (what you send)", "##aud2", {
            {"Device", mic, plain}, {"Gain", std::to_string(microphoneGain.load()) + " %", plain},
            {"Noise reduction", std::to_string(micNoiseReduction.load()), plain}, {"Gate", std::to_string(micGate.load()), plain}, {"Low cut", std::to_string(micLowCut.load()), plain},
            {"Limiter", onOff(micLimiter.load()), plain}, {"Tone", std::to_string(micTone.load()), plain}, {"Loud-noise guard", std::to_string(micLoudGuard.load()), plain}});
        group("INCOMING VOICES (what you hear)", "##aud3", {
            {"Speaker", spk, plain}, {"Voice tone", std::to_string(rxEq.load()), plain}, {"Loud voice protection", onOff(rxLimiter.load()), plain},
            {"Pitch", std::to_string(rxPitch.load()), plain}, {"Preset", std::to_string(rxPreset.load()), plain}, {"Effect", std::to_string(rxEffect.load()) + " (mix " + std::to_string(rxEffectMix.load()) + " %)", plain},
            {"EQ low / medium / high", std::to_string(rxEqLow.load()) + " / " + std::to_string(rxEqMid.load()) + " / " + std::to_string(rxEqHigh.load()) + " dB", plain},
            {"Noise", std::to_string(rxNoise.load()), plain}, {"Per-player effects", onOff(peerFx.Any()), peerFx.Any() ? warn : plain}});
        ImGui::Unindent();
        ImGui::Separator();
        ImGui::Spacing();
    }

    // IN-BATTLE TILE POSITION + MY SIDE + the lobby speaking tiles: ONE block shown in two places (VOICE, EFFECTS & TEXT tab, and Latency & Diagnostics); both show and change the same settings
    static void DrawTilePositionsBlock(const char* where) {
        ImGui::PushID(where);
        DrawSidesBlock();
        ImGui::TextUnformatted("IN-BATTLE TILE POSITION");
            int tileX = static_cast<int>(std::lround(voiceHudReference.x)), tileY = static_cast<int>(std::lround(voiceHudReference.y));
            if (ImGui::SliderInt("Left / right", &tileX, 0, 960, "%d")) voiceHudReference.x = static_cast<float>(tileX);
            if (ImGui::IsItemDeactivatedAfterEdit()) SaveAllSettings();
            if (ImGui::IsItemHovered()) TipShow("Distance of each tile from its screen edge (1920x1080 reference). Higher = further toward the middle. Both players' tiles mirror.");
            if (ImGui::SliderInt("Up / down", &tileY, 0, 1080, "%d")) voiceHudReference.y = static_cast<float>(tileY);
            if (ImGui::IsItemDeactivatedAfterEdit()) SaveAllSettings();
            if (ImGui::IsItemHovered()) TipShow("Distance from the top of the screen. Higher = lower on screen.");
            ImGui::SameLine();
            if (ImGui::SmallButton("Reset##tilepos")) { voiceHudReference = ImVec2(16.5f, 162.5f); Ex.tileAlways = false; SaveAllSettings(); }
            bool swapTiles = globals::swapTileSides;
            if (ImGui::Checkbox("Swap my tile side", &swapTiles)) { globals::swapTileSides = swapTiles; SaveAllSettings(); }
            if (ImGui::IsItemHovered()) TipShow("In a match your tile should be on your own side (P1 = left, P2 = right).\nIf it shows on the opposite side, flip this option.");
            HotkeyRow("Key: swap my tile side", 68, &Ex.mh.keySwapTiles, "Unassigned by default. The same key is shown on the Extras tab.");
            { int detect = globals::sideDetect; const char* detectNames[] = {"Automatic (default): game memory, match info only while it is unknown", "Match info at the loading screen only", "Game memory only"};
              if (ImGui::Combo("Find my side using", &detect, detectNames, 3)) { globals::sideDetect = detect; SaveAllSettings(); }
              if (ImGui::IsItemHovered()) TipShow("How the mod decides whether you are Player 1 (left) or Player 2 (right).\nGame memory: as always. Match info: also checks the match information when the loading screen starts and uses that.\nIf your tile is still on the wrong side, tick \"Swap my tile side\" below. Does not change anything for other players.");
              { const auto sn = [](int v) { return v == 0 ? "player 1" : v == 1 ? "player 2" : "unknown"; }; ImGui::TextDisabled("Side now: game memory says %s | match info says %s | in use: %s", sn(resbus::memSlot.load()), sn(VoiceChat::snapshotLocalSlot.load()), sn(VoiceChat::localPlayerSlot.load())); }
              HotkeyRow("Key: switch how my side is found", 69, &Ex.mh.keySideDetect, "Unassigned by default. The same key is shown on the Extras tab.");
              bool always = Ex.tileAlways;   // same setting as in the text chat section: changing it in either place changes both
              if (ImGui::Checkbox("Show my tile even if my opponent has no mod", &always)) { Ex.tileAlways = always; SaveAllSettings(); }
              { const std::string ts = TileStatusText(); if (!ts.empty()) ImGui::TextDisabled("%s", ts.c_str()); }
              if (ImGui::IsItemHovered()) TipShow("PREVIEW TILE ONLY. Shows a dummy of your own tile in a fight when your opponent has no voice mod, or has voice turned off.\nIt is not a voice connection: nothing is recorded, sent or played, and no audio stream is opened. The green glow is read from the level meter Windows already keeps for your microphone, which on some PCs reports nothing (then the glow stays off). Other sources for it are in Latency & Diagnostics > AUDIO STATE, but they muffled the game audio in testing.\nIt follows the same size, position and side as the real tile and shows the same states (speaking, muted, voice off, chat icon).\nIt appears only after the loading-screen voice check has finished. When your opponent has the original or Pro mod the REAL tile takes over and this one disappears; the option stays ticked.\nOff by default. Same setting as in the text chat section."); }
            ImGui::AlignTextToFramePadding(); ImGui::TextUnformatted("My side for the tiles"); ImGui::SameLine(ImGui::GetFontSize() * 14.0f);
            SideKindCombo(kSideTile, ImGui::GetFontSize() * 9.0f, 1);   // the same setting as the Sides drop-down in the header and the list above (it replaces the old 'Preview: my side' choice)
            { bool keep = Ex.tilePreviewKeep;   // same setting as in the Camera tab (Scene preview section)
              if (ImGui::Checkbox("Show voice tiles and icons (preview on screen)", &keep)) { Ex.tilePreviewKeep = keep; SaveAllSettings(); }
              if (ImGui::IsItemHovered()) TipShow("OFF by default. Keeps the tile preview (your tile and a '?' tile for the opponent) on the game screen while this menu is open, so you can place and judge it without the 10 second button.\nSame setting as in the Camera tab, Scene preview section."); }
            if (ImGui::Button("Preview tile position")) VoiceChat::avatarPreviewUntil = GetTickCount64() + 10000;
            if (ImGui::IsItemHovered()) TipShow("For 10 seconds shows your tile (with your Steam picture) on your side and a blank '?' tile for the opponent on the other.\nYou can also drag a tile with the left mouse button.");
            DrawSpeakingTilesSettings();
        ImGui::PopID();
    }

    static void DrawLatencyAndDiagnosticsTab(const VoiceChat::PeerView& peer, bool inLounge, size_t loungeConnections,
        const std::string& status, const std::string& error) {
        DrawTabPresets(1);
        DrawAudioStateSection();
        struct Choice { int value; const char* label; };
        static constexpr Choice kStartDelays[] = {
            { 10, "10 ms (Extreme low-latency, may crackle)" },
            { 20, "20 ms (Aggressive low-latency)" },
            { 30, "30 ms (Lower delay, less cushion)" },
            { 40, "40 ms (Default - same as the original mod)" },
            { 60, "60 ms (High jitter cushion)" },
            { 80, "80 ms (Very high jitter cushion)" },
            { 100, "100 ms (Maximum cushion for bad connections)" }
        };
        static constexpr Choice kStaleTimeouts[] = {
            { 80,  "80 ms (Very fast reset)" },
            { 120, "120 ms (Fast reset)" },
            { 160, "160 ms (Lower delay, less cushion)" },
            { 200, "200 ms (Default - same as the original mod)" },
            { 300, "300 ms (Spiky network cushion)" },
            { 400, "400 ms (Very spiky network cushion)" },
            { 500, "500 ms (Maximum tolerance)" }
        };
        static constexpr Choice kPollIntervals[] = {
            { 25,  "25 ms (Fast check)" },
            { 50,  "50 ms (Safe default - low lag)" },
            { 100, "100 ms (Lower CPU overhead)" },
            { 250, "250 ms (Minimal CPU overhead)" }
        };

        const auto findLabel = [](const Choice* arr, size_t count, int val) {
            for (size_t i = 0; i < count; ++i) if (arr[i].value == val) return arr[i].label;
            return arr[1].label;
        };

        {
            ImGui::TextUnformatted("VOICE DEBUG LOG");
            bool debugLog = VoiceChat::voiceDebugLog.load();
            if (ImGui::Checkbox("Detailed voice debug log", &debugLog)) { VoiceChat::voiceDebugLog = debugLog; SaveAllSettings(); }
            LwHere(11, debugLog);
            if (ImGui::IsItemHovered()) TipShow("Writes connection/room/audio counters to plugins\\steam_diagnostics.log. Does not record audio.");
            {
                if (logPickState.load() == 2) {
                    std::wstring chosen; { std::lock_guard lock(logPickMutex); chosen = logPickResult; }
                    logPickState = 0; SetDebugLogDir(chosen);
                }
                std::wstring custom; { std::lock_guard lock(VoiceChat::debugLogDirMutex); custom = VoiceChat::debugLogDir; }
                ImGui::TextDisabled("Log file: %s\\steam_diagnostics.log", custom.empty() ? helper::GetCurrentDllDirectory().c_str() : Utf8(custom).c_str());
                if (ImGui::Button(logPickState.load() == 1 ? "Choose log folder (window open)..." : "Choose log folder...")) PickLogFolder();
                if (ImGui::IsItemHovered()) TipShow("Pick the folder where steam_diagnostics.log is written (for example somewhere easy to find or to share).\nThe log moves to the new folder straight away. Default: next to the mod.");
                ImGui::SameLine();
                ImGui::BeginDisabled(custom.empty());
                if (ImGui::Button("Reset log folder")) ResetDebugLogDir();
                ImGui::EndDisabled();
                if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) TipShow("Puts the log back next to the mod (the default folder).");
                static char folderText[300]{};
                ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x * .60f);
                if (ImGui::InputTextWithHint("##logfolder", "...or type / paste a folder path and press Enter", folderText, sizeof(folderText), ImGuiInputTextFlags_EnterReturnsTrue)) {
                    SetDebugLogDir(WidenUtf8(folderText)); folderText[0] = 0;
                }
                if (ImGui::IsItemHovered()) TipShow("Alternative to the button: paste a folder path and press Enter. The folder is created if it does not exist.");
            }
            ImGui::Separator();
            ImGui::Spacing();
        }
        {
            ImGui::TextUnformatted("APPEARANCE");
            MenuThemeCombo("Colour scheme", 0);
            if (ImGui::IsItemHovered()) TipShow("Colours of this menu and of pop-up messages (e.g. \"settings saved\"). Text colours change with the scheme so it stays readable.\nProfile tiles and the match-found voice check keep their own colours.");
            ImGui::SameLine(); ImGui::BeginDisabled(globals::uiTheme == 0); if (ImGui::SmallButton("Reset##menutheme")) { globals::uiTheme = 0; SaveAllSettings(); } ImGui::EndDisabled();
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) TipShow("Back to the default colour scheme (Dark).");
            MenuSizeCombo("Menu size", 0);
            if (ImGui::IsItemHovered()) TipShow("Size of this menu: Extra small, Small, Medium (default), Large, Extra large or Huge. The same choice is in the bar at the top of the overlay.");
            ImGui::SameLine();
            if (ImGui::SmallButton("Reset##menusize")) { globals::menuScalePercent = 100; SaveAllSettings(); }
            int transparency = globals::menuTransparencyPercent;
            if (ImGui::SliderInt("Menu transparency", &transparency, 0, 100, "%d%%")) globals::menuTransparencyPercent = std::clamp(transparency, 0, 100);
            if (ImGui::IsItemDeactivatedAfterEdit()) SaveAllSettings();
            if (ImGui::IsItemHovered()) TipShow("0%% = solid menu. Higher values let the game show through the menu background; at 100%% the background is invisible (text and buttons stay). Same as the slider in the bar at the top.");
            ImGui::SameLine();
            if (ImGui::SmallButton("Reset##menutransparency")) { globals::menuTransparencyPercent = 10; SaveAllSettings(); }
            if (ImGui::TreeNode("OVERLAY WINDOW (remember size, hotkeys, reset header)##ovwin")) {
                if (ImGui::Checkbox("Remember overlay size and position", &Ex.rememberWin)) SaveAllSettings();
                if (ImGui::IsItemHovered()) TipShow("Default OFF. When ON, the overlay opens at the size and place you last left it, also after restarting the game. Drag the edges or use the full-screen button as usual.");
                OverlayKeysUI();
                if (ImGui::Button("Reset the header##hdrreset")) { globals::openMenuKey = VK_F1; bindingMenuKey = false; globals::uiTheme = 0; globals::menuScalePercent = 100; globals::menuTransparencyPercent = 10; Ex.tblH = 1; SaveAllSettings(); }
                if (ImGui::IsItemHovered()) TipShow("Puts the controls in the bar at the top of the overlay back to their defaults: menu key (F1), colour scheme (Dark), menu size (Medium), transparency (10%%) and list height (Tall). Hotkeys for streamer mode, full screen and menu size are not changed.");
                ImGui::TreePop();
            }
            ImGui::Separator();
            ImGui::TextUnformatted("POP-UP MESSAGES");
            int overlayScale = globals::overlayScalePercent;
            if (ImGui::SliderInt("Overlay scale", &overlayScale, 10, 500, "%d%%")) globals::overlayScalePercent = std::clamp(overlayScale, 10, 500);
            if (ImGui::IsItemDeactivatedAfterEdit()) SaveAllSettings();
            if (ImGui::IsItemHovered()) TipShow("Size of the voice overlay: profile tiles, mic/speaker icons, the match-found voice check and pop-up notices.\n100%% is normal; 10%% to 500%%. Ctrl+click the slider to type a value.");
            ImGui::SameLine();
            if (ImGui::SmallButton("Reset##overlayscale")) { globals::overlayScalePercent = 100; SaveAllSettings(); }
            int popTransparency = globals::notifyTransparencyPercent;
            if (ImGui::SliderInt("Pop-up transparency", &popTransparency, 0, 100, "%d%%")) globals::notifyTransparencyPercent = std::clamp(popTransparency, 0, 100);
            if (ImGui::IsItemDeactivatedAfterEdit()) SaveAllSettings();
            if (ImGui::IsItemHovered()) TipShow("How see-through the background of pop-up messages is. 0%% = solid (default), 100%% = no background (text only).");
            ImGui::SameLine();
            if (ImGui::SmallButton("Reset##poptransparency")) { globals::notifyTransparencyPercent = 0; SaveAllSettings(); }
            bool notifyVoice = globals::notifyVoice;
            if (ImGui::Checkbox("Show 'player joined / left voice chat' pop-ups", &notifyVoice)) { globals::notifyVoice = notifyVoice; SaveAllSettings(); } LwTarget(226);
            static const char* kCorners[] = { "Top right", "Top left", "Bottom right", "Bottom left" };
            const int corner = std::clamp(globals::notifyCorner, 0, 3);
            if (ImGui::BeginCombo("Pop-up position", kCorners[corner])) {
                for (int i = 0; i < 4; ++i) if (ImGui::Selectable(kCorners[i], i == corner)) { globals::notifyCorner = i; SaveAllSettings(); }
                ImGui::EndCombo();
            }
            int notifySeconds = globals::notifySeconds;
            if (ImGui::SliderInt("Voice pop-up duration", &notifySeconds, 2, 15, "%d s")) globals::notifySeconds = std::clamp(notifySeconds, 2, 15);
            if (ImGui::IsItemDeactivatedAfterEdit()) SaveAllSettings();
            ImGui::SameLine();
            if (ImGui::SmallButton("Test##notify")) QueueNotification("TEST", "This is how pop-up messages look.", static_cast<double>(globals::notifySeconds));
            ImGui::Separator();
            DrawTilePositionsBlock("lat");
            ImGui::Separator();
            ImGui::Spacing();
        }
        ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x * .60f);
        ImGui::Spacing();
        if (ImGui::Checkbox("Show the status box on the match-found and loading screens (master switch)##statusbox", &Ex.statusBox)) SaveAllSettings();
        if (ImGui::IsItemHovered()) TipShow("ON by default. The small box with the voice, text chat, camera and frame data lines for your opponent. Untick it and the whole box is gone on both screens; the single tickboxes below and in the Camera and frame data pages only matter while this is ticked.");
        bool matchupIcon = globals::matchupIconEnabled;
        if (ImGui::Checkbox("Show voice status on loading screen", &matchupIcon)) { globals::matchupIconEnabled = matchupIcon; SaveAllSettings(); }
        if (ImGui::IsItemHovered()) TipShow("After you accept a match (on the loading screen), shows a small microphone icon:\n"
            "green = opponent has the voice mod (ACTIVE or MUTED), red = opponent has no voice mod.\nNo profile picture or other details are shown.");
        int matchupY = globals::matchupIconYPercent;
        if (ImGui::SliderInt("Loading-screen icon height", &matchupY, 5, 90, "%d%%")) globals::matchupIconYPercent = std::clamp(matchupY, 5, 90);
        if (ImGui::IsItemDeactivatedAfterEdit()) SaveAllSettings();
        if (ImGui::IsItemHovered()) TipShow("Vertical position of the icon, as a percentage of the screen height (top = 0%%).");
        int matchupX = globals::matchupIconXPercent;
        if (ImGui::SliderInt("Loading-screen icon left / right", &matchupX, 0, 100, "%d%%")) globals::matchupIconXPercent = std::clamp(matchupX, 0, 100);
        if (ImGui::IsItemDeactivatedAfterEdit()) SaveAllSettings();
        if (ImGui::IsItemHovered()) TipShow("Horizontal position of the icon, as a percentage of the screen width (left = 0%%, centre = 50%%, right = 100%%).\nUse \"Preview loading-screen icons\" to see it.");
        if (ImGui::Button("Preview loading-screen icons")) VoiceChat::matchupPreviewUntil = GetTickCount64() + 12500;
        if (ImGui::IsItemHovered()) TipShow("Shows the icon for a few seconds (active, muted, no voice mod) so you can set its position.");
        ImGui::SameLine();
        if (ImGui::Button("Reset##matchup")) { globals::matchupIconEnabled = true; globals::matchupIconYPercent = 6; globals::matchupIconXPercent = 50; SaveAllSettings(); }
        if (ImGui::IsItemHovered()) TipShow("Loading-screen voice check back to default (on, top-middle).");
        ImGui::Spacing();
        bool preCheck = VoiceChat::researchScanEnabled.load();
        if (ImGui::Checkbox("Show voice status on \"Opponent found!\" screen (Pro build only)", &preCheck)) { VoiceChat::researchScanEnabled = preCheck; SaveAllSettings(); }
        if (ImGui::IsItemHovered()) TipShow(
            "Before you accept a ranked / quick match, shows the voice icons (listening, mic on or muted, voice disabled) for the opponent.\n\n"
            "How it works: while you are being matched, a low-priority background thread finds the opponent's Steam ID in the game's matchmaking\n"
            "data and sends a tiny voice-status ping on its own channel. It only works if the OPPONENT ALSO RUNS THIS PRO BUILD with this option\n"
            "on. Opponents with the original mod or no mod are not detected here and show nothing on this screen; they are checked as usual on the\n"
            "loading screen after you accept.\n\n"
            "Only voice status (and, if you enabled it in the text chat section, a text-chat on/off line under it) is shown - never a name, picture or any profile information. Adds no delay to voice or gameplay.\n"
            "On by default. Turn it off to show nothing on this screen and to stop the background check (even if the opponent has the Pro build).");
        ImGui::BeginDisabled(!preCheck);
        int earlyY = globals::earlyIconYPercent;
        if (ImGui::SliderInt("Opponent-found icon height", &earlyY, 5, 90, "%d%%")) globals::earlyIconYPercent = std::clamp(earlyY, 5, 90);
        if (ImGui::IsItemDeactivatedAfterEdit()) SaveAllSettings();
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) TipShow("Vertical position of the icon on the Opponent found screen, as a percentage of the screen height (top = 0%%).");
        int earlyX = globals::earlyIconXPercent;
        if (ImGui::SliderInt("Opponent-found icon left / right", &earlyX, 0, 100, "%d%%")) globals::earlyIconXPercent = std::clamp(earlyX, 0, 100);
        if (ImGui::IsItemDeactivatedAfterEdit()) SaveAllSettings();
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) TipShow("Horizontal position of the icon on the Opponent found screen (left = 0%%, centre = 50%%, right = 100%%).");
        if (ImGui::Button("Preview opponent-found icon")) VoiceChat::earlyPreviewUntil = GetTickCount64() + 10000;
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) TipShow("Shows the icon for a few seconds so you can set its position.");
        ImGui::SameLine();
        if (ImGui::Button("Reset##early")) { globals::earlyIconYPercent = 6; globals::earlyIconXPercent = 50; SaveAllSettings(); }
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) TipShow("Opponent-found icon position back to default (top-middle). The on/off switch above is not changed.");
        ImGui::EndDisabled();

        ImGui::PopItemWidth();
        ImGui::Separator();
        ImGui::Spacing();
        ImGui::TextUnformatted("VOICE & GAME LATENCY TUNING");
        ImGui::TextDisabled("Hover over any option for details. Safe defaults balance low delay with jitter protection.");
        ImGui::Spacing();
        ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x * .60f);

        {
            const char* current = "Custom";
            for (const auto& p : kLatencyProfiles) if (p.start == globals::jitterStartDelayMs && p.stale == globals::jitterStaleTimeoutMs) current = p.name;
            if (ImGui::BeginCombo("Latency profile", current)) {
                for (const auto& p : kLatencyProfiles)
                    if (ImGui::Selectable(p.name, p.name == current)) { globals::jitterStartDelayMs = p.start; globals::jitterStaleTimeoutMs = p.stale; SaveAllSettings(); }
                ImGui::EndCombo();
            }
            if (ImGui::IsItemHovered()) TipShow("One-click combinations of the two options below. Original = the original mod's behaviour.\n"
                "These apply to lounge / custom-room voice mixing. In a 1v1 match voice is played as it arrives, exactly like the original mod.");
            ImGui::SameLine();
            if (ImGui::SmallButton("Reset##latprofile")) { globals::jitterStartDelayMs = kLatencyProfiles[0].start; globals::jitterStaleTimeoutMs = kLatencyProfiles[0].stale; SaveAllSettings(); }
            if (ImGui::IsItemHovered()) TipShow("Back to the default profile (Original: 40 ms start delay, 200 ms packet gap).");
            HotkeyRow("Cycle latency profile hotkey", 5, &Ex.latencyKey,
                "Press this key in game to switch to the next latency profile; a pop-up shows which one is now active.\nNot assigned by default. Backspace while assigning clears it.");
        }
        if (ImGui::BeginCombo("Initial buffer delay", findLabel(kStartDelays, std::size(kStartDelays), globals::jitterStartDelayMs))) {
            for (const auto& c : kStartDelays) {
                if (ImGui::Selectable(c.label, globals::jitterStartDelayMs == c.value)) {
                    globals::jitterStartDelayMs = c.value;
                    SaveAllSettings();
                }
            }
            ImGui::EndCombo();
        }
        if (ImGui::IsItemHovered()) {
            TipShow("How long incoming voice waits after the first packet before playback starts.\n"
                "40 ms is the default (same as the original mod); 30/20 ms are faster but can clip on jittery connections;\n"
                "40-60 ms gives late packets more time to arrive.");
        }

        if (ImGui::BeginCombo("Packet gap timeout", findLabel(kStaleTimeouts, std::size(kStaleTimeouts), globals::jitterStaleTimeoutMs))) {
            for (const auto& c : kStaleTimeouts) {
                if (ImGui::Selectable(c.label, globals::jitterStaleTimeoutMs == c.value)) {
                    globals::jitterStaleTimeoutMs = c.value;
                    SaveAllSettings();
                }
            }
            ImGui::EndCombo();
        }
        if (ImGui::IsItemHovered()) {
            TipShow("How long a gap between incoming voice packets can last before the jitter buffer clears\n"
                "or drops late packets. 200 ms is the default (same as the original mod); 160/120 ms reset faster;\n"
                "200-300 ms tolerates longer network spikes.");
        }

        if (ImGui::BeginCombo("Identity poll interval", findLabel(kPollIntervals, std::size(kPollIntervals), globals::identityPollIntervalMs))) {
            for (const auto& c : kPollIntervals) {
                if (ImGui::Selectable(c.label, globals::identityPollIntervalMs == c.value)) {
                    globals::identityPollIntervalMs = c.value;
                    SaveAllSettings();
                }
            }
            ImGui::EndCombo();
        }
        if (ImGui::IsItemHovered()) {
            TipShow("How often the game's player memory is checked by the full frame-data overlay.\n"
                "Voice-only build: this has NO effect on voice or on player detection, which run on their own fixed timer.\n"
                "Kept only for compatibility; 50 ms is the default.");
        }

        ImGui::Spacing();
        if (ImGui::Button("Reset latency settings")) ResetLatencyDefaults();
        if (ImGui::IsItemHovered()) TipShow("Restores only the latency options above (40 ms buffer delay, 200 ms gap timeout, 50 ms poll interval).");
        ImGui::PopItemWidth();
        ImGui::Spacing();
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::TextUnformatted("LIVE DIAGNOSTICS");
        if (inLounge) ImGui::Text("Voice connections: %zu", loungeConnections);
        else ImGui::TextWrapped("Connection: %s", HideIds(status).c_str());
        if (peer.connected && peer.ping >= 0) ImGui::Text("Ping: %d ms", peer.ping);
        else ImGui::TextUnformatted("Ping: unavailable");
        if (peer.connected && peer.qualityLocal >= 0 && peer.qualityRemote >= 0)
            ImGui::Text("Quality: receive %.1f%% / send %.1f%%", peer.qualityLocal * 100, peer.qualityRemote * 100);
        else ImGui::TextUnformatted("Quality: unavailable");
        ImGui::Text("Traffic: down %.1f KB/s / up %.1f KB/s", peer.incoming / 1024, peer.outgoing / 1024);
        ImGui::Text("Queued: %d bytes", peer.pendingBytes);
        ImGui::Text("Audio packets: sent %llu / received %llu / send errors %llu",
            static_cast<unsigned long long>(peer.sent), static_cast<unsigned long long>(peer.received), static_cast<unsigned long long>(peer.failed));
        ImGui::Text("Connected: %llu s", static_cast<unsigned long long>(peer.connectedSeconds));
        ImGui::TextDisabled("Steam session statistics; PCM16 / 16 kHz / mono / 20 ms");
        if (!error.empty()) ImGui::TextWrapped("Audio: %s", error.c_str());

        ImGui::Spacing();
        ImGui::Separator();
        if (ImGui::Button("Reset this tab to defaults")) ResetDiagnosticsTab();
        if (ImGui::IsItemHovered()) TipShow("Puts every option on this tab (Latency & Diagnostics) back to its default. Other tabs are not changed.");
    }

#include "ExtrasUI.h"
    static void SlowNote(const char* name, double ms) { if (logSlow.on.load() && ms >= 20.0) gfx::LogLine(logSlow, "%s took %.0f ms", name, ms); }
#include "WebUI.h"
#include "GfxUI.h"
#include "MovesetUI.h"
#include "MatchesUI.h"
#include "EngineInfoUI.h"
#include "StageUI.h"
#include "HitFxSound.h"
#include "HitFxPics.h"
#include "HitFxUI.h"
#include "VfxUI.h"
#include "HudUI.h"   // HUD ELEMENTS chapter (14)
#include "EngineNetUI.h"
#include "FdNetUI.h"
#include "TourneyUI.h"
#include "GuideUI.h"   // the Guide text file (buttons at the top of RESEARCH LAB and of Diagnostics)
#include "DiagUI.h"
#include "LabUI.h"
#include "UpdWarnUI.h"   // the ! after a game update: one list, the exact place and what to press
#include "LogWatchUI.h"   // the list of every log, the header icon and its pop-up, the Diagnostics section
#include "ProcWatchUI.h"   // the list of background features: header icon, pop-up, Diagnostics section, keys
#include "GameCheckUI.h"   // UPDATES & DIAGNOSTICS > Game check tab

    void FlushChatLog() { ChatLogFlushNow(); }   // called when the mod unloads (dllmain.cpp)

    void LiftWebLists(ImDrawData* dd) {   // layer Foreground / Top: the browser windows' toolbars, panels and pointer arrow (and with the menu open the windows themselves) are moved after everything else in the draw order
        if (!dd || webLift.empty()) return;
        std::vector<ImDrawList*> lift; bool openWin = false;
        for (const auto& n : webLift) if (ImGuiWindow* w = ImGui::FindWindowByName(n.c_str())) if (w->WasActive && w->DrawList) { lift.push_back(w->DrawList); if (n.rfind("Window ", 0) == 0) openWin = true; }
        if (openWin) { ImGuiContext& g = *ImGui::GetCurrentContext(); for (ImGuiWindow* w : g.Windows) if ((w->Flags & ImGuiWindowFlags_Popup) && w->WasActive && w->DrawList) lift.push_back(w->DrawList); }   // pop-ups of a lifted window stay above it
        if (lift.empty()) return;
        std::vector<ImDrawList*> keep, tail;
        for (int i = 0; i < dd->CmdLists.Size; ++i) { ImDrawList* l = dd->CmdLists[i]; (std::find(lift.begin(), lift.end(), l) != lift.end() ? tail : keep).push_back(l); }
        int k = 0; for (auto* l : keep) dd->CmdLists[k++] = l; for (auto* l : tail) dd->CmdLists[k++] = l;
    }
    // the middle boxes (frame data): a small R before a control puts that control back to its default (the same look as the other chapters)
    static bool FdRBtn(bool atDef, const char* def) {
        ImGui::BeginDisabled(atDef); const bool c = ImGui::SmallButton("R"); ImGui::EndDisabled();
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) TipShow("Back to the default (%s)", def);
        ImGui::SameLine(0, 4); return c;
    }
    static bool FdRSlider(const char* label, float* v, float lo, float hi, float def, const char* fmt) {
        ImGui::PushID(label); char d[32]; snprintf(d, sizeof d, fmt, def); bool ch = false;
        if (FdRBtn(std::fabs(*v - def) < 0.0005f, d)) { *v = def; ch = true; }
        if (ImGui::SliderFloat(label, v, lo, hi, fmt)) ch = true; ImGui::PopID(); return ch;
    }
    static bool FdRColor(const char* label, float* c, const float* def) {
        ImGui::PushID(label); bool ch = false;
        if (FdRBtn(c[0] == def[0] && c[1] == def[1] && c[2] == def[2], "the original colour")) { c[0] = def[0]; c[1] = def[1]; c[2] = def[2]; ch = true; }
        if (ImGui::ColorEdit3(label, c)) ch = true; ImGui::PopID(); return ch;
    }
    static bool FdRCombo(const char* label, int* v, const char* const* items, int n, int def, float width) {
        ImGui::PushID(label); bool ch = false;
        if (FdRBtn(*v == def, items[def])) { *v = def; ch = true; }
        ImGui::SetNextItemWidth(width); if (ImGui::Combo(label, v, items, n)) ch = true; ImGui::PopID(); return ch;
    }
    // the frame data boxes in the middle: hand my side / slot to the overlay and give the boxes their side icon (menu open + mouse near)
    static void FdSideTick() {
        auto& h = frameAdvantageHints;
        h.mySideNow = SideFor(kSideFd, -1); h.mySlotNow = VoiceChat::localPlayerSlot.load(); h.blockDrag = sideMenuOpen;
        if (isOpen && h.rectFrame >= ImGui::GetFrameCount() - 2) {
            SideHoverIcon(kSideFd, "fdbox", ImVec2(h.rectMn[0], h.rectMn[1]), ImVec2(h.rectMx[0], h.rectMx[1]), 1);
            // a second small icon next to it: position and size back to the default (only while the mouse is near the boxes)
            const ImGuiIO& io = ImGui::GetIO(); const float sz = (std::max)(18.0f, ImGui::GetFontSize() * 1.25f);
            ImVec2 ip(h.rectMn[0] + 2.0f + sz + 4.0f, h.rectMn[1] - sz - 3.0f); if (ip.y < 2.0f) ip.y = h.rectMn[1] + 2.0f;
            const bool nearBox = io.MousePos.x >= h.rectMn[0] - 6.0f && io.MousePos.x <= h.rectMx[0] + 6.0f && io.MousePos.y >= ip.y - 6.0f && io.MousePos.y <= h.rectMx[1] + 6.0f;
            if (nearBox && !sideMenuOpen) {
                ImGui::SetNextWindowPos(ip); ImGui::SetNextWindowSize(ImVec2(sz + 2.0f, sz + 2.0f));
                ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0)); ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
                if (ImGui::Begin("##fdreseticon", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoMove)) {
                    const ImVec2 p = ImGui::GetCursorScreenPos(); ImGui::InvisibleButton("##fdrb", ImVec2(sz, sz)); const bool hov = ImGui::IsItemHovered();
                    ImDrawList* dl = ImGui::GetWindowDrawList();
                    dl->AddRectFilled(p, ImVec2(p.x + sz, p.y + sz), hov ? IM_COL32(40, 120, 90, 235) : IM_COL32(20, 24, 30, 215), sz * 0.22f); dl->AddRect(p, ImVec2(p.x + sz, p.y + sz), IM_COL32(230, 235, 240, 200), sz * 0.22f);
                    const ImVec2 c(p.x + sz * 0.5f, p.y + sz * 0.5f); dl->PathArcTo(c, sz * 0.26f, 0.8f, 6.0f, 16); dl->PathStroke(IM_COL32(255, 255, 255, 240), 0, 1.6f);   // a round arrow: back to the start
                    dl->AddTriangleFilled(ImVec2(c.x + sz * 0.26f * 0.7f - 3.0f, c.y - sz * 0.2f), ImVec2(c.x + sz * 0.3f + 2.0f, c.y - sz * 0.05f), ImVec2(c.x + sz * 0.06f, c.y - sz * 0.05f), IM_COL32(255, 255, 255, 240));
                    if (hov) {
                        const char* tb = "Middle boxes: back to the default place and size"; ImDrawList* fg = ImGui::GetForegroundDrawList(); const float tfs = ImGui::GetFontSize() * 0.9f; const ImVec2 ts = ImGui::GetFont()->CalcTextSizeA(tfs, 10000.0f, 0.0f, tb);
                        ImVec2 tp(io.MousePos.x + 14.0f, io.MousePos.y + 18.0f); tp.x = (std::max)(2.0f, (std::min)(tp.x, io.DisplaySize.x - ts.x - 14.0f));
                        fg->AddRectFilled(ImVec2(tp.x - 6.0f, tp.y - 4.0f), ImVec2(tp.x + ts.x + 6.0f, tp.y + ts.y + 4.0f), IM_COL32(18, 22, 28, 245), 4.0f); fg->AddText(ImGui::GetFont(), tfs, tp, IM_COL32(240, 244, 248, 255), tb);
                    }
                    if (ImGui::IsItemClicked()) { h.cx = defaultFrameAdvantageHints.cx; h.cy = defaultFrameAdvantageHints.cy; h.cscale = defaultFrameAdvantageHints.cscale; SaveAllSettings(); }
                }
                ImGui::End(); ImGui::PopStyleVar(2);
            }
        }
    }
    void DrawWebTop() { WebDrawTopNow(); FdSideTick(); SideMenuTop(); HudPush(); GcTick(); }   // the side menu of the panel icons is drawn last, above every overlay   // called by the render hook after everything else: browser windows set to "Top"
    void Init(ImGuiIO& io, ImFont* notificationFont) {
        SlowGuard sgWhole("the whole mod frame (menu::Init)");
        const char* title = globals::voiceOnly ? "T8-VoiceOfDestruction Pro" : "T8-FrameOfDestruction Pro";
        if (!isOpen) VoiceChat::microphoneTest = false;
        if (kv::userSettings && VoiceChat::voiceSettingsDirty.exchange(false)) SaveAllSettings();
        if (kv::userSettings) SettingsFlush(false);
        PollMicrophoneKey(io);
        // (the in-battle voice tile is drawn inside ExtrasFrame, in the same layer as the other tiles: before this it was drawn BEFORE the camera windows and a camera window could cover it)
        DrawLoungeVoiceHUD(io, notificationFont);
        DrawWebWindows(io);
        OvLiveMouseTick(io);
        { SlowGuard sg("GfxFrame (graphics)"); GfxFrame(io, notificationFont); }
        { SlowGuard sg("MvsFrame (movesets)"); MvsFrame(); }
        { SlowGuard sg("LabFrame (research lab)"); LabFrame(); } TrimAsksTick();
        { SlowGuard sg("MhFrame (matches)"); MhFrame(); }
        LwFrame(GetTickCount64());   // log watcher: cache of running logs, black box, auto-off timer (a few in-memory reads)
        { SlowGuard sg("TtFrame (tournament)"); TtFrame(); }
        ExtrasFrame(io, notificationFont, [&] { DrawMatchupMic(io, notificationFont); }, [&] { DrawNotifications(io, notificationFont); });
        UpdFrame();   // the "try the old addresses" setting reaches the readers
        AlDrawToast(io);   // game start: which address list was loaded
        EngNetDraw(io);
        FdNetDraw(io);
        EngInfoDraw(io, notificationFont);
        EngStageDraw(io, notificationFont);
        static bool announced = false;
        if (!announced) {
            std::string hello = "Module loaded.\nPress " + HotkeyName(globals::openMenuKey) + " to open the menu.";
            if (Ex.chat && Ex.chatKey) hello += "\nPress " + HotkeyName(Ex.chatKey) + " for text chat.";
            if (Ex.camKey) hello += "\nPress " + HotkeyName(Ex.camKey) + " for cameras (" + std::string(VoiceChat::camMaster.load() ? "on" : "off") + ").";
            Notify(title, hello.c_str(), 7.0);
            announced = true;
        }

        if (frameAdvantageHints.fontSize == 0.0f) {
            frameAdvantageHints.fontSize = DefaultFontSize() * LookSizeScale(frameAdvantageHints.look);
        }

        io.MouseDrawCursor = isOpen;

        if (!isOpen) {
            if (ImGui::GetCurrentContext()->OpenPopupStack.Size > 0) ImGui::ClosePopupToLevel(0, false);   // only when a pop-up really is open (closing level 0 of an empty stack is an ImGui assertion)
            closeAllPopups = false; pageReopen = true; lwGuideOpen = false; lwAsk = 0;   // the menu key closes the overlay AND every pop-up window; reopening shows only the overlay
            return;
        }
        {   // page memory: restart (only when "remember after restart" is ticked) and while playing (F1 off / on)
            static bool pageRestored = false;
            if (!pageRestored) { pageRestored = true; if (Ex.rememberPage) { currentSection = std::clamp(Ex.lastPage, 0, 14); if (globals::voiceOnly && currentSection == 1) currentSection = 2; } else Ex.lastTab = 0; }
            if (pageReopen) { pageReopen = false; tabRestore = true; if (!Ex.rememberSession) { if (!globals::voiceOnly) currentSection = 1; Ex.lastTab = 0; } }   // "remember while playing" off: every opening starts on the default page and tab
            if (Ex.lastPage != currentSection) { Ex.lastPage = currentSection; if (Ex.rememberPage) SaveAllSettings(); }
        }
        if (ImGui::IsKeyPressed(ImGuiKey_Escape, false) && ImGui::GetCurrentContext()->OpenPopupStack.Size > 0) ImGui::ClosePopupToLevel(0, true);   // Esc closes any pop-up window while the overlay is open
        {   // a click outside a modal pop-up (rename, delete, edit, update window...) acts as Esc. The one "Setup offered" window waits for an answer, so it is left alone.
            ImGuiContext& gc = *ImGui::GetCurrentContext();
            if (ImGui::IsMouseClicked(0) && gc.OpenPopupStack.Size > 0) {
                const ImGuiPopupData& pd = gc.OpenPopupStack.back();
                if (pd.Window && (pd.Window->Flags & ImGuiWindowFlags_Modal) && pd.OpenFrameCount < gc.FrameCount - 1 && !pd.Window->Rect().Contains(io.MousePos) && strncmp(pd.Window->Name, "Setup offered", 13) != 0)
                { io.AddKeyEvent(ImGuiKey_Escape, true); io.AddKeyEvent(ImGuiKey_Escape, false); }   // exactly the same as pressing Esc next frame: each window then resets its own state (a delete question, a rename box...)
            }
        }

        // Reapply the base theme: resize/fullscreen transitions recreate ImGui.
        {
            ApplyTheme();
        }

        // Scale from a fresh copy each frame, and restore the shared overlay font/style.
        struct MenuStyleScope {
            ImGuiStyle style = ImGui::GetStyle();
            ImFont* font;
            float fontScale;
            MenuStyleScope(ImFont* value, float scale) : font(value), fontScale(value->Scale) {
                ImGui::GetStyle().ScaleAllSizes(scale);
                font->Scale = 17.5f * scale / font->FontSize;
                ImGui::PushFont(font);
            }
            ~MenuStyleScope() {
                ImGui::PopFont();
                font->Scale = fontScale;
                ImGui::GetStyle() = style;
            }
        };
        if (io.DisplaySize.x <= 0 || io.DisplaySize.y <= 0) return;
        const float scale = std::min(io.DisplaySize.x / 1920.0f, io.DisplaySize.y / 1080.0f) * std::clamp(globals::menuScalePercent, 10, 500) / 100.0f;
        MenuStyleScope menuStyle(notificationFont ? notificationFont : ImGui::GetFont(), scale);

        // Refit after resolution changes, including changes while the menu was closed.
        static float previousScale = 0.0f;
        static ImVec2 previousSize, previousPos;
        const float margin = 16.0f * scale;
        ImGuiWindowFlags flags = ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar;
        const ImVec2 maxSize(io.DisplaySize.x - 2 * margin, io.DisplaySize.y - 2 * margin);
        ImGui::SetNextWindowSizeConstraints(ImVec2(std::min(960.0f * scale, maxSize.x), std::min(450.0f * scale, maxSize.y)), maxSize);
        if (previousScale != scale) {
            const ImVec2 size = previousScale > 0 ? ImVec2(previousSize.x * scale / previousScale, previousSize.y * scale / previousScale) : ImVec2(1100 * scale, 800 * scale);
            ImGui::SetNextWindowSize(ImVec2(std::min(size.x, maxSize.x), std::min(size.y, maxSize.y)));
        }
        ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f), ImGuiCond_FirstUseEver, ImVec2(0.5f, 0.5f));
        static bool fsRequest = false, fsRestore = false; static ImVec2 fsSize(0, 0), fsPos(0, 0);   // the full-screen button: remembers the size it came from
        static bool winRestored = false;   // "Remember overlay size and position": applied once, the first time the overlay opens after the game starts
        if (!winRestored) {
            winRestored = true;
            if (Ex.rememberWin && Ex.winW > 0 && Ex.winH > 0) {
                ImGui::SetNextWindowSize(ImVec2(std::clamp(Ex.winW * scale / 100.0f, 100.0f, maxSize.x), std::clamp(Ex.winH * scale / 100.0f, 100.0f, maxSize.y)));
                ImGui::SetNextWindowPos(ImVec2(Ex.winX / 1000.0f * io.DisplaySize.x, Ex.winY / 1000.0f * io.DisplaySize.y));
            }
        }
        if (menuFullToggle) {   // full screen key / double-click on the header / the header button: the same action
            menuFullToggle = false;
            const bool wasFull = previousSize.x >= maxSize.x - 3 && previousSize.y >= maxSize.y - 3;
            if (wasFull) { fsRestore = true; if (fsSize.x <= 0) { fsSize = ImVec2(1100 * scale, 800 * scale); fsPos = ImVec2((io.DisplaySize.x - fsSize.x) * 0.5f, (io.DisplaySize.y - fsSize.y) * 0.5f); } }
            else { fsRestore = false; fsSize = previousSize; fsPos = previousPos; }
            fsRequest = true;
        }
        if (fsRequest) {
            fsRequest = false;
            if (fsRestore) { ImGui::SetNextWindowSize(ImVec2(std::clamp(fsSize.x, 100.0f, maxSize.x), std::clamp(fsSize.y, 100.0f, maxSize.y))); ImGui::SetNextWindowPos(fsPos); }
            else { ImGui::SetNextWindowSize(maxSize); ImGui::SetNextWindowPos(ImVec2(margin, margin)); }
        }

        if (!ImGui::Begin(title, &isOpen, flags)) { ImGui::End(); return; }
        menuGrowPx = (std::max)(0.0f, ImGui::GetWindowHeight() - 800.0f * scale);   // the lists (people, matches, sets) get this much taller when the overlay is made bigger
        previousScale = scale;
        previousSize = ImGui::GetWindowSize(); previousPos = ImGui::GetWindowPos();
        if (Ex.rememberWin && !ImGui::IsMouseDown(0) && scale > 0) {   // keep the saved size / position up to date (only compared when no mouse button is held; saved only when it changed)
            const int w = (int)(previousSize.x / scale * 100.0f + 0.5f), h = (int)(previousSize.y / scale * 100.0f + 0.5f);
            const int x = (int)(previousPos.x / io.DisplaySize.x * 1000.0f + 0.5f), y = (int)(previousPos.y / io.DisplaySize.y * 1000.0f + 0.5f);
            if (w != Ex.winW || h != Ex.winH || x != Ex.winX || y != Ex.winY) { Ex.winW = w; Ex.winH = h; Ex.winX = std::clamp(x, 0, 1000); Ex.winY = std::clamp(y, 0, 1000); SaveAllSettings(); }
        }
        const ImVec2 position = ImGui::GetWindowPos();
        ImGui::SetWindowPos(ImVec2(
            std::clamp(position.x, margin, std::max(margin, io.DisplaySize.x - previousSize.x - margin)),
            std::clamp(position.y, margin, std::max(margin, io.DisplaySize.y - previousSize.y - margin))));
        ImGui::AlignTextToFramePadding();
        ImGui::TextColored(Theme().accent, "%s", title);
        // Header controls. One grid, every small control the same height, both rows end at the same right edge. An R appears only when the value is not the default (its place stays reserved).
        //   row 1:  [Menu: F1][Reset]            [colour scheme][R]   [CLOSE]
        //   row 2:  [ ] Streamer  [list height][R] [menu size][R] [transparency][R]   [full screen]
        const float hdrFs = ImGui::GetFontSize();                          // normal text size (before the small header font)
        const float hdrH = hdrFs * 0.8f + 2.0f * scale, hdrG = 5.0f * scale, hdrCloseW = 84.0f * scale, hdrCloseH = 26.0f * scale;
        const float hdrSl = 112.0f * scale, hdrWL = 112.0f * scale, hdrWS = 100.0f * scale, hdrKeyW = 118.0f * scale, hdrKeyR = 52.0f * scale, hdrStW = 96.0f * scale, hdrSKW = 58.0f * scale;
        const float hdrFsz = hdrH * 1.3f;                                                      // full-screen box (a little bigger)
        const float hdrRx = ImGui::GetWindowWidth() - ImGui::GetStyle().WindowPadding.x;      // right edge of the content
        const float hdrX2 = hdrRx - hdrCloseW - hdrG;                                           // right edge of the small controls
        const float xFs = hdrRx - hdrFsz, xR3 = hdrX2 - hdrH, xSl = xR3 - hdrG - hdrSl, xR2 = xSl - hdrG - hdrH, xSz = xR2 - hdrG - hdrWS, xR1 = xSz - hdrG - hdrH, xLi = xR1 - hdrG - hdrWL;
        const float xSR = xLi - 2 * hdrG - hdrH, xSK = xSR - hdrG - hdrSKW, xSt = xSK - hdrG - hdrStW, xKR = xSl - 3 * hdrG - hdrKeyR, xKey = xKR - hdrG - hdrKeyW;
        const auto resetBtn = [&](const char* id, bool atDefault, const char* tip) {   // small square "R" = back to the default; only drawn when the value is not the default
            if (atDefault) return false;
            ImGui::PushID(id); const bool hit = ImGui::Button("R", ImVec2(hdrH, hdrH)); ImGui::PopID();
            if (ImGui::IsItemHovered()) TipShow("%s", tip);
            return hit;
        };
        {   // row 1: the menu key (+ always-visible Reset), colour scheme (+R), a smaller CLOSE on the far right
            const std::string keyLabel = (bindingMenuKey ? std::string("press a key...") : "Menu: " + HotkeyName(globals::openMenuKey)) + "##hdrkey";
            const float keyBtnW = (std::max)(hdrKeyW, ImGui::CalcTextSize(keyLabel.c_str(), nullptr, true).x * 0.8f + 12.0f * scale);   // grows with a long key such as Ctrl + Alt + F3; the icons move left to make room
            const float xKeyW = xKR - hdrG - keyBtnW;
            ImGui::SameLine(xKeyW);
            const float y0 = (std::max)(2.0f * scale, ImGui::GetCursorPosY() - 6.0f * scale);
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(4 * scale, 1 * scale)); ImGui::SetWindowFontScale(0.8f);
            const float yItem = y0 + (hdrCloseH - hdrH) * 0.5f;                 // one height for every control on this row (set again after each SameLine so none of them can drift by a pixel)
            ImGui::SetCursorPosY(yItem);
            {   // the menu key (same setting as 'Menu key' on the VOICE, TEXT, CAMERA page): click to assign. Reset is always there because this is the main overlay key.
                { const float xPw = xKeyW - (Ex.lwIcon ? 2.0f : 1.0f) * (hdrG + hdrH * 3.0f); if (Ex.pwIcon && xPw > ImGui::GetStyle().WindowPadding.x + ImGui::CalcTextSize(title).x + 12.0f * scale) { PwHeaderIcon(xPw, yItem, hdrH); ImGui::SameLine(xKeyW); ImGui::SetCursorPosY(yItem); } }   // features icon, left of the log icon (only when there is room)
                if (Ex.lwIcon && xKeyW - hdrG - hdrH * 3.0f > ImGui::GetStyle().WindowPadding.x + ImGui::CalcTextSize(title).x + 12.0f * scale) { LwHeaderIcon(xKeyW - hdrG - hdrH * 3.0f, yItem, hdrH); ImGui::SameLine(xKeyW); ImGui::SetCursorPosY(yItem); }   // log icon right next to the menu key (grey "Logs" while nothing runs, coloured with a number while logs run)

                if (ImGui::Button(keyLabel.c_str(), ImVec2(keyBtnW, hdrH))) { bindingMenuKey = true; bindingMicrophoneKey = false; bindingExtra = 0; }
                if (ImGui::IsItemHovered()) TipShow("Menu key: %s\nClick, then press a key (Ctrl / Alt / Shift allowed, Esc cancels).", HotkeyName(globals::openMenuKey).c_str());
                ImGui::SameLine(xKR); ImGui::SetCursorPosY(yItem);
                if (ImGui::Button("Reset##hdrkeyr", ImVec2(hdrKeyR, hdrH))) { globals::openMenuKey = VK_F1; bindingMenuKey = false; SaveAllSettings(); }
                if (ImGui::IsItemHovered()) TipShow("Menu key back to F1");
            }
            ImGui::SameLine(xSl); ImGui::SetCursorPosY(yItem); MenuThemeCombo("##toptheme", hdrSl, true);
            if (ImGui::IsItemHovered()) TipShow("Colour scheme");
            ImGui::SameLine(xR3); ImGui::SetCursorPosY(yItem);
            if (resetBtn("rt", globals::uiTheme == 0, "Reset colour scheme")) { globals::uiTheme = 0; SaveAllSettings(); }
            ImGui::SetWindowFontScale(1.0f); ImGui::PopStyleVar();
            ImGui::SameLine(hdrRx - hdrCloseW); ImGui::SetCursorPosY(y0);
            if (ImGui::Button("CLOSE", ImVec2(hdrCloseW, hdrCloseH))) { isOpen = false; closeAllPopups = true; }
        }
        ImGui::TextDisabled(globals::voiceOnly ? "VOICE CHAT  /  TEKKEN 8" : "TRAINING OVERLAY  /  TEKKEN 8");
        SideDrawPopup();   // the list behind the gear of the Sides drop-down
        PwDrawPopups();   // the list behind the features icon
        LwDrawPopups();   // the list behind the log icon, its right-click menu and the "hide the icon?" question
        {   // row 2 (same row as VOICE CHAT / TEKKEN 8): streamer mode, list height, menu size, menu transparency (each with R when changed) and full screen. Same settings as in the chapters; only short hover tips (streamer mode has a list).
            ImGui::SameLine(xSt);
            ImGui::SetCursorPosY(ImGui::GetCursorPosY() + (hdrFs - hdrH) * 0.5f);   // centre the small controls on the text of this row
            const float hdrRowY = ImGui::GetCursorPosY(); const float hdrRowTextW = ImGui::CalcTextSize(globals::voiceOnly ? "VOICE CHAT  /  TEKKEN 8" : "TRAINING OVERLAY  /  TEKKEN 8").x;
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(4 * scale, 1 * scale)); ImGui::SetWindowFontScale(0.8f);
            // The streamer group sits right against the list-height drop-down (no empty gap), and the SIDES group sits right against the streamer group.
            const float stBoxW = ImGui::GetFrameHeight() + ImGui::GetStyle().ItemInnerSpacing.x + ImGui::CalcTextSize("Streamer").x + 2.0f * scale;
            // Row 2 is laid out from the right. When the header is too narrow, the three drop-downs and the Sides drop-down shrink together (never below 40%), so the Sides group is always there and nothing overlaps.
            const float comboW0 = ImGui::CalcTextSize("Sides: Right (P2)").x + 2.0f * ImGui::GetStyle().FramePadding.x + ImGui::GetFrameHeight() + 4.0f * scale;
            const float rowLeft = ImGui::GetStyle().WindowPadding.x + hdrRowTextW + 12.0f * scale;
            const float fixedW = stBoxW + hdrG + hdrSKW + hdrG + hdrH + 3.0f * (hdrG + hdrH) + 2.0f * (hdrG + hdrH) + 8.0f * hdrG;
            const float varW0 = hdrWL + hdrWS + hdrSl + comboW0;
            const float shr = std::clamp((hdrX2 - rowLeft - fixedW) / varW0, 0.4f, 1.0f);
            const float wL = hdrWL * shr, wS = hdrWS * shr, wSl = hdrSl * shr, comboW = comboW0 * shr;
            const float xSl2 = xR3 - hdrG - wSl, xR2b = xSl2 - hdrG - hdrH, xSz2 = xR2b - hdrG - wS, xR1b = xSz2 - hdrG - hdrH, xLi2 = xR1b - hdrG - wL;
            const float xSR2 = xLi2 - 2.0f * hdrG - hdrH, xSK2 = xSR2 - hdrG - hdrSKW, xSt2 = xSK2 - hdrG - stBoxW;
            {   // SIDES: one drop-down ("Sides: Auto") for where MY tile, camera window, controller panel and scoreboard go (Auto / left / right / Custom). The gear (only for Custom) and the R keep their places so nothing jumps or overlaps.
                const float groupW = comboW + hdrG + hdrH + hdrG + hdrH, xSide = xSt2 - 3.0f * hdrG - groupW;
                {
                    ImGui::SameLine(xSide); ImGui::SetCursorPosY(hdrRowY);
                    SideUniversalCombo("##topsides", comboW, true, true);
                    if (ImGui::IsItemHovered()) TipShow("Sides: where MY tile, camera window, controller panel and scoreboard go on the game screen. The opponent's go on the other side.\nNow: %s\nAuto follows the side you really stand on. Custom lets each one have its own (the gear opens the list).\nThe same settings as in VOICE, TEXT, CAMERA > Voice, Effects & Text, the Camera tab, the controller section and the scoreboard row.", kSideAll[SideDropIndex()]);
                    ImGui::SameLine(xSide + comboW + hdrG); ImGui::SetCursorPosY(hdrRowY);
                    if (SideDropIndex() == 3) SideGear(hdrH); else ImGui::Dummy(ImVec2(hdrH, hdrH));
                    ImGui::SameLine(xSide + comboW + hdrG + hdrH + hdrG); ImGui::SetCursorPosY(hdrRowY);
                    if (SideAnyNotAuto()) { if (ImGui::Button("R##topsidesr", ImVec2(hdrH, hdrH))) SideSetAll(0); if (ImGui::IsItemHovered()) TipShow("Every overlay back to Auto"); } else ImGui::Dummy(ImVec2(hdrH, hdrH));
                }
            }
            ImGui::SameLine(xSt2); ImGui::SetCursorPosY(hdrRowY);
            { bool st = Ex.streamer; if (ImGui::Checkbox("Streamer##hdrstream", &st)) { Ex.streamer = st; ExtrasApplyRuntime(); SaveAllSettings(); } if (ImGui::IsItemHovered()) StreamerTooltip(); }
            ImGui::SameLine(xSK2);
            {   // streamer-mode hotkey: a small button (Assign / the key), and an R once a key is assigned
                const bool bs = bindingExtra == 92;
                const std::string sk = (bs ? std::string("press...") : Ex.keyStreamer ? HotkeyName(Ex.keyStreamer) : std::string("Assign")) + "##hdrskey";
                if (ImGui::Button(sk.c_str(), ImVec2(hdrSKW, hdrH))) { bindingExtra = 92; bindingMicrophoneKey = false; bindingMenuKey = false; }
                if (ImGui::IsItemHovered()) TipShow(Ex.keyStreamer ? "Streamer mode key (click to change)" : "Streamer mode key: not assigned (click to set)");
                ImGui::SameLine(xSR2); if (resetBtn("rsk", Ex.keyStreamer == 0 && !bs, "Remove the streamer mode key")) { Ex.keyStreamer = 0; if (bindingExtra == 92) bindingExtra = 0; SaveAllSettings(); }
            }
            ImGui::SameLine(xLi2);
            TblHCombo("##toplists", wL / ImGui::GetFontSize(), "List height");
            ImGui::SameLine(xR1b); if (resetBtn("rl", Ex.tblH == 1, "Reset list height")) { Ex.tblH = 1; SaveAllSettings(); }
            ImGui::SameLine(xSz2); MenuSizeCombo("##topsize", wS, true);
            if (ImGui::IsItemHovered()) TipShow("Menu size");
            ImGui::SameLine(xR2b); if (resetBtn("rs", SnapMenuSize(globals::menuScalePercent) == 100, "Reset menu size")) { globals::menuScalePercent = 100; SaveAllSettings(); }
            ImGui::SameLine(xSl2); ImGui::SetNextItemWidth(wSl);
            int topTransp = globals::menuTransparencyPercent;
            if (ImGui::SliderInt("##toptransp", &topTransp, 0, 100, "%d%%")) globals::menuTransparencyPercent = std::clamp(topTransp, 0, 100);
            if (ImGui::IsItemDeactivatedAfterEdit()) SaveAllSettings();
            if (ImGui::IsItemHovered()) TipShow("Menu transparency");
            ImGui::SameLine(xR3); if (resetBtn("rtr", globals::menuTransparencyPercent == 10, "Reset transparency")) { globals::menuTransparencyPercent = 10; SaveAllSettings(); }
            ImGui::SameLine(xFs); ImGui::SetCursorPosY(ImGui::GetCursorPosY() - (hdrFsz - hdrH) * 0.5f);   // a little bigger than the others, centred on the same line
            {   // full screen / restore (like a browser window): the overlay fills the screen, press again to go back to the size it had
                const ImVec2 at = ImGui::GetCursorScreenPos();
                const bool isFull = ImGui::GetWindowWidth() >= maxSize.x - 3 && ImGui::GetWindowHeight() >= maxSize.y - 3;
                if (ImGui::Button("##fullscr", ImVec2(hdrFsz, hdrFsz))) menuFullToggle = true;
                if (ImGui::IsItemHovered()) TipShow(isFull ? "Back to the previous size (or double-click the header)" : "Full screen (or double-click the header)");
                ImDrawList* dl = ImGui::GetWindowDrawList(); const ImU32 col = ImGui::GetColorU32(ImGuiCol_Text); const float q = hdrFsz * 0.26f, th = 1.3f * scale; const ImVec2 c(at.x + hdrFsz * 0.5f, at.y + hdrFsz * 0.5f);
                if (!isFull) dl->AddRect(ImVec2(c.x - q, c.y - q), ImVec2(c.x + q, c.y + q), col, 0, 0, th);
                else { dl->AddRect(ImVec2(c.x - q, c.y - q * 0.3f), ImVec2(c.x + q * 0.3f, c.y + q), col, 0, 0, th); dl->AddLine(ImVec2(c.x - q * 0.3f, c.y - q), ImVec2(c.x + q, c.y - q), col, th); dl->AddLine(ImVec2(c.x + q, c.y - q), ImVec2(c.x + q, c.y + q * 0.3f), col, th); dl->AddLine(ImVec2(c.x - q * 0.3f, c.y - q), ImVec2(c.x - q * 0.3f, c.y - q * 0.3f), col, th); }
            }
            ImGui::SetWindowFontScale(1.0f);
            ImGui::PopStyleVar();
        }
        ImGui::Separator();
        const bool onHeaderSpot = ImGui::IsWindowHovered() && !ImGui::IsAnyItemHovered() && ImGui::GetMousePos().y < ImGui::GetCursorScreenPos().y;
        if (onHeaderSpot && ImGui::IsMouseDoubleClicked(0)) menuFullToggle = true;   // double-click an empty spot of the header = full screen / back
        if (onHeaderSpot && ImGui::IsMouseClicked(1)) ImGui::OpenPopup("##hdrctx");   // right-click an empty spot of the header = quick options
        if (ImGui::BeginPopup("##hdrctx")) {
            const bool full = previousSize.x >= maxSize.x - 3 && previousSize.y >= maxSize.y - 3;
            if (ImGui::MenuItem(full ? "Back to the previous size" : "Full screen")) menuFullToggle = true;
            if (ImGui::BeginMenu("Menu size")) { const int cur = SnapMenuSize(globals::menuScalePercent); for (const auto& sz : kMenuSizes) if (ImGui::MenuItem(sz.label, nullptr, sz.percent == cur)) { globals::menuScalePercent = sz.percent; SaveAllSettings(); } ImGui::EndMenu(); }
            if (ImGui::BeginMenu("Colour scheme")) { for (int i = 0; i < kThemeCount; ++i) if (ImGui::MenuItem(kThemes[i].name, nullptr, globals::uiTheme == i)) { globals::uiTheme = i; SaveAllSettings(); } ImGui::EndMenu(); }
            ImGui::Separator();
            if (ImGui::MenuItem("Streamer mode", nullptr, Ex.streamer)) { Ex.streamer = !Ex.streamer; ExtrasApplyRuntime(); SaveAllSettings(); }
            if (ImGui::IsItemHovered()) StreamerTooltip();
            if (ImGui::MenuItem("Remember overlay size and position", nullptr, Ex.rememberWin)) { Ex.rememberWin = !Ex.rememberWin; SaveAllSettings(); }
            if (ImGui::MenuItem("Pin header (top stays in view)", nullptr, Ex.pinHeader)) { Ex.pinHeader = !Ex.pinHeader; SaveAllSettings(); }
            if (ImGui::MenuItem("Block game keyboard + mouse", nullptr, Ex.blockKM)) { Ex.blockKM = !Ex.blockKM; SaveAllSettings(); }
            if (ImGui::MenuItem("Block game controllers", nullptr, Ex.blockPads)) { Ex.blockPads = !Ex.blockPads; SaveAllSettings(); }
            ImGui::Separator();
            if (ImGui::MenuItem("Reset the header")) { globals::openMenuKey = VK_F1; bindingMenuKey = false; globals::uiTheme = 0; globals::menuScalePercent = 100; globals::menuTransparencyPercent = 10; Ex.tblH = 1; SaveAllSettings(); }
            if (ImGui::MenuItem("Close")) { isOpen = false; closeAllPopups = true; }
            ImGui::EndPopup();
        }

        if (lwGoSection >= 0) { currentSection = lwGoSection; lwGoSection = -1; }
        lwCurPage = currentSection;   // the log dots on tabs and sections need to know which page is showing   // "Go there" from the log list: open that left-menu page
        // Левая панель навигации (фиксированная ширина)
        ImGui::BeginChild("NavigationWrap", ImVec2(200 * scale, 0), false, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);   // the chapter list stays at the top; only the buttons below it scroll
        {   // quick chapter select: only changes which chapter is shown (the same as pressing its button)
            static const char* const kChTitles[15] = { "CONSOLE", "TRAINING", "VOICE, TEXT, CAMERA", "MASTER SAVE", "WINDOWS", "UPDATES & DIAGNOSTICS", "GRAPHICS", "MOVESET SELECTOR", "MATCHES & HISTORY", "TOURNAMENT TOOLS", "RESEARCH LAB", "FPS & ENGINE", "STAGE EDITOR", "HIT EFFECTS", "HUD ELEMENTS" };
            const int curCh = std::clamp(currentSection, 0, 13);
            ImGui::SetNextItemWidth(-1);
            if (ImGui::BeginCombo("##chaptergo", "Chapters...")) {
                static const int kChOrder[15] = { 1, 0, 2, 8, 9, 13, 6, 11, 12, 14, 4, 7, 10, 3, 5 };   // the same order as the buttons: HIT EFFECTS right above GRAPHICS
                for (int oi = 0; oi < 15; ++oi) {
                    const int ch = kChOrder[oi];
                    if (globals::voiceOnly && ch == 1) continue;   // the training chapter is not in this package
                    ImGui::PushID(ch);
                    if (ImGui::Selectable(kChTitles[ch], ch == curCh)) currentSection = ch;
                    ImGui::PopID();
                }
                ImGui::EndCombo();
            }
            if (ImGui::IsItemHovered()) TipShow("Pick any chapter from a list. Same as pressing its button below.");
            }

        ImGui::BeginChild("Navigation", ImVec2(-1, 0), true);

        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 10);

        // Кнопки навигации
        ImVec4 activeColor = Theme().accent;   // accent (active tab, section title)

        const auto sectionButton = [&](const char* label, int section, float height = 40) {
            const bool active = currentSection == section;
            if (active) { ImGui::PushStyleColor(ImGuiCol_Button, MixCol(Theme().button, Theme().accent, 0.6f)); ImGui::PushStyleColor(ImGuiCol_ButtonHovered, MixCol(Theme().button, Theme().accent, 0.72f)); }   // the chapter you are on: brighter, in the theme colour
            if (ImGui::Button(label, ImVec2(-1, height * scale))) currentSection = section;
            LwChapterDot(section);   // a dot when a log runs in this chapter (colour = the heaviest one)
            if (active) { ImGui::PopStyleColor(2); const ImVec2 mn = ImGui::GetItemRectMin(), mx = ImGui::GetItemRectMax(); ImGui::GetWindowDrawList()->AddRectFilled(mn, ImVec2(mn.x + 5 * scale, mx.y), ImGui::ColorConvertFloat4ToU32(Shade(Theme().accent, 1.25f))); }
            if (const int nu = UpdCount(section)) {   // a quiet amber ! badge (bottom right; the log dot is top right) when the game was patched and something needs attention
                const ImVec2 mn = ImGui::GetItemRectMin(), mx = ImGui::GetItemRectMax(); const float fs = ImGui::GetFontSize(); const ImVec2 c(mx.x - fs * 0.85f, mx.y - fs * 0.85f);
                ImDrawList* dl = ImGui::GetWindowDrawList(); dl->AddCircleFilled(c, fs * 0.42f, IM_COL32(255, 190, 60, 255)); const ImVec2 ts = ImGui::CalcTextSize("!"); dl->AddText(ImVec2(c.x - ts.x * 0.5f, c.y - ts.y * 0.5f), IM_COL32(30, 24, 10, 255), "!");
                if (ImGui::IsMouseHoveringRect(ImVec2(c.x - fs * 0.6f, c.y - fs * 0.6f), ImVec2(c.x + fs * 0.6f, c.y + fs * 0.6f)) && ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem | ImGuiHoveredFlags_ChildWindows)) {
                    std::string t = std::to_string(nu) + " thing" + (nu == 1 ? "" : "s") + " need attention after the game update:"; for (const auto& u : updIssues) if (u.section == section || section == 5) t += "\n- " + u.what + "\n  Where: " + u.where.substr(0, u.where.find(" (")) + "\n  Open the chapter and press 'Show details'.";
                    TipShow("%s", t.c_str());
                }
            }
        };
        if (globals::voiceOnly) {
            if (currentSection != 0 && currentSection != 3 && currentSection != 4 && currentSection != 5 && currentSection != 6 && currentSection != 7 && currentSection != 8 && currentSection != 9 && currentSection != 10 && currentSection != 11 && currentSection != 12 && currentSection != 13 && currentSection != 14) currentSection = 2;
            sectionButton("VOICE, TEXT\nCAMERA###sec2", 2, 56);
            ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 5);
            sectionButton("MATCHES &\nHISTORY###sec8", 8, 56);
            ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 5);
            sectionButton("TOURNAMENT\nTOOLS###sec9", 9, 56);
            ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 5);
            sectionButton("HIT EFFECTS###sec13", 13);
            ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 5);
            sectionButton("GRAPHICS", 6);
            ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 5);
            sectionButton("FPS &\nENGINE###sec11", 11, 56);
            ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 5);
            sectionButton("STAGE EDITOR###sec12", 12);
            ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 5);
            sectionButton("HUD\nELEMENTS###sec14", 14, 56);
            ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 5);
            sectionButton("WINDOWS", 4);
            ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 5);
            sectionButton("MOVESETS", 7);
            ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 5);
            sectionButton("RESEARCH\nLAB###sec10", 10, 56);
            ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 5);
            sectionButton("CONSOLE", 0);
        } else {
            sectionButton("TRAINING###sec1", 1);
            ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 5);
            sectionButton("CONSOLE", 0);
            ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 5);
        }
        if (!globals::voiceOnly) { sectionButton("VOICE, TEXT\nCAMERA###sec2", 2, 56); ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 5);sectionButton("MATCHES &\nHISTORY###sec8", 8, 56); ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 5);sectionButton("TOURNAMENT\nTOOLS###sec9", 9, 56); ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 5);sectionButton("HIT EFFECTS###sec13", 13); ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 5);sectionButton("GRAPHICS", 6); ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 5);sectionButton("FPS &\nENGINE###sec11", 11, 56); ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 5);sectionButton("STAGE EDITOR###sec12", 12); ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 5);sectionButton("HUD\nELEMENTS###sec14", 14, 56); ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 5);sectionButton("WINDOWS", 4); ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 5);sectionButton("MOVESETS", 7); ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 5);sectionButton("RESEARCH\nLAB###sec10", 10, 56); }

        // Информация о пути к файлу настроек
        ImGui::Spacing();
        ImGui::SetCursorPosY(std::max(ImGui::GetCursorPosY() + 20 * scale, ImGui::GetWindowHeight() - 250 * scale));
        ImGui::Separator();
        ImGui::Spacing();
        ImGui::SetCursorPosX(ImGui::GetStyle().WindowPadding.x);
        ImGui::TextDisabled("Version %s", globals::appVersion.c_str());
        sectionButton("MASTER SAVE", 3);
        if (ImGui::IsItemHovered()) TipShow("Save your settings under a name, switch setups in one click, share setups, import setups from friends.");
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 5);
        sectionButton("UPDATES &\nDIAGNOSTICS###sec5", 5, 56);
        {   // a small star on the button when a newer version exists (see the UPDATES page; can be turned off there)
            const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax(); const bool hov = ImGui::IsItemHovered();
            if (UpdateBadgeShown(GetTickCount64())) {
                const float pulse = 0.7f + 0.3f * sinf(static_cast<float>(GetTickCount64() % 3000) / 3000.0f * 6.2831853f);
                const ImVec2 c(b.x - 14 * scale, (a.y + b.y) * 0.5f); const float R = 7 * scale, r = 3 * scale; ImVec2 pts[10];
                for (int i = 0; i < 10; ++i) { const float an = -1.5707963f + i * 0.6283185f, rr = (i & 1) ? r : R; pts[i] = ImVec2(c.x + cosf(an) * rr, c.y + sinf(an) * rr); }
                { ImDrawList* sd = ImGui::GetWindowDrawList(); sd->PathClear(); for (int i = 0; i < 10; ++i) sd->PathLineTo(pts[i]); sd->PathFillConcave(IM_COL32(255, 205, 70, static_cast<int>(255 * pulse))); }
                if (hov) { std::string v; { std::lock_guard lock(updateMutex); v = updateLatest; } TipShow("A newer version is available%s%s. Open this page for details.", v.empty() ? "" : ": ", v.c_str()); }
            } else if (hov) TipShow("Check for updates, how to install and update, and collect your log files into one zip to send.");
        }
        MasterSaveTick();
        DrawSharePopups();
        DrawUpdatePrompt();
        TipPanelTick(); FdOppAskTick();   // the "?" panel of a long tip

        ImGui::EndChild(); // Навигация
        ImGui::EndChild(); // Конец левой панели (NavigationWrap)

        // Разделитель между панелями
        ImGui::SameLine();

        // Правая область содержимого
        const bool headerPinned = Ex.pinHeader;   // read once per frame so Begin / End always match
        ImGui::BeginChild("Content", ImVec2(0, 0), true, headerPinned ? (ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse) : ImGuiWindowFlags_None);   // pinned: the page scrolls inside "ContentBody" below

        // Заголовок текущего раздела
        const char* sectionTitles[] = { "CONSOLE", "TRAINING", "VOICE, TEXT, CAMERA", "MASTER SAVE", "WINDOWS", "UPDATES & DIAGNOSTICS", "GRAPHICS", "MOVESET SELECTOR", "MATCHES & HISTORY", "TOURNAMENT TOOLS", "RESEARCH LAB", "FPS & ENGINE", "STAGE EDITOR", "HIT EFFECTS", "HUD ELEMENTS" };
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 10);
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 10);
        const float titleY = ImGui::GetCursorPosY();
        ImGui::TextColored(activeColor, "%s", sectionTitles[std::clamp(currentSection, 0, 14)]);
        {   // small tickboxes on the right (every page). Left pair: what the game may still receive while this overlay is open (applies to ALL pages and tabs). Right pair (not on the Master save page): reopen on the page and tab used last.
            const float yTop = titleY - 9.0f * scale;   // the whole block sits a little higher
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(1, 0));
            ImGui::SetWindowFontScale(0.8f);
            const float xBlock = (currentSection != 3 ? ImGui::GetWindowWidth() - 520 * scale : ImGui::GetWindowWidth() - 270 * scale);
            ImGui::SetCursorPos(ImVec2(xBlock, yTop));
            if (ImGui::Checkbox("Block game keyboard + mouse##blockkm", &Ex.blockKM)) SaveAllSettings();
            if (ImGui::IsItemHovered()) TipShow("Default ON. While the overlay is open, your keyboard and mouse do not control the game (typing in the menu or a browser window presses no game buttons).\nApplies to every page and tab of the overlay.\nThe menu key and the mod's own hotkeys keep working. When the overlay is closed the game gets its keyboard and mouse back.");
            const float rowStep = ImGui::GetCursorPosY() - yTop;
            const auto keyLine = [&](const char* tag, int bindId, int* key, float y, const char* what) {   // a tiny "Key: ..." button and an "R" reset button under a tickbox (unassigned by default; the key flips the same switch)
                ImGui::SetWindowFontScale(0.68f); ImGui::SetCursorPos(ImVec2(xBlock + 20 * scale, y)); ImGui::PushID(tag);
                const bool binding = bindingExtra == bindId;
                if (ImGui::SmallButton((binding ? std::string("press a key...") : *key ? HotkeyName(*key) : std::string("Assign")).c_str())) { bindingExtra = bindId; bindingMicrophoneKey = false; bindingMenuKey = false; }
                if (ImGui::IsItemHovered()) TipShow("Default: not assigned. Click, then press the key (or hold Ctrl / Alt / Shift and press it, for example Ctrl + F7) that switches '%s' on / off (the same switch as the tickbox above).\nEsc cancels, Backspace clears. The key also works while the overlay is closed.", what);
                ImGui::SameLine(0, 4);
                ImGui::BeginDisabled(*key == 0 && !binding); if (ImGui::SmallButton("R")) { *key = 0; if (bindingExtra == bindId) bindingExtra = 0; SaveAllSettings(); } ImGui::EndDisabled();
                if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) TipShow("Reset: remove the hotkey (back to not assigned).");
                ImGui::PopID(); ImGui::SetWindowFontScale(0.8f);
            };
            keyLine("kmkey", 90, &Ex.keyBlockKM, yTop + rowStep, "Block game keyboard + mouse");
            ImGui::SetCursorPos(ImVec2(xBlock, yTop + 2 * rowStep));
            if (ImGui::Checkbox("Block game controllers##blockpads", &Ex.blockPads)) SaveAllSettings();
            if (ImGui::IsItemHovered()) TipShow("Default OFF. While the overlay is open, game controllers (XInput and non-XInput) do not control the game: sticks stay centred, no button is pressed.\nApplies to every page and tab of the overlay.\nSome controllers that the game reads in a different way may not be covered.");
            keyLine("padkey", 91, &Ex.keyBlockPads, yTop + 3 * rowStep, "Block game controllers");
            if (currentSection != 3) {
                ImGui::SetCursorPos(ImVec2(ImGui::GetWindowWidth() - 250 * scale, yTop));
                if (ImGui::Checkbox("Remember page after restart##rempage", &Ex.rememberPage)) { Ex.lastPage = currentSection; SaveAllSettings(); }
                if (ImGui::IsItemHovered()) TipShow("Default OFF. For restarting Tekken only: when ON, the next time you start the game the overlay opens on the page and tab you used last.\nWhile the game keeps running, this box does nothing (see the box below).\nIt only changes which page opens first; no settings change.");
                ImGui::SetCursorPos(ImVec2(ImGui::GetWindowWidth() - 250 * scale, yTop + rowStep));
                if (ImGui::Checkbox("Pin header (top stays in view)##pinhdr", &Ex.pinHeader)) SaveAllSettings();
                if (ImGui::IsItemHovered()) TipShow("Default ON. The page title and the tickboxes above the line stay in view while the page below scrolls.\nOFF: the whole page, title included, scrolls together (the old way). Takes effect at once.");
                ImGui::SetCursorPos(ImVec2(ImGui::GetWindowWidth() - 250 * scale, yTop + 2 * rowStep));
                if (ImGui::Checkbox("Remember page while playing##remsess", &Ex.rememberSession)) SaveAllSettings();
                if (ImGui::IsItemHovered()) TipShow("Default ON. While Tekken keeps running: when you close the overlay with F1 (or your menu key) and open it again, it comes back on the same page and tab you left.\nWhen OFF, every time you open the overlay it starts on the default page and the first tab.\nThis never survives a game restart; use the box above for that.");
            }
            ImGui::SetWindowFontScale(1.0f);
            ImGui::PopStyleVar();
            ImGui::SetCursorPos(ImVec2(ImGui::GetCursorPosX(), yTop + 3.75f * rowStep));   // below the last row (the key buttons), so the line never cuts through them
        }
        ImGui::Separator();

        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 10);

        TrimAsksDraw();
        if (headerPinned) ImGui::BeginChild("ContentBody", ImVec2(0, 0), ImGuiChildFlags_None);   // the title and the tickboxes above the line stay put; only the page below scrolls
        // Отображение содержимого в зависимости от выбранного раздела
        DrawUpdBanner(currentSection);   // after a game update: what is wrong in this chapter, where, and what to press (nothing when all is fine)
        switch (currentSection) {
        case 3: DrawMasterSavePage(); break;
        case 4: DrawWindowsPage(); break;
        case 5: DrawDiagPage(); break;
        case 6: DrawGraphicsPage(); break;
        case 7: DrawMovesetPage(); break;
        case 8: DrawMatchesPage(); break;
        case 9: DrawTournamentPage(); break;
        case 10: DrawLabPage(); break;
        case 11: DrawFpsEnginePage(); break;
        case 12: DrawStagesPage(); break;
        case 13: DrawHitFxPage(); break;
        case 14: DrawHudPage(); break;
        case 2: {
            VoiceChat::PeerView peer;
            bool inLounge = false;
            size_t loungeConnections = 0;
            {
                std::lock_guard lock(VoiceChat::presentationMutex);
                peer = VoiceChat::peerView;
                inLounge = VoiceChat::FreshLounge(VoiceChat::loungeView, GetTickCount64());
                if (inLounge) for (const auto& member : VoiceChat::loungeView.members)
                    if (!member.self && member.peer.connected) ++loungeConnections;
            }
            std::string status, error;
            std::vector<VoiceChat::Microphone> microphones;
            std::vector<VoiceChat::SpeakerDevice> speakers;
            {
                std::lock_guard lock(VoiceChat::voiceMutex);
                status = VoiceChat::voiceStatus; error = VoiceChat::audioError; microphones = VoiceChat::microphones; speakers = VoiceChat::outputs;
            }
            static int curTab = 0;   // reopens on the tab used last (see tabRestore / rememberSession)
            const auto tabFlag = [&](int i) { return (tabRestore && Ex.lastTab == i) ? ImGuiTabItemFlags_SetSelected : ImGuiTabItemFlags_None; };
            if (ImGui::BeginTabBar("VoiceChatTabs")) {
                if (LwTabItem("Voice, Effects & Text", tabFlag(0))) { curTab = 0;
                    DrawTabPresets(0);
                    if (inLounge) ImGui::Text("Voice connections: %zu", loungeConnections);
                    else ImGui::TextWrapped("Connection: %s", HideIds(status).c_str());
                    DrawVoiceParticipants(scale);
                    ImGui::Spacing();
                    DrawChatSection();
                    ImGui::Separator();
                    DrawVoiceHotkeys();
                    if (ImGui::CollapsingHeader("AUDIO SETTINGS (voice chat, microphone, speakers, gain)", ImGuiTreeNodeFlags_DefaultOpen)) {   // open by default; click the title to fold it away
                    bool enabled = VoiceChat::voiceEnabled.load();
                    if (ImGui::Checkbox("Enable voice chat", &enabled)) { VoiceChat::voiceEnabled = enabled; SaveAllSettings(); }
                    bool muted = VoiceChat::microphoneMuted.load();
                    if (ImGui::Checkbox("Mute microphone", &muted)) SetMicrophoneMuted(muted);
                    ImGui::Text("Microphone hotkey: %s", HotkeyName(VoiceChat::microphoneHotkey.load()).c_str());
                    if (ImGui::Button(bindingMicrophoneKey ? "Press a key or Ctrl / Alt / Shift + key (Esc cancels, Backspace clears)" : "Assign microphone hotkey")) bindingMicrophoneKey = true;
                    {
                        bool ptt = VoiceChat::pttEnabled.load();
                        if (ImGui::Checkbox("Push-to-talk (use the microphone hotkey)", &ptt)) { VoiceChat::pttEnabled = ptt; SaveAllSettings(); }
                        if (ImGui::IsItemHovered()) TipShow("Off: the hotkey mutes / unmutes your microphone (as in the original mod).\nOn: your microphone is only sent while the hotkey is held and Tekken is the active window.");
                        if (ptt && VoiceChat::microphoneHotkey.load() == 0) ImGui::TextWrapped("Assign a microphone hotkey above, otherwise nothing will be sent.");
                        ImGui::BeginDisabled(!ptt);
                        static constexpr int kHold[] = {0, 150, 250, 400, 600};
                        const int hold = VoiceChat::pttHoldMs.load();
                        const std::string holdLabel = std::to_string(hold) + " ms";
                        ImGui::SetNextItemWidth(160 * scale);
                        if (ImGui::BeginCombo("Release delay", holdLabel.c_str())) {
                            for (int value : kHold)
                                if (ImGui::Selectable((std::to_string(value) + " ms").c_str(), value == hold)) { VoiceChat::pttHoldMs = value; SaveAllSettings(); }
                            ImGui::EndCombo();
                        }
                        ImGui::EndDisabled();
                        if (ImGui::IsItemHovered()) TipShow("How long your microphone stays open after you release the key, so the end of a word is not cut off.");
                    }
                    bool test = VoiceChat::microphoneTest.load();
                    if (ImGui::Button(test ? "Stop microphone test" : "Test microphone / hear myself")) { test = !test; VoiceChat::microphoneTest = test; }
                    if (ImGui::IsItemHovered()) TipShow("Plays your microphone to YOUR speakers only, to check it. It stops by itself when you close the overlay and at every new match.\nHear-myself buffers played this game session: %llu (0 = the mod never played your microphone back to you).\nIf you hear yourself in a match with this OFF, it comes from Windows (Sound settings > your microphone > Properties > Listen > \"Listen to this device\") or from a headset's own side-tone, not from the mod.", static_cast<unsigned long long>(VoiceChat::monitorPlays.load()));
                    {
                        bool autoOff = Ex.micTestAutoOff;
                        if (ImGui::Checkbox("Turn the mic test off when a match begins", &autoOff)) { Ex.micTestAutoOff = autoOff; SaveAllSettings(); }
                        if (ImGui::IsItemHovered()) TipShow("ON by default. If \"Test microphone / hear myself\" is still on when a new match loads, it switches itself off, so you do not hear yourself or lose your voice to the opponent by accident.\nYou can still open the overlay during the match and press the test button again whenever you like.\nTurn this off to keep the test running across matches.");
                    }
                    if (test) ImGui::TextWrapped("Local monitoring only: your microphone is not sent to other participants during this test.");
                    ImGui::TextUnformatted("Microphone level (after gain)");
                    const float localLevel = GetTickCount64() - VoiceChat::microphoneLevelAt.load() < 250 ? VoiceChat::microphoneLevel.load() : 0;
                    ImGui::ProgressBar(localLevel, ImVec2(-1, 14 * scale));
                    {   // microphone gain right under the level
                        int gain = VoiceChat::microphoneGain.load();
                        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x * .60f);
                        if (ImGui::SliderInt("Microphone gain", &gain, 0, 400, "%d%%")) VoiceChat::microphoneGain = gain;
                        if (ImGui::IsItemDeactivatedAfterEdit()) SaveAllSettings();
                        if (ImGui::IsItemHovered()) TipShow("0-400%% (100%% = original level). Same setting as \"Mic Volume\" on your own row in the player list: moving one moves the other. Higher gain can clip loud speech.");
                        ImGui::SameLine();
                        if (ImGui::SmallButton("Reset##micgain")) { VoiceChat::microphoneGain = 100; SaveAllSettings(); }
                        if (ImGui::IsItemHovered()) TipShow("Reset the microphone gain to 100%%");
                        ImGui::TextDisabled("100%% = original level; higher gain can clip loud speech.");
                    }
                    ImGui::TextUnformatted(!enabled ? "Audio disabled" : muted ? "Microphone muted" : "Microphone activates when connected");
                    if (!error.empty()) ImGui::TextWrapped("Audio: %s", error.c_str());
                    ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x * .60f);
                    std::string deviceName = "Unavailable device";
                    const UINT device = VoiceChat::microphoneDevice.load();
                    for (const auto& mic : microphones) if (mic.id == device) deviceName = mic.name;
                    if (ImGui::BeginCombo("Microphone", deviceName.c_str())) {
                        for (const auto& mic : microphones) {
                            ImGui::PushID(static_cast<int>(mic.id));
                            if (ImGui::Selectable(mic.name.c_str(), mic.id == device)) {
                                {
                                    std::lock_guard lock(VoiceChat::voiceMutex);
                                    VoiceChat::preferredMicrophone = mic.id == WAVE_MAPPER ? "" : mic.name;
                                    VoiceChat::microphoneDevice = mic.id;
                                }
                                SaveAllSettings();
                            }
                            ImGui::PopID();
                        }
                        ImGui::EndCombo();
                    }
                    const char* micMuffleTip =
                        "'System default' follows whichever input Windows has set as its default.\n\n"
                        "GAME SOUND MUFFLED? If that input is a wireless headset or earbuds, Windows switches them to a low-quality 'hands-free / call' mode as soon as ANY program opens the microphone. "
                        "That muffles all game sound for as long as the microphone is open. The mod opens it while voice chat is connected (loading screen until the end of the match) and while the mic test runs. "
                        "This is Windows / earbuds behaviour, not the mod, and it is why plugging in a webcam (its own microphone becomes the default) can make it stop.\n\n"
                        "Fixes:\n"
                        " - Pick a different microphone in this list (PC, USB or webcam mic) and keep the earbuds for sound only.\n"
                        " - Mute your microphone (hotkey or the Mute box): muting closes the microphone completely, so the earbuds return to full quality. Unmuting reopens it after a moment.\n"
                        " - In Windows Sound settings > Input, make another microphone the default, or disable the earbuds' headset microphone.\n"
                        " - Or untick 'Voice enabled' (no voice chat at all).";
                    if (ImGui::IsItemHovered()) TipShow("%s", micMuffleTip);
                    VoiceChat::RequestBtProbe(GetTickCount64());
                    if (const auto bt = VoiceChat::BtProbeNow(); bt.known && bt.micBt) {   // the chosen microphone really is a Bluetooth headset
                        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.f, .65f, .25f, 1.f));
                        ImGui::TextWrapped("This microphone ('%s') is a Bluetooth headset. While the mod has it open, Windows puts it in low-quality call mode and ALL game sound is muffled. Use another microphone (PC, USB or webcam), or mute yourself. Hover the Microphone box for details.", bt.micName.c_str());
                        ImGui::PopStyleColor();
                    } else {
                    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
                    ImGui::TextWrapped("Game sound muffled with wireless earbuds? Use another microphone, or mute yourself. Hover for details.");
                    ImGui::PopStyleColor();
                    }
                    if (ImGui::IsItemHovered()) TipShow("%s", micMuffleTip);
                    std::string speakerName = "System default";
                    const UINT speakerDevice = VoiceChat::outputDevice.load();
                    for (const auto& dev : speakers) if (dev.id == speakerDevice) speakerName = dev.name;
                    if (ImGui::BeginCombo("Audio output", speakerName.c_str())) {
                        for (const auto& dev : speakers) {
                            ImGui::PushID(static_cast<int>(1000 + dev.id));
                            if (ImGui::Selectable(dev.name.c_str(), dev.id == speakerDevice)) {
                                {
                                    std::lock_guard lock(VoiceChat::voiceMutex);
                                    VoiceChat::preferredOutput = dev.id == WAVE_MAPPER ? "" : dev.name;
                                    VoiceChat::outputDevice = dev.id;
                                }
                                SaveAllSettings();
                            }
                            ImGui::PopID();
                        }
                        ImGui::EndCombo();
                    }
                    if (ImGui::IsItemHovered()) TipShow("Where other players' voices are played. System default follows your Windows default speakers/headset.");
                    {
                        static constexpr int kChecks[] = {1000, 2000, 3000, 5000, 10000, 30000};
                        static const char* kCheckNames[] = {"1 second", "2 seconds", "3 seconds (default, same as the original mod)", "5 seconds", "10 seconds", "30 seconds"};
                        const int currentMs = VoiceChat::deviceCheckMs.load();
                        int pick = 2;
                        for (int i = 0; i < 6; ++i) if (kChecks[i] == currentMs) pick = i;
                        if (ImGui::BeginCombo("Look for plugged-in / unplugged audio devices every", kCheckNames[pick])) {
                            for (int i = 0; i < 6; ++i)
                                if (ImGui::Selectable(kCheckNames[i], i == pick)) { VoiceChat::deviceCheckMs = kChecks[i]; SaveAllSettings(); }
                            ImGui::EndCombo();
                        }
                        if (ImGui::IsItemHovered()) TipShow("How often the mod refreshes the lists of microphones and speakers, so a headset you plug in or unplug shows up (or is dropped) by itself.\n"
                            "3 seconds is the original mod's value and the default.\n"
                            "Shorter = a new or removed device is noticed sooner. Longer = fewer checks; each check takes only a few milliseconds, a bit more with Bluetooth devices, "
                            "but a long wait means a headset you replug mid-match can stay silent for up to that long.\n"
                            "Picking a microphone or speaker yourself in the lists above is not affected: that applies at once.");
                        ImGui::SameLine();
                        if (ImGui::SmallButton("Reset##devcheck")) { VoiceChat::deviceCheckMs = 3000; SaveAllSettings(); }
                        if (ImGui::IsItemHovered()) TipShow("Back to 3 seconds (the original mod's value)");
                    }
                    {
                        int agc = std::clamp(VoiceChat::micAutoGain.load(), 0, VoiceChat::fx::kAutoGainLevels - 1);
                        if (ImGui::BeginCombo("Auto gain (your mic)", VoiceChat::fx::kAutoGain[agc].name)) {
                            for (int i = 0; i < VoiceChat::fx::kAutoGainLevels; ++i) {
                                if (ImGui::Selectable(VoiceChat::fx::kAutoGain[i].name, i == agc)) { VoiceChat::micAutoGain = i; SaveAllSettings(); }
                                if (ImGui::IsItemHovered()) TipShow("%s", VoiceChat::fx::kAutoGain[i].hint);
                            }
                            ImGui::EndCombo();
                        }
                        if (ImGui::IsItemHovered()) TipShow("For quiet microphones: automatically raises your voice to a comfortable level.\n"
                            "It only boosts when you speak (not silence) and never lets your voice clip.\nOff = only the Microphone gain slider is used.");
                    }
                    {
                        int agc = std::clamp(VoiceChat::micOpponentAutoGain.load(), 0, VoiceChat::fx::kAutoGainLevels - 1);
                        if (ImGui::BeginCombo("Auto gain (opponent)", VoiceChat::fx::kAutoGain[agc].name)) {
                            for (int i = 0; i < VoiceChat::fx::kAutoGainLevels; ++i) {
                                if (ImGui::Selectable(VoiceChat::fx::kAutoGain[i].name, i == agc)) { VoiceChat::micOpponentAutoGain = i; SaveAllSettings(); }
                                if (ImGui::IsItemHovered()) TipShow("%s", VoiceChat::fx::kAutoGain[i].hint);
                            }
                            ImGui::EndCombo();
                        }
                        if (ImGui::IsItemHovered()) TipShow("For opponents with quiet microphones: automatically raises THEIR voice for you.\n"
                            "Only affects what you hear, nobody else. Each player is levelled separately, silence is not boosted,\n"
                            "and loud voices are never pushed into clipping. Off = their voice plays at its normal level\n"
                            "(the per-player volume slider still works on top of this).");
                    }
                    ImGui::PopItemWidth();
                    }   // end of AUDIO SETTINGS
                    if (ImGui::CollapsingHeader("VOICE EFFECTS (pitch / equalizer / presets / noise reduction)", ImGuiTreeNodeFlags_DefaultOpen)) {
                        ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x * .60f);
                        int preset = std::clamp(VoiceChat::micVoicePreset.load(), 0, VoiceChat::fx::kPresetCount - 1);
                        if (ImGui::BeginCombo("Voice preset", VoiceChat::fx::kPresets[preset].name)) {
                            for (int i = 0; i < VoiceChat::fx::kPresetCount; ++i) {
                                if (ImGui::Selectable(VoiceChat::fx::kPresets[i].name, i == preset)) { VoiceChat::ApplyVoicePreset(i); SaveAllSettings(); }
                            }
                            ImGui::EndCombo();
                        }
                        if (ImGui::IsItemHovered()) TipShow("Picking a preset sets pitch, equalizer and effect. You can adjust them afterwards.");
                        int noiseLevel = VoiceChat::micNoiseReduction.load();
                        if (ImGui::Combo("Noise reduction", &noiseLevel, VoiceChat::fx::kNoiseNames, VoiceChat::fx::kNoiseLevels)) { VoiceChat::micNoiseReduction = noiseLevel; SaveAllSettings(); }
                        if (ImGui::IsItemHovered()) TipShow("Reduces steady background noise (fans, hiss, room noise) from your microphone.");
                        int pitchValue = VoiceChat::micPitch.load();
                        if (ImGui::SliderInt("Pitch", &pitchValue, -100, 100, "%d")) VoiceChat::micPitch = pitchValue;
                        if (ImGui::IsItemDeactivatedAfterEdit()) SaveAllSettings();
                        ImGui::SameLine();
                        if (ImGui::Button("Reset##pitch")) { VoiceChat::micPitch = 0; SaveAllSettings(); }
                        if (ImGui::IsItemHovered()) TipShow("0 = normal voice. -100 = one octave lower, +100 = one octave higher.");
                        ImGui::TextUnformatted("Equalizer");
                        int eqLow = VoiceChat::micEqLow.load(), eqMid = VoiceChat::micEqMid.load(), eqHigh = VoiceChat::micEqHigh.load();
                        if (ImGui::SliderInt("Low", &eqLow, -12, 12, "%+d dB")) VoiceChat::micEqLow = eqLow;
                        if (ImGui::IsItemDeactivatedAfterEdit()) SaveAllSettings();
                        ImGui::SameLine();
                        if (ImGui::Button("Reset##eq")) { VoiceChat::micEqLow = 0; VoiceChat::micEqMid = 0; VoiceChat::micEqHigh = 0; SaveAllSettings(); }
                        if (ImGui::SliderInt("Medium", &eqMid, -12, 12, "%+d dB")) VoiceChat::micEqMid = eqMid;
                        if (ImGui::IsItemDeactivatedAfterEdit()) SaveAllSettings();
                        if (ImGui::SliderInt("High", &eqHigh, -12, 12, "%+d dB")) VoiceChat::micEqHigh = eqHigh;
                        if (ImGui::IsItemDeactivatedAfterEdit()) SaveAllSettings();
                        if (VoiceChat::micEffect.load() != VoiceChat::fx::EffNone) {
                            int mix = VoiceChat::micEffectMix.load();
                            if (ImGui::SliderInt("Effect amount", &mix, 0, 100, "%d%%")) VoiceChat::micEffectMix = mix;
                            if (ImGui::IsItemDeactivatedAfterEdit()) SaveAllSettings();
                        }
                        ImGui::PopItemWidth();
                        ImGui::TextDisabled("Use \"Test microphone / hear myself\" with headphones to hear these effects.");
                    }
                    if (ImGui::CollapsingHeader("MICROPHONE CLEAN-UP")) {
                        ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x * .60f);
                        AtomicCombo("Noise gate", VoiceChat::micGate, VoiceChat::fx::kGateNames, VoiceChat::fx::kGateLevels,
                            "Silences your microphone between words so keyboard, fan and room noise are not sent.\nStronger = needs a louder voice to open. Adds no delay.");
                        AtomicCombo("Low-cut filter", VoiceChat::micLowCut, VoiceChat::fx::kLowCutNames, VoiceChat::fx::kLowCutLevels,
                            "Removes low rumble (desk thumps, fans, mic handling) from your voice. Adds no delay.");
                        AtomicCombo("Voice tone (outgoing)", VoiceChat::micTone, VoiceChat::fx::kMicToneNames, VoiceChat::fx::kMicToneLevels,
                            "Quick tone change for how YOU sound to others. Adds no delay. Works with the original mod too (it just receives the changed audio).");
                        AtomicCombo("Loud-noise suppressor", VoiceChat::micLoudGuard, VoiceChat::fx::kLoudGuardNames, VoiceChat::fx::kLoudGuardLevels,
                            "Softly limits sudden loud sounds in your microphone (shouting, desk bangs, mic pops) before they are sent.\nGentle = only big peaks, Strong = also rounds normal loud speech. Adds no delay.");
                        bool limiter = VoiceChat::micLimiter.load();
                        if (ImGui::Checkbox("Limiter (prevent clipping)", &limiter)) { VoiceChat::micLimiter = limiter; SaveAllSettings(); }
                        if (ImGui::IsItemHovered()) TipShow("Smoothly rounds off loud peaks after the Microphone gain stage instead of hard clipping.\nUseful with high gain or auto gain.");
                        ImGui::PopItemWidth();
                    }
                    if (ImGui::CollapsingHeader("LISTENING (what you hear)")) {
                        ImGui::TextDisabled("These change only how other players sound to YOU. They are not sent to anyone and work with the original mod too.");
                        const ListeningWho who = ScanListening();
                        ImGui::TextUnformatted("ALL PLAYERS");
                        ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x * .60f);
                        AtomicCombo("Voice tone (incoming)", VoiceChat::rxEq, VoiceChat::fx::kRxEqNames, VoiceChat::fx::kRxEqLevels,
                            "Quick tone change for other players' voices. Adds no delay and does not change what they hear.");
                        bool rxLimit = VoiceChat::rxLimiter.load();
                        if (ImGui::Checkbox("Loud voice protection", &rxLimit)) { VoiceChat::rxLimiter = rxLimit; SaveAllSettings(); }
                        if (ImGui::IsItemHovered()) TipShow("Softly limits very loud incoming voices (e.g. a shouting opponent or a hot microphone) so they cannot hurt your ears.\nWorks with the opponent volume slider up to 200%%.");
                        ImGui::PopItemWidth();
                        ImGui::Separator();
                        DrawOpponentOnlyHeader(who, scale);
                        if (who.opponent && VoiceChat::peerFx.Get(who.opponent).on) {
                            ImGui::TextDisabled("This player has custom settings (for example from the lobby). They replace the opponent settings.");
                            const std::string oppName = [&] { for (const auto& r : who.rows) if (r.peer.steamId == who.opponent) return PlayerLabel(r); return std::string("opponent"); }();
                            DrawPeerFxEditor(who.opponent, oppName);
                            if (ImGui::Button("Use the opponent settings instead")) VoiceChat::peerFx.Clear(who.opponent);
                            if (ImGui::IsItemHovered()) TipShow("Removes this player's custom settings so the opponent settings below apply again.");
                        } else {
                        ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x * .60f);
                        int rxPreset = std::clamp(VoiceChat::rxPreset.load(), 0, VoiceChat::fx::kPresetCount - 1);
                        if (ImGui::BeginCombo("Voice preset (incoming)", VoiceChat::fx::kPresets[rxPreset].name)) {
                            for (int i = 0; i < VoiceChat::fx::kPresetCount; ++i)
                                if (ImGui::Selectable(VoiceChat::fx::kPresets[i].name, i == rxPreset)) { VoiceChat::ApplyRxPreset(i); SaveAllSettings(); }
                            ImGui::EndCombo();
                        }
                        if (ImGui::IsItemHovered()) TipShow("Make other players sound like a robot, a giant, a chipmunk...\nOnly you hear this. Clean = off.\nPitch shifting adds a small amount of delay to what you hear while it is switched on.");
                        int rxNoise = VoiceChat::rxNoise.load();
                        if (ImGui::Combo("Noise reduction (incoming)", &rxNoise, VoiceChat::fx::kNoiseNames, VoiceChat::fx::kNoiseLevels)) { VoiceChat::rxNoise = rxNoise; SaveAllSettings(); }
                        if (ImGui::IsItemHovered()) TipShow("Reduces steady background noise (fans, hiss) in other players' voices.");
                        int rxPitch = VoiceChat::rxPitch.load();
                        if (ImGui::SliderInt("Pitch (incoming)", &rxPitch, -100, 100, "%d")) VoiceChat::rxPitch = rxPitch;
                        if (ImGui::IsItemDeactivatedAfterEdit()) SaveAllSettings();
                        ImGui::SameLine();
                        if (ImGui::Button("Reset##rxpitch")) { VoiceChat::rxPitch = 0; SaveAllSettings(); }
                        if (ImGui::IsItemHovered()) TipShow("0 = normal. -100 = one octave lower, +100 = one octave higher.");
                        ImGui::TextUnformatted("Equalizer (incoming)");
                        int rLow = VoiceChat::rxEqLow.load(), rMid = VoiceChat::rxEqMid.load(), rHigh = VoiceChat::rxEqHigh.load();
                        if (ImGui::SliderInt("Low##rx", &rLow, -12, 12, "%+d dB")) VoiceChat::rxEqLow = rLow;
                        if (ImGui::IsItemDeactivatedAfterEdit()) SaveAllSettings();
                        ImGui::SameLine();
                        if (ImGui::Button("Reset##rxeq")) { VoiceChat::rxEqLow = 0; VoiceChat::rxEqMid = 0; VoiceChat::rxEqHigh = 0; SaveAllSettings(); }
                        if (ImGui::SliderInt("Medium##rx", &rMid, -12, 12, "%+d dB")) VoiceChat::rxEqMid = rMid;
                        if (ImGui::IsItemDeactivatedAfterEdit()) SaveAllSettings();
                        if (ImGui::SliderInt("High##rx", &rHigh, -12, 12, "%+d dB")) VoiceChat::rxEqHigh = rHigh;
                        if (ImGui::IsItemDeactivatedAfterEdit()) SaveAllSettings();
                        if (VoiceChat::rxEffect.load() != VoiceChat::fx::EffNone) {
                            int mix = VoiceChat::rxEffectMix.load();
                            if (ImGui::SliderInt("Effect amount##rx", &mix, 0, 100, "%d%%")) VoiceChat::rxEffectMix = mix;
                            if (ImGui::IsItemDeactivatedAfterEdit()) SaveAllSettings();
                        }
                        ImGui::PopItemWidth();
                        }
                        if (ImGui::Button("Reset listening")) { ResetListening(); SaveAllSettings(); }
                        if (ImGui::IsItemHovered()) TipShow("Puts everything in this LISTENING section back to its default (all off).");
                        DrawOtherPlayersTabs(who, scale);
                    }
                    ImGui::Separator();
                    LwHeader("OVERLAY SIDES, TILE POSITIONS & LOBBY SPEAKING TILES");
                    if (ImGui::CollapsingHeader("OVERLAY SIDES, TILE POSITIONS & LOBBY SPEAKING TILES##tilepossec")) {   // the same block (and the same settings) as in Latency & Diagnostics
                        ImGui::Indent(8.0f); DrawTilePositionsBlock("vet"); ImGui::Unindent(8.0f);
                    }
                    if (ImGui::IsItemHovered()) TipShow("Where your voice tile goes in a fight, which side you are on, and the speaking tiles in the lobby.\nThe very same settings are in Latency & Diagnostics: changing them in one place changes both.");
                    ImGui::Separator();
                    ImGui::TextWrapped("Use headphones for microphone testing. Voice settings are saved automatically. Missing microphones fall back to the system default.");
                    ImGui::Spacing();
                    if (ImGui::Button("Reset this tab to defaults")) { ResetVoiceTab(); ResetChat(); }
                    if (ImGui::IsItemHovered()) TipShow("Puts every option on this tab (Voice, Effects & Text) back to its default: devices, gain, auto gain, effects, pitch, equalizer, noise reduction and the text chat settings. Hotkeys are not changed.");
                    ImGui::EndTabItem();
                }
                if (LwTabItem("Camera", tabFlag(3))) { curTab = 3; DrawCameraTab(); ImGui::EndTabItem(); }
                if (LwTabItem("Extras", tabFlag(2))) { curTab = 2; DrawExtrasTab(); ImGui::EndTabItem(); }
                if (LwTabItem("Latency & Diagnostics", tabFlag(1))) { curTab = 1;
                    DrawLatencyAndDiagnosticsTab(peer, inLounge, loungeConnections, status, error);
                    ImGui::EndTabItem();
                }
                if (LwTabItem("Network", tabFlag(4))) { curTab = 4; DrawNetworkTab(); ImGui::EndTabItem(); }
                ImGui::EndTabBar();
                if (tabRestore) tabRestore = false;
                else if (curTab != Ex.lastTab) { Ex.lastTab = curTab; if (Ex.rememberPage) SaveAllSettings(); }   // kept in memory always; written to the file only for "after game restart"
            }
            break;
        }
        case 0: { // CONSOLE
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 10);

            DrawConsoleSwitches();
            ImGui::BeginDisabled(!Ex.conOn);
            console::DrawConsoleContent();
            ImGui::EndDisabled();

            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 10);

            break;
        }

        case 1: { // SETTINGS SECTION
            // Frame Advantage Hints Settings
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 10);
            ImGui::TextDisabled("Changes are saved automatically.");
            FdDrawLogSection();   // only the frame data log lives here; the other logs / the game-close zip are in DIAGNOSTICS, the console log in CONSOLE
            SectionBar("FRAME DATA / On or off, and where it works");   // sets the master switch and its options apart from the log above
            ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x * 0.48f);

            ImGui::Indent(10.0f * scale);
            bool tempEnabled = frameAdvantageHints.enabled;
            {   // master switch for all frame data
                if (ImGui::Checkbox("Frame data ON (master switch)", &frameAdvantageHints.master)) SaveAllSettings(); LwTarget(200);
                if (ImGui::IsItemHovered()) TipShow("Turns ALL frame data on or off: the numbers that fly up after a move, the throw-break timeline and the big numbers in the middle.\nWhen it is off, nothing is shown and nothing is worked out for the screen.\nOn by default.");
                if (!frameAdvantageHints.master) ImGui::TextColored(ImVec4(1.0f, 0.82f, 0.25f, 1.0f), "Frame data is not active.");
                FdDrawWhenRow("trainwhen");
            }
            FdDrawOnlyOppRow();
            FdDrawAllowRow();
            FdDrawKeysSection();
            ImGui::BeginDisabled(!frameAdvantageHints.master);
            if (ImGui::CollapsingHeader("FRAME DATA LOOK / How easy the numbers are to see", ImGuiTreeNodeFlags_DefaultOpen)) {
                const char* looks[] = { "Bold and long-lasting (default)", "Original look (as the first mod)", "Extra bold and longer", "Maximum: biggest, boldest, longest", "Subtle and short", "Custom (your own sliders)", "Off (no flying numbers)" };
                int lk = frameAdvantageHints.enabled ? frameAdvantageHints.look : 6;   // Off = the same switch as 'Enable Frame Advantage Hints' (FRAME ADVANTAGE section)
                if (ImGui::Combo("Look", &lk, looks, IM_ARRAYSIZE(looks))) {
                    if (lk == 6) SetFrameAdvantageEnabled(false);
                    else { SetFrameAdvantageEnabled(true); if (lk <= 4) ApplyLook(lk); else frameAdvantageHints.look = 5; SaveAllSettings(); }
                }
                if (!frameAdvantageHints.enabled) ImGui::TextColored(ImVec4(1.0f, 0.82f, 0.25f, 1.0f), "The flying numbers are OFF. The other training features (throw timeline, middle numbers) still work.");
                if (ImGui::IsItemHovered()) TipShow("One choice sets the size, outline, boldness and how long the numbers stay.\nBold and long-lasting: larger, heavier, stays about 3 seconds. Default.\nOriginal look: exactly as the first mod drew it (thin, fades quickly).\nExtra bold / Maximum: even bigger and slower to fade.\nSubtle and short: smaller and gone sooner.\nMoving any slider below switches this to Custom.\nThe look is used by the numbers that fly up AND works together with the middle numbers below, so you can have both.");
                ImGui::BeginDisabled(frameAdvantageHints.legacyFade);
                if (ImGui::SliderFloat("Stays fully visible", &frameAdvantageHints.holdSeconds, 0.0f, 8.0f, "%.1f s")) { frameAdvantageHints.look = 5; SaveAllSettings(); }
                if (ImGui::IsItemHovered()) TipShow("How long each number stays solid before it starts to fade. Measured in seconds, so it is the same at any frame rate.");
                if (ImGui::SliderFloat("Fade-out time", &frameAdvantageHints.fadeSeconds, 0.1f, 6.0f, "%.1f s")) { frameAdvantageHints.look = 5; SaveAllSettings(); }
                if (ImGui::IsItemHovered()) TipShow("How long the fade at the end takes. The number keeps rising while it fades.");
                if (ImGui::SliderFloat("Boldness", &frameAdvantageHints.boldness, 0.0f, 3.0f, "%.1f")) { frameAdvantageHints.look = 5; SaveAllSettings(); }
                if (ImGui::IsItemHovered()) TipShow("Makes the strokes of the numbers thicker. 0 = normal.");
                ImGui::EndDisabled();
                if (frameAdvantageHints.legacyFade) ImGui::TextDisabled("The original look fades by its own Fade Speed (below), so these three are greyed out.");
                ImGui::Spacing(); ImGui::TextDisabled("Move the flying numbers (the ring stays where it is). 0 = as it is now.");
                if (OvRSlider("Left / right##fdnoffx", &frameAdvantageHints.numOffX, -400, 400, 0, "%d px")) SaveAllSettings();
                if (ImGui::IsItemHovered()) TipShow("Moves the number to the left (minus) or right (plus). In pixels at a 1080p screen; it scales with your screen. Use it when a number covers the HIGH / MID / LOW word of the game.");
                if (OvRSlider("Up / down##fdnoffy", &frameAdvantageHints.numOffY, -400, 400, 0, "%d px")) SaveAllSettings();
                if (ImGui::IsItemHovered()) TipShow("Moves the number up (minus) or down (plus). In pixels at a 1080p screen; it scales with your screen.");
                ImGui::Spacing();
                if (ImGui::BeginTabBar("fdfxtabs")) {
                  for (int sd = 0; sd < 2; ++sd) {
                    if (!ImGui::BeginTabItem(sd == 0 ? "Player 1 side##fdfxp1" : "Player 2 side##fdfxp2")) continue;
                    int& nfxv = sd == 0 ? frameAdvantageHints.numFx : frameAdvantageHints.numFx2; int& rfxv = sd == 0 ? frameAdvantageHints.ringFx : frameAdvantageHints.ringFx2; int& fxsv = sd == 0 ? frameAdvantageHints.fxStrength : frameAdvantageHints.fxStrength2;
                    const std::string sx = sd == 0 ? "a" : "b";
                    ImGui::TextDisabled(sd == 0 ? "Effects for the numbers of player 1 (the default is how it looks now: the number rises, the ring grows)" : "The same options for the numbers of player 2");
                    static const char* const nfx[] = {"Rise (default)", "Pop", "Swoosh sideways (right)", "Shake", "Wave", "Fall", "Slam", "Spiral", "Swoosh sideways (left)", "Bounce", "Flicker", "Zoom up", "Shrink away", "Heartbeat", "Zigzag"};
                    ImGui::SetNextItemWidth(240); if (ImGui::Combo(("Number effect##fdnfx" + sx).c_str(), &nfxv, nfx, IM_ARRAYSIZE(nfx))) SaveAllSettings();
                    if (ImGui::IsItemHovered()) TipShow("How the number moves while it is on screen, on top of rising.\nPop: starts big and settles.\nSwoosh sideways (right / left): sweeps to that side as it fades.\nShake: a short tremble.\nWave: sways left and right.\nFall: drops down instead of floating up.\nSlam: lands big with a jolt.\nSpiral: circles as it rises.\nBounce: hops up and down.\nFlicker: the number blinks.\nZoom up: grows as it fades.\nShrink away: gets smaller as it fades.\nHeartbeat: swells in beats.\nZigzag: swings left and right in sharp turns.\nTip: use right on one side and left on the other so the numbers sweep apart.");
                    ImGui::SameLine(); ImGui::BeginDisabled(nfxv == 0); if (ImGui::SmallButton(("R##fdnfxr" + sx).c_str())) { nfxv = 0; SaveAllSettings(); } ImGui::EndDisabled();
                    static const char* const rfx[] = {"Grow (default)", "Pulse", "Double ring", "Shrink onto the number", "Burst with sparks", "Spinning dashes", "Shockwave", "Triple ring", "Glow", "Orbiting dots", "Flash"};
                    { static const char* shp[] = {"Circle (default)", "Star", "Heart", "Diamond", "Square", "Triangle", "Hexagon", "Sparkle", "Pentagon", "Octagon", "Plus", "Six-point star"}; int& shv = sd ? frameAdvantageHints.ringShape2 : frameAdvantageHints.ringShape;
                      ImGui::SetNextItemWidth(240); if (ImGui::Combo(("Ring shape##fdrsh" + sx).c_str(), &shv, shp, IM_ARRAYSIZE(shp))) SaveAllSettings();
                      if (ImGui::IsItemHovered()) TipShow("The shape of the ring around the number (a circle by default). The ring effect below (pulse, double ring, burst ...) works on any shape. Only when the hit ring is on, under HIT RINGS.");
                      ImGui::SameLine(); ImGui::BeginDisabled(shv == 0); if (ImGui::SmallButton(("R##fdrshr" + sx).c_str())) { shv = 0; SaveAllSettings(); } ImGui::EndDisabled(); }
                    ImGui::SetNextItemWidth(240); if (ImGui::Combo(("Ring effect##fdrfx" + sx).c_str(), &rfxv, rfx, IM_ARRAYSIZE(rfx))) SaveAllSettings();
                    if (ImGui::IsItemHovered()) TipShow("How the ring around the number behaves (only when the hit ring is on, under HIT RING).\nPulse: the ring breathes.\nDouble / Triple ring: more rings follow the first.\nShrink onto the number: starts wide and closes in.\nBurst with sparks: short lines fly out of the ring.\nSpinning dashes: a dashed ring that turns.\nShockwave: a thin ring that races outward.\nGlow: a wide soft ring behind it.\nOrbiting dots: three dots circle on the ring.\nFlash: starts thick and bright, then thins.");
                    ImGui::SameLine(); ImGui::BeginDisabled(rfxv == 0); if (ImGui::SmallButton(("R##fdrfxr" + sx).c_str())) { rfxv = 0; SaveAllSettings(); } ImGui::EndDisabled();
                    if (OvRSlider(("Effect strength##fdfxs" + sx).c_str(), &fxsv, 10, 300, 100, "%d%%")) SaveAllSettings();
                    if (ImGui::IsItemHovered()) TipShow("How strong the effects are: 100 = normal, lower = gentler, higher = bigger movement.");
                    static int lastSample[2] = {0, 0}; static bool keepSample[2] = {false, false}; static double nextSample[2] = {0, 0};
                    if (ImGui::SmallButton(("Show a sample (+8)##fdsm0" + sx).c_str())) { lastSample[sd] = 0; overlay::SpawnSampleNumber(0, sd); nextSample[sd] = ImGui::GetTime() + 2.6; }
                    ImGui::SameLine(); if (ImGui::SmallButton(("Show a sample (-13)##fdsm1" + sx).c_str())) { lastSample[sd] = 1; overlay::SpawnSampleNumber(1, sd); nextSample[sd] = ImGui::GetTime() + 2.6; }
                    ImGui::SameLine(); if (ImGui::SmallButton(("Show a sample (+1)##fdsm2" + sx).c_str())) { lastSample[sd] = 2; overlay::SpawnSampleNumber(2, sd); nextSample[sd] = ImGui::GetTime() + 2.6; }
                    if (ImGui::IsItemHovered()) TipShow("Sends one number up from the middle of the screen so you can see the look, the place and the effects without a fight. It uses this side's effects. It only shows when frame data is on and allowed here (see 'Use frame data in').");
                    ImGui::Checkbox(("Keep showing samples while this menu is open##fdkeep" + sx).c_str(), &keepSample[sd]);
                    if (ImGui::IsItemHovered()) TipShow("Repeats the last sample you pressed every 2.6 seconds while the menu is open, so you can change the sliders and watch. It stops when you close the menu or untick this.");
                    if (keepSample[sd] && ImGui::GetTime() >= nextSample[sd]) { overlay::SpawnSampleNumber(lastSample[sd], sd); nextSample[sd] = ImGui::GetTime() + 2.6; }
                    ImGui::EndTabItem();
                  }
                  ImGui::EndTabBar();
                }
                if (ImGui::Checkbox("Show the sample numbers in front of the menu##fdfrontfly", &frameAdvantageHints.frontFly)) SaveAllSettings();
                if (ImGui::IsItemHovered()) TipShow("ON (default): sample numbers (and the ring) are drawn on top of this menu while it is open, so you can see them. OFF: they stay behind the menu. In a fight nothing changes.");
            }
            if (ImGui::CollapsingHeader("CENTRE NUMBERS / Big numbers below the life bars")) {
                auto& h = frameAdvantageHints;
                ImGui::EndDisabled(); FdDrawCentreMaster(); ImGui::BeginDisabled(!frameAdvantageHints.master);   // the master switch again, right here (it is the same switch as at the top of the chapter)
                if (ImGui::Checkbox("Show the big numbers in the middle", &h.centre)) SaveAllSettings();
                if (ImGui::IsItemHovered()) TipShow("Two boxes just below the life bars: player 1 on the left, player 2 on the right,\nwith HIGH / MID / LOW under each.\nOff by default. It works on its own or together with the numbers that fly up.\nNot shown in the menus: only in a match.");
                ImGui::AlignTextToFramePadding(); ImGui::TextUnformatted("My box is on the side"); ImGui::SameLine(); SideKindCombo(kSideFd, ImGui::GetFontSize() * 9, 6);
                if (ImGui::IsItemHovered()) TipShow("Which side of the screen MY box (the numbers of my own moves) is drawn on. Auto follows the side you really stand on, also after the sides switch. Player 1 = left, Player 2 = right. The same setting as 'Frame data boxes' in the header Sides drop-down. Only changes your own screen.");
                ImGui::BeginDisabled(!h.centre);
                { static const char* const tagModes[] = { "P1 / P2 (default)", "Player 1 / Player 2", "Off" };
                  ImGui::AlignTextToFramePadding(); ImGui::TextUnformatted("Tag on each box"); ImGui::SameLine();
                  if (FdRCombo("##fdtag", &h.cTag, tagModes, IM_ARRAYSIZE(tagModes), defaultFrameAdvantageHints.cTag, ImGui::GetFontSize() * 11)) SaveAllSettings();
                  if (ImGui::IsItemHovered()) TipShow("A small clear tag in the top corner of each middle box: P1 on the left box, P2 on the right box (by the side of the screen, not by who you are), so you can see which side you are on when the sides switch during a match.\nChoose 'P1 / P2' (default), 'Player 1 / Player 2' or 'Off'. R = back to the default."); }
                ImGui::Spacing(); ImGui::TextDisabled("Details list");
                if (ImGui::Checkbox("More details in the middle (a list of the latest moves)", &h.cDetail)) SaveAllSettings();
                if (ImGui::IsItemHovered()) TipShow("Off by default. A small table of the latest moves of both players between the two boxes. The two boxes move apart by themselves to make room; you can still resize and move everything.\nColumns: player and move number, character, hit height, startup, state (block / hit ...), frames.\nBlock / hit / damage / active columns are not available yet.");
                ImGui::BeginDisabled(!h.cDetail);
                { static const char* const colNames[6] = { "Move", "Character", "Type", "Startup", "State", "Frames" };
                  for (int c = 0; c < 6; ++c) { bool on = (h.cCols >> c) & 1; if (ImGui::Checkbox(colNames[c], &on)) { h.cCols = on ? (h.cCols | (1 << c)) : (h.cCols & ~(1 << c)); SaveAllSettings(); } if (c < 5) ImGui::SameLine(); } }
                { static const char* const detModes[] = { "Carried over from the last match (default)", "Starts empty in each new match" };
                  ImGui::SetNextItemWidth(380.0f); if (ImGui::Combo("The detail list in the middle", &h.cDetailMode, detModes, IM_ARRAYSIZE(detModes))) SaveAllSettings();
                  if (ImGui::IsItemHovered()) TipShow("Only matters when the detail list above is switched on.\nCarried over: the latest moves of the last match are still there when the next match or a warm-up starts.\nStarts empty: every new match or warm-up begins with an empty list."); }
                ImGui::EndDisabled();
                ImGui::Separator();
                { const bool tenOn = overlay::fdPreviewUntil > GetTickCount64();
                  if (ImGui::Button(tenOn ? "Close the preview" : "Preview (10 s)")) overlay::fdPreviewUntil = tenOn ? 0 : GetTickCount64() + 10000; }
                if (ImGui::IsItemHovered()) TipShow("Shows the numbers for 10 seconds (also with the tickbox above off) so you can see the place, size and colours. A real match replaces it.");
                ImGui::SameLine(); ImGui::Checkbox("Keep the preview on", &h.previewKeep);
                if (ImGui::Checkbox("Show the preview in front of the menu##fdfrontbox", &h.frontBox)) SaveAllSettings();
                if (ImGui::IsItemHovered()) TipShow("ON: the sample boxes are drawn on top of this menu while it is open, so you can see them. OFF (default): they stay behind the menu. It only affects the menu being open; in a fight nothing changes.");
                if (ImGui::IsItemHovered()) TipShow("The preview stays on until you untick this or a real match starts (then the real numbers take its place). Not remembered after a restart.");
                if (ImGui::Button("Reset the middle numbers")) { const FrameAdvantageHints d{}; h.centre = d.centre; h.cx = d.cx; h.cy = d.cy; h.cscale = d.cscale; h.cHold = d.cHold; h.cBoxMode = d.cBoxMode; h.cDetailMode = d.cDetailMode; h.cDetail = d.cDetail; h.cCols = d.cCols; h.cFont = d.cFont; h.cTag = d.cTag; h.cBg = d.cBg; h.cSame = d.cSame; h.cFromStart = d.cFromStart; h.previewKeep = false; overlay::fdPreviewUntil = 0; for (int i = 0; i < 3; ++i) { h.cFill[i] = d.cFill[i]; h.cLabelFill[i] = d.cLabelFill[i]; h.cText[i] = d.cText[i]; } SaveAllSettings(); }
                ImGui::EndDisabled(); ImGui::EndDisabled(); FdDrawCentreKeys(); ImGui::BeginDisabled(!frameAdvantageHints.master); ImGui::BeginDisabled(!h.centre);
                ImGui::Separator(); ImGui::TextDisabled("The two number boxes");
                if (ImGui::Checkbox("Show the boxes from the start of the match", &h.cFromStart)) SaveAllSettings();
                if (ImGui::IsItemHovered()) TipShow("ON (default): the boxes appear when a match starts (loading screen / first round) and show a dash until the first move.\nOFF: a box appears only after that side's first move.\nThey are never shown in the main menu.");
                if (FdRSlider("Size", &h.cscale, 0.3f, 3.0f, defaultFrameAdvantageHints.cscale, "%.2f x")) SaveAllSettings();
                if (FdRSlider("Left / right", &h.cx, 0.05f, 0.95f, defaultFrameAdvantageHints.cx, "%.3f")) SaveAllSettings();
                if (ImGui::IsItemHovered()) TipShow("0.5 is exactly the middle of the screen.");
                if (FdRSlider("Up / down", &h.cy, 0.02f, 0.95f, defaultFrameAdvantageHints.cy, "%.3f")) SaveAllSettings();
                if (ImGui::IsItemHovered()) TipShow("Higher number = lower on the screen. About 0.17 sits just below the life bars.");
                ImGui::Checkbox("Drag it with the mouse", &h.cDrag);
                if (ImGui::IsItemHovered()) TipShow("While this menu is open, hold the left mouse button on the numbers (a sample is shown) and move them.\nThe place is saved when you let go. Not remembered after a restart, so it cannot get in the way later.");
                { static const char* const boxModes[] = { "Disappear after a while (default)", "Stay until the next move", "Stay until the next move, but start empty in a new match" };
                  if (FdRCombo("The two number boxes", &h.cBoxMode, boxModes, IM_ARRAYSIZE(boxModes), defaultFrameAdvantageHints.cBoxMode, 380.0f)) SaveAllSettings();
                  if (ImGui::IsItemHovered()) TipShow("What happens to the numbers in the two boxes.\nDisappear after a while: each number goes away after the time below (default).\nStay until the next move: the last number stays, even into the next match.\nStay ... start empty: the same, but a new match or warm-up starts with empty boxes."); }
                ImGui::BeginDisabled(h.cBoxMode != 0);
                if (FdRSlider("Stays for", &h.cHold, 0.5f, 15.0f, defaultFrameAdvantageHints.cHold, "%.1f s")) SaveAllSettings();
                ImGui::EndDisabled();
                ImGui::Separator(); ImGui::TextDisabled("Colours and font");
                if (ImGui::Checkbox("Colours like the flying numbers", &h.cSame)) SaveAllSettings();
                if (ImGui::IsItemHovered()) TipShow("ON (default): each number has the colour of its value (big plus, small plus, punishable minus ... the same colours you set under COLORS / Frame advantage),\nand HIGH / MID / LOW have the colour of their hit ring (set under HIT RINGS). Change those there and the middle numbers follow.\nOFF: the number and label colours below are used.");
                ImGui::BeginDisabled(h.cSame);
                if (FdRColor("Text colour", h.cText, defaultFrameAdvantageHints.cText)) SaveAllSettings();
                ImGui::EndDisabled();
                if (FdRColor("Number box colour", h.cFill, defaultFrameAdvantageHints.cFill)) SaveAllSettings();
                if (FdRColor("HIGH / MID / LOW box colour", h.cLabelFill, defaultFrameAdvantageHints.cLabelFill)) SaveAllSettings();
                if (ImGui::IsItemHovered()) TipShow("The first version had blue boxes: set the number box to 26 / 133 / 230 and this one to 18 / 92 / 179, and untick 'Colours like the flying numbers', to get that look back.");
                if (FdRSlider("Box opacity", &h.cBg, 0.1f, 1.0f, defaultFrameAdvantageHints.cBg, "%.2f")) SaveAllSettings();
                const char* fonts[] = { "Overlay font", "Impact", "Arial Black", "Segoe UI Bold", "Verdana Bold" };
                if (FdRCombo("Font", &h.cFont, fonts, IM_ARRAYSIZE(fonts), defaultFrameAdvantageHints.cFont, 240.0f)) SaveAllSettings();
                if (ImGui::IsItemHovered()) TipShow("The extra fonts only work if Windows has them; otherwise the overlay font is used.");
                ImGui::EndDisabled();
            }
            FdDrawOnlineSection();
            if (ImGui::CollapsingHeader("THROW BREAK / Timeline", ImGuiTreeNodeFlags_DefaultOpen)) {
            if (ImGui::Checkbox("Show Throw Break Timeline", &frameAdvantageHints.throwTimeline)) SaveAllSettings();
            ImGui::BeginDisabled(!frameAdvantageHints.throwTimeline);
            const char* throwStyles[] = { "Detailed", "Compact", "Minimal" };
            if (ImGui::Combo("Throw Card Style", &frameAdvantageHints.throwCardStyle, throwStyles, IM_ARRAYSIZE(throwStyles))) SaveAllSettings();
            if (ImGui::SliderFloat("Throw Card Duration", &frameAdvantageHints.throwCardDuration, 1.0f, 15.0f, "%.1f s")) SaveAllSettings();
            if (ImGui::IsItemHovered()) TipShow("Time after the result, including fade-out. Later animation updates do not restart it.");
            if (ImGui::SliderFloat("Throw Card Fade-out", &frameAdvantageHints.throwCardFade, 0.0f, 3.0f, "%.1f s")) SaveAllSettings();
            if (ImGui::IsItemHovered()) TipShow("Fade during the final seconds of the duration. Zero disables fading. Limited to the card duration.");
            ImGui::TextDisabled("Size, place and see-through of the cards (defaults = as before)");
            if (OvRSlider("Size of the cards##thsz", &frameAdvantageHints.throwSize, 40, 300, 100, "%d%%")) SaveAllSettings();
            if (ImGui::IsItemHovered()) TipShow("100 = the normal size. The cards grow around the middle of the screen.");
            if (OvRSlider("Left / right##thx", &frameAdvantageHints.throwOffX, -50, 50, 0, "%d%%")) SaveAllSettings();
            if (ImGui::IsItemHovered()) TipShow("Moves both cards left (minus) or right (plus), in percent of the screen width. 0 = centred.");
            if (OvRSlider("Up / down##thy", &frameAdvantageHints.throwOffY, -50, 50, 0, "%d%%")) SaveAllSettings();
            if (ImGui::IsItemHovered()) TipShow("Moves both cards up (minus) or down (plus), in percent of the screen height. 0 = the normal place.");
            if (OvRSlider("Opacity of the cards##tho", &frameAdvantageHints.throwOpacity, 5, 100, 100, "%d%%")) SaveAllSettings();
            if (ImGui::IsItemHovered()) TipShow("How solid the whole card is (text and background). 100 = as before.");
            if (OvRSlider("Background opacity##thb", &frameAdvantageHints.throwBg, 0, 100, 88, "%d%%")) SaveAllSettings();
            if (ImGui::IsItemHovered()) TipShow("Only the dark box behind the text. 88 = as before; 0 shows just the text and the bars.");
            if (ImGui::SmallButton("Show sample cards##thprev")) overlay::SpawnSampleThrow();
            if (ImGui::IsItemHovered()) TipShow("Shows two sample cards (one BROKEN on the player 1 side, one FAILED on the player 2 side) with the style, size, place and opacity above. 'Show Throw Break Timeline' must be ticked. A real throw replaces them.");
            ImGui::SameLine(); ImGui::Checkbox("Keep showing them while this menu is open##thkeep", &overlay::throwPreviewKeep);
            if (ImGui::Checkbox("Show the sample cards in front of the menu##thfront", &frameAdvantageHints.frontThrow)) SaveAllSettings();
            if (ImGui::IsItemHovered()) TipShow("ON (default): the sample cards are drawn on top of this menu while it is open. OFF: they stay behind it. It only affects the menu being open; in a fight nothing changes.");
            if (ImGui::IsItemHovered()) TipShow("Shows the sample cards again as soon as they fade, while the menu is open, so you can change the sliders and watch. It stops when you close the menu or untick this.");
            ImGui::TextWrapped("Break buttons are revealed only after BROKEN or FAILED.");
            ImGui::EndDisabled();
            }
            if (ImGui::CollapsingHeader("FRAME ADVANTAGE / Text & motion", ImGuiTreeNodeFlags_DefaultOpen)) {
            if (ImGui::Checkbox("Enable Frame Advantage Hints", &tempEnabled)) {
                SetFrameAdvantageEnabled(tempEnabled);
            }

            ImGui::BeginDisabled(!frameAdvantageHints.enabled);

            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 10);
            if (ImGui::Checkbox("Lock text and ring to world position", &frameAdvantageHints.lockToWorld))
                SaveAllSettings();
            if (ImGui::IsItemHovered()) {
                TipShow("New hints rise from the original impact / attack point in world space.\nCamera motion changes their screen position. Without world data (TEST), uses screen-space flight.");
            }

            ImGui::BeginDisabled(frameAdvantageHints.lockToWorld);

            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 10);
            int tempStartPosition = frameAdvantageHints.startPositionMode;
            const char* startPositions[] = { "1 - Screen center (random)", "2 - Impact / attack hitbox" };
            if (ImGui::Combo("Start Position", &tempStartPosition, startPositions, IM_ARRAYSIZE(startPositions))) {
                frameAdvantageHints.startPositionMode = tempStartPosition;
                SaveAllSettings();
            }
            if (ImGui::IsItemHovered()) {
                TipShow("Impact point on hit/block; attack hitbox on whiff.\nWithout position data (including TEST), uses screen center.");
            }
            ImGui::EndDisabled();

            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 10);
            float tempFontSize = frameAdvantageHints.fontSize;
            if (ImGui::SliderFloat("Font Size", &tempFontSize, 20.0f, 400.0f)) {
                SetFrameAdvantageFontSize(tempFontSize); frameAdvantageHints.look = 5;
            }

            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 10);
            bool tempFontShadow = frameAdvantageHints.fontShadow;
            if (ImGui::Checkbox("Text Outline", &tempFontShadow)) {
                SetFrameAdvantageFontShadow(tempFontShadow);
            }
            ImGui::BeginDisabled(!frameAdvantageHints.fontShadow);
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 10);
            if (ImGui::SliderFloat("Outline Thickness", &frameAdvantageHints.outlineThickness, 0.0f, 12.0f, "%.1f px")) { frameAdvantageHints.look = 5; SaveAllSettings(); }
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 10);
            if (ImGui::ColorEdit3("Outline Color", frameAdvantageHints.outlineColor))
                SaveAllSettings();
            ImGui::EndDisabled();

            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 10);
            float tempFlySpeed = frameAdvantageHints.flySpeed;
            if (ImGui::SliderFloat("Fly Speed", &tempFlySpeed, 0.1f, 25.0f)) {
                SetFrameAdvantageFlySpeed(tempFlySpeed);
            }
            if (ImGui::IsItemHovered()) {
                TipShow("Initial upward speed: game world units per frame when world-locked, pixels per frame otherwise.");
            }

            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 10);
            float tempFadeSpeed = frameAdvantageHints.fadeSpeed;
            ImGui::BeginDisabled(!frameAdvantageHints.legacyFade);
            if (ImGui::SliderFloat("Fade Speed", &tempFadeSpeed, 0.01f, 0.06f)) {
                SetFrameAdvantageFadeSpeed(tempFadeSpeed);
            }
            ImGui::EndDisabled();
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) TipShow("Only used by the Original look. The other looks use 'Stays fully visible' and 'Fade-out time' above.");

            ImGui::EndDisabled();
            }
            if (ImGui::CollapsingHeader("HIT RINGS / Impact indicators")) {
            ImGui::TextWrapped("Rings use the frame advantage hint position and require hints to be enabled.");
            ImGui::BeginDisabled(!frameAdvantageHints.enabled);
            auto& ring = frameAdvantageHints.hitRing;
            if (ImGui::Checkbox("Enable hit rings", &ring.enabled)) SaveAllSettings();
            ImGui::BeginDisabled(!ring.enabled);
            if (ImGui::SliderFloat("Ring line thickness", &ring.thickness, 1.0f, 12.0f, "%.1f px"))
                SaveAllSettings();
            for (int i = 0; i < 5; ++i) {
                ImGui::PushID(i);
                if (ImGui::ColorEdit3(HitRingSettings::types[i], ring.colors[i])) SaveAllSettings();
                if (ImGui::Button("TEST ring")) {
                    overlay::AddFlyingText("+4", std::nullopt, HitRingSettings::types[i]);
                }
                ImGui::PopID();
            }
            ImGui::EndDisabled();
            ImGui::EndDisabled();
            }
            if (ImGui::CollapsingHeader("COLORS / Frame advantage")) {
            ImGui::BeginDisabled(!frameAdvantageHints.enabled);

            // Цвета для подсказок
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 10);
            ImGui::Text("Colors:");

            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 20);
            float tempColor0[3] = { frameAdvantageHints.color0[0], frameAdvantageHints.color0[1], frameAdvantageHints.color0[2] };
            if (ImGui::ColorEdit3("Color 0", tempColor0)) {
                SetColor(frameAdvantageHints.color0, tempColor0);
            }

            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 20);
            if (ImGui::Button("TEST##1")) {
                overlay::AddFlyingText("0");
            }

            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 20);
            float tempColorLargePlus[3] = { frameAdvantageHints.colorLargePlus[0], frameAdvantageHints.colorLargePlus[1], frameAdvantageHints.colorLargePlus[2] };
            if (ImGui::ColorEdit3("Large Plus Color", tempColorLargePlus)) {
                SetColor(frameAdvantageHints.colorLargePlus, tempColorLargePlus);
            }

            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 20);
            if (ImGui::Button("TEST##2")) {
                overlay::AddFlyingText("+9");
            }

            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 20);
            float tempColorMeduimPlus[3] = { frameAdvantageHints.colorMediumPlus[0], frameAdvantageHints.colorMediumPlus[1], frameAdvantageHints.colorMediumPlus[2] };
            if (ImGui::ColorEdit3("Medium Plus Color", tempColorMeduimPlus)) {
                SetColor(frameAdvantageHints.colorMediumPlus, tempColorMeduimPlus);
            }

            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 20);
            if (ImGui::Button("TEST##3")) {
                overlay::AddFlyingText("+4");
            }

            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 20);
            float tempColorSmallPlus[3] = { frameAdvantageHints.colorSmallPlus[0], frameAdvantageHints.colorSmallPlus[1], frameAdvantageHints.colorSmallPlus[2] };
            if (ImGui::ColorEdit3("Small Plus Color", tempColorSmallPlus)) {
                SetColor(frameAdvantageHints.colorSmallPlus, tempColorSmallPlus);
            }

            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 20);
            if (ImGui::Button("TEST##4")) {
                overlay::AddFlyingText("+1");
            }

            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 20);
            float tempColorSmallMinus[3] = { frameAdvantageHints.colorSmallMinus[0], frameAdvantageHints.colorSmallMinus[1], frameAdvantageHints.colorSmallMinus[2] };
            if (ImGui::ColorEdit3("Small Minus Color", tempColorSmallMinus)) {
                SetColor(frameAdvantageHints.colorSmallMinus, tempColorSmallMinus);
            }

            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 20);
            if (ImGui::Button("TEST##5")) {
                overlay::AddFlyingText("-1");
            }

            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 20);
            float tempColorMediumMinus[3] = { frameAdvantageHints.colorMediumMinus[0], frameAdvantageHints.colorMediumMinus[1], frameAdvantageHints.colorMediumMinus[2] };
            if (ImGui::ColorEdit3("Medium Minus Color", tempColorMediumMinus)) {
                SetColor(frameAdvantageHints.colorMediumMinus, tempColorMediumMinus);
            }

            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 20);
            if (ImGui::Button("TEST##6")) {
                overlay::AddFlyingText("-10");
            }

            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 20);
            float tempColorLargeMinus[3] = { frameAdvantageHints.colorLargeMinus[0], frameAdvantageHints.colorLargeMinus[1], frameAdvantageHints.colorLargeMinus[2] };
            if (ImGui::ColorEdit3("Large Minus Color", tempColorLargeMinus)) {
                SetColor(frameAdvantageHints.colorLargeMinus, tempColorLargeMinus);
            }

            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 20);
            if (ImGui::Button("TEST##7")) {
                overlay::AddFlyingText("-26");
            }

            ImGui::EndDisabled();

            }
            ImGui::EndDisabled();   // master
            if (ImGui::CollapsingHeader("SYSTEM / Diagnostics & defaults")) {
            bool debugLog = VoiceChat::voiceDebugLog.load();
            if (ImGui::Checkbox("Detailed voice debug log", &debugLog)) { VoiceChat::voiceDebugLog = debugLog; SaveAllSettings(); }
            if (ImGui::IsItemHovered()) TipShow("Writes connection/room/audio counters to plugins/steam_diagnostics.log. Does not record audio.");
            if (ImGui::Checkbox("Show diagnostic information", &frameAdvantageHints.debugInfo)) SaveAllSettings();
            ImGui::TextWrapped("Restore all overlay preferences to their default values. The reset is saved immediately.");

            if (ImGui::Button("Reset to defaults")) {
                ResetToDefaults();
            }
            }
            ImGui::Unindent(10.0f * scale);
            ImGui::PopItemWidth();

            break;
        }
        }

        if (headerPinned) ImGui::EndChild(); // ContentBody (the scrolling page)
        ImGui::EndChild(); // Конец правой области

        ImGui::End(); // Конец главного окна
    }
}