/*
 * 文件：tests/test_trie.c
 * 对应模块：src/trie.c（Trie 前缀检索）
 *
 * 这些用例失败时，先去看 src/trie.c 里的 trie_create / trie_insert /
 * trie_prefix_search / trie_node_count 是不是还停留在占位实现。
 */
#include <string.h>

#include "test_util.h"
#include "common.h"
#include "trie.h"

/* 简单造一首歌，字段都填满，方便断言。 */
static void make_song(Song *song, int id, const char *title)
{
    memset(song, 0, sizeof(*song));
    song->id = id;
    strcpy(song->title, title);
    strcpy(song->artist, "Artist_001");
    song->release_date = 20200101;
    song->duration_sec = 200;
}

int main(void)
{
    Trie *trie;
    SongList out;
    Song song_a;
    Song song_b;
    DsStatus status;

    make_song(&song_a, 1, "abc");
    make_song(&song_b, 2, "abd");

    memset(&out, 0, sizeof(out));

    /* 1. 建树。 */
    trie = trie_create();
    DS_CHECK(trie != NULL, "trie_create 应返回非空");

    if (trie == NULL) {
        DS_CHECK(0, "trie_create 失败，插入/前缀查询相关检查已跳过");
    } else {
        DS_CHECK_EQ_INT(trie_insert(trie, "abc", &song_a), DS_OK, "插入 abc 应返回 DS_OK");
        DS_CHECK_EQ_INT(trie_insert(trie, "abd", &song_b), DS_OK, "插入 abd 应返回 DS_OK");

        /* 2. 前缀 ab 应该命中 2 首。 */
        status = song_list_init(&out);
        DS_CHECK_EQ_INT(status, DS_OK, "song_list_init 应返回 DS_OK（前缀查询要用）");

        if (status == DS_OK) {
            DS_CHECK_EQ_INT(trie_prefix_search(trie, "ab", &out), DS_OK,
                            "前缀 ab 查询应返回 DS_OK");
            DS_CHECK_EQ_INT(out.count, 2, "前缀 ab 应命中 2 首");

            song_list_clear(&out);

            /* 3. 无匹配前缀：返回 DS_OK，但结果为空。 */
            DS_CHECK_EQ_INT(trie_prefix_search(trie, "zzz", &out), DS_OK,
                            "前缀 zzz 无匹配时应返回 DS_OK");
            DS_CHECK_EQ_INT(out.count, 0, "前缀 zzz 的结果应为空");

            song_list_free(&out);
        } else {
            DS_CHECK(0, "song_list_init 失败，前缀查询检查已跳过");
        }

        /* 4. 节点数：根节点 + a + b + c + d，肯定大于 1。 */
        DS_CHECK(trie_node_count(trie) > 1, "trie_node_count 应大于 1");

        trie_destroy(trie);
        DS_CHECK(1, "trie_destroy 正常返回，未崩溃");
    }

    DS_TEST_SUMMARY("test_trie");
}
