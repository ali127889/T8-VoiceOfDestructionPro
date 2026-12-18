#include "Engine/core/Memory.h"

#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>

#include "Engine/core/Log.h"
#include "Engine/core/Paths.h"

namespace t8e {

ModuleRange GetMainModule()
{
    auto base = reinterpret_cast<uintptr_t>(GetModuleHandleA(nullptr));
    auto dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    auto nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
    return { base, nt->OptionalHeader.SizeOfImage };
}

uint32_t GetMainModuleTimeDateStamp()
{
    auto base = reinterpret_cast<uintptr_t>(GetModuleHandleA(nullptr));
    auto dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    return reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + dos->e_lfanew)->FileHeader.TimeDateStamp;
}

bool IsReadable(const void* address, size_t size)
{
    if (!address)
        return false;
    MEMORY_BASIC_INFORMATION mbi;
    auto p = reinterpret_cast<uintptr_t>(address);
    const uintptr_t end = p + (size ? size : 1);
    while (p < end) {
        if (!VirtualQuery(reinterpret_cast<void*>(p), &mbi, sizeof(mbi)) || mbi.State != MEM_COMMIT
            || (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD)))
            return false;
        p = reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize;
    }
    return true;
}

struct CompiledPattern {
    std::vector<int> bytes; // -1 = wildcard
};

// 0x18010c450 / 0x180116570 / 0x180116a40
static CompiledPattern Compile(const std::string& pattern)
{
    CompiledPattern compiled;
    std::istringstream stream(pattern);
    std::string token;
    while (stream >> token) {
        if (token == "??") {
            compiled.bytes.push_back(-1);
            continue;
        }
        if (token.size() > 2)
            throw std::invalid_argument("Pattern member: " + token + " has more than 2 characters in it.");
        compiled.bytes.push_back(std::stoi(token, nullptr, 16));
    }
    return compiled;
}

// Boyer-Moore-Horspool (0x18010b280); shifts only use bytes after the last wildcard.
static void SearchRegion(const uint8_t* begin, size_t size, const CompiledPattern& p, std::vector<uintptr_t>& hits)
{
    const size_t n = p.bytes.size();
    if (!n || size < n)
        return;

    size_t lastWildcard = 0;
    bool hasWildcard = false;
    for (size_t i = 0; i < n; ++i)
        if (p.bytes[i] < 0) {
            lastWildcard = i;
            hasWildcard = true;
        }
    const size_t maxShift = hasWildcard ? (n - 1 - lastWildcard ? n - 1 - lastWildcard : 1) : n;

    size_t shift[256];
    for (size_t& s : shift)
        s = maxShift;
    for (size_t i = hasWildcard ? lastWildcard + 1 : 0; i + 1 < n; ++i)
        shift[p.bytes[i]] = n - 1 - i;

    for (size_t pos = 0; pos + n <= size;) {
        size_t i = n;
        while (i > 0 && (p.bytes[i - 1] < 0 || p.bytes[i - 1] == begin[pos + i - 1]))
            --i;
        if (i == 0)
            hits.push_back(reinterpret_cast<uintptr_t>(begin + pos));
        size_t s = shift[begin[pos + n - 1]];
        pos += s ? s : 1;
    }
}

std::vector<uintptr_t> ScanModule(const ModuleRange& module, const std::string& pattern)
{
    const CompiledPattern compiled = Compile(pattern);
    std::vector<uintptr_t> hits;

    const uintptr_t end = module.Base + module.Size;
    MEMORY_BASIC_INFORMATION mbi;
    for (uintptr_t p = module.Base; p < end && VirtualQuery(reinterpret_cast<void*>(p), &mbi, sizeof(mbi));
         p = reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize) {
        if (mbi.State != MEM_COMMIT || (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD)))
            continue;
        uintptr_t lo = (std::max)(reinterpret_cast<uintptr_t>(mbi.BaseAddress), module.Base);
        uintptr_t hi = (std::min)(reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize, end);
        SearchRegion(reinterpret_cast<const uint8_t*>(lo), hi - lo, compiled, hits);
    }
    return hits;
}

uintptr_t FindUniquePattern(const ModuleRange& module, const std::string& pattern)
{
    std::vector<uintptr_t> hits = ScanModule(module, pattern);
    if (hits.empty())
        throw ScanMemoryError("Couldn't find byte pattern", pattern);
    if (hits.size() > 1)
        throw ScanMemoryError("Found more than 1 address for pattern", pattern);
    return hits.front();
}

BytePatternsCache& BytePatternsCache::Instance()
{
    static BytePatternsCache instance;
    return instance;
}

// patterns.txt: first line "<exe TimeDateStamp>", then "<rva><TAB><pattern>" per line. A different game build starts a new file.
BytePatternsCache::BytePatternsCache()
    : m_path(Paths::PatternsCache()), m_timestamp(GetMainModuleTimeDateStamp())
{
    std::ifstream file{ std::filesystem::path(m_path) };
    std::string line;
    if (!file || !std::getline(file, line))
        return;
    try {
        if (std::stoul(line) != m_timestamp)
            return; // another game build: nothing here is valid
        while (std::getline(file, line)) {
            const size_t tab = line.find('\t');
            if (tab == std::string::npos)
                continue;
            m_entries[line.substr(tab + 1)] = std::stoull(line.substr(0, tab));
        }
    } catch (const std::exception& e) {
        LOG_F(WARNING, "Could not read the pattern list: %s", e.what());
        m_entries.clear();
    }
}

