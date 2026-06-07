#pragma once
// index.hpp — Git binary index v2 parser

#include <array>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

/// One entry in the git index.
struct IndexEntry {
    // Timestamps
    uint32_t ctime_s  = 0;
    uint32_t ctime_ns = 0;
    uint32_t mtime_s  = 0;
    uint32_t mtime_ns = 0;

    // Stat data
    uint32_t dev  = 0;
    uint32_t ino  = 0;
    uint32_t mode = 0;   ///< e.g. 0100644
    uint32_t uid  = 0;
    uint32_t gid  = 0;
    uint32_t file_size = 0;

    std::array<uint8_t, 20> sha1{};  ///< object hash
    uint16_t flags = 0;              ///< bits 0-11: name len, bit 12: assume-valid, etc.
    uint8_t  stage = 0;              ///< merge stage (0 = normal, 1-3 = conflict)

    std::string path;   ///< relative path from repo root
};

/// Parsed git index.
struct GitIndex {
    uint32_t                version = 2;
    std::vector<IndexEntry> entries;
};

/// Parse a git index file (version 2).
/// Throws std::runtime_error on I/O or format errors.
[[nodiscard]] GitIndex parse_index(const std::filesystem::path& index_path);

/// Write a GitIndex back to disk (creates or overwrites).
/// Throws std::runtime_error on failure.
void write_index(const GitIndex& idx, const std::filesystem::path& index_path);
