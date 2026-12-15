/*
 * 文件：trie.c
 * 模块：Trie 前缀检索（M3）
 * 标注：【手写框架】结构体已在本文件内定义，核心算法由本人补写
 * 说明：歌名与歌手各建一棵 Trie；节点采用 first-child/next-sibling。
 */
#include "trie.h"

#include <stddef.h>

/*
 * Trie 节点：first_child/next_sibling 表示「孩子-兄弟」树。
 * ch 存本节点对应的字节；根节点 ch 无意义（约定存 '\0'）。
 * songs 挂在可以结束字符串的节点上，记录该 key 命中的歌曲。
 */
typedef struct TrieNode {
    unsigned char ch;
    struct TrieNode *first_child;
    struct TrieNode *next_sibling;
    SongList songs;
} TrieNode;

/* Trie 本体：只持有根节点与节点计数。 */
struct Trie {
    TrieNode *root;
    int node_count;
};

Trie *trie_create(void)
{
    /* TODO【手写】：
     * 1. malloc 一个 Trie，失败返回 NULL。
     * 2. 根节点 malloc，ch = '\0'，first_child/next_sibling = NULL，
     *    并对根节点的 songs 调用 song_list_init。
     * 3. 根初始化失败要回滚 free，返回 NULL。
     * 4. node_count = 1，返回句柄。
     * 骨架占位，完成后删除。
     */
    return NULL;
}

void trie_destroy(Trie *trie)
{
    /* TODO【手写】：
     * 1. trie 为 NULL 直接返回。
     * 2. 写一个递归函数（只在本文件内，注意别留成未使用的 static：
     *    真正实现时再定义它）后序遍历孩子-兄弟链释放节点。
     * 3. 释放节点前先 song_list_free(&node->songs)，只放数组不放 Song。
     * 4. 最后 free(trie) 本体。
     * 骨架占位，完成后删除。
     */
    if (trie == NULL) {
        return;
    }
    /* 判空后仍无释放动作，属占位代码。 */
}

DsStatus trie_insert(Trie *trie, const char *key, Song *song)
{
    /* TODO【手写】：
     * 1. trie、key、song 为 NULL 返回 DS_ERR_NULL；key 为空串返回
     *    DS_ERR_INVALID_ARG。
     * 2. 从 root 出发，逐字节处理 key（unsigned char 强转，避免负数下标问题）。
     * 3. 每层在当前节点的孩子链里找相同 ch：找到就下移；没找到就新建节点
     *    头插（或尾插）进孩子链，node_count++。
     * 4. 到达末尾后在终止节点的 songs 里 song_list_push(song)，
     *    同一 Song 指针不要重复挂接（先线性查一遍）。
     * 5. push 返回非 DS_OK 时向上传递该错误码。
     * 骨架占位，完成后删除。
     */
    (void)trie;
    (void)key;
    (void)song;
    return DS_ERR_INVALID_ARG;
}

DsStatus trie_prefix_search(const Trie *trie, const char *prefix, SongList *out)
{
    /* TODO【手写】：
     * 1. trie、prefix、out 为 NULL 返回 DS_ERR_NULL；prefix 为空串返回
     *    DS_ERR_INVALID_ARG。
     * 2. 沿 prefix 逐字节下降，中途缺节点说明无匹配：返回 DS_OK，不动 out。
     * 3. 走到前缀末尾节点后，用 DFS 遍历该子树（孩子-兄弟递归），
     *    把每个节点的 songs 中元素 song_list_push 进 out（借用指针）。
     * 4. 去重交给集成层的 visited 标记，Trie 不做去重。
     * 5. push 失败时向上传递错误码，全部成功返回 DS_OK。
     * 骨架占位，完成后删除。
     */
    (void)trie;
    (void)prefix;
    (void)out;
    return DS_ERR_INVALID_ARG;
}

/* 简单取值：空句柄返回 0。 */
int trie_node_count(const Trie *trie)
{
    if (trie == NULL) {
        return 0;
    }
    return trie->node_count;
}
