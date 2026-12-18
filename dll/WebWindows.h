#pragma once
// WINDOWS (browser windows inside the overlay). Pages run in Microsoft Edge WebView2 on their own thread, are rendered at a chosen size,
// and a picture of each page is taken at a limited rate (only while the overlay draws that window). The overlay shows the picture in a small movable
// window and forwards mouse / keyboard to the page while the menu is open. No game code is touched; a window that is not drawn costs nothing.
// The WebView2 part only compiles when the Microsoft.Web.WebView2 NuGet package is installed (see build-release.ps1); without it the section
// shows how to install it and everything else builds as before.
#include <Windows.h>
#include <objbase.h>
#include <cwchar>
#include <algorithm>
#include <atomic>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <system_error>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#if __has_include(<WebView2.h>) && __has_include(<wrl.h>)
#define T8_WEBVIEW2 1
#include <wrl.h>
#include <wrl/event.h>
#include <WebView2.h>
#include <WebView2EnvironmentOptions.h>
#include <wincodec.h>
#include <shlwapi.h>
#pragma comment(lib, "windowscodecs.lib")
#pragma comment(lib, "shlwapi.lib")
#pragma comment(lib, "urlmon.lib")
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "shell32.lib")
#include <urlmon.h>
#include <shellapi.h>
#endif

namespace webwin {
constexpr int kMax = 16;                        // most windows possible (one picture slot each); the menu setting "most windows allowed" (default 8) limits how many can be open
struct Frame { int w = 0, h = 0; uint64_t id = 0; std::vector<uint8_t> rgba; };
struct SlotInfo {                               // what the overlay may read about a window
    bool open = false; int status = 0;          // status: 0 starting, 1 running, 2 problem
    std::string title, url, error, stage; int resW = 1280, resH = 720, fps = 15; float capMs = 0, shownFps = 0;
};
inline std::mutex mtx;
inline SlotInfo info[kMax];
inline std::shared_ptr<const Frame> frames[kMax];
inline std::atomic<uint64_t> wantedAt[kMax];    // the overlay keeps this fresh while it draws the window; no picture is taken otherwise
inline std::atomic<uint64_t> texId[kMax];       // set by the render hook (WebTexture.h): the texture to draw, 0 = none yet
inline std::atomic<bool> texReady[kMax];

enum class Cmd { Open, Close, Navigate, Back, Forward, Reload, Resize, Fps, Mouse, Key, Char, Script, ClearData, Volume, Zoom };
struct Command { Cmd type = Cmd::Close; int slot = 0; std::string text; int a = 0, b = 0, c = 0, d = 0; };
inline std::vector<Command> commands;
inline std::atomic<bool> quit{false}, running{false};
inline std::thread worker;
inline std::mutex workerMutex;

constexpr bool Available() {
#ifdef T8_WEBVIEW2
    return true;
#else
    return false;
#endif
}
inline std::atomic<DWORD> threadId{0}; inline std::atomic<uint64_t> lastInput{0};   // browser thread id (woken when a command arrives) / last click, key or navigation
inline void Push(Command c) {
    const bool burst = !(c.type == Cmd::Mouse && c.a == WM_MOUSEMOVE);   // everything except plain pointer moves makes the next picture start at once
    { std::lock_guard lock(mtx); commands.push_back(std::move(c)); }
    if (burst) lastInput = GetTickCount64();
    if (const DWORD id = threadId.load()) PostThreadMessageW(id, WM_NULL, 0, 0);   // wake the browser thread now instead of at its next 4 ms check
}
inline SlotInfo Info(int slot) { std::lock_guard lock(mtx); return info[slot]; }
inline std::shared_ptr<const Frame> GetFrame(int slot) { std::lock_guard lock(mtx); return frames[slot]; }
inline std::atomic<int> clearState{0};      // forgetting logins: 0 idle, 1 working, 2 done, 3 failed
inline std::atomic<bool> rememberLogins{true};   // from the menu: OFF = new windows are private (nothing saved)
inline std::atomic<int> maxOpen{8};   // set from the menu: new windows only use slots below this
inline int FreeSlot() { std::lock_guard lock(mtx); const int lim = (std::min)(kMax, (std::max)(1, maxOpen.load())); for (int i = 0; i < lim; ++i) if (!info[i].open) return i; return -1; }
inline int OpenCount() { std::lock_guard lock(mtx); int n = 0; for (const auto& s : info) n += s.open ? 1 : 0; return n; }
inline std::wstring Widen(const std::string& s) {
    if (s.empty()) return {};
    const int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), nullptr, 0);
    std::wstring out(n > 0 ? n : 0, L'\0'); if (n > 0) MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), out.data(), n); return out;
}
inline std::string Narrow(const wchar_t* w) {
    if (!w || !*w) return {};
    const int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, nullptr, 0, nullptr, nullptr);
    std::string out(n > 1 ? n - 1 : 0, '\0'); if (n > 1) WideCharToMultiByte(CP_UTF8, 0, w, -1, out.data(), n, nullptr, nullptr); return out;
}
inline std::string NormaliseUrl(std::string u) {   // "youtube.com" -> https://youtube.com ; anything with spaces becomes a Google search
    while (!u.empty() && (u.front() == ' ' || u.front() == '\t')) u.erase(u.begin());
    while (!u.empty() && (u.back() == ' ' || u.back() == '\t' || u.back() == '\r' || u.back() == '\n')) u.pop_back();
    if (u.empty()) return {};
    if (u.find("://") != std::string::npos) return u;
    if (u.find(' ') != std::string::npos || u.find('.') == std::string::npos) { std::string q; for (char c : u) { if (c == ' ') q += '+'; else q += c; } return "https://www.google.com/search?q=" + q; }
    return "https://" + u;
}

