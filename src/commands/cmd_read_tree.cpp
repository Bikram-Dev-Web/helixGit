// cmd_read_tree.cpp — `gitpp read-tree <tree-sha>`

#include <algorithm>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "core/hex.hpp"
#include "core/path_utils.hpp"
#include "index/index.hpp"
#include "objects/object.hpp"
#include "objects/tree.hpp"
#include "store/object_store.hpp"

namespace fs = std::filesystem;

static void read_tree_recursive(const fs::path& gd, const std::string& sha_hex, const std::string& prefix, GitIndex& idx) {
    auto obj = object_store::read_object(gd, sha_hex);
    if (obj.type != ObjectType::Tree) {
        throw std::runtime_error("read-tree: object " + sha_hex + " is not a tree");
    }
    
    Tree t = parse_tree(obj.data);
    for (const auto& e : t.entries) {
        std::string full_path = prefix.empty() ? e.name : prefix + "/" + e.name;
        
        if (e.mode == "40000" || e.mode == "040000") {
            // It's a tree, recurse
            read_tree_recursive(gd, to_hex(e.sha1), full_path, idx);
        } else {
            // It's a blob (or symlink)
            IndexEntry ie;
            // Since we are reading from a tree, we don't have stat data.
            // Leave timestamps and sizes as 0. 
            // In a real git checkout they'd be populated later.
            ie.mode = std::stoul(e.mode, nullptr, 8); // Parse octal string
            ie.sha1 = e.sha1;
            ie.path = full_path;
            ie.flags = static_cast<uint16_t>(ie.path.size() & 0x0FFF);
            idx.entries.push_back(std::move(ie));
        }
    }
}

void cmd_read_tree(const std::string& tree_sha) {
    fs::path gd = path_utils::git_dir();
    fs::path index_path = gd / "index";

    GitIndex idx; // Starts empty (overwriting current index)
    
    // Resolve prefix (allows short SHA1)
    std::string full_sha = object_store::resolve_sha(gd, tree_sha);
    
    read_tree_recursive(gd, full_sha, "", idx);
    
    // Entries must be sorted by path
    std::sort(idx.entries.begin(), idx.entries.end(), [](const IndexEntry& a, const IndexEntry& b) {
        return a.path < b.path;
    });
    
    write_index(idx, index_path);
}
