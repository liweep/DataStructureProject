/*
 * 文件：history.c
 * 负责：M6（播放历史栈）
 *
 * 这个文件做什么：
 *   记录「按时间先后播过哪些歌」，最上面那首就是当前正在播的，
 *   支持三个动作：播一首就记一笔、回到上一首、只看当前那首不弹栈。
 *
 * 建议先写哪个函数：
 *   history_create -> history_push（记一首）-> history_peek（看当前）
 *   -> history_pop（回上一首）-> history_destroy。
 */
#include "history.h"

#include <stddef.h>
#include <stdlib.h>

/* 历史栈的初始容量；装满后 push 会把容量翻倍。 */
#define HISTORY_INIT_CAPACITY 8

/* 顺序栈：真正存歌的是 items 数组，size 是已存几首，capacity 是数组能存几首。 */
struct History {
    Song **items;
    int size;
    int capacity;
};

/* ==================================================================
 * 一、数据怎么存
 * ==================================================================
 *
 * 一句话：历史栈用数组当栈，items[0] 是最早播的，items[size-1] 是当前这首歌。
 *
 * 什么叫栈：只能在一头放、也在一头拿的结构，最后放进去的最先拿出来。
 * 播放历史正好是这个样子：新播一首放最上面；想回到上一首，就把最上面那首拿掉。
 *
 *   items -> [ 歌1 ][ 歌2 ][ 歌3 ][ 空 ][ 空 ]
 *               0      1      2      3      4
 *
 *   这里 size = 3：
 *   栈顶是 items[2]，也就是当前正在播的歌；
 *   上一首是 items[1]；最早那首是 items[0]。
 *
 * 三个动作，都记住「栈顶在 items[size-1]」这一句：
 *   入栈（push）：放到 items[size]，然后 size 加 1。
 *   出栈（pop）：先把 size 减 1，此时 size 正好是原来栈顶的下标，取走 items[size]。
 *   看栈顶（peek）：只看 items[size-1]，不取走、不改 size。
 *
 * History 本体：
 *   items:    歌曲地址数组（只保存地址，不负责释放）。
 *   size:     现在栈里有几首，也等于当前歌曲的下标加 1。
 *   capacity: 数组能存几首，存满了 push 会把容量扩大一倍。
 */

/* ==================================================================
 * 二、创建和释放
 * ==================================================================
 */

/* 函数作用：创建一个空的历史栈。
 * 参数：无。
 * 返回：成功返回新栈的地址；内存不够返回 NULL。
 * 实现说明：
 *   分两次申请：先申请栈本体，再申请存放歌曲地址的格子。
 *   第二次失败必须把第一次的栈本体也放掉，否则就漏内存了。
 *   新栈没有记录，size 置 0、capacity 置初始值 8。
 */
History *history_create(void)
{
    History *history;

    history = (History *)malloc(sizeof(History));
    if (history == NULL) {
        return NULL;
    }

    history->items = (Song **)malloc(HISTORY_INIT_CAPACITY * sizeof(Song *));
    if (history->items == NULL) {
        free(history);
        return NULL;
    }

    history->size = 0;
    history->capacity = HISTORY_INIT_CAPACITY;
    return history;
}

/* 函数作用：把栈用过的内存全部释放掉。
 * 参数：history —— 要释放的栈，可以是 NULL。
 * 返回：无。
 * 实现说明：
 *   只放地址数组和栈本体。数组里每首歌都属于公共层的 Song 数组，
 *   由 song_store_free 统一释放，这里一首都不能放。
 *   放完把三个字段清零，传 NULL 直接返回，
 *   这样集成层初始化失败时逐个调用也不用额外判空。
 */
void history_destroy(History *history)
{
    if (history == NULL) {
        return;
    }

    free(history->items);
    history->items = NULL;
    history->size = 0;
    history->capacity = 0;
    free(history);
}

/* ==================================================================
 * 三、核心操作
 * ==================================================================
 */

