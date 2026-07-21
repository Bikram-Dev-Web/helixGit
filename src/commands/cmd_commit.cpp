// cmd_commit.cpp — `gitpp commit -m "<msg>"`

#include <chrono>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

#include "commands/commands.hpp"
#include "core/path_utils.hpp"
#include "core/refs.hpp"
#include "objects/commit.hpp"
#include "store/object_store.hpp"

namespace fs = std::filesystem;

void cmd_commit(const std::string& message) {
    fs::path gd = path_utils::git_dir();
    
    // 1. Write the tree
    std::string tree_sha = cmd_write_tree();
    
    // 2. Resolve parent (HEAD)
    std::string head_ref = refs::read_head(gd);
    std::vector<std::string> parents;
    if (auto parent_sha = refs::resolve_ref(gd, head_ref)) {
        parents.push_back(*parent_sha);
    }
    
    // 3. Build commit object
    Commit c;
    c.tree_sha = tree_sha;
    c.parents = parents;
    
    // Hardcode author/committer for now, typically from config
    auto now = std::chrono::system_clock::now();
    auto seconds = std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch()).count();
    std::string timestamp = std::to_string(seconds) + " +0000";
    
    std::string author_line = "Bikram <bikram@example.com> " + timestamp;
    c.author = author_line;
    c.committer = author_line;
    
    // Ensure message ends with a newline
    c.message = message;
    if (c.message.empty() || c.message.back() != '\n') {
        c.message += '\n';
    }
    
    // 4. Serialize and write
    auto data = serialize_commit(c);
    std::string commit_sha = object_store::write_object(gd, ObjectType::Commit, data);
    
    // 5. Update HEAD reference (or the branch it points to)
    if (head_ref.size() == 40 && head_ref.find('/') == std::string::npos) {
        // Detached HEAD, just update HEAD directly
        refs::update_ref(gd, "HEAD", commit_sha);
    } else {
        // Update the branch
        refs::update_ref(gd, head_ref, commit_sha);
    }
    
    std::cout << "[commit " << commit_sha.substr(0, 7) << "] " << message << '\n';
}
