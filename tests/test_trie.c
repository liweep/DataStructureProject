/*
 * 文件：tests/test_trie.c
 * 对应模块：src/trie.c（Trie 前缀检索，M3）
 * 标注：【AI 可辅助】用例初稿由 AI 生成，本人逐行复核、编译并跑通后入库。
 *
 * 覆盖 M3 任务书第 8.3 节全部必测用例：
 *   trie_empty_search / trie_insert_and_exact_prefix / trie_full_key_prefix /
 *   trie_long_prefix / trie_no_match / trie_empty_prefix / trie_duplicate_key /
 *   trie_destroy_no_leak / trie_bulk_1k / trie_bulk_10k / trie_null_args /
 *   trie_out_append
 *
 * 注意：src/trie.c 是【手写】核心文件，本测试只调用公开接口，不修改也不绕过它。
 *       若 src/trie.c 仍是占位实现，下面大量 FAIL 属预期现象；请本人按框架注释
 *       写完 trie.c 后再重新编译运行，不要为了让测试变绿而改断言。
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "test_util.h"
#include "common.h"
#include "trie.h"

/* 造一首字段完整的歌，方便做指针一致性断言。 */
static void make_song(Song *song, int id, const char *title)
{
    memset(song, 0, sizeof(*song));
    song->id = id;
    strcpy(song->title, title);
    strcpy(song->artist, "Artist_001");
    song->release_date = 20200101;
    song->duration_sec = 200;
}

/* 线性查找：list 里是否保存了 song 这个借用指针。 */
static int list_has_song(const SongList *list, const Song *song)
{
    int i;
    for (i = 0; i < list->count; ++i) {
        if (list->items[i] == song) {
            return 1;
        }
    }
    return 0;
}

/* 建树失败时统一记一条 FAIL 并跳过本用例，避免空指针解引用。 */
static Trie *must_create_trie(const char *msg)
{
    Trie *trie = trie_create();
    DS_CHECK(trie != NULL, msg);
    if (trie == NULL) {
        DS_CHECK(0, "建树失败，本用例后续检查已跳过");
    }
    return trie;
}

/* ------------------------------------------------------------------ */
/* trie_empty_search：新建空树，任意前缀检索返回 DS_OK 且结果为空。      */
/* ------------------------------------------------------------------ */
static void test_empty_search(void)
{
    Trie *trie = must_create_trie("[trie_empty_search] trie_create 应返回非空");
    SongList out;

    if (trie == NULL) {
        return;
    }
    if (song_list_init(&out) != DS_OK) {
        DS_CHECK(0, "[trie_empty_search] song_list_init 失败，检查已跳过");
        trie_destroy(trie);
        return;
    }

    DS_CHECK_EQ_INT(trie_prefix_search(trie, "anything", &out), DS_OK,
                    "[trie_empty_search] 空树检索应返回 DS_OK");
    DS_CHECK_EQ_INT(out.count, 0,
                    "[trie_empty_search] 空树检索结果应为空");

    song_list_free(&out);
    trie_destroy(trie);
}

/* ------------------------------------------------------------------ */
/* trie_insert_and_exact_prefix：插 "Love Story"，查 "Love" 命中且指针一致。 */
/* ------------------------------------------------------------------ */
static void test_insert_and_exact_prefix(void)
{
    Trie *trie = must_create_trie("[trie_insert_and_exact_prefix] trie_create 应返回非空");
    Song song;
    SongList out;

    if (trie == NULL) {
        return;
    }
    make_song(&song, 1, "Love Story");
    DS_CHECK_EQ_INT(trie_insert(trie, "Love Story", &song), DS_OK,
                    "[trie_insert_and_exact_prefix] 插入应返回 DS_OK");

    if (song_list_init(&out) != DS_OK) {
        DS_CHECK(0, "[trie_insert_and_exact_prefix] song_list_init 失败，检查已跳过");
        trie_destroy(trie);
        return;
    }

    DS_CHECK_EQ_INT(trie_prefix_search(trie, "Love", &out), DS_OK,
                    "[trie_insert_and_exact_prefix] 前缀 Love 查询应返回 DS_OK");
    DS_CHECK_EQ_INT(out.count, 1,
                    "[trie_insert_and_exact_prefix] 前缀 Love 应命中 1 首");
    if (out.count >= 1) {
        DS_CHECK(out.items[0] == &song,
                 "[trie_insert_and_exact_prefix] 返回指针应与插入时一致");
    }

    song_list_free(&out);
    trie_destroy(trie);
}

