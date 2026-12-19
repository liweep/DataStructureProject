/*
 * 文件：playlist.c
 * 负责：M5（双向链表播放列表）
 *
 * 这个文件做什么：
 *   维护一个可以随时增删的播放队列：往末尾追加、在指定位置插入、按歌曲编号删除，
 *   以及从头到尾列出现有的全部歌曲。同一首歌允许在队列里出现多次。
 *
 * 建议先写哪个函数：
 *   playlist_create -> playlist_push_back（最简单，先把链表跑通）
 *   -> playlist_traverse（能看到链表里有什么）-> playlist_insert_at
 *   -> playlist_remove_by_id -> playlist_destroy。
 */
#include "playlist.h"

#include <stddef.h>
#include <stdlib.h>

/* 链表节点：song 只保存地址，不负责释放歌曲本体。 */
typedef struct PlaylistNode {
    Song *song;
    struct PlaylistNode *prev;
    struct PlaylistNode *next;
} PlaylistNode;

/* 列表本体：head 是第一首，tail 是最后一首，size 是一共几首。 */
struct Playlist {
    PlaylistNode *head;
    PlaylistNode *tail;
    int size;
};

/* ==================================================================
 * 一、数据怎么存
 * ==================================================================
 *
 * 一句话：双向链表里每个节点记住前一个和后一个；head 是第一首，tail 是最后一首。
 *
 * PlaylistNode 里每个字段：
 *   song: 这首歌的地址（只保存地址，不负责释放）。
 *   prev: 前一个节点。第一首的 prev 是 NULL。
 *   next: 后一个节点。最后一首的 next 是 NULL。
 *
 * Playlist 本体：
 *   head: 第一首，空列表时是 NULL。
 *   tail: 最后一首，空列表时是 NULL。
 *   size: 一共几首。加一首要加 1，删一首要减 1，别忘了。
 *
 * 画成图（三首歌 A、B、C）：
 *
 *   NULL <- [A] <-> [B] <-> [C] -> NULL
 *          head                tail
 *
 * 为什么两个方向都要留：
 *   有 tail，往末尾加歌就不用从头走到尾；
 *   有 prev，删中间某个节点时一次就能改好前一个节点的 next，不用回头再找。
 *
 * 列表里放的是地址，所以同一首歌可以出现多次，占好几个节点，这是允许的。
 */

/* ==================================================================
 * 二、创建和释放
 * ==================================================================
 */

/* 函数作用：创建一个空列表。
 * 参数：无。
 * 返回：成功返回新列表的地址；内存不够返回 NULL。
 * 实现说明：
 *   只申请列表本体这一个东西。节点是后面加歌时才逐个申请的，
 *   所以空列表的 head 和 tail 都是 NULL，size 是 0。
 */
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

/* 函数作用：把列表里的所有节点都释放掉。
 * 参数：playlist —— 要释放的列表，可以是 NULL。
 * 返回：无。
 * 实现说明：
 *   从 head 一路往后走，每步先把 next 存下来再放当前节点，
 *   顺序反了就会在读 next 时访问已经释放的内存。
 *   节点里存的 Song 是别处申请的，一首都不能在这里 free。
 *   传 NULL 直接返回，这样调用方初始化失败时也能照常调用。
 */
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

/* ==================================================================
 * 三、核心操作
 * ==================================================================
 */

/* 函数作用：把一首歌加到列表最后，也就是排在 tail 后面。
 * 参数：playlist —— 目标列表；song —— 要加进来的歌曲地址。
 * 返回：成功 DS_OK；参数是 NULL 返回 DS_ERR_NULL；内存不够返回 DS_ERR_MEMORY。
 * 实现说明：
 *   新节点的 prev 一律先指向原来的 tail，next 一律是 NULL（它就是新的最后一首）。
 *   然后分两种情况接上：
 *     空列表：head 和 tail 都得指向它，因为现在只有这一首；
 *     非空表：原来的 tail 的 next 指向它，再把 tail 挪到它身上。
 *   空列表这种情况最容易漏 head，漏了之后遍历就什么都拿不到。
 */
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
        /* 原来是空列表，这一首既是第一首也是最后一首。 */
        playlist->head = node;
    } else {
        playlist->tail->next = node;
    }
    playlist->tail = node;

    playlist->size++;
    return DS_OK;
}

