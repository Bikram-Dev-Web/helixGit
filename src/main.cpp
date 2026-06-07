// main.cpp — gitpp CLI entry point

#include <iostream>
#include <stdexcept>
#include <string>

#include <CLI/CLI.hpp>

#include "commands/commands.hpp"

// ── main ──────────────────────────────────────────────────────────────────────

int main(int argc, char* argv[]) {
    CLI::App app{"gitpp — a Git clone in C++20"};
    app.require_subcommand(1);

    // ── init ──────────────────────────────────────────────────────────────────
    std::string init_dir;
    auto* sub_init = app.add_subcommand("init", "Initialize a new git repository");
    sub_init->add_option("directory", init_dir, "Directory to initialize (default: .)")
             ->default_val("");

    sub_init->callback([&] {
        cmd_init(init_dir);
    });

    // ── hash-object ───────────────────────────────────────────────────────────
    std::string  hash_file;
    std::string  hash_type = "blob";
    bool         hash_write = false;

    auto* sub_hash = app.add_subcommand("hash-object", "Compute SHA-1 of a file as a git object");
    sub_hash->add_flag("-w,--write",  hash_write, "Write the object to the object store");
    sub_hash->add_option("-t,--type", hash_type,  "Object type (blob|tree|commit|tag)")
             ->default_val("blob");
    sub_hash->add_option("file", hash_file, "File to hash")->required();

    sub_hash->callback([&] {
        cmd_hash_object(hash_file, hash_type, hash_write);
    });

    // ── cat-file ──────────────────────────────────────────────────────────────
    bool cat_type  = false;
    bool cat_size  = false;
    bool cat_print = false;
    std::string cat_sha;

    auto* sub_cat = app.add_subcommand("cat-file", "Inspect a git object");
    sub_cat->add_flag("-t", cat_type,  "Print the object type");
    sub_cat->add_flag("-s", cat_size,  "Print the object size in bytes");
    sub_cat->add_flag("-p", cat_print, "Pretty-print the object contents");
    sub_cat->add_option("sha1", cat_sha, "Object SHA-1 (or unique prefix)")->required();

    sub_cat->callback([&] {
        int flag_count = (cat_type ? 1 : 0) + (cat_size ? 1 : 0) + (cat_print ? 1 : 0);
        if (flag_count != 1)
            throw std::runtime_error("cat-file: specify exactly one of -t, -s, -p");

        CatFileMode mode = cat_type  ? CatFileMode::Type
                         : cat_size  ? CatFileMode::Size
                                     : CatFileMode::PrettyPrint;
        cmd_cat_file(mode, cat_sha);
    });

    // ── ls-files ──────────────────────────────────────────────────────────────
    bool ls_stage = false;
    auto* sub_ls = app.add_subcommand("ls-files", "List files tracked by the index");
    sub_ls->add_flag("--stage,-s", ls_stage, "Show mode, SHA-1, and stage number");

    sub_ls->callback([&] {
        cmd_ls_files(ls_stage);
    });

    // ── dispatch ──────────────────────────────────────────────────────────────
    try {
        CLI11_PARSE(app, argc, argv);
    } catch (const std::exception& ex) {
        std::cerr << "error: " << ex.what() << '\n';
        return 1;
    }

    return 0;
}
