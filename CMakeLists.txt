cmake_minimum_required(VERSION 3.20)
project(DataStructureProject C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# 各业务模块的源文件：主程序和每个测试目标都复用这份列表。
set(DS_MODULE_SOURCES
    src/common.c
    src/song.c
    src/hash_table.c
    src/trie.c
    src/heap.c
    src/avl.c
    src/playlist.c
    src/history.c
)

if(MSVC)
    set(DS_WARNING_OPTIONS /W4 /utf-8)
else()
    set(DS_WARNING_OPTIONS -Wall -Wextra -Wpedantic)
endif()

# 主程序：菜单 + 集成流程 + 各模块。
add_executable(ds_app src/app.c src/main.c ${DS_MODULE_SOURCES})
target_include_directories(ds_app PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_options(ds_app PRIVATE ${DS_WARNING_OPTIONS})

enable_testing()

# 统一的测试目标生成方式：一个 tests/<name>.c 加上全部模块源文件。
function(ds_add_test name)
    add_executable(${name} tests/${name}.c ${DS_MODULE_SOURCES})
    target_include_directories(${name} PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${CMAKE_CURRENT_SOURCE_DIR}/tests
    )
    target_compile_options(${name} PRIVATE ${DS_WARNING_OPTIONS})
    add_test(NAME ${name} COMMAND ${name})
endfunction()

ds_add_test(test_common)
ds_add_test(test_hash)
ds_add_test(test_trie)
ds_add_test(test_heap)
ds_add_test(test_avl)
ds_add_test(test_playlist)
ds_add_test(test_history)
ds_add_test(test_integration)

# 集成测试需要知道样本 CSV 的位置，用绝对路径传进去，避免依赖工作目录。
target_compile_definitions(test_integration PRIVATE
    DS_SAMPLE_CSV="${CMAKE_CURRENT_SOURCE_DIR}/data/sample_songs.csv"
)

# 造数工具：gen_songs <count> <seed> <output_csv>
add_executable(gen_songs tools/gen_songs.c)
target_include_directories(gen_songs PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_options(gen_songs PRIVATE ${DS_WARNING_OPTIONS})

# 性能基准：perf_bench <输入CSV> <输出CSV>
# 需要链接各模块，因为它要调用 hash_find、trie_prefix_search、heap_top_n 等接口。
add_executable(perf_bench tools/perf_bench.c ${DS_MODULE_SOURCES})
target_include_directories(perf_bench PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_options(perf_bench PRIVATE ${DS_WARNING_OPTIONS})

# Windows 下 perf_bench 用 QueryPerformanceCounter 计时，需要链接系统库。
if(WIN32)
    target_link_libraries(perf_bench PRIVATE winmm)
endif()

# 第 2 期：Web 服务（REST + 静态托管），把六个模块的公开接口完整暴露给前端。
# 该层源码与核心模块分开存放，避免污染第一期的 src/ 与 include/。
add_executable(ds_server
    server/src/server_main.c
    server/src/http_server.c
    server/src/json.c
    ${DS_MODULE_SOURCES}
)
target_include_directories(ds_server PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/server/include
)
target_compile_options(ds_server PRIVATE ${DS_WARNING_OPTIONS})

if(WIN32)
    target_link_libraries(ds_server PRIVATE ws2_32)
endif()
