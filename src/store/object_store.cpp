// object_store.cpp — Loose object read/write

#include "object_store.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "core/hex.hpp"
#include "core/sha1.hpp"
#include "core/zlib_utils.hpp"

namespace object_store {

namespace fs = std::filesystem;

// ── helpers ───────────────────────────────────────────────────────────────────

/// Build `<type> <size>\0<data>` in one buffer.
static std::vector<uint8_t> make_store_bytes(ObjectType type,
                                              std::span<const uint8_t> data) {
    std::string header =
        std::string(type_to_string(type)) + ' ' + std::to_string(data.size()) + '\0';

    std::vector<uint8_t> full;
    full.reserve(header.size() + data.size());
    full.insert(full.end(),
                reinterpret_cast<const uint8_t*>(header.data()),
                reinterpret_cast<const uint8_t*>(header.data() + header.size()));
    full.insert(full.end(), data.begin(), data.end());
    return full;
}

/// Return the loose-object path for a given 40-char hex SHA-1.
static fs::path object_path(const fs::path& git_dir, std::string_view hex40) {
    return git_dir / "objects" / std::string(hex40.substr(0, 2)) /
           std::string(hex40.substr(2));
}

// ── write ─────────────────────────────────────────────────────────────────────

std::string write_object(const fs::path& git_dir, ObjectType type,
                         std::span<const uint8_t> data) {
    auto full        = make_store_bytes(type, data);
    auto sha_bytes   = sha1_bytes(full);
    auto hex         = to_hex(sha_bytes);

    fs::path dest = object_path(git_dir, hex);

    // Already exists? Nothing to do.
    if (fs::exists(dest)) return hex;

    fs::create_directories(dest.parent_path());

    auto compressed = zlib_compress(full);

    // Write atomically: write to a temp file then rename.
    fs::path tmp = dest.parent_path() / (dest.filename().string() + ".tmp");
    {
        std::ofstream out(tmp, std::ios::binary);
        if (!out)
            throw std::runtime_error("write_object: cannot create " + tmp.string());
        out.write(reinterpret_cast<const char*>(compressed.data()),
                  static_cast<std::streamsize>(compressed.size()));
    }
    fs::rename(tmp, dest);
    return hex;
}

// ── prefix resolution ─────────────────────────────────────────────────────────

std::string resolve_sha(const fs::path& git_dir, std::string_view prefix) {
    if (prefix.size() < 4)
        throw std::runtime_error("Abbreviated SHA-1 too short (need >= 4 chars)");

    // Full 40-char SHA-1 — just verify it exists.
    if (prefix.size() == 40) {
        fs::path p = object_path(git_dir, prefix);
        if (!fs::exists(p)) throw ObjectNotFound(std::string(prefix));
        return std::string(prefix);
    }

    std::string dir_part(prefix.substr(0, 2));
    std::string file_prefix(prefix.substr(2));

    fs::path obj_dir = git_dir / "objects" / dir_part;
    if (!fs::is_directory(obj_dir))
        throw ObjectNotFound(std::string(prefix));

    std::vector<std::string> matches;
    for (const auto& entry : fs::directory_iterator(obj_dir)) {
        if (!entry.is_regular_file()) continue;
        std::string fname = entry.path().filename().string();
        if (fname.starts_with(file_prefix))
            matches.push_back(dir_part + fname);
    }

    if (matches.empty())    throw ObjectNotFound(std::string(prefix));
    if (matches.size() > 1) throw std::runtime_error("Ambiguous SHA-1 prefix: " + std::string(prefix));
    return matches[0];
}

// ── read ──────────────────────────────────────────────────────────────────────

GitObject read_object(const fs::path& git_dir, std::string_view sha1_hex_or_prefix) {
    std::string full_hex = resolve_sha(git_dir, sha1_hex_or_prefix);
    fs::path p           = object_path(git_dir, full_hex);

    auto raw = zlib_decompress_file(p);

    // Parse the header: "<type> <size>\0"
    auto null_pos = std::find(raw.begin(), raw.end(), uint8_t('\0'));
    if (null_pos == raw.end())
        throw std::runtime_error("Corrupt object " + full_hex + ": no null byte in header");

    std::string header(reinterpret_cast<const char*>(raw.data()),
                       static_cast<std::size_t>(null_pos - raw.begin()));

    auto space_pos = header.find(' ');
    if (space_pos == std::string::npos)
        throw std::runtime_error("Corrupt object header: " + header);

    std::string type_str = header.substr(0, space_pos);
    ObjectType  type     = string_to_type(type_str);

    // Payload starts right after the null byte.
    std::size_t payload_start =
        static_cast<std::size_t>(null_pos - raw.begin()) + 1;

    std::vector<uint8_t> payload(raw.begin() + static_cast<std::ptrdiff_t>(payload_start),
                                 raw.end());

    return GitObject{.type = type, .data = std::move(payload)};
}

} // namespace object_store
