cmake_minimum_required(VERSION 3.20)
project(DataStructureProject C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

set(DS_SOURCES
    src/main.c
    src/app.c
    src/common.c
    src/song.c
    src/hash_table.c
    src/trie.c
    src/heap.c
    src/avl.c
    src/playlist.c
    src/history.c
)

add_executable(ds_app ${DS_SOURCES})
target_include_directories(ds_app PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)

if(MSVC)
    target_compile_options(ds_app PRIVATE /W4 /utf-8)
else()
    target_compile_options(ds_app PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Day 2/3 再逐步加入测试目标，例如：
# enable_testing()
# add_executable(test_hash tests/test_hash.c src/hash_table.c src/common.c)
# target_include_directories(test_hash PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
# add_test(NAME test_hash COMMAND test_hash)
