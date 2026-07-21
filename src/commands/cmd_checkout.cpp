// cmd_checkout.cpp — `gitpp checkout <branch>`

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "commands/commands.hpp"
#include "core/hex.hpp"
#include "core/path_utils.hpp"
#include "core/refs.hpp"
#include "index/index.hpp"
#include "objects/commit.hpp"
#include "store/object_store.hpp"

namespace fs = std::filesystem;

void checkout_index(const fs::path& workspace_root, const GitIndex& idx) {
    fs::path gd = workspace_root / ".git";
    for (const auto& entry : idx.entries) {
        fs::path file_path = workspace_root / entry.path;
        
        // Ensure parent directories exist
        if (file_path.has_parent_path()) {
            fs::create_directories(file_path.parent_path());
        }
        
        // Read blob from object store
        auto obj = object_store::read_object(gd, to_hex(entry.sha1));
        if (obj.type != ObjectType::Blob) {
            std::cerr << "warning: object " << to_hex(entry.sha1) << " is not a blob\n";
            continue;
        }
        
        // Write to workspace
        std::ofstream f(file_path, std::ios::binary | std::ios::trunc);
        f.write(reinterpret_cast<const char*>(obj.data.data()), obj.data.size());
    }
}

void cmd_checkout(const std::string& target) {
    fs::path gd = path_utils::git_dir();
    fs::path workspace = gd.parent_path();
    
    // 1. Resolve target to commit SHA
    std::string ref_path = "refs/heads/" + target;
    auto target_sha = refs::resolve_ref(gd, ref_path);
    bool detached = false;
    
    if (!target_sha) {
        // Try resolving as a raw commit SHA or detached branch
        target_sha = refs::resolve_ref(gd, target);
        if (!target_sha) {
            std::cerr << "error: pathspec '" << target << "' did not match any file(s) known to git\n";
            return;
        }
        detached = true;
    }
    
    // 2. Read the target commit to get its tree
    auto obj = object_store::read_object(gd, *target_sha);
    if (obj.type != ObjectType::Commit) {
        std::cerr << "fatal: reference is not a tree: " << target << "\n";
        return;
    }
    
    Commit c = parse_commit(obj.data);
    
    // 3. Update the index to match the target tree
    cmd_read_tree(c.tree_sha);
    
    // 4. Update the working directory to match the index
    fs::path index_path = gd / "index";
    GitIndex idx = parse_index(index_path);
    checkout_index(workspace, idx);
    
    // 5. Update HEAD
    fs::path head_file = gd / "HEAD";
    std::ofstream f(head_file, std::ios::trunc | std::ios::binary);
    if (detached) {
        f << *target_sha << '\n';
        std::cout << "Note: switching to '" << target << "'.\n";
        std::cout << "You are in 'detached HEAD' state.\n";
    } else {
        f << "ref: " << ref_path << '\n';
        std::cout << "Switched to branch '" << target << "'\n";
    }
}
