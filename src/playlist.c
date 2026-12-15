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
 * 写的时候按下面步骤：
 * 1. malloc 一个 Playlist，失败返回 NULL。
 * 2. head 和 tail 都置 NULL，size 置 0。
 * 3. 返回新列表的地址。
 * 写完把下面的占位 return 删掉。
 */
Playlist *playlist_create(void)
{
    return NULL;
}

/* 函数作用：把列表里的所有节点都释放掉。
 * 参数：playlist —— 要释放的列表，可以是 NULL。
 * 返回：无。
 * 写的时候按下面步骤：
 * 1. playlist 是 NULL 就直接返回。
 * 2. 从 head 开始，一个个往后走：每步先把 next 记下来，再 free 当前节点。
 *    先 free 就找不到下一个了。
 * 3. 节点里的 Song 不要 free，这里只放节点。
 * 4. 全部放完，再 free(playlist) 放列表本体。
 * 写完把下面的空实现删掉。
 */
void playlist_destroy(Playlist *playlist)
{
    if (playlist == NULL) {
        return;
    }
    /* 这里还差：从 head 一路放掉所有节点，再放列表本体。 */
}

/* ==================================================================
 * 三、核心操作
 * ==================================================================
 */

/* 函数作用：把一首歌加到列表最后，也就是排在 tail 后面。
 * 参数：playlist —— 目标列表；song —— 要加进来的歌曲地址。
 * 返回：成功 DS_OK；参数是 NULL 返回 DS_ERR_NULL；内存不够返回 DS_ERR_MEMORY。
 * 写的时候按下面步骤：
 * 1. playlist 或 song 是 NULL，返回 DS_ERR_NULL。
 * 2. malloc 一个新节点：song 存进去，prev 指向原来的 tail，next 置 NULL。
 * 3. 分两种情况把新节点接上：
 *    a) 原来是空列表（tail 是 NULL）：head 和 tail 都改成新节点；
 *       新节点的 prev 这时是 NULL，正好是第一首该有的样子。
 *    b) 原来不是空列表：让原来的 tail->next 指向新节点，再把 tail 改成新节点。
 * 4. size 加 1，返回 DS_OK；malloc 失败返回 DS_ERR_MEMORY。
 * 写完把下面的占位 return 删掉。
 */
DsStatus playlist_push_back(Playlist *playlist, Song *song)
{
    (void)playlist;
    (void)song;
    return DS_ERR_INVALID_ARG;
}

/* 函数作用：在指定位置插入一首歌。
 * 参数：playlist —— 目标列表；
 *       position —— 插到第几个位置，从 0 开始，合法范围是 0..size；
 *       song —— 要插入的歌曲地址。
 * 返回：成功 DS_OK；参数是 NULL 返回 DS_ERR_NULL；
 *       position 越界返回 DS_ERR_INVALID_ARG；内存不够返回 DS_ERR_MEMORY。
 * 写的时候按下面步骤：
 * 1. playlist 或 song 是 NULL，返回 DS_ERR_NULL。
 * 2. position 小于 0、或者大于 size，都算越界，返回 DS_ERR_INVALID_ARG。
 *    position 等于 size 是合法的，意思就是接在最后；小于 size 才是插在最前面或中间。
 * 3. position == size 时，直接照 playlist_push_back 的做法接在末尾就行。
 * 4. 其余情况先 malloc 一个新节点：song 存进去，prev 和 next 先置 NULL。
 * 5. 从 head 开始走 position 步，走到「原来站在 position 位置上的那个节点」，叫它 target。
 * 6. 把新节点接到 target 前面，一共要改四根指针，少一根链表就断：
 *    a) 新节点的 prev = target->prev；
 *    b) 新节点的 next = target；
 *    c) 如果 target->prev 不是 NULL，就让 target->prev->next = 新节点；
 *       如果它是 NULL，说明 target 原来是第一首，插到最前面了，
 *       这时要把 head 改成新节点；
 *    d) target->prev = 新节点。
 * 7. size 加 1，返回 DS_OK；malloc 失败返回 DS_ERR_MEMORY。
 * 写完把下面的占位 return 删掉。
 */
