#pragma once
// Byte-pattern scanner with a cache, and safe reads of game memory (docs/memory.md).

#include <windows.h>

#include <cstdint>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace t8e {

struct ScanMemoryError : std::runtime_error {
    ScanMemoryError(const std::string& what, const std::string& pattern)
        : std::runtime_error(what + ": " + pattern), Pattern(pattern) {}
    std::string Pattern;
};

struct ModuleRange {
    uintptr_t Base = 0;
    size_t Size = 0;
};

ModuleRange GetMainModule();
uint32_t GetMainModuleTimeDateStamp();

// Every hit of a "48 8B ?? ..." pattern in all committed, readable regions of the module.
std::vector<uintptr_t> ScanModule(const ModuleRange& module, const std::string& pattern);
uintptr_t FindUniquePattern(const ModuleRange& module, const std::string& pattern);

// Read-guard for game memory (the original uses IsBadReadPtr).
bool IsReadable(const void* address, size_t size);

// A class's vtable, found by its C++ type name (".?AVName@@"), which is stored in the exe. Null if there is none.
void** FindVTable(const char* typeName);
bool PatchSlot(void** slot, void* function); // replaces one vtable entry

template <typename T>
std::optional<T> SafeRead(uintptr_t address)
{
    if (!IsReadable(reinterpret_cast<const void*>(address), sizeof(T)))
        return std::nullopt;
    return *reinterpret_cast<const T*>(address);
}

// patterns.txt: the RVA of every pattern found, for this game build (see Memory.cpp).
class BytePatternsCache {
public:
    static BytePatternsCache& Instance();

    std::optional<uint64_t> Find(const std::string& pattern) const;
    void Store(const std::string& pattern, uint64_t rva);
    void Save();

private:
    BytePatternsCache();

    std::wstring m_path;
    std::map<std::string, uint64_t> m_entries;
    uint32_t m_timestamp;
    bool m_dirty = false;
};

// Scan (or take from cache) and return the match start.
uintptr_t ResolvePattern(const std::string& pattern);

// Addresses section: [[pattern, off..., extra], ptrOffsets...]
uintptr_t ResolveAddress(const std::string& pattern, const std::vector<int64_t>& jumps);
// StructOffsets section: [pattern, off..., extra]
int64_t ResolveStructOffset(const std::string& pattern, const std::vector<int64_t>& jumps);
// Classic multi-level pointer: deref after every add except the last.
std::optional<uintptr_t> FollowPointerChain(uintptr_t base, const std::vector<int64_t>& offsets);

// The result of one lookup.
struct Descriptor {
    bool Resolved = false;
    uintptr_t Value = 0;
};

} // namespace t8e
