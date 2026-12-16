/*
 * 文件：tests/test_hash.c
 * 对应模块：src/hash_table.c（链地址法哈希表，键为 song->id）
 * 标注：【AI 可辅助】用例初稿，本人逐行复核、编译并跑通后入库。
 * 依据：docs/members/M2-哈希表.md 第 8.3 节必测用例、docs/02 第 6.1 节接口语义。
 *
 * 当前 src/hash_table.c 仍是占位实现，测试全红属预期；
 * 本人补完手写实现后，本文件应全部 [PASS] 且退出码为 0。
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "test_util.h"
#include "common.h"
#include "hash_table.h"

#define HASH_BULK_COUNT 10000
#define HASH_EXPAND_COUNT 2000

/* 造一首字段完整的歌；serial 只用于让不同用例的数据可区分。 */
static void make_song(Song *song, int id, int serial)
{
    memset(song, 0, sizeof(*song));
    song->id = id;
    snprintf(song->title, sizeof(song->title), "Song_%d", id);
    snprintf(song->artist, sizeof(song->artist), "Artist_%03d", serial % 1000);
    song->release_date = 20200101;
    song->duration_sec = 100 + (serial % 1000);
}

/* hash_empty_find：空表查找返回 NULL，规模为 0，空表删除返回 DS_ERR_NOT_FOUND。 */
static void test_hash_empty_find(void)
{
    HashTable *table = hash_create(8);

    DS_CHECK(table != NULL, "[hash_empty_find] 建表应返回非空句柄");
    if (table == NULL) {
        return;
    }

    DS_CHECK(hash_find(table, 1) == NULL, "[hash_empty_find] 空表查找任意编号应返回 NULL");
    DS_CHECK_EQ_INT(hash_size(table), 0, "[hash_empty_find] 空表规模应为 0");
    DS_CHECK_EQ_INT(hash_remove(table, 1), DS_ERR_NOT_FOUND,
                    "[hash_empty_find] 空表删除应返回 DS_ERR_NOT_FOUND");
    hash_destroy(table);
    DS_CHECK(1, "[hash_empty_find] 销毁空表正常返回");
}

/* hash_insert_and_find：插入后按编号取回同一指针，规模随插入递增。 */
static void test_hash_insert_and_find(void)
{
    Song song_a;
    Song song_b;
    HashTable *table = hash_create(8);

    make_song(&song_a, 100, 1);
    make_song(&song_b, 200, 2);

    DS_CHECK(table != NULL, "[hash_insert_and_find] 建表应成功");
    if (table == NULL) {
        return;
    }

    DS_CHECK_EQ_INT(hash_insert(table, &song_a), DS_OK,
                    "[hash_insert_and_find] 插入编号 100 应返回 DS_OK");
    DS_CHECK_EQ_INT(hash_insert(table, &song_b), DS_OK,
                    "[hash_insert_and_find] 插入编号 200 应返回 DS_OK");
    DS_CHECK_EQ_INT(hash_size(table), 2, "[hash_insert_and_find] 插入两首后规模应为 2");
    DS_CHECK(hash_find(table, 100) == &song_a,
             "[hash_insert_and_find] 编号 100 应命中同一 Song 指针");
    DS_CHECK(hash_find(table, 200) == &song_b,
             "[hash_insert_and_find] 编号 200 应命中同一 Song 指针");

    hash_destroy(table);
}

/* hash_insert_duplicate：重复编号被拒绝，原记录的指针和内容都不变。 */
static void test_hash_insert_duplicate(void)
{
    Song original;
    Song duplicate;
    Song *found;
    HashTable *table = hash_create(8);

    make_song(&original, 300, 1);
    make_song(&duplicate, 300, 2); /* 同编号、不同内容 */

    DS_CHECK(table != NULL, "[hash_insert_duplicate] 建表应成功");
    if (table == NULL) {
        return;
    }

    DS_CHECK_EQ_INT(hash_insert(table, &original), DS_OK,
                    "[hash_insert_duplicate] 首次插入应成功");
    DS_CHECK_EQ_INT(hash_insert(table, &duplicate), DS_ERR_DUPLICATE,
                    "[hash_insert_duplicate] 同编号再次插入应返回 DS_ERR_DUPLICATE");
    DS_CHECK_EQ_INT(hash_size(table), 1,
                    "[hash_insert_duplicate] 重复插入被拒后规模仍为 1");

    found = hash_find(table, 300);
    DS_CHECK(found == &original,
             "[hash_insert_duplicate] 重复插入后仍应命中原记录指针");
    if (found != NULL) {
        DS_CHECK_STR_EQ(found->title, original.title,
                        "[hash_insert_duplicate] 原记录内容不应被覆盖");
    } else {
        DS_CHECK(0, "[hash_insert_duplicate] 原记录不应丢失");
    }

    hash_destroy(table);
}

