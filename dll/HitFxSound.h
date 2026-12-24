// HIT EFFECTS sounds (v0.68_251): ten short built-in sounds that the mod makes itself (nothing to install, nothing copyrighted) and the user's own
// WAV files (16-bit, up to 5 seconds and 2 MB). Included INSIDE namespace menu (after HitFxCore.h); the system headers (<mmsystem.h>) are included at the top of menu.cpp.
// A sound is handed to one small worker thread, so the game never waits for it (no lag). Only one sound plays at a time: the newest cuts off the older one
// (unless 'do not cut a sound that is still playing' is ticked). Nothing is sent to anyone.
namespace hfsnd {
inline bool FindData(const std::vector<uint8_t>& w, size_t& off, size_t& len) {
    if (w.size() < 44 || std::memcmp(w.data(), "RIFF", 4) != 0 || std::memcmp(w.data() + 8, "WAVE", 4) != 0) return false;
    size_t p = 12;
    while (p + 8 <= w.size()) {
        const uint32_t sz = *reinterpret_cast<const uint32_t*>(w.data() + p + 4);
        if (std::memcmp(w.data() + p, "data", 4) == 0) { off = p + 8; len = (std::min)(static_cast<size_t>(sz), w.size() - off); return true; }
        p += 8 + static_cast<size_t>(sz) + (sz & 1u);
    }
    return false;
}
// a mono 16-bit 22.05 kHz wave from a recipe: kind 0 sweep (f0 -> f1), 1 two tones, 2 noise burst, 3 square, 4 rising noise, 5 vibrato sweep
inline std::vector<uint8_t> Make(int id) {
    const int sr = 22050; struct Part { int kind; float ms, f0, f1, amp; float startMs; };
    std::vector<Part> parts;
    switch (id) {
    case 0: parts = {{0, 110, 700, 220, 0.8f, 0}}; break;                                   // pop
    case 1: parts = {{1, 380, 1320, 1980, 0.6f, 0}}; break;                                  // ding
    case 2: parts = {{0, 190, 110, 48, 0.95f, 0}}; break;                                    // thud
    case 3: parts = {{4, 260, 0, 0, 0.5f, 0}}; break;                                        // whoosh
    case 4: parts = {{0, 45, 988, 988, 0.6f, 0}, {1, 300, 1319, 1319, 0.6f, 45}}; break;     // coin
    case 5: parts = {{3, 200, 150, 150, 0.35f, 0}}; break;                                   // buzz
    case 6: parts = {{0, 110, 523, 523, 0.55f, 0}, {0, 110, 659, 659, 0.55f, 100}, {0, 220, 784, 784, 0.55f, 200}}; break;   // chime
    case 7: parts = {{0, 150, 1900, 300, 0.5f, 0}}; break;                                   // laser
    case 8: parts = {{5, 300, 230, 480, 0.7f, 0}}; break;                                    // boing
    default: parts = {{2, 70, 0, 0, 0.9f, 0}, {0, 60, 420, 200, 0.5f, 0}}; break;           // crack
    }
    float total = 0; for (const Part& p : parts) total = (std::max)(total, p.startMs + p.ms);
    const int n = static_cast<int>(total * sr / 1000.0f) + 1; std::vector<float> mix(static_cast<size_t>(n), 0.0f);
    uint32_t rng = 12345u;
    for (const Part& p : parts) {
        const int s0 = static_cast<int>(p.startMs * sr / 1000.0f), len = static_cast<int>(p.ms * sr / 1000.0f); float ph = 0, ph2 = 0, lp = 0;
        for (int i = 0; i < len && s0 + i < n; ++i) {
            const float t = static_cast<float>(i) / static_cast<float>(len);   // 0..1 through this part
            const float env = (std::min)(1.0f, static_cast<float>(i) / 60.0f) * std::exp(-3.2f * t);   // quick fade in, exponential fade out
            float v = 0;
            switch (p.kind) {
            case 0: { const float f = p.f0 + (p.f1 - p.f0) * t; ph += 6.2831853f * f / sr; v = std::sin(ph); break; }
            case 1: { ph += 6.2831853f * p.f0 / sr; ph2 += 6.2831853f * p.f1 / sr; v = 0.65f * std::sin(ph) + 0.35f * std::sin(ph2); break; }
            case 2: { rng = rng * 1664525u + 1013904223u; v = (static_cast<float>(rng >> 9) / 4194304.0f) - 1.0f; break; }
            case 3: { ph += 6.2831853f * p.f0 / sr; v = std::sin(ph) > 0 ? 1.0f : -1.0f; break; }
            case 4: { rng = rng * 1664525u + 1013904223u; const float nz = (static_cast<float>(rng >> 9) / 4194304.0f) - 1.0f; const float a = 0.05f + 0.6f * t; lp += a * (nz - lp); v = lp * 2.5f; break; }
            default: { const float f = p.f0 + (p.f1 - p.f0) * (t < 0.5f ? t * 2.0f : 2.0f - t * 2.0f) + 25.0f * std::sin(t * 60.0f); ph += 6.2831853f * f / sr; v = std::sin(ph); break; }
            }
            const float e2 = p.kind == 4 ? std::sin(3.14159265f * t) : env;
            mix[static_cast<size_t>(s0 + i)] += v * e2 * p.amp;
        }
    }
    std::vector<uint8_t> w(44 + static_cast<size_t>(n) * 2);
    const auto put32 = [&](size_t o, uint32_t v) { std::memcpy(&w[o], &v, 4); }; const auto put16 = [&](size_t o, uint16_t v) { std::memcpy(&w[o], &v, 2); };
    std::memcpy(&w[0], "RIFF", 4); put32(4, static_cast<uint32_t>(36 + n * 2)); std::memcpy(&w[8], "WAVEfmt ", 8); put32(16, 16); put16(20, 1); put16(22, 1); put32(24, sr); put32(28, sr * 2); put16(32, 2); put16(34, 16);
    std::memcpy(&w[36], "data", 4); put32(40, static_cast<uint32_t>(n * 2));
    for (int i = 0; i < n; ++i) { const float v = std::clamp(mix[static_cast<size_t>(i)] * 0.85f, -1.0f, 1.0f); const int16_t s = static_cast<int16_t>(v * 32000.0f); std::memcpy(&w[44 + static_cast<size_t>(i) * 2], &s, 2); }
    return w;
}
inline void Scale(std::vector<uint8_t>& w, float gain) {   // 16-bit samples only; up to 4x louder, loud peaks are cut at the limit instead of wrapping round
    if (gain > 0.999f && gain < 1.001f) return; size_t off = 0, len = 0; if (!FindData(w, off, len)) return;
    for (size_t i = 0; i + 1 < len; i += 2) { int16_t s; std::memcpy(&s, &w[off + i], 2); const float v = std::clamp(static_cast<float>(s) * gain, -32768.0f, 32767.0f); s = static_cast<int16_t>(v); std::memcpy(&w[off + i], &s, 2); }
}
inline bool Parse16(const std::vector<uint8_t>& w, std::string& why, int& ms) {   // is this a plain 16-bit PCM WAV of at most 5 seconds?
    if (w.size() < 44 || std::memcmp(w.data(), "RIFF", 4) != 0 || std::memcmp(w.data() + 8, "WAVE", 4) != 0) { why = "not a WAV file"; return false; }
    size_t p = 12; uint16_t tag = 0, bits = 0, ch = 0; uint32_t rate = 0; bool fmt = false;
    while (p + 8 <= w.size()) {
        const uint32_t sz = *reinterpret_cast<const uint32_t*>(w.data() + p + 4);
        if (std::memcmp(w.data() + p, "fmt ", 4) == 0 && p + 8 + 16 <= w.size()) { tag = *reinterpret_cast<const uint16_t*>(w.data() + p + 8); ch = *reinterpret_cast<const uint16_t*>(w.data() + p + 10); rate = *reinterpret_cast<const uint32_t*>(w.data() + p + 12); bits = *reinterpret_cast<const uint16_t*>(w.data() + p + 22); fmt = true; }
        p += 8 + static_cast<size_t>(sz) + (sz & 1u);
    }
    if (!fmt || tag != 1 || bits != 16 || ch < 1 || ch > 2 || rate < 8000) { why = "needs a 16-bit PCM WAV"; return false; }
    size_t off = 0, len = 0; if (!FindData(w, off, len) || len == 0) { why = "no sound data"; return false; }
    ms = static_cast<int>(static_cast<uint64_t>(len) * 1000ull / (static_cast<uint64_t>(rate) * ch * 2ull));
    if (ms > 5000) { why = "longer than 5 seconds"; return false; }
    return true;
}

// ---- the player (one worker thread; the game thread only queues). A sound can start after a delay (the user's "Delay" slider, 0 = at once): the worker waits, the game thread never does.
struct Item { std::chrono::steady_clock::time_point due; std::vector<uint8_t> wav; bool noCut = false; };
inline std::mutex qMx; inline std::condition_variable qCv; inline std::vector<Item> qItems; inline bool qStop = false, started = false;
inline std::vector<uint8_t> cache[hitfx::kBuiltinSnd];
inline void Worker() {
    static std::vector<uint8_t>* const bufs = new std::vector<uint8_t>[2];   // never freed on purpose: the thread may still run while the DLL unloads
    int cur = 0;
    for (;;) {
        Item it;
        {
            std::unique_lock<std::mutex> lk(qMx);
            for (;;) {
                if (qStop) return;
                if (qItems.empty()) { qCv.wait(lk); continue; }
                size_t best = 0; for (size_t i = 1; i < qItems.size(); ++i) if (qItems[i].due < qItems[best].due) best = i;
                if (qItems[best].due <= std::chrono::steady_clock::now()) { it = std::move(qItems[best]); qItems.erase(qItems.begin() + static_cast<std::ptrdiff_t>(best)); break; }
                qCv.wait_until(lk, qItems[best].due);
            }
        }
        cur ^= 1; bufs[cur] = std::move(it.wav);
        PlaySoundW(reinterpret_cast<LPCWSTR>(bufs[cur].data()), nullptr, SND_MEMORY | SND_ASYNC | SND_NODEFAULT | (it.noCut ? SND_NOSTOP : 0));
    }
}
inline void Queue(std::vector<uint8_t> w, bool preview = false) {
    if (w.empty()) return;
    if (!started) { started = true; std::thread(Worker).detach(); }
    Item it; it.wav = std::move(w); it.noCut = hitfx::cfg.sndNoCut; it.due = std::chrono::steady_clock::now() + std::chrono::milliseconds(preview ? 0 : std::clamp(hitfx::cfg.sndDelay, 0, 2000));
    { std::lock_guard<std::mutex> lk(qMx); if (qItems.size() >= 8) qItems.erase(qItems.begin()); qItems.push_back(std::move(it)); }
    qCv.notify_one();
}
inline std::vector<uint8_t> BuiltinWav(int id, float gain) {
    id = std::clamp(id, 0, hitfx::kBuiltinSnd - 1);
    { std::lock_guard<std::mutex> lk(qMx); if (cache[id].empty()) cache[id] = Make(id); }
    std::vector<uint8_t> w; { std::lock_guard<std::mutex> lk(qMx); w = cache[id]; }
    Scale(w, gain); return w;
}
inline void PlayPick(int pick, const std::string& name, int evVol) {   // pick: a built-in sound number, or hitfx::kCustom + the file name
    const float gain = hitfx::cfg.sndAll / 100.0f * evVol / 100.0f;
    if (pick == hitfx::kCustom) {
        std::vector<uint8_t> w; float fileGain = 1.0f;
        { std::lock_guard<std::mutex> lk(hitfx::dataMx); for (const auto& s : hitfx::snds) if (s.ok && s.name == name) { w = s.wav; fileGain = s.s.vol / 100.0f; break; } }
        if (w.empty()) return; Scale(w, gain * fileGain); Queue(std::move(w)); return;
    }
    Queue(BuiltinWav(pick, gain));
}
inline void PlayEvent(int tab, int ev) { tab = tab == 1 ? 1 : 0; ev = std::clamp(ev, 0, hitfx::kEv - 1); PlayPick(hitfx::cfg.sndPick[tab][ev], hitfx::cfg.sndName[tab][ev], hitfx::cfg.sndVol[tab][ev]); }
inline void Stop() { PlaySoundW(nullptr, nullptr, 0); }
}   // namespace hfsnd
static const bool hfsndInit = [] { hitfx::playSound = &hfsnd::PlayEvent; return true; }();
