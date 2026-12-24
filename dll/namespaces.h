#include <atomic>
#pragma once
#include <string>
#include "TekkenBot/GameSnapshot.h"
#include "TekkenBot/ThrowTimeline.h"

namespace globals {
        extern HMODULE mainModule;
        extern HWND mainWindow;
        extern int uninjectKey;
        extern int openMenuKey;

        // Rendering backend currently in use
        enum class Backend {
                None,
                DX12
        };
        extern Backend activeBackend;
        extern bool enableDebugLog;
        extern const std::string appName;
#ifdef T8_VOICE_ONLY
        inline constexpr bool voiceOnly = true;   // the voice package (built with /DT8_VOICE_ONLY): no frame data at all. Compiled in: no setting, file or command can change it
#else
        inline bool voiceOnly = false;
#endif
#ifdef T8_FD_OFFLINE
        inline constexpr bool hideOnlineCombatHints = true;   // the "offline_frames_only" package (built with /DT8_FD_OFFLINE): frame data and the lab are held back in every online match. Compiled in: no setting, file or command can change it
#else
        inline bool hideOnlineCombatHints = false;
#endif
#ifdef T8_FD_MUTUAL
        inline constexpr bool fdMutual = true;    // the "Mutual" package (built with /DT8_FD_MUTUAL): online, frame data only works when the opponent uses it too. Compiled in: no setting, file or command can change it
#else
        inline constexpr bool fdMutual = false;
#endif
        // The packages that keep the Research Lab offline: "restricted_online_use" and "offline_frames_only" (both compiled in). There the lab is paused in every online match and the online choice is not shown.
        inline bool LabLockedOnline() { return fdMutual || hideOnlineCombatHints; }
        inline int jitterStartDelayMs = 40;   // Original default (20 / 30 / 40 / 60 ms)
        inline int jitterStaleTimeoutMs = 200; // Original default (120 / 160 / 200 / 300 ms)
        inline int identityPollIntervalMs = 50; // Safe low-lag default (25 / 50 / 100 / 250 ms)
        inline int overlayScalePercent = 100; // Voice overlay size, 10..500 %
        inline bool matchupIconEnabled = true; // mic status on the online match-found screen
        inline int matchupIconYPercent = 6;    // vertical position (% of screen height): top-middle by default, clear of loading screen and intros
        inline int earlyIconYPercent = 6, earlyIconXPercent = 50; // "Opponent found!" screen icon (top-middle by default)
        inline int matchupIconXPercent = 50;   // horizontal centre (% of screen width)
        inline int menuScalePercent = 100;     // F1 menu size
        inline int menuTransparencyPercent = 10; // 0 = opaque
        inline int uiTheme = 0;                // index into the menu colour schemes (0 = Dark)
        inline int sideDetect = 0;             // which side of the screen I am on: 0 automatic (default: the match info online, game memory otherwise), 1 match info only, 2 game memory only
        inline bool swapTileSides = false;     // off by default: only flip if your tile appears on the wrong side
        inline bool notifyVoice = true;        // show "opponent joined / left voice chat" pop-ups
        inline int notifyCorner = 0;           // 0 top-right, 1 top-left, 2 bottom-right, 3 bottom-left
        inline int notifyTransparencyPercent = 0; // pop-up background see-through amount (0 = solid)
        inline int notifySeconds = 6;          // how long voice pop-ups stay
        inline int previewSide = 0;            // 0 = you are P1, 1 = you are P2 (tile placement preview)
        inline std::string updateCheckUrl = "https://api.github.com/repos/ali127889/T8-VoiceOfDestructionPro/releases/latest";     // optional: URL returning the latest version (text or GitHub releases API JSON)
        inline std::string updatePageUrl = "https://github.com/ali127889/T8-VoiceOfDestructionPro/releases/latest";      // optional: page opened by the "Update available" button
        extern const std::string appVersion;
        void SetDebugLogging(bool enable);
}

