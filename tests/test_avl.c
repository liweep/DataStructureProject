/*
 * 文件：tests/test_avl.c
 * 对应模块：src/avl.c（AVL / 平衡二叉搜索树索引）
 *
 * 这些用例失败时，先去看 src/avl.c 里的 avl_create / avl_insert / avl_find /
 * avl_range_query / avl_size 是不是还停留在占位实现。
 */
#include <string.h>

#include "test_util.h"
#include "common.h"
#include "avl.h"

/* 简单造一首歌：这里按发行日期建索引，所以重点是 release_date。 */
static void make_song(Song *song, int id, const char *title, int release_date)
{
    memset(song, 0, sizeof(*song));
    song->id = id;
    strcpy(song->title, title);
    strcpy(song->artist, "Artist_001");
    song->release_date = release_date;
    song->duration_sec = 200;
}

int main(void)
{
    AvlTree *tree;
    SongList out;
    Song song_a;
    Song song_b;
    Song song_c;
    DsStatus status;

    make_song(&song_a, 1, "Song_A", 20200101);
    make_song(&song_b, 2, "Song_B", 20190101);
    make_song(&song_c, 3, "Song_C", 20210101);

    memset(&out, 0, sizeof(out));

    /* 1. 建树。 */
    tree = avl_create(SORT_KEY_RELEASE_DATE);
    DS_CHECK(tree != NULL, "avl_create(SORT_KEY_RELEASE_DATE) 应返回非空");

    if (tree == NULL) {
        DS_CHECK(0, "avl_create 失败，插入/查找/区间查询检查已跳过");
    } else {
        DS_CHECK_EQ_INT(avl_insert(tree, &song_a), DS_OK, "插入 20200101 应返回 DS_OK");
        DS_CHECK_EQ_INT(avl_insert(tree, &song_b), DS_OK, "插入 20190101 应返回 DS_OK");
        DS_CHECK_EQ_INT(avl_insert(tree, &song_c), DS_OK, "插入 20210101 应返回 DS_OK");
        DS_CHECK_EQ_INT(avl_size(tree), 3, "插入 3 首后 avl_size 应为 3");

        /* 2. 精确查找：(发行日期, 编号) 两个条件一起定位。 */
        DS_CHECK(avl_find(tree, 20200101, 1) == &song_a, "avl_find 应找到 20200101 那首");
        DS_CHECK(avl_find(tree, 20200101, 999) == NULL, "编号对不上时 avl_find 应返回 NULL");

        /* 3. 闭区间查询：[20190101, 20210101] 应返回 3 首，并且按日期升序。 */
        status = song_list_init(&out);
        DS_CHECK_EQ_INT(status, DS_OK, "song_list_init 应返回 DS_OK（区间查询结果要用）");

        if (status == DS_OK) {
            DS_CHECK_EQ_INT(avl_range_query(tree, 20190101, 20210101, &out), DS_OK,
                            "闭区间查询应返回 DS_OK");
            DS_CHECK_EQ_INT(out.count, 3, "闭区间 [20190101, 20210101] 应返回 3 首");

            if (out.count == 3) {
                DS_CHECK(out.items[0] == &song_b, "区间查询第 1 首应是最早的 20190101");
                DS_CHECK(out.items[1] == &song_a, "区间查询第 2 首应是 20200101");
                DS_CHECK(out.items[2] == &song_c, "区间查询第 3 首应是 20210101");
                DS_CHECK(out.items[0]->release_date <= out.items[1]->release_date
                             && out.items[1]->release_date <= out.items[2]->release_date,
                         "区间查询结果应按发行日期升序");
            }

            song_list_clear(&out);

            /* 4. low > high 属于非法参数。 */
            DS_CHECK_EQ_INT(avl_range_query(tree, 20210101, 20190101, &out),
                            DS_ERR_INVALID_ARG,
                            "区间下界大于上界时应返回 DS_ERR_INVALID_ARG");

            song_list_free(&out);
        } else {
            DS_CHECK(0, "song_list_init 失败，区间查询检查已跳过");
        }

        avl_destroy(tree);
        DS_CHECK(1, "avl_destroy 正常返回，未崩溃");
    }

    DS_TEST_SUMMARY("test_avl");
}
