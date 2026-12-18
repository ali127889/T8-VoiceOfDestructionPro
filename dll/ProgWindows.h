#pragma once
// PROGRAMS in overlay windows (WINDOWS page). A normal PC program (any window that is open on the desktop, or one started from the Start Menu list / an .exe you pick)
// is shown as a picture inside the same movable / resizable overlay windows the browser windows use. Everything stays on this PC.
//  * The picture is taken with PrintWindow (asks the program to paint itself into memory). The program is NOT touched, moved, resized, focused or changed.
//    Some programs paint with the graphics card in a way Windows cannot copy this way (the picture is then black); minimised programs give no picture.
//  * Pictures are only taken while the overlay draws that window (webwin::wantedAt), at the window's own frame rate; nothing runs while no program window is open.
//  * Window slots, pictures, textures and the toolbar are the browser windows' own (webwin::frames / webtex / WebUI.h); this file only fills them.
//  * Mouse / keyboard are only forwarded when the window's "View only" box is off (see WebUI.h); forwarding is plain window messages, so it only works with programs that react to those.
//  * Volume: the program's own entry in the Windows volume mixer (restored when its window is closed).
#include <Windows.h>
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cwctype>
#include <cstring>
#include <cwchar>
#include <filesystem>
#include <memory>
#include <mutex>
#include <string>
#include <system_error>
#include <thread>
#include <vector>
#include "WebWindows.h"
#if __has_include(<audiopolicy.h>) && __has_include(<mmdeviceapi.h>)
#include <mmdeviceapi.h>
#include <audiopolicy.h>
#define T8_COREAUDIO 1
#endif
#if __has_include(<shobjidl.h>)
#include <shobjidl.h>
#define T8_SHELLLINK 1
#endif
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "uuid.lib")
#ifndef PW_CLIENTONLY
#define PW_CLIENTONLY 0x00000001
#endif
#ifndef PW_RENDERFULLCONTENT
#define PW_RENDERFULLCONTENT 0x00000002
#endif

namespace progwin {
constexpr int kMax = webwin::kMax;

inline std::wstring Lower(std::wstring s) { for (auto& c : s) c = static_cast<wchar_t>(towlower(c)); return s; }
inline std::wstring ExePath(DWORD pid) {   // full path of a process's program, lower case ("" when it cannot be read)
    if (!pid) return {};
    HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid); if (!h) return {};
    wchar_t b[1024]{}; DWORD n = 1024; std::wstring r; if (QueryFullProcessImageNameW(h, 0, b, &n) && n) r.assign(b, n);
    CloseHandle(h); return Lower(r);
}
inline std::wstring BaseName(const std::wstring& path) { const size_t p = path.find_last_of(L"\\/"); return p == std::wstring::npos ? path : path.substr(p + 1); }

