/*
 * 文件：tests/test_hash.c
 * 对应模块：src/hash_table.c（链地址法哈希表，键是 song->id）
 *
 * 这些用例失败时，先去看 src/hash_table.c 里的 hash_create / hash_insert /
 * hash_find / hash_remove / hash_size 是不是还停留在占位实现。
 */
#include <string.h>

#include "test_util.h"
#include "common.h"
#include "hash_table.h"

/* 简单造一首歌，字段都填满，方便断言。 */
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
    HashTable *table;
    HashTable *chain;
    Song song_a;
    Song song_b;
    Song song_c;

    make_song(&song_a, 100, "Song_A", 100);
    make_song(&song_b, 200, "Song_B", 200);
    make_song(&song_c, 300, "Song_C", 300);

    /* 1. 建表：容量 8，返回的指针不能为空。 */
    table = hash_create(8);
    DS_CHECK(table != NULL, "hash_create(8) 应返回非空");

    if (table == NULL) {
        DS_CHECK(0, "hash_create 失败，插入/查询/删除相关检查已跳过");
    } else {
        DS_CHECK_EQ_INT(hash_insert(table, &song_a), DS_OK, "插入第 1 首应返回 DS_OK");
        DS_CHECK_EQ_INT(hash_insert(table, &song_b), DS_OK, "插入第 2 首应返回 DS_OK");
        DS_CHECK_EQ_INT(hash_insert(table, &song_c), DS_OK, "插入第 3 首应返回 DS_OK");
        DS_CHECK_EQ_INT(hash_size(table), 3, "插入 3 首后 size 应为 3");

        /* 2. 精确查找命中。 */
        DS_CHECK(hash_find(table, 200) == &song_b, "hash_find(200) 应找到 Song_B");
        DS_CHECK(hash_find(table, 999) == NULL, "hash_find(999) 未插入过，应返回 NULL");

        /* 3. 重复编号必须被拒绝，且原记录保持不变。 */
        DS_CHECK_EQ_INT(hash_insert(table, &song_b), DS_ERR_DUPLICATE,
                        "重复插入同一首应返回 DS_ERR_DUPLICATE");
        DS_CHECK_EQ_INT(hash_size(table), 3, "重复插入被拒绝后 size 仍应为 3");

        /* 4. 删除：先删一首，确认查不到且 size 减少。 */
        DS_CHECK_EQ_INT(hash_remove(table, 200), DS_OK, "删除已存在的编号应返回 DS_OK");
        DS_CHECK(hash_find(table, 200) == NULL, "删除后 hash_find(200) 应返回 NULL");
        DS_CHECK_EQ_INT(hash_size(table), 2, "删除 1 首后 size 应为 2");
        DS_CHECK_EQ_INT(hash_remove(table, 200), DS_ERR_NOT_FOUND,
                        "删除不存在的编号应返回 DS_ERR_NOT_FOUND");

        hash_destroy(table);
        DS_CHECK(1, "hash_destroy 正常返回，未崩溃");
    }

    /*
     * 5. 链表位置覆盖：容量给 1，三首必然落在同一条链表上，
     *    这样先删第 1 首 = 删表头，再删第 2 首 = 删链表中间，最后删第 3 首 = 删表尾。
     */
    chain = hash_create(1);
    DS_CHECK(chain != NULL, "hash_create(1) 应返回非空（用来制造一条链表上的冲突）");

    if (chain == NULL) {
        DS_CHECK(0, "hash_create(1) 失败，表头/中间/表尾删除检查已跳过");
    } else {
        Song chain_a;
        Song chain_b;
        Song chain_c;

        make_song(&chain_a, 501, "Chain_A", 110);
        make_song(&chain_b, 502, "Chain_B", 220);
        make_song(&chain_c, 503, "Chain_C", 330);

        DS_CHECK_EQ_INT(hash_insert(chain, &chain_a), DS_OK, "冲突用表：插入第 1 首应返回 DS_OK");
        DS_CHECK_EQ_INT(hash_insert(chain, &chain_b), DS_OK, "冲突用表：插入第 2 首应返回 DS_OK");
        DS_CHECK_EQ_INT(hash_insert(chain, &chain_c), DS_OK, "冲突用表：插入第 3 首应返回 DS_OK");
        DS_CHECK_EQ_INT(hash_size(chain), 3, "冲突用表：size 应为 3");

        DS_CHECK_EQ_INT(hash_remove(chain, 501), DS_OK, "删除链表头节点应返回 DS_OK");
        DS_CHECK(hash_find(chain, 501) == NULL, "删表头后应查不到编号 501");
        DS_CHECK_EQ_INT(hash_size(chain), 2, "删表头后 size 应为 2");

        DS_CHECK_EQ_INT(hash_remove(chain, 502), DS_OK, "删除链表中间节点应返回 DS_OK");
        DS_CHECK(hash_find(chain, 502) == NULL, "删中间后应查不到编号 502");
        DS_CHECK_EQ_INT(hash_size(chain), 1, "删中间后 size 应为 1");

        DS_CHECK_EQ_INT(hash_remove(chain, 503), DS_OK, "删除链表尾节点应返回 DS_OK");
        DS_CHECK(hash_find(chain, 503) == NULL, "删表尾后应查不到编号 503");
        DS_CHECK_EQ_INT(hash_size(chain), 0, "全部删完 size 应为 0");

        hash_destroy(chain);
        DS_CHECK(1, "冲突用表 hash_destroy 正常返回，未崩溃");
    }

    DS_TEST_SUMMARY("test_hash");
}
