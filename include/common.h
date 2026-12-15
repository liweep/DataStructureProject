/*
 * 文件：common.h
 * 模块：公共类型、错误码与 SongList 接口（M1）
 * 标注：【AI 可辅助】Day 1 接口草案，本人复核后作为第 2 天接口基线
 * 说明：本文件只放公共类型、错误码与函数声明，不含实现。
 */
#ifndef DS_COMMON_H
#define DS_COMMON_H

#include <stdbool.h>

#define SONG_TITLE_MAX 128
#define SONG_ARTIST_MAX 128

typedef struct {
    int id;
    char title[SONG_TITLE_MAX];
    char artist[SONG_ARTIST_MAX];
    int release_date;   /* YYYYMMDD */
    int duration_sec;   /* 秒，1..36000 */
} Song;

typedef struct {
    Song **items;
    int count;
    int capacity;
} SongList;

typedef enum {
    SORT_KEY_RELEASE_DATE = 0,
    SORT_KEY_DURATION = 1
} SortKey;

typedef enum {
    DS_OK = 0,
    DS_ERR_NULL = -1,
    DS_ERR_INVALID_ARG = -2,
    DS_ERR_DUPLICATE = -3,
    DS_ERR_NOT_FOUND = -4,
    DS_ERR_INVALID_DURATION = -5,
    DS_ERR_EMPTY = -6,
    DS_ERR_FULL = -7,
    DS_ERR_MEMORY = -8,
    DS_ERR_IO = -9,
    DS_ERR_PARSE = -10
} DsStatus;

/* 返回错误码对应的固定中文说明，未知数值返回「未知错误」。 */
const char *ds_status_message(DsStatus status);

/*
 * SongList 为自研动态数组，元素只借用 Song *，不拥有 Song。
 * 调用方负责 init/free；free 只释放 items 数组，不释放其中 Song。
 */
DsStatus song_list_init(SongList *list);
void song_list_free(SongList *list);
DsStatus song_list_push(SongList *list, Song *song);
void song_list_clear(SongList *list);

#endif /* DS_COMMON_H */
