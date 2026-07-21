// tree.cpp — Tree object parsing and pretty-printing

#include "tree.hpp"

#include <iomanip>
#include <stdexcept>

#include "core/hex.hpp"

// ── parsing ───────────────────────────────────────────────────────────────────

Tree parse_tree(std::span<const uint8_t> data) {
    Tree tree;
    std::size_t pos = 0;

    while (pos < data.size()) {
        // Read mode string (up to the space).
        std::string mode;
        while (pos < data.size() && data[pos] != ' ')
            mode.push_back(static_cast<char>(data[pos++]));

        if (pos >= data.size())
            throw std::runtime_error("parse_tree: unexpected end in mode");
        ++pos; // skip space

        // Read name (up to NUL).
        std::string name;
        while (pos < data.size() && data[pos] != '\0')
            name.push_back(static_cast<char>(data[pos++]));

        if (pos >= data.size())
            throw std::runtime_error("parse_tree: unexpected end in name");
        ++pos; // skip NUL

        // Read 20-byte SHA-1.
        if (pos + 20 > data.size())
            throw std::runtime_error("parse_tree: truncated SHA-1");

        std::array<uint8_t, 20> sha1{};
        std::copy(data.begin() + static_cast<std::ptrdiff_t>(pos),
                  data.begin() + static_cast<std::ptrdiff_t>(pos + 20),
                  sha1.begin());
        pos += 20;

        tree.entries.push_back(TreeEntry{
            .mode = std::move(mode),
            .name = std::move(name),
            .sha1 = sha1,
        });
    }

    return tree;
}

std::vector<uint8_t> serialize_tree(const Tree& tree) {
    std::vector<uint8_t> data;
    for (const auto& e : tree.entries) {
        data.insert(data.end(), e.mode.begin(), e.mode.end());
        data.push_back(' ');
        data.insert(data.end(), e.name.begin(), e.name.end());
        data.push_back('\0');
        data.insert(data.end(), e.sha1.begin(), e.sha1.end());
    }
    return data;
}

// ── pretty-print ──────────────────────────────────────────────────────────────

void pretty_print_tree(const Tree& tree, std::ostream& out) {
    for (const auto& e : tree.entries) {
        // Determine human-readable type from mode.
        std::string_view kind;
        if (e.mode == "040000" || e.mode == "40000")
            kind = "tree";
        else if (e.mode == "120000")
            kind = "blob"; // symlink — git shows "blob" for the type
        else
            kind = "blob";

        out << e.mode << ' ' << kind << ' ' << to_hex(e.sha1)
            << '\t' << e.name << '\n';
    }
}
