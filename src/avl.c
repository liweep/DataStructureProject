/*
 * 文件：avl.c
 * 负责：M1（AVL 索引树）
 *
 * 这个文件做什么：
 *   按「发行日期」或「时长」给所有歌各排一棵会自动调整高度的树，
 *   支持两件事：按字段值加编号精确找一首、按区间一次取出一批（比如 2000 到 2010 年）。
 *
 * 阅读顺序：
 *   avl_create（建空树）-> avl_insert（插入并调整）-> avl_find（精确找）
 *   -> avl_range_query（区间取）-> avl_destroy（释放）。
 *   四种旋转单独拆在 rotate_left / rotate_right / rebalance 里，
 *   看 rebalance 的两个 if 分支就能对上文件下半部分说的四种歪法。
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
 * 二、只在本文件用的小工具
 * ==================================================================
 */

/* 取出这首歌在某个排序字段上的值。 */
static int song_key_value(const Song *song, SortKey key)
{
    if (key == SORT_KEY_DURATION) {
        return song->duration_sec;
    }
    return song->release_date;
}

/* 按「先比字段值、再比编号」比较两首歌。
 * 返回负数表示 a 排在 b 前面（更小），正数表示 a 更大，0 表示两者完全相同。
 */
static int compare_song(const Song *a, const Song *b, SortKey key)
{
    int value_a = song_key_value(a, key);
    int value_b = song_key_value(b, key);

    if (value_a < value_b) {
        return -1;
    }
    if (value_a > value_b) {
        return 1;
    }
    if (a->id < b->id) {
        return -1;
    }
    if (a->id > b->id) {
        return 1;
    }
    return 0;
}

/* 取节点高度；空节点（NULL）高度算 0，叶子节点高度是 1。 */
static int node_height(const AvlNode *node)
{
    if (node == NULL) {
        return 0;
    }
    return node->height;
}

/* 用两个孩子的高度重新算出自己的高度：高的那个加 1。 */
static void update_height(AvlNode *node)
{
    int left_height = node_height(node->left);
    int right_height = node_height(node->right);

    node->height = (left_height > right_height ? left_height : right_height) + 1;
}

/* 平衡因子 = 左边高度 - 右边高度。
 * 正常只可能是 -1、0、1；出现 2 或 -2 就说明歪了，需要转。
 */
static int balance_factor(const AvlNode *node)
{
    return node_height(node->left) - node_height(node->right);
}

/* 向右转：把左孩子提上来当新的根，自己变成它的右孩子。
 *
 *       node               new_root
 *       /     \            /       \
 *  new_root   C    ->    A        node
 *    /   \                        /    \
 *   A     B                      B      C
 *
 * 转完 node 和 new_root 的高度都变了，两个都要重算。
 */
static AvlNode *rotate_right(AvlNode *node)
{
    AvlNode *new_root = node->left;
    AvlNode *moved_subtree = new_root->right;

    new_root->right = node;
    node->left = moved_subtree;

    update_height(node);
    update_height(new_root);
    return new_root;
}

/* 向左转：把右孩子提上来当新的根，自己变成它的左孩子。方向和 rotate_right 相反。 */
static AvlNode *rotate_left(AvlNode *node)
{
    AvlNode *new_root = node->right;
    AvlNode *moved_subtree = new_root->left;

    new_root->left = node;
    node->right = moved_subtree;

    update_height(node);
    update_height(new_root);
    return new_root;
}

/* 把当前节点调整成平衡状态，返回调整后这一段的根。
 * 四种歪法在这里分成四个分支，和文件下半部分列的四条一一对应。
 */
static AvlNode *rebalance(AvlNode *node)
{
    int factor;

    if (node == NULL) {
        return NULL;
    }

    update_height(node);
    factor = balance_factor(node);

    if (factor > 1) {
        /* 左边比右边高 2 层。先看左孩子是往哪边歪。 */
        if (balance_factor(node->left) < 0) {
            /* 情况 3：左孩子的右边更高，先对左孩子左转，再对自己右转。 */
            node->left = rotate_left(node->left);
        }
        /* 情况 1：左孩子的左边更高，直接对自己右转。 */
        return rotate_right(node);
    }

    if (factor < -1) {
        /* 右边比左边高 2 层。先看右孩子是往哪边歪。 */
        if (balance_factor(node->right) > 0) {
            /* 情况 4：右孩子的左边更高，先对右孩子右转，再对自己左转。 */
            node->right = rotate_right(node->right);
        }
        /* 情况 2：右孩子的右边更高，直接对自己左转。 */
        return rotate_left(node);
    }

    return node;
}

