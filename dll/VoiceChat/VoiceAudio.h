#pragma once
#include <Windows.h>
#include "../hotkey.h"
#include <mmsystem.h>
#include <array>
#include <cstdint>
#include <cstring>
#include <atomic>
#include <algorithm>
#include <mutex>
#include <string>
#include <vector>
#include "VoiceFx.h"
#include "PeerFx.h"
#pragma comment(lib, "winmm.lib")
namespace console { void AddLog(const std::string&); void AddLogError(const std::string&); }

namespace VoiceChat {
struct Microphone { UINT id; std::string name; };
struct SpeakerDevice { UINT id; std::string name; };
inline std::atomic<bool> voiceEnabled{true}, microphoneMuted{false};
inline std::atomic<int> microphoneGain{100};
// Microphone effects (see VoiceFx.h). Pitch -100..+100 (0 = unchanged).
inline std::atomic<int> micPitch{0}, micEqLow{0}, micEqMid{0}, micEqHigh{0};
inline std::atomic<int> micOpponentAutoGain{0}; // auto gain preset for incoming voices
inline std::atomic<int> micAutoGain{0}; // 0 = off, see fx::kAutoGain
inline std::atomic<ULONGLONG> microphoneClipAt{0}, remoteClipAt{0}; // last time voice reached full scale
inline std::atomic<int> micNoiseReduction{0}, micVoicePreset{0}, micEffect{0}, micEffectMix{100};
// Pro options (all local: they change only what YOU send/hear, never the wire format).
inline std::atomic<int> micGate{0}, micLowCut{0};      // fx::kGateNames / fx::kLowCutNames
inline std::atomic<bool> micLimiter{false};            // soft limiter after the gain stage (no hard clipping)
inline std::atomic<int> micTone{0};                     // fx::kMicToneNames: tone of your outgoing voice
inline std::atomic<int> micLoudGuard{0};                // fx::kLoudGuardNames: outgoing loud-noise suppressor
inline std::atomic<int> rxEq{0};                       // fx::kRxEqNames: tone of incoming voices
inline std::atomic<bool> rxLimiter{false};             // loud-voice protection on incoming voices
inline std::atomic<bool> pttEnabled{false};            // push-to-talk
inline std::atomic<int> pttHoldMs{250};                // push-to-talk release delay; the key is the existing microphone hotkey
// Incoming-voice shaping (local only): same engine as the microphone effects, applied to what you hear.
inline std::atomic<int> rxPitch{0}, rxEqLow{0}, rxEqMid{0}, rxEqHigh{0}, rxNoise{0}, rxPreset{0}, rxEffect{0}, rxEffectMix{100};
inline fx::Params CurrentRxFxParams() {
    fx::Params p;
    p.pitch = rxPitch.load(); p.eqLow = rxEqLow.load(); p.eqMid = rxEqMid.load(); p.eqHigh = rxEqHigh.load();
    p.noise = rxNoise.load(); p.effect = rxEffect.load(); p.mix = rxEffectMix.load();
    return p;
}
inline void ApplyRxPreset(int index) {
    index = std::clamp(index, 0, fx::kPresetCount - 1);
    const auto& r = fx::kPresets[index];
    rxPreset = index; rxPitch = r.pitch; rxEqLow = r.low; rxEqMid = r.mid; rxEqHigh = r.high; rxEffect = r.effect; rxEffectMix = r.mix;
}
inline fx::Params CurrentFxParams() {
    fx::Params p;
    p.pitch = micPitch.load(); p.eqLow = micEqLow.load(); p.eqMid = micEqMid.load(); p.eqHigh = micEqHigh.load();
    p.noise = micNoiseReduction.load(); p.gate = micGate.load(); p.lowCut = micLowCut.load(); p.agc = micAutoGain.load(); p.effect = micEffect.load(); p.mix = micEffectMix.load();
    return p;
}
inline void ApplyVoicePreset(int index) {
    index = std::clamp(index, 0, fx::kPresetCount - 1);
    const auto& r = fx::kPresets[index];
    micVoicePreset = index; micPitch = r.pitch; micEqLow = r.low; micEqMid = r.mid; micEqHigh = r.high;
    micEffect = r.effect; micEffectMix = r.mix;
}
inline std::atomic<bool> microphoneTest{false};
inline std::atomic<int> deviceCheckMs{3000};   // how often the list of microphones / speakers is refreshed (plugged in / unplugged); 3 s = original mod
inline std::atomic<uint64_t> monitorPlays{0};   // how many "hear myself" buffers were played this game session (diagnostic only)
inline std::atomic<int> microphoneHotkey{0};
inline std::atomic<float> microphoneLevel{0}, opponentLevel{0};
inline std::atomic<ULONGLONG> localSpokeAt{0}, remoteSpokeAt{0}, remoteLevelAt{0}, microphoneLevelAt{0};
inline std::atomic<bool> captureActive{false};
inline std::atomic<bool> playbackActive{false};   // the speaker stream is open (diagnostics only)
inline std::atomic<int> remoteMicState{-1}; // -1 unknown/old client, 0 active, 1 muted
inline std::atomic<ULONGLONG> remoteMicStateAt{0};
inline std::atomic<int> remoteFlags{-1}; // see ProbeProtocol::Type::Flags
inline std::atomic<ULONGLONG> remoteFlagsAt{0};
inline float PcmLevel(const uint8_t* pcm) {
    int peak = 0;
    for (size_t i = 0; i < 320; ++i) {
        short sample; memcpy(&sample, pcm + i * 2, 2);
        peak = std::max(peak, std::abs(int(sample)));
    }
    return peak / 32768.0f;
}
inline short ApplyMicrophoneGain(short sample, int gain) {
    return static_cast<short>(std::clamp(int(sample) * std::clamp(gain, 0, 400) / 100, -32768, 32767));
}
inline std::atomic<UINT> microphoneDevice{WAVE_MAPPER}, outputDevice{WAVE_MAPPER};
inline std::mutex voiceMutex;
inline std::string voiceStatus = "Waiting for Steam transport", audioError;
inline std::vector<Microphone> microphones;
inline std::string preferredMicrophone; // Empty selects the system default.
inline std::vector<SpeakerDevice> outputs;
inline std::string preferredOutput; // Empty selects the system default playback device.
inline std::atomic<bool> voiceSettingsDirty{false};
// Caller holds voiceMutex. Resolve names again after enumeration because device
// indices may change across restarts or USB reconnects.
inline void ResolveMicrophone() {
    UINT selected = WAVE_MAPPER;
    if (!preferredMicrophone.empty()) {
        const auto found = std::find_if(microphones.begin(), microphones.end(), [](const Microphone& mic) {
            return mic.id != WAVE_MAPPER && mic.name == preferredMicrophone;
        });
        if (found != microphones.end()) selected = found->id;
        else { preferredMicrophone.clear(); voiceSettingsDirty = true; }
    }
    microphoneDevice = selected;
}
// Caller holds voiceMutex.
inline void ResolveOutput() {
    UINT selected = WAVE_MAPPER;
    if (!preferredOutput.empty()) {
        const auto found = std::find_if(outputs.begin(), outputs.end(), [](const SpeakerDevice& dev) {
            return dev.id != WAVE_MAPPER && dev.name == preferredOutput;
        });
        if (found != outputs.end()) selected = found->id;
        else { preferredOutput.clear(); voiceSettingsDirty = true; }
    }
    outputDevice = selected;
}
inline void SetVoiceStatus(const std::string& value) {
    std::lock_guard lock(voiceMutex); voiceStatus = value;
}

// Fixed wire format: 16 kHz, signed little-endian PCM16 mono, 20 ms.
// Polling buffers avoid callbacks into an unloaded DLL. All handles belong to
// the diagnostic worker; render-thread controls are atomic.
class VoiceAudio {
    struct Buffer { WAVEHDR header{}; std::array<short, 320> samples{}; };
    HWAVEIN input = nullptr;
    HWAVEOUT output = nullptr;
    std::array<Buffer, 6> capture{}, playback{};
    UINT device = WAVE_MAPPER, outDevice = WAVE_MAPPER;
    size_t captureIndex = 0;
    bool wasTest = false;
    fx::Chain voiceFx;
    fx::AutoGain receiveGain;
    fx::Chain rxChain;
    fx::Biquad rxFilterA, rxFilterB, micFilterA, micFilterB;
    int micToneCached = 0;
    int rxEqCached = -1;
    ULONGLONG pttUntil = 0;
    int receiveVolume = 100;
    uint64_t receivePeer = 0;
    fx::Chain peerChain;
    bool receiveMuted = false;
    ULONGLONG retryAt = 0, enumerateAt = 0;
    static WAVEFORMATEX Format() { return {WAVE_FORMAT_PCM, 1, 16000, 32000, 2, 16, 0}; }
    void Error(const char* text) {
        {
            std::lock_guard lock(voiceMutex);
            if (audioError == text) return;
            audioError = text;
        }
        if (*text) console::AddLogError(std::string("[Voice audio] ") + text);
        else console::AddLog("[Voice audio] Microphone capture ready; previous error cleared");
    }
public:
    ~VoiceAudio() { Stop(); }
    void Stop() {
        captureActive = false;
        microphoneLevel = 0;
        localSpokeAt = 0; microphoneLevelAt = 0;
        if (input) {
            waveInReset(input);
            for (auto& b : capture) if (b.header.dwFlags & WHDR_PREPARED) waveInUnprepareHeader(input, &b.header, sizeof(WAVEHDR));
            waveInClose(input); input = nullptr;
        }
        captureIndex = 0;
        playbackActive = false;
        if (output) {
            waveOutReset(output);
            for (auto& b : playback) if (b.header.dwFlags & WHDR_PREPARED) waveOutUnprepareHeader(output, &b.header, sizeof(WAVEHDR));
            waveOutClose(output); output = nullptr;
        }
    }
    void Enumerate() {
        if (GetTickCount64() < enumerateAt) return;
        enumerateAt = GetTickCount64() + static_cast<ULONGLONG>(std::clamp(deviceCheckMs.load(), 1000, 60000));   // default 3000 ms, the same as the original mod
        std::vector<Microphone> list{{WAVE_MAPPER, "System default"}};
        for (UINT i = 0; i < waveInGetNumDevs(); ++i) {
            WAVEINCAPSW caps{};
            if (waveInGetDevCapsW(i, &caps, sizeof(caps))) continue;
            char name[256]{};
            WideCharToMultiByte(CP_UTF8, 0, caps.szPname, -1, name, sizeof(name), nullptr, nullptr);
            list.push_back({i, name});
        }
        std::vector<SpeakerDevice> speakers{{WAVE_MAPPER, "System default"}};
        for (UINT i = 0; i < waveOutGetNumDevs(); ++i) {
            WAVEOUTCAPSW caps{};
            if (waveOutGetDevCapsW(i, &caps, sizeof(caps))) continue;
            char name[256]{};
            WideCharToMultiByte(CP_UTF8, 0, caps.szPname, -1, name, sizeof(name), nullptr, nullptr);
            speakers.push_back({i, name});
        }
        std::lock_guard lock(voiceMutex);
        microphones = std::move(list);
        ResolveMicrophone();
        outputs = std::move(speakers);
        ResolveOutput();
    }
    void Update(bool connected, bool peerMuted = false) {
        Enumerate();
        const bool test = microphoneTest.load();
        if (test != wasTest) { Stop(); wasTest = test; }
        const UINT wanted = microphoneDevice.load();
        if (!test && (!connected || !voiceEnabled)) { Stop(); return; }
        if (wanted != device) { Stop(); device = wanted; retryAt = 0; }
        const UINT wantedOut = outputDevice.load();
        if (wantedOut != outDevice) { // Only the playback side is reopened; the microphone keeps running.
            if (output) {
                waveOutReset(output);
                for (auto& b : playback) if (b.header.dwFlags & WHDR_PREPARED) waveOutUnprepareHeader(output, &b.header, sizeof(WAVEHDR));
                waveOutClose(output); output = nullptr;
            }
            outDevice = wantedOut; retryAt = 0;
        }
        if (GetTickCount64() < retryAt) return;
        auto format = Format();
        if (!output) {
            if (waveOutOpen(&output, outDevice, &format, 0, 0, CALLBACK_NULL)) {
                output = nullptr;
                if (outDevice != WAVE_MAPPER) { // Selected speaker unavailable: fall back to the system default.
                    std::lock_guard lock(voiceMutex); preferredOutput.clear(); outputDevice = WAVE_MAPPER; voiceSettingsDirty = true;
                }
                Error("Cannot open playback device"); retryAt = GetTickCount64() + 3000; return;
            }
            for (auto& b : playback) {
                b.header = {}; b.header.lpData = reinterpret_cast<char*>(b.samples.data()); b.header.dwBufferLength = 640;
                if (waveOutPrepareHeader(output, &b.header, sizeof(WAVEHDR))) { Stop(); Error("Playback buffer error"); retryAt = GetTickCount64() + 3000; return; }
            }
        }
        playbackActive = output != nullptr;
        if ((microphoneMuted || peerMuted) && !test) {
            captureActive = false;
            microphoneLevel = 0;
            if (input) { // Reset discards captured speech immediately on mute.
                waveInReset(input);
                for (auto& b : capture) waveInUnprepareHeader(input, &b.header, sizeof(WAVEHDR));
                waveInClose(input); input = nullptr;
            }
            return;
        }
        if (!input) {
            captureIndex = 0;
            if (waveInOpen(&input, device, &format, 0, 0, CALLBACK_NULL)) {
                input = nullptr; Error("Cannot open microphone (check device and Windows permissions)"); retryAt = GetTickCount64() + 3000; return;
            }
            for (auto& b : capture) {
                b.header = {}; b.header.lpData = reinterpret_cast<char*>(b.samples.data()); b.header.dwBufferLength = 640;
                if (waveInPrepareHeader(input, &b.header, sizeof(WAVEHDR)) || waveInAddBuffer(input, &b.header, sizeof(WAVEHDR))) {
                    Stop(); Error("Microphone buffer error"); retryAt = GetTickCount64() + 3000; return;
                }
            }
            if (waveInStart(input)) { Stop(); Error("Cannot start microphone"); retryAt = GetTickCount64() + 3000; return; }
            Error("");
        }
        captureActive = input != nullptr;
        playbackActive = output != nullptr;
    }
    void SetReceive(int volume, bool muted, uint64_t peer = 0) {
        receivePeer = peer;
        if (receiveVolume != volume || receiveMuted != muted) {
            if (output && !microphoneTest) waveOutReset(output);
            receiveVolume = volume; receiveMuted = muted;
        }
    }
    void FlushPlayback() {
        if (output && !microphoneTest) waveOutReset(output);
    }
    template<class Send> void Capture(Send send) {
        const bool test = microphoneTest.load();
        if (!input || (!test && (microphoneMuted || !voiceEnabled))) return;
        // Driver completes these cyclic buffers in submission order.
        for (size_t count = 0; count < capture.size(); ++count) {
            auto& b = capture[captureIndex];
            if (!(b.header.dwFlags & WHDR_DONE)) break;
            if (b.header.dwBytesRecorded == 640) {
                std::array<short, 320> amplified{}, processed{};
                const int gain = microphoneGain.load();
                bool transmitting = true;
                if (pttEnabled.load() && !test) { // push-to-talk: only while Tekken is the active window, plus a short release tail
                    const int key = microphoneHotkey.load();
                    DWORD process = 0;
                    GetWindowThreadProcessId(GetForegroundWindow(), &process);
                    const ULONGLONG tick = GetTickCount64();
                    if (key > 0 && process == GetCurrentProcessId() && hk::Held(key)) pttUntil = tick + static_cast<ULONGLONG>(std::clamp(pttHoldMs.load(), 0, 1000));
                    transmitting = tick <= pttUntil;
                }
                if (transmitting) voiceFx.Process(b.samples.data(), processed.data(), processed.size(), CurrentFxParams());
                if (micLimiter.load()) {
                    for (size_t i = 0; i < amplified.size(); ++i) {
                        const float v = fx::SoftLimit(processed[i] / 32768.0f * std::clamp(gain, 0, 400) / 100.0f);
                        amplified[i] = static_cast<short>(std::clamp(static_cast<int>(std::lrintf(v * 32768.0f)), -32768, 32767));
                    }
                } else {
                    for (size_t i = 0; i < amplified.size(); ++i) amplified[i] = ApplyMicrophoneGain(processed[i], gain);
                }
                {   // optional outgoing tone + loud-noise suppressor (both off by default: bit-exact pass-through)
                    const int tone = std::clamp(micTone.load(), 0, fx::kMicToneLevels - 1);
                    const int guard = std::clamp(micLoudGuard.load(), 0, fx::kLoudGuardLevels - 1);
                    if (tone != micToneCached) {
                        micToneCached = tone; micFilterA.Reset(); micFilterB.Reset();
                        switch (tone) {
                        case 1: micFilterA.HighShelf(3500.0f, 4.0f); micFilterB.LowShelf(200.0f, -3.0f); break;
                        case 2: micFilterA.LowShelf(200.0f, 4.0f); micFilterB.HighShelf(3500.0f, -3.0f); break;
                        case 3: micFilterA.HighPass(150.0f, 0.707f); micFilterB.Peaking(1000.0f, 1.0f, 0.0f); break;
                        default: break;
                        }
                    }
                    if (tone > 0 || guard > 0) for (auto& s : amplified) {
                        float f = s / 32768.0f;
                        if (tone > 0) f = micFilterB.Process(micFilterA.Process(f));
                        f = fx::LoudGuard(f, guard);
                        s = static_cast<short>(std::clamp(static_cast<int>(std::lrintf(f * 32768.0f)), -32768, 32767));
                    }
                }
                const float level = PcmLevel(reinterpret_cast<const uint8_t*>(amplified.data()));
                if (level >= 0.97f) microphoneClipAt = GetTickCount64(); // reached (or hit) full scale
                microphoneLevel = level;
                microphoneLevelAt = GetTickCount64();
                if (level > .025f) localSpokeAt = GetTickCount64();
                if (test) { Play(reinterpret_cast<const uint8_t*>(amplified.data()), true); ++monitorPlays; }
                else send(amplified.data());
            }
            b.header.dwBytesRecorded = 0;
            waveInAddBuffer(input, &b.header, sizeof(WAVEHDR));
            captureIndex = (captureIndex + 1) % capture.size();
        }
    }
    // oneToOne=false (lounge mix): the opponent-only settings below do not apply to a mix of several players.
    void Play(const uint8_t* pcm, bool monitor = false, bool autoGain = false, bool oneToOne = true) {
        if (!output || (!monitor && (!voiceEnabled || receiveMuted || microphoneTest))) return;
        std::array<short, 320> leveled;
        if (autoGain && !monitor) { // 1v1 voice: per-opponent auto gain before the volume slider
            memcpy(leveled.data(), pcm, sizeof(short) * leveled.size());
            receiveGain.ProcessPcm16(leveled.data(), leveled.size(), micOpponentAutoGain.load());
            pcm = reinterpret_cast<const uint8_t*>(leveled.data());
        }
        bool customApplied = false;
        if (!monitor && oneToOne && receivePeer && peerFx.Any()) { // custom listening for this opponent REPLACES the opponent settings
            const auto custom = peerFx.Get(receivePeer);
            if (custom.on) {
                customApplied = true;
                const auto params = custom.ToParams();
                if (!fx::Chain::IsNeutral(params)) {
                    if (pcm != reinterpret_cast<const uint8_t*>(leveled.data())) memcpy(leveled.data(), pcm, sizeof(short) * leveled.size());
                    peerChain.Process(leveled.data(), leveled.data(), leveled.size(), params);
                    pcm = reinterpret_cast<const uint8_t*>(leveled.data());
                }
            }
        }
        if (!monitor && oneToOne && !customApplied) { // opponent-only shaping (off by default: bit-exact pass-through) of incoming voices (off by default: bit-exact pass-through)
            const auto rp = CurrentRxFxParams();
            if (!fx::Chain::IsNeutral(rp)) {
                if (pcm != reinterpret_cast<const uint8_t*>(leveled.data())) memcpy(leveled.data(), pcm, sizeof(short) * leveled.size());
                rxChain.Process(leveled.data(), leveled.data(), leveled.size(), rp);
                pcm = reinterpret_cast<const uint8_t*>(leveled.data());
            }
        }
        const int eqMode = monitor ? 0 : std::clamp(rxEq.load(), 0, fx::kRxEqLevels - 1);
        const bool limit = !monitor && rxLimiter.load();
        if (eqMode != rxEqCached) {
            rxEqCached = eqMode; rxFilterA.Reset(); rxFilterB.Reset();
            switch (eqMode) {
            case 1: rxFilterA.HighShelf(3500.0f, 4.0f); rxFilterB.LowShelf(200.0f, -3.0f); break;
            case 2: rxFilterA.LowShelf(200.0f, 4.0f); rxFilterB.HighShelf(3500.0f, -3.0f); break;
            case 3: rxFilterA.HighPass(150.0f, 0.707f); rxFilterB.Peaking(1000.0f, 1.0f, 0.0f); break;
            default: break;
            }
        }
        for (auto& b : playback) if (!(b.header.dwFlags & WHDR_INQUEUE)) {
            const int volume = monitor ? 100 : std::clamp(receiveVolume, 0, 400);
            for (size_t i = 0; i < b.samples.size(); ++i) {
                short sample; memcpy(&sample, pcm + i * 2, 2);
                int v = std::clamp(int(sample) * volume / 100, -32768, 32767);
                if (eqMode > 0 || limit) {
                    float f = v / 32768.0f;
                    if (eqMode > 0) f = rxFilterB.Process(rxFilterA.Process(f));
                    if (limit) f = fx::SoftLimit(f);
                    v = std::clamp(static_cast<int>(std::lrintf(f * 32768.0f)), -32768, 32767);
                }
                b.samples[i] = static_cast<short>(v);
            }
            waveOutWrite(output, &b.header, sizeof(WAVEHDR));
            return; // Drop excess packets instead of accumulating latency.
        }
    }
    void PlayMixed(const uint8_t* pcm) {
        if (!output || microphoneTest || !voiceEnabled) return;
        // Keep two blocks of scheduling headroom. A single 20 ms buffer underruns
        // with Windows' ~15.6 ms polling granularity even on a lossless network.
        const bool queued = std::any_of(playback.begin(), playback.end(),
            [](const auto& b) { return (b.header.dwFlags & WHDR_INQUEUE) != 0; });
        if (!queued) {
            std::array<uint8_t, 640> silence{};
            Play(silence.data(), false, false, false); Play(silence.data(), false, false, false);
        }
        Play(pcm, false, false, false);
    }
};
}
