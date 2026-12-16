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

/* ==================================================================
 * 三、核心操作
 * ==================================================================
 */

/* 函数作用：把一首歌放进它该去的那个格子。
 * 参数：table —— 目标表；song —— 要放的歌曲地址。
 * 返回：成功 DS_OK；参数是 NULL 返回 DS_ERR_NULL；
 *       这个编号已经存过返回 DS_ERR_DUPLICATE（原记录不动）；内存不够返回 DS_ERR_MEMORY。
 * 写的时候按下面步骤：
 * 1. table 或 song 是 NULL，返回 DS_ERR_NULL。
 * 2. 算格子下标 idx = song->id % table->capacity。
 *    （id 都是正数，余数也是正的；万一算出负数，就加上 capacity 修正一下。）
 * 3. 先顺着 buckets[idx] 这条链表走一遍，看有没有 song->id 相同的节点。
 *    有就返回 DS_ERR_DUPLICATE，什么都不改。
 * 4. malloc 一个 HashNode：song 存进去，next 指向这个桶原来的第一个节点，
 *    再把 buckets[idx] 改成指向这个新节点。插在最前面最省事，不用走到链尾。
 * 5. size 加 1，返回 DS_OK；malloc 失败返回 DS_ERR_MEMORY。
 * 6. （可选加分，最后再做）如果 size 已经大于 capacity（平均每条链表超过一个节点），
 *    就扩大：申请一个更大的 buckets，把每首歌按新的格子数重新算位置放一遍，
 *    再释放旧的 buckets、更新 capacity。这一步不影响前面几步的正确性。
 * 写完把下面的占位 return 删掉。
 */
DsStatus hash_insert(HashTable *table, Song *song)
{
    (void)table;
    (void)song;
    return DS_ERR_INVALID_ARG;
}

/* 函数作用：按编号找一首歌。
 * 参数：table —— 目标表；song_id —— 要找的编号。
 * 返回：找到返回那首歌的地址（只保存地址，调用方不要 free）；
 *       没找到或 table 是 NULL 返回 NULL。
 * 写的时候按下面步骤：
 * 1. table 是 NULL 返回 NULL。
 * 2. 用 song_id % capacity 算出格子下标。
 * 3. 顺着这条链表一个一个比 node->song->id，相等就返回 node->song。
 * 4. 走到 NULL 还没找到，返回 NULL。
 * 写完把下面的占位 return 删掉。
 */
Song *hash_find(const HashTable *table, int song_id)
{
    (void)table;
    (void)song_id;
    return NULL;
}

/* 函数作用：按编号从表里删掉一首歌（只删第一个匹配的）。
 * 参数：table —— 目标表；song_id —— 要删的编号。
 * 返回：成功 DS_OK；table 是 NULL 返回 DS_ERR_NULL；没有这个编号返回 DS_ERR_NOT_FOUND。
 * 写的时候按下面步骤：
 * 1. table 是 NULL 返回 DS_ERR_NULL。
 * 2. 算出格子下标，准备两个指针：
 *    prev 指向「前一个节点」，一开始是 NULL；
 *    cur  指向「当前节点」，一开始是 buckets[idx]。
 * 3. cur 一直往后走，每步都比 cur->song->id；
 *    没命中就 prev = cur、cur = cur->next。
 * 4. 命中后要分三种位置改指针，改错了链表就断：
 *    a) 删的是链表第一个：buckets[idx] 直接指向 cur->next。
 *    b) 删的是链表中间的节点：prev->next = cur->next。
 *    c) 删的是链表最后一个：它的 next 本来就是 NULL，
 *       用 b) 那一步照样接得上，所以不用单独写一个分支。
 * 5. free(cur) 放掉这个节点（Song 不要 free），size 减 1，返回 DS_OK。
 * 6. 整条链表走完还没找到，返回 DS_ERR_NOT_FOUND。
 * 写完把下面的占位 return 删掉。
 */
DsStatus hash_remove(HashTable *table, int song_id)
{
    (void)table;
    (void)song_id;
    return DS_ERR_INVALID_ARG;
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