/* hash_find_hit_miss：已插入编号全部命中，未插入、零和负数均返回 NULL。 */
static void test_hash_find_hit_miss(void)
{
    Song songs[3];
    HashTable *table = hash_create(8);
    int i;

    for (i = 0; i < 3; ++i) {
        make_song(&songs[i], 11 + i, i);
    }

    DS_CHECK(table != NULL, "[hash_find_hit_miss] 建表应成功");
    if (table == NULL) {
        return;
    }

    for (i = 0; i < 3; ++i) {
        DS_CHECK_EQ_INT(hash_insert(table, &songs[i]), DS_OK,
                        "[hash_find_hit_miss] 准备数据应插入成功");
        DS_CHECK(hash_find(table, songs[i].id) == &songs[i],
                 "[hash_find_hit_miss] 已插入编号应命中");
    }
    DS_CHECK(hash_find(table, 999999) == NULL,
             "[hash_find_hit_miss] 未插入编号应返回 NULL");
    DS_CHECK(hash_find(table, 0) == NULL,
             "[hash_find_hit_miss] 编号 0 应返回 NULL");
    DS_CHECK(hash_find(table, -1) == NULL,
             "[hash_find_hit_miss] 负数编号应返回 NULL");

    hash_destroy(table);
}

/*
 * 删除位置用例：按接口约定新节点挂在桶链表头部。
 * initial_capacity 取 1，插入三条时容量会按 0.75 阈值依次扩到 3、7；
 * 编号 1、32、78 的混合哈希值对 3 和 7 取模均相同，因此始终同桶。
 * 依次插入后桶内顺序为 78 -> 32 -> 1。
 */
static void check_remove_position(int removed_id, const int *remaining_ids,
                                  const char *label)
{
    const int ids[3] = {1, 32, 78};
    Song songs[3];
    HashTable *table;
    int i;

    printf("---- %s ----\n", label);

    for (i = 0; i < 3; ++i) {
        make_song(&songs[i], ids[i], i);
    }
    table = hash_create(1);

    DS_CHECK(table != NULL, "删除位置用例：建表应成功");
    if (table == NULL) {
        return;
    }

    for (i = 0; i < 3; ++i) {
        DS_CHECK_EQ_INT(hash_insert(table, &songs[i]), DS_OK,
                        "删除位置用例：准备数据应插入成功");
    }
    DS_CHECK_EQ_INT(hash_size(table), 3, "删除位置用例：删除前规模应为 3");

    DS_CHECK_EQ_INT(hash_remove(table, removed_id), DS_OK,
                    "删除位置用例：删除目标编号应返回 DS_OK");
    DS_CHECK(hash_find(table, removed_id) == NULL,
             "删除位置用例：删除后目标编号应查不到");
    for (i = 0; i < 2; ++i) {
        DS_CHECK(hash_find(table, remaining_ids[i]) != NULL,
                 "删除位置用例：同桶其余节点仍应可查");
    }
    DS_CHECK_EQ_INT(hash_size(table), 2, "删除位置用例：删除后规模应为 2");

    hash_destroy(table);
}

/* hash_remove_head：删除桶内首节点，后两个节点仍可查。 */
static void test_hash_remove_head(void)
{
    int remaining[2];
    remaining[0] = 32;
    remaining[1] = 1;
    check_remove_position(78, remaining, "hash_remove_head");
}

/* hash_remove_middle：删除桶内中间节点，前后节点仍可查。 */
static void test_hash_remove_middle(void)
{
    int remaining[2];
    remaining[0] = 78;
    remaining[1] = 1;
    check_remove_position(32, remaining, "hash_remove_middle");
}

