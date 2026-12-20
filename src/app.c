/*
 * 文件：app.c
 * 负责：M1（命令行菜单与整体流程）
 * 标注：【AI 可辅助】菜单与集成代码，本人复核、编译、跑通后作为 V1.0 集成层
 *
 * 这个文件做什么：
 *   把 song、avl、hash_table、trie、heap、playlist、history 七个模块串起来，
 *   做成一个能跑的小程序：先加载数据 -> 再建好各种索引 -> 再反复读菜单 -> 最后全部释放。
 *
 * 这个文件不改任何核心算法：
 *   所有数据结构操作都调用各模块的公开函数，这里只负责「读输入、调函数、打印结果」。
 *   如果发现某个功能不好用，应该去改对应模块的 .c，而不是在这里绕过去自己写一遍。
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
/* 只有 Windows 需要这个头文件：用来把控制台代码页切成 UTF-8。
 * 非 Windows 平台这段不参与编译，不影响纯 C11。 */
#include <windows.h>
#endif

#include "app.h"
#include "avl.h"
#include "common.h"
#include "hash_table.h"
#include "heap.h"
#include "history.h"
#include "playlist.h"
#include "song.h"
#include "trie.h"

/* 数据文件可能的位置，程序按顺序试，第一个能打开的就用它。
 * 在 DataStructureProject 目录下运行命中第 1 条；
 * 在 build 目录运行或双击 exe（工作目录是 build）时命中第 2 条。
 */
static const char *const csv_candidates[] = {
    "data/songs_163music.csv",
    "../data/songs_163music.csv",
};

#define CSV_CANDIDATE_COUNT ((int)(sizeof(csv_candidates) / sizeof(csv_candidates[0])))

/* 读一行输入用的缓冲区长度，够放一个前缀和一行数字。 */
#define INPUT_MAX 256

/* ==================================================================
 * 一、数据怎么存
 * ==================================================================
 *
 * app_run 里要准备这些东西，它们的关系是：
 *
 *   songs 数组（song_store_load_csv 一次性读进来，里面装着全部歌）
 *        |
 *        +-> refs 地址表：把 &songs[0..count-1] 挨个存一遍
 *        +-> 两棵 AVL 树：一棵按发行日期排、一棵按时长排，用于区间查询
 *        +-> 一张哈希表：按编号找歌，查编号和校验编号都用它
 *        +-> 两棵 Trie：一棵放歌名、一棵放歌手，用于前缀搜索
 *        +-> 一个播放列表 Playlist：运行中随时增删，退出时统一释放
 *        +-> 一个历史栈 History：每播一首压一首，用于回退
 *
 * refs 为什么要有：
 *   heap.h 里的 heap_top_n 收的是 Song * 的数组（一堆指针），
 *   而 songs 是连续的 Song 本体，两者类型对不上。
 *   所以在启动时把每首歌的地址抄一份到 refs，排行榜功能直接把 refs 交给 heap_top_n。
 *
 * 最关键的一条约定：
 *   上面这些结构里存的都只是 songs 数组里那些 Song 的地址。
 *   真正申请 Song 内存的只有 song_store_load_csv 一个地方，
 *   所以最后也只需要 song_store_free(songs) 一次，
 *   其余结构释放的时候都只放自己的节点和自己的数组。
 */

