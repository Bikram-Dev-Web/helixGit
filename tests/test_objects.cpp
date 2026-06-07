// test_objects.cpp — Round-trip blob/tree/commit tests using Catch2

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

#include "core/hex.hpp"
#include "objects/blob.hpp"
#include "objects/commit.hpp"
#include "objects/tree.hpp"
#include "store/object_store.hpp"

namespace fs = std::filesystem;

// ── helper: create a temp git dir ─────────────────────────────────────────────

static fs::path make_temp_git_dir() {
    fs::path tmp = fs::temp_directory_path() / "gitpp_test_objects";
    fs::remove_all(tmp);
    fs::create_directories(tmp / "objects");
    return tmp;
}

// ── Blob round-trip ────────────────────────────────────────────────────────────

TEST_CASE("Blob write and read back", "[objects][blob]") {
    fs::path git_dir = make_temp_git_dir();

    std::string content = "Hello, gitpp!\n";
    std::vector<uint8_t> bytes(content.begin(), content.end());

    std::string sha = object_store::write_object(git_dir, ObjectType::Blob, bytes);
    REQUIRE(sha.size() == 40);

    auto obj = object_store::read_object(git_dir, sha);
    REQUIRE(obj.type == ObjectType::Blob);
    REQUIRE(obj.data == bytes);
}

TEST_CASE("Blob parse_blob round-trip", "[objects][blob]") {
    std::string content = "test content 12345";
    std::vector<uint8_t> bytes(content.begin(), content.end());

    Blob b = parse_blob(bytes);
    REQUIRE(b.content == bytes);
}

// ── Abbreviated SHA-1 lookup ───────────────────────────────────────────────────

TEST_CASE("Abbreviated SHA-1 resolves correctly", "[objects][sha1]") {
    fs::path git_dir = make_temp_git_dir();

    std::string content = "abbreviated sha test";
    std::vector<uint8_t> bytes(content.begin(), content.end());
    std::string full_sha = object_store::write_object(git_dir, ObjectType::Blob, bytes);

    // 7-char prefix
    std::string prefix7 = full_sha.substr(0, 7);
    std::string resolved = object_store::resolve_sha(git_dir, prefix7);
    REQUIRE(resolved == full_sha);
}

// ── Object not found ───────────────────────────────────────────────────────────

TEST_CASE("ObjectNotFound thrown for missing SHA", "[objects]") {
    fs::path git_dir = make_temp_git_dir();
    REQUIRE_THROWS_AS(
        object_store::read_object(git_dir, "0000000000000000000000000000000000000000"),
        object_store::ObjectNotFound
    );
}

// ── Commit parse ──────────────────────────────────────────────────────────────

TEST_CASE("Commit parse round-trip", "[objects][commit]") {
    std::string raw =
        "tree abc123def456abc123def456abc123def456abc123\n"
        "author Alice <alice@example.com> 1700000000 +0000\n"
        "committer Alice <alice@example.com> 1700000000 +0000\n"
        "\n"
        "Initial commit\n";

    std::vector<uint8_t> bytes(raw.begin(), raw.end());
    Commit c = parse_commit(bytes);

    REQUIRE(c.tree_sha == "abc123def456abc123def456abc123def456abc123");
    REQUIRE(c.parents.empty());
    REQUIRE(c.author    == "Alice <alice@example.com> 1700000000 +0000");
    REQUIRE(c.committer == "Alice <alice@example.com> 1700000000 +0000");
    REQUIRE(c.message   == "Initial commit");
}

// ── Tree parse ────────────────────────────────────────────────────────────────

TEST_CASE("Tree parse one entry", "[objects][tree]") {
    // Build a minimal tree binary: "100644 hello.txt\0" + 20 bytes of zeros
    std::vector<uint8_t> raw;
    std::string header = "100644 hello.txt";
    for (char c : header) raw.push_back(static_cast<uint8_t>(c));
    raw.push_back(0); // NUL
    for (int i = 0; i < 20; ++i) raw.push_back(0); // SHA-1 all zeros

    Tree t = parse_tree(raw);
    REQUIRE(t.entries.size() == 1);
    REQUIRE(t.entries[0].mode == "100644");
    REQUIRE(t.entries[0].name == "hello.txt");
    // SHA should be all zeros
    for (auto b : t.entries[0].sha1) REQUIRE(b == 0);
}
