/*
 * 文件：tests/test_playlist.c
 * 对应模块：src/playlist.c（双向链表播放列表）
 *
 * 这些用例失败时，先去看 src/playlist.c 里的 playlist_create /
 * playlist_push_back / playlist_insert_at / playlist_remove_by_id /
 * playlist_traverse / playlist_size / playlist_is_empty 是不是还停留在占位实现。
 */
#include <string.h>

#include "test_util.h"
#include "common.h"
#include "playlist.h"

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
    Playlist *playlist;
    Playlist *empty;
    Playlist *second;
    Playlist *third;
    SongList out;
    Song song_a;
    Song song_b;
    Song song_c;
    DsStatus status;
    int i;

    make_song(&song_a, 1, "Song_A");
    make_song(&song_b, 2, "Song_B");
    make_song(&song_c, 3, "Song_C");

    memset(&out, 0, sizeof(out));

    /* 1. 建表。 */
    playlist = playlist_create();
    DS_CHECK(playlist != NULL, "playlist_create 应返回非空");

    if (playlist == NULL) {
        DS_CHECK(0, "playlist_create 失败，增删查相关检查已跳过");
    } else {
        DS_CHECK(playlist_is_empty(playlist), "新建的空播放列表 is_empty 应为真");
        DS_CHECK_EQ_INT(playlist_size(playlist), 0, "新建的空播放列表 size 应为 0");

        /* 2. 尾插 2 首。 */
        DS_CHECK_EQ_INT(playlist_push_back(playlist, &song_a), DS_OK, "尾插 Song_A 应返回 DS_OK");
        DS_CHECK_EQ_INT(playlist_push_back(playlist, &song_b), DS_OK, "尾插 Song_B 应返回 DS_OK");
        DS_CHECK_EQ_INT(playlist_size(playlist), 2, "尾插 2 首后 size 应为 2");

        /* 3. 在位置 1 插入 Song_C，顺序变成 1 -> 3 -> 2。 */
        DS_CHECK_EQ_INT(playlist_insert_at(playlist, 1, &song_c), DS_OK,
                        "在 position=1 插入应返回 DS_OK");
        DS_CHECK_EQ_INT(playlist_size(playlist), 3, "插入 1 首后 size 应为 3");

        status = song_list_init(&out);
        DS_CHECK_EQ_INT(status, DS_OK, "song_list_init 应返回 DS_OK（遍历结果要用）");

        if (status == DS_OK) {
            DS_CHECK_EQ_INT(playlist_traverse(playlist, &out), DS_OK, "遍历应返回 DS_OK");
            DS_CHECK_EQ_INT(out.count, 3, "遍历结果应有 3 首");

            if (out.count == 3) {
                DS_CHECK(out.items[0] == &song_a, "遍历第 1 首应是 Song_A");
                DS_CHECK(out.items[1] == &song_c, "遍历第 2 首应是插入的 Song_C");
                DS_CHECK(out.items[2] == &song_b, "遍历第 3 首应是 Song_B");
            }
            song_list_free(&out);
        } else {
            DS_CHECK(0, "song_list_init 失败，遍历顺序检查已跳过");
        }

        /* 4. 按编号删除：只删第一个匹配的。 */
        DS_CHECK_EQ_INT(playlist_remove_by_id(playlist, 3), DS_OK, "删除编号 3 应返回 DS_OK");
        DS_CHECK_EQ_INT(playlist_size(playlist), 2, "删除后 size 应为 2");
        DS_CHECK_EQ_INT(playlist_remove_by_id(playlist, 3), DS_ERR_NOT_FOUND,
                        "编号 3 已删过，再删应返回 DS_ERR_NOT_FOUND");

        DS_CHECK_EQ_INT(playlist_remove_by_id(playlist, 1), DS_OK, "删除编号 1 应返回 DS_OK");
        DS_CHECK_EQ_INT(playlist_remove_by_id(playlist, 2), DS_OK, "删除编号 2 应返回 DS_OK");
        DS_CHECK(playlist_is_empty(playlist), "全部删完后 is_empty 应为真");
        DS_CHECK_EQ_INT(playlist_size(playlist), 0, "全部删完后 size 应为 0");

        playlist_destroy(playlist);
        DS_CHECK(1, "playlist_destroy 正常返回，未崩溃");
    }

    /* 5. 空列表删除：返回 DS_ERR_EMPTY。 */
    empty = playlist_create();
    DS_CHECK(empty != NULL, "playlist_create 应返回非空（空表删除用例）");

    if (empty == NULL) {
        DS_CHECK(0, "playlist_create 失败，空表删除检查已跳过");
    } else {
        DS_CHECK_EQ_INT(playlist_remove_by_id(empty, 1), DS_ERR_EMPTY,
                        "空列表删除应返回 DS_ERR_EMPTY");

        status = song_list_init(&out);
        if (status == DS_OK) {
            DS_CHECK_EQ_INT(playlist_traverse(empty, &out), DS_OK, "空列表遍历应返回 DS_OK");
            DS_CHECK_EQ_INT(out.count, 0, "空列表遍历结果应为空");
            song_list_free(&out);
        } else {
            DS_CHECK(0, "song_list_init 失败，空表遍历检查已跳过");
        }

        playlist_destroy(empty);
        /* 销毁之后再传一次空指针，应该安全返回而不是崩溃。 */
        playlist_destroy(NULL);
        DS_CHECK(1, "重复销毁与销毁空指针均未崩溃");
    }

    /* 6. 按位置插入的三种合法位置：头插、中间、末尾，以及两种非法位置。 */
    second = playlist_create();
    DS_CHECK(second != NULL, "playlist_create 应返回非空（位置插入用例）");

    if (second == NULL) {
        DS_CHECK(0, "playlist_create 失败，位置插入检查已跳过");
    } else {
        DS_CHECK_EQ_INT(playlist_push_back(second, &song_b), DS_OK,
                        "位置插入用例：先尾插 Song_B 应成功");

        /* 在 0 号位置插入，Song_A 应该成为新表头。 */
        DS_CHECK_EQ_INT(playlist_insert_at(second, 0, &song_a), DS_OK,
                        "position=0 头插应返回 DS_OK");
        /* position 等于 size 表示接在最后，等价于尾插。 */
        DS_CHECK_EQ_INT(playlist_insert_at(second, 2, &song_c), DS_OK,
                        "position 等于 size 的末尾插入应返回 DS_OK");
        DS_CHECK_EQ_INT(playlist_size(second), 3, "头插与末尾插入后 size 应为 3");

        status = song_list_init(&out);
        if (status == DS_OK) {
            DS_CHECK_EQ_INT(playlist_traverse(second, &out), DS_OK,
                            "位置插入用例：遍历应返回 DS_OK");
            DS_CHECK_EQ_INT(out.count, 3, "位置插入用例：遍历应有 3 首");
            if (out.count == 3) {
                DS_CHECK(out.items[0] == &song_a, "头插后第 1 首应是 Song_A");
                DS_CHECK(out.items[1] == &song_b, "第 2 首应仍是 Song_B");
                DS_CHECK(out.items[2] == &song_c, "末尾插入后第 3 首应是 Song_C");
            }
            song_list_free(&out);
        } else {
            DS_CHECK(0, "song_list_init 失败，位置插入顺序检查已跳过");
        }

        /* 非法位置：-1 和 size+1 都要被拒，且链表保持不变。 */
        DS_CHECK_EQ_INT(playlist_insert_at(second, -1, &song_a), DS_ERR_INVALID_ARG,
                        "position 为 -1 应返回 DS_ERR_INVALID_ARG");
        DS_CHECK_EQ_INT(playlist_insert_at(second, 4, &song_a), DS_ERR_INVALID_ARG,
                        "position 大于 size 应返回 DS_ERR_INVALID_ARG");
        DS_CHECK_EQ_INT(playlist_size(second), 3, "非法位置插入后 size 应保持 3");

        playlist_destroy(second);
    }

    /* 7. 同一首歌重复插入三次：允许重复，且删除时只删第一个匹配。 */
    third = playlist_create();
    DS_CHECK(third != NULL, "playlist_create 应返回非空（重复歌曲用例）");

    if (third == NULL) {
        DS_CHECK(0, "playlist_create 失败，重复歌曲检查已跳过");
    } else {
        for (i = 0; i < 3; i++) {
            DS_CHECK_EQ_INT(playlist_push_back(third, &song_a), DS_OK,
                            "重复歌曲用例：第 3 次之前的尾插都应成功");
        }
        DS_CHECK_EQ_INT(playlist_size(third), 3, "同一首歌插三次后 size 应为 3");

        status = song_list_init(&out);
        if (status == DS_OK) {
            DS_CHECK_EQ_INT(playlist_traverse(third, &out), DS_OK,
                            "重复歌曲用例：遍历应返回 DS_OK");
            DS_CHECK_EQ_INT(out.count, 3, "同一首歌应出现 3 次");
            if (out.count == 3) {
                DS_CHECK(out.items[0] == &song_a && out.items[1] == &song_a
                             && out.items[2] == &song_a,
                         "重复的三条应指向同一个 Song");
            }
            song_list_free(&out);
        } else {
            DS_CHECK(0, "song_list_init 失败，重复歌曲检查已跳过");
        }

        /* 删除一次只应该少一条，另外两条还在。 */
        DS_CHECK_EQ_INT(playlist_remove_by_id(third, 1), DS_OK, "删除编号 1 应返回 DS_OK");
        DS_CHECK_EQ_INT(playlist_size(third), 2, "重复歌曲删除一次后 size 应为 2");
        DS_CHECK_EQ_INT(playlist_remove_by_id(third, 1), DS_OK, "再删一次仍应返回 DS_OK");
        DS_CHECK_EQ_INT(playlist_remove_by_id(third, 1), DS_OK, "删最后一次仍应返回 DS_OK");
        DS_CHECK_EQ_INT(playlist_size(third), 0, "三条全部删完后 size 应为 0");
        DS_CHECK_EQ_INT(playlist_remove_by_id(third, 1), DS_ERR_EMPTY,
                        "删空之后再删应返回 DS_ERR_EMPTY");

        /* 删空之后还能继续用，不影响下一次插入。 */
        DS_CHECK_EQ_INT(playlist_push_back(third, &song_b), DS_OK, "删空后再次尾插应成功");
        DS_CHECK_EQ_INT(playlist_size(third), 1, "删空后再尾插 size 应为 1");

        playlist_destroy(third);
    }

    /* 8. 一千个节点的压力用例：尾插、遍历顺序、逐条删除。 */
    {
        static Song many[1000];
        Playlist *big = playlist_create();
        int ordered = 1;

        DS_CHECK(big != NULL, "playlist_create 应返回非空（千节点用例）");

        if (big == NULL) {
            DS_CHECK(0, "playlist_create 失败，千节点检查已跳过");
        } else {
            for (i = 0; i < 1000; i++) {
                make_song(&many[i], i + 1, "Bulk_Song");
            }
            for (i = 0; i < 1000; i++) {
                if (playlist_push_back(big, &many[i]) != DS_OK) {
                    break;
                }
            }
            DS_CHECK_EQ_INT(playlist_size(big), 1000, "千节点用例：尾插 1000 首后 size 应为 1000");

            status = song_list_init(&out);
            if (status == DS_OK) {
                DS_CHECK_EQ_INT(playlist_traverse(big, &out), DS_OK,
                                "千节点用例：遍历应返回 DS_OK");
                DS_CHECK_EQ_INT(out.count, 1000, "千节点用例：遍历应得到 1000 首");
                for (i = 0; i < out.count; i++) {
                    if (out.items[i] != &many[i]) {
                        ordered = 0;
                    }
                }
                DS_CHECK(ordered, "千节点用例：遍历顺序应与插入顺序完全一致");
                song_list_free(&out);
            } else {
                DS_CHECK(0, "song_list_init 失败，千节点遍历检查已跳过");
            }

            for (i = 0; i < 1000; i++) {
                if (playlist_remove_by_id(big, i + 1) != DS_OK) {
                    break;
                }
            }
            DS_CHECK(playlist_is_empty(big), "千节点用例：逐条删除后应为空");
            DS_CHECK_EQ_INT(playlist_size(big), 0, "千节点用例：删完后 size 应为 0");

            playlist_destroy(big);
        }
    }

    /* 9. 空句柄与空指针：四个写操作都要返回 DS_ERR_NULL，且不改动列表。 */
    DS_CHECK_EQ_INT(playlist_push_back(NULL, &song_a), DS_ERR_NULL,
                    "playlist_push_back 句柄为空应返回 DS_ERR_NULL");
    DS_CHECK_EQ_INT(playlist_insert_at(NULL, 0, &song_a), DS_ERR_NULL,
                    "playlist_insert_at 句柄为空应返回 DS_ERR_NULL");
    DS_CHECK_EQ_INT(playlist_remove_by_id(NULL, 1), DS_ERR_NULL,
                    "playlist_remove_by_id 句柄为空应返回 DS_ERR_NULL");
    DS_CHECK_EQ_INT(playlist_traverse(NULL, &out), DS_ERR_NULL,
                    "playlist_traverse 句柄为空应返回 DS_ERR_NULL");
    DS_CHECK_EQ_INT(playlist_size(NULL), 0, "playlist_size 传空指针应返回 0");
    DS_CHECK(playlist_is_empty(NULL), "playlist_is_empty 传空指针应返回真");

    {
        Playlist *guard = playlist_create();

        DS_CHECK(guard != NULL, "playlist_create 应返回非空（空指针参数用例）");

        if (guard == NULL) {
            DS_CHECK(0, "playlist_create 失败，空指针参数检查已跳过");
        } else {
            DS_CHECK_EQ_INT(playlist_push_back(guard, NULL), DS_ERR_NULL,
                            "playlist_push_back 歌曲为空应返回 DS_ERR_NULL");
            DS_CHECK_EQ_INT(playlist_insert_at(guard, 0, NULL), DS_ERR_NULL,
                            "playlist_insert_at 歌曲为空应返回 DS_ERR_NULL");
            DS_CHECK_EQ_INT(playlist_traverse(guard, NULL), DS_ERR_NULL,
                            "playlist_traverse 结果列表为空应返回 DS_ERR_NULL");
            DS_CHECK_EQ_INT(playlist_size(guard), 0, "空指针参数插入失败后 size 应仍为 0");
            playlist_destroy(guard);
        }
    }

    /* 10. 文档第九章指定的验收场景：依次插入 5、9、5，删除 5 后只剩 9、5。 */
    {
        Song song_5;
        Song song_9;
        Playlist *seq = playlist_create();

        make_song(&song_5, 5, "Song_005");
        make_song(&song_9, 9, "Song_009");
        DS_CHECK(seq != NULL, "playlist_create 应返回非空（5/9/5 验收场景）");

        if (seq == NULL) {
            DS_CHECK(0, "playlist_create 失败，5/9/5 场景检查已跳过");
        } else {
            DS_CHECK_EQ_INT(playlist_push_back(seq, &song_5), DS_OK, "5/9/5：插入 5 应成功");
            DS_CHECK_EQ_INT(playlist_push_back(seq, &song_9), DS_OK, "5/9/5：插入 9 应成功");
            DS_CHECK_EQ_INT(playlist_push_back(seq, &song_5), DS_OK, "5/9/5：再插入 5 应成功");
            DS_CHECK_EQ_INT(playlist_size(seq), 3, "5/9/5：三首插完后 size 应为 3");

            status = song_list_init(&out);
            if (status == DS_OK) {
                DS_CHECK_EQ_INT(playlist_traverse(seq, &out), DS_OK, "5/9/5：遍历应返回 DS_OK");
                DS_CHECK_EQ_INT(out.count, 3, "5/9/5：遍历应有 3 条");
                if (out.count == 3) {
                    DS_CHECK(out.items[0] == &song_5 && out.items[1] == &song_9
                                 && out.items[2] == &song_5,
                             "5/9/5：遍历顺序应为 5 -> 9 -> 5");
                }
                song_list_free(&out);
            } else {
                DS_CHECK(0, "song_list_init 失败，5/9/5 顺序检查已跳过");
            }

            DS_CHECK_EQ_INT(playlist_remove_by_id(seq, 5), DS_OK, "5/9/5：删除编号 5 应成功");
            DS_CHECK_EQ_INT(playlist_size(seq), 2, "5/9/5：删除后 size 应为 2");

            status = song_list_init(&out);
            if (status == DS_OK) {
                DS_CHECK_EQ_INT(playlist_traverse(seq, &out), DS_OK,
                                "5/9/5：删除后遍历应返回 DS_OK");
                DS_CHECK_EQ_INT(out.count, 2, "5/9/5：删除后应剩 2 条");
                if (out.count == 2) {
                    DS_CHECK(out.items[0] == &song_9, "5/9/5：删除后第 1 条应是编号 9");
                    DS_CHECK(out.items[1] == &song_5, "5/9/5：删除后第 2 条应是剩下的编号 5");
                }
                song_list_free(&out);
            } else {
                DS_CHECK(0, "song_list_init 失败，5/9/5 删除后顺序检查已跳过");
            }

            playlist_destroy(seq);
        }
    }

    DS_TEST_SUMMARY("test_playlist");
}