namespace hooks {
        bool Init();
}

namespace inputhook {
        extern void Init(HWND hWindow);
        extern void Remove(HWND hWindow);
        static LRESULT APIENTRY WndProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
}

namespace mousehooks {
        extern std::atomic<int> maskedOffscreen, frozenCalls, swallowedSetCursor, swallowedClip;   // how often the hooks changed what the game saw (for the mouse and controller log)
        void Init();
        void Remove();
        void EnsureKeyboardHooks();   // one-time: raw input + DirectInput keyboard, when chat blocking is used
        void EnsurePadHooks();   // one-time, only when "block keyboard and controllers" is used
}

namespace d3d12hook {
        typedef HRESULT(STDMETHODCALLTYPE* PresentD3D12)(
                IDXGISwapChain3 * pSwapChain, UINT SyncInterval, UINT Flags);
        typedef HRESULT(STDMETHODCALLTYPE* Present1Fn)(
                IDXGISwapChain3 * pSwapChain, UINT SyncInterval, UINT Flags, const DXGI_PRESENT_PARAMETERS* pParams);
        extern PresentD3D12 oPresentD3D12;
        extern Present1Fn   oPresent1D3D12;

        typedef void(STDMETHODCALLTYPE* ExecuteCommandListsFn)(
                ID3D12CommandQueue * _this, UINT NumCommandLists, ID3D12CommandList* const* ppCommandLists);
        extern ExecuteCommandListsFn oExecuteCommandListsD3D12;

        typedef HRESULT(STDMETHODCALLTYPE* ResizeBuffersFn)(
                IDXGISwapChain3* pSwapChain,
                UINT BufferCount,
                UINT Width,
                UINT Height,
                DXGI_FORMAT NewFormat,
                UINT SwapChainFlags);
        extern ResizeBuffersFn oResizeBuffersD3D12;

        extern HRESULT STDMETHODCALLTYPE hookResizeBuffersD3D12(
                IDXGISwapChain3* pSwapChain,
                UINT BufferCount,
                UINT Width,
                UINT Height,
                DXGI_FORMAT NewFormat,
                UINT SwapChainFlags);

        extern long __fastcall hookPresentD3D12(IDXGISwapChain3* pSwapChain, UINT SyncInterval, UINT Flags);
        extern long __fastcall hookPresent1D3D12(IDXGISwapChain3* pSwapChain, UINT SyncInterval, UINT Flags, const DXGI_PRESENT_PARAMETERS* pParams);
        extern void STDMETHODCALLTYPE hookExecuteCommandListsD3D12(
                ID3D12CommandQueue* _this,
                UINT                          NumCommandLists,
                ID3D12CommandList* const* ppCommandLists);

        extern void release();
        bool IsInitialized();
}

struct HitRingSettings {
    static constexpr const char* types[5] = { "S.MID", "S.LOW", "MID", "HIGH", "LOW" };
    bool enabled = true;
    float thickness = 3.0f;
    float colors[5][3] = {
        { 102 / 255.f, 255 / 255.f, 153 / 255.f }, // Neon #66FF99
        { 57 / 255.f, 233 / 255.f, 255 / 255.f },  // #39E9FF
        { 255 / 255.f, 228 / 255.f, 92 / 255.f },  // #FFE45C
        { 255 / 255.f, 73 / 255.f, 118 / 255.f },  // #FF4976
        { 102 / 255.f, 133 / 255.f, 255 / 255.f }  // #6685FF
    };
};

