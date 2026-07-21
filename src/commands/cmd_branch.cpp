// cmd_branch.cpp — `gitpp branch`

#include <filesystem>
#include <iostream>
#include <string>

#include "core/path_utils.hpp"
#include "core/refs.hpp"

namespace fs = std::filesystem;

void cmd_branch(const std::string& branch_name) {
    fs::path gd = path_utils::git_dir();
    fs::path heads_dir = gd / "refs" / "heads";
    
    if (branch_name.empty()) {
        // List branches
        if (!fs::exists(heads_dir)) return;
        
        std::string current_head = refs::read_head(gd);
        for (const auto& entry : fs::directory_iterator(heads_dir)) {
            std::string name = entry.path().filename().string();
            std::string ref_path = "refs/heads/" + name;
            
            if (current_head == ref_path) {
                std::cout << "* " << name << '\n';
            } else {
                std::cout << "  " << name << '\n';
            }
        }
        return;
    }
    
    // Create new branch
    std::string head_ref = refs::read_head(gd);
    auto current_sha = refs::resolve_ref(gd, head_ref);
    
    if (!current_sha) {
        std::cerr << "fatal: not a valid object name: '" << head_ref << "'\n";
        return;
    }
    
    std::string new_ref = "refs/heads/" + branch_name;
    fs::path new_ref_path = gd / new_ref;
    
    if (fs::exists(new_ref_path)) {
        std::cerr << "fatal: A branch named '" << branch_name << "' already exists.\n";
        return;
    }
    
    refs::update_ref(gd, new_ref, *current_sha);
}
