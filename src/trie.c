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

/* 函数作用：创建一棵只有根节点的空 Trie。
 * 参数：无。
 * 返回：成功返回新树的地址；内存不够返回 NULL。
 * 写的时候按下面步骤：
 * 1. malloc 一个 Trie，失败返回 NULL。
 * 2. malloc 一个根节点：ch 存 '\0'，first_child 和 next_sibling 都置 NULL。
 * 3. 对根节点的 songs 调一次 song_list_init（这里一开始是空的）。
 * 4. 第 3 步失败要把根节点和 Trie 都 free 掉，再返回 NULL。
 * 5. node_count 置 1（根节点也算一个），返回新树的地址。
 * 写完把下面的占位 return 删掉。
 */
Trie *trie_create(void)
{
    return NULL;
}

/* 函数作用：把整棵树连同所有节点都释放掉。
 * 参数：trie —— 要释放的树，可以是 NULL。
 * 返回：无。
 * 写的时候按下面步骤：
 * 1. trie 是 NULL 就直接返回。
 * 2. 递归函数你自己加一个（只在本文件用，别留成没人调用的空函数）来放节点，思路是：
 *    a) 先把这个节点下面每一棵子树都放干净：
 *       从 first_child 开始，顺着 next_sibling 一个个往后走，每个都递归进去，一个不漏；
 *    b) 孩子都放完了，先 song_list_free(&node->songs)（只放数组，不放 Song），
 *       再 free 这个节点。
 * 3. 节点里的 Song 不要 free，这里只放节点和节点上的列表。
 * 4. 根节点也这样放完，最后 free(trie)。
 * 写完把下面的空实现删掉。
 */
void trie_destroy(Trie *trie)
{
    if (trie == NULL) {
        return;
    }
    /* 这里还差：从根节点开始递归放掉所有节点，再放树本体。 */
}

/* ==================================================================
 * 三、核心操作
 * ==================================================================
 */

/* 函数作用：把一个名字（歌名或歌手）逐字符挂到树上，并在最后一个字符的节点上记下这首歌。
 * 参数：trie —— 目标树；key —— 名字字符串；song —— 这首歌的地址。
 * 返回：成功 DS_OK；参数是 NULL 返回 DS_ERR_NULL；key 是空串返回 DS_ERR_INVALID_ARG；
 *       内存不够返回 DS_ERR_MEMORY。
 * 写的时候按下面步骤：
 * 1. trie、key、song 里有 NULL 就返回 DS_ERR_NULL；key[0] 是 '\0' 返回 DS_ERR_INVALID_ARG。
 * 2. 准备一个 cur 指针从 trie->root 开始，再准备一个下标 i = 0。
 * 3. 对 key 里的每个字符重复下面两步：
 *    a) 比较时用 (unsigned char)key[i] 转一下，避免中文字符被当成负数。
 *    b) 在 cur 的孩子链里找这个字符：
 *       找到就把 cur 挪过去；
 *       没找到就 malloc 一个新节点（ch 存这个字符、两个指针置 NULL、
 *       先对它调 song_list_init），把它接进孩子链，node_count 加 1，再挪过去。
 * 4. 名字走完以后 cur 就是最后那个节点。先顺着它的 songs 查一遍，
 *    已经记过这首歌就别再放第二遍。
 * 5. 没有重复就 song_list_push(&cur->songs, song)，push 返回什么就返回什么。
 * 写完把下面的占位 return 删掉。
 */
DsStatus trie_insert(Trie *trie, const char *key, Song *song)
{
    (void)trie;
    (void)key;
    (void)song;
    return DS_ERR_INVALID_ARG;
}

/* 函数作用：把名字开头是 prefix 的歌，全部放进 out。
 * 参数：trie —— 目标树；prefix —— 要搜的开头几个字；
 *       out —— 已经创建好的 SongList，结果往里放。
 * 返回：成功 DS_OK（一首都没搜到也是 DS_OK）；参数是 NULL 返回 DS_ERR_NULL；
 *       prefix 是空串返回 DS_ERR_INVALID_ARG；放进 out 时内存不够返回 DS_ERR_MEMORY。
 * 写的时候按下面步骤：
 * 1. 三个参数里有 NULL 返回 DS_ERR_NULL；prefix[0] 是 '\0' 返回 DS_ERR_INVALID_ARG。
 * 2. 从根节点开始，用 (unsigned char) 转一下，顺着 prefix 一个字符一个字符往下走。
 *    中途某个字符找不到孩子，说明没有一首歌是这个开头，直接返回 DS_OK，out 不动。
 * 3. 走完 prefix 后站着的那个节点，它自己和它下面所有分支就是全部匹配的歌。
 * 4. 递归函数你自己加一个（只在本文件用）沿着每个分支往下找：
 *    a) 先把当前节点 songs 里的歌一首首 song_list_push 进 out；
 *    b) 再对它的每个孩子递归进去（同样是先 first_child，再顺着 next_sibling 走）。
 * 5. 每次 push 都要看返回值，不是 DS_OK 就一路往上返回这个错误码。
 * 6. 重复的歌不用在这里处理，集成层用一个 visited 数组统一去重。
 * 写完把下面的占位 return 删掉。
 */
DsStatus trie_prefix_search(const Trie *trie, const char *prefix, SongList *out)
{
    (void)trie;
    (void)prefix;
    (void)out;
    return DS_ERR_INVALID_ARG;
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
