// cmd_hash_object.cpp — `gitpp hash-object [-w] [-t <type>] <file>`

#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "core/hex.hpp"
#include "core/sha1.hpp"
#include "core/path_utils.hpp"
#include "core/zlib_utils.hpp"
#include "objects/object.hpp"
#include "store/object_store.hpp"

namespace fs = std::filesystem;

void cmd_hash_object(const std::string& file_path,
                     const std::string& type_str,
                     bool               write) {
    // Read file content
    std::ifstream f(file_path, std::ios::binary);
    if (!f) throw std::runtime_error("Cannot open file: " + file_path);

    std::vector<uint8_t> content(
        (std::istreambuf_iterator<char>(f)),
        std::istreambuf_iterator<char>());

    ObjectType type = string_to_type(type_str);

    if (write) {
        // Need a valid git repo to write into.
        fs::path gd = path_utils::git_dir();
        std::string hex = object_store::write_object(gd, type, content);
        std::cout << hex << '\n';
    } else {
        // Just compute the SHA-1 without writing.
        std::string header =
            std::string(type_to_string(type)) + ' ' + std::to_string(content.size()) + '\0';

        std::vector<uint8_t> full;
        full.reserve(header.size() + content.size());
        for (char c : header)
            full.push_back(static_cast<uint8_t>(c));
        full.insert(full.end(), content.begin(), content.end());

        std::cout << sha1_hex(full) << '\n';
    }
}
