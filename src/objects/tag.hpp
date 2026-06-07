#pragma once
// tag.hpp — Tag object

#include <cstdint>
#include <ostream>
#include <span>
#include <string>
#include <vector>

/// A parsed git tag object (lightweight tags are just refs, not objects).
/// This represents an annotated tag.
struct Tag {
    std::string object;     ///< SHA-1 hex of the tagged object
    std::string type;       ///< type of tagged object ("commit", "blob", etc.)
    std::string tag_name;   ///< tag name
    std::string tagger;     ///< tagger identity + timestamp
    std::string message;    ///< tag message
};

/// Parse raw payload bytes into a Tag struct.
[[nodiscard]] Tag parse_tag(std::span<const uint8_t> data);

/// Pretty-print a tag (raw text passthrough).
void pretty_print_tag(const Tag& t, std::ostream& out);
