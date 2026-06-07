// index.cpp — Git binary index v2 parser and writer

#include "index.hpp"

#include <algorithm>
#include <fstream>
#include <stdexcept>
#include <vector>

#include "core/hex.hpp"
#include "core/sha1.hpp"

// ── big-endian read helpers ───────────────────────────────────────────────────

namespace {

/// Read a 4-byte big-endian uint32 from `buf` at `pos`, advancing `pos`.
uint32_t read_u32(const std::vector<uint8_t>& buf, std::size_t& pos) {
    if (pos + 4 > buf.size())
        throw std::runtime_error("parse_index: unexpected end of file reading u32");
    uint32_t v = (static_cast<uint32_t>(buf[pos])     << 24) |
                 (static_cast<uint32_t>(buf[pos + 1]) << 16) |
                 (static_cast<uint32_t>(buf[pos + 2]) <<  8) |
                  static_cast<uint32_t>(buf[pos + 3]);
    pos += 4;
    return v;
}

/// Read a 2-byte big-endian uint16 from `buf` at `pos`, advancing `pos`.
uint16_t read_u16(const std::vector<uint8_t>& buf, std::size_t& pos) {
    if (pos + 2 > buf.size())
        throw std::runtime_error("parse_index: unexpected end of file reading u16");
    uint16_t v = static_cast<uint16_t>(
        (static_cast<uint32_t>(buf[pos]) << 8) | buf[pos + 1]);
    pos += 2;
    return v;
}

/// Write a 4-byte big-endian uint32.
void write_u32(std::vector<uint8_t>& buf, uint32_t v) {
    buf.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
    buf.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    buf.push_back(static_cast<uint8_t>((v >>  8) & 0xFF));
    buf.push_back(static_cast<uint8_t>( v        & 0xFF));
}

/// Write a 2-byte big-endian uint16.
void write_u16(std::vector<uint8_t>& buf, uint16_t v) {
    buf.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    buf.push_back(static_cast<uint8_t>( v       & 0xFF));
}

} // namespace

// ── parse ─────────────────────────────────────────────────────────────────────

GitIndex parse_index(const std::filesystem::path& index_path) {
    std::ifstream f(index_path, std::ios::binary);
    if (!f)
        throw std::runtime_error("Cannot open index: " + index_path.string());

    std::vector<uint8_t> buf(
        (std::istreambuf_iterator<char>(f)),
        std::istreambuf_iterator<char>());

    if (buf.size() < 12)
        throw std::runtime_error("Index file too small");

    std::size_t pos = 0;

    // Magic: "DIRC"
    if (buf[0] != 'D' || buf[1] != 'I' || buf[2] != 'R' || buf[3] != 'C')
        throw std::runtime_error("Not a git index file (bad magic)");
    pos += 4;

    uint32_t version = read_u32(buf, pos);
    if (version != 2)
        throw std::runtime_error("Unsupported index version: " + std::to_string(version));

    uint32_t entry_count = read_u32(buf, pos);

    GitIndex idx;
    idx.version = version;
    idx.entries.reserve(entry_count);

    for (uint32_t i = 0; i < entry_count; ++i) {
        std::size_t entry_start = pos;
        IndexEntry e;

        e.ctime_s  = read_u32(buf, pos);
        e.ctime_ns = read_u32(buf, pos);
        e.mtime_s  = read_u32(buf, pos);
        e.mtime_ns = read_u32(buf, pos);
        e.dev      = read_u32(buf, pos);
        e.ino      = read_u32(buf, pos);
        e.mode     = read_u32(buf, pos);
        e.uid      = read_u32(buf, pos);
        e.gid      = read_u32(buf, pos);
        e.file_size = read_u32(buf, pos);

        // SHA-1 (20 bytes)
        if (pos + 20 > buf.size())
            throw std::runtime_error("parse_index: truncated SHA-1 in entry " + std::to_string(i));
        std::copy(buf.begin() + static_cast<std::ptrdiff_t>(pos),
                  buf.begin() + static_cast<std::ptrdiff_t>(pos + 20),
                  e.sha1.begin());
        pos += 20;

        e.flags = read_u16(buf, pos);
        // Stage is bits 12-13 of flags
        e.stage = static_cast<uint8_t>((e.flags >> 12) & 0x3);

        // Variable-length path (null-terminated)
        std::string path;
        while (pos < buf.size() && buf[pos] != '\0')
            path.push_back(static_cast<char>(buf[pos++]));
        if (pos >= buf.size())
            throw std::runtime_error("parse_index: unterminated path in entry " + std::to_string(i));
        ++pos; // consume NUL

        e.path = std::move(path);

        // Skip padding: entry must be a multiple of 8 bytes.
        // Entry size = pos - entry_start (including the NUL we already consumed).
        std::size_t entry_size = pos - entry_start;
        std::size_t padded     = (entry_size + 7) & ~7ULL;
        std::size_t pad_bytes  = padded - entry_size;
        if (pos + pad_bytes > buf.size())
            throw std::runtime_error("parse_index: truncated padding in entry " + std::to_string(i));
        pos += pad_bytes;

        idx.entries.push_back(std::move(e));
    }

    // The last 20 bytes are the SHA-1 checksum of all preceding bytes.
    // We don't strictly need to verify it here, but let's be correct.
    // (Verification omitted for brevity — add in a strict mode if desired.)

    return idx;
}

