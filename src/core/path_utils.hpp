#pragma once
// path_utils.hpp — Repository root discovery and common git path helpers

#include <filesystem>
#include <stdexcept>
#include <string>

namespace path_utils {

/// Walk up from `cwd` until a `.git/` directory is found.
/// Returns the directory that contains `.git/`.
/// Throws std::runtime_error if no git repository is found.
[[nodiscard]] inline std::filesystem::path find_repo_root(
    const std::filesystem::path& cwd = std::filesystem::current_path()) {

    auto p = std::filesystem::absolute(cwd);
    while (true) {
        if (std::filesystem::is_directory(p / ".git"))
            return p;
        auto parent = p.parent_path();
        if (parent == p)
            throw std::runtime_error(
                "fatal: not a git repository (or any of the parent directories): .git");
        p = parent;
    }
}

/// Returns `<repo_root>/.git`.
[[nodiscard]] inline std::filesystem::path git_dir(
    const std::filesystem::path& cwd = std::filesystem::current_path()) {
    return find_repo_root(cwd) / ".git";
}

/// Returns `<repo_root>/.git/objects`.
[[nodiscard]] inline std::filesystem::path objects_dir(
    const std::filesystem::path& cwd = std::filesystem::current_path()) {
    return git_dir(cwd) / "objects";
}

} // namespace path_utils
