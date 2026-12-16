/*
 * 文件：playlist.c
 * 模块：双向链表播放列表（M5）
 * 标注：【手写框架】结构体已在本文件内定义，核心算法由本人补写
 * 说明：节点保存借用 Song *，允许重复歌曲。
 */
#include "playlist.h"

#include <stddef.h>

/* 双向链表节点：prev/next 让首尾插删都能 O(1) 完成。 */
typedef struct PlaylistNode {
    Song *song;
    struct PlaylistNode *prev;
    struct PlaylistNode *next;
} PlaylistNode;

/* 播放列表本体：head/tail 首尾指针，size 便于 O(1) 取长度。 */
struct Playlist {
    PlaylistNode *head;
    PlaylistNode *tail;
    int size;
};

Playlist *playlist_create(void)
{
    /* TODO【手写】：
     * 1. malloc 一个 Playlist，失败返回 NULL。
     * 2. head = tail = NULL，size = 0。
     * 3. 返回句柄。
     * 骨架占位，完成后删除。
     */
    return NULL;
}

void playlist_destroy(Playlist *playlist)
{
    /* TODO【手写】：
     * 1. playlist 为 NULL 直接返回。
     * 2. 从 head 起逐个保存 next 后 free 节点，直到 NULL。
     * 3. 只释放节点，不释放 Song。
     * 4. 最后 free(playlist) 本体。
     * 骨架占位，完成后删除。
     */
    if (playlist == NULL) {
        return;
    }
    /* 判空后仍无释放动作，属占位代码。 */
}

DsStatus playlist_push_back(Playlist *playlist, Song *song)
{
    /* TODO【手写】：
     * 1. playlist 或 song 为 NULL 返回 DS_ERR_NULL。
     * 2. new 一个 PlaylistNode：song 赋值，prev = tail，next = NULL。
     * 3. 空表时 head = tail = 新节点；否则 tail->next = 新节点，再 tail = 新节点。
     * 4. size++，返回 DS_OK；分配失败返回 DS_ERR_MEMORY。
     * 骨架占位，完成后删除。
     */
    (void)playlist;
    (void)song;
    return DS_ERR_INVALID_ARG;
}

DsStatus playlist_insert_at(Playlist *playlist, int position, Song *song)
{
    /* TODO【手写】：
     * 1. playlist 或 song 为 NULL 返回 DS_ERR_NULL。
     * 2. position 合法范围是 0..size，越界返回 DS_ERR_INVALID_ARG。
     * 3. 为 0 等价头插，为 size 等价尾插（可直接复用尾插逻辑）。
     * 4. 中间位置：从头（或从尾，选更近的一端）走 position 步找到目标节点，
     *    new 节点后接好 prev/next 四根指针。
     * 5. size++，返回 DS_OK；分配失败返回 DS_ERR_MEMORY。
     * 骨架占位，完成后删除。
     */
    (void)playlist;
    (void)position;
    (void)song;
    return DS_ERR_INVALID_ARG;
}

DsStatus playlist_remove_by_id(Playlist *playlist, int song_id)
{
    /* TODO【手写】：
     * 1. playlist 为 NULL 返回 DS_ERR_NULL；size == 0 返回 DS_ERR_EMPTY。
     * 2. 从 head 起找第一个 song->id == song_id 的节点。
     * 3. 未找到返回 DS_ERR_NOT_FOUND。
     * 4. 摘除时更新 prev->next / next->prev，并处理删的是 head 或 tail 的情况。
     * 5. free 节点，size--，返回 DS_OK（只删第一个匹配）。
     * 骨架占位，完成后删除。
     */
    (void)playlist;
    (void)song_id;
    return DS_ERR_INVALID_ARG;
}

DsStatus playlist_traverse(const Playlist *playlist, SongList *out)
{
    /* TODO【手写】：
     * 1. playlist 或 out 为 NULL 返回 DS_ERR_NULL。
     * 2. 空表（size == 0）返回 DS_OK，out 保持为空。
     * 3. 从 head 到尾顺序遍历，逐个 song_list_push(out, node->song)。
     * 4. push 返回非 DS_OK 时立即向上传递错误码。
     * 5. 全部成功返回 DS_OK；不修改链表本身。
     * 骨架占位，完成后删除。
     */
    (void)playlist;
    (void)out;
    return DS_ERR_INVALID_ARG;
}

/* 简单取值：空句柄返回 0。 */
int playlist_size(const Playlist *playlist)
{
    if (playlist == NULL) {
        return 0;
    }
    return playlist->size;
}

/* 简单判定：空句柄视为空。 */
bool playlist_is_empty(const Playlist *playlist)
{
    if (playlist == NULL) {
        return true;
    }
    return playlist->size == 0;
}
