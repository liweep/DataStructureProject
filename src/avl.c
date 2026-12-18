// 实现 (3) 按发行时间或时长区间查询
// 【本人自研实现，禁止调包】负责人：利亿林　学号：036254137
//
// 文件说明：AVL 平衡二叉搜索树
//   用途：按「发行日期」或「时长」给所有歌建一棵有序索引，
//         支持两种查询：按 (字段值, 编号) 精确找一首；按字段区间一次取一批。
//   为什么用它：普通二叉搜索树遇到有序数据会退化成一条链，查找变慢；
//               AVL 每插入一个节点就检查左右高度差，偏了就转一下，保证树始终接近平衡。
//   复杂度：查找、插入、区间查询都是 O(log n)，n 为歌曲数量。

#include "avl.h"

#include <stddef.h>
#include <stdlib.h>



// ================= 利亿林负责的函数 ====================
AvlTree *avl_create(SortKey key);
void avl_destroy(AvlTree *tree);
Song *avl_find(const AvlTree *tree, int key_value, int song_id);
DsStatus avl_range_query(const AvlTree *tree, int low, int high, SongList *out);
// ======================================================



// 树节点：每个节点代表一首歌，同时是左右子树的连接点
typedef struct AvlNode {
    Song *song;             // 指向 songs 数组里的那首歌；只借用，不负责释放
    int height;             // 节点高度：叶子是 1，空（NULL）是 0
    struct AvlNode *left;   // 左孩子：它那一整棵子树里的歌都比当前小
    struct AvlNode *right;  // 右孩子：它那一整棵子树里的歌都比当前大
} AvlNode;

// 树本体：记录根、规模、以及这棵树按哪个字段排序
struct AvlTree {
    AvlNode *root;          // 根节点；空树时为 NULL
    int size;               // 已经插入了多少首歌
    SortKey key;            // 排序字段：SORT_KEY_RELEASE_DATE 或 SORT_KEY_DURATION
};

// ---------------------------------------------------------------
// 取出用于比较的字段值
//   为什么单独写一个函数：插入、查找、区间查询都要取字段值，
//   集中在一处，以后要换排序字段只改这里。
// ---------------------------------------------------------------
static int song_key_value(const Song *song, SortKey key)
{
    if (key == SORT_KEY_DURATION) {
        return song->duration_sec;      // 按时长建树：拿时长比大小
    }
    return song->release_date;          // 按日期建树：拿 8 位日期比大小
}

// ---------------------------------------------------------------
// 复合键比较：先比字段值，相等再比编号
//   为什么要比编号：同一天发行、时长也相同的歌很常见，
//   如果只比字段值，两首歌会被判成「相等」，其中一首就插不进树里。
//   加上编号后，(字段值, 编号) 一定唯一，每首歌都有确定位置。
//   返回值：负数表示 a 排在前面，正数表示 b 排在前面，0 表示完全相同。
// ---------------------------------------------------------------
static int compare_song(const Song *a, const Song *b, SortKey key)
{
    int value_a = song_key_value(a, key);   // a 的字段值
    int value_b = song_key_value(b, key);   // b 的字段值

    if (value_a < value_b) {    // 字段值小，a 在左
        return -1;
    }
    if (value_a > value_b) {    // 字段值大，a 在右
        return 1;
    }
    if (a->id < b->id) {        // 字段值相同，比编号
        return -1;
    }
    if (a->id > b->id) {
        return 1;
    }
    return 0;                   // 字段值和编号都一样，认定是同一首
}

// 取节点高度；空节点没有高度，按 0 算，这样左右高度可以直接相减
static int node_height(const AvlNode *node)
{
    if (node == NULL) {
        return 0;
    }
    return node->height;
}

// 重算节点高度：两个孩子里高的那个，再加 1（算上自己这一层）
static void update_height(AvlNode *node)
{
    int left_height = node_height(node->left);
    int right_height = node_height(node->right);

    node->height = (left_height > right_height ? left_height : right_height) + 1;
}

// 平衡因子 = 左高度 - 右高度
//   0   两边一样高
//   1   左边高一层，还算平衡
//  -1   右边高一层，还算平衡
//   2 或 -2  差了两层，必须旋转
static int balance_factor(const AvlNode *node)
{
    return node_height(node->left) - node_height(node->right);
}

// ---------------------------------------------------------------
// 右旋：解决「左边太高」
//   把左孩子提上来当新根，原根下沉成它的右孩子；
//   左孩子原来的右子树，改挂到原根的左边（位置大小关系仍然成立）。
//   旋转后两个节点的高度都变了，都要重算。
// ---------------------------------------------------------------
static AvlNode *rotate_right(AvlNode *node)
{
    AvlNode *new_root = node->left;             // 左孩子将成为新根
    AvlNode *moved_subtree = new_root->right;   // 这块子树要搬家

    new_root->right = node;                     // 原根变成新根的右孩子
    node->left = moved_subtree;                 // 搬过来的子树挂到原根左边

    update_height(node);                        // 先更新下沉的原根
    update_height(new_root);                    // 再更新上升的新根
    return new_root;                            // 返回新的子树根
}

