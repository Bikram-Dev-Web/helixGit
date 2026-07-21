// commit.cpp — Commit object parsing

#include "commit.hpp"

#include <sstream>
#include <stdexcept>

Commit parse_commit(std::span<const uint8_t> data) {
    // Treat the payload as text.
    std::string text(reinterpret_cast<const char*>(data.data()), data.size());
    std::istringstream ss(text);
    std::string line;

    Commit c;

    // Parse headers until blank line.
    while (std::getline(ss, line)) {
        if (line.empty()) break;

        if (line.starts_with("tree "))
            c.tree_sha = line.substr(5);
        else if (line.starts_with("parent "))
            c.parents.push_back(line.substr(7));
        else if (line.starts_with("author "))
            c.author = line.substr(7);
        else if (line.starts_with("committer "))
            c.committer = line.substr(10);
        // Ignore unknown headers.
    }

    // Everything remaining is the message.
    std::string rest;
    while (std::getline(ss, line)) {
        if (!rest.empty()) rest += '\n';
        rest += line;
    }
    c.message = rest;

    return c;
}

std::vector<uint8_t> serialize_commit(const Commit& c) {
    std::string text;
    text += "tree " + c.tree_sha + '\n';
    for (const auto& p : c.parents)
        text += "parent " + p + '\n';
    text += "author " + c.author + '\n';
    text += "committer " + c.committer + '\n';
    text += '\n';
    text += c.message;

    return std::vector<uint8_t>(text.begin(), text.end());
}

void pretty_print_commit(const Commit& c, std::ostream& out) {
    out << "tree " << c.tree_sha << '\n';
    for (const auto& p : c.parents)
        out << "parent " << p << '\n';
    out << "author " << c.author << '\n';
    out << "committer " << c.committer << '\n';
    out << '\n';
    out << c.message << '\n';
}
