// cmd_log.cpp — `gitpp log`

#include <filesystem>
#include <iostream>
#include <string>

#include "core/path_utils.hpp"
#include "core/refs.hpp"
#include "objects/commit.hpp"
#include "store/object_store.hpp"

namespace fs = std::filesystem;

void cmd_log() {
    fs::path gd = path_utils::git_dir();
    
    // Resolve HEAD to start traversal
    std::string head_ref = refs::read_head(gd);
    auto start_sha = refs::resolve_ref(gd, head_ref);
    if (!start_sha) {
        std::cerr << "fatal: your current branch does not have any commits yet\n";
        return;
    }
    
    // Basic linear traversal following the first parent
    std::string current_sha = *start_sha;
    while (true) {
        auto obj = object_store::read_object(gd, current_sha);
        if (obj.type != ObjectType::Commit) {
            std::cerr << "fatal: object " << current_sha << " is not a commit\n";
            break;
        }
        
        Commit c = parse_commit(obj.data);
        
        // Print commit details
        std::cout << "commit " << current_sha << '\n';
        
        // The author string includes the timestamp. We'll just print it raw for now.
        std::cout << "Author: " << c.author << '\n';
        std::cout << '\n';
        
        // Indent message by 4 spaces
        std::string msg = c.message;
        size_t pos = 0;
        std::cout << "    ";
        while (pos < msg.size()) {
            std::cout << msg[pos];
            if (msg[pos] == '\n' && pos + 1 < msg.size()) {
                std::cout << "    ";
            }
            pos++;
        }
        std::cout << '\n';
        
        if (c.parents.empty()) {
            break; // Reached root commit
        }
        
        // Follow the first parent (simplification for linear history)
        current_sha = c.parents[0];
    }
}
