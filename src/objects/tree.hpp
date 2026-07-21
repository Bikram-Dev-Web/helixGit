#pragma once
// tree.hpp — Tree object parsing and pretty-printing

#include <array>
#include <cstdint>
#include <ostream>
#include <span>
#include <string>
#include <vector>

/// One entry inside a git tree object.
struct TreeEntry {
    std::string             mode;   ///< e.g. "100644", "040000", "120000"
    std::string             name;   ///< filename (no path separator)
    std::array<uint8_t, 20> sha1;   ///< raw 20-byte SHA-1
};

/// A parsed git tree object.
struct Tree {
    std::vector<TreeEntry> entries;
};

/// Parse the raw payload bytes of a tree object into a Tree struct.
/// Throws std::runtime_error on malformed input.
[[nodiscard]] Tree parse_tree(std::span<const uint8_t> data);

/// Serialize a Tree object into raw payload bytes.
[[nodiscard]] std::vector<uint8_t> serialize_tree(const Tree& tree);

/// Pretty-print a tree in the style of `git cat-file -p <tree>`:
///   <mode> <type> <sha1_hex>    <name>
void pretty_print_tree(const Tree& tree, std::ostream& out);
