/*
 * 文件：avl.h
 * 模块：AVL/BST 索引树（M1）
 * 标注：【AI 可辅助】Day 1 接口草案，本人复核后作为第 2 天接口基线
 * 说明：按发行日期或时长建立索引；重复键用 (key, song_id) 复合比较。
 */
#ifndef DS_AVL_H
#define DS_AVL_H

#include "common.h"

typedef struct AvlTree AvlTree;

AvlTree *avl_create(SortKey key);
void avl_destroy(AvlTree *tree);
DsStatus avl_insert(AvlTree *tree, Song *song);
Song *avl_find(const AvlTree *tree, int key_value, int song_id);
DsStatus avl_range_query(const AvlTree *tree, int low, int high, SongList *out);
int avl_size(const AvlTree *tree);

/*
 * 约定：
 * - key 由 avl_create 的 SortKey 决定，集成层维护发行日期与时长两棵树。
 * - 区间为闭区间 [low, high]，按字段值升序写入 out。
 * - low > high 返回 DS_ERR_INVALID_ARG；无数据返回 DS_OK 且 out 为空。
 * - avl_find 未命中返回 NULL；返回的 Song * 为借用指针。
 * - 删除为可选扩展，V1.0 不要求实现。
 */

#endif /* DS_AVL_H */
