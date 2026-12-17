/*
 * 文件：heap.c
 * 负责：M4（二叉堆与 Top-N）
 *
 * 这个文件做什么：
 *   用一个数组维护一棵完全二叉树，随时能快速拿出「最大」的那首歌；
 *   再用小顶堆在不需要整体排序的前提下取出前 N 名。
 *
 * 建议先写哪个函数：
 *   heap_create（建空堆）-> heap_push（往上调整）-> heap_pop（往下调整）
 *   -> heap_top_n（前 N 名）-> full_sort_top_n（另一份实现，用来对照）
 *   -> heap_destroy（释放）。
 */

#include "heap.h"

#include <stddef.h>
#include <stdlib.h>

/*
 * 本文件默认是大顶堆：items 是一维数组。
 * 下标 i 的左孩子是 2*i+1，右孩子是 2*i+2，父亲是 (i-1)/2。
 * 「大」按 key 指定的字段判断，字段值相同时 song->id 小的更「大」。
 * heap_top_n 需要用相反的比较规则维护一个小顶堆。
 */
struct Heap {
    Song **items;
    int size;
    int capacity;
    SortKey key;
};

/* ==================================================================
 * 一、数据怎么存
 * ==================================================================
 *
 * 一句话：堆用数组存完全二叉树；下标 i 的左孩子 2*i+1、右孩子 2*i+2、
 *         父亲 (i-1)/2；大顶堆里父亲不小于孩子。
 *
 * 「完全二叉树」的意思是：除了最后一层，上面每层都排满，
 * 最后一层从左往右挨着放。正因为排得这么整齐，才可以不用指针，
 * 直接用一个数组装下来：
 *
 *   数组 [50, 30, 40, 10, 20]
 *   下标    0   1   2   3   4
 *
 *   画成树就是：
 *            50(0)
 *           /     \
 *        30(1)   40(2)
 *         /  \
 *     10(3)  20(4)
 *
 *   50 是堆顶，就是数组下标 0 的那格。0 号的两个孩子是 1、2 号；
 *   1 号的两个孩子是 3、4 号。反过来算父亲：4 号节点的父亲是 (4-1)/2 = 1 号。
 *
 * 「大顶堆」的意思是：每个父亲都大于等于它的两个孩子。
 * 这样一来，数组下标 0 的位置永远是整堆最大的那首歌，取最大值不用慢慢找。
 *
 * 两首歌谁更「大」（先比字段值再比编号）：
 *   先比排序字段（release_date 或 duration_sec），值大的算更大；
 *   字段值一样时，song->id 小的算更大。
 *   加第二条是为了同分的歌排名稳定，不会这次排第 3、下次排第 4。
 *
 * Heap 本体：
 *   items:    歌曲地址数组，长度是 capacity（只保存地址，不负责释放）。
 *   size:     现在堆里有几首歌。
 *   capacity: 数组最多能装几首。装满了 heap_push 就返回 DS_ERR_FULL，这个堆不会自动扩大。
 *   key:      这棵堆按哪个字段比大小。
 *
 * 为什么 Top-N 要用小顶堆：
 *   要的是最大的前 N 个，却反过来维护一个「顶点是这 N 个候选里最小的那个」的小顶堆。
 *   来一首新歌，只要它比堆顶大，就说明它比现有候选里最差的那首强，
 *   把堆顶换掉、再往下调整一次就行。
 *   全部看完以后，堆里剩下的正好是最大的 N 首。
 *   好处是不用把所有歌整体排一遍，只要一个能装 N 首的小数组。
 */

/* ==================================================================
 * 二、创建和释放
 * ==================================================================
 */

/* 函数作用：创建一棵空的堆，定好容量和排序字段。
 * 参数：capacity —— 最多能装几首歌，必须大于 0；
 *       key —— 按哪个字段比大小，只能是 SORT_KEY_RELEASE_DATE 或 SORT_KEY_DURATION。
 * 返回：成功返回新堆的地址；参数不合法或内存不够返回 NULL。
 * 实现说明：
 *   先挡掉不合法的容量和排序字段，再分两次申请：先申请堆本体，再申请歌曲地址数组。
 *   第二次申请失败要把第一次的堆本体也放掉，否则就漏内存了。
 *   申请成功后 size 置 0，表示堆里还没有歌。
 */