/* ==================================================================
 * 二、创建和释放
 * ==================================================================
 *
 * 开始时的顺序（先有数据，才谈得上建索引）：
 *   1) song_store_load_csv 先把数据读进来，拿到 songs 和 count。
 *   2) 数据有了，再 avl_create 建两棵树、hash_create 建表、trie_create 建两棵前缀树。
 *   3) playlist_create、history_create 也在这里建好，一会儿菜单里就能直接用。
 *
 * 退出时的顺序（先各结构，后 Song 数组）：
 *   1) playlist_destroy
 *   2) history_destroy
 *   3) trie_destroy（歌名树、歌手树各一次）
 *   4) hash_destroy
 *   5) avl_destroy（日期树、时长树各一次）
 *   6) 各次查询用的 SongList：每个功能用完立刻 song_list_free，不攒到退出
 *   7) 最后才 song_store_free(songs)
 *
 * 为什么 songs 一定放最后：
 *   前面那些结构里存的全是指向 songs 里元素的地址。
 *   songs 一放，这些地址就都失效了，所以必须让它们先把自己放干净，再放 songs。
 *
 * 中途哪一步失败怎么办：
 *   统一跳到 cleanup 标签，已经建好的结构照上面顺序放掉，再 song_store_free(songs)。
 *   因为这些 destroy 都允许传 NULL，所以没建好的那几个直接跳过，不用逐个判断。
 */

/* ==================================================================
 * 三、几个小工具函数（只在本文件用）
 * ==================================================================
 */

/* 判断这个错误码要不要直接退出程序。
 * 只有内存不够和文件读写失败算致命错误，其余错误提示一句就回菜单。
 */
static int is_fatal(DsStatus status)
{
    return status == DS_ERR_MEMORY || status == DS_ERR_IO;
}

/* 打印一首歌：编号 | 歌名 | 歌手 | 发行日期 | 时长。 */
static void print_song(const Song *song)
{
    printf("%6d | %-28s | %-16s | %8d | %5d 秒\n", song->id, song->title,
           song->artist, song->release_date, song->duration_sec);
}

/* 打印一个 SongList 里的全部歌曲，前面带上序号。 */
static void print_song_list(const SongList *list)
{
    int i;

    for (i = 0; i < list->count; i++) {
        printf("%3d. ", i + 1);
        print_song(list->items[i]);
    }
}

/* 读一整行，去掉末尾的换行。
 * 返回 buf 表示读到了；返回 NULL 表示读不到（比如按了 Ctrl+Z），调用方应当退出。
 */
static char *read_line(char *buf, int size)
{
    size_t len;

    if (fgets(buf, size, stdin) == NULL) {
        return NULL;
    }

    len = strlen(buf);
    while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r')) {
        len--;
        buf[len] = '\0';
    }
    return buf;
}

/* 先打印提示语，再读一个整数。
 * 返回 1 表示读到了，0 表示输入不是整数（已经提示过，调用方 continue 即可）。
 */
static int read_int(const char *prompt, int *out_value)
{
    char buf[INPUT_MAX];
    char *end_ptr = NULL;
    long value;

    printf("%s", prompt);
    if (read_line(buf, sizeof(buf)) == NULL) {
        return 0;
    }

    value = strtol(buf, &end_ptr, 10);
    if (end_ptr == buf || *end_ptr != '\0') {
        printf("请输入一个整数。\n");
        return 0;
    }

    *out_value = (int)value;
    return 1;
}

/* 依次尝试候选路径加载数据。
 * 返回 DS_OK 时 used_path 指向真正读成功的那条路径；
 * 全部打不开就返回最后一次的错误码（DS_ERR_IO）；
 * 如果找到了文件但内容不对（DS_ERR_PARSE 等），立刻返回，不再试下一条。
 */
static DsStatus load_songs(const char **used_path, Song **out_songs, int *out_count)
{
    DsStatus status = DS_ERR_IO;
    int i;

    for (i = 0; i < CSV_CANDIDATE_COUNT; i++) {
        status = song_store_load_csv(csv_candidates[i], out_songs, out_count);
        if (status == DS_OK) {
            *used_path = csv_candidates[i];
            return DS_OK;
        }
        if (status != DS_ERR_IO) {
            *used_path = csv_candidates[i];
            return status;
        }
    }

    return status;
}

