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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* 表头必须一字不差，多一个空格都算文件不对。 */
#define CSV_HEADER "id,title,artist,release_date,duration_sec"

/* 读一行用的缓冲区，当前数据集最长一行不到 200 字节。 */
#define CSV_LINE_MAX 1024

/* 时长合法范围，单位秒。 */
#define SONG_DURATION_MIN 1
#define SONG_DURATION_MAX 36000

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

/* ==================================================================
 * 三、几个只在本文件用的小工具
 * ==================================================================
 */

/* 去掉行尾的 \n 和 \r。
 * Windows 换行会留下一个 \r，不去掉的话表头比较和数字解析都会失败。
 */
static void strip_line_end(char *line)
{
    size_t len = strlen(line);

    while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
        len--;
        line[len] = '\0';
    }
}

/* 判断是不是空行（只有空格、制表符、换行）。空行不参与计数和解析。 */
static int is_blank_line(const char *line)
{
    const char *p = line;

    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') {
        p++;
    }
    return *p == '\0';
}

/* 把一个字段整段解析成整数。
 * 返回 1 表示整段都是数字且没有越界；返回 0 表示不是合法整数。
 * 注意这里只判断「是不是整数」，具体范围由调用方再校验。
 */
static int parse_long_field(const char *text, long *out_value)
{
    char *end_ptr = NULL;
    long value;

    if (text == NULL || *text == '\0') {
        return 0;
    }

    value = strtol(text, &end_ptr, 10);
    if (end_ptr == text || *end_ptr != '\0') {
        return 0;
    }

    *out_value = value;
    return 1;
}

