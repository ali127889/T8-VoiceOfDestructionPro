#include "Engine/core/Yaml.h"

namespace t8e {

SettingsStore& SettingsStore::Instance()
{
    static SettingsStore store;
    return store;
}

bool SettingsStore::Has(const std::string& path)
{
    std::lock_guard lock(m_mutex);
    return m_values.count(path) != 0;
}

bool SettingsStore::HasPrefix(const std::string& prefix)
{
    std::lock_guard lock(m_mutex);
    auto it = m_values.lower_bound(prefix);
    return it != m_values.end() && it->first.compare(0, prefix.size(), prefix) == 0;
}

bool SettingsStore::Get(const std::string& path, std::string& out)
{
    std::lock_guard lock(m_mutex);
    auto it = m_values.find(path);
    if (it == m_values.end())
        return false;
    out = it->second;
    return true;
}

void SettingsStore::Set(const std::string& path, const std::string& value)
{
    std::lock_guard lock(m_mutex);
    m_values[path] = value;
}

void SettingsStore::Remove(const std::string& path)
{
    std::lock_guard lock(m_mutex);
    m_values.erase(path);
}

void SettingsStore::Clear()
{
    std::lock_guard lock(m_mutex);
    m_values.clear();
}

std::map<std::string, std::string> SettingsStore::Snapshot()
{
    std::lock_guard lock(m_mutex);
    return m_values;
}

void SettingsStore::Replace(std::map<std::string, std::string> all)
{
    std::lock_guard lock(m_mutex);
    m_values = std::move(all);
}

} // namespace t8e
