// refs.cpp — Git reference resolution

#include "refs.hpp"

#include <fstream>
#include <stdexcept>

namespace fs = std::filesystem;

namespace refs {

std::string read_head(const fs::path& git_dir) {
    fs::path head_path = git_dir / "HEAD";
    std::ifstream f(head_path);
    if (!f) return "refs/heads/master"; // Default if missing

    std::string line;
    std::getline(f, line);
    
    // Trim trailing whitespace (like \r or \n)
    while (!line.empty() && std::isspace(line.back())) {
        line.pop_back();
    }

    if (line.starts_with("ref: ")) {
        return line.substr(5);
    }
    return line; // Detached HEAD (just the SHA)
}

std::optional<std::string> resolve_ref(const fs::path& git_dir, const std::string& ref) {
    if (ref == "HEAD") {
        std::string head_target = read_head(git_dir);
        if (head_target.size() == 40 && head_target.find('/') == std::string::npos) {
            return head_target; // Detached HEAD
        }
        return resolve_ref(git_dir, head_target);
    }
    
    fs::path ref_path = git_dir / ref;
    if (!fs::exists(ref_path)) {
        return std::nullopt;
    }
    
    std::ifstream f(ref_path);
    std::string sha;
    if (std::getline(f, sha)) {
        while (!sha.empty() && std::isspace(sha.back())) {
            sha.pop_back();
        }
        return sha;
    }
    return std::nullopt;
}

void update_ref(const fs::path& git_dir, const std::string& ref, const std::string& sha1) {
    fs::path ref_path = git_dir / ref;
    
    // Ensure parent directories exist (e.g., refs/heads)
    fs::create_directories(ref_path.parent_path());
    
    std::ofstream f(ref_path, std::ios::trunc | std::ios::binary);
    if (!f) throw std::runtime_error("Cannot update ref: " + ref);
    f << sha1 << '\n';
}

} // namespace refs
