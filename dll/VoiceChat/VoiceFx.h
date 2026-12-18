#pragma once
// Microphone effects chain (header only, no Windows dependencies).
// Input/output: 16 kHz mono PCM16 in 20 ms (320 sample) blocks.
// Order: noise reduction -> 3-band EQ -> pitch shift -> voice effect.
// Microphone gain is applied by the caller afterwards.
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstdint>
#include <cstring>
#include <vector>

namespace VoiceChat::fx {

constexpr float kRate = 16000.0f;
constexpr float kPi = 3.14159265358979f;

// ---------------------------------------------------------------- settings
enum Effect { EffNone = 0, EffEcho, EffHall, EffCave, EffRobot, EffRadio, EffMegaphone, EffAlien, EffUnderwater, EffChorus, EffDistortion, EffWhisper, EffBitcrusher, EffTremolo, EffVibrato, EffDalek, EffCount };

struct Params {
    int pitch = 0;        // -100..+100 (+-100 = +-1 octave)
    int eqLow = 0;        // -12..+12 dB
    int eqMid = 0;
    int eqHigh = 0;
    int noise = 0;        // 0 off, 1 low, 2 medium, 3 high, 4 maximum
    int effect = EffNone; // Effect
    int mix = 100;        // effect amount 0..100 %
    int agc = 0;          // auto gain preset, 0 = off (see kAutoGain)
    int gate = 0;         // noise gate 0 off .. 3 strong (see kGateNames)
    int lowCut = 0;       // low-cut filter 0 off, 1 80 Hz, 2 120 Hz, 3 180 Hz
};
inline const char* kGateNames[] = {"Off", "Light (quiet rooms)", "Medium (typical)", "Strong (noisy rooms)"};
constexpr int kGateLevels = 4;
inline const char* kLowCutNames[] = {"Off", "80 Hz (rumble)", "120 Hz (fans / desk thumps)", "180 Hz (strong)"};
constexpr int kLowCutLevels = 4;
inline const char* kRxEqNames[] = {"Off", "Clearer voices", "Warmer voices", "Bass cut (thin / tinny)"};
constexpr int kRxEqLevels = 4;
inline const char* kMicToneNames[] = {"Off", "Clearer voice", "Warmer voice", "Bass cut (thin / tinny)"};
constexpr int kMicToneLevels = 4;
inline const char* kLoudGuardNames[] = {"Off", "Gentle", "Strong"};
constexpr int kLoudGuardLevels = 3;
// Outgoing loud-noise suppressor: transparent below the threshold, smoothly rounds anything louder (shouts, desk bangs, mic pops).
// Per-sample, no look-ahead, so it adds no delay.
inline float LoudGuard(float x, int level) {
    if (level <= 0) return x;
    const float t = level == 1 ? 0.55f : 0.32f, a = std::fabs(x);
    if (a <= t) return x;
    const float y = t + (0.9f - t) * std::tanh((a - t) / (0.9f - t));
    return x < 0 ? -y : y;
}
// Soft limiter: transparent below 0.85 of full scale, smoothly rounds peaks above it (no hard clipping).
inline float SoftLimit(float x) {
    const float a = std::fabs(x);
    if (a <= 0.85f) return x;
    const float y = 0.85f + 0.15f * std::tanh((a - 0.85f) / 0.15f);
    return x < 0 ? -y : y;
}

struct AutoGainPreset { const char* name; const char* hint; float target; float maxGainDb; };
inline constexpr AutoGainPreset kAutoGain[] = {
    {"Off", "Auto gain is off. Your microphone volume only follows the Microphone gain slider.", 0.0f, 0.0f},
    {"Light (slightly quiet mic)", "Raises a slightly quiet microphone by up to +9 dB toward a comfortable speaking level.", 0.06f, 9.0f},
    {"Medium (quiet mic)", "For quiet microphones: raises your voice by up to +18 dB automatically.", 0.08f, 18.0f},
    {"Strong (very quiet mic)", "For very quiet microphones: raises your voice by up to +27 dB automatically.", 0.10f, 27.0f},
    {"Maximum (extremely quiet mic)", "For extremely quiet microphones or speaking far from the mic: up to +36 dB. Can lift background noise, so combine with Noise reduction.", 0.12f, 36.0f},
};
constexpr int kAutoGainLevels = static_cast<int>(sizeof(kAutoGain) / sizeof(kAutoGain[0]));

struct Preset { const char* name; int pitch, low, mid, high, effect, mix; };

inline constexpr Preset kPresets[] = {
    {"Clean (no effect)",        0,   0,  0,  0, EffNone,       0},
    {"Studio Voice",             0,   3,  2,  3, EffNone,       0},
    {"Room Echo",                0,   0,  0,  0, EffEcho,      35},
    {"Big Hall",                 0,   0,  0,  0, EffHall,      40},
    {"Dark Cave",              -10,   2,  0, -2, EffCave,      55},
    {"Radio Comms",              0,  -6,  4,  2, EffRadio,    100},
    {"Old Telephone",            0, -12,  6, -4, EffRadio,    100},
    {"Megaphone",                0,  -4,  4,  4, EffMegaphone, 100},
    {"Boss Deep Voice",        -45,   6, -2, -3, EffNone,       0},
    {"Demon Lord",             -70,   8, -3, -6, EffHall,      25},
    {"Giant",                  -90,  10, -4, -8, EffEcho,      20},
    {"Robot",                    0,   0,  3,  3, EffRobot,     80},
    {"Alien Visitor",           35,  -2,  2,  4, EffAlien,     70},
    {"Funny Chipmunk",          70,  -6,  2,  4, EffNone,       0},
    {"Helium Squeak",          100,  -8,  0,  6, EffNone,       0},
    {"Cartoon Mouse",           55,  -4,  3,  5, EffChorus,    25},
    {"Underwater",             -10,   4, -3, -9, EffUnderwater,100},
    {"Twin Voices",              0,   0,  0,  0, EffChorus,    60},
    {"Whisper",                  0,  -6,  0,  6, EffWhisper,  100},
    {"Gremlin",                 40,  -3,  3,  3, EffDistortion,55},
    {"Podcast Host",             0,   4,  2,  2, EffNone,       0},
    {"Radio DJ",               -12,   5,  1,  3, EffRadio,     35},
    {"Anime Cute",              40,  -4,  1,  5, EffNone,       0},
    {"Kid",                     60,  -5,  2,  3, EffNone,       0},
    {"Old Man",                -25,   2, -1, -4, EffVibrato,   35},
    {"Drunk Warble",           -10,   0,  0, -2, EffVibrato,   90},
    {"8-Bit Retro",              0,  -4,  3,  0, EffBitcrusher,80},
    {"Ghost Tremolo",          -20,   3, -3, -3, EffTremolo,   80},
    {"Dalek",                  -15,   0,  3,  2, EffDalek,     90},
    {"Monster",                -80,  10, -3, -8, EffDalek,     35},
    {"Warbling Robot Choir",    20,   0,  2,  4, EffChorus,    90},
    {"Haunted Cave",           -35,   4, -3, -6, EffCave,      85},
};
constexpr int kPresetCount = static_cast<int>(sizeof(kPresets) / sizeof(kPresets[0]));

inline const char* kNoiseNames[] = {"Off", "Low", "Medium", "High", "Maximum"};
constexpr int kNoiseLevels = 5;

// ------------------------------------------------------------------ biquad
struct Biquad {
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    float Process(float x) {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
    void Reset() { z1 = z2 = 0; }
    void Set(float nb0, float nb1, float nb2, float a0, float na1, float na2) {
        b0 = nb0 / a0; b1 = nb1 / a0; b2 = nb2 / a0; a1 = na1 / a0; a2 = na2 / a0;
    }
    void Peaking(float f0, float q, float dB) {
        const float A = std::pow(10.0f, dB / 40.0f), w = 2 * kPi * f0 / kRate, c = std::cos(w), al = std::sin(w) / (2 * q);
        Set(1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A);
    }
    void LowShelf(float f0, float dB) {
        const float A = std::pow(10.0f, dB / 40.0f), w = 2 * kPi * f0 / kRate, c = std::cos(w), s = std::sin(w);
        const float al = s / 2 * std::sqrt(2.0f), t = 2 * std::sqrt(A) * al;
        Set(A * ((A + 1) - (A - 1) * c + t), 2 * A * ((A - 1) - (A + 1) * c), A * ((A + 1) - (A - 1) * c - t),
            (A + 1) + (A - 1) * c + t, -2 * ((A - 1) + (A + 1) * c), (A + 1) + (A - 1) * c - t);
    }
    void HighShelf(float f0, float dB) {
        const float A = std::pow(10.0f, dB / 40.0f), w = 2 * kPi * f0 / kRate, c = std::cos(w), s = std::sin(w);
        const float al = s / 2 * std::sqrt(2.0f), t = 2 * std::sqrt(A) * al;
        Set(A * ((A + 1) + (A - 1) * c + t), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - t),
            (A + 1) - (A - 1) * c + t, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - t);
    }
    void LowPass(float f0, float q) {
        const float w = 2 * kPi * f0 / kRate, c = std::cos(w), al = std::sin(w) / (2 * q);
        Set((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + al, -2 * c, 1 - al);
    }
    void HighPass(float f0, float q) {
        const float w = 2 * kPi * f0 / kRate, c = std::cos(w), al = std::sin(w) / (2 * q);
        Set((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al);
    }
};

// ----------------------------------------------------------- noise reducer
// Spectral noise suppression: 256-point FFT, 50% overlap (sqrt-Hann), per-bin
// noise floor tracking and smoothed Wiener-style gain. Latency: 128 samples (8 ms).
class NoiseReducer {
    static constexpr int N = 256, H = N / 2, B = N / 2 + 1;
    std::array<float, N> window{}, frame{}, overlap{};
    std::array<float, B> noise{}, smooth{}, gain{};
    std::vector<float> fifo;
    size_t fifoRead = 0;
    int filled = 0, learn = 0;
    float ring[N] = {};
    int ringPos = 0;
    bool active = false;
    static void Fft(std::complex<float>* a, bool inverse) {
        for (int i = 1, j = 0; i < N; ++i) {
            int bit = N >> 1;
            for (; j & bit; bit >>= 1) j ^= bit;
            j ^= bit;
            if (i < j) std::swap(a[i], a[j]);
        }
        for (int len = 2; len <= N; len <<= 1) {
            const float ang = 2 * kPi / len * (inverse ? 1 : -1);
            const std::complex<float> wl(std::cos(ang), std::sin(ang));
            for (int i = 0; i < N; i += len) {
                std::complex<float> w(1, 0);
                for (int k = 0; k < len / 2; ++k) {
                    const auto u = a[i + k], v = a[i + k + len / 2] * w;
                    a[i + k] = u + v; a[i + k + len / 2] = u - v; w *= wl;
                }
            }
        }
        if (inverse) for (int i = 0; i < N; ++i) a[i] /= static_cast<float>(N);
    }
    void Hop(int level) {
        static const float alphaTable[kNoiseLevels] = {0.0f, 1.6f, 2.2f, 3.0f, 4.0f};
        static const float floorTable[kNoiseLevels] = {1.0f, 0.35f, 0.20f, 0.10f, 0.045f};
        const float alpha = alphaTable[level], gmin = floorTable[level];
        std::complex<float> spec[N];
        for (int i = 0; i < N; ++i) spec[i] = ring[(ringPos + i) % N] * window[i];
        Fft(spec, false);
        for (int k = 0; k < B; ++k) {
            const float p = std::norm(spec[k]) + 1e-3f;
            smooth[k] = learn < 2 ? p : 0.6f * smooth[k] + 0.4f * p;
            if (learn < 12) { noise[k] = learn == 0 ? p : 0.8f * noise[k] + 0.2f * p; }
            else if (smooth[k] < noise[k]) noise[k] = 0.7f * noise[k] + 0.3f * smooth[k];
            else noise[k] = std::min(noise[k] * 1.0012f, smooth[k]);
        }
        if (learn < 12) ++learn;
        std::array<float, B> raw{};
        for (int k = 0; k < B; ++k)
            raw[k] = std::clamp(1.0f - alpha * noise[k] / std::max(smooth[k], 1e-3f), gmin, 1.0f);
        for (int k = 0; k < B; ++k) {
            const float neighbour = (raw[std::max(k - 1, 0)] + raw[k] * 2 + raw[std::min(k + 1, B - 1)]) * 0.25f;
            const float target = std::min(neighbour, raw[k] * 1.25f);
            gain[k] = target > gain[k] ? 0.55f * gain[k] + 0.45f * target : 0.85f * gain[k] + 0.15f * target;
        }
        for (int k = 0; k < B; ++k) spec[k] *= gain[k];
        for (int k = 1; k < N / 2; ++k) spec[N - k] = std::conj(spec[k]);
        spec[0] = spec[0].real(); spec[N / 2] = spec[N / 2].real();
        Fft(spec, true);
        for (int i = 0; i < N; ++i) frame[i] = spec[i].real() * window[i];
        for (int i = 0; i < H; ++i) fifo.push_back(overlap[i] + frame[i]);
        for (int i = 0; i < H; ++i) overlap[i] = frame[H + i];
    }
public:
    NoiseReducer() {
        for (int i = 0; i < N; ++i) window[i] = std::sin(kPi * (i + 0.5f) / N);
        Reset();
    }
    void Reset() {
        frame.fill(0); overlap.fill(0); noise.fill(0); smooth.fill(0); gain.fill(1.0f);
        std::fill(std::begin(ring), std::end(ring), 0.0f);
        fifo.assign(H, 0.0f); fifoRead = 0; filled = 0; learn = 0; ringPos = 0;
    }
    // In-place on n samples.
    void Process(float* x, size_t n, int level) {
        if (level <= 0) { if (active) { Reset(); active = false; } return; }
        active = true;
        level = std::min(level, kNoiseLevels - 1);
        for (size_t i = 0; i < n; ++i) {
            ring[ringPos] = x[i]; ringPos = (ringPos + 1) % N;
            if (++filled == H) { filled = 0; Hop(level); }
            x[i] = fifoRead < fifo.size() ? fifo[fifoRead++] : 0.0f;
        }
        if (fifoRead > 4096) { fifo.erase(fifo.begin(), fifo.begin() + static_cast<long>(fifoRead)); fifoRead = 0; }
    }
};

// ------------------------------------------------------------ pitch shifter
// Two crossfaded delay-line taps ("rotating tape head"). Works on blocks.
class PitchShifter {
    static constexpr int Size = 4096;
    static constexpr float Window = 640.0f; // 40 ms
    std::array<float, Size> buf{};
    int write = 0;
    float phase = 0;
    float Read(float delay) const {
        float pos = static_cast<float>(write) - delay;
        while (pos < 0) pos += Size;
        const int i0 = static_cast<int>(pos) % Size, i1 = (i0 + 1) % Size;
        const float f = pos - std::floor(pos);
        return buf[i0] * (1 - f) + buf[i1] * f;
    }
public:
    void Reset() { buf.fill(0); write = 0; phase = 0; }
    void Process(float* x, size_t n, int pitch) {
        const float ratio = std::pow(2.0f, pitch / 100.0f);
        const bool bypass = pitch == 0;
        const float step = (1.0f - ratio) / Window;
        for (size_t i = 0; i < n; ++i) {
            buf[write] = x[i];
            if (!bypass) {
                const float p2 = phase + 0.5f - std::floor(phase + 0.5f);
                const float w1 = 0.5f - 0.5f * std::cos(2 * kPi * phase), w2 = 1.0f - w1;
                x[i] = w1 * Read(phase * Window + 2) + w2 * Read(p2 * Window + 2);
                phase += step;
                phase -= std::floor(phase);
            }
            write = (write + 1) % Size;
        }
    }
};

// -------------------------------------------------------------------- reverb
class Reverb {
    struct Comb { std::vector<float> d; size_t i = 0; float lp = 0; float Process(float x, float fb, float damp) {
        const float y = d[i]; lp = y * (1 - damp) + lp * damp; d[i] = x + lp * fb; i = (i + 1) % d.size(); return y; } };
    struct Allpass { std::vector<float> d; size_t i = 0; float Process(float x) {
        const float b = d[i]; const float y = -x + b; d[i] = x + b * 0.5f; i = (i + 1) % d.size(); return y; } };
    std::array<Comb, 4> combs; std::array<Allpass, 2> aps;
public:
    Reverb() {
        const size_t c[4] = {405, 431, 463, 492}, a[2] = {82, 202};
        for (int k = 0; k < 4; ++k) combs[k].d.assign(c[k], 0.0f);
        for (int k = 0; k < 2; ++k) aps[k].d.assign(a[k], 0.0f);
    }
    void Reset() { for (auto& c : combs) { std::fill(c.d.begin(), c.d.end(), 0.0f); c.lp = 0; } for (auto& a : aps) std::fill(a.d.begin(), a.d.end(), 0.0f); }
    float Process(float x, float feedback) {
        float s = 0;
        for (auto& c : combs) s += c.Process(x * 0.25f, feedback, 0.3f);
        for (auto& a : aps) s = a.Process(s);
        return s;
    }
};

// ---------------------------------------------------------------- auto gain
// Slow level follower: raises quiet speech toward a target level, never boosts
// silence/background (gate), and never lets the peak pass full scale.
class AutoGain {
    float gain = 1.0f;
public:
    void Reset() { gain = 1.0f; }
    // Convenience for PCM16 blocks (received voice).
    void ProcessPcm16(int16_t* pcm, size_t n, int level) {
        if (level <= 0) { gain = 1.0f; return; }
        std::vector<float> x(n);
        for (size_t i = 0; i < n; ++i) x[i] = pcm[i] / 32768.0f;
        Process(x.data(), n, level);
        for (size_t i = 0; i < n; ++i)
            pcm[i] = static_cast<int16_t>(std::clamp(static_cast<int>(std::lrintf(x[i] * 32768.0f)), -32768, 32767));
    }
    void Process(float* x, size_t n, int level) {
        if (level <= 0) { gain = 1.0f; return; }
        level = std::min(level, kAutoGainLevels - 1);
        const auto& pr = kAutoGain[level];
        double sum = 0; float peak = 0;
        for (size_t i = 0; i < n; ++i) { sum += double(x[i]) * x[i]; peak = std::max(peak, std::fabs(x[i])); }
        const float rms = n ? static_cast<float>(std::sqrt(sum / n)) : 0.0f;
        const float maxGain = std::pow(10.0f, pr.maxGainDb / 20.0f);
        if (rms > 0.004f) { // speech present (about -48 dBFS)
            const float desired = std::clamp(pr.target / rms, 1.0f, maxGain);
            // Slow rise (about 0.5 s), faster fall.
            gain += (desired - gain) * (desired > gain ? 0.04f : 0.25f);
        }
        float applied = gain;
        if (peak * applied > 0.92f) applied = 0.92f / std::max(peak, 1e-6f); // peak guard
        for (size_t i = 0; i < n; ++i) x[i] *= applied;
        if (applied < gain) gain = std::max(1.0f, applied);
    }
};

// --------------------------------------------------------------------- chain
class Chain {
    AutoGain autoGain;
    NoiseReducer noise;
    PitchShifter pitch;
    Biquad low, mid, high, band1, band2, tone, lowCutFilter;
    int cachedLowCut = -1;
    float gateEnv = 0, gateGain = 1; int gateHang = 0;
    float crushHold = 0; int crushCount = 0;
    Reverb reverb;
    std::vector<float> delay = std::vector<float>(8192, 0.0f);
    int delayPos = 0;
    float lfo = 0, lfo2 = 0, env = 0, ringPhase = 0;
    uint32_t rng = 12345;
    int cachedLow = 99, cachedMid = 99, cachedHigh = 99, cachedEffect = -1;
    float DelayRead(float samples) const {
        float pos = static_cast<float>(delayPos) - samples;
        const int size = static_cast<int>(delay.size());
        while (pos < 0) pos += size;
        const int i0 = static_cast<int>(pos) % size, i1 = (i0 + 1) % size;
        const float f = pos - std::floor(pos);
        return delay[i0] * (1 - f) + delay[i1] * f;
    }
    float Noise() { rng = rng * 1664525u + 1013904223u; return (static_cast<int32_t>(rng) >> 8) / 8388608.0f; }
    void UpdateCoefficients(const Params& p) {
        if (p.eqLow != cachedLow) { low.LowShelf(200.0f, static_cast<float>(p.eqLow)); cachedLow = p.eqLow; }
        if (p.eqMid != cachedMid) { mid.Peaking(1000.0f, 0.9f, static_cast<float>(p.eqMid)); cachedMid = p.eqMid; }
        if (p.eqHigh != cachedHigh) { high.HighShelf(3500.0f, static_cast<float>(p.eqHigh)); cachedHigh = p.eqHigh; }
        if (p.lowCut != cachedLowCut) {
            cachedLowCut = p.lowCut;
            static constexpr float kCut[] = {0.0f, 80.0f, 120.0f, 180.0f};
            if (p.lowCut > 0) lowCutFilter.HighPass(kCut[p.lowCut], 0.707f);
            lowCutFilter.Reset();
        }
        if (p.effect != cachedEffect) {
            cachedEffect = p.effect;
            reverb.Reset(); std::fill(delay.begin(), delay.end(), 0.0f);
            switch (p.effect) {
            case EffRadio:     band1.HighPass(400.0f, 0.8f);  band2.LowPass(3000.0f, 0.8f); break;
            case EffMegaphone: band1.HighPass(600.0f, 0.9f);  band2.LowPass(3500.0f, 0.9f); break;
            case EffUnderwater: band1.LowPass(900.0f, 0.8f);  band2.LowPass(1200.0f, 0.7f); break;
            case EffWhisper:   band1.HighPass(1500.0f, 0.7f); break;
            default: break;
            }
            band1.Reset(); band2.Reset(); tone.Reset();
        }
    }
    float ApplyEffect(float x, const Params& p) {
        const float wet = std::clamp(p.mix, 0, 100) / 100.0f;
        float y = x;
        switch (p.effect) {
        case EffEcho: case EffCave: {
            const float time = p.effect == EffEcho ? 1920.0f : 4000.0f, fb = p.effect == EffEcho ? 0.35f : 0.5f;
            const float echo = DelayRead(time);
            delay[delayPos] = x + echo * fb;
            y = x + echo * wet;
            if (p.effect == EffCave) y += reverb.Process(x, 0.86f) * wet * 0.7f;
            break;
        }
        case EffHall:
            y = x + reverb.Process(x, 0.86f) * wet * 1.2f;
            break;
        case EffRobot: {
            ringPhase += 2 * kPi * 55.0f / kRate; if (ringPhase > 2 * kPi) ringPhase -= 2 * kPi;
            delay[delayPos] = x;
            const float comb = DelayRead(48.0f);
            y = x * (1 - wet) + (x * std::sin(ringPhase) * 1.4f + comb * 0.35f) * wet;
            break;
        }
        case EffRadio: case EffMegaphone: {
            const float drive = p.effect == EffRadio ? 2.2f : 4.0f;
            const float f = band2.Process(band1.Process(x));
            y = x * (1 - wet) + std::tanh(f * drive) / std::tanh(drive) * wet * 0.6f;
            break;
        }
        case EffAlien: {
            lfo += 2 * kPi * 6.0f / kRate; if (lfo > 2 * kPi) lfo -= 2 * kPi;
            delay[delayPos] = x;
            const float v = DelayRead(40.0f + 22.0f * std::sin(lfo));
            ringPhase += 2 * kPi * 180.0f / kRate; if (ringPhase > 2 * kPi) ringPhase -= 2 * kPi;
            const float modded = v * (0.6f + 0.4f * std::sin(ringPhase));
            y = x * (1 - wet) + modded * wet;
            break;
        }
        case EffUnderwater: {
            lfo += 2 * kPi * 3.5f / kRate; if (lfo > 2 * kPi) lfo -= 2 * kPi;
            delay[delayPos] = x;
            const float v = DelayRead(50.0f + 30.0f * std::sin(lfo));
            y = x * (1 - wet) + band2.Process(band1.Process(v)) * wet;
            break;
        }
        case EffChorus: {
            lfo += 2 * kPi * 0.8f / kRate; if (lfo > 2 * kPi) lfo -= 2 * kPi;
            lfo2 += 2 * kPi * 1.3f / kRate; if (lfo2 > 2 * kPi) lfo2 -= 2 * kPi;
            delay[delayPos] = x;
            const float v1 = DelayRead(320.0f + 80.0f * std::sin(lfo)), v2 = DelayRead(220.0f + 60.0f * std::sin(lfo2));
            y = x + (v1 + v2) * 0.6f * wet;
            y *= 0.8f;
            break;
        }
        case EffDistortion: {
            const float drive = 1.0f + 7.0f * wet;
            y = std::tanh(x * drive) / std::tanh(drive) * (0.25f + 0.1f * (1 - wet));
            break;
        }
        case EffBitcrusher: {
            // Sample-and-hold decimation (16 kHz -> 4 kHz steps) + 6-bit quantisation.
            if (crushCount++ % 4 == 0) crushHold = std::round(x * 32.0f) / 32.0f;
            y = x * (1 - wet) + crushHold * wet * 0.9f;
            break;
        }
        case EffTremolo: {
            lfo += 2 * kPi * 7.0f / kRate; if (lfo > 2 * kPi) lfo -= 2 * kPi;
            y = x * (1 - wet + wet * (0.55f + 0.45f * std::sin(lfo)));
            break;
        }
        case EffVibrato: {
            lfo += 2 * kPi * 5.5f / kRate; if (lfo > 2 * kPi) lfo -= 2 * kPi;
            delay[delayPos] = x;
            const float v = DelayRead(60.0f + 14.0f * wet * std::sin(lfo)); // fixed 60-sample (3.75 ms) centre delay
            y = x * (1 - wet) + v * wet;
            break;
        }
        case EffDalek: {
            ringPhase += 2 * kPi * 32.0f / kRate; if (ringPhase > 2 * kPi) ringPhase -= 2 * kPi;
            y = x * (1 - wet) + x * std::sin(ringPhase) * 1.6f * wet;
            break;
        }
        case EffWhisper: {
            env = std::max(std::fabs(x), env * 0.995f);
            const float hushed = band1.Process(Noise()) * env * 1.2f;
            y = x * (1 - wet) + hushed * wet;
            break;
        }
        default: break;
        }
        delayPos = (delayPos + 1) % static_cast<int>(delay.size());
        return y;
    }
public:
    static bool IsNeutral(const Params& p) {
        return p.agc == 0 && p.pitch == 0 && p.eqLow == 0 && p.eqMid == 0 && p.eqHigh == 0 && p.noise == 0 && p.effect == EffNone && p.gate == 0 && p.lowCut == 0;
    }
    void Reset() { autoGain.Reset(); noise.Reset(); pitch.Reset(); reverb.Reset(); std::fill(delay.begin(), delay.end(), 0.0f); low.Reset(); mid.Reset(); high.Reset(); band1.Reset(); band2.Reset(); }
    // 'in' and 'out' may alias.
    void Process(const short* in, short* out, size_t n, Params p) {
        p.pitch = std::clamp(p.pitch, -100, 100);
        p.eqLow = std::clamp(p.eqLow, -12, 12); p.eqMid = std::clamp(p.eqMid, -12, 12); p.eqHigh = std::clamp(p.eqHigh, -12, 12);
        p.noise = std::clamp(p.noise, 0, kNoiseLevels - 1);
        p.agc = std::clamp(p.agc, 0, kAutoGainLevels - 1);
        p.gate = std::clamp(p.gate, 0, kGateLevels - 1); p.lowCut = std::clamp(p.lowCut, 0, kLowCutLevels - 1);
        p.effect = std::clamp(p.effect, 0, static_cast<int>(EffCount) - 1);
        if (IsNeutral(p)) { if (in != out) std::memcpy(out, in, n * sizeof(short)); noise.Process(nullptr, 0, 0); return; }
        UpdateCoefficients(p);
        std::vector<float> x(n);
        for (size_t i = 0; i < n; ++i) x[i] = in[i] / 32768.0f;
        if (p.lowCut) for (size_t i = 0; i < n; ++i) x[i] = lowCutFilter.Process(x[i]);
        noise.Process(x.data(), n, p.noise);
        if (p.gate) {
            // Noise gate: threshold per level, 150 ms hang, ~5 ms attack / ~40 ms release. Adds no delay.
            static constexpr float kThreshold[] = {0.0f, 0.0025f, 0.006f, 0.012f};
            const float thr = kThreshold[p.gate];
            for (size_t i = 0; i < n; ++i) {
                const float a = std::fabs(x[i]);
                gateEnv = a > gateEnv ? a : gateEnv * 0.9990f;
                if (gateEnv > thr) gateHang = 2400;
                else if (gateHang > 0) --gateHang;
                const float target = gateHang > 0 ? 1.0f : 0.0f;
                gateGain += (target - gateGain) * (target > gateGain ? 0.0125f : 0.0016f);
                x[i] *= gateGain;
            }
        }
        autoGain.Process(x.data(), n, p.agc);
        for (size_t i = 0; i < n; ++i) {
            float s = x[i];
            if (p.eqLow) s = low.Process(s);
            if (p.eqMid) s = mid.Process(s);
            if (p.eqHigh) s = high.Process(s);
            x[i] = s;
        }
        pitch.Process(x.data(), n, p.pitch);
        for (size_t i = 0; i < n; ++i) {
            const float s = p.effect == EffNone ? x[i] : ApplyEffect(x[i], p);
            out[i] = static_cast<short>(std::clamp(static_cast<int>(std::lrintf(s * 32768.0f)), -32768, 32767));
        }
    }
};

} // namespace VoiceChat::fx
