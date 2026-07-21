#pragma once
// dag.hpp — Directed Acyclic Graph algorithms for Commits

#include <filesystem>
#include <optional>
#include <string>

namespace dag {

/// Find the Lowest Common Ancestor (LCA) of two commits.
/// Returns the SHA-1 of the LCA, or std::nullopt if there is no common ancestor.
[[nodiscard]] std::optional<std::string> find_lca(const std::filesystem::path& git_dir, 
                                                  const std::string& commit1, 
                                                  const std::string& commit2);

} // namespace dag