Heap *heap_create(int capacity, SortKey key)
{
    Heap *heap;

    if (capacity <= 0) {
        return NULL;
    }
    if (key != SORT_KEY_RELEASE_DATE && key != SORT_KEY_DURATION) {
        return NULL;
    }

    heap = (Heap *)malloc(sizeof(Heap));
    if (heap == NULL) {
        return NULL;
    }

    heap->items = (Song **)malloc((size_t)capacity * sizeof(Song *));
    if (heap->items == NULL) {
        free(heap);
        return NULL;
    }

    heap->size = 0;
    heap->capacity = capacity;
    heap->key = key;
    return heap;
}

/* 函数作用：把堆用过的内存全部释放掉。
 * 参数：heap —— 要释放的堆，可以是 NULL。
 * 返回：无。
 * 实现说明：
 *   只放 items 这个地址数组和堆本体，数组里每首 Song 都是别处申请的，一首都不能放。
 *   heap 允许传 NULL，这样调用方在初始化失败时可以直接照常调用，不用额外判断。
 */
void heap_destroy(Heap *heap)
{
    if (heap == NULL) {
        return;
    }

    free(heap->items);
    heap->items = NULL;
    free(heap);
}

/* ==================================================================
 * 三、核心操作
 * ==================================================================
 */

/* 取出这首歌在当前排序字段上的值。 */
static int heap_song_value(const Song *song, SortKey key)
{
    if (key == SORT_KEY_DURATION) {
        return song->duration_sec;
    }
    return song->release_date;
}

/* 判断 a 是不是比 b 更「大」。堆里说的「大」有两层意思：
 *   1. 先比排序字段，字段值大的算更大；
 *   2. 字段值一样时，编号小的算更大。
 * 第二条是为了同分的歌排名稳定，不会这次排第 3、下次排第 4。
 * 返回 1 表示 a 更大，返回 0 表示 a 不比 b 大（含两者完全相同）。
 */
static int heap_song_greater(const Song *a, const Song *b, SortKey key)
{
    int value_a = heap_song_value(a, key);
    int value_b = heap_song_value(b, key);

    if (value_a != value_b) {
        return value_a > value_b;
    }
    return a->id < b->id;
}

/* 交换数组里两个位置上的歌曲地址。只换地址，不动 Song 本体。 */
static void heap_swap(Song **items, int i, int j)
{
    Song *temp = items[i];

    items[i] = items[j];
    items[j] = temp;
}

/* 函数作用：往堆里放一首歌，并把它挪到合适的位置，这个动作叫「往上调整」。
 * 参数：heap —— 目标堆；song —— 要放进去的歌曲地址。
 * 返回：成功 DS_OK；参数是 NULL 返回 DS_ERR_NULL；堆已经装满返回 DS_ERR_FULL。
 * 实现说明：
 *   先把新歌放在数组末尾，然后一路和父亲比：
 *   比父亲大就交换、继续往上；不比父亲大就停，说明位置已经合适。
 *   父亲下标是 (i - 1) / 2，走到 0 号位置（堆顶）就自然停下。
 *   新歌放在末尾时 size 才加 1，所以中途不需要回滚。
 */
DsStatus heap_push(Heap *heap, Song *song)
{
    int i;

    if (heap == NULL || song == NULL) {
        return DS_ERR_NULL;
    }
    if (heap->size >= heap->capacity) {
        return DS_ERR_FULL;
    }

    i = heap->size;
    heap->items[i] = song;
    heap->size++;

    while (i > 0) {
        int parent = (i - 1) / 2;

        if (!heap_song_greater(heap->items[i], heap->items[parent], heap->key)) {
            break;
        }
        heap_swap(heap->items, i, parent);
        i = parent;
    }

    return DS_OK;
}

/* 函数作用：把堆顶（最大的那首）拿出来，再把剩下的重新整理成堆，这个动作叫「往下调整」。
 * 参数：heap —— 目标堆。
 * 返回：拿出那首歌的地址（只保存地址，调用方不要 free）；
 *       堆是空的或者 heap 是 NULL 返回 NULL。
 * 实现说明：
 *   顺序很关键，必须按下面这个次序，否则最后一首会被弄丢：
 *     1) 先把堆顶 items[0] 存到 top，这个最后要返回；
 *     2) 再把最后一首 items[size-1] 搬到 items[0]；
 *     3) 最后 size 减 1，此时刚搬上来的那首还在有效范围内。
 *   搬完之后从 0 号位往下沉：每次从左右孩子里挑一个更大的，
 *   比它小就交换并继续往下，否则停。
 */