/* ------------------------------------------------------------------ */
/* trie_full_key_prefix：查完整 key 时，应返回该 key 及其更长的延伸 key。  */
/* ------------------------------------------------------------------ */
static void test_full_key_prefix(void)
{
    Trie *trie = must_create_trie("[trie_full_key_prefix] trie_create 应返回非空");
    Song short_song;
    Song exact_song;
    Song longer_song;
    SongList out;

    if (trie == NULL) {
        return;
    }
    make_song(&short_song, 1, "Love");
    make_song(&exact_song, 2, "Love Story");
    make_song(&longer_song, 3, "Love Story Live");

    DS_CHECK_EQ_INT(trie_insert(trie, "Love", &short_song), DS_OK,
                    "[trie_full_key_prefix] 插入短 key 应返回 DS_OK");
    DS_CHECK_EQ_INT(trie_insert(trie, "Love Story", &exact_song), DS_OK,
                    "[trie_full_key_prefix] 插入完整 key 应返回 DS_OK");
    DS_CHECK_EQ_INT(trie_insert(trie, "Love Story Live", &longer_song), DS_OK,
                    "[trie_full_key_prefix] 插入延伸 key 应返回 DS_OK");

    if (song_list_init(&out) != DS_OK) {
        DS_CHECK(0, "[trie_full_key_prefix] song_list_init 失败，检查已跳过");
        trie_destroy(trie);
        return;
    }

    DS_CHECK_EQ_INT(trie_prefix_search(trie, "Love Story", &out), DS_OK,
                    "[trie_full_key_prefix] 完整 key 查询应返回 DS_OK");
    DS_CHECK_EQ_INT(out.count, 2,
                    "[trie_full_key_prefix] 完整 key 应命中该 key 与延伸 key 共 2 首");
    DS_CHECK(list_has_song(&out, &exact_song),
             "[trie_full_key_prefix] 结果应包含完整 key 对应的歌");
    DS_CHECK(list_has_song(&out, &longer_song),
             "[trie_full_key_prefix] 结果应包含延伸 key 对应的歌");
    DS_CHECK(!list_has_song(&out, &short_song),
             "[trie_full_key_prefix] 更短的 key 不应被命中");

    song_list_free(&out);
    trie_destroy(trie);
}

/* ------------------------------------------------------------------ */
/* trie_long_prefix：127 字节 key、120 字节前缀，应命中且不越界。        */
/* ------------------------------------------------------------------ */
static void test_long_prefix(void)
{
    char key[SONG_TITLE_MAX];
    char prefix[121];
    Trie *trie;
    Song song;
    SongList out;

    memset(key, 'a', SONG_TITLE_MAX - 1);
    key[SONG_TITLE_MAX - 1] = '\0';       /* 127 个字符 + 结尾 0 */
    memset(prefix, 'a', 120);
    prefix[120] = '\0';

    trie = must_create_trie("[trie_long_prefix] trie_create 应返回非空");
    if (trie == NULL) {
        return;
    }
    make_song(&song, 1, key);
    DS_CHECK_EQ_INT(trie_insert(trie, key, &song), DS_OK,
                    "[trie_long_prefix] 插入 127 字节 key 应返回 DS_OK");

    if (song_list_init(&out) != DS_OK) {
        DS_CHECK(0, "[trie_long_prefix] song_list_init 失败，检查已跳过");
        trie_destroy(trie);
        return;
    }

    DS_CHECK_EQ_INT(trie_prefix_search(trie, prefix, &out), DS_OK,
                    "[trie_long_prefix] 120 字节前缀查询应返回 DS_OK");
    DS_CHECK_EQ_INT(out.count, 1,
                    "[trie_long_prefix] 长前缀应命中 1 首");
    if (out.count >= 1) {
        DS_CHECK(out.items[0] == &song,
                 "[trie_long_prefix] 长前缀命中指针应一致");
    }

    song_list_free(&out);
    trie_destroy(trie);
}