// ---------------------------------------------------------------- windows that are open right now ("Running now")
struct Running { HWND hwnd = nullptr; DWORD pid = 0; std::string title, exeName; bool minimized = false; };
inline bool IsCloaked(HWND h) {   // windows on other virtual desktops / suspended store apps are "cloaked": they exist but are not shown
    static auto fn = reinterpret_cast<long (WINAPI*)(HWND, DWORD, void*, DWORD)>(GetProcAddress(LoadLibraryW(L"dwmapi.dll"), "DwmGetWindowAttribute"));
    if (!fn) return false; DWORD c = 0; return fn(h, 14, &c, sizeof c) >= 0 && c != 0;   // 14 = DWMWA_CLOAKED
}
// A window the user would call "a program on my screen": visible, has a title, is not a tool window / helper owned by another window, not cloaked, not part of the game / this mod.
inline bool IsCandidate(HWND h, DWORD ownPid) {
    if (!IsWindowVisible(h)) return false;
    if (GetWindow(h, GW_OWNER)) return false;
    const LONG ex = GetWindowLongW(h, GWL_EXSTYLE); if ((ex & WS_EX_TOOLWINDOW) && !(ex & WS_EX_APPWINDOW)) return false;
    wchar_t t[8]{}; if (GetWindowTextW(h, t, 8) <= 0) return false;
    DWORD pid = 0; GetWindowThreadProcessId(h, &pid); if (!pid || pid == ownPid) return false;
    if (IsCloaked(h)) return false;
    wchar_t cls[64]{}; GetClassNameW(h, cls, 64);
    if (!wcscmp(cls, L"Progman") || !wcscmp(cls, L"WorkerW") || !wcscmp(cls, L"Shell_TrayWnd") || !wcscmp(cls, L"Shell_SecondaryTrayWnd")) return false;
    RECT rc{}; if (!GetWindowRect(h, &rc)) return false;
    return !IsIconic(h) ? (rc.right - rc.left >= 100 && rc.bottom - rc.top >= 60) : true;
}
inline std::vector<HWND> Candidates() {
    struct Ctx { std::vector<HWND> v; DWORD own; } c; c.own = GetCurrentProcessId();
    EnumWindows([](HWND h, LPARAM p) -> BOOL { Ctx* x = reinterpret_cast<Ctx*>(p); if (IsCandidate(h, x->own)) x->v.push_back(h); return TRUE; }, reinterpret_cast<LPARAM>(&c));
    return c.v;
}
inline std::vector<Running> running; inline uint64_t scanAt = 0;
inline void ScanRunning() {   // quick (a few milliseconds); only runs when the menu asks for it
    running.clear();
    for (HWND h : Candidates()) {
        wchar_t t[256]{}; GetWindowTextW(h, t, 256); Running r; r.hwnd = h; GetWindowThreadProcessId(h, &r.pid);
        r.title = webwin::Narrow(t); r.exeName = webwin::Narrow(BaseName(ExePath(r.pid)).c_str()); r.minimized = IsIconic(h) != 0;
        running.push_back(std::move(r));
    }
    std::sort(running.begin(), running.end(), [](const Running& a, const Running& b) { return _stricmp(a.exeName.c_str(), b.exeName.c_str()) < 0 || (!_stricmp(a.exeName.c_str(), b.exeName.c_str()) && _stricmp(a.title.c_str(), b.title.c_str()) < 0); });
    scanAt = GetTickCount64();
}

// ---------------------------------------------------------------- programs from the Start Menu ("Installed"): only the shortcut files of the two Start Menu folders are listed, nothing else on the disk is searched
struct Installed { std::string name; std::wstring lnk; };
inline std::mutex instMtx; inline std::vector<Installed> installed; inline std::atomic<int> installedState{0};   // 0 not looked yet, 1 looking, 2 done
inline void ScanInstalled() {
    if (installedState.exchange(1) == 1) return;
    std::thread([] {
        std::vector<Installed> out;
        auto env = [](const wchar_t* name) { wchar_t b[1024]{}; const DWORD n = GetEnvironmentVariableW(name, b, 1024); return n && n < 1024 ? std::wstring(b, n) : std::wstring(); };
        const std::wstring roots[2] = {env(L"ProgramData"), env(L"AppData")};
        for (const auto& r : roots) {
            if (r.empty()) continue;
            std::error_code ec; const std::filesystem::path dir = std::filesystem::path(r) / L"Microsoft" / L"Windows" / L"Start Menu" / L"Programs";
            std::filesystem::recursive_directory_iterator it(dir, std::filesystem::directory_options::skip_permission_denied, ec), end;
            for (; !ec && it != end; it.increment(ec)) {
                std::error_code e2; if (!it->is_regular_file(e2)) continue;
                const auto& p = it->path(); std::wstring ext = Lower(p.extension().wstring()); if (ext != L".lnk") continue;
                const std::wstring stem = p.stem().wstring(); const std::wstring low = Lower(stem);
                if (low.find(L"uninstall") != std::wstring::npos || low.find(L"deinstall") != std::wstring::npos) continue;
                Installed e; e.name = webwin::Narrow(stem.c_str()); e.lnk = p.wstring(); if (!e.name.empty()) out.push_back(std::move(e));
            }
        }
        std::sort(out.begin(), out.end(), [](const Installed& a, const Installed& b) { return _stricmp(a.name.c_str(), b.name.c_str()) < 0; });
        out.erase(std::unique(out.begin(), out.end(), [](const Installed& a, const Installed& b) { return !_stricmp(a.name.c_str(), b.name.c_str()); }), out.end());   // the same program in both folders
        { std::lock_guard lock(instMtx); installed.swap(out); }
        installedState = 2;
    }).detach();
}