inline void Stage(int slot, const std::string& text) { std::lock_guard lock(mtx); if (slot >= 0 && slot < kMax) info[slot].stage = text; }
// ---- optional log file (off by default; the menu tickbox turns it on and picks the folder)
inline std::mutex logMtx; inline bool logOn = false; inline std::wstring logFile, logDirCur;
inline void SetLog(bool on, const std::wstring& dir) {   // called every frame from the menu; only acts when something changed
    std::lock_guard lock(logMtx);
    if (!on) { logOn = false; return; }
    if (logOn && dir == logDirCur) return;
    logDirCur = dir; logFile = dir.empty() ? std::wstring() : dir + L"\\t8web.log"; logOn = !logFile.empty();
    if (logOn) { std::error_code ec; std::filesystem::create_directories(std::filesystem::path(dir), ec); std::ofstream(std::filesystem::path(logFile), std::ios::trunc) << "log started\n"; }
}
inline bool LogEnabled() { std::lock_guard lock(logMtx); return logOn; }
inline void LogRestart() { std::lock_guard lock(logMtx); if (logOn && !logFile.empty()) std::ofstream(std::filesystem::path(logFile), std::ios::trunc) << "browser engine starting\n"; }
#ifdef T8_WEBVIEW2
using Microsoft::WRL::ComPtr; using Microsoft::WRL::Callback; using Microsoft::WRL::Make;
inline void Log(const char* fmt, ...) {   // t8web.log (only when the log tickbox is on): what the browser engine did (for support)
    std::lock_guard lock(logMtx); if (!logOn || logFile.empty()) return;
    char buf[400]; va_list ap; va_start(ap, fmt); vsnprintf(buf, sizeof buf, fmt, ap); va_end(ap);
    FILE* f = nullptr; if (_wfopen_s(&f, logFile.c_str(), L"ab") != 0 || !f) return;
    SYSTEMTIME t; GetLocalTime(&t); fprintf(f, "%02d:%02d:%02d.%03d %s\n", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds, buf); fclose(f);
}
inline std::string HexHr(long hr) { char b[24]; snprintf(b, sizeof b, "0x%08lX", static_cast<unsigned long>(hr)); return b; }

struct Host {
    HWND hwnd = nullptr, input = nullptr; ComPtr<ICoreWebView2Controller> ctl; ComPtr<ICoreWebView2> wv;
    int w = 1280, h = 720, fps = 15; std::string url; bool created = false, ready = false, busy = false;
    int clickCount = 0, lastDownX = 0, lastDownY = 0; uint64_t lastDownAt = 0; bool priv = false, clearPending = false; uint64_t lastCookieFix = 0; double scale = 1.0; int vol = 100, zoom = 100; bool muted = false; int lastMx = 0, lastMy = 0; uint64_t lastHoverJs = 0, lastProbe = 0; uint64_t lastCap = 0, capStart = 0, fpsAt = 0; int fpsCount = 0; float capMs = 0; uint64_t frameId = 0; int captureFails = 0; float capCbMs = 0; double stCap = 0, stDec = 0, stBytes = 0; int stN = 0; uint64_t stAt = 0;   /* capCbMs: how long the browser took to hand over a picture (the decode runs on another thread); st*: sums for the log line every 5 s */
};
inline Host hosts[kMax];
inline ComPtr<ICoreWebView2Environment> env;
inline std::atomic<bool> envFailed{false}; inline std::string envError;

