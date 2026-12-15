/*
 * 文件：song.c
 * 负责：M1（CSV 加载与 Song 数组释放）
 *
 * 这个文件做什么：
 *   把 CSV 文件里的歌一次性读进内存中的 Song 数组，程序退出前再整块释放。
 *   整个程序只有这里负责申请 Song 和释放 Song，别的模块都只保存 Song 的地址。
 *
 * 建议先写哪个函数：
 *   先看 song_store_free（只有一行，非常好懂），再写 song_store_load_csv。
 */
#include "song.h"

#include <stdlib.h>

/* ==================================================================
 * 一、数据怎么存
 * ==================================================================
 *
 * Song 是一条歌曲记录（定义在 common.h 里），字段含义：
 *   id:           编号，正整数，全表唯一，也是哈希表用的键。
 *   title:        歌名，最多 127 个字符，最后有一个 '\0' 结尾。
 *   artist:       歌手，同样最多 127 个字符。
 *   release_date: 发行日期，写成 8 位数字，例如 20240115 就是 2024 年 1 月 15 日。
 *   duration_sec: 时长，单位是秒，合法范围 1..36000（最长 10 小时）。
 *
 * CSV 文件是一行 5 个字段、用逗号隔开，第一行是表头，固定写：
 *   id,title,artist,release_date,duration_sec
 *   1,晴天,周杰伦,20030731,269
 *   2,稻香,周杰伦,20081015,223
 *
 * 读进来以后是一整块连续的内存：
 *   songs -> [Song0][Song1][Song2]...
 *   所以释放的时候一句 free(songs) 就够了，不需要一首一首 free。
 *
 * 这块内存什么时候创建、谁负责释放：
 *   song_store_load_csv 成功时创建，交给调用方（app_run）保存；
 *   程序退出前由 app_run 调 song_store_free 一次性释放。
 */

/* ==================================================================
 * 二、创建和释放
 * ==================================================================
 */

/* 函数作用：把 Song 数组整块释放掉（已经写好，不用改）。
 * 参数：songs —— song_store_load_csv 申请出来的数组，可以是 NULL。
 * 返回：无。
 * 写的时候按下面步骤：
 * 1. 这个函数已经写好，不需要你修改。
 * 2. 只需要知道：整个数组是一次 malloc 得到的，所以一次 free 就够，
 *    千万不要写循环去 free 数组里的每一条。
 */
void song_store_free(Song *songs)
{
    free(songs);
}

/* ==================================================================
 * 三、核心操作
 * ==================================================================
 */

/* 函数作用：读一个 CSV 文件，把里面的歌全部放进一个新建的 Song 数组。
 * 参数：path —— 文件路径；out_songs —— 用来接住数组地址；
 *       out_count —— 用来接住歌曲条数。
 * 返回：成功 DS_OK；参数是 NULL 返回 DS_ERR_NULL；文件打不开返回 DS_ERR_IO；
 *       表头或某一行格式不对返回 DS_ERR_PARSE（时长越界可以返回 DS_ERR_INVALID_DURATION）；
 *       内存不够返回 DS_ERR_MEMORY。
 * 写的时候按下面步骤：
 * 1. 三个参数里有 NULL 就返回 DS_ERR_NULL。
 *    同时先把 *out_songs 置 NULL、*out_count 置 0，
 *    这样万一中间失败了，调用方手上也不会留下一个指向废墟的地址。
 * 2. 用 fopen(path, "r") 打开文件，失败返回 DS_ERR_IO。
 * 3. 读第一行，核对表头是不是 id,title,artist,release_date,duration_sec。
 *    对不上就是文件不对，fclose 之后返回 DS_ERR_PARSE。
 * 4. 数一共几行数据：rewind 回到文件开头，跳过表头，一行一行读到文件末尾，
 *    空行不算。拿到条数后 malloc 出这么多 Song（失败返回 DS_ERR_MEMORY）。
 * 5. 再回到文件开头，跳过表头，逐行解析这 5 个字段并填进数组：
 *    id 用整数解析；title 和 artist 是字符串，要整段拷贝并且保证不超长度；
 *    release_date 和 duration_sec 都解析成整数。
 * 6. 每一行都要校验：id > 0；title 和 artist 不为空；release_date 是合法的 8 位日期；
 *    duration_sec 在 1..36000 之间。任何一条不合格，
 *    先把数组 free 掉，再返回 DS_ERR_PARSE（时长越界返回 DS_ERR_INVALID_DURATION）。
 *    重点：失败的时候不要留下半份数据，*out_songs 必须还是 NULL。
 * 7. 全部通过后写入 *out_songs 和 *out_count，fclose 关闭文件，返回 DS_OK。
 * 写完把下面的占位 return 删掉。
 */
DsStatus song_store_load_csv(const char *path, Song **out_songs, int *out_count)
{
    (void)path;
    (void)out_songs;
    (void)out_count;
    return DS_ERR_INVALID_ARG;
}