// ---------------------------------------------------------------- window slots
struct Slot {
    int state = 0;                  // 0 free, 4 starting a program (shortcut / .exe), 1 waiting for its window to appear, 2 showing, 3 the program's window is gone
    uint32_t gen = 0;               // changes every time the slot is reused (a late answer for an old window is ignored)
    HWND hwnd = nullptr; DWORD pid = 0; std::wstring exe;           // exe: the program's file (lower case)
    std::wstring target; std::vector<HWND> before; uint64_t started = 0, deadline = 0, lastScan = 0;   // waiting for a started program
    std::string name;
    int maxW = 1280, maxH = 720, fps = 15, cw = 0, ch = 0, fw = 0, fh = 0;   // quality box, last window size and last picture size
    int vol = 100; bool mute = false, audioDirty = false, audioTouched = false; uint64_t lastAudio = 0, lastCap = 0;
    int black = 0; bool store = false;   // store: a Windows Store (UWP) app; these ignore forwarded mouse / keyboard messages
};
inline Slot slots[kMax]; inline std::mutex pm;
inline std::atomic<bool> isProg[kMax];
inline bool IsStoreWindow(HWND h) { wchar_t cls[64]{}; GetClassNameW(h, cls, 64); return !wcscmp(cls, L"ApplicationFrameWindow") || !wcscmp(cls, L"Windows.UI.Core.CoreWindow"); }
inline bool IsProg(int slot) { return slot >= 0 && slot < kMax && isProg[slot].load(); }
struct Restore { DWORD pid; std::wstring exe; };
inline std::vector<Restore> restores;
inline std::thread th; inline std::atomic<bool> quit{false}, running_{false};

// ---- volume: the program's own sessions in the Windows volume mixer (by process; other processes of the same program too)
#ifdef T8_COREAUDIO
template <class T> struct Rc { T* p = nullptr; Rc() = default; Rc(const Rc&) = delete; Rc& operator=(const Rc&) = delete; ~Rc() { if (p) p->Release(); } T** put() { if (p) { p->Release(); p = nullptr; } return &p; } T* operator->() const { return p; } T* get() const { return p; } explicit operator bool() const { return p != nullptr; } };
inline void SetSessionVolume(DWORD pid, const std::wstring& exe, float level, bool mute) {
    Rc<IMMDeviceEnumerator> en; if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), reinterpret_cast<void**>(en.put())))) return;
    Rc<IMMDevice> dev; if (FAILED(en->GetDefaultAudioEndpoint(eRender, eConsole, dev.put()))) return;
    Rc<IAudioSessionManager2> mgr; if (FAILED(dev->Activate(__uuidof(IAudioSessionManager2), CLSCTX_ALL, nullptr, reinterpret_cast<void**>(mgr.put())))) return;
    Rc<IAudioSessionEnumerator> list; if (FAILED(mgr->GetSessionEnumerator(list.put()))) return;
    int n = 0; if (FAILED(list->GetCount(&n))) return;
    for (int i = 0; i < n; ++i) {
        Rc<IAudioSessionControl> c; if (FAILED(list->GetSession(i, c.put()))) continue;
        Rc<IAudioSessionControl2> c2; if (FAILED(c->QueryInterface(__uuidof(IAudioSessionControl2), reinterpret_cast<void**>(c2.put())))) continue;
        DWORD p = 0; if (FAILED(c2->GetProcessId(&p)) || !p) continue;
        if (p != pid && (exe.empty() || ExePath(p) != exe)) continue;
        Rc<ISimpleAudioVolume> v; if (FAILED(c->QueryInterface(__uuidof(ISimpleAudioVolume), reinterpret_cast<void**>(v.put())))) continue;
        v->SetMasterVolume(level, nullptr); v->SetMute(mute ? TRUE : FALSE, nullptr);
    }
}
#else
inline void SetSessionVolume(DWORD, const std::wstring&, float, bool) {}
#endif

