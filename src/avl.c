/*
 * 文件：avl.c
 * 负责：M1（AVL 索引树）
 *
 * 这个文件做什么：
 *   按「发行日期」或「时长」给所有歌各排一棵会自动调整高度的树，
 *   支持两件事：按字段值加编号精确找一首、按区间一次取出一批（比如 2000 到 2010 年）。
 *
 * 建议先写哪个函数：
 *   avl_create（建空树）-> avl_insert（插入并调整）-> avl_find（精确找）
 *   -> avl_range_query（区间取）-> avl_destroy（释放）。
 */
#include "avl.h"

#include <stddef.h>
#include <stdlib.h>

/* 树节点：song 只保存地址，不负责释放歌曲本体。 */
typedef struct AvlNode {
    Song *song;
    int height;                 /* 叶子是 1，空（NULL）是 0 */
    struct AvlNode *left;
    struct AvlNode *right;
} AvlNode;

/* 树本体：root 是树根，size 是歌的个数，key 决定这棵树按哪个字段排序。 */
struct AvlTree {
    AvlNode *root;
    int size;
    SortKey key;
};

/* ==================================================================
 * 一、数据怎么存
 * ==================================================================
 *
 * 一句话：AVL 是一棵会自动调整高度的二叉搜索树，避免一边太长。
 *
 * 「二叉搜索树」的意思是：每个节点左边的都比它小，右边的都比它大。
 * 所以找一首歌不用从头翻到尾，一路往下比几次就能到底。
 *
 * 两首歌谁大谁小，先比字段值再比编号：
 *   第一步：比排序字段。key 是 SORT_KEY_RELEASE_DATE 就比 release_date，
 *           是 SORT_KEY_DURATION 就比 duration_sec。
 *   第二步：字段值一样，再比 song->id。这样每首歌在树里的位置都是唯一的。
 *
 * AvlNode 里每个字段：
 *   song:   这首歌的地址（只保存地址，不负责释放）。
 *   height: 这个节点的高度。高度 = 从它往下走到最远叶子的层数；
 *           空（NULL）算 0，叶子自己算 1。
 *   left:   左孩子，整棵左子树里的歌都比它小。
 *   right:  右孩子，整棵右子树里的歌都比它大。
 *
 * AvlTree 本体：
 *   root: 这棵树的树根，空树时是 NULL。
 *   size: 树里一共放了几首歌。
 *   key:  这棵树统一按哪个字段排序，建树时定好，之后不再改。
 *
 * 什么时候需要调整：
 *   插完一个新节点后，从下往上给每个节点算一次「左边高度 - 右边高度」。
 *   如果某个节点算出来是 2 或 -2，也就是左边比右边高 2 层、或者右边比左边高 2 层，
 *   这棵树就歪了，要转一下把它拉回中间。
 *
 * 四种歪的方向，用直白的话说：
 *   1) 左边高，而且左边孩子的左边还更高（一路往左歪）：
 *      对这个节点「向右转」一次。
 *   2) 右边高，而且右边孩子的右边还更高（一路往右歪）：
 *      对这个节点「向左转」一次。
 *   3) 左边高，但左边孩子的右边更高（先往左长、再往右拐）：
 *      分两步，先对左孩子「向左转」，再对自己「向右转」。
 *   4) 右边高，但右边孩子的左边更高（先往右长、再往左拐）：
 *      分两步，先对右孩子「向右转」，再对自己「向左转」。
 *
 * 小例子（数字当成排序字段的值）：
 *   依次插入 10、20、30：10 的右边是 20，20 的右边是 30，一路往右歪。
 *   对 10 向左转一次，变成 20 当根、10 在左、30 在右，两边就一样高了。
 *
 * 转完记得把被转的两个节点的 height 重新算一遍。
 */

/* ==================================================================
 * 二、创建和释放
 * ==================================================================
 */

/* 函数作用：创建一棵空树，并定好它按哪个字段排序。
 * 参数：key —— 排序字段，只能是 SORT_KEY_RELEASE_DATE 或 SORT_KEY_DURATION。
 * 返回：成功返回新树的地址；key 不认识或内存不够返回 NULL。
 * 写的时候按下面步骤：
 * 1. 先检查 key 是不是上面那两个合法值，不是就返回 NULL。
 * 2. 用 malloc 申请一个 AvlTree，失败返回 NULL。
 * 3. 把 root 置 NULL、size 置 0、把 key 存进去。
 * 4. 返回这个新树的地址。
 * 写完把下面的占位 return 删掉。
 */
AvlTree *avl_create(SortKey key)
{
    (void)key;
    return NULL;
}

/* 函数作用：把整棵树连同所有节点都释放掉。
 * 参数：tree —— 要释放的树，可以是 NULL。
 * 返回：无。
 * 写的时候按下面步骤：
 * 1. tree 是 NULL 就直接返回。
 * 2. 递归函数你自己加一个（只在本文件用，不要留成没人调用的空函数）来放节点，
 *    顺序是：先释放左，再释放右，最后释放自己。
 *    为什么自己最后放：自己的地址就存在当前节点里，先放自己就找不到两个孩子了。
 * 3. 节点里的 Song 不要 free，这里只放节点。
 * 4. 所有节点都放完，最后 free(tree) 放树本体。
 * 写完把下面的空实现删掉。
 */
