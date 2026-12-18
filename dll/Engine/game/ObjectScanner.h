#pragma once
// Walks all engine objects a slice at a time and reports the live ones of chosen classes. Game thread only.

#include <chrono>
#include <cstdint>
#include <functional>
#include <unordered_map>
#include <vector>

#include "Engine/game/Unreal.h"

namespace t8e {

class ObjectScanner {
public:
    // Called with the object, its GObjects slot, and the position of its class in classNames.
    using Visitor = std::function<void(unreal::UObject* object, uint32_t index, size_t which)>;

    explicit ObjectScanner(std::vector<const char*> classNames) : m_classNames(std::move(classNames)) {}

    void Step(uint32_t slots, const Visitor& visit);
    void FullPass(const Visitor& visit);

private:
    void BeginPass();
    size_t Match(unreal::UClass* cls); // m_classes.size() if none
    std::vector<const char*> m_classNames;
    std::vector<unreal::UClass*> m_classes;
    std::unordered_map<unreal::UClass*, size_t> m_matches;
    std::chrono::steady_clock::time_point m_lastLookup;
    uint32_t m_cursor = 0;
};

} // namespace t8e
