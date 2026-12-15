/*
 * 文件：history.h
 * 模块：播放历史栈（M6）
 * 标注：【AI 可辅助】Day 1 接口草案，本人复核后作为第 2 天接口基线
 * 说明：动态数组栈，元素为借用 Song *；栈顶为当前歌曲。
 */
#ifndef DS_HISTORY_H
#define DS_HISTORY_H

#include <stdbool.h>
#include "common.h"

typedef struct History History;

History *history_create(void);
void history_destroy(History *history);
DsStatus history_push(History *history, Song *song);
DsStatus history_pop(History *history, Song **out_song);
Song *history_peek(const History *history);
bool history_is_empty(const History *history);
int history_size(const History *history);

/*
 * 约定：
 * - 空栈 pop 返回 DS_ERR_EMPTY，且不改动 *out_song。
 * - 回退语义：弹出当前歌曲，新栈顶即上一首。
 * - 只有一首时弹出后栈为空，history_peek 返回 NULL。
 * - destroy 释放栈数组，不释放 Song。
 */

#endif /* DS_HISTORY_H */
