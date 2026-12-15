/*
 * 文件：tests/test_common.c
 * 对应模块：src/common.c（错误码文字 + SongList 动态数组）
 *
 * 这些用例失败时，先去看 src/common.c 里的 song_list_init / song_list_push /
 * song_list_clear / song_list_free 是不是还停留在占位实现。
 */
#include <string.h>

#include "test_util.h"
#include "common.h"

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
    SongList list;
    Song song_a;
    Song song_b;
    DsStatus status;

    make_song(&song_a, 1, "Song_A");
    make_song(&song_b, 2, "Song_B");

    /* 1. 错误码翻译：DS_OK 必须翻成「成功」。 */
    DS_CHECK_STR_EQ(ds_status_message(DS_OK), "成功", "ds_status_message(DS_OK) 应为「成功」");

    /* 2. 空指针保护：传 NULL 必须返回 DS_ERR_NULL。 */
    DS_CHECK_EQ_INT(song_list_init(NULL), DS_ERR_NULL, "song_list_init(NULL) 应返回 DS_ERR_NULL");

    /*
     * 3. 正常流程：先初始化，再 push 两首，再看 count。
     *    初始化失败就跳过依赖它的检查，但记一条 FAIL，方便看出卡在哪一步。
     */
    memset(&list, 0, sizeof(list));
    status = song_list_init(&list);
    DS_CHECK_EQ_INT(status, DS_OK, "song_list_init 正常调用应返回 DS_OK");

    if (status == DS_OK) {
        DS_CHECK_EQ_INT(list.count, 0, "初始化后 count 应为 0");
        DS_CHECK(list.items != NULL, "初始化后 items 不应为空");

        DS_CHECK_EQ_INT(song_list_push(&list, &song_a), DS_OK, "push 第 1 首应返回 DS_OK");
        DS_CHECK_EQ_INT(list.count, 1, "push 1 首后 count 应为 1");

        DS_CHECK_EQ_INT(song_list_push(&list, &song_b), DS_OK, "push 第 2 首应返回 DS_OK");
        DS_CHECK_EQ_INT(list.count, 2, "push 2 首后 count 应为 2");

        song_list_clear(&list);
        DS_CHECK_EQ_INT(list.count, 0, "clear 之后 count 应回到 0");

        song_list_free(&list);
        DS_CHECK(list.items == NULL, "free 之后 items 应被置空");
        DS_CHECK_EQ_INT(list.capacity, 0, "free 之后 capacity 应为 0");
    } else {
        DS_CHECK(0, "song_list_init 失败，push/clear/free 相关检查已跳过");
    }

    DS_TEST_SUMMARY("test_common");
}
