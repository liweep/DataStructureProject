/*
 * 文件：tests/test_integration.c
 * 对应模块：src/song.c + src/hash_table.c（加载真实 CSV 后跑一遍小流程）
 *
 * DS_SAMPLE_CSV 由 CMake 通过 target_compile_definitions 传进来，
 * 指向 data/sample_songs.csv 的绝对路径，这样不依赖当前工作目录。
 *
 * 这些用例失败时，先去看 src/song.c 里的 song_store_load_csv 是不是还停留在
 * 占位实现；哈希相关的检查还要看 src/hash_table.c。
 */
#include <stdio.h>
#include <string.h>

#include "test_util.h"
#include "common.h"
#include "hash_table.h"
#include "song.h"

int main(void)
{
#ifndef DS_SAMPLE_CSV
    printf("[FAIL] 未定义 DS_SAMPLE_CSV，请用 CMake 构建 test_integration 目标\n");
    return 1;
#else
    Song *songs = NULL;
    int count = 0;
    DsStatus status;

    status = song_store_load_csv(DS_SAMPLE_CSV, &songs, &count);
    printf("[INFO] 加载 %s\n", DS_SAMPLE_CSV);
    DS_CHECK_EQ_INT(status, DS_OK, "加载 data/sample_songs.csv 应返回 DS_OK");

    if (status != DS_OK || songs == NULL) {
        DS_CHECK(0, "CSV 加载失败，后续条数/字段/哈希检查已跳过");
    } else {
        const Song *first = &songs[0];
        HashTable *table;

        /* 1. 样本文件固定 50 首数据（表头不算）。 */
        DS_CHECK_EQ_INT(count, 50, "sample_songs.csv 应有 50 首数据");

        /* 2. 第一首的关键字段都不能为空，时长要在 1..36000 之内。 */
        DS_CHECK(first->id > 0, "第一首的 id 应大于 0");
        DS_CHECK(strlen(first->title) > 0, "第一首的 title 不应为空");
        DS_CHECK(strlen(first->artist) > 0, "第一首的 artist 不应为空");
        DS_CHECK(first->release_date >= 19000101 && first->release_date <= 20251231,
                 "第一首的 release_date 应是合法日期（YYYYMMDD）");
        DS_CHECK(first->duration_sec >= 1 && first->duration_sec <= 36000,
                 "第一首的 duration_sec 应在 1..36000 之间");

        /* 3. 用哈希表按编号找第一首，应该能命中同一个对象。 */
        table = hash_create(16);
        DS_CHECK(table != NULL, "hash_create(16) 应返回非空");

        if (table == NULL) {
            DS_CHECK(0, "hash_create 失败，hash_find 集成检查已跳过");
        } else {
            DS_CHECK_EQ_INT(hash_insert(table, &songs[0]), DS_OK,
                            "把第一首插入哈希表应返回 DS_OK");
            DS_CHECK(hash_find(table, first->id) == &songs[0],
                     "hash_find 应查回第一首");
            DS_CHECK_EQ_INT(hash_size(table), 1, "只插 1 首时 size 应为 1");
            hash_destroy(table);
        }

        song_store_free(songs);
        songs = NULL;
        DS_CHECK(1, "song_store_free 正常返回，未崩溃");
    }

    DS_TEST_SUMMARY("test_integration");
#endif
}
