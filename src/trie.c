// 【本人自研实现，禁止调包】负责人：王傲寒 学号：036254101
/*
 * 文件：trie.c
 * 负责：M3（Trie 前缀检索）
 *
 * 这个文件做什么：
 *   把歌名和歌手分别放进两棵「按字符一层层分叉」的树，
 *   这样才能做到「输入开头几个字，就把名字以这几个字开头的歌全找出来」，
 *   而不用把每个名字都拿出来比一遍。
 *
 * 建议先写哪个函数：
 *   trie_create（建空树）-> trie_insert（插入一个名字）
 *   -> trie_prefix_search（按前缀找）-> trie_destroy（释放）。
 */
#include "trie.h"

#include <stddef.h>
#include <stdlib.h>

/*
 * Trie 节点。
 * ch 是这一个节点代表的那个字符（一个字节）；根节点不对应任何字符，约定存 '\0'。
 * first_child 指向第一个孩子，next_sibling 指向同层的下一个兄弟。
 * songs 挂在这个节点上的歌曲列表，一般只有「一个名字走到最后一个字符」的节点才用它。
 */
typedef struct TrieNode {
    unsigned char ch;
    struct TrieNode *first_child;
    struct TrieNode *next_sibling;
    SongList songs;
} TrieNode;

/* 树本体：root 是根节点，node_count 是一共有几个节点。 */
struct Trie {
    TrieNode *root;
    int node_count;
};

/* ==================================================================
 * 一、数据怎么存
 * ==================================================================
 *
 * 一句话：Trie 每个节点代表一个字符；孩子用 first_child 找第一个，
 *         再顺着 next_sibling 找下一个兄弟。
 *
 * 为什么不用一个 Song *children[26] 的数组：
 *   名字里可能有中文、数字、空格，字符种类太多，数组开多大都可能不够，
 *   所以改成「孩子 - 兄弟」这种链表写法：有几岔就挂几个节点。
 *
 * TrieNode 里每个字段：
 *   ch:           这个节点代表的那个字符，只存一个字节。根节点的 ch 没用。
 *   first_child:  第一个孩子。一个孩子都没有就是 NULL。
 *   next_sibling: 同一层的下一个兄弟，它是一条链表的下一个，不是孩子。
 *   songs:        这个节点上的歌曲列表。名字走到最后一个字符的那个节点才会往里放歌。
 *
 * 怎么找「某个字符的孩子」：
 *   先看 first_child 是不是这个字符；不是就顺着 next_sibling 一个个往后找；
 *   走到 NULL 说明这个节点下面没有这个字符。
 *
 * 例子：插入歌名 "abc"，树就长成 根 → a → b → c，c 节点的 songs 里记下这首歌。
 *       再插入歌名 "abd"，a 和 b 两个节点会被重复使用，只在 b 下面多长一个 d。
 *
 * Trie 本体：
 *   root:       根节点，不对应任何字符。
 *   node_count: 一共有几个节点（含根节点，所以刚开始是 1）。
 */

/* ==================================================================
 * 二、创建和释放
 * ==================================================================
 */

/* 新建一个字符节点：ch 填好，两个指针先置 NULL，songs 初始化成空列表。
 * 任何一步失败都返回 NULL，不留下半成品。 */
static TrieNode *new_node(unsigned char ch)
{
    TrieNode *node = (TrieNode *)malloc(sizeof(TrieNode));

    if (node == NULL) {
        return NULL;
    }
    node->ch = ch;
    node->first_child = NULL;
    node->next_sibling = NULL;
    if (song_list_init(&node->songs) != DS_OK) {
        free(node);
        return NULL;
    }
    return node;
}

/* 释放一棵子树（node 可以是 NULL）：先把每个孩子子树放完，再放节点上的
 * songs 数组，最后 free 节点本身。每首歌的 Song 本体不归这里管，不能 free。 */
static void free_node(TrieNode *node)
{
    TrieNode *child;

    if (node == NULL) {
        return;
    }
    child = node->first_child;
    while (child != NULL) {
        TrieNode *next = child->next_sibling;   /* 先记下兄弟，child 递归后就被 free 了 */
        free_node(child);
        child = next;
    }
    song_list_free(&node->songs);
    free(node);
}

/* 函数作用：创建一棵只有根节点的空 Trie。
 * 参数：无。
 * 返回：成功返回新树的地址；内存不够返回 NULL。
 */
Trie *trie_create(void)
{
    Trie *trie = (Trie *)malloc(sizeof(Trie));

    if (trie == NULL) {
        return NULL;
    }
    trie->root = new_node('\0');   /* 根节点不对应任何字符 */
    if (trie->root == NULL) {
        free(trie);
        return NULL;
    }
    trie->node_count = 1;          /* 根节点也算一个节点 */
    return trie;
}

/* 函数作用：把整棵树连同所有节点都释放掉。
 * 参数：trie —— 要释放的树，可以是 NULL。
 * 返回：无。
 */