// ---- the picture: PrintWindow into a memory bitmap, then (smaller if the quality box says so) into an RGBA frame for the existing texture path
struct Dib { HDC dc = nullptr; HBITMAP bmp = nullptr; HGDIOBJ old = nullptr; void* bits = nullptr; int w = 0, h = 0; };
inline void DibFree(Dib& d) { if (d.dc) { if (d.old) SelectObject(d.dc, d.old); if (d.bmp) DeleteObject(d.bmp); DeleteDC(d.dc); } d = Dib{}; }
inline bool DibEnsure(Dib& d, int w, int h) {
    if (d.dc && d.w == w && d.h == h) return true;
    DibFree(d);
    HDC scr = GetDC(nullptr); if (!scr) return false;
    d.dc = CreateCompatibleDC(scr);
    BITMAPINFO bi{}; bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER); bi.bmiHeader.biWidth = w; bi.bmiHeader.biHeight = -h; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; bi.bmiHeader.biCompression = BI_RGB;
    d.bmp = d.dc ? CreateDIBSection(scr, &bi, DIB_RGB_COLORS, &d.bits, nullptr, 0) : nullptr;
    ReleaseDC(nullptr, scr);
    if (!d.dc || !d.bmp || !d.bits) { DibFree(d); return false; }
    d.old = SelectObject(d.dc, d.bmp); d.w = w; d.h = h; return true;
}
inline std::shared_ptr<webwin::Frame> spare[kMax]; inline uint64_t frameId[kMax]; inline uint64_t fpsAt[kMax]; inline int fpsCount[kMax];   // (worker thread only)
// returns 1 = picture published, 0 = nothing this time (note says why; the last picture stays), -1 = window gone
inline uint32_t seenGen[kMax];   // (worker thread only) a reused slot starts its counters again
inline int Capture(int slot, Slot& s, Dib& dib, std::string& note) {
    if (seenGen[slot] != s.gen) { seenGen[slot] = s.gen; spare[slot].reset(); frameId[slot] = 0; fpsAt[slot] = 0; fpsCount[slot] = 0; }
    if (!IsWindow(s.hwnd)) return -1;
    if (IsIconic(s.hwnd)) { note = "This program is minimised. Restore it on your desktop to see it here."; return 0; }
    RECT rc{}; if (!GetClientRect(s.hwnd, &rc)) return 0;
    const int cw = rc.right - rc.left, ch = rc.bottom - rc.top;
    if (cw < 8 || ch < 8) { note = "This program's window is too small to show."; return 0; }
    if (cw > 7680 || ch > 4320) { note = "This program's window is too big to show (over 8K)."; return 0; }
    if (!DibEnsure(dib, cw, ch)) { note = "Not enough memory for the picture."; return 0; }
    const uint64_t t0 = GetTickCount64();
    if (!PrintWindow(s.hwnd, dib.dc, PW_CLIENTONLY | PW_RENDERFULLCONTENT)) { note = "This program did not give a picture (Windows refused the copy)."; return 0; }
    const double k = (std::min)(1.0, (std::min)(static_cast<double>((std::max)(s.maxW, 64)) / cw, static_cast<double>((std::max)(s.maxH, 36)) / ch));
    const int dw = (std::max)(2, static_cast<int>(cw * k)), dh = (std::max)(2, static_cast<int>(ch * k));
    std::shared_ptr<webwin::Frame> f = spare[slot] ? std::move(spare[slot]) : std::make_shared<webwin::Frame>();
    f->w = dw; f->h = dh; f->rgba.resize(static_cast<size_t>(dw) * dh * 4);
    std::vector<int> xs(dw); for (int x = 0; x < dw; ++x) xs[x] = (std::min)(cw - 1, static_cast<int>(static_cast<int64_t>(x) * cw / dw)) * 4;
    const uint8_t* src = static_cast<const uint8_t*>(dib.bits); uint8_t* out = f->rgba.data(); uint32_t seen = 0;
    for (int y = 0; y < dh; ++y) {
        const uint8_t* row = src + static_cast<size_t>((std::min)(ch - 1, static_cast<int>(static_cast<int64_t>(y) * ch / dh))) * cw * 4;
        for (int x = 0; x < dw; ++x) { const uint8_t* p = row + xs[x]; seen |= p[0] | p[1] | p[2]; out[0] = p[2]; out[1] = p[1]; out[2] = p[0]; out[3] = 255; out += 4; }
    }
    if (seen == 0) { if (++s.black >= 20) note = "The picture is black: this program draws in a way Windows cannot copy (common for games and some video / browser windows)."; } else s.black = 0;
    const uint64_t t = GetTickCount64(); f->id = ++frameId[slot];
    { std::lock_guard lk(pm); if (slots[slot].gen != s.gen) return 0; }   // the slot was closed / reused while the picture was made
    std::shared_ptr<const webwin::Frame> old;
    {
        std::lock_guard lock(webwin::mtx);
        if (!webwin::info[slot].open) return 0;   // closed meanwhile
        if (t - fpsAt[slot] >= 1000) { webwin::info[slot].shownFps = fpsCount[slot] * 1000.0f / static_cast<float>((std::max<uint64_t>)(t - fpsAt[slot], 1)); fpsCount[slot] = 0; fpsAt[slot] = t; }
        ++fpsCount[slot];
        old = std::move(webwin::frames[slot]); webwin::frames[slot] = std::move(f);
        webwin::info[slot].status = 1; webwin::info[slot].resW = dw; webwin::info[slot].resH = dh; webwin::info[slot].capMs = static_cast<float>(t - t0); webwin::info[slot].stage = note.empty() ? "Showing" : note;
    }
    if (old && old.use_count() == 1) spare[slot] = std::const_pointer_cast<webwin::Frame>(std::move(old));
    std::lock_guard lock(pm); if (slots[slot].gen == s.gen) { slots[slot].cw = cw; slots[slot].ch = ch; slots[slot].fw = dw; slots[slot].fh = dh; slots[slot].black = s.black; }
    return 1;
}
inline void SetInfo(int slot, uint32_t gen, int status, const std::string& error, const std::string& stage, const std::string& title = std::string()) {
    { std::lock_guard lock(pm); if (slots[slot].gen != gen) return; }
    std::lock_guard lock(webwin::mtx); if (!webwin::info[slot].open) return;
    webwin::info[slot].status = status; webwin::info[slot].error = error; webwin::info[slot].stage = stage; if (!title.empty()) webwin::info[slot].title = title;
}
inline void Loop() {
    const HRESULT com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
    Dib dib; const DWORD own = GetCurrentProcessId();
    while (true) {
        std::vector<Restore> jobs;
        { std::lock_guard lock(pm);
          bool any = !restores.empty(); for (const auto& s : slots) if (s.state == 1 || s.state == 2 || s.state == 4) any = true;
          if (quit.load() || !any) { running_ = false; break; }
          jobs.swap(restores); }
        for (const auto& j : jobs) SetSessionVolume(j.pid, j.exe, 1.0f, false);   // a closed window gives the program its normal volume back
        const uint64_t now = GetTickCount64(); bool busy = false;
        for (int i = 0; i < kMax; ++i) {
            Slot s; { std::lock_guard lock(pm); s = slots[i]; }
            if (s.state == 0 || s.state == 4 || s.state == 3) continue;
            if (s.state == 1) {   // started a program: its window has not been seen yet
                if (now - s.lastScan < 250) continue;
                { std::lock_guard lock(pm); if (slots[i].gen == s.gen) slots[i].lastScan = now; }
                HWND found = nullptr;
                for (HWND h : Candidates()) {
                    if (std::find(s.before.begin(), s.before.end(), h) != s.before.end()) continue;
                    DWORD pid = 0; GetWindowThreadProcessId(h, &pid); if (pid == own) continue;
                    if (s.target.empty() || ExePath(pid) == s.target || now - s.started > 10000) { found = h; break; }   // after 10 s any new window is taken (launchers start the real program under another file name)
                }
                if (found) {
                    DWORD pid = 0; GetWindowThreadProcessId(found, &pid); wchar_t t[256]{}; GetWindowTextW(found, t, 256);
                    { std::lock_guard lock(pm); if (slots[i].gen == s.gen) { slots[i].hwnd = found; slots[i].store = IsStoreWindow(found); slots[i].pid = pid; slots[i].exe = ExePath(pid); slots[i].state = 2; slots[i].before.clear(); } }
                    SetInfo(i, s.gen, 0, std::string(), "Waiting for the first picture...", webwin::Narrow(t));
                } else if (now > s.deadline) {
                    { std::lock_guard lock(pm); if (slots[i].gen == s.gen) { slots[i].state = 3; slots[i].before.clear(); } }
                    SetInfo(i, s.gen, 2, "No new window appeared. If the program was already running, pick it from 'Running now' instead. (Some programs open their window in another program.)", std::string());
                }
                continue;
            }
            // state 2: showing
            if (s.audioDirty || (now - s.lastAudio > 3000 && (s.vol != 100 || s.mute))) {   // (also repeated: a program may open its sound a little later)
                SetSessionVolume(s.pid, s.exe, s.mute ? 0.0f : s.vol / 100.0f, s.mute);
                std::lock_guard lock(pm); if (slots[i].gen == s.gen) { slots[i].audioDirty = false; slots[i].lastAudio = now; slots[i].audioTouched = slots[i].audioTouched || s.vol != 100 || s.mute; }
            }
            if (now - webwin::wantedAt[i].load() > 1500) continue;      // nobody is looking at this window: no picture is taken
            busy = true;
            if (now - s.lastCap < static_cast<uint64_t>(1000 / (std::max)(s.fps, 1))) continue;
            { std::lock_guard lock(pm); if (slots[i].gen == s.gen) slots[i].lastCap = now; }
            std::string note;
            const int r = Capture(i, s, dib, note);
            if (r < 0) {
                { std::lock_guard lock(pm); if (slots[i].gen == s.gen) slots[i].state = 3; }
                SetInfo(i, s.gen, 2, "The program's window was closed. Close this window here too, or start the program again.", std::string());
            } else if (r == 0) {
                if (!note.empty()) { std::lock_guard lock(webwin::mtx); if (webwin::info[i].open) { webwin::info[i].stage = note; if (webwin::info[i].status == 0) webwin::info[i].status = 1; } }
                std::lock_guard lock(pm); if (slots[i].gen == s.gen) slots[i].black = s.black;
            } else { std::lock_guard lock(pm); if (slots[i].gen == s.gen) slots[i].black = s.black; }
        }
        Sleep(busy ? 4 : 30);
    }
    DibFree(dib);
    if (SUCCEEDED(com)) CoUninitialize();
}
inline void Ensure() {
    std::lock_guard lock(pm);
    if (running_.load()) return;
    if (th.joinable()) th.join();
    quit = false; running_ = true; th = std::thread(Loop);
}
inline void Stop() {   // overlay is being released
    quit = true;
    { std::lock_guard lock(pm); }
    if (th.joinable()) th.join();
}

