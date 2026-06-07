// cmd_init.cpp — `gitpp init [directory]`

#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace fs = std::filesystem;

static void write_file(const fs::path& p, std::string_view content) {
    std::ofstream f(p, std::ios::binary);
    if (!f) throw std::runtime_error("Cannot create file: " + p.string());
    f.write(content.data(), static_cast<std::streamsize>(content.size()));
}

void cmd_init(const std::string& directory) {
    fs::path target = directory.empty() ? fs::current_path()
                                        : fs::absolute(directory);
    fs::path git = target / ".git";

    // Create directory structure
    fs::create_directories(git / "objects" / "pack");
    fs::create_directories(git / "refs" / "heads");
    fs::create_directories(git / "refs" / "tags");

    // HEAD
    write_file(git / "HEAD", "ref: refs/heads/main\n");

    // config
    write_file(git / "config",
        "[core]\n"
        "\trepositoryformatversion = 0\n"
        "\tfilemode = true\n"
        "\tbare = false\n");

    // description
    write_file(git / "description",
        "Unnamed repository; edit this file 'description' to name the repository.\n");

    std::cout << "Initialized empty Git repository in "
              << fs::absolute(git).string() << '\n';
}
