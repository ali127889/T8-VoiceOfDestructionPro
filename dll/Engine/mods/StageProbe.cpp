#include "Engine/mods/StageProbe.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "Engine/core/Log.h"
#include "Engine/core/Memory.h"
#include "Engine/game/Unreal.h"

namespace t8e::StageProbe {

using unreal::Field;
using Clock = std::chrono::steady_clock;

namespace {

constexpr uint32_t SlotsPerFrame = 6000;       // engine objects looked at per rendered frame (a whole pass takes about a second)
constexpr size_t MaxFound = 200;               // objects followed at the same time
constexpr int PerClassCap = 12;                // of one class with "stage" in its name
constexpr int ExtraClassCap = 4;               // of one class found by the extra words (loading screen, match setup)
constexpr size_t MaxProps = 320;               // properties written per class
constexpr int MaxChangesPerProp = 20;          // after that a number that keeps changing is muted
constexpr int MaxLines = 4000;                 // the research stops by itself after this many lines
constexpr auto AutoStopAfter = std::chrono::minutes(10);
constexpr auto ReadEvery = std::chrono::milliseconds(300);
constexpr const char* Words[] = { "stage", "mapselect", "fieldselect" };
// Where the game keeps the chosen stage before the fight level is there: the loading / VS screen and the match setup (build 224).
constexpr const char* ExtraWords[] = { "loading", "versus", "wbp_ui_vs", "vsscreen", "gameinstance", "matchinfo", "battleinfo", "battlesetting", "battleparam", "matchsetting" };

struct Prop {
    std::string Name, Type;
    int Offset = 0, Size = 0;
};

struct Found {
    unreal::UObject* Object = nullptr;
    uint32_t Index = 0;
    std::string Class, Name;
    std::vector<Prop> Props;        // the readable number-like properties
    std::vector<uint64_t> Last;     // their values at the last read
    std::vector<uint8_t> Valid;     // the value could be read
    std::vector<int> Changes;       // changes seen for each
};

struct Candidate {
    unreal::UObject* Object;
    uint32_t Index;
};

bool g_running = false;
bool g_dumpPending = false;   // one full report is wanted when the pass in progress ends
bool g_fullReport = false;
bool g_inPass = false;
uint32_t g_cursor = 0;
int g_lines = 0;
int g_passes = 0;
Clock::time_point g_started, g_lastRead;
std::string g_world;
std::vector<Found> g_found;
std::vector<Candidate> g_candidates;                          // this pass
std::unordered_map<unreal::UClass*, int> g_classKind;         // 0 no, 1 yes, 2 look at the object's own name (data tables / data assets)
std::unordered_map<std::string, int> g_classCount;
std::unordered_set<std::string> g_listedClasses;
unreal::UClass* g_objectClass = nullptr;
bool g_objectClassLooked = false;

void Out(const char* fmt, ...)
{
    if (g_lines >= MaxLines)
        return;
    char buffer[900];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buffer, sizeof buffer, fmt, args);
    va_end(args);
    ++g_lines;
    LOG_F(INFO, "STAGE %s", buffer);
    if (g_lines == MaxLines)
        LOG_F(INFO, "STAGE line limit reached, the research stops");
}

std::string Lower(std::string text)
{
    for (char& c : text)
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return text;
}

bool HasWord(const std::string& lowerText)
{
    for (const char* word : Words)
        if (lowerText.find(word) != std::string::npos)
            return true;
    return false;
}

bool HasExtraWord(const std::string& lowerText)
{
    for (const char* word : ExtraWords)
        if (lowerText.find(word) != std::string::npos)
            return true;
    return false;
}

// A pointer that really is the object of its GObjects slot (so its name can be read safely).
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

// 0: not interesting, 1: the class (or a parent) has "stage" in its name, 2: a data table / data asset: look at the object's own name,
// 3: the class has one of the extra words (loading, versus, game instance, match setup) in its name.
int ClassKind(unreal::UClass* cls)
{
    auto [it, isNew] = g_classKind.try_emplace(cls, 0);
    if (!isNew)
        return it->second;
    int kind = 0;
    int depth = 0;
    for (auto* c = cls; c && depth < 8 && IsReadable(c, 0x60); c = Field<unreal::UClass*>(c, unreal::Offsets::SuperStruct), ++depth) {
        const std::string name = Lower(unreal::GetName(c));
        if (HasWord(name)) {
            kind = 1;
            break;
        }
        if (HasExtraWord(name))
            kind = 3;
        else if (kind == 0 && (name.find("datatable") != std::string::npos || name.find("dataasset") != std::string::npos))
            kind = 2;
    }
    it->second = kind;
    return kind;
}

void BeginPass()
{
    g_classKind.clear(); // class addresses can be reused after unloading
    g_classCount.clear();
    g_candidates.clear();
    g_cursor = 0;
}

void VisitSlot(uint32_t index)
{
    unreal::UObject* object = unreal::ObjectAt(index);
    if (!object || unreal::IsTemplateOrDying(object))
        return;
    auto* cls = Field<unreal::UClass*>(object, unreal::Offsets::ClassPrivate);
    if (!cls || !IsReadable(cls, 0x60))
        return;
    const int kind = ClassKind(cls);
    if (kind == 0)
        return;
    if (kind == 2 && !HasWord(Lower(unreal::GetName(object))))
        return;
    if (g_candidates.size() >= MaxFound)
        return;
    int& count = g_classCount[unreal::GetName(cls)];
    if (count >= (kind == 3 ? ExtraClassCap : PerClassCap))
        return;
    ++count;
    g_candidates.push_back({ object, index });
}

unreal::UClass* ObjectClass()
{
    if (!g_objectClassLooked) {
        g_objectClassLooked = true;
        g_objectClass = unreal::FindClass("Object", false);
    }
    return g_objectClass;
}

bool IsNumberLike(const std::string& type)
{
    return type == "IntProperty" || type == "UInt32Property" || type == "Int64Property" || type == "UInt64Property" || type == "Int16Property" ||
           type == "UInt16Property" || type == "Int8Property" || type == "ByteProperty" || type == "EnumProperty" || type == "BoolProperty" ||
           type == "ObjectProperty" || type == "ArrayProperty";
}

bool ReadValue(const void* object, const Prop& prop, uint64_t& out)
{
    int size = prop.Size;
    uintptr_t address = reinterpret_cast<uintptr_t>(object) + static_cast<uintptr_t>(prop.Offset);
    if (prop.Type == "ArrayProperty") {
        address += 8; // TArray: data pointer, then the count
        size = 4;
    } else if (prop.Type == "ObjectProperty") {
        size = 8;
    } else if (prop.Type == "BoolProperty") {
        size = 1;
    }
    if (size != 1 && size != 2 && size != 4 && size != 8)
        return false;
    if (!IsReadable(reinterpret_cast<const void*>(address), static_cast<size_t>(size)))
        return false;
    out = 0;
    std::memcpy(&out, reinterpret_cast<const void*>(address), static_cast<size_t>(size));
    return true;
}

std::string ValueText(const Prop& prop, uint64_t value)
{
    char buffer[160];
    if (prop.Type == "ObjectProperty") {
        if (!value)
            return "null";
        const std::string name = NameOf(reinterpret_cast<const void*>(value));
        snprintf(buffer, sizeof buffer, "%s", name.empty() ? "(object)" : name.c_str());
        return buffer;
    }
    if (prop.Type == "ArrayProperty") {
        snprintf(buffer, sizeof buffer, "num=%d", static_cast<int32_t>(value));
        return buffer;
    }
    if (prop.Type == "IntProperty" || prop.Type == "Int64Property" || prop.Type == "Int16Property" || prop.Type == "Int8Property") {
        const int shift = 64 - 8 * (std::max)(1, (std::min)(8, prop.Size));
        snprintf(buffer, sizeof buffer, "%lld", static_cast<long long>(static_cast<int64_t>(value << shift) >> shift));
        return buffer;
    }
    snprintf(buffer, sizeof buffer, "%llu", static_cast<unsigned long long>(value));
    return buffer;
}

std::string ShortType(std::string type)
{
    const size_t at = type.rfind("Property");
    if (at != std::string::npos && at + 8 == type.size())
        type.erase(at);
    return type;
}

void LoadProps(Found& found, unreal::UClass* cls)
{
    for (const auto& info : unreal::PropertiesOf(cls, ObjectClass())) {
        if (!IsNumberLike(info.Type))
            continue;
        found.Props.push_back({ info.Name, info.Type, info.Offset, info.ElementSize });
    }
    if (found.Props.size() > MaxProps)
        found.Props.resize(MaxProps);
    found.Last.assign(found.Props.size(), 0);
    found.Valid.assign(found.Props.size(), 0);
    found.Changes.assign(found.Props.size(), 0);
    for (size_t i = 0; i < found.Props.size(); ++i) {
        uint64_t value = 0;
        if (ReadValue(found.Object, found.Props[i], value)) {
            found.Last[i] = value;
            found.Valid[i] = 1;
        }
    }
}

void WriteClassProps(unreal::UClass* cls, const std::string& className)
{
    if (!g_listedClasses.insert(className).second)
        return;
    const auto props = unreal::PropertiesOf(cls, ObjectClass());
    std::string line;
    int number = 0;
    size_t shown = 0;
    for (const auto& info : props) {
        if (shown++ >= MaxProps)
            break;
        char part[200];
        snprintf(part, sizeof part, " %s:%s@0x%X(%d)", info.Name.c_str(), ShortType(info.Type).c_str(), info.Offset, info.ElementSize);
        line += part;
        if (line.size() > 600) {
            Out("PROPS %s #%d:%s", className.c_str(), ++number, line.c_str());
            line.clear();
        }
    }
    if (!line.empty() || number == 0)
        Out("PROPS %s #%d:%s", className.c_str(), ++number, line.c_str());
}

void WriteValues(const Found& found, const char* tag)
{
    std::string line;
    int number = 0;
    for (size_t i = 0; i < found.Props.size(); ++i) {
        if (!found.Valid[i])
            continue;
        char part[240];
        snprintf(part, sizeof part, " %s=%s", found.Props[i].Name.c_str(), ValueText(found.Props[i], found.Last[i]).c_str());
        line += part;
        if (line.size() > 600) {
            Out("%s %s/%s #%d:%s", tag, found.Class.c_str(), found.Name.c_str(), ++number, line.c_str());
            line.clear();
        }
    }
    if (!line.empty())
        Out("%s %s/%s #%d:%s", tag, found.Class.c_str(), found.Name.c_str(), ++number, line.c_str());
}

void WriteObject(const Found& found, const char* tag)
{
    const void* outer = Field<void*>(found.Object, unreal::Offsets::OuterPrivate);
    Out("%s class=%s name=%s outer=%s slot=%u", tag, found.Class.c_str(), found.Name.c_str(), NameOf(outer).c_str(), found.Index);
}

void FinishPass()
{
    ++g_passes;
    std::vector<Found> next;
    next.reserve(g_candidates.size());
    std::vector<size_t> isNew;
    for (const auto& candidate : g_candidates) {
        bool kept = false;
        for (auto& old : g_found)
            if (old.Index == candidate.Index && old.Object == candidate.Object && old.Object) {
                next.push_back(std::move(old));
                old.Object = nullptr; // moved
                kept = true;
                break;
            }
        if (kept)
            continue;
        Found fresh;
        fresh.Object = candidate.Object;
        fresh.Index = candidate.Index;
        auto* cls = Field<unreal::UClass*>(candidate.Object, unreal::Offsets::ClassPrivate);
        fresh.Class = unreal::GetName(cls);
        fresh.Name = unreal::GetName(candidate.Object);
        LoadProps(fresh, cls);
        isNew.push_back(next.size());
        next.push_back(std::move(fresh));
    }
    for (const auto& old : g_found)
        if (old.Object)
            Out("GONE class=%s name=%s slot=%u", old.Class.c_str(), old.Name.c_str(), old.Index);

    if (g_fullReport) {
        g_listedClasses.clear();
        Out("REPORT pass %d: %zu stage objects", g_passes, next.size());
        for (const auto& found : next) {
            WriteObject(found, "OBJ");
            WriteClassProps(Field<unreal::UClass*>(found.Object, unreal::Offsets::ClassPrivate), found.Class);
            WriteValues(found, "VAL");
        }
        g_fullReport = false;
    } else {
        for (size_t at : isNew) {
            WriteObject(next[at], "NEW");
            WriteClassProps(Field<unreal::UClass*>(next[at].Object, unreal::Offsets::ClassPrivate), next[at].Class);
            WriteValues(next[at], "VAL");
        }
    }
    g_found = std::move(next);
    g_dumpPending = false;
}

void ReadAll()
{
    for (auto& found : g_found) {
        if (!found.Object || unreal::ObjectAt(found.Index) != found.Object)
            continue;
        for (size_t i = 0; i < found.Props.size(); ++i) {
            uint64_t value = 0;
            if (!ReadValue(found.Object, found.Props[i], value)) {
                found.Valid[i] = 0;
                continue;
            }
            if (found.Valid[i] && found.Last[i] != value && found.Changes[i] <= MaxChangesPerProp) {
                ++found.Changes[i];
                if (found.Changes[i] > MaxChangesPerProp)
                    Out("MUTED %s/%s %s (keeps changing)", found.Class.c_str(), found.Name.c_str(), found.Props[i].Name.c_str());
                else
                    Out("CHG %s/%s %s@0x%X: %s -> %s", found.Class.c_str(), found.Name.c_str(), found.Props[i].Name.c_str(), found.Props[i].Offset,
                        ValueText(found.Props[i], found.Last[i]).c_str(), ValueText(found.Props[i], value).c_str());
            }
            found.Last[i] = value;
            found.Valid[i] = 1;
        }
    }
}

void WatchWorld()
{
    void* world = unreal::GetWorld();
    const std::string name = NameOf(world);
    if (name != g_world) {
        Out("WORLD %s -> %s", g_world.empty() ? "(none)" : g_world.c_str(), name.empty() ? "(none)" : name.c_str());
        g_world = name;
    }
}

void BeginResearch(bool full)
{
    if (full)
        g_fullReport = true;
    g_inPass = false;
}

} // namespace

