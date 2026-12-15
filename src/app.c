/*
 * 文件：app.c
 * 模块：命令行菜单与系统集成（M1）
 * 标注：【手写框架】app_run 保留可运行的空流程，菜单与集成步骤由本人补写
 * 说明：负责加载数据、初始化各结构、菜单循环（F1-F7）与统一错误码提示。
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

int app_run(void)
{
    /* 【集成骨架】按 Day 3-7 的顺序补齐，主体逻辑由本人完成：
     *
     * Day 3 数据加载：
     *   1) song_store_load_csv("data/songs_163music.csv", &songs, &count)；
     *   2) 失败用 ds_status_message(status) 提示并返回 1，成功则 count 为条数。
     *
     * Day 4 建索引：
     *   3) date_tree = avl_create(SORT_KEY_RELEASE_DATE)、
     *      dur_tree  = avl_create(SORT_KEY_DURATION)；
     *      title_trie = trie_create()、artist_trie = trie_create()；
     *      table = hash_create(count * 2)、heap 按需创建；
     *   4) 遍历 songs[0..count-1] 逐个插入 avl/hash/trie；
     *      任一创建或插入失败，先回滚已建结构并 song_store_free，返回 1。
     *
     * Day 5 菜单循环：
     *   5) 打印 F1-F7 菜单（F1 浏览全部 / F2 按编号查 / F3 前缀搜 /
     *      F4 区间查询 / F5 Top-N / F6 播放列表 / F7 播放历史 / Q 退出）；
     *   6) fgets 读一行 -> 解析选项；EOF 与 q/Q 都视为退出；
     *      非法输入只提示不退出，循环继续。
     *
     * Day 6 结果反馈：
     *   7) 每个功能调对应模块，返回值非 DS_OK 时统一打印
     *      ds_status_message(status)，成功则打印结果列表；
     *   8) 展示 SongList 后调用 song_list_free(&tmp) 回收临时数组。
     *
     * Day 7 释放：
     *   9) 逆序释放：history_destroy / playlist_destroy / heap_destroy /
     *      trie_destroy(两棵) / avl_destroy(两棵) / hash_destroy；
     *  10) 最后 song_store_free(songs)，返回 0。
     *
     * 骨架占位：目前只返回 0，保证可编译可运行。
     */
    return 0;
}