Song *heap_pop(Heap *heap)
{
    Song *top;
    int i;

    if (heap == NULL || heap->size == 0) {
        return NULL;
    }

    top = heap->items[0];
    heap->items[0] = heap->items[heap->size - 1];
    heap->size--;

    i = 0;
    for (;;) {
        int left = 2 * i + 1;
        int right = 2 * i + 2;
        int bigger;

        /* 左孩子越界，说明一个孩子都没有，已经到底了。 */
        if (left >= heap->size) {
            break;
        }

        /* 先假设左孩子更大，再看右孩子是否存在且确实更大。 */
        bigger = left;
        if (right < heap->size
            && heap_song_greater(heap->items[right], heap->items[left], heap->key)) {
            bigger = right;
        }

        /* 孩子不比当前节点大，说明位置已经合适。 */
        if (!heap_song_greater(heap->items[bigger], heap->items[i], heap->key)) {
            break;
        }

        heap_swap(heap->items, i, bigger);
        i = bigger;
    }

    return top;
}

/* 小顶堆里「谁更差」。前四步用的大顶堆比的是「谁更好」，
 * 这里正好反过来：字段值小的更差；字段值一样时，编号大的更差
 * （编号大的在最终排名里靠后，也就是更差）。
 * 返回 1 表示 a 比 b 更差。
 */
static int min_heap_worse(const Song *a, const Song *b, SortKey key)
{
    int value_a = heap_song_value(a, key);
    int value_b = heap_song_value(b, key);

    if (value_a != value_b) {
        return value_a < value_b;
    }
    return a->id > b->id;
}

/* 小顶堆上浮：新元素在 i，比父亲更差就往上换。 */
static void min_heap_sift_up(Heap *heap, int i)
{
    while (i > 0) {
        int parent = (i - 1) / 2;

        if (!min_heap_worse(heap->items[i], heap->items[parent], heap->key)) {
            break;
        }
        heap_swap(heap->items, i, parent);
        i = parent;
    }
}

/* 小顶堆下沉：从 i 往下，每次挑更差的那个孩子换上来。 */
static void min_heap_sift_down(Heap *heap, int i)
{
    for (;;) {
        int left = 2 * i + 1;
        int right = 2 * i + 2;
        int worse;

        if (left >= heap->size) {
            break;
        }

        worse = left;
        if (right < heap->size
            && min_heap_worse(heap->items[right], heap->items[left], heap->key)) {
            worse = right;
        }

        if (!min_heap_worse(heap->items[worse], heap->items[i], heap->key)) {
            break;
        }
        heap_swap(heap->items, i, worse);
        i = worse;
    }
}

/* 从小顶堆取出堆顶（也就是当前候选里最差的那首）。 */
static Song *min_heap_pop(Heap *heap)
{
    Song *worst = heap->items[0];

    heap->items[0] = heap->items[heap->size - 1];
    heap->size--;
    if (heap->size > 0) {
        min_heap_sift_down(heap, 0);
    }
    return worst;
}

/* 函数作用：从 songs 里挑出最大的前 n 首，按从大到小放进 out。
 * 参数：songs —— 歌曲地址数组；count —— 数组里有几首；
 *       n —— 要取前几名；key —— 按哪个字段比大小；out —— 结果放这里。
 * 返回：成功 DS_OK；songs 或 out 是 NULL 返回 DS_ERR_NULL；
 *       n <= 0 返回 DS_ERR_INVALID_ARG；放进 out 时内存不够返回 DS_ERR_MEMORY。
 * 实现说明（为什么用「小顶堆」取最大的前 n 个）：
 *   我们只要前 n 名，没必要把所有歌整体排一遍。于是准备一个只装 n 首的小顶堆，
 *   它的堆顶是这 n 个候选里「最差」的那首。
 *   来一首新歌时，只要它比堆顶更好，就说明它比现有候选里最差的那首强，
 *   把堆顶换成它、再往下调整一次就行；不比堆顶好就直接跳过。
 *   全部看完以后，堆里剩下的正好是最大的 n 首，而且只占 n 个格子。
 * 步骤：
 *   1. 参数检查；count 为 0 直接返回 DS_OK。
 *   2. 建一个容量为 min(n, count) 的堆，避免 n 比总数还大时申请多余空间。
 *   3. 逐首处理：没装满就放进末尾再上浮；装满了就比较堆顶，更好才替换并下沉。
 *   4. 依次弹出堆顶，弹出顺序是最差到最好，放进 out 后把这一段首尾对调，变成最好到最差。
 *   5. 释放堆；传进来的 songs 数组一个元素都没动。
 */