// 左旋：解决「右边太高」，与右旋完全对称
static AvlNode *rotate_left(AvlNode *node)
{
    AvlNode *new_root = node->right;            // 右孩子将成为新根
    AvlNode *moved_subtree = new_root->left;    // 这块子树要搬家

    new_root->left = node;                      // 原根变成新根的左孩子
    node->right = moved_subtree;                // 搬过来的子树挂到原根右边

    update_height(node);
    update_height(new_root);
    return new_root;
}

// ---------------------------------------------------------------
// 再平衡：插入回溯到每一层时调用，根据平衡因子决定转不转
//   四种失衡形态：
//     左边高，且左孩子的左边更高  → LL，对当前节点右旋一次
//     左边高，但左孩子的右边更高  → LR，先左旋左孩子，再右旋自己
//     右边高，且右孩子的右边更高  → RR，对当前节点左旋一次
//     右边高，但右孩子的左边更高  → RL，先右旋右孩子，再左旋自己
// ---------------------------------------------------------------
static AvlNode *rebalance(AvlNode *node)
{
    int factor;

    if (node == NULL) {
        return NULL;
    }

    update_height(node);            // 孩子可能变了，先重算自己的高度
    factor = balance_factor(node);  // 再看偏了多少

    if (factor > 1) {                           // 左边高了
        if (balance_factor(node->left) < 0) {   // LR：左孩子右边高，先把它转正
            node->left = rotate_left(node->left);
        }
        return rotate_right(node);              // LL 或修正后的 LR：右旋
    }

    if (factor < -1) {                              // 右边高了
        if (balance_factor(node->right) > 0) {      // RL：右孩子左边高，先把它转正
            node->right = rotate_right(node->right);
        }
        return rotate_left(node);                   // RR 或修正后的 RL：左旋
    }

    return node;    // 平衡因子在 -1..1 之间，不用动
}

// ---------------------------------------------------------------
// 后序释放整棵子树：先放左、再放右、最后放自己
//   为什么自己最后放：自己的地址就在当前节点里，
//   先放掉自己就找不到两个孩子了。
//   只释放节点，节点里的 Song 由 song.c 统一释放。
// ---------------------------------------------------------------
static void destroy_subtree(AvlNode *node)
{
    if (node == NULL) {
        return;
    }

    destroy_subtree(node->left);
    destroy_subtree(node->right);
    free(node);
}

// ---------------------------------------------------------------
// 递归插入内部实现
//   参数 status 是「错误码的出口」：中途失败时把错误码写进去，
//   外层调用者据此判断成功与否。
//   返回新的子树根，交给上一层接回去。
// ---------------------------------------------------------------
static AvlNode *insert_node(AvlNode *node, Song *song, SortKey key, int *size,
                            DsStatus *status)
{
    int cmp;

    if (*status != DS_OK) {     // 上层已经出错，不再继续往下做
        return node;
    }

    if (node == NULL) {         // 走到空位，这里就是新节点的位置
        AvlNode *new_node = (AvlNode *)malloc(sizeof(AvlNode));

        if (new_node == NULL) {
            *status = DS_ERR_MEMORY;    // 内存不够，上报错误
            return NULL;
        }

        new_node->song = song;
        new_node->height = 1;           // 新节点自己是叶子，高度为 1
        new_node->left = NULL;
        new_node->right = NULL;
        (*size)++;                      // 树里的歌多了一首
        return new_node;
    }

    cmp = compare_song(song, node->song, key);
    if (cmp < 0) {              // 新歌更小，往左子树插
        node->left = insert_node(node->left, song, key, size, status);
    } else if (cmp > 0) {       // 新歌更大，往右子树插
        node->right = insert_node(node->right, song, key, size, status);
    } else {                    // 完全相同的歌，不再重复插入
        *status = DS_ERR_DUPLICATE;
        return node;
    }

    return rebalance(node);     // 插入完成后回溯，逐层检查并平衡
}

// ---------------------------------------------------------------
// 递归收集中序结果：左子树 → 自己 → 右子树
//   为什么这个顺序：二叉搜索树的性质决定「左 < 自己 < 右」，
//   按中序走一遍，结果天然是从小到大排好的，不用再排序。
//   剪枝：当前值比下界还小，左子树全是更小的，整棵跳过；
//         当前值比上界还大，右子树全是更大的，整棵跳过。
// ---------------------------------------------------------------
static DsStatus collect_range(const AvlNode *node, SortKey key, int low, int high,
                              SongList *out)
{
    DsStatus status;
    int value;

    if (node == NULL) {         // 空子树，没有东西可收
        return DS_OK;
    }

    value = song_key_value(node->song, key);    // 当前节点的字段值

    if (value > low) {          // 左边可能还有落在区间里的，进去看看
        status = collect_range(node->left, key, low, high, out);
        if (status != DS_OK) {
            return status;      // 一路往上把错误码带回
        }
    }

    if (value >= low && value <= high) {    // 当前节点在区间内，收进结果
        status = song_list_push(out, node->song);
        if (status != DS_OK) {
            return status;
        }
    }

    if (value < high) {         // 右边可能还有落在区间里的，进去看看
        status = collect_range(node->right, key, low, high, out);
        if (status != DS_OK) {
            return status;
        }
    }

    return DS_OK;
}

