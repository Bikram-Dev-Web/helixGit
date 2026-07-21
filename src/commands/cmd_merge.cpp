// cmd_merge.cpp — `gitpp merge <branch>`

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <unordered_map>
#include <unordered_set>

#include "commands/commands.hpp"
#include "core/dag.hpp"
#include "core/hex.hpp"
#include "core/path_utils.hpp"
#include "core/refs.hpp"
#include "objects/commit.hpp"
#include "objects/tree.hpp"
#include "store/object_store.hpp"

namespace fs = std::filesystem;

static void get_tree_files_recursive(const fs::path& gd, const std::string& sha_hex, const std::string& prefix, std::unordered_map<std::string, std::string>& files) {
    if (sha_hex.empty()) return;
    auto obj = object_store::read_object(gd, sha_hex);
    if (obj.type != ObjectType::Tree) return;
    
    Tree t = parse_tree(obj.data);
    for (const auto& e : t.entries) {
        std::string full_path = prefix.empty() ? e.name : prefix + "/" + e.name;
        if (e.mode == "40000" || e.mode == "040000") {
            get_tree_files_recursive(gd, to_hex(e.sha1), full_path, files);
        } else {
            files[full_path] = to_hex(e.sha1);
        }
    }
}

static std::string read_blob_text(const fs::path& gd, const std::string& sha) {
    if (sha.empty()) return "";
    auto obj = object_store::read_object(gd, sha);
    return std::string(obj.data.begin(), obj.data.end());
}

void cmd_merge(const std::string& target_branch) {
    fs::path gd = path_utils::git_dir();
    fs::path workspace = gd.parent_path();
    
    std::string head_ref = refs::read_head(gd);
    auto head_sha = refs::resolve_ref(gd, head_ref);
    auto target_sha = refs::resolve_ref(gd, "refs/heads/" + target_branch);
    
    if (!head_sha || !target_sha) {
        std::cerr << "fatal: invalid branch\n";
        return;
    }
    
    auto lca_sha_opt = dag::find_lca(gd, *head_sha, *target_sha);
    if (!lca_sha_opt) {
        std::cerr << "fatal: refusing to merge unrelated histories\n";
        return;
    }
    
    std::string lca_sha = *lca_sha_opt;
    
    // 1. Fast-forward check
    if (lca_sha == *head_sha) {
        std::cout << "Fast-forwarding to " << target_branch << "\n";
        cmd_checkout(target_branch);
        return;
    }
    
    // 2. Already up-to-date check
    if (lca_sha == *target_sha) {
        std::cout << "Already up to date.\n";
        return;
    }
    
    std::cout << "Performing 3-way merge...\n";
    
    auto get_tree = [&](const std::string& c_sha) {
        auto obj = object_store::read_object(gd, c_sha);
        Commit c = parse_commit(obj.data);
        std::unordered_map<std::string, std::string> files;
        get_tree_files_recursive(gd, c.tree_sha, "", files);
        return files;
    };
    
    auto lca_files = get_tree(lca_sha);
    auto head_files = get_tree(*head_sha);
    auto target_files = get_tree(*target_sha);
    
    std::unordered_set<std::string> all_paths;
    for (const auto& [p, s] : lca_files) all_paths.insert(p);
    for (const auto& [p, s] : head_files) all_paths.insert(p);
    for (const auto& [p, s] : target_files) all_paths.insert(p);
    
    bool conflicts = false;
    
    for (const auto& path : all_paths) {
        std::string l_sha = lca_files[path];
        std::string h_sha = head_files[path];
        std::string t_sha = target_files[path];
        
        if (h_sha == t_sha) {
            continue; // Both did the same thing (or nothing)
        }
        
        if (h_sha == l_sha) {
            // Only target changed it. Take target.
            std::string content = read_blob_text(gd, t_sha);
            fs::path out_path = workspace / path;
            if (out_path.has_parent_path()) {
                fs::create_directories(out_path.parent_path());
            }
            std::ofstream(out_path, std::ios::binary) << content;
        } else if (t_sha == l_sha) {
            // Only head changed it. Keep head.
            continue;
        } else {
            // Conflict! Both changed it differently.
            conflicts = true;
            std::cout << "CONFLICT (content): Merge conflict in " << path << "\n";
            
            std::string h_content = read_blob_text(gd, h_sha);
            std::string t_content = read_blob_text(gd, t_sha);
            
            fs::path out_path = workspace / path;
            std::ofstream f(out_path, std::ios::binary);
            f << "<<<<<<< HEAD\n" << h_content 
              << "=======\n" << t_content 
              << ">>>>>>> " << target_branch << "\n";
        }
    }
    
    if (conflicts) {
        std::cout << "Automatic merge failed; fix conflicts and then commit the result.\n";
    } else {
        std::cout << "Merge successful. (Auto-commit omitted for simplicity, please run `gitpp add` and `gitpp commit`)\n";
    }
}
