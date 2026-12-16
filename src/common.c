/*
 * 文件：common.c
 * 负责：M1（公共错误码文字、SongList）
 *
 * 这个文件做什么：
 *   1) 把每个错误码翻译成一句中文，方便菜单里统一打印；
 *   2) 实现 SongList 这个会自动变长的数组，别的模块用它暂存查询结果。
 *
 * 建议先写哪个函数：
 *   先看 ds_status_message（已经写好，不用改），
 *   再按 song_list_init -> song_list_free -> song_list_push -> song_list_clear 的顺序写。
 */
#include "common.h"

#include <stddef.h>
#include <stdlib.h>

/* ==================================================================
 * 一、数据怎么存
 * ==================================================================
 *
 * SongList：items 是歌曲地址数组，count 是当前数量，capacity 是数组能放多少。
 *
 *   items -> [ Song* ][ Song* ][ Song* ][ 空 ]
 *               0        1        2       3
 *
 *   上面这一行表示 count = 3、capacity = 4，还能再放 1 首。
 *
 * 这里是「只保存地址，不负责释放」的关系：
 *   SongList 只是把 Song 的地址记下来，Song 本体不是它申请的。
 *   Song 本体由 song.c 一次性整块申请，最后由 song_store_free 整块释放。
 *   所以释放 SongList 时只放 items 这个地址数组，绝不去 free 里面每首 Song。
 *
 * 什么时候创建、谁负责释放：
 *   谁要暂存结果，谁就调 song_list_init 创建，用完调 song_list_free 释放。
 *   例如菜单里查一次就创建一次、释放一次，下一轮重新创建。
 *
 * DsStatus 是什么：
 *   每个函数都用它报告「成功了还是哪里错了」。0 是 DS_OK（成功），负数是各类错误。
 *   具体的中文说明交给 ds_status_message 翻译，菜单里直接打印即可。
 */

/* ==================================================================
 * 二、创建和释放
 * ==================================================================
 */

/* 函数作用：创建一个空的 SongList，先给它 8 个格子。
 * 参数：list —— 要初始化的 SongList 的地址，不能是 NULL。
 * 返回：成功返回 DS_OK；list 是 NULL 返回 DS_ERR_NULL；内存不够返回 DS_ERR_MEMORY。
 * 写的时候按下面步骤：
 * 1. 先判断 list 是不是 NULL，是就直接返回 DS_ERR_NULL。
 * 2. 定一个初始容量，用 8 就够了（不够的时候 push 会自己扩大）。
 * 3. 用 malloc 申请 8 个 Song * 的数组，让 list->items 指向这块内存。
 * 4. 申请失败：把 items 置 NULL、count 和 capacity 都置 0，返回 DS_ERR_MEMORY。
 * 5. 申请成功：count 置 0，capacity 置 8，返回 DS_OK。
 * 写完把下面的占位 return 删掉。
 */
DsStatus song_list_init(SongList *list)
{
    (void)list;
    return DS_ERR_INVALID_ARG;
}

/* 函数作用：释放 SongList 用过的内存，把它恢复成空的样子。
 * 参数：list —— 要释放的 SongList 的地址，可以是 NULL。
 * 返回：无。
 * 写的时候按下面步骤：
 * 1. 先判断 list 是不是 NULL，是就直接返回，不要往下做。
 * 2. free(list->items)：只放这个地址数组。
 *    里面每首 Song 不是这里申请的，所以不要在这里 free。
 * 3. 把 items 置 NULL，count 和 capacity 都置 0。
 *    这样万一不小心被调用了两次，第二次 free(NULL) 也不会出问题。
 * 写完把下面的空实现（只有一句 (void)list;）删掉。
 */
void song_list_free(SongList *list)
{
    (void)list;
}

/* ==================================================================
 * 三、核心操作
 * ==================================================================
 */

/* 函数作用：把一首歌的地址放到数组末尾；数组满了就先扩大一倍。
 * 参数：list —— 目标 SongList；song —— 要放进去的歌曲地址。
 * 返回：成功 DS_OK；参数是 NULL 返回 DS_ERR_NULL；扩大数组失败返回 DS_ERR_MEMORY。
 * 写的时候按下面步骤：
 * 1. list 或 song 是 NULL，返回 DS_ERR_NULL。
 * 2. 如果 count == capacity（已经放满），先把新容量算成 capacity * 2，
 *    再用 realloc 把 items 扩到这么大。
 * 3. realloc 的结果先存到一个临时变量里，确认不是 NULL 再赋回 items。
 *    这样即使失败，原来的数据还在，函数返回 DS_ERR_MEMORY 就行。
 * 4. 扩大成功后更新 capacity。
 * 5. 把 song 放进 items[count]，count 加 1，返回 DS_OK。
 * 写完把下面的占位 return 删掉。
 */
DsStatus song_list_push(SongList *list, Song *song)
{
    (void)list;
    (void)song;
    return DS_ERR_INVALID_ARG;
}

/* 函数作用：把 SongList 清空，但保留已经申请好的数组。
 * 参数：list —— 要清空的 SongList，可以是 NULL。
 * 返回：无。
 * 写的时候按下面步骤：
 * 1. list 是 NULL 就直接返回。
 * 2. 只要把 count 置 0 就算清空了。
 * 3. 不要 free 任何 Song，也不要 free items（下次还能接着用）。
 *    这里只是把地址「划掉」，Song 本体照旧由 song_store_free 负责。
 * 写完把下面的空实现（只有一句 (void)list;）删掉。
 */
void song_list_clear(SongList *list)
{
    (void)list;
}

/* ==================================================================
 * 四、查询/统计：错误码翻译
 * ==================================================================
 */

/* 函数作用：把错误码翻译成一句固定的中文（已经写好，不用改）。
 * 参数：status —— 任何一个 DsStatus 值。
 * 返回：对应的中文句子；不认识的数值返回「未知错误」。
 * 写的时候按下面步骤：
 * 1. 这个函数已经写好，不需要你修改，也不要改里面的文字。
 * 2. 只需要知道：菜单里拿到任何 DsStatus，都可以用它打印一行提示。
 */
const char *ds_status_message(DsStatus status)
{
    switch (status) {
    case DS_OK:
        return "成功";
    case DS_ERR_NULL:
        return "空指针参数";
    case DS_ERR_INVALID_ARG:
        return "参数非法";
    case DS_ERR_DUPLICATE:
        return "编号重复";
    case DS_ERR_NOT_FOUND:
        return "未找到记录";
    case DS_ERR_INVALID_DURATION:
        return "时长越界";
    case DS_ERR_EMPTY:
        return "该结构为空";
    case DS_ERR_FULL:
        return "结构已满";
    case DS_ERR_MEMORY:
        return "内存分配失败";
    case DS_ERR_IO:
        return "文件读写失败";
    case DS_ERR_PARSE:
        return "数据解析失败";
    default:
        return "未知错误";
    }
}