/* hash_remove_tail：删除桶内尾节点，前驱链不应残留野指针。 */
static void test_hash_remove_tail(void)
{
    int remaining[2];
    remaining[0] = 78;
    remaining[1] = 32;
    check_remove_position(1, remaining, "hash_remove_tail");
}

/* hash_remove_missing：删除不存在的编号返回 DS_ERR_NOT_FOUND，规模不变。 */
static void test_hash_remove_missing(void)
{
    Song song;
    HashTable *table = hash_create(8);

    make_song(&song, 700, 1);

    DS_CHECK(table != NULL, "[hash_remove_missing] 建表应成功");
    if (table == NULL) {
        return;
    }

    DS_CHECK_EQ_INT(hash_insert(table, &song), DS_OK,
                    "[hash_remove_missing] 准备数据应插入成功");
    DS_CHECK_EQ_INT(hash_remove(table, 999999), DS_ERR_NOT_FOUND,
                    "[hash_remove_missing] 删除不存在编号应返回 DS_ERR_NOT_FOUND");
    DS_CHECK_EQ_INT(hash_size(table), 1,
                    "[hash_remove_missing] 删除失败后规模应保持不变");
    DS_CHECK(hash_find(table, 700) == &song,
             "[hash_remove_missing] 原记录仍应可查");

    hash_destroy(table);
}

/*
 * 批量插入与全量查找共用实现：
 * - HASH_EXPAND_COUNT 用较小初始容量，覆盖多次扩容后的全量可见性；
 * - HASH_BULK_COUNT 覆盖 1 万条连续插入与逐条查找。
 * 不逐条打印断言，避免上万行输出；只汇总失败条数。
 */
static void check_bulk_insert_find(int count, int initial_capacity,
                                   const char *label)
{
    Song *songs;
    HashTable *table;
    int i;
    int inserted = 0;
    int found = 0;

    printf("---- %s ----\n", label);

    songs = calloc((size_t)count, sizeof(*songs));
    DS_CHECK(songs != NULL, "批量用例：歌曲数组分配应成功");
    if (songs == NULL) {
        return;
    }

    table = hash_create(initial_capacity);
    DS_CHECK(table != NULL, "批量用例：建表应成功");
    if (table == NULL) {
        free(songs);
        return;
    }

    for (i = 0; i < count; ++i) {
        make_song(&songs[i], i + 1, i);
        if (hash_insert(table, &songs[i]) != DS_OK) {
            break;
        }
        ++inserted;
    }
    DS_CHECK_EQ_INT(inserted, count, "批量用例：全部记录应插入成功");
    DS_CHECK_EQ_INT(hash_size(table), inserted,
                    "批量用例：规模应与插入条数一致");

    for (i = 0; i < inserted; ++i) {
        if (hash_find(table, i + 1) == &songs[i]) {
            ++found;
        }
    }
    DS_CHECK_EQ_INT(found, inserted, "批量用例：全部记录应逐条命中");
    DS_CHECK(hash_find(table, count + 1) == NULL,
             "批量用例：未插入的编号应返回 NULL");

    hash_destroy(table);
    free(songs);
}

/* hash_expand_still_find：反复触发扩容后，原有记录仍全部可查。 */
static void test_hash_expand_still_find(void)
{
    check_bulk_insert_find(HASH_EXPAND_COUNT, 4, "hash_expand_still_find");
}

/* hash_bulk_10k：1 万条连续插入后逐条查找，全部命中且无漏查。 */
static void test_hash_bulk_10k(void)
{
    check_bulk_insert_find(HASH_BULK_COUNT, 8, "hash_bulk_10k");
}

/* hash_destroy_no_leak：销毁后把句柄置 NULL 再销毁，重复释放保护生效。 */
static void test_hash_destroy_no_leak(void)
{
    Song songs[5];
    HashTable *table = hash_create(8);
    int i;

    for (i = 0; i < 5; ++i) {
        make_song(&songs[i], 800 + i, i);
    }

    DS_CHECK(table != NULL, "[hash_destroy_no_leak] 建表应成功");
    if (table == NULL) {
        return;
    }

    for (i = 0; i < 5; ++i) {
        DS_CHECK_EQ_INT(hash_insert(table, &songs[i]), DS_OK,
                        "[hash_destroy_no_leak] 准备数据应插入成功");
    }

    hash_destroy(table);
    table = NULL; /* 已释放的指针不可再次传入；只能对 NULL 重复调用 */
    hash_destroy(table);
    DS_CHECK(1, "[hash_destroy_no_leak] 销毁后置 NULL 再销毁应安全返回");
}

