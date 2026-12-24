#include "Engine/EngineCore.h"
#include "Engine/mods/StageProbe.h"
#include "Engine/mods/StageWatch.h"
#include "Engine/EngineInfo.h"

#include <atomic>
#include <chrono>
#include <cstring>
#include <mutex>
#include <thread>

#include "Engine/core/Diagnostics.h"
#include "Engine/core/Log.h"
#include "Engine/core/Memory.h"
#include "Engine/core/Paths.h"
#include "Engine/core/Yaml.h"
#include "Engine/game/Unreal.h"
#include "VoiceChat/LiveAddr.h"

namespace t8e {

// ---- the voice lounge reader needs the world, the game's name table and the lobby subsystem; found here in the RUNNING game, so a game update does not break them ----
static void LiveFindNamePool(const void* appendString)
{
    const auto* f = static_cast<const uint8_t*>(appendString);
    if (!f || !IsReadable(f, 0x80))
        return;
    for (int i = 0; i < 0x70; ++i) {
        if (f[i] == 0x4C && f[i + 1] == 0x8D && f[i + 2] == 0x05) {   // lea r8,[rip+disp]: the FNamePool
            int32_t d = 0;
            std::memcpy(&d, f + i + 3, 4);
            const uintptr_t pool = reinterpret_cast<uintptr_t>(f + i + 7) + d;
            // proof: block 0 exists and name 0 is "None" (header 4<<6, then the letters)
            uintptr_t block0 = 0;
            if (!IsReadable(reinterpret_cast<void*>(pool), 0x20))
                return;
            std::memcpy(&block0, reinterpret_cast<void*>(pool + 0x10), 8);
            if (block0 < 0x10000 || !IsReadable(reinterpret_cast<void*>(block0), 8))
                return;
            const uint8_t* e = reinterpret_cast<const uint8_t*>(block0);
            if (e[0] == 0x00 && e[1] == 0x01 && std::memcmp(e + 2, "None", 4) == 0) {
                VoiceChat::liveNamePool.store(pool);
                LOG_F(INFO, "Voice: name table found at %p", reinterpret_cast<void*>(pool));
            }
            return;
        }
    }
}

static void LiveLocateTick()   // game thread, about once a second
{
    static uint64_t next = 0, nextScan = 0;
    const uint64_t now = GetTickCount64();
    if (now < next)
        return;
    next = now + 1000;
    void* world = unreal::GetWorld();
    VoiceChat::liveWorld.store(reinterpret_cast<uintptr_t>(world));
    if (!world || !IsReadable(world, 0x1C0)) {
        VoiceChat::liveSubsystem.store(0);
        return;
    }
    if (!VoiceChat::liveWantSubsystem.exchange(false)) {   // the lounge reader is not asking: nothing to do
        return;
    }
    void* mode = unreal::Field<void*>(world, 0x150);
    if (!mode || !IsReadable(mode, 0x20) || unreal::GetName(unreal::Field<void*>(mode, 0x10)) != "BP_LobbyGameMode_Onl_C") {
        VoiceChat::liveSubsystem.store(0);
        return;
    }
    if (const uintptr_t cur = VoiceChat::liveSubsystem.load()) {   // still the right kind of object?
        if (IsReadable(reinterpret_cast<void*>(cur), 0x20) && unreal::GetName(unreal::Field<void*>(reinterpret_cast<void*>(cur), 0x10)) == "LobbyGameInstanceSubsystem")
            return;
        VoiceChat::liveSubsystem.store(0);
    }
    if (now < nextScan)
        return;
    nextScan = now + 5000;   // a full object pass: only once in a while, and only inside a lounge
    const auto objects = unreal::GetAllObjectsOfClass(unreal::FindClass("LobbyGameInstanceSubsystem", false));
    if (!objects.empty()) {
        VoiceChat::liveSubsystem.store(reinterpret_cast<uintptr_t>(objects.front()));
        LOG_F(INFO, "Voice: lobby subsystem found at %p", objects.front());
    }
}


static std::atomic<Mods*> g_mods { nullptr };
static std::shared_ptr<Mods> g_owner;
static std::vector<std::shared_ptr<Mod>> g_list;
static GameAddresses g_addresses;
static std::mutex g_statusMutex;
static std::string g_status = "Starting...";
static std::atomic<bool> g_failed { false };
static std::atomic<bool> g_stop { false };
static std::atomic<bool> g_started { false };
static std::atomic<int> g_pendingLoads { 0 };   // settings reloads waiting for the game thread: until they ran, the mods hold old values and must not be saved over the new ones
static std::thread g_thread;

static void SetStatus(const std::string& text, bool failed = false)
{
    {
        std::lock_guard lock(g_statusMutex);
        g_status = text;
    }
    g_failed = failed;
    LOG_F(INFO, "Engine: %s", text.c_str());
}

std::string StatusLine()
{
    std::lock_guard lock(g_statusMutex);
    return g_status;
}

bool Failed()
{
    return g_failed.load();
}

Mods* GetMods()
{
    return g_mods.load(std::memory_order_acquire);
}

static std::vector<std::pair<std::string, bool>> ReportOf(const GameAddresses& a)
{
    return { { "GEngine", a.GEngine.Resolved }, { "FPS variable", a.FPSVariable.Resolved }, { "GObjects", a.GObjects.Resolved },
             { "FName::AppendString", a.AppendString.Resolved }, { "Game mode tick", a.GameModeTick.Resolved },
             { "Tekken tick", a.TekkenTick.Resolved }, { "Fight start", a.FightStart.Resolved }, { "Players", a.Players.Resolved },
             { "Input lag getter", a.InputLagGetter.Resolved }, { "Projection matrix", a.CalculateProjectionMatrixGivenView.Resolved },
             { "Apply view mode", a.ApplyViewMode.Resolved }, { "Camera update", a.DoUpdateCamera.Resolved },
             { "Set actor transform", a.SetActorLocationAndRotation.Resolved },
             { "Animation processing", a.PerformAnimationProcessing.Resolved }, { "Static load object", a.StaticLoadObject.Resolved }, { "Matchmaking state", a.RunMatchmakingState.Resolved } };
}

std::vector<std::pair<std::string, bool>> AddressReport()
{
    return ReportOf(g_addresses);
}

// "Search again": the same byte-pattern search the engine part did at start, run once more on a short low-priority thread. It only READS the game's code
// and changes nothing in the engine part: what it finds that was missing is reported, and used after the next game start.
static std::atomic<int> g_searchState { 0 };   // 0 idle, 1 running, 2 done
static std::mutex g_searchMutex;
static std::vector<std::string> g_searchNew;   // functions that were missing at start and are found now
static int g_searchStillMissing = 0;

void SearchAgain()
{
    int expect = 0;
    if (!g_searchState.compare_exchange_strong(expect, 1))
        return;
    std::thread([] {
        try {
            SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
            const GameAddresses fresh = ResolveGameAddresses();
            const auto before = ReportOf(g_addresses), after = ReportOf(fresh);
            std::vector<std::string> found; int missing = 0;
            for (size_t i = 0; i < before.size() && i < after.size(); ++i) {
                if (!before[i].second && after[i].second) found.push_back(before[i].first);
                if (!after[i].second) ++missing;
            }
            std::lock_guard lock(g_searchMutex);
            g_searchNew = found; g_searchStillMissing = missing;
        } catch (...) {
        }
        g_searchState = 2;
    }).detach();
}
int SearchState() { return g_searchState.load(); }
std::vector<std::string> SearchNewlyFound()
{
    std::lock_guard lock(g_searchMutex);
    return g_searchNew;
}
int SearchStillMissing()
{
    std::lock_guard lock(g_searchMutex);
    return g_searchStillMissing;
}
void SearchClear() { if (g_searchState.load() == 2) g_searchState = 0; }

static bool Sleepy(int ms)
{
    for (int waited = 0; waited < ms && !g_stop; waited += 50)
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    return !g_stop;
}

static void CreateMods(const std::shared_ptr<Mods>& m)   // game thread
{
    auto* fpsVariable = reinterpret_cast<float**>(g_addresses.FPSVariable.Value);
    m->upscaling = std::make_shared<Upscaling>(*m->gameThread, *m->gameplay, m->fsr);
    m->graphics = std::make_shared<GraphicsSettings>(*m->gameThread, *m->gameplay, *m->upscaling);
    m->fps = std::make_shared<FpsUnlocker>(*m->gameplay, fpsVariable);
    m->flags = std::make_shared<ShowFlags>(*m->gameThread, reinterpret_cast<void*>(g_addresses.ApplyViewMode.Value),
                                           g_addresses.ViewModeIndexOffset.Resolved ? g_addresses.ViewModeIndexOffset.Value : 0,
                                           g_addresses.EngineShowFlagsOffset.Resolved ? g_addresses.EngineShowFlagsOffset.Value : 0);
    m->performance = std::make_shared<PerformanceTweaks>(*m->gameThread, *m->gameplay, *m->flags,
                                                         reinterpret_cast<void*>(g_addresses.StaticLoadObject.Value));
    m->fov = std::make_shared<FovChanger>(*m->gameThread, reinterpret_cast<void*>(g_addresses.CalculateProjectionMatrixGivenView.Value));   // hooked on first use
    m->networkLag = std::make_shared<NetworkLag>(reinterpret_cast<void*>(g_addresses.InputLagGetter.Value));
    m->matchmaking = std::make_shared<MatchmakingRecovery>(reinterpret_cast<void*>(g_addresses.RunMatchmakingState.Value));   // hooked on first use
    m->console = std::make_shared<Console>(*m->gameThread);
    m->stageLook = std::make_shared<StageLook>(*m->gameplay);
    m->effects = std::make_shared<EffectControl>(*m->gameplay);   // v0.68_254: does nothing until the VISUAL EFFECTS switch is ticked
    m->interpolation = std::make_shared<Interpolation>(*m->gameThread, *m->gameplay,
                                                       reinterpret_cast<void*>(g_addresses.DoUpdateCamera.Value),
                                                       reinterpret_cast<void*>(g_addresses.SetActorLocationAndRotation.Value),
                                                       reinterpret_cast<void*>(g_addresses.PerformAnimationProcessing.Value));

    g_list = { m->fps, m->performance, m->flags, m->fov, m->networkLag, m->matchmaking, m->console, m->interpolation, m->upscaling, m->graphics };

    // The fixed 1/60 s stepping is only used while the unlocker or the interpolation is on.
    std::weak_ptr<Mods> weak = m;
    m->gameplay->Frame.Connect([weak](double) {
        if (auto mods = weak.lock())
            mods->gameplay->SetEngaged(mods->fps->Active() || mods->interpolation->Enabled());
        if (Info::Active()) {   // numbers for the info overlay
            Info::OnGameTick();
            static auto last = std::chrono::steady_clock::now();
            const auto now = std::chrono::steady_clock::now();
            if (now - last > std::chrono::seconds(1)) {
                last = now;
                Info::SetScreenPercentage(unreal::GetConsoleFloat(L"r.ScreenPercentage"));
            }
        }
    });
}

static void LoadAllMods()   // game thread
{
    for (auto& mod : g_list)
        mod->Load(YAML::Node(mod->SettingsKey()));
}

static void Run(HMODULE module)
{
    Paths::Initialize(module);
    try {
        g_addresses = ResolveGameAddresses();
        // Loaded at process start, the game may still be unpacking: retry for up to 60 s.
        for (int retry = 0; retry < 60 && !g_addresses.CoreResolved() && !g_stop; ++retry) {
            if (!Sleepy(1000))
                return;
            g_addresses = ResolveGameAddresses();
        }
        if (!g_addresses.CoreResolved()) {
            SetStatus("The game was not recognised (a game update may need a new version of the mod). Nothing was changed.", true);
            return;
        }
        auto& sdk = unreal::Globals();
        sdk.GEngine = reinterpret_cast<void**>(g_addresses.GEngine.Value);
        sdk.GObjects = reinterpret_cast<void*>(g_addresses.GObjects.Value);
        sdk.AppendString = reinterpret_cast<void*>(g_addresses.AppendString.Value);

        auto fpsVariable = reinterpret_cast<float**>(g_addresses.FPSVariable.Value);
        for (int i = 0; i < 1200 && !g_stop && (!IsReadable(unreal::GetEngine(), 0x1010) || !IsReadable(*fpsVariable, sizeof(float))); ++i)
            Sleepy(100);
        if (g_stop)
            return;
        if (!g_addresses.GameModeTick.Resolved || !g_addresses.TekkenTick.Resolved) {
            SetStatus("Some of the game's functions were not found (see the address list). Nothing was changed.", true);
            return;
        }

        auto mods = std::make_shared<Mods>();
        mods->gameThread = std::make_shared<GameThread>(reinterpret_cast<void*>(g_addresses.GameModeTick.Value));
        mods->gameplay = std::make_shared<Gameplay>(reinterpret_cast<void*>(g_addresses.TekkenTick.Value),
                                                    reinterpret_cast<void*>(g_addresses.FightStart.Value),
                                                    reinterpret_cast<void*>(g_addresses.Players.Value));
        mods->gameplay->Frame.Connect([w = std::weak_ptr<GameThread>(mods->gameThread)](double) {
            if (auto thread = w.lock())
                thread->RunTasksIfPaused();
        });
        mods->fsr = std::make_shared<FsrUpscaler>();   // hooks nothing until FSR is switched on
        g_owner = mods;
        LiveFindNamePool(reinterpret_cast<void*>(g_addresses.AppendString.Value));
        mods->gameThread->PostTick.Connect([] { LiveLocateTick(); });

        // Create the mods on the game thread once the game is past its boot level.
        auto created = std::make_shared<std::atomic<bool>>(false);
        auto waitConnection = std::make_shared<int>(0);
        *waitConnection = mods->gameThread->PostTick.Connect([mods, created, waitConnection] {
            if (created->exchange(true))
                return;
            void* world = unreal::GetWorld();
            if (!world || (unreal::GetName(world) == "Boot"
                           && unreal::GetAllObjectsOfClass(unreal::FindClass("BP_StageSelect_MoviePlayer_C", false)).empty())) {
                created->store(false);
                return;
            }
            mods->gameThread->PostTick.Disconnect(*waitConnection);
            try {
                CreateMods(mods);
                LoadAllMods();
                g_mods.store(mods.get(), std::memory_order_release);
                if (mods->upscaling->Enabled())
                    mods->upscaling->Apply(true);   // the game made its FSR 2 contexts before we hooked them: have it make them again
                SetStatus("Ready.");
            } catch (const std::exception& e) {
                SetStatus(std::string("Could not start: ") + e.what(), true);
            }
        });
        SetStatus("Waiting for the game to finish loading...");
    } catch (const std::exception& e) {
        SetStatus(std::string("Could not start: ") + e.what(), true);
    }
}

void Start(HMODULE module)
{
    if (g_started.exchange(true))
        return;
    g_thread = std::thread([module] { Run(module); });
    g_thread.detach();
}

void Shutdown()
{
    g_stop = true;
    g_mods.store(nullptr, std::memory_order_release);
    g_list.clear();
    if (g_owner) {
        // The mods put the game's own values back in their destructors.
        auto mods = std::move(g_owner);
        mods->interpolation.reset();
        mods->console.reset();
        mods->networkLag.reset();
        mods->matchmaking.reset();
        mods->fov.reset();
        mods->performance.reset();
        mods->flags.reset();
        mods->fps.reset();
        mods->effects.reset();   // puts back any effect it changed
        mods->graphics.reset();
        mods->upscaling.reset();
        mods->fsr.reset();
        mods->gameplay.reset();
        mods->gameThread.reset();
    }
}

std::string StateSummary()
{
    Mods* m = GetMods();
    if (!m)
        return "engine part not started";
    const auto on = [](bool v) { return v ? "on" : "off"; };
    int changedFlags = 0;
    for (int i = 0; i < ShowFlags::FlagCount; ++i)
        if (m->flags->Changed(i))
            ++changedFlags;
    std::string t = std::string("FPS unlocker ") + on(m->fps->Enabled()) + " (" + std::to_string(m->fps->Fps()) + " fps, " + (m->fps->Precise() ? "precise limiter" : "game limiter") + ")";
    t += std::string(", interpolation ") + on(m->interpolation->Enabled());
    t += std::string(", field of view ") + on(m->fov->m_enabled);
    t += std::string(", upscaler ") + on(m->upscaling->Enabled()) + " (quality " + std::to_string(m->upscaling->Quality()) + (m->upscaling->UsesDlss() ? ", DLSS" : ", FSR") + ")";
    t += std::string(", hide HUD ") + on(m->graphics->HideHud());
    t += ", " + m->graphics->GlassFixStatus();
    t += ", effect amount " + (m->graphics->EffectsQuality() < 0 ? std::string("game default") : std::to_string(m->graphics->EffectsQuality()));
    t += std::string(", default materials ") + on(m->performance->m_defaultMaterials);
    t += std::string(", no effects ") + on(m->performance->m_disableEffects);
    t += std::string(", console ") + on(m->console->m_enabled);
    t += std::string(", input delay lock offline ") + on(m->networkLag->Enabled(0)) + " (" + std::to_string(m->networkLag->Frames(0)) + " frames), online " + on(m->networkLag->Enabled(1)) + " (" + std::to_string(m->networkLag->Frames(1)) + " frames)";
    t += std::string(", matchmaking fix ") + on(m->matchmaking->Enabled()) + " (" + std::to_string(m->matchmaking->Fixes()) + " restarts)";
    t += ", engine flags changed " + std::to_string(changedFlags);
    t += ", " + StageProbe::Status(); if (m && m->stageLook) t += ", " + m->stageLook->Status();
    return t;
}

void OnPresent()
{
    if (Info::Active())
        Info::OnPresent();   // frame times for the info overlay (only while it is showing)
    Mods* m = GetMods();
    if (!m)
        return;
    if (Diagnostics::IsEnabled()) {
        Diagnostics::Fps().Presents++;
        Diagnostics::LogIfDue();
    }
    StageWatch::OnPresent();   // stage select / loaded stage (off unless the stage switch is on)
    StageProbe::OnPresent();   // stage research (a tool, off unless started on the Engine & FPS tab)
    if (m->fps)
        m->fps->PaceFrame();
}

void SaveToSettings(void (*write)(const std::string& key, const std::string& value))
{
    if (GetMods()) {
        // While a reload waits for the game thread, the mods that load on the game thread still hold old values and must not be saved over the stored ones.
        // The four that are loaded at once (frame rate, smooth motion, matchmaking fix, input delay) are always safe to save.
        const bool waiting = g_pendingLoads.load() > 0;
        for (auto& mod : g_list) {
            const std::string key = mod->SettingsKey();
            const bool immediate = key == "fps" || key == "interp" || key == "matchmaking" || key == "netlag";
            if (!waiting || immediate)
                mod->Save(YAML::Node(key.c_str()));
        }
    }
    for (const auto& [key, value] : SettingsStore::Instance().Snapshot())
        write(key, value);
}

bool LoadsPending() { return g_pendingLoads.load() > 0; }

void LoadFromSettings(const std::vector<std::pair<std::string, std::string>>& keysAndValues)
{
    std::map<std::string, std::string> all;
    for (const auto& kv : keysAndValues)
        all[kv.first] = kv.second;
    SettingsStore::Instance().Replace(std::move(all));
    if (Mods* m = GetMods()) {
        // The game thread only runs its queued tasks while a game mode ticks (a warm-up / fight), so in the menus the saved values would wait there and the page would show the defaults.
        // The four switches that the overlay itself sets from the render thread (frame rate, smooth motion, matchmaking fix, input delay) are loaded right now; everything else follows on the game thread.
        for (auto& mod : g_list) {
            const std::string key = mod->SettingsKey();
            if (key == "fps" || key == "interp" || key == "matchmaking" || key == "netlag")
                mod->Load(YAML::Node(mod->SettingsKey()));
        }
        ++g_pendingLoads;
        m->gameThread->Run([] { LoadAllMods(); --g_pendingLoads; });
    }
}

void ResetToDefaults()
{
    SettingsStore::Instance().Clear();
    if (Mods* m = GetMods()) {
        ++g_pendingLoads;
        m->gameThread->Run([] { LoadAllMods(); --g_pendingLoads; });
    }
}

} // namespace t8e