struct FrameAdvantageHints {
    bool throwTimeline = true;
    int throwCardStyle = 1; // Detailed, Compact, Minimal
    float throwCardDuration = 5.0f;
    float throwCardFade = 1.0f;
    bool enabled = true;
    int startPositionMode = 1; // 0: random screen center, 1: contact / attack hitbox
    bool lockToWorld = true;
    float fontSize = 60.0f;
    bool fontShadow = true;
    float outlineThickness = 1.5f;
    float outlineColor[3] = { 0.0f, 0.0f, 0.0f };
    float flySpeed = 1.0f;
    float fadeSpeed = 0.015f;
    float color0[3] = { 1.0f, 1.0f, 1.0f };                           // Neon #FFFFFF
    float colorLargePlus[3] = { 132 / 255.f, 149 / 255.f, 255 / 255.f }; // #8495FF
    float colorMediumPlus[3] = { 64 / 255.f, 222 / 255.f, 255 / 255.f }; // #40DEFF
    float colorSmallPlus[3] = { 122 / 255.f, 255 / 255.f, 213 / 255.f }; // #7AFFD5
    float colorLargeMinus[3] = { 255 / 255.f, 82 / 255.f, 122 / 255.f }; // #FF527A
    float colorMediumMinus[3] = { 255 / 255.f, 121 / 255.f, 46 / 255.f }; // #FF792E: punishable (-10..-14)
    float colorSmallMinus[3] = { 255 / 255.f, 224 / 255.f, 173 / 255.f }; // #FFE0AD: -1..-9
    bool debugInfo = false;
    // ---- frame data: master switch, how visible / long-lasting the numbers are, and the big numbers in the middle (v0.68_200)
    bool master = true;           // frame data on / off as a whole (hints, throw timeline, centre numbers)
    int look = 0;                 // 0 bold and long (default), 1 original author's look, 2 extra bold and long, 3 maximum, 4 subtle and short, 5 custom
    float boldness = 1.0f;        // 0..3: extra strokes drawn around each number
    float holdSeconds = 1.8f;     // fully visible for this long ...
    float fadeSeconds = 1.2f;     // ... then fades out over this long (not used by the original look: it fades per picture)
    bool legacyFade = false;      // the original author's per-picture fade and acceleration
    bool centre = false;          // big numbers below the life bars (off by default)
    float cx = 0.5f, cy = 0.17f;  // centre of the pair, as a fraction of the screen
    float cscale = 0.8f;          // size (a little smaller than the first version)
    float cHold = 5.0f;           // seconds a number stays
    bool cKeep = false;           // (old tickbox, replaced by cBoxMode)
    int cBoxMode = 0;             // the two number boxes: 0 disappear after "stays for" (default), 1 stay until the next move, 2 stay until the next move but start empty in a new match
    int cDetailMode = 0;          // the detail list: 0 carried over from the last match (default), 1 starts empty in each new match
    bool cDetail = false;         // small list of the latest moves under the numbers
    bool cDrag = true;            // drag the numbers with the mouse while the menu is open (ON by default; only does something while the menu is open and the numbers or their sample are on screen)
    int mySideNow = -1, mySlotNow = -1;   // (not saved) my side of the screen for the boxes (Sides drop-down) and my fighter slot: the box of MY fighter is drawn on MY side
    float rectMn[2] = {0, 0}, rectMx[2] = {0, 0}; int rectFrame = -10; bool blockDrag = false;   // (not saved) where the boxes were drawn this frame (for the side icon); a menu is open on top
    int cFont = 0;                // 0 overlay font, 1..4 extra fonts
    int cTag = 0;                 // the small tag in the corner of each middle box: 0 'P1' / 'P2' (default), 1 'Player 1' / 'Player 2', 2 off
    bool cSame = true;            // colours like the flying numbers: the number takes the colour of its value (plus / minus), the HIGH / MID / LOW label the colour of its hit ring
    float cFill[3] = { 0.05f, 0.09f, 0.16f };   // number box (dark blue; with "colours like the flying numbers" off the blue look of the first version can be picked here)
    float cLabelFill[3] = { 0.04f, 0.07f, 0.12f }; // HIGH / MID / LOW box
    float cText[3] = { 1.0f, 1.0f, 1.0f };        // text when the colours are not taken from the flying numbers
    float cBg = 0.82f;            // box opacity
    bool cFromStart = true;       // the boxes appear when the match starts (with "-") instead of only after the first move
    int cCols = 0x3F;             // detail list columns: 1 player + move, 2 character, 4 type, 8 startup, 16 state, 32 frames
    bool previewKeep = false;     // keep the sample in the middle until a real match starts
    bool allowOpp = false;        // online: my own frame data may be OFF, but my opponent is told they may use theirs (the Training switch for the opponent; default OFF)
    bool onlyWithOpp = true;      // online: use frame data only when the opponent uses it too (checked on the loading screen and at a rematch)
    int when = 0;                 // where frame data is used at all: 0 online and offline (default), 1 offline only, 2 online only. It can only narrow the opponent rule above, never widen it
    int numFx = 0, ringFx = 0, fxStrength = 100;   /* player 1 side; the player 2 side has its own: */ int numFx2 = 0, ringFx2 = 0, fxStrength2 = 100;   // effects: the number (0 rise = as before, 1 pop, 2 swoosh, 3 shake, 4 wave, 5 fall, 6 slam, 7 spiral, 8 swoosh left (2 = swoosh right), 9 bounce, 10 flicker, 11 zoom up, 12 shrink away, 13 heartbeat, 14 zigzag) and the ring (0 grow = as before, 1 pulse, 2 double, 3 shrink in, 4 burst, 5 spinning dashes, 6 shockwave, 7 triple ring, 8 glow, 9 orbiting dots, 10 flash); strength in percent
    int throwSize = 100, throwOffX = 0, throwOffY = 0, throwOpacity = 100, throwBg = 88;   // the throw break cards: size %, place (% of the screen), opacity %, background opacity % (defaults = as before)
    bool frontFly = true, frontThrow = true, frontBox = true;   // samples: draw in front of the menu (flying numbers / throw cards / middle boxes) while the menu is open
    int ringShape = 0, ringShape2 = 0;   // (player 1 side / player 2 side)            // the hit ring's shape: 0 circle, 1 star, 2 heart, 3 diamond, 4 square, 5 triangle, 6 hexagon, 7 sparkle
    int numOffX = 0, numOffY = 0; // move the flying numbers (not the ring): pixels at 1080p, + = right / down. Default 0
    HitRingSettings hitRing;
};

