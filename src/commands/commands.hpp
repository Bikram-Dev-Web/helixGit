#pragma once
// commands.hpp — Shared types and forward declarations for all commands

#include <string>
#include <vector>

// ── cat-file mode ─────────────────────────────────────────────────────────────

enum class CatFileMode { Type, Size, PrettyPrint };

// ── forward declarations ──────────────────────────────────────────────────────

void cmd_init(const std::string& directory);

void cmd_hash_object(const std::string& file_path,
                     const std::string& type_str,
                     bool               write);

void cmd_cat_file(CatFileMode mode, const std::string& sha1_arg);

void cmd_ls_files(bool stage);

void cmd_add(const std::vector<std::string>& files);

std::string cmd_write_tree();

void cmd_read_tree(const std::string& tree_sha);

void cmd_status();

void cmd_commit(const std::string& message);

void cmd_log();

void cmd_branch(const std::string& branch_name);

void cmd_checkout(const std::string& target);

void cmd_merge(const std::string& target_branch);