void avl_destroy(AvlTree *tree)
{
    if (tree == NULL) {
        return;
    }
    /* 这里还差：放掉所有节点，再放树本体。 */
}

/* ==================================================================
 * 三、核心操作
 * ==================================================================
 */

/* 函数作用：把一首歌按排序字段插进树里，插完顺手把树调整平衡。
 * 参数：tree —— 目标树；song —— 要插入的歌曲地址。
 * 返回：成功 DS_OK；参数是 NULL 返回 DS_ERR_NULL；
 *       字段值和编号都相同的歌已经存在则返回 DS_ERR_DUPLICATE；内存不够返回 DS_ERR_MEMORY。
 * 写的时候按下面步骤：
 * 1. tree 或 song 是 NULL，返回 DS_ERR_NULL。
 * 2. 从 root 开始往下走，每走一步都比一次（先比字段值再比 id）：
 *    比当前节点小就往 left 走，大就往 right 走。
 * 3. 如果字段值和 id 都一样，说明这首歌已经在这棵树里了，
 *    不要再插一遍，直接返回 DS_ERR_DUPLICATE，原来的节点不动。
 * 4. 走到空位（NULL）时，malloc 一个新节点：
 *    song 存进去，height 填 1，left 和 right 都置 NULL，size 加 1。
 * 5. 往回走的时候，把路上每个节点的 height 重算一遍：
 *    height = 两个孩子里高的那个 + 1（空孩子算 0）。
 * 6. 每回一层都算一次「左边高度 - 右边高度」，得到 2 或 -2 就按文件开头说的
 *    四种情况转一次；转完这两个节点的 height 也要重新算。
 * 7. 全部完成返回 DS_OK；中途 malloc 失败返回 DS_ERR_MEMORY。
 * 写完把下面的占位 return 删掉。
 */
DsStatus avl_insert(AvlTree *tree, Song *song)
{
    (void)tree;
    (void)song;
    return DS_ERR_INVALID_ARG;
}

/* 函数作用：按字段值和编号精确找一首歌。
 * 参数：tree —— 要找的树；key_value —— 字段的值；
 *       song_id —— 歌曲编号，用来区分字段值相同的歌。
 * 返回：找到返回那首歌的地址（只保存地址，调用方不要 free）；
 *       没找到或 tree 是 NULL 返回 NULL。
 * 写的时候按下面步骤：
 * 1. tree 是 NULL 返回 NULL。
 * 2. 从 root 开始重复下面三步，直到走到空：
 *    先比字段值，比它小就往 left 走，大就往 right 走；
 *    字段值相等时再比 song->id，相等就是找到了。
 * 3. 找到就返回节点里的 song；走到空还没找到就返回 NULL。
 * 写完把下面的占位 return 删掉。
 */
Song *avl_find(const AvlTree *tree, int key_value, int song_id)
{
    (void)tree;
    (void)key_value;
    (void)song_id;
    return NULL;
}

/* 函数作用：把字段值落在 [low, high] 里的歌，按字段值从小到大放进 out。
 * 参数：tree —— 要找的树；low / high —— 闭区间的两头；
 *       out —— 已经创建好的 SongList，结果一首首放进去。
 * 返回：成功 DS_OK（一首都没找到也是 DS_OK）；tree 或 out 是 NULL 返回 DS_ERR_NULL；
 *       low > high 返回 DS_ERR_INVALID_ARG；放进 out 时内存不够返回 DS_ERR_MEMORY。
 * 写的时候按下面步骤：
 * 1. 先检查参数：tree 或 out 是 NULL 返回 DS_ERR_NULL；low > high 返回 DS_ERR_INVALID_ARG。
 * 2. 递归函数你自己加一个（只在本文件用），按「左边 - 自己 - 右边」的顺序走，
 *    这样放进 out 的顺序天然就是从字段值小到大。
 * 3. 走的时候顺便省点力气：
 *    当前值比 low 还小，说明左边全是更小的、都不用看，只往右走；
 *    当前值比 high 还大，就只往左走。
 * 4. 当前值在区间里：先把左边走完，再 song_list_push(out, song)，最后走右边。
 * 5. 每次 push 都要看返回值，不是 DS_OK 就一路往上返回这个错误码。
 * 6. 一首都没找到也返回 DS_OK，out 保持空着。
 * 写完把下面的占位 return 删掉。
 */
DsStatus avl_range_query(const AvlTree *tree, int low, int high, SongList *out)
{
    (void)tree;
    (void)low;
    (void)high;
    (void)out;
    return DS_ERR_INVALID_ARG;
}

/* ==================================================================
 * 四、查询/统计
 * ==================================================================
 */

/* 函数作用：取树里一共有几首歌（已经写好，不用改）。
 * 参数：tree —— 目标树，可以是 NULL。
 * 返回：歌的数量；tree 是 NULL 时返回 0。
 * 写的时候按下面步骤：
 * 1. 这个函数已经写好，不需要你修改。
 */
int avl_size(const AvlTree *tree)
{
    if (tree == NULL) {
        return 0;
    }
    return tree->size;
}
