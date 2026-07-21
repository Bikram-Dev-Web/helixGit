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

    // ── add ───────────────────────────────────────────────────────────────────
    std::vector<std::string> add_files;
    auto* sub_add = app.add_subcommand("add", "Add file contents to the index");
    sub_add->add_option("files", add_files, "Files to add")->required();
    sub_add->callback([&] {
        cmd_add(add_files);
    });

    // ── write-tree ────────────────────────────────────────────────────────────
    auto* sub_write_tree = app.add_subcommand("write-tree", "Create a tree object from the current index");
    sub_write_tree->callback([&] {
        std::cout << cmd_write_tree() << '\n';
    });

    // ── read-tree ─────────────────────────────────────────────────────────────
    std::string read_tree_sha;
    auto* sub_read_tree = app.add_subcommand("read-tree", "Reads tree information into the index");
    sub_read_tree->add_option("tree-ish", read_tree_sha, "The tree to read")->required();
    sub_read_tree->callback([&] {
        cmd_read_tree(read_tree_sha);
    });

    // ── status ────────────────────────────────────────────────────────────────
    auto* sub_status = app.add_subcommand("status", "Show the working tree status");
    sub_status->callback([&] {
        cmd_status();
    });

    // ── commit ────────────────────────────────────────────────────────────────
    std::string commit_msg;
    auto* sub_commit = app.add_subcommand("commit", "Record changes to the repository");
    sub_commit->add_option("-m,--message", commit_msg, "Commit message")->required();
    sub_commit->callback([&] {
        cmd_commit(commit_msg);
    });

    // ── log ───────────────────────────────────────────────────────────────────
    auto* sub_log = app.add_subcommand("log", "Show commit logs");
    sub_log->callback([&] {
        cmd_log();
    });

    // ── branch ────────────────────────────────────────────────────────────────
    std::string branch_name;
    auto* sub_branch = app.add_subcommand("branch", "List or create branches");
    sub_branch->add_option("name", branch_name, "Name of the branch");
    sub_branch->callback([&] {
        cmd_branch(branch_name);
    });

    // ── checkout ──────────────────────────────────────────────────────────────
    std::string checkout_target;
    auto* sub_checkout = app.add_subcommand("checkout", "Switch branches or restore working tree files");
    sub_checkout->add_option("target", checkout_target, "Branch or commit to checkout")->required();
    sub_checkout->callback([&] {
        cmd_checkout(checkout_target);
    });

    // ── merge ─────────────────────────────────────────────────────────────────
    std::string merge_target;
    auto* sub_merge = app.add_subcommand("merge", "Join two or more development histories together");
    sub_merge->add_option("branch", merge_target, "Branch to merge into current HEAD")->required();
    sub_merge->callback([&] {
        cmd_merge(merge_target);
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