// ---------------------------------------------------------------- opening / closing (called from the menu)
inline int Reserve(const std::string& title, int w, int h, int fps, int state, uint32_t& gen) {   // takes a free window slot (shared with the browser windows)
    const int slot = webwin::FreeSlot(); if (slot < 0) return -1;
    {
        std::lock_guard lock(pm); Slot& s = slots[slot]; const uint32_t g = s.gen + 1; s = Slot{}; s.gen = g; gen = g; s.state = state; s.name = title; s.maxW = w; s.maxH = h; s.fps = fps; s.started = GetTickCount64(); s.deadline = s.started + 25000;
    }
    { std::lock_guard lock(webwin::mtx); webwin::info[slot] = webwin::SlotInfo{}; webwin::info[slot].open = true; webwin::info[slot].url = "program"; webwin::info[slot].title = title; webwin::info[slot].resW = (std::min)(w, 1280); webwin::info[slot].resH = (std::min)(h, 720); webwin::info[slot].fps = fps; webwin::info[slot].stage = "Starting..."; webwin::frames[slot].reset(); }
    isProg[slot] = true;
    return slot;
}
// A program that is already open (from "Running now").
inline int OpenRunning(HWND hwnd, const std::string& title, int maxW, int maxH, int fps) {
    if (!IsWindow(hwnd)) return -1;
    uint32_t gen = 0; const int slot = Reserve(title, maxW, maxH, fps, 2, gen); if (slot < 0) return -1;
    DWORD pid = 0; GetWindowThreadProcessId(hwnd, &pid); RECT rc{}; GetClientRect(hwnd, &rc);
    { std::lock_guard lock(pm); slots[slot].hwnd = hwnd; slots[slot].store = IsStoreWindow(hwnd); slots[slot].pid = pid; slots[slot].exe = ExePath(pid); slots[slot].cw = rc.right - rc.left; slots[slot].ch = rc.bottom - rc.top; }
    { std::lock_guard lock(webwin::mtx); if (rc.right - rc.left > 8 && rc.bottom - rc.top > 8) { const double k = (std::min)(1.0, (std::min)(static_cast<double>(maxW) / (rc.right - rc.left), static_cast<double>(maxH) / (rc.bottom - rc.top))); webwin::info[slot].resW = (std::max)(2, static_cast<int>((rc.right - rc.left) * k)); webwin::info[slot].resH = (std::max)(2, static_cast<int>((rc.bottom - rc.top) * k)); } webwin::info[slot].stage = "Waiting for the first picture..."; }
    Ensure(); return slot;
}
// A program that is started now: a Start Menu shortcut (.lnk) or an .exe. Its window is picked up when it appears.
inline bool HasExt(const std::wstring& path, const wchar_t* ext) { const std::wstring l = Lower(path); const size_t n = wcslen(ext); return l.size() >= n && l.compare(l.size() - n, n, ext) == 0; }
inline std::wstring LinkTarget(const std::wstring& path) {   // which program does the shortcut start? (so its window can be told from other new windows); "" when unknown
#ifdef T8_SHELLLINK
    std::wstring target;
    IShellLinkW* link = nullptr;
    if (FAILED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_IShellLinkW, reinterpret_cast<void**>(&link))) || !link) return target;
    IPersistFile* pf = nullptr;
    if (SUCCEEDED(link->QueryInterface(IID_IPersistFile, reinterpret_cast<void**>(&pf))) && pf) {
        if (SUCCEEDED(pf->Load(path.c_str(), STGM_READ))) { wchar_t t[1024]{}; if (SUCCEEDED(link->GetPath(t, 1024, nullptr, 0)) && t[0]) target = Lower(t); }
        pf->Release();
    }
    link->Release();
    return target;
