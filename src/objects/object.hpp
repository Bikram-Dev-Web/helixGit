#pragma once
// object.hpp — GitObject base type and ObjectType enum

#include <cstdint>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

/// Git object types.
enum class ObjectType : uint8_t {
    Blob   = 1,
    Tree   = 2,
    Commit = 3,
    Tag    = 4,
};

/// Convert ObjectType to the canonical git string ("blob", "tree", etc.).
[[nodiscard]] inline std::string_view type_to_string(ObjectType t) {
    switch (t) {
        case ObjectType::Blob:   return "blob";
        case ObjectType::Tree:   return "tree";
        case ObjectType::Commit: return "commit";
        case ObjectType::Tag:    return "tag";
    }
    throw std::runtime_error("Unknown ObjectType");
}

/// Parse git type string to ObjectType.  Throws std::runtime_error on unknown.
[[nodiscard]] inline ObjectType string_to_type(std::string_view s) {
    if (s == "blob")   return ObjectType::Blob;
    if (s == "tree")   return ObjectType::Tree;
    if (s == "commit") return ObjectType::Commit;
    if (s == "tag")    return ObjectType::Tag;
    throw std::runtime_error("Unknown object type: " + std::string(s));
}

/// Raw parsed object (type + uncompressed payload bytes, *without* the header).
struct GitObject {
    ObjectType          type;
    std::vector<uint8_t> data; ///< raw payload (after the null terminator in the header)
};
