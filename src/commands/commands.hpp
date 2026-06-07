#pragma once
// commands.hpp — Shared types and forward declarations for all commands

#include <string>

// ── cat-file mode ─────────────────────────────────────────────────────────────

enum class CatFileMode { Type, Size, PrettyPrint };

// ── forward declarations ──────────────────────────────────────────────────────

void cmd_init(const std::string& directory);

void cmd_hash_object(const std::string& file_path,
                     const std::string& type_str,
                     bool               write);

void cmd_cat_file(CatFileMode mode, const std::string& sha1_arg);

void cmd_ls_files(bool stage);
