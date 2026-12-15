/*
 * 文件：app.c
 * 负责：M1（命令行菜单与整体流程）
 *
 * 这个文件做什么：
 *   把 song、avl、hash_table、trie、heap、playlist、history 这七个模块串起来，
 *   做成一个能跑的小程序：先加载数据 -> 再建好各种索引 -> 再反复读菜单 -> 最后全部释放。
 *
 * 建议先写哪个函数：
 *   这个文件只有 app_run 一个函数，按它注释里的四大步一小段一小段往里加。
 *   第一步只做「加载数据 + 打印一共有几首」，跑通了再往下加第二步。
 */
#include "app.h"
#include "avl.h"
#include "common.h"
#include "hash_table.h"
#include "heap.h"
#include "history.h"
#include "playlist.h"
#include "song.h"
#include "trie.h"

/* ==================================================================
 * 一、数据怎么存
 * ==================================================================
 *
 * app_run 里要准备这些东西，它们的关系是：
 *
 *   songs 数组（song_store_load_csv 一次性读进来，里面装着全部歌）
 *        |
 *        +-> 两棵 AVL 树：一棵按发行日期排、一棵按时长排（F4 区间查询要用）
 *        +-> 一张哈希表：按编号找歌（F2 精确查询要用）
 *        +-> 两棵 Trie：一棵放歌名、一棵放歌手（F3 前缀搜索要用）
 *        +-> 一个堆：其实 F5 直接用 heap_top_n 临时建堆就行，不用长期留着
 *        +-> 一个播放列表 Playlist：F6 用，运行中随时增删
 *        +-> 一个历史栈 History：F7 用，每播一首就压一首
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
 * 退出时的顺序（后建的先放，先建的后放）：
 *   1) history_destroy
 *   2) playlist_destroy
 *   3) heap_destroy（如果确实建了堆）
 *   4) trie_destroy（歌名树、歌手树各一次）
 *   5) avl_destroy（日期树、时长树各一次）
 *   6) hash_destroy
 *   7) 最后才 song_store_free(songs)
 *
 * 为什么 songs 一定放最后：
 *   前面那些结构里存的全是指向 songs 里元素的地址。
 *   songs 一放，这些地址就都失效了，所以必须让它们先把自己放干净，再放 songs。
 *
 * 中途哪一步失败怎么办：
 *   已经建好的结构按上面的逆序放掉，再 song_store_free(songs)，然后 return 1。
 *   千万不要直接 return，不然就漏内存了。
 */

/* ==================================================================
 * 三、核心操作：app_run 的四大步
 * ==================================================================
 */

/* 函数作用：程序的完整运行流程。现在只保留一句 return 0，保证能编译能运行。
 * 参数：无。
 * 返回：正常结束返回 0；数据加载失败或初始化失败返回 1（现在先直接返回 0）。
 * 写的时候按下面步骤，一共四大步。
 * 另外记得在文件顶部补上 #include <stdio.h>，下面要用 printf / fgets。
 *
 * 第 1 步：先加载数据
 *   1.1 声明两个变量：Song *songs = NULL;  int count = 0;
 *   1.2 调 song_store_load_csv("data/songs_163music.csv", &songs, &count)。
 *   1.3 返回值不是 DS_OK，就 printf("%s\n", ds_status_message(status))，然后 return 1。
 *   1.4 成功就打印一行「一共加载了 count 首歌」，方便确认文件读对了。
 *
 * 第 2 步：再建索引（一定要在数据加载成功之后）
 *   2.1 依次创建：
 *       date_tree   = avl_create(SORT_KEY_RELEASE_DATE);
 *       dur_tree    = avl_create(SORT_KEY_DURATION);
 *       table       = hash_create(count * 2);      // 格子比歌多一倍，链表就短
 *       title_trie  = trie_create();
 *       artist_trie = trie_create();
 *       playlist    = playlist_create();
 *       history     = history_create();
 *   2.2 上面任何一个返回 NULL，说明内存不够：
 *       把已经建好的按第二部分的逆序放掉，再 song_store_free(songs)，然后 return 1。
 *   2.3 用 for (i = 0; i < count; i++) 把每首歌都插进五个地方：
 *       avl_insert(date_tree, &songs[i]);
 *       avl_insert(dur_tree, &songs[i]);
 *       hash_insert(table, &songs[i]);
 *       trie_insert(title_trie, songs[i].title, &songs[i]);
 *       trie_insert(artist_trie, songs[i].artist, &songs[i]);
 *       任何一处返回的不是 DS_OK，都按 2.2 的办法回滚再 return 1。
 *       （数据里歌名重复是正常的，Trie 里本来就要挂多首。）
 *
 * 第 3 步：再循环菜单
 *   3.1 进一个 while (1) 循环，每轮先打印菜单：F1 到 F7 各一行说明，最后一行 Q 退出。
 *   3.2 用 fgets 读一整行，再看第一个字符判断按了哪个键。
 *   3.3 fgets 返回 NULL（读到文件末尾，比如按了 Ctrl+Z）就当退出。
 *   3.4 第一个字符是 q 或 Q 也退出循环。
 *   3.5 输入了看不懂的内容：只打印「没有这个选项」，然后 continue，不要退出。
 *   3.6 每个功能用完临时那个 SongList，马上 song_list_free，别攒到最后。
 *
 * 第 4 步：最后释放（不管从哪条路退出都要走到）
 *   4.1 按第二部分列的顺序把那些结构一个个放掉。
 *   4.2 最后 song_store_free(songs)。
 *   4.3 return 0。
 *
 * 现在函数体里只有一句 return 0，作用就是让程序先能编能跑。
 * 上面的步骤都写完之后，最后仍然要 return 0。
 */
int app_run(void)
{
    return 0;
}

/* ==================================================================
 * 四、查询/统计：菜单每一项调哪个函数
 * ==================================================================
 *
 * F1 浏览全部：
 *   不需要任何结构，直接 for (i = 0; i < count; i++) 打印 songs[i] 就行。
 *
 * F2 按编号查：
 *   hash_find(table, id) 拿到一个 Song *，打印这一首。
 *
 * F3 前缀搜歌名 / 歌手：
 *   trie_prefix_search(title_trie, 用户输入, &tmp)
 *   或者 trie_prefix_search(artist_trie, 用户输入, &tmp)，
 *   结果都在 tmp 里，打完 song_list_free(&tmp)。
 *
 * F4 区间查询：
 *   查发行日期：avl_range_query(date_tree, low, high, &tmp)；
 *   查时长：    avl_range_query(dur_tree, low, high, &tmp)。
 *
 * F5 Top-N 排行榜：
 *   heap_top_n(songs, count, n, key, &tmp)，结果已经是按字段值从大到小排好，
 *   直接顺序打印 tmp 就行。
 *
 * F6 播放列表：
 *   加一首：playlist_push_back(&pl, song) 或 playlist_insert_at(&pl, 位置, song)；
 *   删一首：playlist_remove_by_id(&pl, id)；
 *   看全部：playlist_traverse(&pl, &tmp) 之后打印 tmp。
 *
 * F7 播放历史：
 *   播一首：history_push(&his, song)；
 *   回上一首：history_pop(&his, &prev)；
 *   看当前：history_peek(&his)。
 *
 * 每个功能打印的套路都一样，记住顺序：
 *   1) 先看函数返回值，不是 DS_OK 就打印 ds_status_message(status)，然后 continue；
 *   2) 是 DS_OK 就把 tmp 里的歌一行一首打印出来；
 *   3) 最后一定 song_list_free(&tmp)，不然下一轮就漏内存了。
 */
