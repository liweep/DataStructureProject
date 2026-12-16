/*
 * 文件：common.c
 * 模块：公共类型、错误码与 SongList（M1）
 * 标注：【手写框架】ds_status_message 已直接实现；SongList 核心实现由本人补写
 * 说明：SongList 的结构体已在 common.h 中完整定义，本文件不再重复定义；
 *       Day 1 保留骨架，Day 3 开始补 SongList 的动态数组实现。
 */
#include "common.h"

#include <stddef.h>

/* ------------------------------------------------------------------ */
/* 错误码 -> 固定中文说明（非核心，直接给全）                          */
/* ------------------------------------------------------------------ */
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

/* ------------------------------------------------------------------ */
/* SongList：自研动态数组（只借用 Song *，不拥有 Song）                */
/* ------------------------------------------------------------------ */
DsStatus song_list_init(SongList *list)
{
    /* TODO【手写】：
     * 1. list 为 NULL 直接返回 DS_ERR_NULL。
     * 2. 选定初始容量（建议 8），malloc 出 Song ** 指针数组。
     * 3. 分配失败时：items 置 NULL、count/capacity 置 0，返回 DS_ERR_MEMORY。
     * 4. 分配成功：count = 0、capacity = 初始容量，返回 DS_OK。
     * 骨架占位，完成后删除。
     */
    (void)list;
    return DS_ERR_INVALID_ARG;
}

void song_list_free(SongList *list)
{
    /* TODO【手写】：
     * 1. list 为 NULL 直接返回（空句柄安全）。
     * 2. free(list->items) 只释放指针数组，绝不释放其中 Song。
     * 3. items 置 NULL，count/capacity 归零，避免悬空指针被重复释放。
     * 骨架占位，完成后删除。
     */
    (void)list;
}

DsStatus song_list_push(SongList *list, Song *song)
{
    /* TODO【手写】：
     * 1. list 或 song 为 NULL 返回 DS_ERR_NULL。
     * 2. count == capacity 时扩容（建议容量翻倍），用 realloc 申请新数组。
     * 3. 扩容失败返回 DS_ERR_MEMORY，且原有数据保持不变。
     * 4. items[count] = song，count++，返回 DS_OK。
     * 骨架占位，完成后删除。
     */
    (void)list;
    (void)song;
    return DS_ERR_INVALID_ARG;
}

void song_list_clear(SongList *list)
{
    /* TODO【手写】：
     * 1. list 为 NULL 直接返回。
     * 2. count 置 0（保留已申请的数组容量，便于复用）。
     * 3. 不释放任何 Song，SongList 只借用指针。
     * 骨架占位，完成后删除。
     */
    (void)list;
}