/* 打印主菜单。 */
static void print_menu(void)
{
    printf("\n===== 音乐库管理系统 =====\n");
    printf("1 按编号精确查询\n");
    printf("2 按歌名 / 歌手前缀检索\n");
    printf("3 按发行日期 / 时长区间筛选\n");
    printf("4 按发行日期 / 时长排序取前 N 首\n");
    printf("5 播放列表（插入、删除、遍历）\n");
    printf("6 播放历史（入栈、回退上一首）\n");
    printf("L 浏览全部歌曲\n");
    printf("Q 退出\n");
    printf("请选择：");
}

/* ==================================================================
 * 四、菜单各功能（每个函数对应一个菜单项）
 * ==================================================================
 */

/* 浏览全部歌曲（辅助功能，不属于需求 F1-F6）：不需要任何结构，直接顺序打印。 */
static void do_browse_all(const Song *songs, int count)
{
    int i;

    printf("\n共 %d 首：\n", count);
    for (i = 0; i < count; i++) {
        print_song(&songs[i]);
    }
}

/* 1. 按编号精确查询：交给哈希表，找不到就是没这个编号。 */
static int do_find_by_id(const HashTable *table)
{
    int id;
    Song *song;

    if (!read_int("请输入歌曲编号：", &id)) {
        return 0;
    }

    song = hash_find(table, id);
    if (song == NULL) {
        printf("未找到编号 %d 的歌曲。\n", id);
        return 0;
    }

    print_song(song);
    return 0;
}

/* 把一首歌放进 out，但同一首歌只放一次。
 * visited 是一张按歌曲总数分配的标记表，下标就是这首歌在 songs 数组里的位置：
 * 标记过就说明前面已经放过了，直接跳过。
 */
static DsStatus push_unique(SongList *out, Song *song, const Song *songs, int count,
                            unsigned char *visited)
{
    int slot = (int)(song - songs);

    if (slot < 0 || slot >= count) {
        return DS_OK;
    }
    if (visited[slot] != 0) {
        return DS_OK;
    }

    visited[slot] = 1;
    return song_list_push(out, song);
}

/* 把结果按歌曲编号从小到大排好。
 * 这里用插入排序：合并后的结果通常只有几十条，插入排序足够快，也不用额外引入 qsort。
 */
static void sort_by_song_id(SongList *list)
{
    int i;

    for (i = 1; i < list->count; i++) {
        Song *current = list->items[i];
        int j = i - 1;

        while (j >= 0 && list->items[j]->id > current->id) {
            list->items[j + 1] = list->items[j];
            j--;
        }
        list->items[j + 1] = current;
    }
}

/* 2. 按歌名或歌手前缀检索：歌名树和歌手树都查一遍，
 * 合并后按编号去重（visited 标记）、按编号升序输出。
 */
static int do_prefix_search(const Trie *title_trie, const Trie *artist_trie,
                            const Song *songs, int count, unsigned char *visited)
{
    char prefix[INPUT_MAX];
    SongList title_hits;
    SongList artist_hits;
    SongList merged;
    DsStatus status;
    int i;

    printf("请输入歌名或歌手的前缀：");
    if (read_line(prefix, sizeof(prefix)) == NULL) {
        return 0;
    }
    if (prefix[0] == '\0') {
        printf("前缀不能为空。\n");
        return 0;
    }

    status = song_list_init(&title_hits);
    if (status != DS_OK) {
        printf("%s\n", ds_status_message(status));
        return is_fatal(status);
    }

    status = song_list_init(&artist_hits);
    if (status != DS_OK) {
        printf("%s\n", ds_status_message(status));
        song_list_free(&title_hits);
        return is_fatal(status);
    }

    status = trie_prefix_search(title_trie, prefix, &title_hits);
    if (status == DS_OK) {
        status = trie_prefix_search(artist_trie, prefix, &artist_hits);
    }
    if (status == DS_OK) {
        status = song_list_init(&merged);
    }

    if (status == DS_OK) {
        /* 同一首歌可能既命中歌名又命中歌手，靠 visited 保证只出现一次。 */
        memset(visited, 0, (size_t)count);
        for (i = 0; i < title_hits.count && status == DS_OK; i++) {
            status = push_unique(&merged, title_hits.items[i], songs, count, visited);
        }
        for (i = 0; i < artist_hits.count && status == DS_OK; i++) {
            status = push_unique(&merged, artist_hits.items[i], songs, count, visited);
        }
        if (status == DS_OK) {
            sort_by_song_id(&merged);
        }
    }

    if (status == DS_OK) {
        if (merged.count == 0) {
            printf("没有匹配的记录。\n");
        } else {
            printf("命中 %d 首（按编号升序）：\n", merged.count);
            print_song_list(&merged);
        }
        song_list_free(&merged);
    } else {
        printf("%s\n", ds_status_message(status));
    }

    song_list_free(&artist_hits);
    song_list_free(&title_hits);
    return is_fatal(status);
}

