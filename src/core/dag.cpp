// dag.cpp — Directed Acyclic Graph algorithms for Commits

#include "dag.hpp"

#include <queue>
#include <unordered_set>

#include "objects/commit.hpp"
#include "store/object_store.hpp"

namespace fs = std::filesystem;

namespace dag {

std::optional<std::string> find_lca(const fs::path& git_dir, const std::string& commit1, const std::string& commit2) {
    if (commit1 == commit2) return commit1;
    
    // We will do a parallel BFS from both commits.
    // In Git, commits have timestamps, and typically one uses a priority queue sorted by timestamp.
    // For our simplified model, standard BFS is adequate.
    
    std::unordered_set<std::string> ancestors1;
    std::unordered_set<std::string> ancestors2;
    
    std::queue<std::string> q1;
    std::queue<std::string> q2;
    
    q1.push(commit1);
    ancestors1.insert(commit1);
    
    q2.push(commit2);
    ancestors2.insert(commit2);
    
    while (!q1.empty() || !q2.empty()) {
        // Expand from q1
        if (!q1.empty()) {
            std::string curr1 = q1.front();
            q1.pop();
            
            if (ancestors2.count(curr1)) {
                return curr1; // Found common ancestor
            }
            
            auto obj1 = object_store::read_object(git_dir, curr1);
            if (obj1.type == ObjectType::Commit) {
                Commit c1 = parse_commit(obj1.data);
                for (const auto& p : c1.parents) {
                    if (ancestors1.insert(p).second) {
                        q1.push(p);
                    }
                }
            }
        }
        
        // Expand from q2
        if (!q2.empty()) {
            std::string curr2 = q2.front();
            q2.pop();
            
            if (ancestors1.count(curr2)) {
                return curr2; // Found common ancestor
            }
            
            auto obj2 = object_store::read_object(git_dir, curr2);
            if (obj2.type == ObjectType::Commit) {
                Commit c2 = parse_commit(obj2.data);
                for (const auto& p : c2.parents) {
                    if (ancestors2.insert(p).second) {
                        q2.push(p);
                    }
                }
            }
        }
    }
    
    return std::nullopt;
}

} // namespace dag
