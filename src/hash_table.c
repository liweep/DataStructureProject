// 实现 (1) 按编号查询
// 【本人自研实现，禁止调包】负责人：白意帆　学号：036254127
//
// 文件说明：链地址法哈希表
//   用途：用歌曲编号当键，做到「给一个编号，几乎立刻拿到那首歌」。
//   为什么用它：20000 多首歌逐首比较要遍历全表；
//               哈希表先用编号算出一个桶下标，直接跳到那个桶，平均只比一两次。
//   结构：一个桶数组 + 每个桶挂一条单链表（编号算到同一个桶的歌挂在同一条链上）。
//   复杂度：查找、插入、删除平均 O(1)；最坏 O(n)（所有歌挤进同一个桶）。

#include "hash_table.h"

#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>



// ================= 白意帆负责的函数 ====================
HashTable *hash_create(int initial_capacity);
void hash_destroy(HashTable *table);
Song *hash_find(const HashTable *table, int song_id);
DsStatus hash_remove(HashTable *table, int song_id);
// ======================================================



// 链表节点：一个桶里可以挂多首歌，靠 next 串起来
typedef struct HashNode {
    Song *song;             // 指向 songs 数组里的那首歌；只借用，不负责释放
    struct HashNode *next;  // 同一个桶里的下一首；没有就是 NULL
} HashNode;

// 表本体
struct HashTable {
    HashNode **buckets;     // 桶数组：每个元素是一条链表的第一个节点
    int capacity;           // 一共有几个桶
    int size;               // 一共存了多少首歌
};

// ---------------------------------------------------------------
// 哈希函数：把编号打散成桶下标
//   不能直接用 id % capacity：歌曲编号是 1、2、3… 连续的，
//   取模后也会按顺序均匀落桶，看似没问题，但真实数据的编号常有规律，
//   所以先做几轮「异或 + 乘法」把高位和低位混在一起，再对桶数取模。
//   乘的两个常数来自成熟哈希算法的经验值，作用是让相邻编号也落到不同桶。
// ---------------------------------------------------------------
static inline int hash_index(int song_id, int capacity)
{
    uint32_t x = (uint32_t)song_id;   // 转成无符号数，避免移位时带符号位

    x ^= x >> 16;                     // 高 16 位混到低 16 位
    x *= 0x7feb352dU;                 // 乘一个奇数常量，打散分布
    x ^= x >> 15;                     // 再混一次
    x *= 0x846ca68bU;                 // 再乘一次
    x ^= x >> 16;                     // 最后一次混合
    return (int)(x % (uint32_t)capacity);   // 取模得到 0..capacity-1
}

// ===== 【白意帆负责的函数】 =====
// 功能：创建一张空哈希表
// 输入：initial_capacity —— 建议桶数；小于等于 0 时自动用 101
// 输出：新表地址；内存不足返回 NULL
// 步骤：确定桶数 → 申请表本体 → 申请桶数组并清零 → 记下桶数、规模清零
HashTable *hash_create(int initial_capacity)
{
    HashTable *table;
    int capacity = initial_capacity;

    if (capacity <= 0) {        // 非法桶数，退回默认值
        capacity = 101;         // 101 是质数，取模分布更均匀
    }

    table = malloc(sizeof(*table));     // 申请表本体
    if (table == NULL) {
        return NULL;
    }

    // calloc 会把每个桶自动填成 NULL，正好表示「这个桶还没有歌」
    table->buckets = calloc((size_t)capacity, sizeof(*table->buckets));
    if (table->buckets == NULL) {
        free(table);            // 桶数组失败要把表本体也放掉，否则漏内存
        return NULL;
    }

    table->capacity = capacity; // 记下桶数
    table->size = 0;            // 还没有任何歌
    return table;
}

