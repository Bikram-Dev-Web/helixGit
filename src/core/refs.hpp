#pragma once
// refs.hpp — Git reference resolution (HEAD, branches)

#include <filesystem>
#include <optional>
#include <string>

namespace refs {

/// Read the active branch (or detached HEAD sha) from .git/HEAD.
/// Returns the ref path (e.g., "refs/heads/master") or SHA-1 if detached.
[[nodiscard]] std::string read_head(const std::filesystem::path& git_dir);

/// Resolve a reference (like "refs/heads/master" or "HEAD") to a 40-char SHA-1.
/// Returns std::nullopt if the reference does not exist (e.g., before first commit).
[[nodiscard]] std::optional<std::string> resolve_ref(const std::filesystem::path& git_dir, const std::string& ref);

/// Update a reference (e.g. "refs/heads/master") to point to a new SHA-1.
void update_ref(const std::filesystem::path& git_dir, const std::string& ref, const std::string& sha1);

} // namespace refs
