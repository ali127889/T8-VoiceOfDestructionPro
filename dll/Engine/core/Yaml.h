#pragma once
// A tiny stand-in for the part of yaml-cpp the ported mods use, so their Load / Save code runs unchanged but reads and writes
// the mod's own settings file (keys "x_en_<mod>_<name>" in the VoiceChat section). Nothing here touches the disk by itself.
#include <exception>
#include <map>
#include <mutex>
#include <string>

namespace t8e {

// One flat list of "path" -> text. Paths look like "Fov.WantedFOV".
class SettingsStore {
public:
    static SettingsStore& Instance();
    bool Has(const std::string& path);
    bool HasPrefix(const std::string& prefix);   // any stored key that starts with this text
    bool Get(const std::string& path, std::string& out);
    void Set(const std::string& path, const std::string& value);
    void Remove(const std::string& path);
    void Clear();
    std::map<std::string, std::string> Snapshot();
    void Replace(std::map<std::string, std::string> all);
private:
    std::mutex m_mutex;
    std::map<std::string, std::string> m_values;
};

} // namespace t8e

namespace YAML {

struct Exception : std::exception {};

class Node {
public:
    Node() = default;
    explicit Node(std::string path) : m_path(std::move(path)), m_valid(true) {}
    explicit operator bool() const { return m_valid && (t8e::SettingsStore::Instance().Has(m_path) || t8e::SettingsStore::Instance().HasPrefix(m_path + "_")); }   // "is this key (or this section, with keys below it) stored?"
    Node operator[](const char* key) const { return Node(m_valid ? m_path + "_" + key : std::string()); }
    Node operator[](const std::string& key) const { return (*this)[key.c_str()]; }
    Node& operator=(bool v) { Put(v ? "true" : "false"); return *this; }
    Node& operator=(int v) { Put(std::to_string(v)); return *this; }
    Node& operator=(unsigned v) { Put(std::to_string(v)); return *this; }
    Node& operator=(long long v) { Put(std::to_string(v)); return *this; }
    Node& operator=(unsigned long long v) { Put(std::to_string(v)); return *this; }
    Node& operator=(float v) { char b[48]; snprintf(b, sizeof b, "%.6g", static_cast<double>(v)); Put(b); return *this; }
    Node& operator=(double v) { char b[48]; snprintf(b, sizeof b, "%.9g", v); Put(b); return *this; }
    Node& operator=(const std::string& v) { Put(v); return *this; }
    Node& operator=(const char* v) { Put(v); return *this; }
    void remove(const std::string& key) const { if (m_valid) t8e::SettingsStore::Instance().Remove(m_path + "_" + key); }
    template <typename T> T as() const;
    bool Read(std::string& out) const { return m_valid && t8e::SettingsStore::Instance().Get(m_path, out); }
private:
    void Put(const std::string& v) { if (m_valid) t8e::SettingsStore::Instance().Set(m_path, v); }
    std::string m_path;
    bool m_valid = false;
};

template <> inline bool Node::as<bool>() const { std::string s; if (!Read(s)) throw Exception(); return s == "true" || s == "1"; }
template <> inline int Node::as<int>() const { std::string s; if (!Read(s)) throw Exception(); try { return std::stoi(s); } catch (...) { throw Exception(); } }
template <> inline float Node::as<float>() const { std::string s; if (!Read(s)) throw Exception(); try { return std::stof(s); } catch (...) { throw Exception(); } }
template <> inline double Node::as<double>() const { std::string s; if (!Read(s)) throw Exception(); try { return std::stod(s); } catch (...) { throw Exception(); } }
template <> inline unsigned long long Node::as<unsigned long long>() const { std::string s; if (!Read(s)) throw Exception(); try { return std::stoull(s); } catch (...) { throw Exception(); } }
template <> inline std::string Node::as<std::string>() const { std::string s; if (!Read(s)) throw Exception(); return s; }

} // namespace YAML

namespace t8e {

template <typename T>
T Get(const YAML::Node& node, const char* key, T fallback)
{
    try {
        if (node && node[key])
            return node[key].as<T>();
    } catch (const YAML::Exception&) {
    }
    return fallback;
}

} // namespace t8e
