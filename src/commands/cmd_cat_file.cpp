// cmd_cat_file.cpp — `gitpp cat-file (-t | -s | -p) <sha1>`

#include "commands.hpp"

#include <iostream>
#include <stdexcept>
#include <string>

#include "core/hex.hpp"
#include "core/path_utils.hpp"
#include "objects/blob.hpp"
#include "objects/commit.hpp"
#include "objects/object.hpp"
#include "objects/tag.hpp"
#include "objects/tree.hpp"
#include "store/object_store.hpp"


void cmd_cat_file(CatFileMode mode, const std::string& sha1_arg) {

    auto git_dir = path_utils::git_dir();
    auto obj     = object_store::read_object(git_dir, sha1_arg);

    switch (mode) {
        case CatFileMode::Type:
            std::cout << type_to_string(obj.type) << '\n';
            break;

        case CatFileMode::Size:
            std::cout << obj.data.size() << '\n';
            break;

        case CatFileMode::PrettyPrint:
            switch (obj.type) {
                case ObjectType::Blob:
                    // Raw bytes → stdout (binary safe)
                    std::cout.write(reinterpret_cast<const char*>(obj.data.data()),
                                    static_cast<std::streamsize>(obj.data.size()));
                    break;

                case ObjectType::Tree: {
                    auto tree = parse_tree(obj.data);
                    pretty_print_tree(tree, std::cout);
                    break;
                }

                case ObjectType::Commit: {
                    auto commit = parse_commit(obj.data);
                    pretty_print_commit(commit, std::cout);
                    break;
                }

                case ObjectType::Tag: {
                    auto tag = parse_tag(obj.data);
                    pretty_print_tag(tag, std::cout);
                    break;
                }
            }
            break;
    }
}
