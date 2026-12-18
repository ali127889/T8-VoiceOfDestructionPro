#pragma once
// Preview tile microphone level, WITHOUT the voice-chat audio path.
// The "show my tile even if my opponent has no mod" tile is only a preview: it needs a level to glow green when you speak,
// but it must not open the speakers or behave like a call ("hear myself" / Windows communications ducking).
// Method 0 (default): the level meter Windows keeps for the microphone, read WITHOUT any stream (reads 0 on many PCs when no program is recording,
//   so the green glow may not move; tested: this is the only source that does not muffle the game audio).
// Method 1: a microphone-only listener, but only when the microphone is known NOT to be a Bluetooth headset (otherwise the level meter is used).
// Method 2: a microphone-only listener always (Windows Core Audio, shared mode, stream category "Other"). Muffles all sound when the microphone is a Bluetooth headset
//   (Windows puts the headset in call mode while ANY program has its microphone open - confirmed with Windows Sound Recorder).
// Method 3: the old voice-chat path (opens microphone and speakers); handled in SteamChannelProbe.cpp, not here.
// It runs only while the preview tile is on screen.
#include <Windows.h>
#include <mmdeviceapi.h>
#include <endpointvolume.h>
#include <audioclient.h>
#include <atomic>
#include <cmath>
#include <cstdlib>
#include <cwctype>
#include <mutex>
#include <string>
#include <thread>
#include "VoiceAudio.h"
#include "VoicePresentation.h"
#pragma comment(lib, "ole32.lib")

