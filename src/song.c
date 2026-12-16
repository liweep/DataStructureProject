/*
 * 文件：song.c
 * 模块：CSV 加载与 Song 数组释放（M1）
 * 标注：【手写框架】song_store_free 已直接实现；CSV 解析由本人补写
 * 说明：CSV 表头固定为 id,title,artist,release_date,duration_sec。
 */
#include "song.h"

#include <stdlib.h>

/*
 * song_store_load_csv：一次性加载整份 CSV 到连续 Song 数组。
 * 成功时 *out_songs 指向 calloc/malloc 得到的数组，由集成层唯一拥有，
 * 退出前调用 song_store_free 整体释放；失败时不留下半成品。
 */
DsStatus song_store_load_csv(const char *path, Song **out_songs, int *out_count)
{
    /* TODO【手写】：
     * 1. 三个参数任一为 NULL 返回 DS_ERR_NULL；先把 *out_songs 置 NULL、
     *    *out_count 置 0，保证失败时调用方状态干净。
     * 2. fopen(path, "r")，失败返回 DS_ERR_IO。
     * 3. 读第一行校验表头是否为 id,title,artist,release_date,duration_sec，
     *    不符返回 DS_ERR_PARSE（记得 fclose）。
     * 4. 两遍扫描：第一遍数记录条数并分配 Song 数组（失败 DS_ERR_MEMORY）；
     *    第二遍逐行解析 5 个字段，跳过表头与空行。
     * 5. 逐字段校验：id > 0、title/artist 非空且长度不超上限、
     *    release_date 为合法 YYYYMMDD、duration_sec 落在 1..36000。
     *    任一不合法：释放数组并返回 DS_ERR_PARSE（时长越界可用
     *    DS_ERR_INVALID_DURATION）。
     * 6. 全部通过后写入 *out_songs 与 *out_count，fclose 并返回 DS_OK。
     * 骨架占位，完成后删除。
     */
    (void)path;
    (void)out_songs;
    (void)out_count;
    return DS_ERR_INVALID_ARG;
}

/* 整块释放 Song 数组，不逐条 free（数组是连续分配的）。 */
void song_store_free(Song *songs)
{
    free(songs);
}