// ===== 【利亿林负责的函数】 =====
// 功能：创建一棵空 AVL 树，并记住按哪个字段排序
// 输入：key —— 排序字段（发行日期 / 时长）
// 输出：新树地址；参数不认识或内存不足时返回 NULL
// 步骤：校验字段 → 申请树本体 → 根置空、规模清零 → 记下排序字段
AvlTree *avl_create(SortKey key)
{
    AvlTree *tree;

    if (key != SORT_KEY_RELEASE_DATE && key != SORT_KEY_DURATION) { // 只接受两种合法字段
        return NULL;
    }

    tree = (AvlTree *)malloc(sizeof(AvlTree));  // 申请树本体
    if (tree == NULL) {
        return NULL;                            // 内存不足
    }

    tree->root = NULL;      // 还没有任何节点
    tree->size = 0;         // 一首歌都没插
    tree->key = key;        // 记下排序字段，插入和查找都要用它
    return tree;
}

// ===== 【利亿林负责的函数】 =====
// 功能：释放整棵树
// 输入：tree —— 目标树，可以是 NULL
// 输出：无
// 注意：只释放节点和树本体，Song 本体由 song.c 统一释放
void avl_destroy(AvlTree *tree)
{
    if (tree == NULL) {     // 允许传空句柄，直接返回
        return;
    }

    destroy_subtree(tree->root);    // 后序释放所有节点
    free(tree);                     // 最后释放树本体
}

// 功能：插入一首歌
// 输入：tree —— 目标树；song —— 要插入的歌（借用指针）
// 输出：DS_OK / DS_ERR_NULL / DS_ERR_DUPLICATE / DS_ERR_MEMORY
// 实现：真正的递归插入在 insert_node 里，这里只做参数校验和入口转发
DsStatus avl_insert(AvlTree *tree, Song *song)
{
    DsStatus status = DS_OK;

    if (tree == NULL || song == NULL) {     // 参数校验
        return DS_ERR_NULL;
    }

    tree->root = insert_node(tree->root, song, tree->key, &tree->size, &status);
    return status;                          // 把内部产生的错误码原样带回
}

// ===== 【利亿林负责的函数】 =====
// 功能：按 (字段值, 编号) 精确查找一首歌
// 输入：tree —— 目标树；key_value —— 字段值；song_id —— 歌曲编号
// 输出：找到返回歌曲指针（借用，不要释放）；没找到或树为空返回 NULL
// 步骤：
//   1. 从根开始，一路往下比；
//   2. 先比字段值：小就往左、大就往右；
//   3. 字段值相等时再比编号，编号也相等就是找到了；
//   4. 走到空位还没命中，说明树里没有这首。
Song *avl_find(const AvlTree *tree, int key_value, int song_id)
{
    const AvlNode *current;

    if (tree == NULL) {     // 空句柄直接返回空
        return NULL;
    }

    current = tree->root;   // 从根节点出发
    while (current != NULL) {
        int value = song_key_value(current->song, tree->key);   // 当前节点的字段值

        if (key_value < value) {            // 目标值小，去左子树
            current = current->left;
        } else if (key_value > value) {     // 目标值大，去右子树
            current = current->right;
        } else if (song_id < current->song->id) {   // 字段值相同，接着比编号
            current = current->left;
        } else if (song_id > current->song->id) {
            current = current->right;
        } else {                            // 字段值和编号都相等，命中
            return current->song;
        }
    }

    return NULL;    // 走到空位，说明不存在
}

// ===== 【利亿林负责的函数】 =====
// 功能：取出字段值落在 [low, high] 闭区间内的所有歌，按字段值升序放进 out
// 输入：tree —— 目标树；low / high —— 区间两端；out —— 已经建好的结果列表
// 输出：DS_OK（一首都没找到也算成功）/ DS_ERR_NULL / DS_ERR_INVALID_ARG
// 步骤：
//   1. 先校验参数，区间颠倒直接判非法；
//   2. 交给中序遍历收集，途中用上下界剪枝，跳掉不可能命中的整棵子树。
DsStatus avl_range_query(const AvlTree *tree, int low, int high, SongList *out)
{
    if (tree == NULL || out == NULL) {      // 参数校验
        return DS_ERR_NULL;
    }
    if (low > high) {                       // 下界大于上界，区间不成立
        return DS_ERR_INVALID_ARG;
    }

    return collect_range(tree->root, tree->key, low, high, out);    // 中序 + 剪枝
}

// 功能：返回树里有多少首歌
// 输入：tree —— 目标树，可以是 NULL
// 输出：歌曲数量；空句柄返回 0
int avl_size(const AvlTree *tree)
{
    if (tree == NULL) {
        return 0;
    }
    return tree->size;
}