DsStatus playlist_insert_at(Playlist *playlist, int position, Song *song)
{
    (void)playlist;
    (void)position;
    (void)song;
    return DS_ERR_INVALID_ARG;
}

/* 函数作用：按编号删掉列表里第一首匹配的歌。
 * 参数：playlist —— 目标列表；song_id —— 要删的歌曲编号。
 * 返回：成功 DS_OK；playlist 是 NULL 返回 DS_ERR_NULL；
 *       列表本来就是空返回 DS_ERR_EMPTY；没找到这个编号返回 DS_ERR_NOT_FOUND。
 * 写的时候按下面步骤：
 * 1. playlist 是 NULL 返回 DS_ERR_NULL；size == 0 返回 DS_ERR_EMPTY。
 * 2. 从 head 开始往后走，找第一个 song->id 等于 song_id 的节点，叫它 cur。
 * 3. 找到链表末尾还是没找到，返回 DS_ERR_NOT_FOUND。
 * 4. 摘掉 cur 时要改哪几根指针，分三种情况：
 *    a) 删的是第一首（head）：head = cur->next；
 *       如果新的 head 不是 NULL，就把它的 prev 置 NULL（它现在没有前一个了）。
 *    b) 删的是最后一首（tail）：tail = cur->prev；
 *       如果新的 tail 不是 NULL，就把它的 next 置 NULL。
 *    c) 删的是中间的：cur->prev->next = cur->next；cur->next->prev = cur->prev。
 *    注意列表只剩一首时 a 和 b 会同时成立，改完之后 head 和 tail 都变成 NULL，
 *    这才是空列表该有的样子。
 * 5. free(cur) 放掉这个节点（Song 不要 free），size 减 1，返回 DS_OK。
 * 6. 只删第一个匹配的，后面还有同编号的不要动。
 * 写完把下面的占位 return 删掉。
 */
DsStatus playlist_remove_by_id(Playlist *playlist, int song_id)
{
    (void)playlist;
    (void)song_id;
    return DS_ERR_INVALID_ARG;
}

/* 函数作用：把列表从头到尾走一遍，把每首歌的地址放进 out。
 * 参数：playlist —— 目标列表；out —— 已经创建好的 SongList，结果往里放。
 * 返回：成功 DS_OK（空列表也是 DS_OK）；参数是 NULL 返回 DS_ERR_NULL；
 *       放进 out 时内存不够返回 DS_ERR_MEMORY。
 * 写的时候按下面步骤：
 * 1. playlist 或 out 是 NULL，返回 DS_ERR_NULL。
 * 2. size == 0 说明是空列表，直接返回 DS_OK，out 保持空着。
 * 3. 从 head 开始顺着 next 一个个走，每到一个节点就 song_list_push(out, node->song)。
 * 4. 每次 push 都要看返回值，不是 DS_OK 就立刻把这个错误码往上返回。
 * 5. 全部成功返回 DS_OK。只读不写，链表本身一点都不要改。
 * 写完把下面的占位 return 删掉。
 */
DsStatus playlist_traverse(const Playlist *playlist, SongList *out)
{
    (void)playlist;
    (void)out;
    return DS_ERR_INVALID_ARG;
}

/* ==================================================================
 * 四、查询/统计
 * ==================================================================
 */

/* 函数作用：取列表里一共有几首（已经写好，不用改）。
 * 参数：playlist —— 目标列表，可以是 NULL。
 * 返回：歌曲数量；playlist 是 NULL 时返回 0。
 * 写的时候按下面步骤：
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
 * 写的时候按下面步骤：
 * 1. 这个函数已经写好，不需要你修改。
 */
bool playlist_is_empty(const Playlist *playlist)
{
    if (playlist == NULL) {
        return true;
    }
    return playlist->size == 0;
}
