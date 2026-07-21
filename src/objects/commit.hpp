#pragma once
// commit.hpp — Commit object

#include <cstdint>
#include <ostream>
#include <span>
#include <string>
#include <vector>

/// A parsed git commit object.
struct Commit {
    std::string              tree_sha;    ///< 40-char hex SHA-1 of root tree
    std::vector<std::string> parents;     ///< 40-char hex SHA-1 of each parent
    std::string              author;      ///< full author line (after "author ")
    std::string              committer;   ///< full committer line
    std::string              message;     ///< commit message (everything after blank line)
};

/// Parse raw payload bytes into a Commit struct.
/// Throws std::runtime_error on malformed input.
[[nodiscard]] Commit parse_commit(std::span<const uint8_t> data);

/// Serialize a Commit object into raw bytes.
[[nodiscard]] std::vector<uint8_t> serialize_commit(const Commit& c);

/// Pretty-print a commit (same as raw text — already human-readable).
void pretty_print_commit(const Commit& c, std::ostream& out);
