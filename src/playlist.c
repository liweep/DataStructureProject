// 实现 (5) 播放列表插入、删除、遍历
// 【本人自研实现，禁止调包】负责人：马铭彗　学号：036254108

#include "playlist.h"

#include <stddef.h>
#include <stdlib.h>



// ================= 马铭彗负责的函数 ====================
Playlist *playlist_create(void);
void playlist_destroy(Playlist *playlist);
DsStatus playlist_push_back(Playlist *playlist, Song *song);
DsStatus playlist_traverse(const Playlist *playlist, SongList *out);
// ======================================================



typedef struct PlaylistNode {
    Song *song;
    struct PlaylistNode *prev;
    struct PlaylistNode *next;
} PlaylistNode;

struct Playlist {
    PlaylistNode *head;
    PlaylistNode *tail;
    int size;
};

// ===== 【马铭彗负责的函数】 =====
Playlist *playlist_create(void)
{
    Playlist *playlist = (Playlist *)malloc(sizeof(Playlist));

    if (playlist == NULL) {
        return NULL;
    }

    playlist->head = NULL;
    playlist->tail = NULL;
    playlist->size = 0;
    return playlist;
}

// ===== 【马铭彗负责的函数】 =====
void playlist_destroy(Playlist *playlist)
{
    PlaylistNode *cur;

    if (playlist == NULL) {
        return;
    }

    cur = playlist->head;
    while (cur != NULL) {
        PlaylistNode *next = cur->next;

        free(cur);
        cur = next;
    }

    playlist->head = NULL;
    playlist->tail = NULL;
    playlist->size = 0;
    free(playlist);
}

// ===== 【马铭彗负责的函数】 =====
DsStatus playlist_push_back(Playlist *playlist, Song *song)
{
    PlaylistNode *node;

    if (playlist == NULL || song == NULL) {
        return DS_ERR_NULL;
    }

    node = (PlaylistNode *)malloc(sizeof(PlaylistNode));
    if (node == NULL) {
        return DS_ERR_MEMORY;
    }

    node->song = song;
    node->prev = playlist->tail;
    node->next = NULL;

    if (playlist->tail == NULL) {

        playlist->head = node;
    } else {
        playlist->tail->next = node;
    }
    playlist->tail = node;

    playlist->size++;
    return DS_OK;
}

DsStatus playlist_insert_at(Playlist *playlist, int position, Song *song)
{
    PlaylistNode *node;
    PlaylistNode *target;
    int i;

    if (playlist == NULL || song == NULL) {
        return DS_ERR_NULL;
    }
    if (position < 0 || position > playlist->size) {
        return DS_ERR_INVALID_ARG;
    }

    if (position == playlist->size) {
        return playlist_push_back(playlist, song);
    }

    node = (PlaylistNode *)malloc(sizeof(PlaylistNode));
    if (node == NULL) {
        return DS_ERR_MEMORY;
    }

    target = playlist->head;
    for (i = 0; i < position; i++) {
        target = target->next;
    }

    node->song = song;
    node->prev = target->prev;
    node->next = target;

    if (target->prev == NULL) {

        playlist->head = node;
    } else {
        target->prev->next = node;
    }
    target->prev = node;

    playlist->size++;
    return DS_OK;
}

DsStatus playlist_remove_by_id(Playlist *playlist, int song_id)
{
    PlaylistNode *cur;

    if (playlist == NULL) {
        return DS_ERR_NULL;
    }
    if (playlist->size == 0) {
        return DS_ERR_EMPTY;
    }

    cur = playlist->head;
    while (cur != NULL && cur->song->id != song_id) {
        cur = cur->next;
    }
    if (cur == NULL) {
        return DS_ERR_NOT_FOUND;
    }

    if (cur->prev != NULL) {
        cur->prev->next = cur->next;
    } else {

        playlist->head = cur->next;
    }

    if (cur->next != NULL) {
        cur->next->prev = cur->prev;
    } else {

        playlist->tail = cur->prev;
    }

    free(cur);
    playlist->size--;
    return DS_OK;
}

// ===== 【马铭彗负责的函数】 =====
DsStatus playlist_traverse(const Playlist *playlist, SongList *out)
{
    const PlaylistNode *cur;

    if (playlist == NULL || out == NULL) {
        return DS_ERR_NULL;
    }

    cur = playlist->head;
    while (cur != NULL) {
        DsStatus status = song_list_push(out, cur->song);

        if (status != DS_OK) {
            return status;
        }
        cur = cur->next;
    }

    return DS_OK;
}

int playlist_size(const Playlist *playlist)
{
    if (playlist == NULL) {
        return 0;
    }
    return playlist->size;
}

bool playlist_is_empty(const Playlist *playlist)
{
    if (playlist == NULL) {
        return true;
    }
    return playlist->size == 0;
}
