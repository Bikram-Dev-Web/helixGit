// test_sha1.cpp — SHA-1 unit tests using Catch2

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "core/sha1.hpp"
#include "core/hex.hpp"

// ── Known SHA-1 test vectors (from FIPS 180 / RFC 3174) ──────────────────────

TEST_CASE("SHA-1 of empty string", "[sha1]") {
    // SHA-1("") = da39a3ee5e6b4b0d3255bfef95601890afd80709
    const std::vector<uint8_t> empty{};
    std::string hex = sha1_hex(std::span<const uint8_t>(empty.data(), empty.size()));
    REQUIRE(hex == "da39a3ee5e6b4b0d3255bfef95601890afd80709");
}

TEST_CASE("SHA-1 of 'abc'", "[sha1]") {
    // SHA-1("abc") = a9993e364706816aba3e25717850c26c9cd0d89d
    std::string s = "abc";
    auto bytes = std::span<const uint8_t>(reinterpret_cast<const uint8_t*>(s.data()), s.size());
    REQUIRE(sha1_hex(bytes) == "a9993e364706816aba3e25717850c26c9cd0d89d");
}

TEST_CASE("SHA-1 of 'The quick brown fox jumps over the lazy dog'", "[sha1]") {
    // SHA-1 = 2fd4e1c67a2d28fced849ee1bb76e7391b93eb12
    std::string s = "The quick brown fox jumps over the lazy dog";
    auto bytes = std::span<const uint8_t>(reinterpret_cast<const uint8_t*>(s.data()), s.size());
    REQUIRE(sha1_hex(bytes) == "2fd4e1c67a2d28fced849ee1bb76e7391b93eb12");
}

TEST_CASE("SHA-1 sha1_bytes returns correct 20-byte array", "[sha1]") {
    std::string s = "abc";
    auto bytes = std::span<const uint8_t>(reinterpret_cast<const uint8_t*>(s.data()), s.size());
    auto result = sha1_bytes(bytes);
    REQUIRE(result.size() == 20);
    // First byte of SHA-1("abc") is 0xa9
    REQUIRE(result[0] == 0xa9);
    REQUIRE(result[1] == 0x99);
}

TEST_CASE("SHA-1 git object header — blob 'hello\\n'", "[sha1]") {
    // git hash-object on a file containing "hello\n" (echo hello > file):
    // Expected: ce013625030ba8dba906f756967f9e9ca394464a
    std::string content = "hello\n";
    std::string header  = "blob " + std::to_string(content.size()) + '\0';

    std::vector<uint8_t> full;
    for (char c : header)  full.push_back(static_cast<uint8_t>(c));
    for (char c : content) full.push_back(static_cast<uint8_t>(c));

    std::string hex = sha1_hex(std::span<const uint8_t>(full.data(), full.size()));
    REQUIRE(hex == "ce013625030ba8dba906f756967f9e9ca394464a");
}
