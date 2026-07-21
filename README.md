<div align="center">

# ⚡ HelixGit

### A Git-Compatible Version Control System Written in Modern C++20

[![C++20](https://img.shields.io/badge/C%2B%2B-20-blue.svg)](https://en.cppreference.com/w/cpp/20)
[![CMake](https://img.shields.io/badge/CMake-3.20%2B-064F8C.svg)](https://cmake.org/)
[![OpenSSL](https://img.shields.io/badge/OpenSSL-3.x-red.svg)](https://www.openssl.org/)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)
[![Phase](https://img.shields.io/badge/Phase-1%20Plumbing-green.svg)](#phase-1-plumbing)

> `helixgit` is a from-scratch implementation of Git's core internals. It reads and writes repositories in the **exact same on-disk format as real Git** — objects written by `helixgit` can be read by `git`, and vice versa.

</div>

---

## Table of Contents

- [Overview](#overview)
- [Phase 1 — Plumbing Commands](#phase-1--plumbing-commands)
- [Architecture](#architecture)
- [Prerequisites](#prerequisites)
- [Building](#building)
- [Running Tests](#running-tests)
- [Usage](#usage)
- [Git Compatibility](#git-compatibility)
- [Project Roadmap](#project-roadmap)

---

## Overview

`helixgit` is built to be **fully compatible** with the Git object model:

- Objects written by `gitpp hash-object` can be read by `git cat-file`
- Repositories initialised by `gitpp init` pass `git fsck` with zero errors
- The binary index written by `gitpp` is identical in format to one written by `git add`

The implementation uses **C++20** throughout — `std::filesystem`, `std::span`, `std::string_view`, structured bindings, and `[[nodiscard]]` everywhere appropriate.

---

## Phase 1 — Plumbing Commands

| Command | Description |
|---|---|
| `gitpp init [dir]` | Initialise a new empty repository |
| `gitpp hash-object [-w] [-t type] <file>` | Compute (and optionally store) a git object |
| `gitpp cat-file (-t\|-s\|-p) <sha1>` | Inspect a stored object by SHA-1 |
| `gitpp ls-files [--stage]` | List files tracked in the index |

All commands are **git-wire compatible** — the SHA-1s they produce match `git hash-object` exactly.

---

## Architecture

```
gitpp/
├── CMakeLists.txt              ← CMake 3.20+, FetchContent for CLI11 + Catch2
├── src/
│   ├── main.cpp                ← CLI11 subcommand dispatcher
│   ├── core/
│   │   ├── sha1.hpp/cpp        ← SHA-1 via OpenSSL EVP (RAII, OpenSSL 3.x safe)
│   │   ├── zlib_utils.hpp/cpp  ← zlib compress / decompress wrappers
│   │   ├── hex.hpp             ← Binary ↔ hex (header-only, zero overhead)
│   │   └── path_utils.hpp      ← Repo root discovery via walk-up (header-only)
│   ├── objects/
│   │   ├── object.hpp          ← ObjectType enum + GitObject base struct
│   │   ├── blob.hpp/cpp        ← Blob parsing
│   │   ├── tree.hpp/cpp        ← Tree binary parsing + pretty-printer
│   │   ├── commit.hpp/cpp      ← Commit header parsing
│   │   └── tag.hpp/cpp         ← Annotated tag parsing
│   ├── store/
│   │   └── object_store.hpp/cpp ← Loose object read/write, prefix SHA resolution
│   ├── index/
│   │   └── index.hpp/cpp       ← Git binary index v2 parser + writer
│   └── commands/
│       ├── commands.hpp        ← Shared types + forward declarations
│       ├── cmd_init.cpp
│       ├── cmd_hash_object.cpp
│       ├── cmd_cat_file.cpp
│       └── cmd_ls_files.cpp
└── tests/
    ├── test_sha1.cpp           ← FIPS 180 known-vector tests
    ├── test_objects.cpp        ← Blob/tree/commit round-trip tests
    ├── test_index.cpp          ← Binary index parse + write idempotency
    └── test_diff.cpp           ← Placeholder (Phase 3)
```

### Key Design Decisions

| Decision | Rationale |
|---|---|
| OpenSSL `EVP_MD_CTX` with RAII guard | Exception-safe; compatible with OpenSSL 1.x and 3.x |
| Atomic writes (`tmp` → `rename`) | Object store can never be left in a corrupt state |
| `std::string_view` in all headers | Zero-copy interfaces, no unnecessary heap allocations |
| Header-only `hex.hpp` and `path_utils.hpp` | No link-time overhead for simple utilities |
| Index v2 fully parsed **and** writable | Phase 2 `add` command drops in immediately |
| Custom `ObjectNotFound` exception | Callers can distinguish "not found" from I/O errors |

---

## Prerequisites

| Tool | Minimum Version | Where to get |
|---|---|---|
| CMake | 3.20 | https://cmake.org |
| GCC / Clang / MSVC | GCC 13 / Clang 14 / VS 2022 | |
| OpenSSL | 1.1+ (3.x recommended) | MSYS2: `pacman -S mingw-w64-ucrt-x86_64-openssl` |
| zlib | any | MSYS2: `pacman -S mingw-w64-ucrt-x86_64-zlib` |

**CLI11** and **Catch2** are fetched automatically by CMake — no manual installation needed.

### Windows (MSYS2 ucrt64) — Recommended Setup

```powershell
# Install dependencies inside MSYS2 ucrt64 shell
pacman -S mingw-w64-ucrt-x86_64-gcc
pacman -S mingw-w64-ucrt-x86_64-cmake
pacman -S mingw-w64-ucrt-x86_64-openssl
pacman -S mingw-w64-ucrt-x86_64-zlib
```

---

## Building

```powershell
# Windows — add MSYS2 to PATH first
$env:PATH = "C:\msys64\ucrt64\bin;" + $env:PATH

# Configure (first time only)
cmake -B build -G "MinGW Makefiles" `
  -DCMAKE_CXX_COMPILER="C:/msys64/ucrt64/bin/g++.exe" `
  -DCMAKE_PREFIX_PATH="C:/msys64/ucrt64" `
  -DCMAKE_BUILD_TYPE=Release

# Build
cmake --build build -j4
```

```bash
# Linux / macOS
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
```

The binary is produced at `build/gitpp.exe` (Windows) or `build/gitpp` (Linux/macOS).

---

## Running Tests

```powershell
ctest --test-dir build -V
```

Expected result:

```
Test #1: sha1_tests    — All tests passed (7 assertions in 5 test cases)
Test #2: objects_tests — All tests passed (34 assertions in 6 test cases)
Test #3: index_tests   — All tests passed (11 assertions in 3 test cases)
Test #4: diff_tests    — All tests passed (1 assertion in 1 test case)

100% tests passed, 0 tests failed out of 4
```

---

## Usage

### Initialise a repository

```bash
./build/gitpp init myrepo
# Initialized empty Git repository in .../myrepo/.git
```

### Hash and store a file

```bash
cd myrepo
echo "hello" > file.txt
../build/gitpp hash-object -w file.txt
# ce013625030ba8dba906f756967f9e9ca394464a
```

### Inspect stored objects

```bash
../build/gitpp cat-file -t ce013625   # blob      (abbreviated SHA works)
../build/gitpp cat-file -s ce013625   # 6
../build/gitpp cat-file -p ce013625   # hello
```

### List tracked files

```bash
# After git add (index exists)
../build/gitpp ls-files
../build/gitpp ls-files --stage       # show mode + SHA-1 + stage number
```

---

## Git Compatibility

Objects and repositories produced by `gitpp` are byte-for-byte compatible with Git:

```bash
# Write with gitpp, read with git
./build/gitpp hash-object -w file.txt
git cat-file -p <sha1>               # ✅ reads gitpp object

# Check repo integrity
git fsck myrepo                       # ✅ no errors
```

---

## Project Roadmap

| Phase | Status | Description |
|---|---|---|
| **1 — Plumbing** | ✅ Complete | `init`, `hash-object`, `cat-file`, `ls-files`, object store, index parser |
| **2 — Staging** | 🔜 Next | `add`, `write-tree`, `read-tree`, `status` |
| **3 — Commits** | 📋 Planned | `commit`, `log`, `diff`, `show` |
| **4 — Branching** | 📋 Planned | `branch`, `checkout`, `merge` (LCA + 3-way) |
| **5 — Networking** | 📋 Planned | `clone`, `fetch`, `push` (smart HTTP) |
| **6 — Pack files** | 📋 Planned | Pack index v2, delta decoding, `gc` |

---

## Dependencies

| Library | Purpose | How included |
|---|---|---|
| [CLI11](https://github.com/CLIUtils/CLI11) | Argument parsing | CMake FetchContent |
| [Catch2](https://github.com/catchorg/Catch2) | Unit testing | CMake FetchContent |
| [OpenSSL](https://www.openssl.org/) | SHA-1 via EVP API | System (`find_package`) |
| [zlib](https://zlib.net/) | Object compression | System (`find_package`) |

---

<div align="center">
Built with C++20 · Compatible with Git 2.x+
</div>
