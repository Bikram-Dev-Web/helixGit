# gitpp — Personal Study Guide

> This document is for **you** — your personal reference to understand, learn, and explain this project confidently. Think of it as your cheat sheet for interviews, code walkthroughs, or just making sense of what you built.

---

## 1. What Is This Project, In Plain English?

You built a **simplified version of Git** from scratch in C++.

Git is the version control system used by almost every software project in the world. It tracks changes to files over time. When you run `git commit`, `git push`, or `git clone` — all of that is powered by a very specific file format and set of algorithms on your disk.

`gitpp` implements those same algorithms and file formats. So when `gitpp` creates a file, real `git` can read it — and that's the proof that it's correct.

**Phase 1 specifically implements the "plumbing"** — the low-level internals that everything else is built on. Think of it as the engine before the car body.

---

## 2. The Big Picture — How Git Actually Works

Before understanding the code, you need to understand what Git is doing on disk.

### 2.1 The `.git/` Folder

Every git repository has a `.git/` folder. Everything Git knows about your project lives there:

```
.git/
├── HEAD              ← which branch you're on right now
├── config            ← repo settings
├── objects/          ← every version of every file ever stored
│   ├── ab/
│   │   └── cdef1234... ← a compressed file (a "loose object")
│   └── pack/         ← packed objects (Phase 6)
├── refs/
│   ├── heads/        ← branches (each file = one branch)
│   └── tags/         ← tags
└── index             ← the "staging area" (binary file)
```

`gitpp init` creates exactly this structure.

### 2.2 Git Objects — The Core Concept

**Everything in Git is stored as an "object"**. There are 4 types:

| Type | What it stores | Analogy |
|---|---|---|
| `blob` | Contents of one file | A snapshot of a file |
| `tree` | A directory listing (names + SHA-1s of blobs/subtrees) | A folder |
| `commit` | Metadata (who, when, message) + pointer to a tree | A save point |
| `tag` | A named pointer to a commit | A label |

Every object is identified by its **SHA-1 hash** (40 hex characters). The hash is computed over the content. If the content changes by even one byte, the hash is completely different.

### 2.3 How an Object is Stored on Disk

```
loose object file = zlib_compress( header + content )
header            = "<type> <size_in_bytes>\0"
```

Example for storing `"hello\n"` as a blob:
1. Build header: `"blob 6\0"`
2. Concatenate: `"blob 6\0hello\n"`
3. SHA-1 hash that → `ce013625030ba8dba906f756967f9e9ca394464a`
4. zlib-compress the concatenation
5. Write to `.git/objects/ce/013625030ba8dba906f756967f9e9ca394464a`

The first 2 hex chars → directory name. The remaining 38 → filename. This keeps directory sizes manageable.

### 2.4 The Index (Staging Area)

The `.git/index` file is a **binary file** that records which files are currently staged (`git add`ed). It stores, for each file:
- The path
- The SHA-1 of the blob
- File metadata (size, timestamps, permissions)

`gitpp ls-files` reads and displays this file.

---

## 3. What You Need to Know — Concepts & Technologies

### 3.1 C++20 Features Used

You used modern C++ throughout. Here are the key features and why:

#### `std::filesystem`
The new standard way to deal with files and directories without platform-specific code.
```cpp
std::filesystem::path p = ".git/objects";
std::filesystem::create_directories(p);      // creates the whole path
std::filesystem::exists(p);                  // check if exists
```

#### `std::span<const uint8_t>`
A **non-owning view** into a block of memory. Like a pointer + length, but safer. Used everywhere instead of raw pointers.
```cpp
// Instead of: void foo(const uint8_t* data, size_t len)
void foo(std::span<const uint8_t> data)  // cleaner, safer
```

#### `std::string_view`
A **non-owning view** into a string. Avoids copying strings unnecessarily.
```cpp
// Instead of passing std::string (which allocates memory):
void foo(std::string_view s)  // just a pointer + length, no allocation
```

#### Structured bindings
Unpack multiple return values cleanly:
```cpp
auto [type, data] = read_object(git_dir, sha);
```