// ===== 【白意帆负责的函数】 =====
// 功能：释放整张表
// 输入：table —— 目标表，可以是 NULL
// 输出：无
// 注意：只释放链表节点、桶数组和表本体；节点里的 Song 不在这里释放
void hash_destroy(HashTable *table)
{
    int i;

    if (table == NULL) {        // 允许传空句柄
        return;
    }

    if (table->buckets != NULL) {
        for (i = 0; i < table->capacity; ++i) {     // 逐个桶处理
            HashNode *node = table->buckets[i];     // 从链头开始

            while (node != NULL) {
                HashNode *next = node->next;        // 先把下一个记下来
                free(node);                         // 再释放当前节点
                node = next;                        // 顺序反了会找不到下一个
            }
        }
        free(table->buckets);   // 桶数组本身
    }
    free(table);                // 最后释放表本体
}

// 判断一个数是不是质数（用于给扩容后的桶数找一个合适的值）
static int is_prime(int n)
{
    int d;

    if (n <= 1) {
        return 0;
    }
    if (n == 2) {
        return 1;
    }
    if (n % 2 == 0) {           // 除了 2，偶数都不是质数
        return 0;
    }
    // 只需试到根号 n：若 d*d > n 还没找到因子，就一定是质数
    for (d = 3; (long long)d * d <= n; d += 2) {
        if (n % d == 0) {
            return 0;
        }
    }
    return 1;
}

// 从 n 开始向上找第一个质数
static int next_prime(int n)
{
    long long candidate = n;

    if (candidate <= 2) {
        return 2;
    }
    if ((candidate & 1LL) == 0) {   // 偶数直接跳过，从奇数开始试
        ++candidate;
    }
    while (candidate <= INT_MAX) {
        if (is_prime((int)candidate)) {
            return (int)candidate;
        }
        candidate += 2;             // 只试奇数，少一半计算
    }
    return 0;                       // 找不到（极端情况）
}

// ---------------------------------------------------------------
// 扩容并再散列：桶不够用时把桶数翻倍附近取质数，然后所有歌重新落桶
//   为什么必须重算：桶下标是用「编号 % 桶数」算的，桶数变了，
//   同一首歌算出来的下标也跟着变，所以每个节点都要按新桶数重新挂。
// ---------------------------------------------------------------
static DsStatus hash_resize(HashTable *table)
{
    long long target = (long long)table->capacity * 2 + 1;  // 先约翻倍
    HashNode **new_buckets;
    int new_capacity;
    int i;

    if (target > INT_MAX) {
        target = INT_MAX;
    }
    new_capacity = next_prime((int)target);     // 取不小于目标的质数
    if (new_capacity <= table->capacity) {      // 拿不到更大的桶数，放弃
        return DS_ERR_MEMORY;
    }

    new_buckets = calloc((size_t)new_capacity, sizeof(*new_buckets));   // 新桶数组
    if (new_buckets == NULL) {
        return DS_ERR_MEMORY;       // 失败时旧表仍然可用
    }

    for (i = 0; i < table->capacity; ++i) {     // 遍历旧桶
        HashNode *node = table->buckets[i];

        while (node != NULL) {
            HashNode *next = node->next;                        // 先存下一个
            int idx = hash_index(node->song->id, new_capacity); // 按新桶数重算下标
            node->next = new_buckets[idx];                      // 头插进新桶
            new_buckets[idx] = node;
            node = next;
        }
    }

    free(table->buckets);           // 旧桶数组没用了
    table->buckets = new_buckets;   // 换成新桶
    table->capacity = new_capacity; // 更新桶数
    return DS_OK;
}

