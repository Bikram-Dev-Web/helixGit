// test_diff.cpp — Myers diff algorithm tests

#include <catch2/catch_test_macros.hpp>
#include <string>
#include <vector>

#include "core/myers.hpp"

using namespace diff;

TEST_CASE("Myers Diff: Identical files", "[diff]") {
    std::vector<std::string> a = {"line1", "line2", "line3"};
    std::vector<std::string> b = {"line1", "line2", "line3"};

    auto edits = myers_diff(a, b);
    
    REQUIRE(edits.size() == 3);
    for (const auto& e : edits) {
        REQUIRE(e.type == EditType::Keep);
    }
}

TEST_CASE("Myers Diff: Insertions and Deletions", "[diff]") {
    std::vector<std::string> a = {"A", "B", "C", "A", "B", "B", "A"};
    std::vector<std::string> b = {"C", "B", "A", "B", "A", "C"};

    auto edits = myers_diff(a, b);
    
    // A shortest edit script could be:
    // - A
    // - B
    //   C
    // + B
    //   A
    //   B
    // - B
    //   A
    // + C
    
    int keeps = 0, inserts = 0, deletes = 0;
    for (const auto& e : edits) {
        if (e.type == EditType::Keep) keeps++;
        if (e.type == EditType::Insert) inserts++;
        if (e.type == EditType::Delete) deletes++;
    }
    
    // The exact path might differ depending on preference of insert vs delete,
    // but the total number of differences (D) is constant.
    // D should be 5 for this string pair (LCS length is 4, D = (7-4) + (6-4) = 3 + 2 = 5)
    REQUIRE(inserts + deletes == 5);
}

TEST_CASE("Myers Diff: Completely different files", "[diff]") {
    std::vector<std::string> a = {"hello"};
    std::vector<std::string> b = {"world"};

    auto edits = myers_diff(a, b);
    REQUIRE(edits.size() == 2);
    // Usually deletes then inserts
    int inserts = 0, deletes = 0;
    for (const auto& e : edits) {
        if (e.type == EditType::Insert) inserts++;
        if (e.type == EditType::Delete) deletes++;
    }
    REQUIRE(inserts == 1);
    REQUIRE(deletes == 1);
}
