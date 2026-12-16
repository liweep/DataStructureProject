/*
 * 文件：hash_table.c
 * 负责：M2（哈希表，数组加链表）
 *
 * 这个文件做什么：
 *   用歌曲编号当键，做到「给一个编号，几乎立刻就能拿到那首歌」；
 *   同时支持插入新歌和按编号删除。
 *
 * 建议先写哪个函数：
 *   hash_create（建空表）-> hash_insert（放歌）-> hash_find（查歌）
 *   -> hash_remove（删歌）-> hash_destroy（释放）。
 */
#include "hash_table.h"

#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

/* 链表上的一个节点：song 只保存地址，不负责释放歌曲本体。 */
typedef struct HashNode {
    Song *song;
    struct HashNode *next;
} HashNode;

/* 表本体：buckets 是长度为 capacity 的格子数组，size 是已放几首歌。 */
struct HashTable {
    HashNode **buckets;
    int capacity;
    int size;
};

/* 32 位整数混合哈希：先把编号打散，再对桶数取模。
 * 用 uint32_t 做乘法，溢出按无符号回绕，避免有符号整数溢出未定义行为。
 */
static inline int hash_index(int song_id, int capacity)
{
    uint32_t x = (uint32_t)song_id;

    x ^= x >> 16;
    x *= 0x7feb352dU;
    x ^= x >> 15;
    x *= 0x846ca68bU;
    x ^= x >> 16;
    return (int)(x % (uint32_t)capacity);
}

/* ==================================================================
 * 一、数据怎么存
 * ==================================================================
 *
 * 一句话：哈希表是一个数组，每个格子挂一条链表；
 *         算出来同一个下标的歌曲，就放在同一条链表里。
 *
 * 为什么每个格子要挂链表：
 *   数组只有 capacity 个格子，歌却可能有几百首，两首不同的歌算出来的下标可能一样，
 *   一样就都挂到同一个格子的链表上去，顺着 next 一个个找。
 *
 * 下标怎么算：用 song->id 除以 capacity 取余数（这叫取模）。
 *   例子：id = 23、capacity = 10，23 % 10 = 3，这首歌就放进 buckets[3]。
 *   再来一首 id = 33 的歌，33 % 10 也是 3，它也会进 buckets[3]，
 *   于是两首歌挂在同一条链表上，这就是链表要处理的情况。
 *
 * HashNode（链表上的一个节点）：
 *   song: 这首歌的地址（只保存地址，不负责释放）。
 *   next: 同一条链表上的下一个节点，最后一个是 NULL。
 *
 * HashTable 本体：
 *   buckets:  长度为 capacity 的数组，每个格子存一条链表的第一个节点。
 *             一个格子是 NULL 就表示这条链表上还没有歌。
 *   capacity: 一共有几个格子。
 *   size:     一共放了几首歌。
 *
 * 「已存数量 ÷ 桶数量」可以看链表平均有多长。这个比值超过 1，说明链表开始变长、
 * 查找变慢，这时候就该扩容了（扩容要按新的格子数重新算每首歌的位置，见 hash_insert 第 6 步）。
 */

/* ==================================================================
 * 二、创建和释放
 * ==================================================================
 */

/* 创建空表：桶数组用 calloc 申请，每个格子初值为 NULL，表示桶为空。
 * initial_capacity 非正数时按 M2 任务书 14.1 的建议取质数 101。
 * 任一步分配失败都释放已申请资源并返回 NULL，不留下半初始化句柄。
 */
HashTable *hash_create(int initial_capacity)
{
    HashTable *table;
    int capacity = initial_capacity;

    if (capacity <= 0) {
        capacity = 101;
    }

    table = malloc(sizeof(*table));
    if (table == NULL) {
        return NULL;
    }

    table->buckets = calloc((size_t)capacity, sizeof(*table->buckets));
    if (table->buckets == NULL) {
        free(table);
        return NULL;
    }

    table->capacity = capacity;
    table->size = 0;
    return table;
}

/* 销毁表：逐桶先保存 next 再释放节点，避免 free 后丢链表；
 * 只释放链表节点，不释放借用的 Song。最后释放桶数组与表本体。
 */
void hash_destroy(HashTable *table)
{
    int i;

    if (table == NULL) {
        return;
    }

    if (table->buckets != NULL) {
        for (i = 0; i < table->capacity; ++i) {
            HashNode *node = table->buckets[i];
            while (node != NULL) {
                HashNode *next = node->next;
                free(node);
                node = next;
            }
        }
        free(table->buckets);
    }
    free(table);
}

/* 判断 n 是否为质数；n <= 1 返回 0。 */
static int is_prime(int n)
{
    int d;

    if (n <= 1) {
        return 0;
    }
    if (n == 2) {
        return 1;
    }
    if (n % 2 == 0) {
        return 0;
    }
    for (d = 3; (long long)d * d <= n; d += 2) {
        if (n % d == 0) {
            return 0;
        }
    }
    return 1;
}