namespace menu {
    extern bool isOpen;
    void SaveAllSettings();   // queue a settings save (menu.cpp)
    void AutoZipOnExit();   // the game window is closing: make the logs zip when the player asked for it (menu.cpp)
    void DrawWebTop();
    void LiftWebLists(ImDrawData* dd);
    extern bool closeAllPopups;
    extern bool webLiveCapture, webLiveKeys, webBlockKeys, webBlockMouse, webBlockPads, webHoverMask; // browser windows: mouse is over / holding a window (swallow mouse), a window has the keyboard (swallow keys) while the menu is closed
    extern bool chatOpen; // text-chat input box is open: keyboard goes to the box, not the game
    extern ImFont* chatExtraFonts[4]; // optional extra chat fonts (Impact, Arial Black, Segoe UI Bold, Verdana Bold); null when missing
    extern int chatBlockMode; // while chatting: 0 game sees everything, 1 keyboard blocked (default), 2 keyboard + controllers blocked
    // May be called by workers; delivered to ImGui on the rendering thread.
    void QueueNotification(std::string title, std::string detail, double duration = 8.0);
    extern void Init(ImGuiIO& io, ImFont* notificationFont = nullptr);
    extern void LoadSettings();
    extern void FlushSettings();   // writes any pending (coalesced) settings change now
    extern void FlushChatLog();    // writes the saved text chats that are still waiting (game exit / unload)
    void CamShutdown();   // stops the camera threads (called when the overlay is released)
    extern FrameAdvantageHints frameAdvantageHints;
}