/* hash_null_args：六个公开函数的 NULL 入参按接口约定返回。 */
static void test_hash_null_args(void)
{
    Song song;
    HashTable *table = hash_create(8);

    make_song(&song, 42, 1);

    DS_CHECK_EQ_INT(hash_insert(NULL, &song), DS_ERR_NULL,
                    "[hash_null_args] hash_insert(NULL, song) 应返回 DS_ERR_NULL");
    DS_CHECK(hash_find(NULL, 42) == NULL,
             "[hash_null_args] hash_find(NULL, id) 应返回 NULL");
    DS_CHECK_EQ_INT(hash_remove(NULL, 42), DS_ERR_NULL,
                    "[hash_null_args] hash_remove(NULL, id) 应返回 DS_ERR_NULL");
    DS_CHECK_EQ_INT(hash_size(NULL), 0,
                    "[hash_null_args] hash_size(NULL) 应返回 0");
    hash_destroy(NULL);
    DS_CHECK(1, "[hash_destroy_no_leak] hash_destroy(NULL) 应安全返回");

    DS_CHECK(table != NULL, "[hash_null_args] 建表应成功");
    if (table == NULL) {
        return;
    }

    DS_CHECK_EQ_INT(hash_insert(table, NULL), DS_ERR_NULL,
                    "[hash_null_args] song 为 NULL 应返回 DS_ERR_NULL");
    DS_CHECK(hash_find(table, 0) == NULL,
             "[hash_null_args] 编号 0 应返回 NULL");
    DS_CHECK(hash_find(table, -1) == NULL,
             "[hash_null_args] 负数编号应返回 NULL");
    DS_CHECK_EQ_INT(hash_remove(table, 0), DS_ERR_INVALID_ARG,
                    "[hash_null_args] 删除编号 0 应返回 DS_ERR_INVALID_ARG");
    DS_CHECK_EQ_INT(hash_remove(table, -1), DS_ERR_INVALID_ARG,
                    "[hash_null_args] 删除负数编号应返回 DS_ERR_INVALID_ARG");
    DS_CHECK_EQ_INT(hash_size(table), 0,
                    "[hash_null_args] 异常调用后规模仍为 0");

    hash_destroy(table);
}

/* 编号非正属于非法参数，与空指针分开覆盖（M2 任务书 7.2）。 */
static void test_hash_invalid_id(void)
{
    Song song;
    HashTable *table = hash_create(8);

    make_song(&song, 900, 1);

    DS_CHECK(table != NULL, "[hash_invalid_id] 建表应成功");
    if (table == NULL) {
        return;
    }

    song.id = 0;
    DS_CHECK_EQ_INT(hash_insert(table, &song), DS_ERR_INVALID_ARG,
                    "[hash_invalid_id] 编号 0 应返回 DS_ERR_INVALID_ARG");
    song.id = -7;
    DS_CHECK_EQ_INT(hash_insert(table, &song), DS_ERR_INVALID_ARG,
                    "[hash_invalid_id] 负数编号应返回 DS_ERR_INVALID_ARG");
    DS_CHECK_EQ_INT(hash_size(table), 0,
                    "[hash_invalid_id] 非法插入不应改变规模");
    DS_CHECK(hash_find(table, 0) == NULL,
             "[hash_invalid_id] 非法编号不应被查到");

    hash_destroy(table);
}

int main(void)
{
    test_hash_empty_find();
    test_hash_insert_and_find();
    test_hash_insert_duplicate();
    test_hash_find_hit_miss();
    test_hash_remove_head();
    test_hash_remove_middle();
    test_hash_remove_tail();
    test_hash_remove_missing();
    test_hash_expand_still_find();
    test_hash_bulk_10k();
    test_hash_destroy_no_leak();
    test_hash_null_args();
    test_hash_invalid_id();

    DS_TEST_SUMMARY("test_hash");
}