std::optional<uint64_t> BytePatternsCache::Find(const std::string& pattern) const
{
    auto it = m_entries.find(pattern);
    if (it == m_entries.end())
        return std::nullopt;
    return it->second;
}

void BytePatternsCache::Store(const std::string& pattern, uint64_t rva)
{
    auto it = m_entries.find(pattern);
    if (it != m_entries.end() && it->second == rva)
        return;
    m_entries[pattern] = rva;
    m_dirty = true;
}

void BytePatternsCache::Save()
{
    if (!m_dirty)
        return;
    m_dirty = false;
    std::ofstream out(std::filesystem::path(m_path), std::ios::trunc);
    if (!out)
        return;
    out << m_timestamp << "\n";
    for (const auto& [pattern, rva] : m_entries)
        out << rva << "\t" << pattern << "\n";
}

uintptr_t ResolvePattern(const std::string& pattern)
{
    const ModuleRange module = GetMainModule();
    BytePatternsCache& cache = BytePatternsCache::Instance();

    uintptr_t match;
    if (auto rva = cache.Find(pattern))
        match = module.Base + *rva;
    else
        match = FindUniquePattern(module, pattern);

    cache.Store(pattern, match - module.Base);
    return match;
}

uintptr_t ResolveAddress(const std::string& pattern, const std::vector<int64_t>& jumps)
{
    uintptr_t p = ResolvePattern(pattern);
    if (jumps.empty())
        return p;
    for (size_t i = 0; i + 1 < jumps.size(); ++i) {
        auto rel = SafeRead<int32_t>(p + jumps[i]);
        if (!rel)
            throw ScanMemoryError("Won't be able to read address", pattern);
        p = p + jumps[i] + 4 + *rel;
    }
    return p + jumps.back();
}

int64_t ResolveStructOffset(const std::string& pattern, const std::vector<int64_t>& jumps)
{
    int64_t v = static_cast<int64_t>(ResolvePattern(pattern));
    if (jumps.empty())
        return v;
    for (size_t i = 0; i + 1 < jumps.size(); ++i) {
        auto disp = SafeRead<int32_t>(static_cast<uintptr_t>(v + jumps[i]));
        if (!disp)
            return 0;
        v = *disp;
    }
    return v + jumps.back();
}

std::optional<uintptr_t> FollowPointerChain(uintptr_t base, const std::vector<int64_t>& offsets)
{
    uintptr_t address = base;
    for (size_t i = 0; i + 1 < offsets.size(); ++i) {
        auto next = SafeRead<uintptr_t>(address + offsets[i]);
        if (!next || !*next)
            return std::nullopt;
        address = *next;
    }
    return offsets.empty() ? address : address + offsets.back();
}

void** FindVTable(const char* typeName)
{
    const ModuleRange game = GetMainModule();
    auto* base = reinterpret_cast<const uint8_t*>(game.Base);
    const size_t length = std::strlen(typeName) + 1;
    auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
    auto* sections = IMAGE_FIRST_SECTION(nt);
    const auto forEachData = [&](auto visit) -> const uint8_t* {
        for (int i = 0; i < nt->FileHeader.NumberOfSections; ++i) {
            if (sections[i].Characteristics & IMAGE_SCN_MEM_EXECUTE)
                continue;
            const uint8_t* begin = base + sections[i].VirtualAddress;
            if (!IsReadable(begin, sections[i].Misc.VirtualSize))
                continue;
            for (const uint8_t* p = begin; p + 64 < begin + sections[i].Misc.VirtualSize; p += 4)
                if (visit(p))
                    return p;
        }
        return nullptr;
    };
    const uint8_t* locator = nullptr;
    forEachData([&](const uint8_t* name) { // the name can also occur elsewhere, so try every match
        if (*name != '.' || std::memcmp(name, typeName, length) != 0)
            return false;
        const auto typeRva = static_cast<uint32_t>(name - 0x10 - base);
        locator = forEachData([&](const uint8_t* p) {
            auto* v = reinterpret_cast<const uint32_t*>(p);
            return v[0] == 1 && v[3] == typeRva && v[5] == static_cast<uint32_t>(p - base);
        });
        return locator != nullptr;
    });
    if (!locator)
        return nullptr;
    const uint8_t* slot = forEachData([&](const uint8_t* p) {
        return reinterpret_cast<uintptr_t>(p) % 8 == 0 && *reinterpret_cast<const uint64_t*>(p) == reinterpret_cast<uint64_t>(locator);
    });
    return slot ? reinterpret_cast<void**>(const_cast<uint8_t*>(slot + 8)) : nullptr;
}

bool PatchSlot(void** slot, void* function)
{
    DWORD old;
    if (!VirtualProtect(slot, sizeof(void*), PAGE_READWRITE, &old))
        return false;
    *slot = function;
    VirtualProtect(slot, sizeof(void*), old, &old);
    return true;
}

} // namespace t8e