/* 后序释放：先放左子树，再放右子树，最后放自己。
 * 必须把自己放到最后，因为左右孩子的地址就存在自己身上，先放自己就找不到了。
 */
static void destroy_subtree(AvlNode *node)
{
    if (node == NULL) {
        return;
    }

    destroy_subtree(node->left);
    destroy_subtree(node->right);
    free(node);
}

/* 递归插入：把 song 放进以 node 为根的这一段，返回插入并调整后的新根。
 * 成功、重复、内存不够三种结果都通过 status 带回去；
 * 一旦 status 变成错误，后续递归直接原样返回，不再往下走。
 */
static AvlNode *insert_node(AvlNode *node, Song *song, SortKey key, int *size,
                            DsStatus *status)
{
    int cmp;

    if (*status != DS_OK) {
        return node;
    }

    if (node == NULL) {
        AvlNode *new_node = (AvlNode *)malloc(sizeof(AvlNode));

        if (new_node == NULL) {
            *status = DS_ERR_MEMORY;
            return NULL;
        }

        new_node->song = song;
        new_node->height = 1;
        new_node->left = NULL;
        new_node->right = NULL;
        (*size)++;
        return new_node;
    }

    cmp = compare_song(song, node->song, key);
    if (cmp < 0) {
        node->left = insert_node(node->left, song, key, size, status);
    } else if (cmp > 0) {
        node->right = insert_node(node->right, song, key, size, status);
    } else {
        /* 字段值和编号都一样，说明这首歌已经在这棵树里，不再插第二遍。 */
        *status = DS_ERR_DUPLICATE;
        return node;
    }

    return rebalance(node);
}

/* 中序收集：按「左 - 自己 - 右」的顺序把落在 [low, high] 里的歌放进 out。
 * 中序天然保证字段值从小到大，所以 out 里也是升序。
 * 同时做剪枝：当前值比 low 小就跳过左边，比 high 大就跳过右边。
 */
static DsStatus collect_range(const AvlNode *node, SortKey key, int low, int high,
                              SongList *out)
{
    DsStatus status;
    int value;

    if (node == NULL) {
        return DS_OK;
    }

    value = song_key_value(node->song, key);

    /* 当前值大于 low，左边才可能有落在区间里的；否则左边全是更小的，不用看。 */
    if (value > low) {
        status = collect_range(node->left, key, low, high, out);
        if (status != DS_OK) {
            return status;
        }
    }

    /* 落在闭区间里就收下这一首。 */
    if (value >= low && value <= high) {
        status = song_list_push(out, node->song);
        if (status != DS_OK) {
            return status;
        }
    }

    /* 当前值小于 high，右边才可能有落在区间里的。 */
    if (value < high) {
        status = collect_range(node->right, key, low, high, out);
        if (status != DS_OK) {
            return status;
        }
    }

    return DS_OK;
}

/* ==================================================================
 * 三、创建和释放
 * ==================================================================
 */

/* 函数作用：创建一棵空树，并定好它按哪个字段排序。
 * 参数：key —— 排序字段，只能是 SORT_KEY_RELEASE_DATE 或 SORT_KEY_DURATION。
 * 返回：成功返回新树的地址；key 不认识或内存不够返回 NULL。
 * 实现说明：
 *   先挡掉不认识的 key，再申请树本体；三个字段按空树的样子填好。
 */
AvlTree *avl_create(SortKey key)
{
    AvlTree *tree;

    if (key != SORT_KEY_RELEASE_DATE && key != SORT_KEY_DURATION) {
        return NULL;
    }

    tree = (AvlTree *)malloc(sizeof(AvlTree));
    if (tree == NULL) {
        return NULL;
    }

    tree->root = NULL;
    tree->size = 0;
    tree->key = key;
    return tree;
}

