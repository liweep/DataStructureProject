// 实现 (7) 异常处理：统一状态码与中文文案；并提供 SongList 动态数组
// 【本人自研实现，禁止调包】负责人：利亿林　学号：036254137

#include "common.h"

#include <stddef.h>
#include <stdlib.h>

#define SONG_LIST_INIT_CAPACITY 8

DsStatus song_list_init(SongList *list)
{
    if (list == NULL) {
        return DS_ERR_NULL;
    }

    list->items = (Song **)malloc(SONG_LIST_INIT_CAPACITY * sizeof(Song *));
    if (list->items == NULL) {
        list->count = 0;
        list->capacity = 0;
        return DS_ERR_MEMORY;
    }

    list->count = 0;
    list->capacity = SONG_LIST_INIT_CAPACITY;
    return DS_OK;
}

void song_list_free(SongList *list)
{
    if (list == NULL) {
        return;
    }

    free(list->items);
    list->items = NULL;
    list->count = 0;
    list->capacity = 0;
}

DsStatus song_list_push(SongList *list, Song *song)
{
    if (list == NULL || song == NULL) {
        return DS_ERR_NULL;
    }

    if (list->count >= list->capacity) {
        int new_capacity = (list->capacity > 0) ? list->capacity * 2 : SONG_LIST_INIT_CAPACITY;
        Song **new_items = (Song **)realloc(list->items,
                                            (size_t)new_capacity * sizeof(Song *));

        if (new_items == NULL) {
            return DS_ERR_MEMORY;
        }
        list->items = new_items;
        list->capacity = new_capacity;
    }

    list->items[list->count] = song;
    list->count++;
    return DS_OK;
}

void song_list_clear(SongList *list)
{
    if (list == NULL) {
        return;
    }

    list->count = 0;
}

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