/* ------------------------------------------------------------------ */
/* trie_no_match：检索不存在的 "Zzz"，返回 DS_OK 且结果为空。            */
/* ------------------------------------------------------------------ */
static void test_no_match(void)
{
    Trie *trie = must_create_trie("[trie_no_match] trie_create 应返回非空");
    Song song;
    SongList out;

    if (trie == NULL) {
        return;
    }
    make_song(&song, 1, "Love Story");
    trie_insert(trie, "Love Story", &song);

    if (song_list_init(&out) != DS_OK) {
        DS_CHECK(0, "[trie_no_match] song_list_init 失败，检查已跳过");
        trie_destroy(trie);
        return;
    }

    DS_CHECK_EQ_INT(trie_prefix_search(trie, "Zzz", &out), DS_OK,
                    "[trie_no_match] 无匹配应返回 DS_OK 而非错误码");
    DS_CHECK_EQ_INT(out.count, 0,
                    "[trie_no_match] 无匹配时结果应为空");

    song_list_free(&out);
    trie_destroy(trie);
}

/* ------------------------------------------------------------------ */
/* trie_empty_prefix：空前缀返回 DS_ERR_INVALID_ARG，out 原有内容不变。   */
/* ------------------------------------------------------------------ */
static void test_empty_prefix(void)
{
    Trie *trie = must_create_trie("[trie_empty_prefix] trie_create 应返回非空");
    Song sentinel;
    SongList out;

    if (trie == NULL) {
        return;
    }
    if (song_list_init(&out) != DS_OK) {
        DS_CHECK(0, "[trie_empty_prefix] song_list_init 失败，检查已跳过");
        trie_destroy(trie);
        return;
    }

    make_song(&sentinel, 99, "Sentinel");
    DS_CHECK_EQ_INT(song_list_push(&out, &sentinel), DS_OK,
                    "[trie_empty_prefix] 准备哨兵记录应成功");

    DS_CHECK_EQ_INT(trie_prefix_search(trie, "", &out), DS_ERR_INVALID_ARG,
                    "[trie_empty_prefix] 空前缀应返回 DS_ERR_INVALID_ARG");
    DS_CHECK_EQ_INT(out.count, 1,
                    "[trie_empty_prefix] 空前缀不应改动 out->count");
    DS_CHECK(list_has_song(&out, &sentinel),
             "[trie_empty_prefix] 空前缀不应破坏 out 原有内容");

    song_list_free(&out);
    trie_destroy(trie);
}

/* ------------------------------------------------------------------ */
/* trie_duplicate_key：同一 key 挂多个不同 Song *，全部返回。            */
/* 另按 trie.c 框架注释的约定检查「同一 Song * 重复插入保持幂等」。       */
/* ------------------------------------------------------------------ */
static void test_duplicate_key(void)
{
    Trie *trie = must_create_trie("[trie_duplicate_key] trie_create 应返回非空");
    Song song_a;
    Song song_b;
    Song song_c;
    SongList out;

    if (trie == NULL) {
        return;
    }
    make_song(&song_a, 1, "Same");
    make_song(&song_b, 2, "Same");
    make_song(&song_c, 3, "Same");

    DS_CHECK_EQ_INT(trie_insert(trie, "Same", &song_a), DS_OK,
                    "[trie_duplicate_key] 插入第 1 首应返回 DS_OK");
    DS_CHECK_EQ_INT(trie_insert(trie, "Same", &song_b), DS_OK,
                    "[trie_duplicate_key] 插入第 2 首应返回 DS_OK");
    DS_CHECK_EQ_INT(trie_insert(trie, "Same", &song_c), DS_OK,
                    "[trie_duplicate_key] 插入第 3 首应返回 DS_OK");
    DS_CHECK_EQ_INT(trie_insert(trie, "Same", &song_a), DS_OK,
                    "[trie_duplicate_key] 同一指针重复插入应幂等返回 DS_OK");

    if (song_list_init(&out) != DS_OK) {
        DS_CHECK(0, "[trie_duplicate_key] song_list_init 失败，检查已跳过");
        trie_destroy(trie);
        return;
    }

    DS_CHECK_EQ_INT(trie_prefix_search(trie, "Same", &out), DS_OK,
                    "[trie_duplicate_key] 查询应返回 DS_OK");
    DS_CHECK_EQ_INT(out.count, 3,
                    "[trie_duplicate_key] 3 个不同 Song * 应全部返回");
    DS_CHECK(list_has_song(&out, &song_a),
             "[trie_duplicate_key] 结果应包含 song_a");
    DS_CHECK(list_has_song(&out, &song_b),
             "[trie_duplicate_key] 结果应包含 song_b");
    DS_CHECK(list_has_song(&out, &song_c),
             "[trie_duplicate_key] 结果应包含 song_c");

    song_list_free(&out);
    trie_destroy(trie);
}