/* 函数作用：把整棵树连同所有节点都释放掉。
 * 参数：tree —— 要释放的树，可以是 NULL。
 * 返回：无。
 * 实现说明：
 *   节点交给 destroy_subtree 后序释放，最后再放树本体。
 *   节点里的 Song 是别处申请的，一首都不能在这里 free。
 */
void avl_destroy(AvlTree *tree)
{
    if (tree == NULL) {
        return;
    }

    destroy_subtree(tree->root);
    free(tree);
}

/* ==================================================================
 * 四、核心操作
 * ==================================================================
 */

/* 函数作用：把一首歌按排序字段插进树里，插完顺手把树调整平衡。
 * 参数：tree —— 目标树；song —— 要插入的歌曲地址。
 * 返回：成功 DS_OK；参数是 NULL 返回 DS_ERR_NULL；
 *       字段值和编号都相同的歌已经存在则返回 DS_ERR_DUPLICATE；内存不够返回 DS_ERR_MEMORY。
 * 实现说明：
 *   递归插入把「往下找位置」和「往回更新高度、做旋转」合在一趟里完成：
 *   每层先按 (字段值, id) 决定往左还是往右，从空位建出新节点；
 *   返回上一层时 rebalance 会重算高度并按需旋转。
 *   size 只在真正建出新节点时加 1，重复或失败都不加。
 */
DsStatus avl_insert(AvlTree *tree, Song *song)
{
    DsStatus status = DS_OK;

    if (tree == NULL || song == NULL) {
        return DS_ERR_NULL;
    }

    tree->root = insert_node(tree->root, song, tree->key, &tree->size, &status);
    return status;
}

/* 函数作用：按字段值和编号精确找一首歌。
 * 参数：tree —— 要找的树；key_value —— 字段的值；
 *       song_id —— 歌曲编号，用来区分字段值相同的歌。
 * 返回：找到返回那首歌的地址（只保存地址，调用方不要 free）；
 *       没找到或 tree 是 NULL 返回 NULL。
 * 实现说明：
 *   和插入走同一条比较规则：先比字段值，值相等再比编号，
 *   一路往下走，走到空还没命中就是没有这首歌。
 */
Song *avl_find(const AvlTree *tree, int key_value, int song_id)
{
    const AvlNode *current;

    if (tree == NULL) {
        return NULL;
    }

    current = tree->root;
    while (current != NULL) {
        int value = song_key_value(current->song, tree->key);

        if (key_value < value) {
            current = current->left;
        } else if (key_value > value) {
            current = current->right;
        } else if (song_id < current->song->id) {
            current = current->left;
        } else if (song_id > current->song->id) {
            current = current->right;
        } else {
            return current->song;
        }
    }

    return NULL;
}

/* 函数作用：把字段值落在 [low, high] 里的歌，按字段值从小到大放进 out。
 * 参数：tree —— 要找的树；low / high —— 闭区间的两头；
 *       out —— 已经创建好的 SongList，结果一首首放进去。
 * 返回：成功 DS_OK（一首都没找到也是 DS_OK）；tree 或 out 是 NULL 返回 DS_ERR_NULL；
 *       low > high 返回 DS_ERR_INVALID_ARG；放进 out 时内存不够返回 DS_ERR_MEMORY。
 * 实现说明：
 *   参数检查完就交给 collect_range 做中序遍历，
 *   每 push 一次都看返回值，push 失败就把错误码原样往上带。
 */
DsStatus avl_range_query(const AvlTree *tree, int low, int high, SongList *out)
{
    if (tree == NULL || out == NULL) {
        return DS_ERR_NULL;
    }
    if (low > high) {
        return DS_ERR_INVALID_ARG;
    }

    return collect_range(tree->root, tree->key, low, high, out);
}

/* ==================================================================
 * 五、查询/统计
 * ==================================================================
 */

/* 函数作用：取树里一共有几首歌。
 * 参数：tree —— 目标树，可以是 NULL。
 * 返回：歌的数量；tree 是 NULL 时返回 0。
 */
int avl_size(const AvlTree *tree)
{
    if (tree == NULL) {
        return 0;
    }
    return tree->size;
}
