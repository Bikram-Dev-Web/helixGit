// cmd_ls_files.cpp — `gitpp ls-files [--stage]`

#include <filesystem>
#include <iomanip>
#include <iostream>
#include <stdexcept>

#include "core/hex.hpp"
#include "core/path_utils.hpp"
#include "index/index.hpp"

void cmd_ls_files(bool stage) {
    namespace fs = std::filesystem;

    fs::path index_path = path_utils::git_dir() / "index";

    if (!fs::exists(index_path)) {
        // Empty repo — no index yet, print nothing.
        return;
    }

    auto idx = parse_index(index_path);

    for (const auto& e : idx.entries) {
        if (stage) {
            // Format: <mode> <sha1_hex> <stage>\t<path>
            std::cout << std::oct << e.mode << std::dec
                      << ' ' << to_hex(e.sha1)
                      << ' ' << static_cast<int>(e.stage)
                      << '\t' << e.path << '\n';
        } else {
            std::cout << e.path << '\n';
        }
    }
}
