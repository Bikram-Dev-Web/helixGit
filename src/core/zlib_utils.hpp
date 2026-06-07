#pragma once
// zlib_utils.hpp — zlib compress / decompress wrappers

#include <cstdint>
#include <filesystem>
#include <span>
#include <vector>

/// Compress `input` with zlib (Z_BEST_SPEED, zlib format).
/// Throws std::runtime_error on failure.
std::vector<uint8_t> zlib_compress(std::span<const uint8_t> input);

/// Decompress zlib-compressed `input`.
/// Throws std::runtime_error on failure or corrupt data.
std::vector<uint8_t> zlib_decompress(std::span<const uint8_t> input);

/// Open file at `p` in binary mode, read all bytes, then zlib-decompress.
/// Throws std::runtime_error if the file cannot be opened or decompression fails.
std::vector<uint8_t> zlib_decompress_file(const std::filesystem::path& p);
