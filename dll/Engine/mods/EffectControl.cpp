#include "Engine/mods/EffectControl.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <string>

#include "Engine/core/Log.h"
#include "Engine/core/Memory.h"

namespace t8e {

using unreal::Field;

constexpr uint32_t ScanSlice = 3072;      // game objects looked at per frame while looking for effect parts
constexpr int PollPerFrame = 400;         // effect parts asked "are you running?" per frame
constexpr const char* EffectClass = "NiagaraComponent";

EffectControl::EffectControl(Gameplay& gameplay) : m_gameplay(gameplay), m_scanner({ EffectClass })
{
    gameplay.Frame.Connect([this](double) { Update(); });
}

EffectControl::~EffectControl()
{
    ReleaseAll();
}

void EffectControl::ResolveOffsets()
{
    m_resolved = true;
    const unreal::UClass* effect = unreal::FindClass(EffectClass, false);
    const unreal::UClass* scene = unreal::FindClass("SceneComponent", false);
    if (!effect || !scene)
        return;
    std::string props;
    for (const unreal::PropertyInfo& p : unreal::PropertiesOf(effect, scene)) {
        if (p.Name == "Asset" && p.Type == "ObjectProperty")
            m_assetOffset = p.Offset;
        props += " " + p.Name + "(" + p.Type + "@" + std::to_string(p.Offset) + ")";
    }
    for (const unreal::PropertyInfo& p : unreal::PropertiesOf(scene, unreal::FindClass("ActorComponent", false)))
        if (p.Name == "RelativeScale3D" && p.ElementSize == 3 * static_cast<int>(sizeof(double)))
            m_scaleOffset = p.Offset;
    vfx::Log("effect part class found; asset setting at " + std::to_string(m_assetOffset) + ", size setting at " + std::to_string(m_scaleOffset));
    if (!m_loggedProps && vfx::cfg.log) {
        m_loggedProps = true;
        vfx::Log("effect part settings:" + props.substr(0, 3000));
    }
}

uint64_t EffectControl::MakeName(const std::string& text)
{
    if (auto it = m_names.find(text); it != m_names.end())
        return it->second;
    std::wstring wide(text.begin(), text.end());
    struct {
        unreal::FString In;
        uint64_t ReturnValue;
    } params { unreal::FString(wide), 0 };
    static unreal::FunctionRef ref { "KismetStringLibrary", "Conv_StringToName" };
    unreal::CallFunction(nullptr, ref, &params);
    if (m_names.size() < 256)
        m_names[text] = params.ReturnValue;
    return params.ReturnValue;
}

bool EffectControl::IsActiveNow(Comp& c)
{
    struct {
        bool ReturnValue;
    } params { false };
    static unreal::FunctionRef ref { "ActorComponent", "IsActive" };
    if (!unreal::CallFunction(c.Object, ref, &params))
        return false;
    return params.ReturnValue;
}

void EffectControl::SetRendering(Comp& c, bool on)
{   // the effect's own "draw it" switch (a second way to hide, in case the game shows the part again by itself)
    struct {
        bool Value;
    } params { on };
    static unreal::FunctionRef ref { EffectClass, "SetRenderingEnabled" };
    unreal::CallFunction(c.Object, ref, &params);
}

void EffectControl::StopNow(Comp& c)
{   // ends the effect at once (it starts again the next time the game starts it)
    struct {
        char none;
    } none { 0 };
    static unreal::FunctionRef imm { EffectClass, "DeactivateImmediate" };
    if (!unreal::CallFunction(c.Object, imm, &none)) {
        static unreal::FunctionRef plain { "ActorComponent", "Deactivate" };
        unreal::CallFunction(c.Object, plain, &none);
    }
}

std::string EffectControl::ReadAssetName(unreal::UObject* object)
{
    if (m_assetOffset >= 0 && IsReadable(reinterpret_cast<const uint8_t*>(object) + m_assetOffset, sizeof(void*))) {
        unreal::UObject* asset = Field<unreal::UObject*>(object, m_assetOffset);
        if (asset && IsReadable(asset, 0x28) && unreal::IsAlive(asset, Field<uint32_t>(asset, unreal::Offsets::InternalIndex)))
            return unreal::GetName(asset);
    }
    return std::string();
}

void EffectControl::Add(unreal::UObject* object, uint32_t index)
{
    if (m_byIndex.count(index) || unreal::IsTemplateOrDying(object) || m_comps.size() >= 20000)
        return;
    if (!m_resolved)
        ResolveOffsets();
    Comp c;
    c.Object = object;
    c.Index = index;
    c.Name = ReadAssetName(object);
    if (c.Name.empty())
        c.Name = "(unnamed)";
    if (c.Name == "(unnamed)")
        c.Name = unreal::GetName(object);   // no asset known: at least the part's own name
    // What it belongs to (up to four steps outwards); a fighter gives the side.
    static const unreal::UClass* fighterClass = unreal::FindClass("PolarisCharacterActor", false);
    unreal::UObject* owner = Field<unreal::UObject*>(object, unreal::Offsets::OuterPrivate);
    for (int step = 0; step < 4 && owner; ++step) {
        if (!IsReadable(owner, 0x28))
            break;
        auto* cls = Field<unreal::UClass*>(owner, unreal::Offsets::ClassPrivate);
        if (step == 0)
            c.Owner = unreal::GetName(cls) + ":" + unreal::GetName(owner);
        if (fighterClass && cls && unreal::IsA(owner, fighterClass) && IsReadable(owner, unreal::Offsets::PolarisCharacterSide + 4)) {
            const int side = Field<int>(owner, unreal::Offsets::PolarisCharacterSide);
            if (side == 0 || side == 1)
                c.Side = side;
            break;
        }
        owner = Field<unreal::UObject*>(owner, unreal::Offsets::OuterPrivate);
    }
    {
        std::lock_guard lock(vfx::mx);
        vfx::Stat& s = vfx::stats[c.Name];
        ++s.total;
        if (s.owner.empty())
            s.owner = c.Owner;
        if (s.side < 0)
            s.side = c.Side;
    }
    m_byIndex[index] = m_comps.size();
    m_comps.push_back(std::move(c));
}

void EffectControl::Release(Comp& c)
{
    if (!unreal::IsAlive(c.Object, c.Index)) {
        c.Hidden = c.Scaled = c.RenderOff = false;
        return;
    }
    if (c.RenderOff) {
        SetRendering(c, true);
        c.RenderOff = false;
    }
    if (c.Hidden) {
        unreal::SetVisibility(c.Object, true, false);
        c.Hidden = false;
    }
    if (c.Scaled && m_scaleOffset >= 0) {
        struct {
            unreal::FVector NewScale3D;
        } params { { c.Orig[0], c.Orig[1], c.Orig[2] } };
        static unreal::FunctionRef ref { "SceneComponent", "SetRelativeScale3D" };
        unreal::CallFunction(c.Object, ref, &params);
        c.Scaled = false;
    }
}

void EffectControl::ReleaseAll()
{
    for (Comp& c : m_comps)
        if (c.Hidden || c.Scaled || c.RenderOff)
            Release(c);
    vfx::changed = 0;
}

void EffectControl::Clear()
{
    ReleaseAll();
    m_comps.clear();
    m_byIndex.clear();
    m_cursor = 0;
    vfx::tracked = 0;
    vfx::activeNow = 0;
    m_activeSince = 0;
}

void EffectControl::Apply(Comp& c, const vfx::Rule& r)
{
    const bool firstTime = !c.ParamsDone;
    if (r.kill) {   // stronger than hide: the effect is ended the moment it is seen running
        if (!c.Killed) {
            c.Killed = true;
            StopNow(c);
            if (vfx::cfg.log && m_appliedLog[c.Name]++ < 3)
                vfx::Log("changed '" + c.Name + "': stopped it (rule: stop it), part '" + unreal::GetName(c.Object) + "'");
        }
        return;
    }
    if (r.hide) {
        const bool vis = unreal::IsVisible(c.Object);
        if (vis) {
            unreal::SetVisibility(c.Object, false, false);
            c.Hidden = true;
        }
        if (!c.RenderOff) {
            SetRendering(c, false);
            c.RenderOff = true;
        }
        if (firstTime && vfx::cfg.log && m_appliedLog[c.Name]++ < 3)
            vfx::Log("changed '" + c.Name + "': hide (was visible: " + (vis ? "yes" : "no") + ", visible now: " + (unreal::IsVisible(c.Object) ? "yes" : "no") + "), part '" + unreal::GetName(c.Object) + "', side " + std::to_string(c.Side));
    } else if (c.Hidden || c.RenderOff) {
        if (c.RenderOff) { SetRendering(c, true); c.RenderOff = false; }
        if (c.Hidden) { unreal::SetVisibility(c.Object, true, false); c.Hidden = false; }
    }
    if (r.scale != 100 && m_scaleOffset >= 0 && IsReadable(reinterpret_cast<const uint8_t*>(c.Object) + m_scaleOffset, 3 * sizeof(double))) {
        double* now = reinterpret_cast<double*>(reinterpret_cast<uint8_t*>(c.Object) + m_scaleOffset);
        if (!c.HasOrig) {
            c.Orig[0] = now[0]; c.Orig[1] = now[1]; c.Orig[2] = now[2];
            c.HasOrig = true;
        }
        const double k = r.scale / 100.0;
        const double want[3] = { c.Orig[0] * k, c.Orig[1] * k, c.Orig[2] * k };
        if (std::fabs(now[0] - want[0]) > 1e-6 || std::fabs(now[1] - want[1]) > 1e-6 || std::fabs(now[2] - want[2]) > 1e-6) {
            struct {
                unreal::FVector NewScale3D;
            } params { { want[0], want[1], want[2] } };
            static unreal::FunctionRef ref { "SceneComponent", "SetRelativeScale3D" };
            unreal::CallFunction(c.Object, ref, &params);
        }
        c.Scaled = true;
    } else if (c.Scaled) {
        if (m_scaleOffset >= 0 && c.HasOrig) {
            struct {
                unreal::FVector NewScale3D;
            } params { { c.Orig[0], c.Orig[1], c.Orig[2] } };
            static unreal::FunctionRef ref { "SceneComponent", "SetRelativeScale3D" };
            unreal::CallFunction(c.Object, ref, &params);
        }
        c.Scaled = false;
    }
    if (firstTime) {   // colour and number are given once per run of the effect (they stay set while it runs); several names may be listed with commas
        c.ParamsDone = true;
        auto each = [](const std::string& list, auto&& fn) {
            size_t from = 0; int n = 0;
            while (from <= list.size() && n < 12) {
                size_t to = list.find(',', from); if (to == std::string::npos) to = list.size();
                std::string t = list.substr(from, to - from);
                while (!t.empty() && t.front() == ' ') t.erase(t.begin());
                while (!t.empty() && t.back() == ' ') t.pop_back();
                if (!t.empty()) { fn(t); ++n; }
                from = to + 1;
            }
        };
        if (r.col && !r.colParam.empty()) {
            each(r.colParam, [&](const std::string& nm) {
                struct {
                    uint64_t InVariableName;
                    unreal::FLinearColor InValue;
                } params { MakeName(nm), { r.color[0], r.color[1], r.color[2], r.color[3] } };
                static unreal::FunctionRef ref { EffectClass, "SetVariableLinearColor" };
                if (params.InVariableName)
                    unreal::CallFunction(c.Object, ref, &params);
            });
        }
        if (r.num && !r.numParam.empty()) {
            each(r.numParam, [&](const std::string& nm) {
                struct {
                    uint64_t InVariableName;
                    float InValue;
                } params { MakeName(nm), r.numVal / 100.0f };
                static unreal::FunctionRef ref { EffectClass, "SetVariableFloat" };
                if (params.InVariableName)
                    unreal::CallFunction(c.Object, ref, &params);
            });
        }
        if ((r.col || r.num) && vfx::cfg.log && m_appliedLog[c.Name + "#p"]++ < 2)
            vfx::Log("changed '" + c.Name + "': gave colour / number settings (" + (r.col ? "colour names: " + r.colParam : std::string()) + (r.num ? " number names: " + r.numParam : std::string()) + "); the game does not say whether a name exists");
    }
}

void EffectControl::Describe(const std::string& name)
{
    for (Comp& c : m_comps) {
        if (c.Name != name || !unreal::IsAlive(c.Object, c.Index))
            continue;
        std::string t = "details of '" + name + "': part '" + unreal::GetName(c.Object) + "', belongs to " + c.Owner + ", side " + std::to_string(c.Side) + ", running " + (c.WasActive ? "yes" : "no");
        if (m_assetOffset >= 0 && IsReadable(reinterpret_cast<const uint8_t*>(c.Object) + m_assetOffset, sizeof(void*))) {
            unreal::UObject* asset = Field<unreal::UObject*>(c.Object, m_assetOffset);
            if (asset && IsReadable(asset, 0x28)) {
                auto* cls = Field<unreal::UClass*>(asset, unreal::Offsets::ClassPrivate);
                t += ", system class " + unreal::GetName(cls);
                vfx::Log(t);
                std::string props;
                int n = 0;
                for (const unreal::PropertyInfo& p : unreal::PropertiesOf(cls, unreal::FindClass("Object", false))) {
                    props += " " + p.Name + "(" + p.Type + (p.InnerType.empty() ? "" : "<" + p.InnerType + ">") + "@" + std::to_string(p.Offset) + ")";
                    if (++n >= 120)
                        break;
                }
                vfx::Log("system settings:" + props);
                return;
            }
        }
        vfx::Log(t);
        return;
    }
    vfx::Log("details of '" + name + "': not found among the known parts");
}

void EffectControl::Update()
{
    const bool inFight = m_gameplay.PlayersValidCached();
    const bool master = vfx::cfg.on;
    const bool engineReady = unreal::GetEngine() != nullptr;
    vfx::engineOk = engineReady;
    vfx::inFightRaw = inFight;                 // the menu uses these two (match label "only when a fight is running", the timer "when this fight ends")
    vfx::lastFrameMs = vfx::NowMs();
    if (!master || !inFight || !engineReady) {
        vfx::surveyReq = false;
        if (m_active) {
            Clear();
            m_active = false;
        }
        vfx::costUs100 = 0;
        if (master && !inFight)
            vfx::status = "waiting for a fight";
        else if (!master)
            vfx::status = "switched off";
        else
            vfx::status = "the game's engine part is not ready";
        return;
    }

    // The user's rules, copied when they change (the menu thread edits them under the lock).
    const uint32_t ver = vfx::ver.load();
    if (ver != m_seenVer) {
        m_seenVer = ver;
        m_rules = vfx::MergedRules();   // the loose changes and every saved move that is switched on
        m_wantRules = false;
        for (const auto& [k, r] : m_rules)
            if (r.on)
                m_wantRules = true;
        ++m_ruleVer;
        for (Comp& c : m_comps) {
            if (c.Hidden || c.Scaled || c.RenderOff)
                Release(c);   // the new rule is applied from scratch
            c.ParamsDone = false;
            c.Killed = false;
        }
        m_appliedLog.clear();
    }
    const bool discover = vfx::cfg.discover;
    if (!discover && !m_wantRules) {
        if (m_active) {
            Clear();
            m_active = false;
        }
        vfx::status = "on, nothing to watch (tick 'List the effects I see' or add a change)";
        return;
    }

    const void* world = unreal::GetWorld();
    if (world != m_world) {
        Clear();
        m_world = world;
        m_activeSince = 0;
    }
    const bool first = !m_active;
    m_active = true;
    const auto t0 = std::chrono::steady_clock::now();
    if (!m_activeSince)
        m_activeSince = vfx::NowMs();
    ++m_frame;

    // 1. find effect parts (a slice of the game's objects per frame; the whole list at once the first time)
    auto visit = [this](unreal::UObject* object, uint32_t index, size_t) { Add(object, index); };
    m_scanner.Step(ScanSlice, visit);   // a slice per frame, never the whole list at once (no hitch); the whole list is covered in about a second
    (void)first;

    // 2. which are running: a few hundred per frame
    const size_t n = m_comps.size();
    if (n) {
        const uint64_t now = vfx::NowMs();
        const int budget = static_cast<int>((std::min<size_t>)(n, PollPerFrame));
        for (int i = 0; i < budget; ++i) {
            if (m_cursor >= n)
                m_cursor = 0;
            Comp& c = m_comps[m_cursor++];
            if (!unreal::IsAlive(c.Object, c.Index))
                continue;
            if (c.RuleVer != m_ruleVer) {   // which rule fits this effect: looked up once per rule change
                c.RuleVer = m_ruleVer;
                c.HasRule = m_wantRules && vfx::FindRule(m_rules, c.Name) != nullptr;
            }
            if (!discover && !c.HasRule && !c.Hidden && !c.Scaled && !c.RenderOff)
                continue;   // not watching the list and no rule for it: not even asked
            const bool act = IsActiveNow(c);
            if (!c.Seen) {   // the first time this part is asked: when watching has only just started it is already running (the stage's own effects), that is not a "start"
                c.Seen = true;
                if (act && now - m_activeSince < 3000)
                    c.WasActive = true;
            }
            if (act && !c.WasActive) {
                if (const std::string again = ReadAssetName(c.Object); !again.empty() && again != c.Name) {   // a part can be given another effect when the game reuses it
                    c.Name = again;
                    c.HasRule = m_wantRules && vfx::FindRule(m_rules, c.Name) != nullptr;
                }
                {
                    std::lock_guard lock(vfx::mx);
                    vfx::Stat& s = vfx::stats[c.Name];
                    ++s.starts;
                    s.lastMs = now;
                    if (s.side < 0)
                        s.side = c.Side;
                }
                vfx::AddEvent({ now, c.Name, c.Owner, c.Side });
                vfx::Log("effect started: " + c.Name + " | belongs to " + c.Owner + " | side " + std::to_string(c.Side));
            }
            c.WasActive = act;
            if (!act) {
                if ((c.Hidden || c.RenderOff) && !c.Scaled) {   // a switched-off part still has its last sparks fading out: keep it hidden for a moment so they do not flash back
                    if (c.InactiveAt == 0)
                        c.InactiveAt = now;
                    if (now - c.InactiveAt < 2500)
                        continue;
                }
                if (c.Hidden || c.Scaled || c.RenderOff)
                    Release(c);
                c.ParamsDone = false;
                c.Killed = false;
                c.InactiveAt = 0;
                continue;
            }
            c.InactiveAt = 0;
            if (!c.HasRule)
                continue;
            const vfx::Rule* r = vfx::FindRule(m_rules, c.Name);
            if (!r || !r->on || (r->side == 1 && c.Side != 0) || (r->side == 2 && c.Side != 1)) {
                if (c.Hidden || c.Scaled || c.RenderOff)
                    Release(c);
                continue;
            }
            Apply(c, *r);
        }
    }

    // 3. now and then: tidy the list, count what is running, answer the menu
    if (m_frame % 20 == 0) {
        std::erase_if(m_comps, [](const Comp& c) { return !unreal::IsAlive(c.Object, c.Index); });
        m_byIndex.clear();
        for (size_t i = 0; i < m_comps.size(); ++i)
            m_byIndex[m_comps[i].Index] = i;
        int running = 0, changed = 0;
        std::map<std::string, int> act;
        for (const Comp& c : m_comps) {
            if (c.WasActive) {
                ++running;
                ++act[c.Name];
            }
            if (c.Hidden || c.Scaled || c.RenderOff || c.Killed)
                ++changed;
        }
        {
            std::lock_guard lock(vfx::mx);
            for (auto& [name, s] : vfx::stats)
                s.active = 0;
            for (const auto& [name, a] : act)
                vfx::stats[name].active = a;
        }
        vfx::tracked = static_cast<int>(m_comps.size());
        vfx::activeNow = running;
        vfx::changed = changed;
        vfx::status = "watching " + std::to_string(m_comps.size()) + " effect parts, " + std::to_string(running) + " running";
    }
    {   // what this part costs per frame (smoothed), shown in the menu
        const double us = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t0).count();
        const int prev = vfx::costUs100.load();
        vfx::costUs100 = static_cast<int>(prev + (us * 100.0 - prev) * 0.05);
    }
    if (vfx::markReq.exchange(false)) {
        const uint64_t now = vfx::NowMs();
        ++vfx::marks;
        std::string list;
        { std::lock_guard lock(vfx::mx);
          vfx::events.push_back({ now, "---- mark ----", std::string(), -1 });
          for (auto it = vfx::events.rbegin(); it != vfx::events.rend(); ++it) {
              if (it->name == "---- mark ----") continue;
              if (now - it->ms > 2000) break;
              list += (list.empty() ? "" : ", ") + it->name + " (" + std::to_string(now - it->ms) + " ms ago)";
          } }
        vfx::Log("MARK #" + std::to_string(vfx::marks.load()) + ": effects that started in the last 2 s: " + (list.empty() ? std::string("none") : list));
    }
    if (vfx::surveyReq.exchange(false)) {   // a one-time look at other kinds of effect objects (they would not show in the list): counts and a few names, to the log
        static ObjectScanner other({ "ParticleSystemComponent", "DecalComponent", "NiagaraUIComponent", "PostProcessComponent" });
        static const char* names[] = { "ParticleSystemComponent", "DecalComponent", "NiagaraUIComponent", "PostProcessComponent" };
        int count[4] = { 0, 0, 0, 0 }; std::string sample[4];
        other.FullPass([&](unreal::UObject* object, uint32_t, size_t which) {
            if (which > 3) return;
            ++count[which];
            if (count[which] <= 12) sample[which] += (sample[which].empty() ? "" : ", ") + unreal::GetName(object);
        });
        for (int i = 0; i < 4; ++i)
            vfx::Log(std::string("survey: ") + names[i] + ": " + std::to_string(count[i]) + " object(s)" + (sample[i].empty() ? std::string() : " e.g. " + sample[i]));
        vfx::Log("survey: effect parts of the list: " + std::to_string(m_comps.size()) + " known, " + std::to_string(vfx::activeNow.load()) + " running");
    }
    std::string describe;
    { std::lock_guard lock(vfx::mx); describe.swap(vfx::describeReq); }
    if (!describe.empty())
        Describe(describe);
}

} // namespace t8e