namespace VoiceChat {
inline std::atomic<bool> micMeterRunning{false}, micMeterQuit{false};
inline std::mutex micMeterThreadMutex;
inline std::thread micMeterThread;

inline std::wstring MicMeterWiden(const std::string& text) {
    if (text.empty()) return {};
    const int n = MultiByteToWideChar(CP_ACP, 0, text.c_str(), static_cast<int>(text.size()), nullptr, 0);
    std::wstring out(n > 0 ? n : 0, L'\0');
    if (n > 0) MultiByteToWideChar(CP_ACP, 0, text.c_str(), static_cast<int>(text.size()), out.data(), n);
    return out;
}
inline std::string MicMeterNarrow(const std::wstring& text) {
    if (text.empty()) return {};
    const int n = WideCharToMultiByte(CP_UTF8, 0, text.c_str(), static_cast<int>(text.size()), nullptr, 0, nullptr, nullptr);
    std::string out(n > 0 ? n : 0, '\0');
    if (n > 0) WideCharToMultiByte(CP_UTF8, 0, text.c_str(), static_cast<int>(text.size()), out.data(), n, nullptr, nullptr);
    return out;
}
// PKEY_Device_FriendlyName, written out here so no extra library or INITGUID is needed
static const PROPERTYKEY kMicMeterFriendlyNameKey = { { 0xa45c254e, 0xdf1c, 0x4efd, { 0x80, 0x20, 0x67, 0xd1, 0x46, 0xa8, 0x50, 0xe0 } }, 14 };
inline std::wstring MicMeterFriendlyName(IMMDevice* device) {
    std::wstring result;
    IPropertyStore* store = nullptr;
    if (device && SUCCEEDED(device->OpenPropertyStore(STGM_READ, &store)) && store) {
        PROPVARIANT value; PropVariantInit(&value);
        if (SUCCEEDED(store->GetValue(kMicMeterFriendlyNameKey, &value)) && value.vt == VT_LPWSTR && value.pwszVal) result = value.pwszVal;
        PropVariantClear(&value);
        store->Release();
    }
    return result;
}
// The microphone chosen in the menu (its Windows "MME" name is cut at 31 letters, so compare the start); otherwise the system default.
inline IMMDevice* MicMeterFindDevice(IMMDeviceEnumerator* enumerator, EDataFlow flow, const std::string& preferred) {
    IMMDevice* device = nullptr;
    if (!preferred.empty()) {
        const std::wstring want = MicMeterWiden(preferred);
        IMMDeviceCollection* collection = nullptr;
        if (!want.empty() && SUCCEEDED(enumerator->EnumAudioEndpoints(flow, DEVICE_STATE_ACTIVE, &collection)) && collection) {
            UINT count = 0; collection->GetCount(&count);
            for (UINT i = 0; i < count && !device; ++i) {
                IMMDevice* candidate = nullptr;
                if (FAILED(collection->Item(i, &candidate)) || !candidate) continue;
                const std::wstring name = MicMeterFriendlyName(candidate);
                if (name.size() >= want.size() && name.compare(0, want.size(), want) == 0) device = candidate; else candidate->Release();
            }
            collection->Release();
        }
    }
    if (!device && FAILED(enumerator->GetDefaultAudioEndpoint(flow, eConsole, &device))) device = nullptr;
    return device;
}
inline IMMDevice* MicMeterDevice(IMMDeviceEnumerator* enumerator, const std::string& preferred) {
    IMMDevice* device = MicMeterFindDevice(enumerator, eCapture, preferred);
    if (device) { std::lock_guard lock(micMeterNameMutex); micMeterName = MicMeterNarrow(MicMeterFriendlyName(device)); }
    return device;
}
struct MicListener {
    IAudioClient* client = nullptr; IAudioCaptureClient* capture = nullptr; WAVEFORMATEX* format = nullptr; bool started = false;
    void Close() {
        if (client && started) client->Stop();
        started = false;
        if (capture) { capture->Release(); capture = nullptr; }
        if (client) { client->Release(); client = nullptr; }
        if (format) { CoTaskMemFree(format); format = nullptr; }
    }
    bool Open(IMMDevice* device) {
        Close();
        if (FAILED(device->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, reinterpret_cast<void**>(&client))) || !client) { client = nullptr; return false; }
        IAudioClient2* client2 = nullptr;   // category "Other": Windows does not treat this stream as a call (no ducking of other sounds)
        if (SUCCEEDED(client->QueryInterface(__uuidof(IAudioClient2), reinterpret_cast<void**>(&client2))) && client2) {
            AudioClientProperties props{}; props.cbSize = sizeof(props); props.eCategory = AudioCategory_Other;
            client2->SetClientProperties(&props); client2->Release();
        }
        if (FAILED(client->GetMixFormat(&format)) || !format) { Close(); return false; }
        if (FAILED(client->Initialize(AUDCLNT_SHAREMODE_SHARED, 0, 1000000, 0, format, nullptr))) { Close(); return false; }
        if (FAILED(client->GetService(__uuidof(IAudioCaptureClient), reinterpret_cast<void**>(&capture))) || !capture) { capture = nullptr; Close(); return false; }
        if (FAILED(client->Start())) { Close(); return false; }
        started = true; return true;
    }
    // loudest sample (0..1) since the last call; < 0 when the stream is broken (device unplugged)
    float Peak() {
        float peak = 0; UINT32 packet = 0;
        while (true) {
            if (FAILED(capture->GetNextPacketSize(&packet))) return -1.0f;
            if (!packet) break;
            BYTE* data = nullptr; UINT32 frames = 0; DWORD flags = 0;
            if (FAILED(capture->GetBuffer(&data, &frames, &flags, nullptr, nullptr))) return -1.0f;
            if (!(flags & AUDCLNT_BUFFERFLAGS_SILENT) && data) {
                const size_t count = static_cast<size_t>(frames) * format->nChannels;
                if (format->wBitsPerSample == 32) { const float* p = reinterpret_cast<const float*>(data); for (size_t i = 0; i < count; ++i) peak = (std::max)(peak, std::fabs(p[i])); }
                else if (format->wBitsPerSample == 16) { const short* p = reinterpret_cast<const short*>(data); for (size_t i = 0; i < count; ++i) peak = (std::max)(peak, std::abs(static_cast<int>(p[i])) / 32768.0f); }
            }
            capture->ReleaseBuffer(frames);
        }
        return (std::min)(peak, 1.0f);
    }
};
// ---- Bluetooth headset detection (diagnostic hint only): Windows switches a Bluetooth headset to low-quality "call" mode whenever a program opens its microphone,
// which makes ALL sound muffled. Looks at the chosen (or default) microphone and speaker; runs briefly on its own thread, at most every 4 s, and only while a menu part that shows it is open.
struct BtProbeResult { bool known = false, micBt = false, spkBt = false; std::string micName, spkName; };
inline std::mutex btProbeMutex;
inline BtProbeResult btProbe;
inline std::atomic<bool> btProbeRunning{false};
inline std::atomic<ULONGLONG> btProbeNextAt{0};
inline std::thread btProbeThread;
static const PROPERTYKEY kMicMeterEnumeratorKey = { { 0xa45c254e, 0xdf1c, 0x4efd, { 0x80, 0x20, 0x67, 0xd1, 0x46, 0xa8, 0x50, 0xe0 } }, 24 };   // PKEY_Device_EnumeratorName
inline std::wstring MicMeterLower(std::wstring text) { for (auto& c : text) c = static_cast<wchar_t>(towlower(c)); return text; }
inline bool MicMeterLooksBluetooth(IMMDevice* device, std::string& shownName) {
    const std::wstring name = MicMeterFriendlyName(device);
    shownName = MicMeterNarrow(name);
    std::wstring enumerator;
    IPropertyStore* store = nullptr;
    if (SUCCEEDED(device->OpenPropertyStore(STGM_READ, &store)) && store) {
        PROPVARIANT value; PropVariantInit(&value);
        if (SUCCEEDED(store->GetValue(kMicMeterEnumeratorKey, &value)) && value.vt == VT_LPWSTR && value.pwszVal) enumerator = value.pwszVal;
        PropVariantClear(&value); store->Release();
    }
    const std::wstring n = MicMeterLower(name), e = MicMeterLower(enumerator);
    return n.find(L"bluetooth") != std::wstring::npos || n.find(L"hands-free") != std::wstring::npos || n.find(L"handsfree") != std::wstring::npos || e.rfind(L"bth", 0) == 0;
}
inline void BtProbeLoop() {
    const HRESULT com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    BtProbeResult result;
    IMMDeviceEnumerator* enumerator = nullptr;
    if (SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), reinterpret_cast<void**>(&enumerator))) && enumerator) {
        std::string mic, spk; { std::lock_guard lock(voiceMutex); mic = preferredMicrophone; spk = preferredOutput; }
        if (IMMDevice* d = MicMeterFindDevice(enumerator, eCapture, mic)) { result.micBt = MicMeterLooksBluetooth(d, result.micName); d->Release(); }
        if (IMMDevice* d = MicMeterFindDevice(enumerator, eRender, spk)) { result.spkBt = MicMeterLooksBluetooth(d, result.spkName); d->Release(); }
        result.known = true;
        enumerator->Release();
    }
    { std::lock_guard lock(btProbeMutex); btProbe = result; }
    if (SUCCEEDED(com)) CoUninitialize();
    btProbeRunning = false;
}
inline void RequestBtProbe(ULONGLONG now) {   // cheap: does nothing unless 4 s passed since the last probe
    if (btProbeRunning.load() || now < btProbeNextAt.load()) return;
    std::lock_guard lock(micMeterThreadMutex);
    if (btProbeRunning.load()) return;
    if (btProbeThread.joinable()) btProbeThread.join();
    btProbeNextAt = now + 4000; btProbeRunning = true;
    btProbeThread = std::thread(BtProbeLoop);
}
inline BtProbeResult BtProbeNow() { std::lock_guard lock(btProbeMutex); return btProbe; }

