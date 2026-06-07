#pragma once
// sha1.hpp — SHA-1 hashing via OpenSSL EVP API (OpenSSL 3.x compatible)

#include <array>
#include <cstdint>
#include <filesystem>
#include <span>
#include <string>

/// Compute SHA-1 digest of `data`, returning raw 20-byte hash.
std::array<uint8_t, 20> sha1_bytes(std::span<const uint8_t> data);

/// Compute SHA-1 digest of `data`, returning lowercase 40-char hex string.
std::string sha1_hex(std::span<const uint8_t> data);

/// Compute SHA-1 digest of the entire file at `p`, returning lowercase 40-char hex.
/// Throws std::runtime_error if the file cannot be opened.
std::string sha1_hex_of_file(const std::filesystem::path& p);
