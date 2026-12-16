/*
 * 文件：hash_table.c
 * 模块：链地址法哈希表（M2）
 * 标注：【手写框架】结构体已在本文件内定义，核心算法由本人补写
 * 说明：表头数组 + 单链表，键为 song->id；返回的 Song * 为借用指针。
 */
#include "hash_table.h"

#include <stddef.h>

/* 桶内链表节点：只借用 Song *，不拥有 Song。 */
typedef struct HashNode {
    Song *song;
    struct HashNode *next;
} HashNode;

/* 哈希表本体：buckets 是长度为 capacity 的表头数组。 */
struct HashTable {
    HashNode **buckets;
    int capacity;
    int size;
};

HashTable *hash_create(int initial_capacity)
{
    /* TODO【手写】：
     * 1. initial_capacity <= 0 返回 NULL。
     * 2. calloc 出 buckets 数组（capacity 个 HashNode *，自动初始化为 NULL）。
     * 3. 分配失败返回 NULL。
     * 4. 写入 capacity 与 size = 0，返回句柄。
     * 骨架占位，完成后删除。
     */
    (void)initial_capacity;
    return NULL;
}

void hash_destroy(HashTable *table)
{
    /* TODO【手写】：
     * 1. table 为 NULL 直接返回。
     * 2. 逐桶遍历单链表，逐个 free 掉 HashNode（不释放 Song）。
     * 3. free(buckets) 与 free(table)。
     * 骨架占位，完成后删除。
     */
    if (table == NULL) {
        return;
    }
    /* 判空后仍无释放动作，属占位代码。 */
}

DsStatus hash_insert(HashTable *table, Song *song)
{
    /* TODO【手写】：
     * 1. table 或 song 为 NULL 返回 DS_ERR_NULL。
     * 2. 计算桶下标：hash(song->id) % capacity（建议用 id 取模或经典的
     *    h = h * 31 + x 再取模，注意把结果修正为非负）。
     * 3. 沿该桶链表查找同 id 节点：已存在返回 DS_ERR_DUPLICATE，原记录不变。
     * 4. 头插法 new 一个 HashNode 挂到桶头，size++，返回 DS_OK。
     * 5. 分配失败返回 DS_ERR_MEMORY。
     * 6. （可选扩展）装载因子超过阈值时扩容 rehash。
     * 骨架占位，完成后删除。
     */
    (void)table;
    (void)song;
    return DS_ERR_INVALID_ARG;
}

Song *hash_find(const HashTable *table, int song_id)
{
    /* TODO【手写】：
     * 1. table 为 NULL 返回 NULL。
     * 2. 算出桶下标，沿链表比较 node->song->id。
     * 3. 命中返回 Song *（借用，调用方不得释放）；未命中返回 NULL。
     * 骨架占位，完成后删除。
     */
    (void)table;
    (void)song_id;
    return NULL;
}

DsStatus hash_remove(HashTable *table, int song_id)
{
    /* TODO【手写】：
     * 1. table 为 NULL 返回 DS_ERR_NULL。
     * 2. 定位桶，用 prev/cur 双指针遍历链表。
     * 3. 未找到返回 DS_ERR_NOT_FOUND。
     * 4. 覆盖三种位置：表头（改 buckets[idx]）、链中（prev->next 跳过）、
     *    表尾（next 为 NULL），统一 free(cur) 后 size--。
     * 5. 返回 DS_OK。
     * 骨架占位，完成后删除。
     */
    (void)table;
    (void)song_id;
    return DS_ERR_INVALID_ARG;
}

/* 简单取值：空句柄返回 0。 */
int hash_size(const HashTable *table)
{
    if (table == NULL) {
        return 0;
    }
    return table->size;
}
