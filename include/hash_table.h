/*
 * 文件：hash_table.h
 * 模块：链地址法哈希表（M2）
 * 标注：【AI 可辅助】Day 1 接口草案，本人复核后作为第 2 天接口基线
 * 说明：表头数组 + 单链表，键为 song->id；返回的 Song * 为借用指针。
 */
#ifndef DS_HASH_TABLE_H
#define DS_HASH_TABLE_H

#include "common.h"

typedef struct HashTable HashTable;

HashTable *hash_create(int initial_capacity);
void hash_destroy(HashTable *table);
DsStatus hash_insert(HashTable *table, Song *song);
Song *hash_find(const HashTable *table, int song_id);
DsStatus hash_remove(HashTable *table, int song_id);
int hash_size(const HashTable *table);

/*
 * 约定：
 * - 重复编号返回 DS_ERR_DUPLICATE，原记录不变。
 * - hash_find 未命中返回 NULL，调用方不得释放返回的 Song。
 * - hash_remove 需覆盖表头、链表中间与表尾三种位置。
 * - hash_size 在句柄为 NULL 时返回 0。
 */

#endif /* DS_HASH_TABLE_H */
