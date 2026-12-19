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
        /* 销毁之后再传空指针，应当安全返回而不是崩溃。 */
        history_destroy(NULL);
        DS_CHECK(1, "销毁空指针不崩溃");
    }

    /* 6. 只有一首时回退：pop 之后栈为空，peek 返回 NULL。 */
    {
        History *single = history_create();

        DS_CHECK(single != NULL, "history_create 应返回非空（单曲回退用例）");

        if (single == NULL) {
            DS_CHECK(0, "history_create 失败，单曲回退检查已跳过");
        } else {
            Song *only = NULL;

            DS_CHECK_EQ_INT(history_push(single, &song_a), DS_OK, "单曲用例：压入应成功");
            DS_CHECK_EQ_INT(history_pop(single, &only), DS_OK, "单曲用例：回退应返回 DS_OK");
            DS_CHECK(only == &song_a, "单曲用例：弹出的应是那唯一一首");
            DS_CHECK(history_is_empty(single), "单曲用例：回退后栈应为空");
            DS_CHECK(history_peek(single) == NULL, "单曲用例：回退后 peek 应返回 NULL");
            DS_CHECK_EQ_INT(history_size(single), 0, "单曲用例：回退后 size 应为 0");
            DS_CHECK_EQ_INT(history_pop(single, &only), DS_ERR_EMPTY,
                            "单曲用例：再回退应返回 DS_ERR_EMPTY");
            history_destroy(single);
        }
    }

    /* 7. 扩容：初始容量是 8，压入 20 首后顺序不能乱、也不能丢。 */
    {
        static Song many[20];
        History *deep = history_create();
        int i;
        int ordered = 1;

        for (i = 0; i < 20; i++) {
            make_song(&many[i], i + 1, "Deep_Song");
        }

        DS_CHECK(deep != NULL, "history_create 应返回非空（扩容用例）");

        if (deep == NULL) {
            DS_CHECK(0, "history_create 失败，扩容检查已跳过");
        } else {
            for (i = 0; i < 20; i++) {
                if (history_push(deep, &many[i]) != DS_OK) {
                    break;
                }
            }
            DS_CHECK_EQ_INT(history_size(deep), 20, "扩容用例：压入 20 首后 size 应为 20");
            DS_CHECK(history_peek(deep) == &many[19], "扩容用例：栈顶应是最后压入的第 20 首");

            /* 后进先出：弹出的顺序应当是 20、19、…、1。 */
            for (i = 0; i < 20; i++) {
                Song *out_song = NULL;

                if (history_pop(deep, &out_song) != DS_OK || out_song != &many[19 - i]) {
                    ordered = 0;
                    break;
                }
            }
            DS_CHECK(ordered, "扩容用例：20 首应按后进先出顺序弹出");
            DS_CHECK(history_is_empty(deep), "扩容用例：全部弹出后栈应为空");
            DS_CHECK_EQ_INT(history_size(deep), 0, "扩容用例：全部弹出后 size 应为 0");
            history_destroy(deep);
        }
    }

    /* 8. 空句柄与空指针：四个写操作都要返回 DS_ERR_NULL。 */
    DS_CHECK_EQ_INT(history_push(NULL, &song_a), DS_ERR_NULL,
                    "history_push 句柄为空应返回 DS_ERR_NULL");
    DS_CHECK_EQ_INT(history_pop(NULL, &popped), DS_ERR_NULL,
                    "history_pop 句柄为空应返回 DS_ERR_NULL");
    DS_CHECK(history_peek(NULL) == NULL, "history_peek 传空指针应返回 NULL");
    DS_CHECK(history_is_empty(NULL), "history_is_empty 传空指针应返回真");
    DS_CHECK_EQ_INT(history_size(NULL), 0, "history_size 传空指针应返回 0");

    {
        History *guard = history_create();

        DS_CHECK(guard != NULL, "history_create 应返回非空（空指针参数用例）");

        if (guard == NULL) {
            DS_CHECK(0, "history_create 失败，空指针参数检查已跳过");
        } else {
            DS_CHECK_EQ_INT(history_push(guard, NULL), DS_ERR_NULL,
                            "history_push 歌曲为空应返回 DS_ERR_NULL");
            DS_CHECK_EQ_INT(history_pop(guard, NULL), DS_ERR_NULL,
                            "history_pop 输出指针为空应返回 DS_ERR_NULL");
            DS_CHECK_EQ_INT(history_size(guard), 0, "空指针参数入栈失败后 size 应仍为 0");
            history_destroy(guard);
        }
    }

    DS_TEST_SUMMARY("test_history");
}