/* 3. 按发行日期或时长区间筛选：日期树和时长树各一棵，闭区间 [low, high]。 */
static int do_range_query(const AvlTree *date_tree, const AvlTree *dur_tree)
{
    char mode[INPUT_MAX];
    SongList out;
    DsStatus status;
    int low;
    int high;

    printf("按发行日期查(1) 还是按时长查(2)：");
    if (read_line(mode, sizeof(mode)) == NULL) {
        return 0;
    }
    if (mode[0] != '1' && mode[0] != '2') {
        printf("没有这个选项。\n");
        return 0;
    }

    if (mode[0] == '1') {
        if (!read_int("起始日期（YYYYMMDD）：", &low)) {
            return 0;
        }
        if (!read_int("结束日期（YYYYMMDD）：", &high)) {
            return 0;
        }
    } else {
        if (!read_int("最短时长（秒）：", &low)) {
            return 0;
        }
        if (!read_int("最长时长（秒）：", &high)) {
            return 0;
        }
    }

    status = song_list_init(&out);
    if (status != DS_OK) {
        printf("%s\n", ds_status_message(status));
        return is_fatal(status);
    }

    status = (mode[0] == '1') ? avl_range_query(date_tree, low, high, &out)
                             : avl_range_query(dur_tree, low, high, &out);
    if (status == DS_OK) {
        if (out.count == 0) {
            printf("区间内没有歌曲。\n");
        } else {
            printf("区间 [%d, %d] 命中 %d 首：\n", low, high, out.count);
            print_song_list(&out);
        }
    } else {
        printf("%s\n", ds_status_message(status));
    }

    song_list_free(&out);
    return is_fatal(status);
}

/* 4. 按发行日期或时长排序取前 N 首：把 refs 交给 heap_top_n，它内部自己建小顶堆。 */
static int do_top_n(Song **refs, int count)
{
    char mode[INPUT_MAX];
    SongList out;
    DsStatus status;
    SortKey key;
    int n;

    printf("按时长排(1) 还是按发行日期排(2)：");
    if (read_line(mode, sizeof(mode)) == NULL) {
        return 0;
    }
    if (mode[0] != '1' && mode[0] != '2') {
        printf("没有这个选项。\n");
        return 0;
    }
    key = (mode[0] == '1') ? SORT_KEY_DURATION : SORT_KEY_RELEASE_DATE;

    if (!read_int("要取前几名：", &n)) {
        return 0;
    }

    status = song_list_init(&out);
    if (status != DS_OK) {
        printf("%s\n", ds_status_message(status));
        return is_fatal(status);
    }

    status = heap_top_n(refs, count, n, key, &out);
    if (status == DS_OK) {
        if (out.count == 0) {
            printf("没有可排行的歌曲。\n");
        } else {
            printf("前 %d 名（%s降序）：\n",
                   out.count, key == SORT_KEY_DURATION ? "时长" : "发行日期");
            print_song_list(&out);
        }
    } else {
        printf("%s\n", ds_status_message(status));
    }

    song_list_free(&out);
    return is_fatal(status);
}

/* 5. 播放列表：一个子菜单，反复操作同一个 Playlist。
 * 编号是否存在由这里先用 hash_find 校验，playlist 自己不依赖哈希表。
 */