/* 函数作用：把一首歌压到栈顶，也就是「现在开始播这首」。
 * 参数：history —— 目标栈；song —— 这首歌的地址。
 * 返回：成功 DS_OK；参数是 NULL 返回 DS_ERR_NULL；扩大数组失败返回 DS_ERR_MEMORY。
 * 实现说明：
 *   先看还有没有空格子，没有就扩容，扩完再放。
 *   扩容用 realloc，结果一定要先存到临时变量：
 *   直接写 items = realloc(...) 的话，一旦返回 NULL，原来的地址就丢了，
 *   整栈数据都找不回来，而 realloc 失败时原内存其实还在。
 *   扩容失败直接返回 DS_ERR_MEMORY，此时 size 和 items 都没变，栈还能照常用。
 *   放进去的是地址，栈顶就是 items[size-1]。
 */
DsStatus history_push(History *history, Song *song)
{
    if (history == NULL || song == NULL) {
        return DS_ERR_NULL;
    }

    if (history->size >= history->capacity) {
        int new_capacity = history->capacity * 2;
        Song **new_items = (Song **)realloc(history->items,
                                            (size_t)new_capacity * sizeof(Song *));

        if (new_items == NULL) {
            return DS_ERR_MEMORY;
        }
        history->items = new_items;
        history->capacity = new_capacity;
    }

    history->items[history->size] = song;
    history->size++;
    return DS_OK;
}

/* 函数作用：把栈顶那首（当前歌曲）拿掉，用来「回到上一首」。
 * 参数：history —— 目标栈；out_song —— 用来接住被弹出那首歌地址的地方。
 * 返回：成功 DS_OK；参数是 NULL 返回 DS_ERR_NULL；栈是空的返回 DS_ERR_EMPTY。
 * 实现说明：
 *   先判空，再让 size 减一 —— 减完之后 size 正好是「原来栈顶的下标」，
 *   所以 items[size] 就是刚才还在播的那首，取出来交给调用方。
 *   两个容易写错的地方：
 *     1) 栈空时直接返回 DS_ERR_EMPTY，绝对不能碰 *out_song。
 *        调用方可能先给 out_song 赋了一个值，再靠它判断成功与否，
 *        这里一改就把对方的判断依据破坏掉了；
 *     2) 弹出的只是地址，Song 本体还在公共层的数组里，不在这里释放。
 *   弹完 size 变成 0 就是空栈，之后 peek 返回 NULL。
 */
DsStatus history_pop(History *history, Song **out_song)
{
    if (history == NULL || out_song == NULL) {
        return DS_ERR_NULL;
    }
    if (history->size == 0) {
        return DS_ERR_EMPTY;
    }

    history->size--;
    *out_song = history->items[history->size];
    return DS_OK;
}

/* 函数作用：看一眼当前是哪首歌，但不把它拿掉。
 * 参数：history —— 目标栈。
 * 返回：当前歌曲的地址；栈空或 history 是 NULL 返回 NULL。
 * 实现说明：
 *   栈顶永远在 items[size - 1]，直接读出来返回就行。
 *   和 history_pop 唯一的区别就在这里：peek 只读，绝不改 size，
 *   所以连着调两次 peek 拿到的是同一首，栈的深度也不会变。
 *   栈空时返回 NULL，而不是报错 —— 调用方拿 NULL 判断「当前没有歌」很方便。
 */
Song *history_peek(const History *history)
{
    if (history == NULL || history->size == 0) {
        return NULL;
    }

    return history->items[history->size - 1];
}

/* ==================================================================
 * 四、查询/统计
 * ==================================================================
 */

/* 函数作用：判断栈是不是空的（已经写好，不用改）。
 * 参数：history —— 目标栈，可以是 NULL。
 * 返回：空栈或 history 是 NULL 时返回 true，否则 false。
 * 写的时候按下面步骤：
 * 1. 这个函数已经写好，不需要你修改。
 */
bool history_is_empty(const History *history)
{
    if (history == NULL) {
        return true;
    }
    return history->size == 0;
}

/* 函数作用：取栈里一共记了几首（已经写好，不用改）。
 * 参数：history —— 目标栈，可以是 NULL。
 * 返回：歌曲数量；history 是 NULL 时返回 0。
 * 写的时候按下面步骤：
 * 1. 这个函数已经写好，不需要你修改。
 */
int history_size(const History *history)
{
    if (history == NULL) {
        return 0;
    }
    return history->size;
}
