#pragma once
// object_store.hpp — Read/write loose git objects

#include <filesystem>
#include <span>
#include <string>
#include <vector>

#include "objects/object.hpp"

namespace object_store {

/// Custom exception for "object not found" — callers can distinguish this
/// from other runtime errors.
struct ObjectNotFound : public std::runtime_error {
    explicit ObjectNotFound(const std::string& sha)
        : std::runtime_error("fatal: Not a valid object name: '" + sha + "'") {}
};

/// Write a loose object to `<git_dir>/objects/<xx>/<remaining38>`.
/// Computes the git header `"<type> <size>\0"`, prepends it to `data`,
/// SHA-1s the result, zlib-compresses, and writes to disk.
/// Returns the full 40-char hex SHA-1.
/// Throws std::runtime_error on I/O failure.
[[nodiscard]] std::string write_object(
    const std::filesystem::path& git_dir,
    ObjectType                   type,
    std::span<const uint8_t>     data);

/// Read a loose object from `git_dir`.
/// Accepts a full 40-char hex SHA-1 or any unambiguous prefix (>= 4 chars).
/// Throws ObjectNotFound if no match, std::runtime_error if ambiguous or
/// the stored data is corrupt.
[[nodiscard]] GitObject read_object(
    const std::filesystem::path& git_dir,
    std::string_view             sha1_hex_or_prefix);

/// Resolve a possibly-abbreviated SHA-1 to a full 40-char hex string.
/// Throws ObjectNotFound if not found, std::runtime_error if ambiguous.
[[nodiscard]] std::string resolve_sha(
    const std::filesystem::path& git_dir,
    std::string_view             prefix);

} // namespace object_store