/* 函数作用：在指定位置插入一首歌。
 * 参数：playlist —— 目标列表；
 *       position —— 插到第几个位置，从 0 开始，合法范围是 0..size；
 *       song —— 要插入的歌曲地址。
 * 返回：成功 DS_OK；参数是 NULL 返回 DS_ERR_NULL；
 *       position 越界返回 DS_ERR_INVALID_ARG；内存不够返回 DS_ERR_MEMORY。
 * 实现说明：
 *   position 等于 size 时就是接在最后，直接复用 playlist_push_back，不用重复写指针。
 *   其余情况先走 position 步找到「原来站在这个位置上」的节点，记作 target，
 *   然后把新节点插到 target 前面。四根指针按下面的顺序改，一步都不能省：
 *     1) 新节点的 prev 指向 target 的前一个；
 *     2) 新节点的 next 指向 target；
 *     3) 前一个节点的 next 指向新节点 —— 但如果前一个不存在，
 *        说明 target 原来是第一首，这次是插到最前面，要改的是 head；
 *     4) 最后把 target 的 prev 改成新节点。
 *   第 3 步是最容易写错的地方：直接写 target->prev->next 而不判空，插到最前面就会崩溃。
 */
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

    /* 接在最后，和尾插完全一样。 */
    if (position == playlist->size) {
        return playlist_push_back(playlist, song);
    }

    node = (PlaylistNode *)malloc(sizeof(PlaylistNode));
    if (node == NULL) {
        return DS_ERR_MEMORY;
    }

    /* 走 position 步，停在原来站在这个位置上的节点。 */
    target = playlist->head;
    for (i = 0; i < position; i++) {
        target = target->next;
    }

    node->song = song;
    node->prev = target->prev;
    node->next = target;

    if (target->prev == NULL) {
        /* target 原来是第一首，新节点成了新的表头。 */
        playlist->head = node;
    } else {
        target->prev->next = node;
    }
    target->prev = node;

    playlist->size++;
    return DS_OK;
}

/* 函数作用：按编号删掉列表里第一首匹配的歌。
 * 参数：playlist —— 目标列表；song_id —— 要删的歌曲编号。
 * 返回：成功 DS_OK；playlist 是 NULL 返回 DS_ERR_NULL；
 *       列表本来就是空返回 DS_ERR_EMPTY；没找到这个编号返回 DS_ERR_NOT_FOUND。
 * 实现说明：
 *   第一步先找节点：从头顺着 next 走，找到第一个编号相同的就停，
 *   后面的同号节点一律不动；走到末尾还没找到就返回 DS_ERR_NOT_FOUND。
 *   第二步摘节点，要照顾三种位置，判断方法是看它的前后邻居在不在：
 *     前驱存在：让前驱的后继跳过 cur；
 *     前驱不存在：说明 cur 是第一首，要改 head；
 *     后继存在：让后继的前驱跳过 cur；
 *     后继不存在：说明 cur 是最后一首，要改 tail。
 *   这两个判断必须写成两个独立的 if，不能用 else if 串起来，
 *   因为列表只剩一首时前后两个条件同时成立，只有都执行，
 *   head 和 tail 才会一起变成 NULL，这才是空列表该有的样子。
 *   第三步释放节点、规模减一；节点里的 Song 是借用的，不在这里释放，
 *   真正的 Song 数组由集成层统一申请和释放。
 *   只删第一个匹配这条规则，靠第一步「找到即停」来保证。
 *   最后注意顺序：先改完前后邻居的指针，最后才 free(cur)。
 */
DsStatus playlist_remove_by_id(Playlist *playlist, int song_id)
{
    PlaylistNode *cur;

    if (playlist == NULL) {
        return DS_ERR_NULL;
    }
    if (playlist->size == 0) {
        return DS_ERR_EMPTY;
    }

    /* 找到第一个编号匹配的节点就停，后面的同号节点不动。 */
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
        /* 删的是第一首，表头往后挪。 */
        playlist->head = cur->next;
    }

    if (cur->next != NULL) {
        cur->next->prev = cur->prev;
    } else {
        /* 删的是最后一首，表尾往前挪。 */
        playlist->tail = cur->prev;
    }

    free(cur);
    playlist->size--;
    return DS_OK;
}

/* 函数作用：把列表从头到尾走一遍，把每首歌的地址放进 out。
 * 参数：playlist —— 目标列表；out —— 已经创建好的 SongList，结果往里放。
 * 返回：成功 DS_OK（空列表也是 DS_OK）；参数是 NULL 返回 DS_ERR_NULL；
 *       放进 out 时内存不够返回 DS_ERR_MEMORY。
 * 实现说明：
 *   只读操作，顺着 next 走，不改 head/tail/size，也不动任何节点的指针。
 *   空列表时循环一次都不进，直接返回 DS_OK，out 保持原样。
 *   每次 push 都要看返回值，扩容失败就把错误码原样往上带。
 */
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

/* ==================================================================
 * 四、查询/统计
 * ==================================================================
 */

/* 函数作用：取列表里一共有几首（已经写好，不用改）。
 * 参数：playlist —— 目标列表，可以是 NULL。
 * 返回：歌曲数量；playlist 是 NULL 时返回 0。
 * 实现说明：
 * 1. 这个函数已经写好，不需要你修改。
 */
int playlist_size(const Playlist *playlist)
{
    if (playlist == NULL) {
        return 0;
    }
    return playlist->size;
}

/* 函数作用：判断列表是不是空的（已经写好，不用改）。
 * 参数：playlist —— 目标列表，可以是 NULL。
 * 返回：空列表或 playlist 是 NULL 时返回 true，否则 false。
 * 实现说明：
 * 1. 这个函数已经写好，不需要你修改。
 */
bool playlist_is_empty(const Playlist *playlist)
{
    if (playlist == NULL) {
        return true;
    }
    return playlist->size == 0;
}