void trie_destroy(Trie *trie)
{
    if (trie == NULL) {
        return;
    }
    free_node(trie->root);
    free(trie);
}

/* ==================================================================
 * 三、核心操作
 * ==================================================================
 */

/* 在 node 的孩子链里找字符为 ch 的孩子；找不到返回 NULL。 */
static TrieNode *find_child(TrieNode *node, unsigned char ch)
{
    TrieNode *child = node->first_child;

    while (child != NULL) {
        if (child->ch == ch) {
            return child;
        }
        child = child->next_sibling;
    }
    return NULL;
}

/* 函数作用：把一个名字（歌名或歌手）逐字符挂到树上，并在最后一个字符的节点上记下这首歌。
 * 参数：trie —— 目标树；key —— 名字字符串；song —— 这首歌的地址。
 * 返回：成功 DS_OK；参数是 NULL 返回 DS_ERR_NULL；key 是空串返回 DS_ERR_INVALID_ARG；
 *       内存不够返回 DS_ERR_MEMORY。
 * 说明：节点分配失败时已建路径都是完整节点，下次插入可补齐；同一首歌重复插入保持幂等。
 */
DsStatus trie_insert(Trie *trie, const char *key, Song *song)
{
    TrieNode *cur;
    int i;

    if (trie == NULL || key == NULL || song == NULL) {
        return DS_ERR_NULL;
    }
    if (key[0] == '\0') {
        return DS_ERR_INVALID_ARG;
    }

    cur = trie->root;
    for (i = 0; key[i] != '\0'; ++i) {
        unsigned char ch = (unsigned char)key[i];
        TrieNode *child = find_child(cur, ch);

        if (child == NULL) {
            /* 这个字符还没有孩子：建一个新节点挂到孩子链最前面 */
            child = new_node(ch);
            if (child == NULL) {
                return DS_ERR_MEMORY;
            }
            child->next_sibling = cur->first_child;
            cur->first_child = child;
            trie->node_count++;
        }
        cur = child;
    }

    /* 名字走完，cur 就是最后一个字符的节点；已经记过这首歌就不再放第二遍 */
    for (i = 0; i < cur->songs.count; ++i) {
        if (cur->songs.items[i] == song) {
            return DS_OK;
        }
    }
    return song_list_push(&cur->songs, song);
}

/* 深度优先收集子树里的歌：先收当前节点 songs 里的，再对每个孩子递归。
 * 每次 push 都检查返回值，出错把错误码原样往上传。 */
static DsStatus collect_subtree(const TrieNode *node, SongList *out)
{
    int i;
    const TrieNode *child;
    DsStatus status;

    for (i = 0; i < node->songs.count; ++i) {
        status = song_list_push(out, node->songs.items[i]);
        if (status != DS_OK) {
            return status;
        }
    }
    for (child = node->first_child; child != NULL; child = child->next_sibling) {
        status = collect_subtree(child, out);
        if (status != DS_OK) {
            return status;
        }
    }
    return DS_OK;
}

/* 函数作用：把名字开头是 prefix 的歌，全部放进 out。
 * 参数：trie —— 目标树；prefix —— 要搜的开头几个字；
 *       out —— 已经创建好的 SongList，结果往里放。
 * 返回：成功 DS_OK（一首都没搜到也是 DS_OK）；参数是 NULL 返回 DS_ERR_NULL；
 *       prefix 是空串返回 DS_ERR_INVALID_ARG；放进 out 时内存不够返回 DS_ERR_MEMORY。
 * 说明：不去重，重复的歌由集成层用 visited 数组统一处理。
 */
DsStatus trie_prefix_search(const Trie *trie, const char *prefix, SongList *out)
{
    TrieNode *cur;
    int i;

    if (trie == NULL || prefix == NULL || out == NULL) {
        return DS_ERR_NULL;
    }
    if (prefix[0] == '\0') {
        return DS_ERR_INVALID_ARG;
    }

    /* 顺着 prefix 一个字符一个字符往下走 */
    cur = trie->root;
    for (i = 0; prefix[i] != '\0'; ++i) {
        cur = find_child(cur, (unsigned char)prefix[i]);
        if (cur == NULL) {
            /* 路径不存在：没有歌是这个开头，也算查询成功，out 保持不动 */
            return DS_OK;
        }
    }

    /* 走完 prefix 后，这个节点和它下面所有分支就是全部匹配的歌 */
    return collect_subtree(cur, out);
}

/* ==================================================================
 * 四、查询/统计
 * ==================================================================
 */

/* 函数作用：取一共有几个节点（已经写好，不用改）。
 * 参数：trie —— 目标树，可以是 NULL。
 * 返回：节点数量；trie 是 NULL 时返回 0。
 * 写的时候按下面步骤：
 * 1. 这个函数已经写好，不需要你修改。
 */
int trie_node_count(const Trie *trie)
{
    if (trie == NULL) {
        return 0;
    }
    return trie->node_count;
}
