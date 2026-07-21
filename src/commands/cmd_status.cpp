// cmd_status.cpp — `gitpp status`

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "core/hex.hpp"
#include "core/path_utils.hpp"
#include "core/sha1.hpp"
#include "index/index.hpp"

namespace fs = std::filesystem;

void cmd_status() {
    fs::path gd = path_utils::git_dir();
    fs::path repo_root = gd.parent_path();
    fs::path index_path = gd / "index";

    GitIndex idx;
    if (fs::exists(index_path)) {
        idx = parse_index(index_path);
    }
    
    std::map<std::string, IndexEntry> index_map;
    for (const auto& e : idx.entries) {
        index_map[e.path] = e;
    }
    
    std::set<std::string> untracked;
    std::set<std::string> modified;
    std::set<std::string> deleted;
    
    // Traverse working directory
    for (auto it = fs::recursive_directory_iterator(repo_root); it != fs::recursive_directory_iterator(); ++it) {
        if (it->is_directory() && it->path().filename() == ".git") {
            it.disable_recursion_pending(); // Skip .git directory
            continue;
        }
        
        if (it->is_regular_file()) {
            fs::path rel = fs::relative(it->path(), repo_root);
            std::string path_str = rel.generic_string();
            
            auto idx_it = index_map.find(path_str);
            if (idx_it == index_map.end()) {
                untracked.insert(path_str);
            } else {
                // Check if modified by hashing it (in real git, stat caching is used first)
                std::ifstream f(it->path(), std::ios::binary);
                if (f) {
                    std::vector<uint8_t> content((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
                    
                    std::string header = "blob " + std::to_string(content.size()) + '\0';
                    std::vector<uint8_t> full;
                    full.reserve(header.size() + content.size());
                    for (char c : header) full.push_back(static_cast<uint8_t>(c));
                    full.insert(full.end(), content.begin(), content.end());
                    
                    std::string hex = sha1_hex(full);
                    if (hex != to_hex(idx_it->second.sha1)) {
                        modified.insert(path_str);
                    }
                }
            }
        }
    }
    
    // Check for deleted files (in index but not in workspace)
    for (const auto& [path_str, entry] : index_map) {
        fs::path p = repo_root / path_str;
        if (!fs::exists(p)) {
            deleted.insert(path_str);
        }
    }
    
    std::cout << "Changes not staged for commit (Workspace vs Index):\n";
    for (const auto& m : modified) std::cout << "  modified: " << m << '\n';
    for (const auto& d : deleted)  std::cout << "  deleted:  " << d << '\n';
    if (modified.empty() && deleted.empty()) std::cout << "  (none)\n";
    
    std::cout << "\nUntracked files:\n";
    for (const auto& u : untracked) std::cout << "  " << u << '\n';
    if (untracked.empty()) std::cout << "  (none)\n";
}