#else
    (void)path; return std::wstring();
#endif
}
inline void LaunchWorker(int slot, uint32_t gen, std::wstring path, std::string name) {
    const HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    const bool isLnk = HasExt(path, L".lnk"), isExe = HasExt(path, L".exe");
    std::wstring target = isLnk ? LinkTarget(path) : Lower(path);
    std::vector<HWND> before = Candidates();
    bool alive = true;
    {
        std::lock_guard lock(pm);
        if (slots[slot].gen != gen || slots[slot].state != 4) alive = false;   // closed meanwhile
        else { slots[slot].before = before; slots[slot].target = target; slots[slot].started = GetTickCount64(); slots[slot].deadline = slots[slot].started + 25000; slots[slot].state = 1; }
    }
    if (alive) {
        SetInfo(slot, gen, 0, std::string(), "Starting " + name + "... waiting for its window");
        std::wstring dir; if (isExe) { const size_t cut = path.find_last_of(L"\\/"); if (cut != std::wstring::npos) dir = path.substr(0, cut); }
        const INT_PTR r = reinterpret_cast<INT_PTR>(ShellExecuteW(nullptr, L"open", path.c_str(), nullptr, dir.empty() ? nullptr : dir.c_str(), SW_SHOWNORMAL));
        if (r <= 32) {
            { std::lock_guard lock(pm); if (slots[slot].gen == gen) slots[slot].state = 3; }
            SetInfo(slot, gen, 2, "Windows could not start this program (code " + std::to_string(static_cast<long long>(r)) + ").", std::string());
        }
    }
    if (SUCCEEDED(com)) CoUninitialize();
}
inline int OpenLaunch(const std::wstring& path, const std::string& name, int maxW, int maxH, int fps) {
    uint32_t gen = 0; const int slot = Reserve(name, maxW, maxH, fps, 4, gen); if (slot < 0) return -1;
    Ensure();
    std::thread(LaunchWorker, slot, gen, path, name).detach();
    return slot;
}
inline void Release(int slot) {   // the window was closed in the menu (the program itself keeps running, untouched)
    if (slot < 0 || slot >= kMax) return;
    { std::lock_guard lock(pm); Slot& s = slots[slot]; if (s.audioTouched && s.pid) restores.push_back({s.pid, s.exe}); const uint32_t g = s.gen + 1; s = Slot{}; s.gen = g; }
    isProg[slot] = false;
}
inline void SetQuality(int slot, int maxW, int maxH, int fps) { if (slot < 0 || slot >= kMax) return; std::lock_guard lock(pm); slots[slot].maxW = maxW; slots[slot].maxH = maxH; slots[slot].fps = std::clamp(fps, 1, 60); { std::lock_guard l2(webwin::mtx); webwin::info[slot].fps = slots[slot].fps; } }
inline bool IsStoreApp(int slot) { if (slot < 0 || slot >= kMax) return false; std::lock_guard lock(pm); return slots[slot].store; }
inline void SetVolume(int slot, int vol, bool mute) { if (slot < 0 || slot >= kMax) return; std::lock_guard lock(pm); slots[slot].vol = std::clamp(vol, 0, 100); slots[slot].mute = mute; slots[slot].audioDirty = true; }

