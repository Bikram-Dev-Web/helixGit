// test_index.cpp — Git binary index v2 parser tests using Catch2

#include <catch2/catch_test_macros.hpp>

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "core/hex.hpp"
#include "core/sha1.hpp"
#include "index/index.hpp"

namespace fs = std::filesystem;

// ── helpers ────────────────────────────────────────────────────────────────────

static void write_u32_be(std::vector<uint8_t>& buf, uint32_t v) {
    buf.push_back((v >> 24) & 0xFF);
    buf.push_back((v >> 16) & 0xFF);
    buf.push_back((v >>  8) & 0xFF);
    buf.push_back( v        & 0xFF);
}

static void write_u16_be(std::vector<uint8_t>& buf, uint16_t v) {
    buf.push_back((v >> 8) & 0xFF);
    buf.push_back( v       & 0xFF);
}

/// Build a minimal but valid git index v2 binary blob in memory.
static std::vector<uint8_t> build_minimal_index(const std::string& path,
                                                 const std::array<uint8_t, 20>& sha1,
                                                 uint32_t mode = 0100644) {
    std::vector<uint8_t> buf;

    // Header: "DIRC" + version=2 + entry_count=1
    buf.push_back('D'); buf.push_back('I'); buf.push_back('R'); buf.push_back('C');
    write_u32_be(buf, 2);  // version
    write_u32_be(buf, 1);  // entry count

    // One entry — record entry start for padding calculation
    std::size_t entry_start = buf.size();

    write_u32_be(buf, 0);  // ctime_s
    write_u32_be(buf, 0);  // ctime_ns
    write_u32_be(buf, 0);  // mtime_s
    write_u32_be(buf, 0);  // mtime_ns
    write_u32_be(buf, 0);  // dev
    write_u32_be(buf, 0);  // ino
    write_u32_be(buf, mode); // mode
    write_u32_be(buf, 0);  // uid
    write_u32_be(buf, 0);  // gid
    write_u32_be(buf, 0);  // file_size

    // SHA-1 (20 bytes)
    buf.insert(buf.end(), sha1.begin(), sha1.end());

    // Flags (2 bytes) — name length in low 12 bits
    uint16_t name_len = static_cast<uint16_t>(std::min(path.size(), std::size_t(0xFFF)));
    write_u16_be(buf, name_len);

    // Path + NUL
    for (char c : path) buf.push_back(static_cast<uint8_t>(c));
    buf.push_back(0);

    // Padding to 8-byte alignment
    std::size_t entry_size = buf.size() - entry_start;
    std::size_t padded     = (entry_size + 7) & ~7ULL;
    std::size_t pad_bytes  = padded - entry_size;
    for (std::size_t i = 0; i < pad_bytes; ++i) buf.push_back(0);

    // Footer: SHA-1 of all preceding bytes
    auto checksum = sha1_bytes(std::span<const uint8_t>(buf.data(), buf.size()));
    buf.insert(buf.end(), checksum.begin(), checksum.end());

    return buf;
}

static fs::path write_temp_index(const std::vector<uint8_t>& data) {
    fs::path p = fs::temp_directory_path() / "gitpp_test_index_temp";
    std::ofstream f(p, std::ios::binary);
    f.write(reinterpret_cast<const char*>(data.data()),
            static_cast<std::streamsize>(data.size()));
    return p;
}

// ── tests ─────────────────────────────────────────────────────────────────────

TEST_CASE("Parse minimal valid index with one entry", "[index]") {
    std::array<uint8_t, 20> sha{};
    sha[0] = 0xAB; sha[1] = 0xCD;

    auto raw = build_minimal_index("hello.txt", sha);
    auto p   = write_temp_index(raw);

    auto idx = parse_index(p);
    REQUIRE(idx.version == 2);
    REQUIRE(idx.entries.size() == 1);
    REQUIRE(idx.entries[0].path == "hello.txt");
    REQUIRE(idx.entries[0].mode == 0100644u);
    REQUIRE(idx.entries[0].sha1[0] == 0xAB);
    REQUIRE(idx.entries[0].sha1[1] == 0xCD);

    fs::remove(p);
}

TEST_CASE("Index write then re-read is idempotent", "[index]") {
    std::array<uint8_t, 20> sha{};
    sha[5] = 0xFF;

    auto raw = build_minimal_index("src/main.cpp", sha);
    auto p   = write_temp_index(raw);

    auto idx1 = parse_index(p);
    write_index(idx1, p);
    auto idx2 = parse_index(p);

    REQUIRE(idx2.entries.size() == idx1.entries.size());
    REQUIRE(idx2.entries[0].path == idx1.entries[0].path);
    REQUIRE(idx2.entries[0].sha1 == idx1.entries[0].sha1);
    REQUIRE(idx2.entries[0].mode == idx1.entries[0].mode);

    fs::remove(p);
}

TEST_CASE("Parse empty index (no entries)", "[index]") {
    std::vector<uint8_t> buf;
    buf.push_back('D'); buf.push_back('I'); buf.push_back('R'); buf.push_back('C');
    // version=2, count=0
    for (uint8_t b : std::vector<uint8_t>{0,0,0,2, 0,0,0,0}) buf.push_back(b);
    // checksum
    auto cs = sha1_bytes(std::span<const uint8_t>(buf.data(), buf.size()));
    buf.insert(buf.end(), cs.begin(), cs.end());

    auto p   = write_temp_index(buf);
    auto idx = parse_index(p);
    REQUIRE(idx.entries.empty());
    fs::remove(p);
}