inline LRESULT CALLBACK HostProc(HWND h, UINT m, WPARAM w, LPARAM l) { return DefWindowProcW(h, m, w, l); }
inline void SetError(int slot, const std::string& text) { std::lock_guard lock(mtx); info[slot].status = 2; info[slot].error = text; }
inline void CloseHost(int slot) {
    Host& h = hosts[slot];
    if (h.ctl) { h.ctl->Close(); h.ctl.Reset(); }
    h.wv.Reset(); if (h.hwnd) { DestroyWindow(h.hwnd); h.hwnd = nullptr; } h.input = nullptr;
    h.created = h.ready = h.busy = false;
    std::lock_guard lock(mtx); info[slot] = SlotInfo{}; frames[slot].reset();
}
// Pictures are decoded on their own thread so the browser thread (which also forwards mouse / keyboard) is never blocked by it.
// Only the newest picture of a window is kept: when decoding falls behind, older pictures are dropped instead of building a queue.
inline std::mutex decMtx; inline std::condition_variable decCv; inline std::thread decThread; inline std::atomic<bool> decQuit{false};
inline std::vector<uint8_t> decPending[kMax]; inline bool decHas[kMax] = {}; inline uint64_t decStart[kMax] = {}; inline std::shared_ptr<Frame> decSpare[kMax];
inline bool DecodeBytes(IWICImagingFactory* factory, const std::vector<uint8_t>& bytes, Frame& out) {
    IStream* stream = SHCreateMemStream(bytes.data(), static_cast<UINT>(bytes.size())); if (!stream) return false;
    ComPtr<IStream> hold; hold.Attach(stream);
    ComPtr<IWICBitmapDecoder> dec; if (FAILED(factory->CreateDecoderFromStream(stream, nullptr, WICDecodeMetadataCacheOnDemand, &dec))) return false;
    ComPtr<IWICBitmapFrameDecode> fr; if (FAILED(dec->GetFrame(0, &fr))) return false;
    UINT w = 0, h = 0; fr->GetSize(&w, &h); if (!w || !h || w > 3840 || h > 2160) return false;
    ComPtr<IWICFormatConverter> conv; if (FAILED(factory->CreateFormatConverter(&conv))) return false;
    if (FAILED(conv->Initialize(fr.Get(), GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom))) return false;
    out.w = static_cast<int>(w); out.h = static_cast<int>(h); out.rgba.resize(static_cast<size_t>(w) * h * 4);
    return SUCCEEDED(conv->CopyPixels(nullptr, w * 4, static_cast<UINT>(out.rgba.size()), out.rgba.data()));
}
inline void DecodeLoop() {
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);   // never compete with the game for CPU
    const HRESULT com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    ComPtr<IWICImagingFactory> factory; CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory));
    if (!factory) Log("decode thread: no WIC factory");
    while (true) {
        int slot = -1; std::vector<uint8_t> bytes; uint64_t started = 0;
        {
            std::unique_lock lock(decMtx);
            decCv.wait(lock, [] { if (decQuit.load()) return true; for (int i = 0; i < kMax; ++i) if (decHas[i]) return true; return false; });
            if (decQuit.load()) break;
            for (int i = 0; i < kMax; ++i) if (decHas[i]) { slot = i; break; }
            if (slot < 0) continue;
            bytes.swap(decPending[slot]); decHas[slot] = false; started = decStart[slot];
        }
        if (!factory) continue;
        std::shared_ptr<Frame> f = decSpare[slot] ? std::move(decSpare[slot]) : std::make_shared<Frame>();   // reuse the buffer of a picture nobody uses any more (no big allocation per picture)
        const uint64_t decT0 = GetTickCount64();
        if (!DecodeBytes(factory.Get(), bytes, *f)) { Stage(slot, "Picture could not be read"); Log("slot %d: decode failed (%zu bytes)", slot, bytes.size()); continue; }
        const uint64_t t = GetTickCount64(); Host& hh = hosts[slot];
        f->id = ++hh.frameId; hh.capMs = static_cast<float>(t - started);
        hh.stCap += hh.capCbMs; hh.stDec += static_cast<double>(t - decT0); ++hh.stN;
        if (hh.stAt == 0) hh.stAt = t;
        if (t - hh.stAt >= 5000) { Log("slot %d: %.1f pictures/s, browser %.0f ms, decode %.0f ms, %.0f KB per picture, %dx%d", slot, hh.stN * 1000.0 / static_cast<double>(t - hh.stAt), hh.stCap / hh.stN, hh.stDec / hh.stN, hh.stBytes / hh.stN / 1024.0, f->w, f->h); hh.stCap = hh.stDec = hh.stBytes = 0; hh.stN = 0; hh.stAt = t; }
        ++hh.fpsCount;
        std::shared_ptr<const Frame> old;
        {
            std::lock_guard lock(mtx);
            if (t - hh.fpsAt >= 1000) { info[slot].shownFps = hh.fpsCount * 1000.0f / static_cast<float>(t - hh.fpsAt); hh.fpsCount = 0; hh.fpsAt = t; }
            old = std::move(frames[slot]); frames[slot] = std::move(f); info[slot].capMs = hh.capMs; info[slot].status = 1; info[slot].stage = "Showing";
        }
        if (old && old.use_count() == 1) decSpare[slot] = std::const_pointer_cast<Frame>(std::move(old));
    }
    factory.Reset();
    if (SUCCEEDED(com)) CoUninitialize();
}
inline void StartDecodeThread() { if (decThread.joinable()) return; decQuit = false; decThread = std::thread(DecodeLoop); }
inline void StopDecodeThread() { decQuit = true; decCv.notify_all(); if (decThread.joinable()) decThread.join(); }

