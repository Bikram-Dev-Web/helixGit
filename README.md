# gitpp

A Git-compatible version control system written from scratch in modern C++20.

## Requirements

- CMake 3.20+
- C++20 compiler (GCC 11+, Clang 13+, MSVC 2022+)
- OpenSSL (for SHA-1)
- zlib

## Build

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
```

## Usage

```bash
# Initialize a repository
./build/gitpp init [directory]

# Hash a file as a git object
./build/gitpp hash-object [-w] [-t blob|tree|commit|tag] <file>

# Inspect an object
./build/gitpp cat-file (-t | -s | -p) <sha1>

# List tracked files
./build/gitpp ls-files [--stage]
```

## Run Tests

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build -V
```
