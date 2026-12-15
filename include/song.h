/*
 * 文件：song.h
 * 模块：Song 数据加载与释放（M1）
 * 标注：【AI 可辅助】Day 1 接口草案，本人复核后作为第 2 天接口基线
 * 说明：CSV 表头固定为 id,title,artist,release_date,duration_sec。
 */
#ifndef DS_SONG_H
#define DS_SONG_H

#include "common.h"

/*
 * 加载 CSV，成功时 *out_songs 指向连续 Song 数组，*out_count 为条数。
 * 该数组由集成层唯一拥有，退出前调用 song_store_free 整体释放。
 * 失败时返回 DS_ERR_IO、DS_ERR_PARSE 或 DS_ERR_MEMORY，不保留半成品。
 */
DsStatus song_store_load_csv(const char *path, Song **out_songs, int *out_count);
void song_store_free(Song *songs);

#endif /* DS_SONG_H */
