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
    SongList out;
    Song song_a;
    Song song_b;
    Song song_c;
    DsStatus status;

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
    }

    DS_TEST_SUMMARY("test_playlist");
}