/* ------------------------------------------------------------------ */
/* trie_destroy_no_leak：插入若干后销毁，再对 NULL 重复销毁。            */
/* 说明：trie_destroy 按值接收句柄并 free(trie)，无法置空调用方指针，      */
/*       对同一已释放句柄二次调用属于重复释放（未定义行为），不是本用例    */
/*       要测的内容；「重复销毁」按接口约定验证 trie_destroy(NULL) 安全性。 */
/* ------------------------------------------------------------------ */
static void test_destroy_no_leak(void)
{
    Trie *trie = must_create_trie("[trie_destroy_no_leak] trie_create 应返回非空");
    Song songs[5];
    int i;

    if (trie == NULL) {
        return;
    }
    for (i = 0; i < 5; ++i) {
        make_song(&songs[i], i + 1, "DestroyKey");
        trie_insert(trie, "DestroyKey", &songs[i]);
    }
    DS_CHECK(trie_node_count(trie) > 1,
             "[trie_destroy_no_leak] 插入后节点数应大于 1");

    trie_destroy(trie);
    DS_CHECK(1, "[trie_destroy_no_leak] trie_destroy 正常返回，未崩溃");

    trie_destroy(NULL);
    DS_CHECK(1, "[trie_destroy_no_leak] trie_destroy(NULL) 安全返回");
}

/* ------------------------------------------------------------------ */
/* trie_bulk_1k / trie_bulk_10k：批量插入后前缀结果条数与线性基线一致。   */
/* ------------------------------------------------------------------ */
static void test_bulk(int count, const char *label)
{
    Trie *trie;
    SongList out;
    Song *songs;
    const char *prefix = "Bulk0";
    size_t prefix_len = strlen(prefix);
    int insert_fail = 0;
    int expected = 0;
    int wrong_result = 0;
    int i;

    songs = (Song *)malloc((size_t)count * sizeof(Song));
    if (songs == NULL) {
        DS_CHECK(0, label);
        DS_CHECK(0, "批量造数 malloc 失败，检查已跳过");
        return;
    }

    trie = must_create_trie(label);
    if (trie == NULL) {
        free(songs);
        return;
    }

    for (i = 0; i < count; ++i) {
        memset(&songs[i], 0, sizeof(songs[i]));
        songs[i].id = i + 1;
        snprintf(songs[i].title, SONG_TITLE_MAX, "Bulk%04d", i);
        strcpy(songs[i].artist, "BulkArtist");
        songs[i].release_date = 20200101;
        songs[i].duration_sec = 200;

        if (trie_insert(trie, songs[i].title, &songs[i]) != DS_OK) {
            insert_fail++;
        }
    }
    DS_CHECK_EQ_INT(insert_fail, 0, "批量插入应全部返回 DS_OK");

    /* 线性基线：不建索引，逐条 strncmp。 */
    for (i = 0; i < count; ++i) {
        if (strncmp(songs[i].title, prefix, prefix_len) == 0) {
            expected++;
        }
    }

    if (song_list_init(&out) != DS_OK) {
        DS_CHECK(0, "批量用例 song_list_init 失败，检查已跳过");
        trie_destroy(trie);
        free(songs);
        return;
    }

    DS_CHECK_EQ_INT(trie_prefix_search(trie, prefix, &out), DS_OK,
                    "批量前缀查询应返回 DS_OK");
    DS_CHECK_EQ_INT(out.count, expected,
                    "前缀结果条数应与线性基线一致");

    /* 逐条核对：返回的借用指针确实指向本次插入、且 title 真以 prefix 开头。 */
    for (i = 0; i < out.count; ++i) {
        Song *hit = out.items[i];
        if (hit == NULL || hit->id < 1 || hit->id > count
            || strncmp(hit->title, prefix, prefix_len) != 0) {
            wrong_result++;
        }
    }
    DS_CHECK_EQ_INT(wrong_result, 0, "前缀结果应全部为有效命中");
    DS_CHECK(trie_node_count(trie) > 1, "批量插入后节点数应大于 1");

    song_list_free(&out);
    trie_destroy(trie);
    free(songs);
}

