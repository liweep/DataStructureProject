/*
 * 文件：tests/test_heap.c
 * 对应模块：src/heap.c（二叉堆 + Top-N）
 *
 * 这些用例失败时，先去看 src/heap.c 里的 heap_create / heap_push / heap_pop /
 * heap_top_n / full_sort_top_n 是不是还停留在占位实现。
 */
#include <string.h>

#include "test_util.h"
#include "common.h"
#include "heap.h"

/* 简单造一首歌：这里只关心时长，其他字段填固定值。 */
static void make_song(Song *song, int id, const char *title, int duration_sec)
{
    memset(song, 0, sizeof(*song));
    song->id = id;
    strcpy(song->title, title);
    strcpy(song->artist, "Artist_001");
    song->release_date = 20200101;
    song->duration_sec = duration_sec;
}

int main(void)
{
    Heap *heap;
    Song song_a;
    Song song_b;
    Song song_c;
    Song *songs[3];
    SongList heap_out;
    SongList sort_out;
    DsStatus status;

    make_song(&song_a, 1, "Song_A", 100);
    make_song(&song_b, 2, "Song_B", 300);
    make_song(&song_c, 3, "Song_C", 200);

    songs[0] = &song_a;
    songs[1] = &song_b;
    songs[2] = &song_c;

    memset(&heap_out, 0, sizeof(heap_out));
    memset(&sort_out, 0, sizeof(sort_out));

    /* 1. 建堆。 */
    heap = heap_create(4, SORT_KEY_DURATION);
    DS_CHECK(heap != NULL, "heap_create(4, SORT_KEY_DURATION) 应返回非空");

    if (heap == NULL) {
        DS_CHECK(0, "heap_create 失败，push/pop 相关检查已跳过");
    } else {
        DS_CHECK_EQ_INT(heap_push(heap, &song_a), DS_OK, "push 时长 100 应返回 DS_OK");
        DS_CHECK_EQ_INT(heap_push(heap, &song_b), DS_OK, "push 时长 300 应返回 DS_OK");
        DS_CHECK_EQ_INT(heap_push(heap, &song_c), DS_OK, "push 时长 200 应返回 DS_OK");

        /* 2. 弹出顺序：大顶堆按时长降序，应该是 300 -> 200 -> 100。 */
        DS_CHECK(heap_pop(heap) == &song_b, "第 1 次 pop 应是时长 300 的 Song_B");
        DS_CHECK(heap_pop(heap) == &song_c, "第 2 次 pop 应是时长 200 的 Song_C");
        DS_CHECK(heap_pop(heap) == &song_a, "第 3 次 pop 应是时长 100 的 Song_A");
        DS_CHECK(heap_pop(heap) == NULL, "空堆 pop 应返回 NULL");

        heap_destroy(heap);
        DS_CHECK(1, "heap_destroy 正常返回，未崩溃");
    }

    /* 3. heap_top_n 取前 2 首，按时长降序。 */
    status = song_list_init(&heap_out);
    DS_CHECK_EQ_INT(status, DS_OK, "song_list_init 应返回 DS_OK（Top-N 结果要用）");

    if (status == DS_OK) {
        DS_CHECK_EQ_INT(heap_top_n(songs, 3, 2, SORT_KEY_DURATION, &heap_out), DS_OK,
                        "heap_top_n 取前 2 首应返回 DS_OK");
        DS_CHECK_EQ_INT(heap_out.count, 2, "heap_top_n 应输出 2 首");

        if (heap_out.count == 2) {
            DS_CHECK(heap_out.items[0] == &song_b, "heap_top_n 第 1 名应是时长 300 的 Song_B");
            DS_CHECK(heap_out.items[1] == &song_c, "heap_top_n 第 2 名应是时长 200 的 Song_C");
        }
        song_list_free(&heap_out);
    } else {
        DS_CHECK(0, "song_list_init 失败，heap_top_n 检查已跳过");
    }

    /* 4. full_sort_top_n 的结果必须和 heap_top_n 一致。 */
    status = song_list_init(&sort_out);
    DS_CHECK_EQ_INT(status, DS_OK, "song_list_init 应返回 DS_OK（全排序结果要用）");

    if (status == DS_OK) {
        DS_CHECK_EQ_INT(full_sort_top_n(songs, 3, 2, SORT_KEY_DURATION, &sort_out), DS_OK,
                        "full_sort_top_n 取前 2 首应返回 DS_OK");
        DS_CHECK_EQ_INT(sort_out.count, 2, "full_sort_top_n 应输出 2 首");

        if (sort_out.count == 2) {
            DS_CHECK(sort_out.items[0] == &song_b, "full_sort_top_n 第 1 名应与堆结果一致");
            DS_CHECK(sort_out.items[1] == &song_c, "full_sort_top_n 第 2 名应与堆结果一致");
        }
        song_list_free(&sort_out);
    } else {
        DS_CHECK(0, "song_list_init 失败，full_sort_top_n 检查已跳过");
    }

    /* 5. 边界：n 为 1、等于总数、大于总数，结果都应是「按时长从大到小」。 */
    status = song_list_init(&heap_out);
    if (status == DS_OK) {
        DS_CHECK_EQ_INT(heap_top_n(songs, 3, 1, SORT_KEY_DURATION, &heap_out), DS_OK,
                        "heap_top_n 传 n=1 应返回 DS_OK");
        DS_CHECK_EQ_INT(heap_out.count, 1, "heap_top_n 传 n=1 应只输出 1 首");
        if (heap_out.count == 1) {
            DS_CHECK(heap_out.items[0] == &song_b, "n=1 时应只取时长最大的 Song_B");
        }
        song_list_clear(&heap_out);

        DS_CHECK_EQ_INT(heap_top_n(songs, 3, 3, SORT_KEY_DURATION, &heap_out), DS_OK,
                        "heap_top_n 传 n 等于总数应返回 DS_OK");
        DS_CHECK_EQ_INT(heap_out.count, 3, "n 等于总数时应输出全部 3 首");
        if (heap_out.count == 3) {
            DS_CHECK(heap_out.items[0] == &song_b && heap_out.items[1] == &song_c
                         && heap_out.items[2] == &song_a,
                     "n 等于总数时应按时长降序 300 -> 200 -> 100");
        }
        song_list_clear(&heap_out);

        DS_CHECK_EQ_INT(heap_top_n(songs, 3, 10, SORT_KEY_DURATION, &heap_out), DS_OK,
                        "heap_top_n 传 n 大于总数应返回 DS_OK");
        DS_CHECK_EQ_INT(heap_out.count, 3, "n 大于总数时应输出全部 3 首");
        song_list_free(&heap_out);
    } else {
        DS_CHECK(0, "song_list_init 失败，n 边界检查已跳过");
    }

    /* 6. 全排序基线在 n 大于总数时也要和堆结果一致。 */
    status = song_list_init(&sort_out);
    if (status == DS_OK) {
        DS_CHECK_EQ_INT(full_sort_top_n(songs, 3, 10, SORT_KEY_DURATION, &sort_out), DS_OK,
                        "full_sort_top_n 传 n 大于总数应返回 DS_OK");
        DS_CHECK_EQ_INT(sort_out.count, 3, "n 大于总数时全排序也应输出 3 首");
        if (sort_out.count == 3) {
            DS_CHECK(sort_out.items[0] == &song_b && sort_out.items[1] == &song_c
                         && sort_out.items[2] == &song_a,
                     "全排序 n 大于总数时应按时长降序 300 -> 200 -> 100");
        }
        song_list_free(&sort_out);
    } else {
        DS_CHECK(0, "song_list_init 失败，全排序边界检查已跳过");
    }

    /* 7. n <= 0 属于非法参数。 */
    status = song_list_init(&sort_out);
    if (status == DS_OK) {
        DS_CHECK_EQ_INT(heap_top_n(songs, 3, 0, SORT_KEY_DURATION, &sort_out),
                        DS_ERR_INVALID_ARG, "heap_top_n 传 n=0 应返回 DS_ERR_INVALID_ARG");
        DS_CHECK_EQ_INT(full_sort_top_n(songs, 3, -1, SORT_KEY_DURATION, &sort_out),
                        DS_ERR_INVALID_ARG, "full_sort_top_n 传 n=-1 应返回 DS_ERR_INVALID_ARG");
        song_list_free(&sort_out);
    } else {
        DS_CHECK(0, "song_list_init 失败，非法参数检查已跳过");
    }

    DS_TEST_SUMMARY("test_heap");
}