static int do_playlist(Playlist *playlist, const HashTable *table)
{
    char choice[INPUT_MAX];

    for (;;) {
        printf("\n--- 播放列表（当前 %d 首）---\n", playlist_size(playlist));
        printf("1 追加到末尾   2 插入到指定位置   3 按编号删除   4 查看列表   0 返回\n");
        printf("请选择：");

        if (read_line(choice, sizeof(choice)) == NULL) {
            return 0;
        }
        if (choice[0] == '0') {
            return 0;
        }

        if (choice[0] == '1' || choice[0] == '2') {
            int id;
            Song *song;
            DsStatus status;

            if (!read_int("请输入歌曲编号：", &id)) {
                continue;
            }
            song = hash_find(table, id);
            if (song == NULL) {
                printf("编号 %d 不存在。\n", id);
                continue;
            }

            if (choice[0] == '1') {
                status = playlist_push_back(playlist, song);
            } else {
                int position;

                if (!read_int("插到第几个位置（0 表示最前面）：", &position)) {
                    continue;
                }
                status = playlist_insert_at(playlist, position, song);
            }

            if (status == DS_OK) {
                printf("已加入：《%s》。\n", song->title);
            } else {
                printf("%s\n", ds_status_message(status));
            }
            if (is_fatal(status)) {
                return 1;
            }
        } else if (choice[0] == '3') {
            int id;
            DsStatus status;

            if (!read_int("要删除的编号：", &id)) {
                continue;
            }
            status = playlist_remove_by_id(playlist, id);
            if (status == DS_OK) {
                printf("已删除编号 %d。\n", id);
            } else {
                printf("%s\n", ds_status_message(status));
            }
        } else if (choice[0] == '4') {
            SongList out;
            DsStatus status;

            status = song_list_init(&out);
            if (status != DS_OK) {
                printf("%s\n", ds_status_message(status));
                if (is_fatal(status)) {
                    return 1;
                }
                continue;
            }

            status = playlist_traverse(playlist, &out);
            if (status == DS_OK) {
                if (out.count == 0) {
                    printf("播放列表是空的。\n");
                } else {
                    printf("共 %d 首：\n", out.count);
                    print_song_list(&out);
                }
            } else {
                printf("%s\n", ds_status_message(status));
            }
            song_list_free(&out);
            if (is_fatal(status)) {
                return 1;
            }
        } else {
            printf("没有这个选项。\n");
        }
    }
}

/* 6. 播放历史：压栈 = 开始播这首，出栈 = 回到上一首。 */
static int do_history(History *history, const HashTable *table)
{
    char choice[INPUT_MAX];

    for (;;) {
        printf("\n--- 播放历史（栈深 %d）---\n", history_size(history));
        printf("1 播放一首（压栈）   2 回到上一首   3 查看当前   0 返回\n");
        printf("请选择：");

        if (read_line(choice, sizeof(choice)) == NULL) {
            return 0;
        }
        if (choice[0] == '0') {
            return 0;
        }

        if (choice[0] == '1') {
            int id;
            Song *song;
            DsStatus status;

            if (!read_int("请输入歌曲编号：", &id)) {
                continue;
            }
            song = hash_find(table, id);
            if (song == NULL) {
                printf("编号 %d 不存在。\n", id);
                continue;
            }

            status = history_push(history, song);
            if (status == DS_OK) {
                printf("正在播放：《%s》。\n", song->title);
            } else {
                printf("%s\n", ds_status_message(status));
            }
            if (is_fatal(status)) {
                return 1;
            }
        } else if (choice[0] == '2') {
            Song *left = NULL;
            Song *current;
            DsStatus status = history_pop(history, &left);

            if (status == DS_OK) {
                printf("已离开：《%s》。\n", left->title);
                current = history_peek(history);
                if (current != NULL) {
                    printf("现在回到：《%s》。\n", current->title);
                } else {
                    printf("播放历史已空。\n");
                }
            } else if (status == DS_ERR_EMPTY) {
                printf("没有可回退的历史。\n");
            } else {
                printf("%s\n", ds_status_message(status));
            }
        } else if (choice[0] == '3') {
            Song *current = history_peek(history);

            if (current == NULL) {
                printf("播放历史是空的。\n");
            } else {
                printf("当前播放：");
                print_song(current);
            }
        } else {
            printf("没有这个选项。\n");
        }
    }
}

