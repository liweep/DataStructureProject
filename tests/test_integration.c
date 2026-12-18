/*
 * 文件：tests/test_integration.c
 * 对应模块：src/song.c + 各模块（加载真实 CSV 后跑一遍端到端小流程）
 *
 * DS_SAMPLE_CSV 由 CMake 通过 target_compile_definitions 传进来，
 * 指向 data/sample_songs.csv 的绝对路径，这样不依赖当前工作目录。
 *
 * 这个文件覆盖文档 8.3 里要求的集成用例：
 *   正常路径：CSV 加载、字段校验、哈希查找、前缀检索、Top-N、区间查询；
 *   异常路径：空历史回退、空播放列表删除、非法时长 CSV、缺字段 CSV。
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "test_util.h"
#include "avl.h"
#include "common.h"
#include "hash_table.h"
#include "heap.h"
#include "history.h"
#include "playlist.h"
#include "song.h"
#include "trie.h"

/* 构造异常 CSV 用到的临时文件名，测试结束就删掉。 */
#define BAD_DURATION_CSV "test_integration_bad_duration.csv"
#define BAD_FIELD_CSV "test_integration_bad_field.csv"
#define CSV_HEADER "id,title,artist,release_date,duration_sec\n"

/* 写一个只有一行数据的临时 CSV，内容由参数决定。返回 1 表示写成功。 */
static int write_temp_csv(const char *path, const char *header, const char *row)
{
    FILE *file = fopen(path, "w");

    if (file == NULL) {
        return 0;
    }
    if (header != NULL) {
        fputs(header, file);
    }
    if (row != NULL) {
        fputs(row, file);
    }
    fclose(file);
    return 1;
}

/* 线性扫描统计某个时长区间的歌曲数，用来和 AVL 的结果对照。 */
static int linear_duration_count(const Song *songs, int count, int low, int high)
{
    int hits = 0;
    int i;

    for (i = 0; i < count; i++) {
        if (songs[i].duration_sec >= low && songs[i].duration_sec <= high) {
            hits++;
        }
    }
    return hits;
}

