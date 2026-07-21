cmake_minimum_required(VERSION 3.20)
project(gitpp CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ── FetchContent dependencies ──────────────────────────────────────────────────
include(FetchContent)

FetchContent_Declare(CLI11
  GIT_REPOSITORY https://github.com/CLIUtils/CLI11
  GIT_TAG        v2.4.1)
FetchContent_MakeAvailable(CLI11)

FetchContent_Declare(Catch2
  GIT_REPOSITORY https://github.com/catchorg/Catch2
  GIT_TAG        v3.5.2)
FetchContent_MakeAvailable(Catch2)

# ── System dependencies ────────────────────────────────────────────────────────
find_package(OpenSSL REQUIRED)
find_package(ZLIB    REQUIRED)

# ── Phase 1 sources (explicit list – no glob, so CMake re-runs on new files) ───
set(GITPP_SOURCES
  src/main.cpp
  src/core/sha1.cpp
  src/core/zlib_utils.cpp
  src/objects/blob.cpp
  src/objects/tree.cpp
  src/objects/commit.cpp
  src/objects/tag.cpp
  src/store/object_store.cpp
  src/index/index.cpp
  src/commands/cmd_init.cpp
  src/commands/cmd_hash_object.cpp
  src/commands/cmd_cat_file.cpp
  src/commands/cmd_ls_files.cpp
  src/commands/cmd_add.cpp
  src/commands/cmd_write_tree.cpp
  src/commands/cmd_read_tree.cpp
  src/commands/cmd_status.cpp
  src/commands/cmd_commit.cpp
  src/commands/cmd_log.cpp
  src/commands/cmd_branch.cpp
  src/commands/cmd_checkout.cpp
  src/commands/cmd_merge.cpp
  src/core/refs.cpp
  src/core/myers.cpp
  src/core/dag.cpp
)

add_executable(gitpp ${GITPP_SOURCES})

target_include_directories(gitpp PRIVATE src)

target_link_libraries(gitpp PRIVATE
  CLI11::CLI11
  OpenSSL::Crypto
  ZLIB::ZLIB)

if(MSVC)
  target_compile_options(gitpp PRIVATE /W4)
else()
  target_compile_options(gitpp PRIVATE -Wall -Wextra -Wpedantic)
endif()

# ── Optional networking (Phase 5) ──────────────────────────────────────────────
option(GITPP_ENABLE_NETWORK "Build with libcurl for clone/fetch/push" OFF)
if(GITPP_ENABLE_NETWORK)
  find_package(CURL REQUIRED)
  target_link_libraries(gitpp PRIVATE CURL::libcurl)
  target_compile_definitions(gitpp PRIVATE GITPP_NETWORK=1)
endif()

# ── Tests ──────────────────────────────────────────────────────────────────────
enable_testing()
add_subdirectory(tests)