void Start()
{
    if (g_running)
        return;
    g_running = true;
    g_lines = 0;
    g_passes = 0;
    g_found.clear();
    g_world.clear();
    g_started = Clock::now();
    g_lastRead = g_started;
    g_dumpPending = true;
    BeginResearch(true);
    Out("START (objects are searched by the word 'stage' in class names, plus loading / versus / game instance / match setup)");
}

void Stop()
{
    if (!g_running && !g_dumpPending)
        return;
    Out("STOP after %d passes, %d lines", g_passes, g_lines);
    g_running = false;
    g_dumpPending = false;
    g_inPass = false;
    g_found.clear();
    g_candidates.clear();
}

bool Running()
{
    return g_running;
}

void DumpNow()
{
    if (g_lines >= MaxLines)
        g_lines = 0; // a new report may be written after a stopped run
    g_dumpPending = true;
    BeginResearch(true);
}

void OnPresent()
{
    if (!g_running && !g_dumpPending)
        return;
    if (g_running && Clock::now() - g_started > AutoStopAfter) {
        Out("the research was running for 10 minutes and stops by itself");
        Stop();
        return;
    }
    if (g_running && g_lines >= MaxLines) {
        Stop();
        return;
    }
    const uint32_t count = unreal::ObjectCount();
    if (!count)
        return;
    if (!g_inPass) {
        BeginPass();
        g_inPass = true;
    }
    const uint32_t end = (std::min)(count, g_cursor + SlotsPerFrame);
    for (; g_cursor < end; ++g_cursor)
        VisitSlot(g_cursor);
    if (g_cursor >= count) {
        g_inPass = false;
        FinishPass();
    }
    if (g_running) {
        const auto now = Clock::now();
        if (now - g_lastRead >= ReadEvery) {
            g_lastRead = now;
            WatchWorld();
            ReadAll();
        }
    }
}

std::string Status()
{
    char buffer[200];
    if (g_running) {
        size_t alive = 0;
        for (const auto& found : g_found)
            if (found.Object)
                ++alive;
        snprintf(buffer, sizeof buffer, "stage research: running (%zu stage objects, %d lines, %d passes)", alive, g_lines, g_passes);
    } else if (g_dumpPending) {
        snprintf(buffer, sizeof buffer, "stage research: writing one report");
    } else {
        snprintf(buffer, sizeof buffer, "stage research: off");
    }
    return buffer;
}

} // namespace t8e::StageProbe
