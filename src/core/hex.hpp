#pragma once
// hex.hpp — Binary ↔ hex conversion utilities (header-only)

#include <array>
#include <cstdint>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

/// Convert raw bytes to lowercase hex string.
template <typename ByteRange>
[[nodiscard]] inline std::string to_hex(const ByteRange& bytes) {
    constexpr char kHex[] = "0123456789abcdef";
    std::string out;
    out.reserve(std::size(bytes) * 2);
    for (uint8_t b : bytes) {
        out.push_back(kHex[b >> 4]);
        out.push_back(kHex[b & 0x0F]);
    }
    return out;
}

/// Convert a 20-byte array to its 40-char hex string.
[[nodiscard]] inline std::string to_hex(const std::array<uint8_t, 20>& bytes) {
    constexpr char kHex[] = "0123456789abcdef";
    std::string out;
    out.reserve(40);
    for (uint8_t b : bytes) {
        out.push_back(kHex[b >> 4]);
        out.push_back(kHex[b & 0x0F]);
    }
    return out;
}

/// Decode a hex string (must have even length, valid hex chars) into bytes.
/// Throws std::invalid_argument on bad input.
[[nodiscard]] inline std::vector<uint8_t> from_hex(std::string_view hex) {
    if (hex.size() % 2 != 0)
        throw std::invalid_argument("from_hex: odd-length hex string");

    auto nibble = [](char c) -> uint8_t {
        if (c >= '0' && c <= '9') return static_cast<uint8_t>(c - '0');
        if (c >= 'a' && c <= 'f') return static_cast<uint8_t>(c - 'a' + 10);
        if (c >= 'A' && c <= 'F') return static_cast<uint8_t>(c - 'A' + 10);
        throw std::invalid_argument(std::string("from_hex: invalid hex char '") + c + "'");
    };

    std::vector<uint8_t> out;
    out.reserve(hex.size() / 2);
    for (std::size_t i = 0; i < hex.size(); i += 2)
        out.push_back(static_cast<uint8_t>((nibble(hex[i]) << 4) | nibble(hex[i + 1])));
    return out;
}

/// Decode exactly 40-char hex into a 20-byte array.
/// Throws std::invalid_argument if length != 40 or bad chars.
[[nodiscard]] inline std::array<uint8_t, 20> from_hex20(std::string_view hex) {
    if (hex.size() != 40)
        throw std::invalid_argument("from_hex20: expected 40-char hex, got " +
                                    std::to_string(hex.size()));
    auto v = from_hex(hex);
    std::array<uint8_t, 20> arr{};
    std::copy(v.begin(), v.end(), arr.begin());
    return arr;
}
