/*
 * 文件：heap.h
 * 模块：二叉堆与 Top-N（M4）
 * 标注：【AI 可辅助】Day 1 接口草案，本人复核后作为第 2 天接口基线
 * 说明：核心堆与 heap_top_n 手写；full_sort_top_n 可用标准库 qsort。
 */
#ifndef DS_HEAP_H
#define DS_HEAP_H

#include "common.h"

typedef struct Heap Heap;

Heap *heap_create(int capacity, SortKey key);
void heap_destroy(Heap *heap);
DsStatus heap_push(Heap *heap, Song *song);
Song *heap_pop(Heap *heap);
DsStatus heap_top_n(Song **songs, int count, int n, SortKey key, SongList *out);
DsStatus full_sort_top_n(Song **songs, int count, int n, SortKey key, SongList *out);

/*
 * 约定：
 * - Top-N 固定按字段值降序，并列按 song->id 升序。
 * - n <= 0 返回 DS_ERR_INVALID_ARG；n > count 输出全部。
 * - count == 0 返回 DS_OK，out 为空。
 * - heap_pop 在空堆返回 NULL；heap_create 的 capacity <= 0 返回 NULL。
 * - 不修改传入的 songs 数组。
 */

#endif /* DS_HEAP_H */
