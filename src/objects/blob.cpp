// blob.cpp

#include "blob.hpp"

Blob parse_blob(std::span<const uint8_t> data) {
    return Blob{std::vector<uint8_t>(data.begin(), data.end())};
}
