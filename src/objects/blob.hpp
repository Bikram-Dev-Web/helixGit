#pragma once
// blob.hpp — Blob object

#include <cstdint>
#include <span>
#include <vector>

/// A git blob is just raw file content.
struct Blob {
    std::vector<uint8_t> content;
};

/// Construct a Blob from raw payload bytes (the part after the header null byte).
[[nodiscard]] Blob parse_blob(std::span<const uint8_t> data);