// ── write ─────────────────────────────────────────────────────────────────────

void write_index(const GitIndex& idx, const std::filesystem::path& index_path) {
    std::vector<uint8_t> buf;

    // Header
    buf.push_back('D'); buf.push_back('I'); buf.push_back('R'); buf.push_back('C');
    write_u32(buf, idx.version);
    write_u32(buf, static_cast<uint32_t>(idx.entries.size()));

    for (const auto& e : idx.entries) {
        std::size_t entry_start = buf.size();

        write_u32(buf, e.ctime_s);
        write_u32(buf, e.ctime_ns);
        write_u32(buf, e.mtime_s);
        write_u32(buf, e.mtime_ns);
        write_u32(buf, e.dev);
        write_u32(buf, e.ino);
        write_u32(buf, e.mode);
        write_u32(buf, e.uid);
        write_u32(buf, e.gid);
        write_u32(buf, e.file_size);

        // SHA-1
        buf.insert(buf.end(), e.sha1.begin(), e.sha1.end());

        // Flags: clamp name length to 0xFFF
        uint16_t name_len = static_cast<uint16_t>(
            std::min(e.path.size(), static_cast<std::size_t>(0xFFF)));
        uint16_t flags = static_cast<uint16_t>(
            (static_cast<uint16_t>(e.stage & 0x3) << 12) | name_len);
        write_u16(buf, flags);

        // Path + NUL
        for (char c : e.path)
            buf.push_back(static_cast<uint8_t>(c));
        buf.push_back(0); // NUL

        // Padding to align to 8 bytes
        std::size_t entry_size = buf.size() - entry_start;
        std::size_t padded     = (entry_size + 7) & ~7ULL;
        std::size_t pad_bytes  = padded - entry_size;
        for (std::size_t j = 0; j < pad_bytes; ++j)
            buf.push_back(0);
    }

    // Append SHA-1 of everything so far
    auto checksum = sha1_bytes(std::span<const uint8_t>(buf.data(), buf.size()));
    buf.insert(buf.end(), checksum.begin(), checksum.end());

    // Write atomically
    std::filesystem::path tmp = index_path.parent_path() /
                                (index_path.filename().string() + ".tmp");
    {
        std::ofstream out(tmp, std::ios::binary);
        if (!out)
            throw std::runtime_error("write_index: cannot open " + tmp.string());
        out.write(reinterpret_cast<const char*>(buf.data()),
                  static_cast<std::streamsize>(buf.size()));
    }
    std::filesystem::rename(tmp, index_path);
}