#### `[[nodiscard]]`
Compiler warns you if you call a function and ignore the return value. Used on functions that return results you should never ignore (like SHA-1 hashes).

#### `std::starts_with` (C++20)
```cpp
if (line.starts_with("tree "))  // cleaner than line.substr(0,5) == "tree "
```

### 3.2 SHA-1 Hashing (via OpenSSL)

**SHA-1** (Secure Hash Algorithm 1) takes any data and produces a fixed 20-byte (160-bit) "fingerprint". Same input always → same output. Different input → completely different output.

Git uses SHA-1 to uniquely identify objects. (Git is moving to SHA-256 but SHA-1 is still the default.)

You use **OpenSSL's EVP API** (the modern, algorithm-agnostic way):
```cpp
EVP_MD_CTX* ctx = EVP_MD_CTX_new();       // create context
EVP_DigestInit_ex(ctx, EVP_sha1(), NULL); // init for SHA-1
EVP_DigestUpdate(ctx, data, len);          // feed data
EVP_DigestFinal_ex(ctx, out, &len);        // get result
EVP_MD_CTX_free(ctx);                      // cleanup
```

Your code wraps this in a **RAII guard** (see below) so you never forget to free `ctx`.

### 3.3 zlib Compression

**zlib** is a compression library. Git uses it to compress objects before storing them on disk (saves space).