int main(void)
{
#ifndef DS_SAMPLE_CSV
    printf("[FAIL] 未定义 DS_SAMPLE_CSV，请用 CMake 构建 test_integration 目标\n");
    return 1;
#else
    Song *songs = NULL;
    Song **refs = NULL;
    int count = 0;
    DsStatus status;

    status = song_store_load_csv(DS_SAMPLE_CSV, &songs, &count);
    printf("[INFO] 加载 %s\n", DS_SAMPLE_CSV);
    DS_CHECK_EQ_INT(status, DS_OK, "加载 data/sample_songs.csv 应返回 DS_OK");

    if (status != DS_OK || songs == NULL) {
        DS_CHECK(0, "CSV 加载失败，后续条数/字段/哈希检查已跳过");
        DS_TEST_SUMMARY("test_integration");
        return 1;
    }

    {
        const Song *first = &songs[0];
        HashTable *table;
        Trie *trie;
        AvlTree *tree;
        SongList out;
        SongList baseline;
        int i;
        int same;

        /* ---------- 一、加载结果与字段 ---------- */

        /* 样本文件固定 50 首数据（表头不算）。 */
        DS_CHECK_EQ_INT(count, 50, "sample_songs.csv 应有 50 首数据");

        DS_CHECK(first->id > 0, "第一首的 id 应大于 0");
        DS_CHECK(strlen(first->title) > 0, "第一首的 title 不应为空");
        DS_CHECK(strlen(first->artist) > 0, "第一首的 artist 不应为空");
        DS_CHECK(first->release_date >= 19000101 && first->release_date <= 20251231,
                 "第一首的 release_date 应是合法日期（YYYYMMDD）");
        DS_CHECK(first->duration_sec >= 1 && first->duration_sec <= 36000,
                 "第一首的 duration_sec 应在 1..36000 之间");

        /* 编号唯一性：整份样本里不应出现重复编号。 */
        (void)i;
        {
            int duplicated = 0;
            int a;
            int b;

            for (a = 0; a < count; a++) {
                for (b = a + 1; b < count; b++) {
                    if (songs[a].id == songs[b].id) {
                        duplicated = 1;
                    }
                }
            }
            DS_CHECK(!duplicated, "样本数据的编号应当唯一");
        }

        /* ---------- 二、哈希按编号查找 ---------- */

        table = hash_create(16);
        DS_CHECK(table != NULL, "hash_create(16) 应返回非空");

        if (table == NULL) {
            DS_CHECK(0, "hash_create 失败，hash_find 集成检查已跳过");
        } else {
            for (i = 0; i < count; i++) {
                if (hash_insert(table, &songs[i]) != DS_OK) {
                    break;
                }
            }
            DS_CHECK_EQ_INT(hash_size(table), count, "全部记录应插入哈希表");

            DS_CHECK(hash_find(table, first->id) == &songs[0], "hash_find 应查回第一首");
            DS_CHECK(hash_find(table, songs[count - 1].id) == &songs[count - 1],
                     "hash_find 应查回最后一首");
            DS_CHECK(hash_find(table, 999999) == NULL, "不存在的编号应返回 NULL");

            hash_destroy(table);
        }

        /* ---------- 三、Trie 前缀检索 ---------- */

        trie = trie_create();
        DS_CHECK(trie != NULL, "trie_create 应返回非空");

        if (trie == NULL) {
            DS_CHECK(0, "trie_create 失败，前缀检索集成检查已跳过");
        } else {
            char prefix[16];
            size_t len = strlen(first->title);

            for (i = 0; i < count; i++) {
                if (trie_insert(trie, songs[i].title, &songs[i]) != DS_OK) {
                    break;
                }
            }

            if (len > 6) {
                len = 6;
            }
            /* 前缀不能截断在多字节汉字的中间，末尾是续字节就往前退。 */
            while (len > 0 && ((unsigned char)first->title[len] & 0xC0) == 0x80) {
                len--;
            }
            memcpy(prefix, first->title, len);
            prefix[len] = '\0';

            status = song_list_init(&out);
            DS_CHECK_EQ_INT(status, DS_OK, "song_list_init 应成功（前缀检索用）");

            if (status == DS_OK) {
                DS_CHECK_EQ_INT(trie_prefix_search(trie, prefix, &out), DS_OK,
                                "前缀检索应返回 DS_OK");
                DS_CHECK(out.count >= 1, "以第一首标题为前缀应至少命中它自己");

                same = 0;
                for (i = 0; i < out.count; i++) {
                    if (out.items[i] == &songs[0]) {
                        same = 1;
                    }
                }
                DS_CHECK(same, "前缀检索结果里应包含第一首");

                song_list_clear(&out);
                DS_CHECK_EQ_INT(trie_prefix_search(trie, "不可能存在的前缀zzz", &out), DS_OK,
                                "查不到的前缀也应返回 DS_OK");
                DS_CHECK_EQ_INT(out.count, 0, "查不到的前缀应输出 0 条");
                song_list_free(&out);
            }

            trie_destroy(trie);
        }

        /* ---------- 四、Top-N 与全排序一致 ---------- */

        refs = (Song **)malloc((size_t)count * sizeof(Song *));
        DS_CHECK(refs != NULL, "歌曲地址表分配应成功");

        if (refs != NULL) {
            for (i = 0; i < count; i++) {
                refs[i] = &songs[i];
            }

            status = song_list_init(&out);
            if (status == DS_OK) {
                DsStatus heap_status = song_list_init(&baseline);

                DS_CHECK_EQ_INT(heap_status, DS_OK, "song_list_init 应成功（对照结果用）");

                if (heap_status == DS_OK) {
                    DS_CHECK_EQ_INT(heap_top_n(refs, count, 10, SORT_KEY_DURATION, &out),
                                    DS_OK, "Top-10 排行榜应返回 DS_OK");
                    DS_CHECK_EQ_INT(
                        full_sort_top_n(refs, count, 10, SORT_KEY_DURATION, &baseline),
                        DS_OK, "全排序基线应返回 DS_OK");
                    DS_CHECK_EQ_INT(out.count, 10, "Top-10 应输出 10 首");

                    same = (out.count == baseline.count);
                    for (i = 0; same && i < out.count; i++) {
                        if (out.items[i] != baseline.items[i]) {
                            same = 0;
                        }
                    }
                    DS_CHECK(same, "堆取前 10 名应与全排序结果逐条一致");

                    song_list_free(&baseline);
                }
                song_list_free(&out);
            }

            free(refs);
            refs = NULL;
        }

        /* ---------- 五、AVL 区间查询与线性过滤一致 ---------- */

        tree = avl_create(SORT_KEY_DURATION);
        DS_CHECK(tree != NULL, "avl_create 应返回非空");

        if (tree == NULL) {
            DS_CHECK(0, "avl_create 失败，区间查询集成检查已跳过");
        } else {
            int linear_hits;

            for (i = 0; i < count; i++) {
                if (avl_insert(tree, &songs[i]) != DS_OK) {
                    break;
                }
            }
            DS_CHECK_EQ_INT(avl_size(tree), count, "全部记录应插入 AVL");

            status = song_list_init(&out);
            if (status == DS_OK) {
                DS_CHECK_EQ_INT(avl_range_query(tree, 100, 300, &out), DS_OK,
                                "区间查询应返回 DS_OK");
                linear_hits = linear_duration_count(songs, count, 100, 300);
                DS_CHECK_EQ_INT(out.count, linear_hits,
                                "AVL 区间结果条数应与线性过滤相同");
                song_list_free(&out);
            }

            avl_destroy(tree);
        }

        /* ---------- 六、空历史回退 ---------- */

        {
            History *history = history_create();
            Song *popped = &songs[0];

            DS_CHECK(history != NULL, "history_create 应返回非空");

            if (history != NULL) {
                DS_CHECK_EQ_INT(history_pop(history, &popped), DS_ERR_EMPTY,
                                "空历史回退应返回 DS_ERR_EMPTY");
                DS_CHECK(popped == &songs[0], "空历史回退失败时不应改动输出指针");
                DS_CHECK_EQ_INT(history_push(history, &songs[0]), DS_OK,
                                "历史压入应返回 DS_OK");
                DS_CHECK_EQ_INT(history_pop(history, &popped), DS_OK, "历史回退应返回 DS_OK");
                DS_CHECK(popped == &songs[0], "回退拿到的应是刚压入的那首");
                DS_CHECK(history_peek(history) == NULL, "回退到空后 peek 应返回 NULL");
                history_destroy(history);
            }
        }

        /* ---------- 七、空播放列表删除 ---------- */

        {
            Playlist *playlist = playlist_create();

            DS_CHECK(playlist != NULL, "playlist_create 应返回非空");

            if (playlist != NULL) {
                SongList empty_out;

                DS_CHECK_EQ_INT(playlist_remove_by_id(playlist, 1), DS_ERR_EMPTY,
                                "空播放列表删除应返回 DS_ERR_EMPTY");
                DS_CHECK_EQ_INT(playlist_push_back(playlist, &songs[0]), DS_OK,
                                "播放列表尾插应返回 DS_OK");
                DS_CHECK_EQ_INT(playlist_remove_by_id(playlist, songs[0].id), DS_OK,
                                "删除刚加入的那首应返回 DS_OK");
                DS_CHECK(playlist_is_empty(playlist), "删完最后一首后应为空");

                if (song_list_init(&empty_out) == DS_OK) {
                    DS_CHECK_EQ_INT(playlist_traverse(playlist, &empty_out), DS_OK,
                                    "空播放列表遍历应返回 DS_OK");
                    DS_CHECK_EQ_INT(empty_out.count, 0, "空播放列表遍历结果应为空");
                    song_list_free(&empty_out);
                }
                playlist_destroy(playlist);
            }
        }
    }

    song_store_free(songs);
    songs = NULL;
    DS_CHECK(1, "song_store_free 正常返回，未崩溃");

    /* ---------- 八、异常 CSV：非法时长 ---------- */
    {
        Song *bad = NULL;
        int bad_count = 0;

        if (write_temp_csv(BAD_DURATION_CSV, CSV_HEADER, "1,BadDuration,Artist,20200101,40000\n")) {
            status = song_store_load_csv(BAD_DURATION_CSV, &bad, &bad_count);
            DS_CHECK_EQ_INT(status, DS_ERR_INVALID_DURATION,
                            "时长超过 36000 应返回 DS_ERR_INVALID_DURATION");
            DS_CHECK(bad == NULL, "加载失败时不应留下半成品数组");
            DS_CHECK_EQ_INT(bad_count, 0, "加载失败时条数应为 0");
            remove(BAD_DURATION_CSV);
        } else {
            DS_CHECK(0, "无法创建临时文件，非法时长用例已跳过");
        }

        if (write_temp_csv(BAD_DURATION_CSV, CSV_HEADER, "1,ZeroDuration,Artist,20200101,0\n")) {
            status = song_store_load_csv(BAD_DURATION_CSV, &bad, &bad_count);
            DS_CHECK_EQ_INT(status, DS_ERR_INVALID_DURATION,
                            "时长为 0 也应返回 DS_ERR_INVALID_DURATION");
            remove(BAD_DURATION_CSV);
        }
    }

    /* ---------- 九、异常 CSV：缺字段 ---------- */
    {
        Song *bad = NULL;
        int bad_count = 0;

        if (write_temp_csv(BAD_FIELD_CSV, CSV_HEADER, "1,OnlyFourFields,Artist,20200101\n")) {
            status = song_store_load_csv(BAD_FIELD_CSV, &bad, &bad_count);
            DS_CHECK_EQ_INT(status, DS_ERR_PARSE, "字段不足 5 个应返回 DS_ERR_PARSE");
            DS_CHECK(bad == NULL, "字段缺失时不应留下半成品数组");
            remove(BAD_FIELD_CSV);
        } else {
            DS_CHECK(0, "无法创建临时文件，缺字段用例已跳过");
        }

        if (write_temp_csv(BAD_FIELD_CSV, "wrong,header\n", "1,Song,Artist,20200101,200\n")) {
            status = song_store_load_csv(BAD_FIELD_CSV, &bad, &bad_count);
            DS_CHECK_EQ_INT(status, DS_ERR_PARSE, "表头不匹配应返回 DS_ERR_PARSE");
            remove(BAD_FIELD_CSV);
        }
    }

    /* ---------- 十、文件不存在 ---------- */
    {
        Song *bad = NULL;
        int bad_count = 0;

        status = song_store_load_csv("no_such_file_12345.csv", &bad, &bad_count);
        DS_CHECK_EQ_INT(status, DS_ERR_IO, "文件打不开应返回 DS_ERR_IO");
    }

    DS_TEST_SUMMARY("test_integration");
    return 0;
#endif
}
