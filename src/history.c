/*
 * 文件：history.c
 * 模块：播放历史栈（M6）
 * 标注：【手写框架】结构体已在本文件内定义，核心算法由本人补写
 * 说明：动态数组栈，元素为借用 Song *；栈顶为当前歌曲。
 */
#include "history.h"

#include <stddef.h>

/* 顺序栈：items[0..size-1]，栈顶在 items[size-1]。 */
struct History {
    Song **items;
    int size;
    int capacity;
};

History *history_create(void)
{
    /* TODO【手写】：
     * 1. malloc 一个 History，失败返回 NULL。
     * 2. 初始容量建议 8，malloc 出 Song ** 数组；失败则 free 句柄并返回 NULL。
     * 3. size = 0、capacity = 初始容量，返回句柄。
     * 骨架占位，完成后删除。
     */
    return NULL;
}

void history_destroy(History *history)
{
    /* TODO【手写】：
     * 1. history 为 NULL 直接返回。
     * 2. free(history->items) 只释放数组，不释放 Song。
     * 3. free(history) 本体。
     * 骨架占位，完成后删除。
     */
    if (history == NULL) {
        return;
    }
    /* 判空后仍无释放动作，属占位代码。 */
}

DsStatus history_push(History *history, Song *song)
{
    /* TODO【手写】：
     * 1. history 或 song 为 NULL 返回 DS_ERR_NULL。
     * 2. size == capacity 时扩容（容量翻倍），realloc 失败返回 DS_ERR_MEMORY
     *    且原栈内容保持可用。
     * 3. items[size] = song，size++，返回 DS_OK。
     * 骨架占位，完成后删除。
     */
    (void)history;
    (void)song;
    return DS_ERR_INVALID_ARG;
}

DsStatus history_pop(History *history, Song **out_song)
{
    /* TODO【手写】：
     * 1. history 或 out_song 为 NULL 返回 DS_ERR_NULL。
     * 2. size == 0 返回 DS_ERR_EMPTY，且不改动 *out_song。
     * 3. size--，*out_song 取 items[size] 的值（借用指针，调用方不得释放）。
     * 4. 弹出后 size 为 0 即空栈，history_peek 之后应返回 NULL。
     * 5. 返回 DS_OK。
     * 骨架占位，完成后删除。
     */
    (void)history;
    (void)out_song;
    return DS_ERR_INVALID_ARG;
}

Song *history_peek(const History *history)
{
    /* TODO【手写】：
     * 1. history 为 NULL 或 size == 0 返回 NULL。
     * 2. 返回 items[size-1]（借用指针，不弹出）。
     * 骨架占位，完成后删除。
     */
    (void)history;
    return NULL;
}

/* 简单判定：空句柄视为空。 */
bool history_is_empty(const History *history)
{
    if (history == NULL) {
        return true;
    }
    return history->size == 0;
}

/* 简单取值：空句柄返回 0。 */
int history_size(const History *history)
{
    if (history == NULL) {
        return 0;
    }
    return history->size;
}
