#pragma once
// A tiny zip writer (files stored, not compressed) for the diagnostics bundle. Standard C++ only.
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
namespace diagzip {
inline uint32_t Crc32(uint32_t crc, const uint8_t* d, size_t n) {
    static uint32_t table[256]; static bool init = false;
    if (!init) { for (uint32_t i = 0; i < 256; ++i) { uint32_t c = i; for (int k = 0; k < 8; ++k) c = (c & 1) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1); table[i] = c; } init = true; }
    crc = ~crc; for (size_t i = 0; i < n; ++i) crc = table[(crc ^ d[i]) & 0xFF] ^ (crc >> 8); return ~crc;
}
class Writer {
    struct Entry { std::string name; uint32_t crc = 0, size = 0, offset = 0; uint16_t dtime = 0, ddate = 0; };
    std::ofstream f_; std::vector<Entry> es_; bool ok_ = true;
    void U16(uint16_t v) { char b[2] = {static_cast<char>(v & 255), static_cast<char>(v >> 8)}; f_.write(b, 2); }
    void U32(uint32_t v) { U16(static_cast<uint16_t>(v & 0xFFFF)); U16(static_cast<uint16_t>(v >> 16)); }
public:
    bool Open(const std::filesystem::path& p) { f_.open(p, std::ios::binary | std::ios::trunc); ok_ = static_cast<bool>(f_); return ok_; }
    // Adds one file from memory. Returns false when it cannot be added (too big, or the zip failed).
    bool Add(const std::string& name, const void* data, size_t n, std::time_t when = 0) {
        if (!ok_ || n > 0xF0000000u || es_.size() >= 60000) return false;
        if (!when) when = std::time(nullptr);
        std::tm t{};
#ifdef _WIN32
        localtime_s(&t, &when);
#else
        localtime_r(&when, &t);
#endif
        Entry e; e.name = name; e.size = static_cast<uint32_t>(n); e.crc = Crc32(0, static_cast<const uint8_t*>(data), n); e.offset = static_cast<uint32_t>(f_.tellp());
        e.dtime = static_cast<uint16_t>((t.tm_hour << 11) | (t.tm_min << 5) | (t.tm_sec / 2)); e.ddate = static_cast<uint16_t>(((std::max)(t.tm_year - 80, 0) << 9) | ((t.tm_mon + 1) << 5) | t.tm_mday);
        U32(0x04034b50); U16(20); U16(0x0800); U16(0); U16(e.dtime); U16(e.ddate); U32(e.crc); U32(e.size); U32(e.size); U16(static_cast<uint16_t>(name.size())); U16(0);
        f_.write(name.data(), static_cast<std::streamsize>(name.size())); if (n) f_.write(static_cast<const char*>(data), static_cast<std::streamsize>(n));
        ok_ = static_cast<bool>(f_); if (ok_) es_.push_back(e); return ok_;
    }
    bool Add(const std::string& name, const std::string& text) { return Add(name, text.data(), text.size()); }
    // Adds a file from disk; a file bigger than maxBytes is cut to its LAST maxBytes (the end of a log is what matters) and the name gets " (end only)".
    bool AddFile(const std::string& name, const std::filesystem::path& p, uint64_t maxBytes, bool* cut = nullptr) {
        std::error_code ec; const uint64_t sz = std::filesystem::file_size(p, ec); if (ec) return false;
        std::ifstream in(p, std::ios::binary); if (!in) return false;
        uint64_t take = sz; if (sz > maxBytes) { take = maxBytes; in.seekg(static_cast<std::streamoff>(sz - maxBytes)); if (cut) *cut = true; }
        std::string buf(static_cast<size_t>(take), '\0'); if (take) in.read(&buf[0], static_cast<std::streamsize>(take)); buf.resize(static_cast<size_t>(in.gcount()));
        const auto mt = std::filesystem::last_write_time(p, ec); std::time_t when = 0; (void)mt;
        return Add((sz > maxBytes) ? name + " (end only)" : name, buf.data(), buf.size(), when);
    }
    bool Close() {
        if (!ok_) return false;
        const uint32_t cdStart = static_cast<uint32_t>(f_.tellp());
        for (const auto& e : es_) {
            U32(0x02014b50); U16(20); U16(20); U16(0x0800); U16(0); U16(e.dtime); U16(e.ddate); U32(e.crc); U32(e.size); U32(e.size);
            U16(static_cast<uint16_t>(e.name.size())); U16(0); U16(0); U16(0); U16(0); U32(0); U32(e.offset); f_.write(e.name.data(), static_cast<std::streamsize>(e.name.size()));
        }
        const uint32_t cdEnd = static_cast<uint32_t>(f_.tellp());
        U32(0x06054b50); U16(0); U16(0); U16(static_cast<uint16_t>(es_.size())); U16(static_cast<uint16_t>(es_.size())); U32(cdEnd - cdStart); U32(cdStart); U16(0);
        f_.flush(); ok_ = static_cast<bool>(f_); f_.close(); return ok_;
    }
    size_t Count() const { return es_.size(); }
};
}