/* ------------------------------------------------------------------ */
/* trie_null_args：五个函数的 NULL 与空串分支。                          */
/* ------------------------------------------------------------------ */
static void test_null_args(void)
{
    Trie *trie = must_create_trie("[trie_null_args] trie_create 应返回非空");
    Song song;
    SongList out;

    make_song(&song, 1, "NullArgs");
    memset(&out, 0, sizeof(out));

    DS_CHECK_EQ_INT(trie_insert(NULL, "k", &song), DS_ERR_NULL,
                    "[trie_null_args] trie 为 NULL 应返回 DS_ERR_NULL");
    DS_CHECK_EQ_INT(trie_prefix_search(NULL, "k", &out), DS_ERR_NULL,
                    "[trie_null_args] 查询时 trie 为 NULL 应返回 DS_ERR_NULL");
    DS_CHECK_EQ_INT(trie_node_count(NULL), 0,
                    "[trie_null_args] trie_node_count(NULL) 应返回 0");

    trie_destroy(NULL);
    DS_CHECK(1, "[trie_null_args] trie_destroy(NULL) 安全返回");

    if (trie == NULL) {
        return;
    }

    DS_CHECK_EQ_INT(trie_insert(trie, NULL, &song), DS_ERR_NULL,
                    "[trie_null_args] key 为 NULL 应返回 DS_ERR_NULL");
    DS_CHECK_EQ_INT(trie_insert(trie, "k", NULL), DS_ERR_NULL,
                    "[trie_null_args] song 为 NULL 应返回 DS_ERR_NULL");
    DS_CHECK_EQ_INT(trie_insert(trie, "", &song), DS_ERR_INVALID_ARG,
                    "[trie_null_args] key 为空串应返回 DS_ERR_INVALID_ARG");

    DS_CHECK_EQ_INT(trie_prefix_search(trie, NULL, &out), DS_ERR_NULL,
                    "[trie_null_args] prefix 为 NULL 应返回 DS_ERR_NULL");
    DS_CHECK_EQ_INT(trie_prefix_search(trie, "k", NULL), DS_ERR_NULL,
                    "[trie_null_args] out 为 NULL 应返回 DS_ERR_NULL");
    DS_CHECK_EQ_INT(trie_prefix_search(trie, "", &out), DS_ERR_INVALID_ARG,
                    "[trie_null_args] prefix 为空串应返回 DS_ERR_INVALID_ARG");

    trie_destroy(trie);
}

/* ------------------------------------------------------------------ */
/* trie_out_append：out 已有内容时只追加，不清空。                        */
/* ------------------------------------------------------------------ */
static void test_out_append(void)
{
    Trie *trie = must_create_trie("[trie_out_append] trie_create 应返回非空");
    Song sentinel;
    Song hit_song;
    SongList out;

    if (trie == NULL) {
        return;
    }
    make_song(&sentinel, 99, "Sentinel");
    make_song(&hit_song, 1, "Append Me");
    trie_insert(trie, "Append Me", &hit_song);

    if (song_list_init(&out) != DS_OK) {
        DS_CHECK(0, "[trie_out_append] song_list_init 失败，检查已跳过");
        trie_destroy(trie);
        return;
    }

    song_list_push(&out, &sentinel);
    DS_CHECK_EQ_INT(out.count, 1, "[trie_out_append] 准备哨兵记录应成功");

    DS_CHECK_EQ_INT(trie_prefix_search(trie, "App", &out), DS_OK,
                    "[trie_out_append] 查询应返回 DS_OK");
    DS_CHECK_EQ_INT(out.count, 2,
                    "[trie_out_append] 结果应在原有 1 条基础上追加");
    DS_CHECK(out.items[0] == &sentinel,
             "[trie_out_append] 原有记录应保留在第 1 位");
    DS_CHECK(list_has_song(&out, &hit_song),
             "[trie_out_append] 新命中应追加到 out");

    song_list_free(&out);
    trie_destroy(trie);
}

int main(void)
{
    test_empty_search();
    test_insert_and_exact_prefix();
    test_full_key_prefix();
    test_long_prefix();
    test_no_match();
    test_empty_prefix();
    test_duplicate_key();
    test_destroy_no_leak();
    test_bulk(1000, "[trie_bulk_1k] trie_create 应返回非空");
    test_bulk(10000, "[trie_bulk_10k] trie_create 应返回非空");
    test_null_args();
    test_out_append();

    DS_TEST_SUMMARY("test_trie");
}