// ---------------------------------------------------------------- mouse / keyboard (only called when the window is NOT "view only"): plain window messages to the program's window under the pointer
inline bool Target(int slot, HWND& hwnd) { std::lock_guard lock(pm); if (slot < 0 || slot >= kMax || slots[slot].state != 2 || !IsWindow(slots[slot].hwnd)) return false; hwnd = slots[slot].hwnd; return true; }
inline void Mouse(int slot, int msg, int px, int py, int wp) {   // px / py in the picture's pixels (-1 = pointer left the window)
    if (px < 0 || py < 0) return;
    HWND t = nullptr; int cw, ch, fw, fh; { std::lock_guard lock(pm); if (slot < 0 || slot >= kMax) return; cw = slots[slot].cw; ch = slots[slot].ch; fw = slots[slot].fw; fh = slots[slot].fh; }
    if (!Target(slot, t)) return;
    POINT pt{fw > 0 ? static_cast<LONG>(static_cast<int64_t>(px) * cw / fw) : px, fh > 0 ? static_cast<LONG>(static_cast<int64_t>(py) * ch / fh) : py};
    for (int guard = 0; guard < 8; ++guard) {   // the innermost child window under the point (buttons, edit boxes ...)
        HWND c = ChildWindowFromPointEx(t, pt, CWP_SKIPINVISIBLE | CWP_SKIPDISABLED | CWP_SKIPTRANSPARENT);
        if (!c || c == t) break; MapWindowPoints(t, c, &pt, 1); t = c;
    }
    if (msg == WM_MOUSEWHEEL) { POINT sp = pt; ClientToScreen(t, &sp); PostMessageW(t, WM_MOUSEWHEEL, MAKEWPARAM(0, static_cast<short>(wp)), MAKELPARAM(sp.x, sp.y)); return; }
    const bool down = msg == WM_LBUTTONDOWN || msg == WM_RBUTTONDOWN || msg == WM_MBUTTONDOWN;
    if (down) PostMessageW(t, WM_MOUSEMOVE, static_cast<WPARAM>(wp & ~(MK_LBUTTON | MK_RBUTTON | MK_MBUTTON)), MAKELPARAM(pt.x, pt.y));   // pointer first, so the click lands on what is under it
    PostMessageW(t, static_cast<UINT>(msg), static_cast<WPARAM>(wp), MAKELPARAM(pt.x, pt.y));
}
inline HWND KeyTarget(HWND top) {
    GUITHREADINFO gi{}; gi.cbSize = sizeof gi; const DWORD tid = GetWindowThreadProcessId(top, nullptr);
    if (tid && GetGUIThreadInfo(tid, &gi) && gi.hwndFocus) return gi.hwndFocus;
    return top;
}
inline void Key(int slot, int msg, int vk, long long lp) { HWND t = nullptr; if (!Target(slot, t)) return; PostMessageW(KeyTarget(t), static_cast<UINT>(msg), static_cast<WPARAM>(vk), static_cast<LPARAM>(lp)); }
inline void Char(int slot, int ch) { HWND t = nullptr; if (!Target(slot, t)) return; PostMessageW(KeyTarget(t), WM_CHAR, static_cast<WPARAM>(ch), 1); }
}  // namespace progwin
