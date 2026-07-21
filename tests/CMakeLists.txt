cmake_minimum_required(VERSION 3.20)

# ── test_sha1 ──────────────────────────────────────────────────────────────────
add_executable(test_sha1
  test_sha1.cpp
  ../src/core/sha1.cpp
  ../src/core/zlib_utils.cpp)

target_include_directories(test_sha1 PRIVATE ../src)
target_link_libraries(test_sha1 PRIVATE Catch2::Catch2WithMain OpenSSL::Crypto ZLIB::ZLIB)
if(MSVC)
  target_compile_options(test_sha1 PRIVATE /W4)
else()
  target_compile_options(test_sha1 PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME sha1_tests COMMAND test_sha1)

# ── test_objects ───────────────────────────────────────────────────────────────
add_executable(test_objects
  test_objects.cpp
  ../src/core/sha1.cpp
  ../src/core/zlib_utils.cpp
  ../src/objects/blob.cpp
  ../src/objects/tree.cpp
  ../src/objects/commit.cpp
  ../src/objects/tag.cpp
  ../src/store/object_store.cpp)

target_include_directories(test_objects PRIVATE ../src)
target_link_libraries(test_objects PRIVATE Catch2::Catch2WithMain OpenSSL::Crypto ZLIB::ZLIB)
if(MSVC)
  target_compile_options(test_objects PRIVATE /W4)
else()
  target_compile_options(test_objects PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME objects_tests COMMAND test_objects)

# ── test_index ─────────────────────────────────────────────────────────────────
add_executable(test_index
  test_index.cpp
  ../src/core/sha1.cpp
  ../src/core/zlib_utils.cpp
  ../src/index/index.cpp)

target_include_directories(test_index PRIVATE ../src)
target_link_libraries(test_index PRIVATE Catch2::Catch2WithMain OpenSSL::Crypto ZLIB::ZLIB)
if(MSVC)
  target_compile_options(test_index PRIVATE /W4)
else()
  target_compile_options(test_index PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME index_tests COMMAND test_index)

# ── test_diff ──────────────────────────────────────────────────────────────────
# Placeholder — Myers diff is implemented in Phase 3.
add_executable(test_diff test_diff.cpp ../src/core/myers.cpp)
target_include_directories(test_diff PRIVATE ../src)
target_link_libraries(test_diff PRIVATE Catch2::Catch2WithMain)
if(MSVC)
  target_compile_options(test_diff PRIVATE /W4)
else()
  target_compile_options(test_diff PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME diff_tests COMMAND test_diff)