/* ==================================================================
 * 五、核心操作：app_run 的四大步
 * ==================================================================
 */

/* 函数作用：程序的完整运行流程。
 * 参数：无。
 * 返回：正常结束返回 0；数据加载失败或初始化失败返回 1。
 */
int app_run(void)
{
    Song *songs = NULL;
    Song **refs = NULL;
    unsigned char *visited = NULL;
    const char *csv_path = NULL;
    int count = 0;
    AvlTree *date_tree = NULL;
    AvlTree *dur_tree = NULL;
    HashTable *table = NULL;
    Trie *title_trie = NULL;
    Trie *artist_trie = NULL;
    Playlist *playlist = NULL;
    History *history = NULL;
    DsStatus status;
    char choice[INPUT_MAX];
    int running = 1;
    int rc = 1;
    int i;

    /* ---------- 第 0 步：把控制台切到 UTF-8 ---------- */
#ifdef _WIN32
    /*
     * 中文 Windows 的控制台默认代码页是 GBK（936），
     * 而本程序的源码、CSV 数据和字符串常量全部是 UTF-8 字节。
     * 两边对不上就会出现两种情况：
     *   1) 程序打印的中文在 cmd 里显示成乱码；
     *   2) 用户输入的「中文前缀」是 GBK 字节，和 Trie 里的 UTF-8 对不上，搜不到结果。
     * 所以在任何输出之前先把控制台的输入、输出代码页都切成 UTF-8。
     * 非 Windows 平台没有这段，保持纯 C11。
     */
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    /* ---------- 第 1 步：先加载数据 ---------- */
    status = load_songs(&csv_path, &songs, &count);
    if (status != DS_OK) {
        printf("加载数据文件失败（已尝试 data/ 与 ../data/）：%s\n",
               ds_status_message(status));
        return 1;
    }
    if (count <= 0) {
        printf("文件 %s 里没有数据。\n", csv_path);
        song_store_free(songs);
        return 1;
    }
    printf("从 %s 加载了 %d 首歌。\n", csv_path, count);

    /* 顺手把每首歌的地址抄一份到 refs，排行榜的 heap_top_n 要用。 */
    refs = (Song **)malloc((size_t)count * sizeof(Song *));
    if (refs == NULL) {
        printf("内存分配失败。\n");
        song_store_free(songs);
        return 1;
    }
    for (i = 0; i < count; i++) {
        refs[i] = &songs[i];
    }

    /* 前缀检索去重用：一个位置标记一首歌，和 songs 数组一一对应。 */
    visited = (unsigned char *)malloc((size_t)count);
    if (visited == NULL) {
        printf("内存分配失败。\n");
        goto cleanup;
    }

    /* ---------- 第 2 步：再建索引 ---------- */
    date_tree = avl_create(SORT_KEY_RELEASE_DATE);
    dur_tree = avl_create(SORT_KEY_DURATION);
    table = hash_create(count * 2);
    title_trie = trie_create();
    artist_trie = trie_create();
    playlist = playlist_create();
    history = history_create();

    if (date_tree == NULL || dur_tree == NULL || table == NULL || title_trie == NULL
        || artist_trie == NULL || playlist == NULL || history == NULL) {
        printf("初始化索引失败：内存不够。\n");
        goto cleanup;
    }

    for (i = 0; i < count; i++) {
        status = avl_insert(date_tree, &songs[i]);
        if (status == DS_OK) {
            status = avl_insert(dur_tree, &songs[i]);
        }
        if (status == DS_OK) {
            status = hash_insert(table, &songs[i]);
        }
        if (status == DS_OK) {
            status = trie_insert(title_trie, songs[i].title, &songs[i]);
        }
        if (status == DS_OK) {
            status = trie_insert(artist_trie, songs[i].artist, &songs[i]);
        }
        if (status != DS_OK) {
            printf("建立索引失败（第 %d 首，编号 %d）：%s\n", i + 1, songs[i].id,
                   ds_status_message(status));
            goto cleanup;
        }
    }
    printf("索引建立完成：哈希表 %d 条、歌名树 %d 个节点、歌手树 %d 个节点。\n",
           hash_size(table), trie_node_count(title_trie), trie_node_count(artist_trie));

    /* ---------- 第 3 步：再循环菜单 ---------- */
    while (running) {
        print_menu();

        if (read_line(choice, sizeof(choice)) == NULL) {
            printf("\n");
            break;
        }

        if (choice[0] == 'q' || choice[0] == 'Q') {
            running = 0;
        } else if (choice[0] == 'l' || choice[0] == 'L') {
            do_browse_all(songs, count);
        } else if (choice[0] >= '1' && choice[0] <= '6' && choice[1] == '\0') {
            switch (choice[0]) {
            case '1':
                do_find_by_id(table);
                break;
            case '2':
                if (do_prefix_search(title_trie, artist_trie, songs, count, visited)) {
                    running = 0;
                }
                break;
            case '3':
                if (do_range_query(date_tree, dur_tree)) {
                    running = 0;
                }
                break;
            case '4':
                if (do_top_n(refs, count)) {
                    running = 0;
                }
                break;
            case '5':
                if (do_playlist(playlist, table)) {
                    running = 0;
                }
                break;
            case '6':
                if (do_history(history, table)) {
                    running = 0;
                }
                break;
            default:
                printf("没有这个选项。\n");
                break;
            }
        } else {
            printf("没有这个选项。\n");
        }
    }

    printf("程序结束。\n");
    rc = 0;

    /* ---------- 第 4 步：最后释放（正常退出和出错都走这里） ---------- */
cleanup:
    playlist_destroy(playlist);
    history_destroy(history);
    trie_destroy(title_trie);
    trie_destroy(artist_trie);
    hash_destroy(table);
    avl_destroy(date_tree);
    avl_destroy(dur_tree);
    free(visited);
    free(refs);
    song_store_free(songs);
    return rc;
}

