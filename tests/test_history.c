/*
 * 文件：tests/test_history.c
 * 对应模块：src/history.c（播放历史栈）
 *
 * 这些用例失败时，先去看 src/history.c 里的 history_create / history_push /
 * history_pop / history_peek / history_is_empty / history_size
 * 是不是还停留在占位实现。
 */
#include <string.h>

#include "test_util.h"
#include "common.h"
#include "history.h"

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
    History *history;
    Song song_a;
    Song song_b;
    Song *popped = NULL;

    make_song(&song_a, 1, "Song_A");
    make_song(&song_b, 2, "Song_B");

    /* 1. 建栈。 */
    history = history_create();
    DS_CHECK(history != NULL, "history_create 应返回非空");

    if (history == NULL) {
        DS_CHECK(0, "history_create 失败，push/pop 相关检查已跳过");
    } else {
        DS_CHECK(history_is_empty(history), "新建的空历史栈 is_empty 应为真");
        DS_CHECK_EQ_INT(history_size(history), 0, "新建的空历史栈 size 应为 0");
        DS_CHECK(history_peek(history) == NULL, "空历史栈 peek 应返回 NULL");

        /* 2. 压入 2 首，栈顶应是最新压入的 Song_B。 */
        DS_CHECK_EQ_INT(history_push(history, &song_a), DS_OK, "压入 Song_A 应返回 DS_OK");
        DS_CHECK_EQ_INT(history_push(history, &song_b), DS_OK, "压入 Song_B 应返回 DS_OK");
        DS_CHECK_EQ_INT(history_size(history), 2, "压入 2 首后 size 应为 2");
        DS_CHECK(!history_is_empty(history), "有记录时 is_empty 应为假");
        DS_CHECK(history_peek(history) == &song_b, "peek 应返回最后压入的 Song_B");

        /* 3. pop 应弹出最后压入的那首，新栈顶回到 Song_A。 */
        DS_CHECK_EQ_INT(history_pop(history, &popped), DS_OK, "pop 应返回 DS_OK");
        DS_CHECK(popped == &song_b, "pop 出来的应是最后压入的 Song_B");
        DS_CHECK_EQ_INT(history_size(history), 1, "pop 一次后 size 应为 1");
        DS_CHECK(history_peek(history) == &song_a, "pop 之后栈顶应回到 Song_A");

        /* 4. 再 pop 一次，栈变空。 */
        popped = NULL;
        DS_CHECK_EQ_INT(history_pop(history, &popped), DS_OK, "第 2 次 pop 应返回 DS_OK");
        DS_CHECK(popped == &song_a, "第 2 次 pop 出来的应是 Song_A");
        DS_CHECK(history_is_empty(history), "全部弹出后 is_empty 应为真");
        DS_CHECK_EQ_INT(history_size(history), 0, "全部弹出后 size 应为 0");

        /* 5. 空栈 pop：返回 DS_ERR_EMPTY，且不改动 *out_song。 */
        popped = &song_a;
        DS_CHECK_EQ_INT(history_pop(history, &popped), DS_ERR_EMPTY,
                        "空栈 pop 应返回 DS_ERR_EMPTY");
        DS_CHECK(popped == &song_a, "空栈 pop 失败时不应改动输出指针");

        history_destroy(history);
        DS_CHECK(1, "history_destroy 正常返回，未崩溃");
    }

    DS_TEST_SUMMARY("test_history");
}
