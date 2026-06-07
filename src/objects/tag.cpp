// tag.cpp — Tag object parsing

#include "tag.hpp"

#include <sstream>

Tag parse_tag(std::span<const uint8_t> data) {
    std::string text(reinterpret_cast<const char*>(data.data()), data.size());
    std::istringstream ss(text);
    std::string line;

    Tag t;

    // Parse headers until blank line.
    while (std::getline(ss, line)) {
        if (line.empty()) break;
        if (line.starts_with("object "))   t.object   = line.substr(7);
        else if (line.starts_with("type "))   t.type     = line.substr(5);
        else if (line.starts_with("tag "))    t.tag_name = line.substr(4);
        else if (line.starts_with("tagger ")) t.tagger   = line.substr(7);
    }

    // Rest is the message.
    std::string rest;
    while (std::getline(ss, line)) {
        if (!rest.empty()) rest += '\n';
        rest += line;
    }
    t.message = rest;
    return t;
}

void pretty_print_tag(const Tag& t, std::ostream& out) {
    out << "object " << t.object   << '\n';
    out << "type "   << t.type     << '\n';
    out << "tag "    << t.tag_name << '\n';
    out << "tagger " << t.tagger   << '\n';
    out << '\n';
    out << t.message << '\n';
}