inline void MicMeterLoop() {
    const HRESULT com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    IMMDeviceEnumerator* enumerator = nullptr;
    if (SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), reinterpret_cast<void**>(&enumerator))) && enumerator) {
        IAudioMeterInformation* meter = nullptr; MicListener listener;
        std::string boundTo = "\x01"; int boundMethod = -1; ULONGLONG recheckAt = 0;
        const auto release = [&] { if (meter) { meter->Release(); meter = nullptr; } listener.Close(); };
        while (!micMeterQuit.load() && GetTickCount64() < micMeterWantUntil.load()) {
            const ULONGLONG now = GetTickCount64();
            const int choice = micMeterMethod.load();   // 0 level meter, 1 listener unless Bluetooth, 2 listener always, 3 old method
            if (choice >= 3) { release(); micMeterActive = false; Sleep(100); continue; }   // old method selected: this thread has nothing to do
            int method = choice == 2 ? 1 : 0;   // what this thread actually does: 0 = Windows level meter, 1 = microphone-only listener
            if (choice == 1) { const auto bt = BtProbeNow(); if (bt.known && !bt.micBt) method = 1; }   // listener only once the microphone is known NOT to be Bluetooth; unknown or Bluetooth: level meter
            std::string preferred; { std::lock_guard lock(voiceMutex); preferred = preferredMicrophone; }
            const bool bound = method == 1 ? listener.started : meter != nullptr;
            if ((!bound && now >= recheckAt) || preferred != boundTo || method != boundMethod) {   // bind (again) when the choice changes, or retry every 3 s while not bound (unplugged / failed)
                release();
                boundTo = preferred; boundMethod = method; recheckAt = now + 3000;
                if (IMMDevice* device = MicMeterDevice(enumerator, preferred)) {
                    if (method == 1) listener.Open(device);
                    else if (FAILED(device->Activate(__uuidof(IAudioMeterInformation), CLSCTX_ALL, nullptr, reinterpret_cast<void**>(&meter)))) meter = nullptr;
                    device->Release();
                }
            }
            float peak = 0; bool ok = false;
            if (method == 1 && listener.started) { peak = listener.Peak(); ok = peak >= 0; if (!ok) { peak = 0; recheckAt = 0; listener.Close(); } }
            else if (method == 0 && meter) ok = SUCCEEDED(meter->GetPeakValue(&peak));
            micMeterActive = ok;
            micMeterPeak = peak;
            const int gain = std::clamp(microphoneGain.load(), 0, 400);
            const float level = (!voiceEnabled || microphoneMuted) ? 0.0f : (std::min)(1.0f, peak * gain / 100.0f);
            microphoneLevel = level;
            microphoneLevelAt = now;
            if (level > 0.06f) localSpokeAt = now;   // no noise gate here, so the threshold is a little higher than in a real voice match
            Sleep(20);
        }
        release();
        enumerator->Release();
    }
    micMeterActive = false; micMeterPeak = 0;
    microphoneLevel = 0; microphoneLevelAt = 0; localSpokeAt = 0;
    if (SUCCEEDED(com)) CoUninitialize();
    micMeterRunning = false;
}

// Called every frame while the preview tile is on screen. Starts the small meter thread when needed; it stops itself about 1.5 s after the last call.
inline void WantMicMeter(ULONGLONG now) {
    micMeterWantUntil = now + 1500;
    if (micMeterRunning.load()) return;
    std::lock_guard lock(micMeterThreadMutex);
    if (micMeterRunning.load()) return;
    if (micMeterThread.joinable()) micMeterThread.join();
    micMeterQuit = false; micMeterRunning = true;
    micMeterThread = std::thread(MicMeterLoop);
}
inline void StopMicMeter() {
    micMeterQuit = true; micMeterWantUntil = 0;
    std::lock_guard lock(micMeterThreadMutex);
    if (micMeterThread.joinable()) micMeterThread.join();
    if (btProbeThread.joinable()) btProbeThread.join();
    micMeterRunning = false;
}
}