/* 返回不小于 n 的最小质数；超出 int 范围返回 0。 */
static int next_prime(int n)
{
    long long candidate = n;

    if (candidate <= 2) {
        return 2;
    }
    if ((candidate & 1LL) == 0) {
        ++candidate;
    }
    while (candidate <= INT_MAX) {
        if (is_prime((int)candidate)) {
            return (int)candidate;
        }
        candidate += 2;
    }
    return 0;
}

/* 扩容并再散列：新桶数取原容量翻倍后向上的质数。
 * 先申请新桶数组再迁移；失败时直接返回，旧表完全不变。
 */
static DsStatus hash_resize(HashTable *table)
{
    long long target = (long long)table->capacity * 2 + 1;
    HashNode **new_buckets;
    int new_capacity;
    int i;

    if (target > INT_MAX) {
        target = INT_MAX;
    }
    new_capacity = next_prime((int)target);
    if (new_capacity <= table->capacity) {
        return DS_ERR_MEMORY;
    }

    new_buckets = calloc((size_t)new_capacity, sizeof(*new_buckets));
    if (new_buckets == NULL) {
        return DS_ERR_MEMORY;
    }

    for (i = 0; i < table->capacity; ++i) {
        HashNode *node = table->buckets[i];
        while (node != NULL) {
            HashNode *next = node->next;
            int idx = hash_index(node->song->id, new_capacity);
            node->next = new_buckets[idx];
            new_buckets[idx] = node;
            node = next;
        }
    }

    free(table->buckets);
    table->buckets = new_buckets;
    table->capacity = new_capacity;
    return DS_OK;
}

/* ==================================================================
 * 三、核心操作
 * ==================================================================
 */

/* 插入歌曲：先校验参数与重复编号，再分配节点；若插入后装载因子超过 0.75，
 * 先扩容再挂链。任何内存失败都释放已分配资源，旧表数据保持可用。
 */
DsStatus hash_insert(HashTable *table, Song *song)
{
    HashNode *node;
    HashNode *cur;
    int idx;

    if (table == NULL || song == NULL) {
        return DS_ERR_NULL;
    }
    if (song->id <= 0) {
        return DS_ERR_INVALID_ARG;
    }

    idx = hash_index(song->id, table->capacity);
    for (cur = table->buckets[idx]; cur != NULL; cur = cur->next) {
        if (cur->song->id == song->id) {
            return DS_ERR_DUPLICATE;
        }
    }

    node = malloc(sizeof(*node));
    if (node == NULL) {
        return DS_ERR_MEMORY;
    }
    node->song = song;
    node->next = NULL;

    /* 阈值 0.75 等价于 (size+1)/capacity > 3/4，用整数比较避免浮点。 */
    if (((long long)table->size + 1) * 4 > (long long)table->capacity * 3) {
        if (hash_resize(table) != DS_OK) {
            free(node);
            return DS_ERR_MEMORY;
        }
    }

    /* 扩容后桶数已变，必须重新计算下标再头插。 */
    idx = hash_index(song->id, table->capacity);
    node->next = table->buckets[idx];
    table->buckets[idx] = node;
    ++table->size;
    return DS_OK;
}

/* 查找歌曲：只在目标桶内顺链比对编号，命中返回借用的 Song *；
 * 表句柄为空、编号非正、未命中都返回 NULL，调用方不得释放返回值。
 */
Song *hash_find(const HashTable *table, int song_id)
{
    const HashNode *node;
    int idx;

    if (table == NULL || song_id <= 0) {
        return NULL;
    }

    idx = hash_index(song_id, table->capacity);
    for (node = table->buckets[idx]; node != NULL; node = node->next) {
        if (node->song->id == song_id) {
            return node->song;
        }
    }
    return NULL;
}

/* 按编号删除：prev 跟踪前驱，命中后区分表头与中间/表尾改指针；
 * 先接好链再 free 节点，且只释放节点，不释放借用的 Song。
 */
DsStatus hash_remove(HashTable *table, int song_id)
{
    HashNode *prev = NULL;
    HashNode *cur;
    int idx;

    if (table == NULL) {
        return DS_ERR_NULL;
    }
    if (song_id <= 0) {
        return DS_ERR_INVALID_ARG;
    }

    idx = hash_index(song_id, table->capacity);
    cur = table->buckets[idx];
    while (cur != NULL && cur->song->id != song_id) {
        prev = cur;
        cur = cur->next;
    }

    if (cur == NULL) {
        return DS_ERR_NOT_FOUND;
    }

    if (prev == NULL) {
        table->buckets[idx] = cur->next; /* 表头：更新桶指针 */
    } else {
        prev->next = cur->next; /* 中间或表尾：前驱接后继 */
    }

    free(cur);
    --table->size;
    return DS_OK;
}

/* ==================================================================
 * 四、查询/统计
 * ==================================================================
 */

/* 函数作用：取表里一共放了几首歌（已经写好，不用改）。
 * 参数：table —— 目标表，可以是 NULL。
 * 返回：歌的数量；table 是 NULL 时返回 0。
 * 写的时候按下面步骤：
 * 1. 这个函数已经写好，不需要你修改。
 */
int hash_size(const HashTable *table)
{
    if (table == NULL) {
        return 0;
    }
    return table->size;
}
