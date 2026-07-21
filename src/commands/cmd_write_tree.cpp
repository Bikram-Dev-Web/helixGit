// cmd_write_tree.cpp — `gitpp write-tree`

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <iostream>
#include <map>
#include <string>
#include <vector>

#include "core/hex.hpp"
#include "core/path_utils.hpp"
#include "index/index.hpp"
#include "objects/object.hpp"
#include "objects/tree.hpp"
#include "store/object_store.hpp"

namespace fs = std::filesystem;

struct TreeNode {
    std::map<std::string, TreeNode> subdirs;
    std::vector<TreeEntry> files;
};

static std::string write_tree_recursive(const fs::path& gd, const TreeNode& node) {
    Tree t;
    
    // 1. Process subdirectories recursively
    for (const auto& [name, subdir] : node.subdirs) {
        std::string sha_hex = write_tree_recursive(gd, subdir);
        TreeEntry e;
        e.mode = "40000"; // Tree mode
        e.name = name;
        e.sha1 = from_hex20(sha_hex);
        t.entries.push_back(std::move(e));
    }
    
    // 2. Add files
    for (const auto& f : node.files) {
        t.entries.push_back(f);
    }
    
    // 3. Sort entries (Git requires sorting as if directories had a trailing slash)
    std::sort(t.entries.begin(), t.entries.end(), [](const TreeEntry& a, const TreeEntry& b) {
        std::string nameA = a.name + (a.mode == "40000" || a.mode == "040000" ? "/" : "");
        std::string nameB = b.name + (b.mode == "40000" || b.mode == "040000" ? "/" : "");
        return nameA < nameB;
    });
    
    std::vector<uint8_t> data = serialize_tree(t);
    return object_store::write_object(gd, ObjectType::Tree, data);
}

std::string cmd_write_tree() {
    fs::path gd = path_utils::git_dir();
    fs::path index_path = gd / "index";

    GitIndex idx;
    if (fs::exists(index_path)) {
        idx = parse_index(index_path);
    }
    
    TreeNode root;
    
    // Build the hierarchy
    for (const auto& entry : idx.entries) {
        std::string path_str = entry.path;
        TreeNode* current = &root;
        
        size_t start = 0;
        size_t end = path_str.find('/');
        while (end != std::string::npos) {
            std::string dir_name = path_str.substr(start, end - start);
            current = &current->subdirs[dir_name];
            start = end + 1;
            end = path_str.find('/', start);
        }
        
        std::string file_name = path_str.substr(start);
        TreeEntry te;
        char mode_buf[32];
        std::snprintf(mode_buf, sizeof(mode_buf), "%o", entry.mode);
        te.mode = mode_buf;
        te.name = file_name;
        te.sha1 = entry.sha1;
        
        current->files.push_back(std::move(te));
    }
    
    // Write and output root tree SHA-1
    return write_tree_recursive(gd, root);
}