namespace overlay {
    void UpdateThrowTimeline(int side, const ThrowTimeline& timeline);
    void ClearThrowTimelines();
    extern bool isOpen;
    extern void Init(ImGuiIO& io, ImFont* font, bool hideCombatHints);
    extern bool fdPageOpen;                               // the TRAINING chapter is the one open in the menu (the centre sample is only shown then)
    extern void ClearCentre(bool detail, bool boxes);     // new match: forget the last numbers / the detail list
    void SpawnSampleNumber(int which, int side = 0, int kind = 0);   /* kind 0 = the number (and ring), 1 = only the emoji */   /* side 0 = the player 1 side effects, 1 = the player 2 side */ void SpawnSampleThrow(); extern bool throwPreviewKeep;   /* the 'sample cards' button; keep = show them again and again while the menu is open */                     // a test number in the middle of the screen (which: 0 +8 MID, 1 -13 HIGH, 2 +1 LOW)
    extern bool fdOnlineBlocked;                          // frame data is off for this match: online and the opponent does not use it (set on the loading screen, never mid-match), or the 'where' choice says not here: nothing is drawn
    extern bool fdInFight;                                // a fight is running (set by the opponent check)
    extern unsigned long long fdPreviewUntil;             // GetTickCount64() until which the 10 s sample is shown
    extern void (*fdLogSink)(const std::string&);         // our own frame data log (null while the log is off)
    extern uint64_t AddFlyingText(const std::string& text,
        const std::optional<ScreenAnchor>& anchor = std::nullopt,
        const std::string& hitType = "",
        const std::optional<WorldPoint>& worldOrigin = std::nullopt,
        int side = -1, const std::string& label = "", const std::string& detail = "");
    extern void SetCamera(const std::optional<CameraSnapshot>& camera);
    extern uint64_t AddPublishedFlyingText(const std::string& text, const std::optional<ScreenAnchor>& anchor,
        const std::optional<WorldPoint>& origin, int side = -1, uint64_t oldId = 0, const std::string& label = "", const std::string& detail = "");
    extern uint64_t UpdateFlyingText(uint64_t id, const std::string& text,
        const std::optional<ScreenAnchor>& anchor = std::nullopt, const std::optional<WorldPoint>& origin = std::nullopt,
        int side = -1, const std::string& label = "", const std::string& detail = "");   // side / label / detail feed the middle numbers (the engine passes them with every correction)
}

namespace console {
    extern bool isOpen;
    extern void Init(ImGuiIO& io);
    extern bool collect;   // false: the console keeps no new text (the "Console on" tickbox)
    extern void (*fileSink)(const std::string&);   // our own console log file (set by the menu; never touches any file of the original mod)
    extern void AddLog(const std::string& str);
    extern void AddLogError(const std::string& str);
    extern void DrawConsoleContent();

    extern std::shared_ptr<PlayerSnapshot> p1;
    extern std::shared_ptr<PlayerSnapshot> p2;
}

namespace ini {
    class Config {
    private:
        std::string filepath;
        std::map<std::string, std::string> data;

        std::string trim(const std::string& str);

    public:
        Config(const std::string& file);

        void Read();
        void SetKey(const std::string& key, const std::string& value, const std::string& section);
        bool Save();
        bool RemoveKey(const std::string& key, const std::string& section);
        size_t RemoveMany(const std::vector<std::string>& fullKeys);   // quiet bulk remove ("Section.key"), used by Reset to defaults
        std::string GetValue(const std::string& key, const std::string& section);
        bool HasKey(const std::string& key, const std::string& section);
        void Print();
        std::vector<std::string> GetKeys();
        std::vector<std::string> GetKeysInSection(const std::string& section);
        void Clear();
        size_t Size();
        std::string GetPath();
    };
}

namespace kv {
    extern ini::Config* userSettings;
    extern void ReadAll();
}

// Helper to unload the DLL and remove all hooks
void Uninject();