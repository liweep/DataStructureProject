/*
 * 文件：playlist.h
 * 模块：双向链表播放列表（M5）
 * 标注：【AI 可辅助】Day 1 接口草案，本人复核后作为第 2 天接口基线
 * 说明：节点保存借用 Song *，允许重复歌曲。
 */
#ifndef DS_PLAYLIST_H
#define DS_PLAYLIST_H

#include <stdbool.h>
#include "common.h"

typedef struct Playlist Playlist;

Playlist *playlist_create(void);
void playlist_destroy(Playlist *playlist);
DsStatus playlist_push_back(Playlist *playlist, Song *song);
DsStatus playlist_insert_at(Playlist *playlist, int position, Song *song);
DsStatus playlist_remove_by_id(Playlist *playlist, int song_id);
DsStatus playlist_traverse(const Playlist *playlist, SongList *out);
int playlist_size(const Playlist *playlist);
bool playlist_is_empty(const Playlist *playlist);

/*
 * 约定：
 * - position 从 0 开始，范围 0..size，越界返回 DS_ERR_INVALID_ARG。
 * - remove 只删除第一个匹配编号，未找到返回 DS_ERR_NOT_FOUND。
 * - 空列表删除返回 DS_ERR_EMPTY；空列表遍历返回 DS_OK 且 out 为空。
 * - destroy 释放全部节点，但不释放 Song。
 */

#endif /* DS_PLAYLIST_H */