Key functions:
- `deflate()` → compress data
- `inflate()` → decompress data
- `Z_BEST_SPEED` → fast compression (git's default)

Your code wraps these into two simple functions: `zlib_compress()` and `zlib_decompress()`.

### 3.4 RAII (Resource Acquisition Is Initialization)

One of the most important C++ patterns. The idea: **tie a resource's lifetime to an object's lifetime**. When the object goes out of scope, the destructor automatically frees the resource.

Your `EvpCtxGuard` in `sha1.cpp`:
```cpp
struct EvpCtxGuard {
    EVP_MD_CTX* ctx;
    EvpCtxGuard()  { ctx = EVP_MD_CTX_new(); }   // acquire
    ~EvpCtxGuard() { EVP_MD_CTX_free(ctx); }       // release automatically
};
```

Without RAII, if an exception is thrown between `new` and `free`, you leak memory. RAII prevents this.

### 3.5 Binary File I/O

Git's index (`.git/index`) is a **binary file** — not human-readable text. You must read it byte-by-byte in the exact right order.

Key concept: **big-endian vs little-endian**
- Git always stores multi-byte numbers in **big-endian** (most significant byte first)
- x86 CPUs are little-endian
- You must manually convert: `(buf[0] << 24) | (buf[1] << 16) | (buf[2] << 8) | buf[3]`

Always open binary files with `std::ios::binary` — otherwise Windows changes `\n` to `\r\n`.

### 3.6 Atomic File Writes

A key safety technique: never write directly to the destination file. Instead:
1. Write to a temporary file (`file.tmp`)
2. `rename(tmp, destination)` — this is atomic on most filesystems

If the process crashes halfway through writing, the original file is intact.

Your `object_store.cpp` does this for every object write.

### 3.7 CMake & FetchContent

**CMake** is the build system. It generates the actual Makefiles/project files for your platform.

**FetchContent** automatically downloads libraries from GitHub at build time:
```cmake
FetchContent_Declare(CLI11
  GIT_REPOSITORY https://github.com/CLIUtils/CLI11
  GIT_TAG v2.4.1)
FetchContent_MakeAvailable(CLI11)
```

This means people cloning your repo don't need to manually install CLI11 or Catch2.

### 3.8 CLI11 — Argument Parsing

**CLI11** is the library that parses command-line arguments. Instead of manually parsing `argv[]`, you declare what you expect:
```cpp
app.add_subcommand("init", "Initialize a repository");
app.add_option("-t,--type", type_str, "Object type");
app.add_flag("-w,--write", write, "Write object to store");
```
CLI11 handles help text, error messages, and validation automatically.

### 3.9 Catch2 — Unit Testing

**Catch2** is the testing framework. Tests are self-registering — you just write `TEST_CASE(...)` macros and Catch2 finds them automatically:
```cpp
TEST_CASE("SHA-1 of 'abc'", "[sha1]") {
    REQUIRE(sha1_hex(bytes) == "a9993e364706816aba3e25717850c26c9cd0d89d");
}
```

---

## 4. Walk Through the Code — File by File

### `src/core/sha1.hpp / sha1.cpp`
**What it does**: Computes SHA-1 hashes.
**Key function**: `sha1_hex(data)` → returns 40-char hex string.
**Why it matters**: Every git object's identity is its SHA-1 hash.

### `src/core/hex.hpp` (header-only)
**What it does**: Converts between raw bytes and hex strings.
- `to_hex({0xAB, 0xCD})` → `"abcd"`
- `from_hex("abcd")` → `{0xAB, 0xCD}`

### `src/core/zlib_utils.hpp / zlib_utils.cpp`
**What it does**: Compresses and decompresses data.
**Why**: Git stores objects zlib-compressed on disk.

### `src/core/path_utils.hpp` (header-only)
**What it does**: Finds the `.git/` directory by walking up the filesystem.
**How**: Start from current directory → check if `.git/` exists → if not, go to parent → repeat.
**Throws** if you're not inside a git repo.

### `src/objects/object.hpp`
Defines the `ObjectType` enum (`Blob`, `Tree`, `Commit`, `Tag`) and the `GitObject` struct that holds a parsed object's type + raw data bytes.

### `src/objects/tree.hpp / tree.cpp`
**What a tree object looks like in binary**:
```
"100644 filename.txt\0" + [20 bytes of SHA-1]
"040000 dirname\0"      + [20 bytes of SHA-1]
```
Mode + name (null-terminated) + raw 20-byte SHA-1 for each entry. Your `parse_tree()` reads this format.

### `src/store/object_store.hpp / object_store.cpp`
**The heart of Phase 1.** Handles reading and writing loose objects.

`write_object(git_dir, type, data)`:
1. Build `"<type> <size>\0<data>"`
2. SHA-1 it
3. zlib-compress it
4. Write to `.git/objects/<xx>/<remaining38>`

`read_object(git_dir, sha)`:
1. Find the file
2. zlib-decompress
3. Parse the header
4. Return type + data

`resolve_sha(git_dir, prefix)`: Allows abbreviated SHA-1 (e.g., `"abc1234"` instead of the full 40 chars). Scans the objects directory for a unique prefix match.

### `src/index/index.hpp / index.cpp`
**Parses the binary `.git/index` file.** The format is:
```
"DIRC" (magic)  ← 4 bytes
version         ← 4 bytes, big-endian, always 2
entry_count     ← 4 bytes, big-endian
[entries...]
SHA-1 checksum  ← 20 bytes (hash of everything above)
```

Each entry contains timestamps, file size, mode, SHA-1, and path.

### `src/commands/cmd_init.cpp`
Creates the `.git/` directory structure and writes `HEAD`, `config`, `description`.

### `src/commands/cmd_hash_object.cpp`
Reads a file, computes its git SHA-1, optionally writes it as a loose object.

### `src/commands/cmd_cat_file.cpp`
Reads a loose object by SHA-1 and displays its type, size, or pretty-printed content.

### `src/commands/cmd_ls_files.cpp`
Parses `.git/index` and prints the tracked file paths.

---

## 5. How to Explain This Project in an Interview

### "Tell me about a project you've worked on"

> "I built `gitpp` — a Git-compatible version control system written from scratch in C++20. The goal was to implement Git's exact on-disk object format so that objects written by my tool can be read by real Git, and vice versa.
>
> In Phase 1, I implemented the plumbing layer: SHA-1 hashing via OpenSSL's EVP API, zlib compression for object storage, a loose object store with atomic writes, a binary index v2 parser, and commands like `hash-object`, `cat-file`, and `ls-files`. All tests pass and `git fsck` reports no errors on repositories created by my tool."

### "What was the hardest part?"

> "Correctly implementing the binary index format. Git's `.git/index` is a binary file where every integer is big-endian, entries are 8-byte aligned with null-padding, and the whole file ends with a SHA-1 checksum of all preceding bytes. Getting the padding calculation exactly right took careful testing — I wrote tests that build a valid index in memory, parse it, write it back, and parse it again to verify the round-trip is lossless."

### "What C++20 features did you use?"

> "`std::filesystem` for all file and directory operations, `std::span` for non-owning memory views instead of raw pointers, `std::string_view` to avoid unnecessary string allocations, `[[nodiscard]]` on all pure functions, and `std::starts_with` for string parsing. I also used RAII guards for OpenSSL contexts and atomic file writes with `rename()` for safe object storage."

### "Why OpenSSL instead of implementing SHA-1 yourself?"

> "The project specification required correctness against Git's on-disk format, so using a well-tested, standards-compliant implementation was the right choice. I also specifically used the EVP API (not the deprecated `SHA1()` function) because EVP is OpenSSL 3.x compatible and algorithm-agnostic — if Git moves to SHA-256, I'd only need to swap `EVP_sha1()` for `EVP_sha256()`."

---

## 6. Things to Learn to Fully Understand This Project

Work through these in order:

### Beginner
- [ ] **C++ basics**: classes, namespaces, `#include`, pointers vs references
- [ ] **C++ standard library**: `std::string`, `std::vector`, `std::ifstream`/`ofstream`
- [ ] **What is version control?** — watch a 10-minute Git intro video

### Intermediate
- [ ] **What is a hash function?** — SHA-1 specifically; why same input → same output
- [ ] **Big-endian vs little-endian** — how multi-byte numbers are stored
- [ ] **Binary file I/O in C++** — `std::ios::binary`, why it matters on Windows
- [ ] **RAII pattern in C++** — destructors, resource management
- [ ] **Git object model** — read [Git Internals](https://git-scm.com/book/en/v2/Git-Internals-Git-Objects) (Pro Git book, Chapter 10, free online)
- [ ] **zlib basics** — what is compression, deflate/inflate

### Advanced
- [ ] **`std::span` and `std::string_view`** — non-owning views, why they exist
- [ ] **`std::filesystem`** — cross-platform file operations
- [ ] **CMake basics** — `target_link_libraries`, `find_package`, `FetchContent`
- [ ] **OpenSSL EVP API** — why EVP instead of direct SHA1()
- [ ] **Atomic file operations** — why `write-then-rename` is safer than direct write
- [ ] **Git index v2 binary format** — skim the [git source code](https://github.com/git/git/blob/master/Documentation/gitformat-index.adoc)

### Resources
- 📖 [Pro Git Book (free)](https://git-scm.com/book/en/v2) — especially Chapter 10 "Git Internals"
- 📖 [C++ Reference](https://en.cppreference.com) — your go-to for C++ standard library docs
- 🎥 [Git Internals by Scott Chacon](https://www.youtube.com/watch?v=lx9ghTAx9us) — excellent 30-min talk
- 📄 [Write yourself a Git](https://wyag.thb.lt/) — Python version of the same idea, great for concepts

---

## 7. Frequently Asked Questions

**Q: Why not just use Python or Go? Why C++?**
> C++20 gives you direct memory control, zero-overhead abstractions, and standard filesystem/span/string_view support. It's also a strong signal in systems programming interviews.

**Q: Does this support all Git features?**
> Phase 1 covers only the plumbing (low-level) commands. Full Git has 150+ commands. Each phase adds more — see the roadmap.

**Q: Is SHA-1 safe? Isn't it broken?**
> SHA-1 has known collision attacks (SHAttered, 2017). Git now supports SHA-256 repositories. For this project, SHA-1 is used because it's still Git's default and the point is format compatibility, not cryptographic security.

**Q: What's the difference between a "loose object" and a "pack file"?**
> Loose objects: one file per object in `.git/objects/`. Pack files: thousands of objects compressed together in one `.pack` file with a `.idx` index. Git runs `gc` to pack loose objects. Phase 6 implements pack support.

**Q: Why does the index need a SHA-1 checksum at the end?**
> To detect corruption. If the file gets partially written or disk errors occur, the checksum mismatch reveals the damage. Same reason network packets have checksums.
