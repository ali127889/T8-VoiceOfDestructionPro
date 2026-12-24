#include "Engine/mods/StageWatch.h"

#include <windows.h>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <string>
#include <unordered_map>
#include <vector>

#include "Engine/core/Log.h"
#include "Engine/core/Memory.h"
#include "Engine/game/Unreal.h"

namespace t8e::StageWatch {

using unreal::Field;

namespace {

constexpr uint32_t SlotsPerFrame = 4000;            // engine objects looked at per frame, only while looking for something
constexpr uint64_t WorldEveryMs = 250;               // how often the level name is read
constexpr uint64_t FindSelectMaxMs = 40000;          // looks for the stage select screen at most this long after the "Boot" level starts
constexpr uint64_t ProbeMaxMs = 8000;                 // the name probe gives up after this long
constexpr uint32_t ProbeSlotsPerFrame = 2500;       // objects looked at per frame by the name probe (their names have to be read, so fewer than above)
constexpr uint64_t LevelProbeAfterMs = 10000;        // no stage manager yet this long after a fight level started: look for the stage's level object ("ST12_PL") instead
constexpr uint64_t FindManagerMaxMs = 25000;         // looks for the stage manager at most this long after a fight level starts

enum class Mode { Idle, FindSelect, FindManager, NameProbe, LevelProbe };

bool g_enabled = false;
Mode g_mode = Mode::Idle;
uint64_t g_modeStartMs = 0, g_lastWorldMs = 0;
std::string g_world;

uint32_t g_cursor = 0;
bool g_inPass = false;
std::unordered_map<unreal::UClass*, int> g_classKind;   // 0 not interesting, 1 the stage select screen, 100 + n = BP_ST<n>_Manager_C

// the stage select screen
unreal::UObject* g_select = nullptr;
uint32_t g_selectIndex = 0;
int g_offSelected = -1, g_offRandom = -1, g_offCursor = -1;
int g_selectedId = -1, g_cursorId = -1;
bool g_random = false;
int g_confirmedId = -1;
uint64_t g_confirmedAt = 0;
unreal::UClass* g_objectClass = nullptr;
bool g_objectClassLooked = false;

// the name probe
int g_probeStage = 0;
uint32_t g_probeDone = 0;
std::vector<std::string> g_probeNames;
std::vector<std::string> g_probeFound;
std::vector<std::string> g_sigs, g_sigHits, g_sigHitsFound;   // stage mod signatures (lower case object names) and the ones seen

// the loaded stage
int g_loaded = 0;
uint32_t g_foundCounter = 0, g_noStageCounter = 0;
bool g_levelProbed = false;
uint64_t g_levelStartMs = 0, g_foundAtMs = 0;

bool IsLiveObject(const void* object)
{
    if (!object || !IsReadable(object, 0x30))
        return false;
    const uint32_t index = Field<uint32_t>(object, unreal::Offsets::InternalIndex);
    return index < unreal::ObjectCount() && unreal::ObjectAt(index) == object;
}

std::string NameOf(const void* object)
{
    return IsLiveObject(object) ? unreal::GetName(object) : std::string();
}

// "BP_ST07_Manager_C" -> 7, anything else -> 0
int ManagerNumber(const std::string& name)
{
    constexpr char Head[] = "BP_ST", Tail[] = "_Manager_C";
    if (name.size() < sizeof Head - 1 + 1 + sizeof Tail - 1 || name.compare(0, sizeof Head - 1, Head) != 0)
        return 0;
    size_t at = sizeof Head - 1;
    int number = 0, digits = 0;
    while (at < name.size() && name[at] >= '0' && name[at] <= '9' && digits < 4) {
        number = number * 10 + (name[at] - '0');
        ++at;
        ++digits;
    }
    if (!digits || name.compare(at, std::string::npos, Tail) != 0)
        return 0;
    return number;
}

std::string Lower(std::string text)
{
    for (char& c : text)
        if (c >= 'A' && c <= 'Z')
            c = static_cast<char>(c - 'A' + 'a');
    return text;
}

std::unordered_map<std::string, int> g_seenNames;   // class names with "stage" or "manager" seen while looking for the manager (for the log when nothing is found)

// 1 the stage select screen, 100 + n a class (or parent class) named BP_ST<n>_Manager_C, 2 a "manager" / "stage" class whose OBJECT name is checked, 0 not interesting
int ClassKind(unreal::UClass* cls)
{
    auto [it, isNew] = g_classKind.try_emplace(cls, 0);
    if (!isNew)
        return it->second;
    int depth = 0;
    for (auto* c = cls; c && depth < 5 && IsReadable(c, 0x60); c = Field<unreal::UClass*>(c, unreal::Offsets::SuperStruct), ++depth) {
        const std::string name = unreal::GetName(c);
        if (name == "WBP_UI_StageSelect_C") {
            it->second = 1;
            return 1;
        }
        if (const int n = ManagerNumber(name)) {
            it->second = 100 + n;
            return it->second;
        }
        if (depth == 0) {
            const std::string low = Lower(name);
            if (low.find("manager") != std::string::npos || low.find("stage") != std::string::npos) {
                it->second = 2;
                if (g_seenNames.size() < 60)
                    ++g_seenNames[name];
            }
        }
    }
    return it->second;
}

unreal::UClass* ObjectClass()
{
    if (!g_objectClassLooked) {
        g_objectClassLooked = true;
        g_objectClass = unreal::FindClass("Object", false);
    }
    return g_objectClass;
}

void LearnSelectOffsets(unreal::UClass* cls)
{
    g_offSelected = g_offRandom = g_offCursor = -1;
    for (const auto& info : unreal::PropertiesOf(cls, ObjectClass())) {
        if (info.Name == "SelectedId" && info.Type == "IntProperty")
            g_offSelected = info.Offset;
        else if (info.Name == "cursor_id" && info.Type == "IntProperty")
            g_offCursor = info.Offset;
        else if (info.Name == "is_random" && info.Type == "BoolProperty")
            g_offRandom = info.Offset;
    }
    if (g_offSelected < 0)
        LOG_F(INFO, "STAGE watch: the stage select screen was found but its SelectedId was not (this game version changed it)");
}

void SetMode(Mode mode, uint64_t now)
{
    g_mode = mode;
    if (mode == Mode::FindManager)
        g_seenNames.clear();
    g_modeStartMs = now;
    g_inPass = false;
    g_cursor = 0;
}

void CloseSelect(uint64_t now)
{
    if (g_select) {
        g_confirmedId = g_selectedId;
        g_confirmedAt = now;
        LOG_F(INFO, "STAGE watch: the stage select screen closed, the highlighted stage number was %d", g_selectedId);
    }
    g_select = nullptr;
    g_selectedId = g_cursorId = -1;
    g_random = false;
}

void OnWorldChanged(const std::string& from, const std::string& to, uint64_t now)
{
    LOG_F(INFO, "STAGE watch: level %s -> %s", from.empty() ? "(none)" : from.c_str(), to.empty() ? "(none)" : to.c_str());
    if (to == "PolarisBattlePL") {
        g_levelStartMs = now;
        g_loaded = 0; g_levelProbed = false;
        SetMode(Mode::FindManager, now);
    } else if (to == "Boot") {
        if (!g_select)
            SetMode(Mode::FindSelect, now);
    } else {
        SetMode(Mode::Idle, now);
    }
}

void VisitSlot(uint32_t index, uint64_t now)
{
    unreal::UObject* object = unreal::ObjectAt(index);
    if (!object)
        return;
    auto* cls = Field<unreal::UClass*>(object, unreal::Offsets::ClassPrivate);
    if (!cls || !IsReadable(cls, 0x60))
        return;
    int kind = ClassKind(cls);
    if (!kind || unreal::IsTemplateOrDying(object))
        return;
    if (kind == 2) {   // the class name did not say which stage; the object's own name may
        if (g_mode != Mode::FindManager)
            return;
        const int n = ManagerNumber(unreal::GetName(object));
        if (!n)
            return;
        kind = 100 + n;
    }
    if (kind == 1 && g_mode == Mode::FindSelect) {
        g_select = object;
        g_selectIndex = index;
        LearnSelectOffsets(cls);
        LOG_F(INFO, "STAGE watch: the stage select screen was found");
        SetMode(Mode::Idle, now);
    } else if (kind >= 100 && g_mode == Mode::FindManager) {
        g_loaded = kind - 100;
        g_foundAtMs = now;
        ++g_foundCounter;
        LOG_F(INFO, "STAGE watch: stage %d loaded, %llu ms after the level started", g_loaded, static_cast<unsigned long long>(now - g_levelStartMs));
        SetMode(Mode::Idle, now);
    }
}

// does the object name carry "ST<nn>" for this stage ("BP_ST22_Manager_C", "ST22_Light_01"), with no letter before the ST and no digit after the number?
bool NameHasStage(const std::string& name, int n)
{
    char want[8]; snprintf(want, sizeof want, "ST%02d", n);
    for (size_t i = 0; i + 4 <= name.size(); ++i) {
        if ((name[i] != 'S' && name[i] != 's') || (name[i + 1] != 'T' && name[i + 1] != 't'))
            continue;
        if (name[i + 2] != want[2] || name[i + 3] != want[3])
            continue;
        if (i > 0 && std::isalpha(static_cast<unsigned char>(name[i - 1])))
            continue;
        if (i + 4 < name.size() && std::isdigit(static_cast<unsigned char>(name[i + 4])))
            continue;
        return true;
    }
    return false;
}

void ProbeStep(uint64_t now)
{
    const uint32_t count = unreal::ObjectCount();
    if (!count) { SetMode(Mode::Idle, now); return; }
    if (!g_inPass) { g_cursor = 0; g_inPass = true; g_probeNames.clear(); g_sigHits.clear(); }
    const uint32_t end = (std::min)(count, g_cursor + ProbeSlotsPerFrame);
    for (; g_cursor < end; ++g_cursor) {
        unreal::UObject* object = unreal::ObjectAt(g_cursor);
        if (!object || !IsReadable(object, 0x30))
            continue;
        const std::string name = unreal::GetName(object);
        if (!g_sigs.empty() && name.size() >= 6) {   // a stage mod's own object?
            std::string low = name; for (char& ch : low) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
            if (std::find(g_sigs.begin(), g_sigs.end(), low) != g_sigs.end() && std::find(g_sigHits.begin(), g_sigHits.end(), low) == g_sigHits.end())
                g_sigHits.push_back(low);
        }
        if (name.size() < 4 || !NameHasStage(name, g_probeStage))
            continue;
        const bool nice = name.find("_Stage_") != std::string::npos || name.find("_stage_") != std::string::npos;   // e.g. T_UI_..._Stage_st12_InTheMist: always kept, it carries the stage's name
        if ((g_probeNames.size() < 300 || (nice && g_probeNames.size() < 340)) && std::find(g_probeNames.begin(), g_probeNames.end(), name) == g_probeNames.end())
            g_probeNames.push_back(name);
    }
    if (g_cursor >= count) {   // one pass is enough
        g_probeFound = g_probeNames; g_sigHitsFound = g_sigHits; ++g_probeDone;
        LOG_F(INFO, "STAGE name probe: stage %d: %d object name(s) carry its number", g_probeStage, static_cast<int>(g_probeNames.size()));
        for (size_t i = 0; i < g_probeNames.size() && i < 60; ++i)
            LOG_F(INFO, "STAGE name probe:   %s", g_probeNames[i].c_str());
        SetMode(Mode::Idle, now);
    }
}

// "ST12_PL" (the stage's own level object) -> 12, anything else -> 0
int LevelNumber(const std::string& name)
{
    if (name.size() < 6 || name.size() > 7 || (name[0] != 'S' && name[0] != 's') || (name[1] != 'T' && name[1] != 't'))
        return 0;
    size_t i = 2; int n = 0;
    while (i < name.size() && std::isdigit(static_cast<unsigned char>(name[i])) && i < 4) { n = n * 10 + (name[i] - '0'); ++i; }
    if (i == 2 || name.size() - i != 3 || name[i] != '_' || (name[i + 1] != 'P' && name[i + 1] != 'p') || (name[i + 2] != 'L' && name[i + 2] != 'l'))
        return 0;
    return n;
}

std::vector<int> g_levelNums;
void LevelProbeStep(uint64_t now)
{
    const uint32_t count = unreal::ObjectCount();
    if (!count) { SetMode(Mode::Idle, now); return; }
    if (!g_inPass) { g_cursor = 0; g_inPass = true; g_levelNums.clear(); }
    const uint32_t end = (std::min)(count, g_cursor + ProbeSlotsPerFrame);
    for (; g_cursor < end; ++g_cursor) {
        unreal::UObject* object = unreal::ObjectAt(g_cursor);
        if (!object || !IsReadable(object, 0x30))
            continue;
        const int n = LevelNumber(unreal::GetName(object));
        if (n > 0 && std::find(g_levelNums.begin(), g_levelNums.end(), n) == g_levelNums.end())
            g_levelNums.push_back(n);
    }
    if (g_cursor < count)
        return;
    std::string list; for (int n : g_levelNums) list += (list.empty() ? "" : ", ") + std::to_string(n);
    if (g_levelNums.size() == 1) {   // exactly one stage level object: that is the stage
        g_loaded = g_levelNums[0]; g_foundAtMs = now; ++g_foundCounter;
        LOG_F(INFO, "STAGE watch: stage %d found from its level object (no stage manager in this level), %llu ms after the level started", g_loaded, static_cast<unsigned long long>(now - g_levelStartMs));
    } else {
        ++g_noStageCounter;
        LOG_F(INFO, "STAGE watch: no stage manager, and the level objects named ST<n>_PL were: %s (%s)", list.empty() ? "none" : list.c_str(), g_levelNums.empty() ? "nothing to use" : "more than one, so none is used");
    }
    SetMode(Mode::Idle, now);
}

void ScanStep(uint64_t now)
{
    const uint32_t count = unreal::ObjectCount();
    if (!count)
        return;
    if (!g_inPass) {
        g_classKind.clear(); // class addresses can be reused after unloading
        g_cursor = 0;
        g_inPass = true;
    }
    const uint32_t end = (std::min)(count, g_cursor + SlotsPerFrame);
    const Mode before = g_mode;
    for (; g_cursor < end && g_mode == before; ++g_cursor)
        VisitSlot(g_cursor, now);
    if (g_mode == before && g_cursor >= count)
        g_inPass = false; // the next frame starts a new pass
}

void ReadSelect(uint64_t now)
{
    if (!g_select)
        return;
    if (unreal::ObjectAt(g_selectIndex) != g_select) {
        CloseSelect(now);
        return;
    }
    if (g_offSelected >= 0 && IsReadable(reinterpret_cast<const char*>(g_select) + g_offSelected, 4))
        g_selectedId = Field<int32_t>(g_select, static_cast<uintptr_t>(g_offSelected));
    if (g_offCursor >= 0 && IsReadable(reinterpret_cast<const char*>(g_select) + g_offCursor, 4))
        g_cursorId = Field<int32_t>(g_select, static_cast<uintptr_t>(g_offCursor));
    if (g_offRandom >= 0 && IsReadable(reinterpret_cast<const char*>(g_select) + g_offRandom, 1))
        g_random = Field<uint8_t>(g_select, static_cast<uintptr_t>(g_offRandom)) != 0;
}

} // namespace

void SetEnabled(bool on)
{
    if (on == g_enabled)
        return;
    g_enabled = on;
    if (!on) {
        g_select = nullptr;
        g_selectedId = g_cursorId = -1;
        g_random = false;
        g_mode = Mode::Idle;
        g_inPass = false;
        g_world.clear();
        g_classKind.clear();
    }
}

void OnPresent()
{
    if (!g_enabled)
        return;
    const uint64_t now = GetTickCount64();
    if (now - g_lastWorldMs >= WorldEveryMs) {
        g_lastWorldMs = now;
        const std::string name = NameOf(unreal::GetWorld());
        if (name != g_world) {
            const std::string old = g_world;
            g_world = name;
            if (!name.empty())
                OnWorldChanged(old, name, now);
        }
    }
    if (g_select)
        ReadSelect(now);
    if (g_mode == Mode::Idle)
        return;
    if (g_mode == Mode::LevelProbe) { LevelProbeStep(now); return; }
    if (g_mode == Mode::FindManager && !g_levelProbed && now - g_modeStartMs > LevelProbeAfterMs) { g_levelProbed = true; g_mode = Mode::LevelProbe; g_inPass = false; g_cursor = 0; return; }
    if (g_mode == Mode::NameProbe) {
        if (now - g_modeStartMs > ProbeMaxMs) { LOG_F(INFO, "STAGE name probe: gave up (too slow)"); g_probeFound.clear(); g_sigHitsFound.clear(); ++g_probeDone; SetMode(Mode::Idle, now); return; }
        ProbeStep(now);
        return;
    }
    const uint64_t limit = g_mode == Mode::FindSelect ? FindSelectMaxMs : FindManagerMaxMs;
    if (now - g_modeStartMs > limit) {
        if (g_mode == Mode::FindManager)
        {
            LOG_F(INFO, "STAGE watch: no stage manager was found in this level; stage / manager classes seen:");
            for (const auto& [name, count] : g_seenNames)
                LOG_F(INFO, "STAGE watch:   %s x%d", name.c_str(), count);
        }
        SetMode(Mode::Idle, now);
        return;
    }
    ScanStep(now);
}

bool StartNameProbe(int stageNumber, const std::vector<std::string>& signatures)
{
    if (!g_enabled || g_mode != Mode::Idle || stageNumber <= 0 || stageNumber > 99)
        return false;
    g_probeStage = stageNumber; g_probeFound.clear(); g_sigHitsFound.clear(); g_sigs = signatures;
    SetMode(Mode::NameProbe, GetTickCount64());
    return true;
}
std::vector<std::string> NameProbeSigHits() { return g_sigHitsFound; }
bool NameProbeRunning() { return g_mode == Mode::NameProbe; }
uint32_t NameProbeDone() { return g_probeDone; }
int NameProbeStage() { return g_probeStage; }
std::vector<std::string> NameProbeNames() { return g_probeFound; }

bool SelectActive() { return g_select != nullptr; }
int SelectedId() { return g_selectedId; }
int CursorId() { return g_cursorId; }
bool RandomTile() { return g_random || g_selectedId == 255; }
int ConfirmedId() { return g_confirmedId; }
uint64_t ConfirmedAtMs() { return g_confirmedAt; }
int LoadedStage() { return g_loaded; }
uint32_t FoundCounter() { return g_foundCounter; }
uint32_t NoStageCounter() { return g_noStageCounter; }
uint64_t LevelStartMs() { return g_levelStartMs; }
uint64_t FoundAtMs() { return g_foundAtMs; }
std::string WorldName() { return g_world; }

std::string Status()
{
    char buffer[160];
    snprintf(buffer, sizeof buffer, "stage watch: level %s, %s, last stage %d", g_world.empty() ? "(unknown)" : g_world.c_str(),
             g_select ? "stage select open" : "no stage select", g_loaded);
    return buffer;
}

} // namespace t8e::StageWatch
