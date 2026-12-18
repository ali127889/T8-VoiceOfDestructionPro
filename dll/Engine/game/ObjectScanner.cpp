#include "Engine/game/ObjectScanner.h"

namespace t8e {

using unreal::Field;

void ObjectScanner::BeginPass()
{
    // Classes can unload and their addresses be reused, so nothing is remembered across passes.
    m_matches.clear();
    m_classes.resize(m_classNames.size());
    // Finding a class that isn't loaded walks every object: not on every pass.
    const auto now = std::chrono::steady_clock::now();
    const bool lookForMissing = now - m_lastLookup > std::chrono::seconds(3);
    if (lookForMissing)
        m_lastLookup = now;
    for (size_t i = 0; i < m_classNames.size(); ++i)
        if (m_classes[i] || lookForMissing)
            m_classes[i] = unreal::FindClass(m_classNames[i], false);
}

size_t ObjectScanner::Match(unreal::UClass* cls)
{
    auto [it, isNew] = m_matches.try_emplace(cls, m_classes.size());
    if (isNew)
        for (auto* c = cls; c && it->second == m_classes.size(); c = Field<unreal::UClass*>(c, unreal::Offsets::SuperStruct))
            for (size_t i = 0; i < m_classes.size(); ++i)
                if (c == m_classes[i]) {
                    it->second = i;
                    break;
                }
    return it->second;
}

void ObjectScanner::Step(uint32_t slots, const Visitor& visit)
{
    const uint32_t count = unreal::ObjectCount();
    for (uint32_t n = 0; n < slots && count; ++n) {
        if (m_cursor == 0 || m_cursor >= count) {
            m_cursor = 0;
            BeginPass();
        }
        const uint32_t index = m_cursor++;
        unreal::UObject* object = unreal::ObjectAt(index);
        if (!object)
            continue;
        const size_t which = Match(Field<unreal::UClass*>(object, unreal::Offsets::ClassPrivate));
        if (which < m_classes.size() && !unreal::IsTemplateOrDying(object)
            && unreal::IsA(object, m_classes[which])) // the cached match may be out of date
            visit(object, index, which);
    }
}

void ObjectScanner::FullPass(const Visitor& visit)
{
    m_cursor = 0;
    m_lastLookup = {};
    Step(unreal::ObjectCount(), visit);
    m_cursor = 0;
}

} // namespace t8e