// 功能：按编号插入一首歌
// 输入：table —— 目标表；song —— 要插入的歌（借用指针）
// 输出：DS_OK / DS_ERR_NULL / DS_ERR_INVALID_ARG / DS_ERR_DUPLICATE / DS_ERR_MEMORY
// 步骤：
//   1. 参数校验（编号必须为正）；
//   2. 算出桶下标，先在这条链上查重；
//   3. 新建节点；
//   4. 装载因子超过 3/4 就先扩容；
//   5. 按（可能已变的）桶数重新算下标，头插进桶，规模加一。
DsStatus hash_insert(HashTable *table, Song *song)
{
    HashNode *node;
    HashNode *cur;
    int idx;

    if (table == NULL || song == NULL) {
        return DS_ERR_NULL;
    }
    if (song->id <= 0) {                // 编号必须是正整数
        return DS_ERR_INVALID_ARG;
    }

    idx = hash_index(song->id, table->capacity);    // 定位到桶
    for (cur = table->buckets[idx]; cur != NULL; cur = cur->next) {
        if (cur->song->id == song->id) {            // 链上已有同编号
            return DS_ERR_DUPLICATE;                // 拒绝重复，原记录不动
        }
    }

    node = malloc(sizeof(*node));       // 申请链表节点
    if (node == NULL) {
        return DS_ERR_MEMORY;
    }
    node->song = song;
    node->next = NULL;

    // 装载因子超过 3/4 就扩容：(size+1)*4 > capacity*3
    if (((long long)table->size + 1) * 4 > (long long)table->capacity * 3) {
        if (hash_resize(table) != DS_OK) {
            free(node);                 // 扩容失败，节点也白申请了，放掉
            return DS_ERR_MEMORY;
        }
    }

    idx = hash_index(song->id, table->capacity);    // 扩容后桶数变了，重算下标
    node->next = table->buckets[idx];               // 头插：新节点指向原链头
    table->buckets[idx] = node;                     // 桶头改指新节点
    ++table->size;                                  // 规模加一
    return DS_OK;
}

// ===== 【白意帆负责的函数】 =====
// 功能：按编号查找一首歌
// 输入：table —— 目标表；song_id —— 要找的编号
// 输出：找到返回歌曲指针（借用，不要释放）；没找到返回 NULL
// 步骤：
//   1. 参数校验；
//   2. 用编号算出桶下标，直接跳到那个桶；
//   3. 顺着链表逐个比编号，命中就返回；
//   4. 链走完还没命中，说明表里没有这首。
Song *hash_find(const HashTable *table, int song_id)
{
    const HashNode *node;
    int idx;

    if (table == NULL || song_id <= 0) {    // 空表或非法编号
        return NULL;
    }

    idx = hash_index(song_id, table->capacity);     // 定位桶
    for (node = table->buckets[idx]; node != NULL; node = node->next) {
        if (node->song->id == song_id) {            // 命中
            return node->song;
        }
    }
    return NULL;    // 链上没找到
}

// ===== 【白意帆负责的函数】 =====
// 功能：按编号删除一首歌
// 输入：table —— 目标表；song_id —— 要删的编号
// 输出：DS_OK / DS_ERR_NULL / DS_ERR_INVALID_ARG / DS_ERR_NOT_FOUND
// 步骤：
//   1. 参数校验；
//   2. 定位桶，用 prev 记住前一个节点，cur 往前走；
//   3. 找到后分两种情况摘链：删的是链头（prev 为 NULL）还是中间/链尾；
//   4. 释放节点、规模减一。
DsStatus hash_remove(HashTable *table, int song_id)
{
    HashNode *prev = NULL;      // 前一个节点，链头时为 NULL
    HashNode *cur;
    int idx;

    if (table == NULL) {
        return DS_ERR_NULL;
    }
    if (song_id <= 0) {
        return DS_ERR_INVALID_ARG;
    }

    idx = hash_index(song_id, table->capacity);     // 定位桶
    cur = table->buckets[idx];
    while (cur != NULL && cur->song->id != song_id) {   // 边走边比
        prev = cur;
        cur = cur->next;
    }

    if (cur == NULL) {          // 走到底都没找到
        return DS_ERR_NOT_FOUND;
    }

    if (prev == NULL) {                     // 删的是链头：桶头直接指向下一个
        table->buckets[idx] = cur->next;
    } else {                                // 删的是中间或链尾：前一个跨过当前
        prev->next = cur->next;
    }

    free(cur);                  // 释放被删节点（只放节点，不放 Song）
    --table->size;              // 规模减一
    return DS_OK;
}

// 功能：返回表里存了多少首歌
// 输入：table —— 目标表，可以是 NULL
// 输出：歌曲数量；空句柄返回 0
int hash_size(const HashTable *table)
{
    if (table == NULL) {
        return 0;
    }
    return table->size;
}