static int is_leap_year(int year)
{
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

static int days_in_month(int year, int month)
{
    static const int table[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    if (month == 2 && is_leap_year(year)) {
        return 29;
    }
    return table[month - 1];
}

/* 校验并解析 8 位日期，例如 20240115。
 * 返回 1 表示是合法日期；返回 0 表示位数不对、含非数字、月份或日期越界。
 * 年份限制在 1900..2100，超出范围按非法处理。
 */
static int parse_release_date(const char *text, int *out_date)
{
    int year;
    int month;
    int day;
    int i;

    if (text == NULL || strlen(text) != 8) {
        return 0;
    }
    for (i = 0; i < 8; i++) {
        if (text[i] < '0' || text[i] > '9') {
            return 0;
        }
    }

    year = (text[0] - '0') * 1000 + (text[1] - '0') * 100 + (text[2] - '0') * 10
           + (text[3] - '0');
    month = (text[4] - '0') * 10 + (text[5] - '0');
    day = (text[6] - '0') * 10 + (text[7] - '0');

    if (year < 1900 || year > 2100) {
        return 0;
    }
    if (month < 1 || month > 12) {
        return 0;
    }
    if (day < 1 || day > days_in_month(year, month)) {
        return 0;
    }

    *out_date = year * 10000 + month * 100 + day;
    return 1;
}

/* 把一行的 5 个字段切开：前 4 个逗号换成 '\0'，fields 依次指向 5 段文字。
 * 返回 1 表示正好 5 个字段；返回 0 表示逗号数量不对（多了或少了）。
 * 注意：因为字段靠逗号分隔，歌名和歌手里不能含逗号，当前数据集满足这一点。
 */
static int split_fields(char *line, char *fields[5])
{
    int comma_count = 0;
    char *p = line;

    fields[0] = line;
    while (*p != '\0') {
        if (*p == ',') {
            if (comma_count >= 4) {
                return 0;
            }
            *p = '\0';
            comma_count++;
            fields[comma_count] = p + 1;
        }
        p++;
    }

    return comma_count == 4;
}

/* 解析并校验一行，把结果填进 song。
 * 返回 DS_OK 表示这一行完全合法；否则返回具体的错误码，调用方直接往上抛。
 */
static DsStatus fill_song_from_line(Song *song, char *line)
{
    char *fields[5];
    long id_value;
    long duration_value;
    int release_date;

    strip_line_end(line);
    if (!split_fields(line, fields)) {
        return DS_ERR_PARSE;
    }

    /* 1. 编号：必须是正整数。 */
    if (!parse_long_field(fields[0], &id_value) || id_value <= 0 || id_value > 2147483647L) {
        return DS_ERR_PARSE;
    }

    /* 2. 歌名、歌手：不能为空，也不能长到装不下（数组最后要留一个 '\0'）。 */
    if (fields[1][0] == '\0' || strlen(fields[1]) >= SONG_TITLE_MAX) {
        return DS_ERR_PARSE;
    }
    if (fields[2][0] == '\0' || strlen(fields[2]) >= SONG_ARTIST_MAX) {
        return DS_ERR_PARSE;
    }

    /* 3. 发行日期：8 位合法日期。 */
    if (!parse_release_date(fields[3], &release_date)) {
        return DS_ERR_PARSE;
    }

    /* 4. 时长：不是整数算格式错误，是整数但越界算时长越界，两者要分开报。 */
    if (!parse_long_field(fields[4], &duration_value)) {
        return DS_ERR_PARSE;
    }
    if (duration_value < SONG_DURATION_MIN || duration_value > SONG_DURATION_MAX) {
        return DS_ERR_INVALID_DURATION;
    }

    memset(song, 0, sizeof(*song));
    song->id = (int)id_value;
    memcpy(song->title, fields[1], strlen(fields[1]) + 1);
    memcpy(song->artist, fields[2], strlen(fields[2]) + 1);
    song->release_date = release_date;
    song->duration_sec = (int)duration_value;
    return DS_OK;
}

/* ==================================================================
 * 四、核心操作：读 CSV
 * ==================================================================
 */

/* 函数作用：读一个 CSV 文件，把里面的歌全部放进一个新建的 Song 数组。
 * 参数：path —— 文件路径；out_songs —— 用来接住数组地址；
 *       out_count —— 用来接住歌曲条数。
 * 返回：成功 DS_OK；参数是 NULL 返回 DS_ERR_NULL；文件打不开返回 DS_ERR_IO；
 *       表头或某一行格式不对返回 DS_ERR_PARSE；时长越界返回 DS_ERR_INVALID_DURATION；
 *       内存不够返回 DS_ERR_MEMORY。
 * 实现说明（两遍扫描）：
 *   第一遍只数「有几行数据」，用来一次性申请刚好的内存；
 *   第二遍才真正解析填充。
 *   中间任何一步失败都要把已申请的数组 free 掉，并保证 *out_songs 仍然是 NULL，
 *   不能把半份数据交出去。
 */
DsStatus song_store_load_csv(const char *path, Song **out_songs, int *out_count)
{
    FILE *file;
    char line[CSV_LINE_MAX];
    Song *songs;
    int data_lines = 0;
    int loaded = 0;

    if (path == NULL || out_songs == NULL || out_count == NULL) {
        return DS_ERR_NULL;
    }

    /* 先清空出口，后面任何失败返回时调用方手上都不会有野指针。 */
    *out_songs = NULL;
    *out_count = 0;

    file = fopen(path, "r");
    if (file == NULL) {
        return DS_ERR_IO;
    }

    /* 第一步：核对表头。 */
    if (fgets(line, sizeof(line), file) == NULL) {
        fclose(file);
        return DS_ERR_PARSE;
    }
    strip_line_end(line);
    if (strcmp(line, CSV_HEADER) != 0) {
        fclose(file);
        return DS_ERR_PARSE;
    }

    /* 第二步：第一遍扫描，数出有多少行数据，空行不算。 */
    while (fgets(line, sizeof(line), file) != NULL) {
        if (is_blank_line(line)) {
            continue;
        }
        data_lines++;
    }

    if (data_lines == 0) {
        fclose(file);
        return DS_OK;   /* 只有表头没有数据：不算错，返回 0 条 */
    }

    songs = (Song *)malloc((size_t)data_lines * sizeof(Song));
    if (songs == NULL) {
        fclose(file);
        return DS_ERR_MEMORY;
    }

    /* 第三步：回到文件开头，跳过表头，第二遍扫描逐行解析。 */
    rewind(file);
    if (fgets(line, sizeof(line), file) == NULL) {
        free(songs);
        fclose(file);
        return DS_ERR_PARSE;
    }

    while (loaded < data_lines && fgets(line, sizeof(line), file) != NULL) {
        DsStatus status;

        if (is_blank_line(line)) {
            continue;
        }

        status = fill_song_from_line(&songs[loaded], line);
        if (status != DS_OK) {
            free(songs);
            fclose(file);
            return status;
        }
        loaded++;
    }

    /* 两遍扫描的行数必须一致，不一致说明文件在两遍之间被改动过。 */
    if (loaded != data_lines) {
        free(songs);
        fclose(file);
        return DS_ERR_PARSE;
    }

    fclose(file);
    *out_songs = songs;
    *out_count = data_lines;
    return DS_OK;
}