/* ==================================================================
 * 六、菜单每一项调了哪个函数（对照用）
 * ==================================================================
 *
 * 1 按编号精确查询：  hash_find
 * 2 前缀检索：        trie_prefix_search（歌名树、歌手树各一次），
 *                      合并后用 visited 按编号去重，再按编号升序
 * 3 区间筛选：        avl_range_query（日期树 / 时长树各一棵）
 * 4 取前 N 首：       heap_top_n(refs, count, n, key, &out)
 * 5 播放列表：        playlist_push_back / playlist_insert_at /
 *                      playlist_remove_by_id / playlist_traverse
 * 6 播放历史：        history_push / history_pop / history_peek
 * L 浏览全部（辅助）：for 循环直接打印 songs[i]，不经过任何结构
 *
 * 每个功能打印的套路都一样：
 *   1) 先看函数返回值，不是 DS_OK 就打印 ds_status_message(status)；
 *   2) 是 DS_OK 就把结果里的歌一行一首打印出来；
 *   3) 临时那个 SongList 用完立刻 song_list_free，不然下一轮就漏内存了。
 *
 * 编号存在性校验放在集成层：
 *   播放列表和播放历史在输入编号后，先调 hash_find 确认这首歌存在，
 *   再交给对应模块去操作。
 *   这样 playlist.c 和 history.c 都不需要 include 哈希表的头文件，模块之间保持零依赖。
 */