inline void StartCapture(int slot, uint64_t now) {
    Host& h = hosts[slot]; if (!h.wv || h.busy) return;
    IStream* stream = SHCreateMemStream(nullptr, 0); if (!stream) return;
    h.busy = true; h.capStart = now;
    const HRESULT hr = h.wv->CapturePreview(COREWEBVIEW2_CAPTURE_PREVIEW_IMAGE_FORMAT_JPEG, stream,
        Callback<ICoreWebView2CapturePreviewCompletedHandler>([slot, stream](HRESULT r) -> HRESULT {
            Host& hh = hosts[slot];
            if (SUCCEEDED(r)) {
                STATSTG st{}; std::vector<uint8_t> bytes;
                if (SUCCEEDED(stream->Stat(&st, STATFLAG_NONAME)) && st.cbSize.QuadPart > 0 && st.cbSize.QuadPart < (64ull << 20)) {
                    bytes.resize(static_cast<size_t>(st.cbSize.QuadPart)); LARGE_INTEGER zero{}; stream->Seek(zero, STREAM_SEEK_SET, nullptr);
                    ULONG got = 0; stream->Read(bytes.data(), static_cast<ULONG>(bytes.size()), &got); bytes.resize(got);
                }
                if (!bytes.empty()) { hh.capCbMs = static_cast<float>(GetTickCount64() - hh.capStart); hh.stBytes += static_cast<double>(bytes.size()); std::lock_guard lock(decMtx); decPending[slot].swap(bytes); decHas[slot] = true; decStart[slot] = hh.capStart; decCv.notify_one(); hh.captureFails = 0; }
                else { Stage(slot, "Browser returned an empty picture"); if (++hh.captureFails == 1) Log("slot %d: empty capture", slot); }
            } else { if (r != HRESULT_FROM_WIN32(ERROR_INVALID_STATE)) Stage(slot, "Picture capture failed " + HexHr(r)); if (++hh.captureFails <= 3) Log("slot %d: CapturePreview failed %s", slot, HexHr(r).c_str()); }
            stream->Release(); hh.busy = false; return S_OK;   // the next picture can be taken while this one is decoded
        }).Get());
    if (FAILED(hr)) { stream->Release(); h.busy = false; if (hr != HRESULT_FROM_WIN32(ERROR_INVALID_STATE)) Stage(slot, "Picture capture could not start " + HexHr(hr)); Log("slot %d: CapturePreview call failed %s", slot, HexHr(hr).c_str()); }
}
inline void AttachController(int slot);
inline void DoClearLogins(Host& h) {   // signs out of every site: cookies, site storage, autofill (needs one live page)
    ComPtr<ICoreWebView2_13> w13; ComPtr<ICoreWebView2Profile> prof; ComPtr<ICoreWebView2Profile2> p2;
    if (!h.wv || FAILED(h.wv.As(&w13)) || FAILED(w13->get_Profile(&prof)) || FAILED(prof.As(&p2))) { clearState = 3; Log("forget logins: no browser profile available"); return; }
    const COREWEBVIEW2_BROWSING_DATA_KINDS kinds = static_cast<COREWEBVIEW2_BROWSING_DATA_KINDS>(COREWEBVIEW2_BROWSING_DATA_KINDS_ALL_SITE | COREWEBVIEW2_BROWSING_DATA_KINDS_PASSWORD_AUTOSAVE | COREWEBVIEW2_BROWSING_DATA_KINDS_GENERAL_AUTOFILL);
    const HRESULT hr = p2->ClearBrowsingData(kinds, Callback<ICoreWebView2ClearBrowsingDataCompletedHandler>([](HRESULT r) -> HRESULT { clearState = SUCCEEDED(r) ? 2 : 3; Log("forget logins finished %s", HexHr(r).c_str()); return S_OK; }).Get());
    if (FAILED(hr)) { clearState = 3; Log("forget logins could not start %s", HexHr(hr).c_str()); }
}
inline void KeepSessionCookies(Host& h) {   // cookies without an end date would vanish when the game closes: give them one (about a year) so logins stay
    ComPtr<ICoreWebView2_2> w2; ComPtr<ICoreWebView2CookieManager> cm;
    if (!h.wv || FAILED(h.wv.As(&w2)) || FAILED(w2->get_CookieManager(&cm))) return;
    cm->GetCookies(nullptr, Callback<ICoreWebView2GetCookiesCompletedHandler>([cm](HRESULT hr, ICoreWebView2CookieList* list) -> HRESULT {
        if (FAILED(hr) || !list) return S_OK;
        UINT n = 0; list->get_Count(&n); const double until = static_cast<double>(time(nullptr)) + 365.0 * 24 * 3600;
        for (UINT i = 0; i < n; ++i) { ComPtr<ICoreWebView2Cookie> c; BOOL session = FALSE; if (SUCCEEDED(list->GetValueAtIndex(i, &c)) && c && SUCCEEDED(c->get_IsSession(&session)) && session) { c->put_Expires(until); cm->AddOrUpdateCookie(c.Get()); } }
        return S_OK; }).Get());
}
inline void CreateHost(int slot, const Command& c) {
    Host& h = hosts[slot];
    h.w = std::clamp(c.a, 320, 3840); h.h = std::clamp(c.b, 180, 2160); h.fps = std::clamp(c.c, 1, 60); h.url = c.text; h.created = true; h.vol = 100; h.muted = false; h.zoom = 100;
    { std::lock_guard lock(mtx); info[slot] = SlotInfo{}; info[slot].open = true; info[slot].url = c.text; info[slot].resW = h.w; info[slot].resH = h.h; info[slot].fps = h.fps; info[slot].title = "Loading..."; info[slot].stage = env ? "Creating page..." : "Starting browser engine..."; frames[slot].reset(); }
    h.hwnd = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"T8WebHost", L"T8 web window", WS_POPUP, -30000, -30000, h.w, h.h, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    if (!h.hwnd) { SetError(slot, "Could not create the page window (error " + std::to_string(GetLastError()) + ")."); Log("slot %d: CreateWindow failed %lu", slot, GetLastError()); return; }
    ShowWindow(h.hwnd, SW_SHOWNOACTIVATE);
    AttachController(slot);   // when the environment is not ready yet, this is repeated from its callback
}
inline void ApplyVolume(Host& h) {   // this window's own volume and mute: the browser's mute switch + a page-side scale for the video's volume (so the site's own slider keeps working on top of it)
    if (!h.wv) return;
    { ComPtr<ICoreWebView2_8> w8; if (SUCCEEDED(h.wv.As(&w8)) && w8) w8->put_IsMuted(h.muted ? TRUE : FALSE); }
    char sc[96]; snprintf(sc, sizeof sc, "window.__t8setvol&&window.__t8setvol(%.2f)", h.vol / 100.0);
    h.wv->ExecuteScript(Widen(sc).c_str(), nullptr);
}
inline void AttachController(int slot) {
    Host& h = hosts[slot];
    if (!env || !h.hwnd || h.ctl) return;
    Stage(slot, "Creating page...");
    auto onController = Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>([slot](HRESULT r, ICoreWebView2Controller* ctl) -> HRESULT {
        Host& hh = hosts[slot];
        if (FAILED(r) || !ctl) { SetError(slot, "Browser page could not start " + HexHr(r)); Log("slot %d: controller creation failed %s", slot, HexHr(r).c_str()); return S_OK; }
        Log("slot %d: controller ready", slot); Stage(slot, "Loading page...");
        hh.ctl = ctl; ctl->get_CoreWebView2(&hh.wv);
        RECT b{0, 0, hh.w, hh.h}; ctl->put_Bounds(b); ctl->put_IsVisible(TRUE);
        { ComPtr<ICoreWebView2Controller3> c3; double sc = 1.0; if (SUCCEEDED(ctl->QueryInterface(IID_PPV_ARGS(&c3))) && SUCCEEDED(c3->get_RasterizationScale(&sc)) && sc > 0.1) hh.scale = sc; }   // page pixels = picture pixels / scale
        EventRegistrationToken tok;
        hh.wv->add_DocumentTitleChanged(Callback<ICoreWebView2DocumentTitleChangedEventHandler>([slot](ICoreWebView2* s, IUnknown*) -> HRESULT {
            LPWSTR t = nullptr; if (SUCCEEDED(s->get_DocumentTitle(&t)) && t) { std::lock_guard lock(mtx); info[slot].title = Narrow(t); CoTaskMemFree(t); } return S_OK; }).Get(), &tok);
        hh.wv->add_SourceChanged(Callback<ICoreWebView2SourceChangedEventHandler>([slot](ICoreWebView2* s, ICoreWebView2SourceChangedEventArgs*) -> HRESULT {
            LPWSTR u = nullptr; if (SUCCEEDED(s->get_Source(&u)) && u) { std::lock_guard lock(mtx); info[slot].url = Narrow(u); CoTaskMemFree(u); } return S_OK; }).Get(), &tok);
        hh.wv->add_NewWindowRequested(Callback<ICoreWebView2NewWindowRequestedEventHandler>([](ICoreWebView2* s, ICoreWebView2NewWindowRequestedEventArgs* a) -> HRESULT {
            LPWSTR u = nullptr; a->put_Handled(TRUE); if (SUCCEEDED(a->get_Uri(&u)) && u) { s->Navigate(u); CoTaskMemFree(u); } return S_OK; }).Get(), &tok);   // links that want a new window open in this one
        hh.wv->add_NavigationCompleted(Callback<ICoreWebView2NavigationCompletedEventHandler>([slot](ICoreWebView2*, ICoreWebView2NavigationCompletedEventArgs* a) -> HRESULT {
            hosts[slot].input = nullptr;   // the page's input window may have been replaced
            if (hosts[slot].vol != 100 || hosts[slot].muted) ApplyVolume(hosts[slot]);
            BOOL ok = FALSE; COREWEBVIEW2_WEB_ERROR_STATUS es = COREWEBVIEW2_WEB_ERROR_STATUS_UNKNOWN; a->get_IsSuccess(&ok); a->get_WebErrorStatus(&es);
            if (ok) Stage(slot, "Page loaded, waiting for the first picture..."); else { Stage(slot, "Page did not load (web error " + std::to_string(static_cast<int>(es)) + "). Check your internet."); Log("slot %d: navigation failed, web error %d", slot, static_cast<int>(es)); }
            return S_OK; }).Get(), &tok);
        hh.wv->add_ProcessFailed(Callback<ICoreWebView2ProcessFailedEventHandler>([slot](ICoreWebView2*, ICoreWebView2ProcessFailedEventArgs* a) -> HRESULT {
            COREWEBVIEW2_PROCESS_FAILED_KIND k = COREWEBVIEW2_PROCESS_FAILED_KIND_BROWSER_PROCESS_EXITED; a->get_ProcessFailedKind(&k);
            SetError(slot, "The browser process stopped (kind " + std::to_string(static_cast<int>(k)) + "). Close this window and open it again."); Log("slot %d: process failed kind %d", slot, static_cast<int>(k)); return S_OK; }).Get(), &tok);
        hh.wv->AddScriptToExecuteOnDocumentCreated(L"(function(){try{window.__t8vol=1;var d=Object.getOwnPropertyDescriptor(HTMLMediaElement.prototype,'volume');if(!d||!d.set)return;"
            L"Object.defineProperty(HTMLMediaElement.prototype,'volume',{configurable:true,enumerable:d.enumerable,get:function(){return this.__v===undefined?d.get.call(this):this.__v;},set:function(v){this.__v=v;d.set.call(this,Math.max(0,Math.min(1,v*window.__t8vol)));}});"
            L"window.__t8setvol=function(k){window.__t8vol=k;var m=document.querySelectorAll('video,audio');for(var i=0;i<m.length;i++){var e=m[i];if(e.__v===undefined)e.__v=d.get.call(e);try{d.set.call(e,Math.max(0,Math.min(1,e.__v*k)));}catch(x){}}};}catch(x){}})();", nullptr);
        hh.wv->AddScriptToExecuteOnDocumentCreated(L"window.__mm=0;addEventListener('mousemove',function(e){window.__mm++;window.__mx=e.clientX;window.__my=e.clientY;window.__tr=e.isTrusted;},true);"
            L"window.__t8show=function(x,y){try{if(!document.getElementById('t8s')){var st=document.createElement('style');st.id='t8s';st.textContent='.t8-show .ytp-chrome-bottom,.t8-show .ytp-gradient-bottom{opacity:1!important;visibility:visible!important;}.t8-show .ytp-volume-panel{width:52px!important;margin-right:3px!important;opacity:1!important;transition:none!important;}';(document.head||document.documentElement).appendChild(st);}"
            L"var e=document.elementFromPoint(x,y);var p=e&&e.closest&&e.closest('.html5-video-player');if(!p)return;p.classList.remove('ytp-autohide');p.classList.add('t8-show');clearTimeout(p.__t8t);p.__t8t=setTimeout(function(){p.classList.remove('t8-show');},5000);}catch(_){}};", nullptr);   // counts pointer moves for the log; keeps a video player's controls visible for 5 s after the pointer was over it (YouTube hides them as soon as it thinks the pointer is idle)
        { ComPtr<ICoreWebView2Settings> st; if (SUCCEEDED(hh.wv->get_Settings(&st)) && st) st->put_AreDefaultContextMenusEnabled(FALSE); }   // no native right-click menu (Back / Refresh / Inspect ...) popping up over the game
        hh.wv->CallDevToolsProtocolMethod(L"Emulation.setFocusEmulationEnabled", L"{\"enabled\":true}", nullptr);   // the page behaves as focused without a click: hover effects (video controls) work
        hh.ready = true; hh.wv->Navigate(Widen(hh.url).c_str());
        if (hh.clearPending) { hh.clearPending = false; DoClearLogins(hh); }
        return S_OK;
    });
    HRESULT chr = E_FAIL; ComPtr<ICoreWebView2Environment10> e10; ComPtr<ICoreWebView2ControllerOptions> opts;
    if (!rememberLogins.load() && SUCCEEDED(env.As(&e10)) && SUCCEEDED(e10->CreateCoreWebView2ControllerOptions(&opts)) && SUCCEEDED(opts->put_IsInPrivateModeEnabled(TRUE))) {   // "remember logins" off: a private window, nothing is saved
        h.priv = true; chr = e10->CreateCoreWebView2ControllerWithOptions(h.hwnd, opts.Get(), onController.Get());
    } else chr = env->CreateCoreWebView2Controller(h.hwnd, onController.Get());
    if (FAILED(chr)) { SetError(slot, "Browser page could not be created " + HexHr(chr)); Log("slot %d: CreateCoreWebView2Controller call failed %s", slot, HexHr(chr).c_str()); }
}
inline HWND InputWindow(Host& h) {   // the page's own input window; looked up again whenever the old one is gone or hidden (it is replaced when the page changes process, e.g. after ads / back / some navigations)
    if (h.input && (!IsWindow(h.input) || !IsWindowVisible(h.input))) h.input = nullptr;
    if (!h.input) EnumChildWindows(h.hwnd, [](HWND c, LPARAM p) -> BOOL { wchar_t cls[64]{}; GetClassNameW(c, cls, 64); if (!wcscmp(cls, L"Chrome_RenderWidgetHostHWND") && IsWindowVisible(c)) { *reinterpret_cast<HWND*>(p) = c; return FALSE; } return TRUE; }, reinterpret_cast<LPARAM>(&h.input));
    return h.input ? h.input : h.hwnd;
}
inline void Cdp(Host& h, const char* method, const char* json) { if (h.wv) h.wv->CallDevToolsProtocolMethod(Widen(method).c_str(), Widen(json).c_str(), nullptr); }
inline void Apply(const Command& c) {
    if (c.slot < 0 || c.slot >= kMax) return;
    Host& h = hosts[c.slot];
    switch (c.type) {
    case Cmd::Open: if (!h.created) CreateHost(c.slot, c); break;
    case Cmd::Close: if (h.created) CloseHost(c.slot); break;
    case Cmd::Navigate: if (h.wv) h.wv->Navigate(Widen(c.text).c_str()); break;
    case Cmd::Back: if (h.wv) h.wv->GoBack(); break;
    case Cmd::Forward: if (h.wv) h.wv->GoForward(); break;
    case Cmd::Reload: if (h.wv) h.wv->Reload(); break;
    case Cmd::Volume: h.vol = std::clamp(c.a, 0, 100); h.muted = c.b != 0; ApplyVolume(h); break;
    case Cmd::Zoom: if (h.ctl) h.ctl->put_ZoomFactor(std::clamp(c.a, 25, 500) / 100.0); h.zoom = std::clamp(c.a, 25, 500); break;
    case Cmd::Fps: h.fps = std::clamp(c.a, 1, 60); { std::lock_guard lock(mtx); info[c.slot].fps = h.fps; } break;
    case Cmd::Resize:
        if (h.hwnd && h.ctl) { h.w = std::clamp(c.a, 320, 3840); h.h = std::clamp(c.b, 180, 2160); SetWindowPos(h.hwnd, nullptr, -30000, -30000, h.w, h.h, SWP_NOACTIVATE | SWP_NOZORDER); RECT b{0, 0, h.w, h.h}; h.ctl->put_Bounds(b); std::lock_guard lock(mtx); info[c.slot].resW = h.w; info[c.slot].resH = h.h; }
        break;
    case Cmd::Mouse: {   // moves: browser input channel + window message; clicks and wheel: window message to the page's own input window (the fast, reliable path), browser input channel only when that window cannot be found
        const double px = c.b / h.scale, py = c.c / h.scale;   // page pixels
        const HWND t = h.hwnd ? InputWindow(h) : nullptr; const bool direct = t && t != h.hwnd;
        const int buttons = c.d & (MK_LBUTTON | MK_RBUTTON | MK_MBUTTON);
        const int cdpButtons = ((buttons & MK_LBUTTON) ? 1 : 0) | ((buttons & MK_RBUTTON) ? 2 : 0) | ((buttons & MK_MBUTTON) ? 4 : 0);
        const uint64_t now = GetTickCount64(); char js[240];
        if (c.a == WM_MOUSEMOVE) {
            if (h.wv) {
                snprintf(js, sizeof js, "{\"type\":\"mouseMoved\",\"x\":%.1f,\"y\":%.1f,\"buttons\":%d,\"pointerType\":\"mouse\"}", px, py, cdpButtons);
                static std::atomic<int> logged{0};
                h.wv->CallDevToolsProtocolMethod(L"Input.dispatchMouseEvent", Widen(js).c_str(), Callback<ICoreWebView2CallDevToolsProtocolMethodCompletedHandler>([](HRESULT r, LPCWSTR) -> HRESULT { if (FAILED(r) && logged.fetch_add(1) < 3) Log("pointer move through the browser failed %s", HexHr(r).c_str()); return S_OK; }).Get());
                if (c.b >= 0 && now - h.lastHoverJs >= 100) { char sc[120]; snprintf(sc, sizeof sc, "window.__t8show&&window.__t8show(%.0f,%.0f)", px, py); h.lastHoverJs = now; h.wv->ExecuteScript(Widen(sc).c_str(), nullptr); }   // keeps YouTube's player controls visible while the pointer is over them
            }
            if (direct && c.b >= 0) PostMessageW(t, WM_MOUSEMOVE, static_cast<WPARAM>(c.d), MAKELPARAM(c.b, c.c));
        } else if (c.a == WM_MOUSEWHEEL) {
            if (direct) { POINT p{c.b, c.c}; ClientToScreen(t, &p); PostMessageW(t, WM_MOUSEWHEEL, MAKEWPARAM(0, static_cast<short>(c.d)), MAKELPARAM(p.x, p.y)); }
            else if (h.wv) { snprintf(js, sizeof js, "{\"type\":\"mouseWheel\",\"x\":%.1f,\"y\":%.1f,\"deltaX\":0,\"deltaY\":%d}", px, py, -c.d); Cdp(h, "Input.dispatchMouseEvent", js); }
        } else {
            const bool down = c.a == WM_LBUTTONDOWN || c.a == WM_RBUTTONDOWN || c.a == WM_MBUTTONDOWN;
            if (down && h.wv) { char sc[120]; snprintf(sc, sizeof sc, "window.__t8show&&window.__t8show(%.0f,%.0f)", px, py); h.wv->ExecuteScript(Widen(sc).c_str(), nullptr); }
            if (direct) {
                if (down) PostMessageW(t, WM_MOUSEMOVE, static_cast<WPARAM>(c.d & ~(MK_LBUTTON | MK_RBUTTON | MK_MBUTTON)), MAKELPARAM(c.b, c.c));   // pointer first, in the same channel, so the click lands on what is under it
                PostMessageW(t, static_cast<UINT>(c.a), static_cast<WPARAM>(c.d), MAKELPARAM(c.b, c.c));
            } else if (h.wv) {
                const char* btn = (c.a == WM_RBUTTONDOWN || c.a == WM_RBUTTONUP) ? "right" : (c.a == WM_MBUTTONDOWN || c.a == WM_MBUTTONUP) ? "middle" : "left";
                snprintf(js, sizeof js, "{\"type\":\"%s\",\"x\":%.1f,\"y\":%.1f,\"button\":\"%s\",\"clickCount\":1,\"buttons\":%d}", down ? "mousePressed" : "mouseReleased", px, py, btn, cdpButtons);
                Cdp(h, "Input.dispatchMouseEvent", js);
            }
        }
        break; }
    case Cmd::Key: if (h.hwnd) PostMessageW(InputWindow(h), static_cast<UINT>(c.a), static_cast<WPARAM>(c.b), static_cast<LPARAM>(c.c)); break;
    case Cmd::ClearData: if (h.wv) DoClearLogins(h); else h.clearPending = true; break;
    case Cmd::Script: if (h.wv) h.wv->ExecuteScript(Widen(c.text).c_str(), nullptr); break;   // used for select all / copy / cut / undo / redo
    case Cmd::Char: if (h.hwnd) PostMessageW(InputWindow(h), WM_CHAR, static_cast<WPARAM>(c.a), 1); break;
    }
}
inline void ThreadMain(std::wstring dataDir) {
    envFailed = false; threadId = GetCurrentThreadId();
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
    CreateDirectoryW(dataDir.c_str(), nullptr); LogRestart();
    StartDecodeThread();
    const HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    Log("browser thread started, data folder %ls", dataDir.c_str());
    WNDCLASSW wc{}; wc.lpfnWndProc = HostProc; wc.hInstance = GetModuleHandleW(nullptr); wc.lpszClassName = L"T8WebHost"; RegisterClassW(&wc);
    auto options = Make<CoreWebView2EnvironmentOptions>();
    options->put_AdditionalBrowserArguments(L"--disable-features=CalculateNativeWinOcclusion --disable-backgrounding-occluded-windows --disable-renderer-backgrounding --disable-background-timer-throttling --autoplay-policy=no-user-gesture-required");
    const HRESULT hr = CreateCoreWebView2EnvironmentWithOptions(nullptr, dataDir.c_str(), options.Get(),
        Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>([](HRESULT r, ICoreWebView2Environment* e) -> HRESULT {
            if (FAILED(r) || !e) { envFailed = true; envError = "Browser engine could not start " + HexHr(r) + " (is the Edge WebView2 runtime installed?)."; Log("environment creation failed %s", HexHr(r).c_str()); return S_OK; }
            env = e; Log("environment ready");
            for (int i = 0; i < kMax; ++i) if (hosts[i].created) AttachController(i);   // windows opened while the environment was starting
            return S_OK; }).Get());
    Log("CreateCoreWebView2EnvironmentWithOptions returned %s", HexHr(hr).c_str());
    if (FAILED(hr)) { envFailed = true; envError = "Browser engine could not start " + HexHr(hr) + " (is the Edge WebView2 runtime installed?)."; }
    while (!quit.load()) {
        MSG m; while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); }
        std::vector<Command> todo; { std::lock_guard lock(mtx); todo.swap(commands); }
        for (const auto& c : todo) Apply(c);
        if (envFailed) for (int i = 0; i < kMax; ++i) if (hosts[i].created) { SetError(i, envError); }
        const uint64_t now = GetTickCount64();
        for (int i = 0; i < kMax; ++i) {
            Host& h = hosts[i];
            if (h.busy && now - h.capStart > 4000) { h.busy = false; Stage(i, "Browser is not answering (picture timed out)"); if (++h.captureFails <= 3) Log("slot %d: capture timed out", i); }   // never wait for a picture forever
            if (h.wv && h.ready && now - h.lastProbe >= 5000 && LogEnabled()) { h.lastProbe = now;   // with the log on: what the page itself sees of the pointer (for support)
                h.wv->ExecuteScript(L"JSON.stringify({autohide:!!document.querySelector('.html5-video-player.ytp-autohide'),hover:matchMedia('(hover:hover)').matches,fine:matchMedia('(pointer:fine)').matches,moves:window.__mm,x:window.__mx,y:window.__my,trusted:window.__tr,focus:document.hasFocus(),visible:document.visibilityState,w:innerWidth,h:innerHeight,dpr:devicePixelRatio})",
                    Callback<ICoreWebView2ExecuteScriptCompletedHandler>([i](HRESULT, LPCWSTR r) -> HRESULT { Log("slot %d: page sees %ls", i, r ? r : L"(nothing)"); return S_OK; }).Get()); }
            if (h.wv && h.ready && !h.priv && rememberLogins.load() && now - h.lastCookieFix >= 60000) { h.lastCookieFix = now; KeepSessionCookies(h); }
            if (!h.wv || !h.ready || h.busy) continue;
            if (now - wantedAt[i].load() > 1500) continue;                        // nobody is looking at this window: no pictures are taken
            const uint64_t interval = (std::max)(static_cast<uint64_t>(1000 / (std::max)(h.fps, 1)), static_cast<uint64_t>(h.capCbMs * 1.15f));   // slows itself down when the browser takes long to hand over a picture (decoding runs on its own thread and only the newest picture is kept)
            if (now - h.lastCap >= interval || lastInput.load() > h.lastCap) { h.lastCap = now; StartCapture(i, now); }   // a click / key / navigation starts the next picture at once
        }
        MsgWaitForMultipleObjects(0, nullptr, FALSE, 4, QS_ALLINPUT);
    }
    for (int i = 0; i < kMax; ++i) if (hosts[i].created) CloseHost(i);
    threadId = 0; env.Reset(); StopDecodeThread();
    if (SUCCEEDED(com)) CoUninitialize();
}
#endif