DsStatus heap_top_n(Song **songs, int count, int n, SortKey key, SongList *out)
{
    Heap *heap;
    DsStatus status = DS_OK;
    int capacity;
    int start;
    int i;

    if (songs == NULL || out == NULL) {
        return DS_ERR_NULL;
    }
    if (n <= 0) {
        return DS_ERR_INVALID_ARG;
    }
    if (key != SORT_KEY_RELEASE_DATE && key != SORT_KEY_DURATION) {
        return DS_ERR_INVALID_ARG;
    }
    if (count <= 0) {
        return DS_OK;
    }

    capacity = (n < count) ? n : count;
    heap = heap_create(capacity, key);
    if (heap == NULL) {
        return DS_ERR_MEMORY;
    }

    for (i = 0; i < count; i++) {
        if (heap->size < heap->capacity) {
            /* 还没装满，先塞进去，再把它挪到该在的位置。 */
            heap->items[heap->size] = songs[i];
            heap->size++;
            min_heap_sift_up(heap, heap->size - 1);
        } else if (heap_song_greater(songs[i], heap->items[0], key)) {
            /* 装满了，只有比堆顶更好才值得换掉堆顶。 */
            heap->items[0] = songs[i];
            min_heap_sift_down(heap, 0);
        }
    }

    /* 弹出顺序是最差到最好，先原样放进 out，稍后整段反过来。 */
    start = out->count;
    while (heap->size > 0) {
        status = song_list_push(out, min_heap_pop(heap));
        if (status != DS_OK) {
            break;
        }
    }

    heap_destroy(heap);

    if (status != DS_OK) {
        return status;
    }

    /* 把刚放进去的那一段首尾对调，变成从好到差。 */
    for (i = 0; i < (out->count - start) / 2; i++) {
        Song *temp = out->items[start + i];

        out->items[start + i] = out->items[out->count - 1 - i];
        out->items[out->count - 1 - i] = temp;
    }

    return DS_OK;
}

/* 全排序用的比较规则：字段值大的排前面；字段值相同时编号小的排前面。
 * qsort 传进来的是「指向数组元素的指针」，数组元素本身是 Song *，
 * 所以要先转成 Song * const *，再取一层 * 才拿到 Song *。
 * 比较用的排序字段没法通过 qsort 传参，只能先存在这个文件作用域变量里。
 */
static SortKey g_full_sort_key = SORT_KEY_DURATION;

static int full_sort_compare(const void *lhs, const void *rhs)
{
    const Song *a = *(const Song *const *)lhs;
    const Song *b = *(const Song *const *)rhs;
    int value_a;
    int value_b;

    if (g_full_sort_key == SORT_KEY_DURATION) {
        value_a = a->duration_sec;
        value_b = b->duration_sec;
    } else {
        value_a = a->release_date;
        value_b = b->release_date;
    }

    if (value_a != value_b) {
        /* qsort 要求升序返回负数，这里要降序，所以把符号反过来。 */
        return (value_a > value_b) ? -1 : 1;
    }
    if (a->id != b->id) {
        return (a->id < b->id) ? -1 : 1;
    }
    return 0;
}

/* 函数作用：把全部歌整体排一遍再取前 n 首，用来和 heap_top_n 的结果对照。
 * 参数：和 heap_top_n 完全一样。
 * 返回：和 heap_top_n 完全一样。
 * 标注：【AI 可辅助】全排序基线，允许使用标准库 qsort；核心堆仍为手写。
 * 实现说明：
 *   1. 参数检查和 heap_top_n 保持一致；排序字段不合法按非法参数处理。
 *   2. 先把地址复制到临时数组再排序，传进来的 songs 数组一个元素都不动。
 *   3. 取前 min(n, count) 首依次 push 进 out，push 失败就把错误码原样返回。
 */
DsStatus full_sort_top_n(Song **songs, int count, int n, SortKey key, SongList *out)
{
    Song **temp;
    DsStatus status = DS_OK;
    int take;
    int i;

    if (songs == NULL || out == NULL) {
        return DS_ERR_NULL;
    }
    if (n <= 0) {
        return DS_ERR_INVALID_ARG;
    }
    if (key != SORT_KEY_RELEASE_DATE && key != SORT_KEY_DURATION) {
        return DS_ERR_INVALID_ARG;
    }
    if (count <= 0) {
        return DS_OK;
    }

    temp = (Song **)malloc((size_t)count * sizeof(Song *));
    if (temp == NULL) {
        return DS_ERR_MEMORY;
    }
    for (i = 0; i < count; i++) {
        temp[i] = songs[i];
    }

    g_full_sort_key = key;
    qsort(temp, (size_t)count, sizeof(Song *), full_sort_compare);

    take = (n < count) ? n : count;
    for (i = 0; i < take; i++) {
        status = song_list_push(out, temp[i]);
        if (status != DS_OK) {
            break;
        }
    }

    free(temp);
    return status;
}
