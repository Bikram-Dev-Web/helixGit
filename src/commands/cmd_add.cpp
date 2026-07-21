// cmd_add.cpp — `gitpp add <file>...`

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#include <sys/stat.h>

#include "core/hex.hpp"
#include "core/path_utils.hpp"
#include "index/index.hpp"
#include "objects/object.hpp"
#include "store/object_store.hpp"

namespace fs = std::filesystem;

void cmd_add(const std::vector<std::string>& files) {
    fs::path gd = path_utils::git_dir();
    fs::path repo_root = gd.parent_path();
    fs::path index_path = gd / "index";

    GitIndex idx;
    if (fs::exists(index_path)) {
        idx = parse_index(index_path);
    }

    for (const auto& file_path : files) {
        fs::path p = fs::absolute(file_path);
        if (!fs::exists(p) || !fs::is_regular_file(p)) {
            throw std::runtime_error("Cannot add " + file_path + ": no such file");
        }

        // 1. Hash and write blob
        std::ifstream f(p, std::ios::binary);
        if (!f) throw std::runtime_error("Cannot read file " + file_path);
        std::vector<uint8_t> content((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        std::string hex_sha1 = object_store::write_object(gd, ObjectType::Blob, content);

        // 2. Stat file
        struct stat st;
        if (::stat(p.string().c_str(), &st) != 0) {
            throw std::runtime_error("Failed to stat " + file_path);
        }

        // 3. Create IndexEntry
        IndexEntry entry;
        entry.ctime_s = static_cast<uint32_t>(st.st_ctime);
        entry.mtime_s = static_cast<uint32_t>(st.st_mtime);
        entry.dev = static_cast<uint32_t>(st.st_dev);
        entry.ino = static_cast<uint32_t>(st.st_ino);
        
        // Mode mapping: just distinguish executable from non-executable for now
        entry.mode = (st.st_mode & S_IXUSR) ? 0100755 : 0100644;
        
        entry.uid = static_cast<uint32_t>(st.st_uid);
        entry.gid = static_cast<uint32_t>(st.st_gid);
        entry.file_size = static_cast<uint32_t>(st.st_size);
        
        entry.sha1 = from_hex20(hex_sha1);

        fs::path rel = fs::relative(p, repo_root);
        entry.path = rel.generic_string(); // Forward slashes for index paths

        entry.flags = static_cast<uint16_t>(entry.path.size() & 0x0FFF);

        // 4. Update index (replace if exists, otherwise insert)
        auto it = std::find_if(idx.entries.begin(), idx.entries.end(), [&](const IndexEntry& e) {
            return e.path == entry.path;
        });

        if (it != idx.entries.end()) {
            *it = entry;
        } else {
            idx.entries.push_back(entry);
        }
    }

    // Sort entries by path
    std::sort(idx.entries.begin(), idx.entries.end(), [](const IndexEntry& a, const IndexEntry& b) {
        return a.path < b.path;
    });

    write_index(idx, index_path);
}