// ---- the browser component (Microsoft "Edge WebView2 Runtime"): is it installed, and a one-click installer for people who do not have it
inline std::atomic<int> installState{0};   // 0 idle, 1 downloading, 2 installing, 3 finished, 4 failed
inline bool EnvFailed() {
#ifdef T8_WEBVIEW2
    return envFailed.load();
#else
    return false;
#endif
}
inline bool RuntimeInstalled() {
#ifdef T8_WEBVIEW2
    static const wchar_t* kKey = L"SOFTWARE\\Microsoft\\EdgeUpdate\\Clients\\{F3017226-FE2A-4295-8BDF-00C3A9A7E4C5}";
    static const wchar_t* kKey32 = L"SOFTWARE\\WOW6432Node\\Microsoft\\EdgeUpdate\\Clients\\{F3017226-FE2A-4295-8BDF-00C3A9A7E4C5}";
    wchar_t v[64]{}; DWORD n = sizeof v;
    for (HKEY root : {HKEY_LOCAL_MACHINE, HKEY_CURRENT_USER}) for (const wchar_t* key : {kKey, kKey32}) {
        n = sizeof v; if (RegGetValueW(root, key, L"pv", RRF_RT_REG_SZ, nullptr, v, &n) == ERROR_SUCCESS && v[0] && wcscmp(v, L"0.0.0.0") != 0) return true;
    }
    return false;
#else
    return true;
#endif
}
inline void Stop();
inline void InstallRuntime() {   // runs in the background; Microsoft's own small installer is downloaded and started (Windows may ask for permission)
#ifdef T8_WEBVIEW2
    if (installState.load() == 1 || installState.load() == 2) return;
    installState = 1;
    std::thread([] {
        wchar_t tmp[MAX_PATH]{}; GetTempPathW(MAX_PATH, tmp);
        const std::wstring file = std::wstring(tmp) + L"MicrosoftEdgeWebview2Setup.exe";
        if (URLDownloadToFileW(nullptr, L"https://go.microsoft.com/fwlink/p/?LinkId=2124703", file.c_str(), 0, nullptr) != S_OK) { installState = 4; return; }
        installState = 2;
        SHELLEXECUTEINFOW sei{}; sei.cbSize = sizeof sei; sei.fMask = SEE_MASK_NOCLOSEPROCESS; sei.lpFile = file.c_str(); sei.lpParameters = L"/silent /install"; sei.nShow = SW_HIDE;
        if (!ShellExecuteExW(&sei) || !sei.hProcess) { installState = 4; return; }
        WaitForSingleObject(sei.hProcess, 5 * 60 * 1000); CloseHandle(sei.hProcess);
        DeleteFileW(file.c_str());
        installState = RuntimeInstalled() ? 3 : 4;
    }).detach();
#endif
}
inline void EnsureThread(const std::wstring& dataDir) {
#ifdef T8_WEBVIEW2
    std::lock_guard lock(workerMutex);
    if (running.load()) return;
    if (worker.joinable()) worker.join();
    quit = false; running = true;
    worker = std::thread([dataDir] { ThreadMain(dataDir); running = false; });
#else
    (void)dataDir;
#endif
}
inline void Stop() {   // overlay is being released
    quit = true;
    std::lock_guard lock(workerMutex);
    if (worker.joinable()) worker.join();
}
inline void Open(int slot, const std::string& url, int w, int h, int fps, const std::wstring& dataDir) {
    if (slot < 0 || slot >= kMax) return;
    if (!Available()) { std::lock_guard lock(mtx); info[slot] = SlotInfo{}; info[slot].open = true; info[slot].status = 2; info[slot].url = url; info[slot].title = url; info[slot].error = "WebView2 package not installed (see the Windows section)."; return; }
    if (EnvFailed() && RuntimeInstalled()) { Stop(); }   // the component was missing before and has been installed since: start the browser engine again
    EnsureThread(dataDir);
    Command c; c.type = Cmd::Open; c.slot = slot; c.text = url; c.a = w; c.b = h; c.c = fps;
    { std::lock_guard lock(mtx); info[slot] = SlotInfo{}; info[slot].open = true; info[slot].url = url; info[slot].title = "Loading..."; info[slot].resW = w; info[slot].resH = h; info[slot].fps = fps; }
    Push(c);
}
inline void Close(int slot) {
    if (slot < 0 || slot >= kMax) return;
    if (Available()) { Command c; c.type = Cmd::Close; c.slot = slot; Push(c); }
    std::lock_guard lock(mtx); info[slot] = SlotInfo{}; frames[slot].reset();
}
}  // namespace webwin
