/*
 * 文件：tools/perf_bench.c
 * 模块：性能基准（M6）
 * 标注：【AI 可辅助】计时骨架与 CSV 输出由 AI 起草，计时口径与最终数值由本人核对
 *
 * 这个工具做什么：
 *   读一个 CSV 曲库文件，针对同一个功能用两种实现各跑一遍，把耗时写进结果 CSV，
 *   供报告画曲线。一共四组对比：
 *     hash_vs_linear       按编号查找：哈希表 vs 全表线性扫描
 *     trie_vs_linear       前缀检索：Trie vs 逐条字符串比较
 *     topn_vs_fullsort     前 N 名：小顶堆 vs 整体排序
 *     avl_range_vs_linear  区间查询：AVL 中序 vs 线性过滤（可选佐证）
 *
 * 用法：
 *   perf_bench <输入CSV> <输出CSV>
 *   例：perf_bench data/songs_100k.csv results/perf_100k.csv
 *
 * 计时口径（与 05 第九章一致）：
 *   1) Windows 用 QueryPerformanceCounter，其他平台退回 clock()；
 *   2) 每个测量点先预热 1 次（结果丢弃），再重复 3 次取平均；
 *   3) 计时区间只包住被测函数，不含 CSV 加载与文件写入；
 *      加载耗时单独记一条 load_csv，方便看出占比；
 *   4) 结果累加到 volatile 变量，防止编译器把调用优化掉；
 *   5) 重复次数与种子写进输出，同参数可复现。
 *
 * 空间口径（与 05 第 9.3 节一致的估算方式）：
 *   memory_kb 只统计「这个用例真正用到的那部分」：
 *     Song 本体按 count * sizeof(Song) 估算；
 *     SongList 指针数组按容量 * sizeof(Song *) 估算；
 *     各结构的节点按每节点固定字节数估算（见下方各 case 的注释）。
 *   真实峰值内存需要模块内挂 malloc 计数，这里统一用估算口径，
 *   同一份结果文件内所有行口径一致，不混用。
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#include <windows.h>
#else
#include <sys/stat.h>
#include <time.h>
#endif

#include "avl.h"
#include "common.h"
#include "hash_table.h"
#include "heap.h"
#include "song.h"
#include "trie.h"

/* 每个测量点重复次数；文档要求 3 次取平均。 */
#define BENCH_REPEAT 3

/* 随机种子，写进结果文件便于复现（与文档约定的种子一致）。 */
#define BENCH_SEED 20261215

/* 查找类用例的查询条数，三档规模用同一批查询。 */
#define QUERY_COUNT 100

/* 前缀类用例的前缀条数。 */
#define PREFIX_COUNT 20

/* 前缀最多取几个字节。UTF-8 一个汉字占 3 字节，取 6 字节约等于两个汉字，
 * 这样的前缀比较有区分度，命中集合不会大到把 Trie 的优势掩盖掉。 */
#define PREFIX_MAX_BYTES 6

/* 不命中的前缀：构造一个曲库里不可能出现的 ASCII 组合，用来测「查不到」这条路径。
 * 文档要求前缀集「命中与不命中各半」，全都命中会让两侧都在做大量结果拷贝。 */
#define PREFIX_MISS "qqq"

/* 时间单位换算成 KB。 */
#define BYTES_PER_KB 1024.0

/* 累加器：把每次调用的结果加进来，避免编译器认为调用没被使用而删掉。 */
static volatile unsigned long g_sink = 0;

/* ------------------------------------------------------------------
 * 计时
 * ------------------------------------------------------------------
 */
static double now_ms(void)
{
#ifdef _WIN32
    static LARGE_INTEGER frequency;
    static int ready = 0;
    LARGE_INTEGER counter;

    if (!ready) {
        QueryPerformanceFrequency(&frequency);
        ready = 1;
    }
    QueryPerformanceCounter(&counter);
    return 1000.0 * (double)counter.QuadPart / (double)frequency.QuadPart;
#else
    return 1000.0 * (double)clock() / (double)CLOCKS_PER_SEC;
#endif
}

/* 把耗时写进 CSV 的一行：case,scale,operation,avg_ms,memory_kb,repeat,seed。 */
static void write_row(FILE *out, const char *case_name, int scale, const char *operation,
                      double avg_ms, double memory_kb)
{
    fprintf(out, "%s,%d,%s,%.3f,%.1f,%d,%d\n", case_name, scale, operation, avg_ms,
            memory_kb, BENCH_REPEAT, BENCH_SEED);
}

/* 算出结果文件所在目录并尽量创建出来，失败就算了，后面 fopen 会报错。 */
static void ensure_parent_dir(const char *path)
{
    char buffer[1024];
    char *slash;
    size_t i;
    size_t len = strlen(path);

    if (len >= sizeof(buffer)) {
        return;
    }
    memcpy(buffer, path, len + 1);

    slash = NULL;
    for (i = 0; i < len; i++) {
        if (buffer[i] == '/' || buffer[i] == '\\') {
            slash = &buffer[i];
        }
    }
    if (slash == NULL) {
        return;
    }

    /* 从前往后逐段创建，兼容 results/ 这类多级目录。 */
    for (i = 0; i < (size_t)(slash - buffer); i++) {
        if (buffer[i] == '/' || buffer[i] == '\\') {
            char saved = buffer[i];

            buffer[i] = '\0';
            if (buffer[0] != '\0') {
#ifdef _WIN32
                _mkdir(buffer);
#else
                mkdir(buffer, 0755);
#endif
            }
            buffer[i] = saved;
        }
    }
    buffer[slash - buffer] = '\0';
#ifdef _WIN32
    _mkdir(buffer);
#else
    mkdir(buffer, 0755);
#endif
}

/* ------------------------------------------------------------------
 * 线性基线：所有对比都要一个「最笨但正确」的实现做参照
 * ------------------------------------------------------------------
 */

/* 按编号线性查找：从头到尾逐个比 id。 */
static const Song *linear_find_by_id(const Song *songs, int count, int song_id)
{
    int i;

    for (i = 0; i < count; i++) {
        if (songs[i].id == song_id) {
            return &songs[i];
        }
    }
    return NULL;
}

/* 按前缀线性匹配标题，并把命中的歌放进 out。
 * 关键点：它和 trie_prefix_search 做同样的事 —— 边走边收集，
 * 这样两边都付出了「构造结果列表」的代价，比较的才是检索本身。
 */
static int linear_prefix_collect(const Song *songs, int count, const char *prefix,
                                 SongList *out)
{
    size_t prefix_len = strlen(prefix);
    int hits = 0;
    int i;

    for (i = 0; i < count; i++) {
        if (strncmp(songs[i].title, prefix, prefix_len) == 0) {
            if (song_list_push(out, (Song *)&songs[i]) != DS_OK) {
                break;
            }
            hits++;
        }
    }
    return hits;
}

/* 线性区间过滤：逐条判断字段值是否落在闭区间里，同样把结果收进 out。 */
static int linear_range_collect(const Song *songs, int count, SortKey key, int low, int high,
                                SongList *out)
{
    int hits = 0;
    int i;

    for (i = 0; i < count; i++) {
        int value = (key == SORT_KEY_DURATION) ? songs[i].duration_sec
                                               : songs[i].release_date;

        if (value >= low && value <= high) {
            if (song_list_push(out, (Song *)&songs[i]) != DS_OK) {
                break;
            }
            hits++;
        }
    }
    return hits;
}

/* ------------------------------------------------------------------
 * 四组对比用例
 * ------------------------------------------------------------------
 */

/* 第一组：按编号查找。哈希表应当近似常数时间，线性扫描随规模上升。 */
static void bench_hash_vs_linear(FILE *out, const Song *songs, int count)
{
    HashTable *table;
    int *query_ids;
    double memory_kb;
    double hash_ms = 0.0;
    double linear_ms = 0.0;
    int query_count = (count < QUERY_COUNT) ? count : QUERY_COUNT;
    int i;
    int r;
    double t0;
    double t1;

    table = hash_create(count * 2);
    if (table == NULL) {
        printf("[warn] hash_create 失败，跳过 hash_vs_linear\n");
        return;
    }
    for (i = 0; i < count; i++) {
        if (hash_insert(table, (Song *)&songs[i]) != DS_OK) {
            break;
        }
    }

    /* 查询集固定为「等间隔抽取的已存在编号」，三档口径一致。 */
    query_ids = (int *)malloc((size_t)query_count * sizeof(int));
    if (query_ids == NULL) {
        hash_destroy(table);
        return;
    }
    for (i = 0; i < query_count; i++) {
        int index = (int)((long long)i * count / query_count);

        query_ids[i] = songs[index].id;
    }

    /* 哈希表：桶数组 + 每首歌一个链表节点（节点按 24 字节估算）。 */
    memory_kb = ((double)count * 2 * (double)sizeof(void *)
                 + (double)count * 24.0) / BYTES_PER_KB;

    t0 = now_ms();
    for (i = 0; i < query_count; i++) {
        g_sink += (hash_find(table, query_ids[i]) != NULL);
    }
    t1 = now_ms();  /* 预热，结果丢弃 */

    for (r = 0; r < BENCH_REPEAT; r++) {
        t0 = now_ms();
        for (i = 0; i < query_count; i++) {
            g_sink += (hash_find(table, query_ids[i]) != NULL);
        }
        t1 = now_ms();
        hash_ms += (t1 - t0);
    }
    hash_ms /= (double)BENCH_REPEAT;

    t0 = now_ms();
    for (i = 0; i < query_count; i++) {
        g_sink += (linear_find_by_id(songs, count, query_ids[i]) != NULL);
    }
    t1 = now_ms();

    for (r = 0; r < BENCH_REPEAT; r++) {
        t0 = now_ms();
        for (i = 0; i < query_count; i++) {
            g_sink += (linear_find_by_id(songs, count, query_ids[i]) != NULL);
        }
        t1 = now_ms();
        linear_ms += (t1 - t0);
    }
    linear_ms /= (double)BENCH_REPEAT;

    write_row(out, "hash_vs_linear", count, "hash_find", hash_ms, memory_kb);
    write_row(out, "hash_vs_linear", count, "linear_search", linear_ms, memory_kb);

    printf("hash_vs_linear    n=%-7d hash_find=%9.3f ms  linear=%9.3f ms\n", count, hash_ms,
           linear_ms);

    free(query_ids);
    hash_destroy(table);
}

/* 第二组：前缀检索。Trie 沿着前缀走，线性匹配要把每条标题都拿出来比。 */
static void bench_trie_vs_linear(FILE *out, const Song *songs, int count)
{
    Trie *trie;
    SongList tmp_list;
    char prefixes[PREFIX_COUNT][PREFIX_MAX_BYTES + 1];
    int prefix_count = (count < PREFIX_COUNT) ? count : PREFIX_COUNT;
    double memory_kb;
    double trie_ms = 0.0;
    double linear_ms = 0.0;
    int i;
    int r;
    double t0;
    double t1;

    trie = trie_create();
    if (trie == NULL) {
        printf("[warn] trie_create 失败，跳过 trie_vs_linear\n");
        return;
    }
    for (i = 0; i < count; i++) {
        if (trie_insert(trie, songs[i].title, (Song *)&songs[i]) != DS_OK) {
            break;
        }
    }

    /* 前缀集：偶数位取真实标题的前若干字节（命中），奇数位用固定前缀（不命中），
     * 三档规模都用同一套规则，保证命中与不命中各占一半。 */
    for (i = 0; i < prefix_count; i++) {
        if (i % 2 == 1) {
            strcpy(prefixes[i], PREFIX_MISS);
            continue;
        }

        {
            int index = (int)((long long)i * count / prefix_count);
            size_t len = strlen(songs[index].title);

            if (len > PREFIX_MAX_BYTES) {
                len = PREFIX_MAX_BYTES;
            }
            /* 避免截断在多字节汉字中间：末尾若是续字节就往前退。 */
            while (len > 0 && ((unsigned char)songs[index].title[len] & 0xC0) == 0x80) {
                len--;
            }
            if (len == 0) {
                len = 1;
            }
            memcpy(prefixes[i], songs[index].title, len);
            prefixes[i][len] = '\0';
        }
    }

    /* 查结果用的 SongList 只建一次，初始化和释放都不计入被测函数的耗时。 */
    if (song_list_init(&tmp_list) != DS_OK) {
        trie_destroy(trie);
        return;
    }

    /* Trie：节点数 * 每节点估算 56 字节（两个指针 + 字符 + SongList）。 */
    memory_kb = (double)trie_node_count(trie) * 56.0 / BYTES_PER_KB;

    /* 预热各一次，结果丢弃。 */
    song_list_clear(&tmp_list);
    trie_prefix_search(trie, prefixes[0], &tmp_list);
    song_list_clear(&tmp_list);
    linear_prefix_collect(songs, count, prefixes[0], &tmp_list);

    for (r = 0; r < BENCH_REPEAT; r++) {
        t0 = now_ms();
        for (i = 0; i < prefix_count; i++) {
            song_list_clear(&tmp_list);
            trie_prefix_search(trie, prefixes[i], &tmp_list);
            g_sink += (unsigned long)tmp_list.count;
        }
        t1 = now_ms();
        trie_ms += (t1 - t0);
    }
    trie_ms /= (double)BENCH_REPEAT;

    for (r = 0; r < BENCH_REPEAT; r++) {
        t0 = now_ms();
        for (i = 0; i < prefix_count; i++) {
            song_list_clear(&tmp_list);
            g_sink += (unsigned long)linear_prefix_collect(songs, count, prefixes[i],
                                                           &tmp_list);
        }
        t1 = now_ms();
        linear_ms += (t1 - t0);
    }
    linear_ms /= (double)BENCH_REPEAT;

    write_row(out, "trie_vs_linear", count, "trie_prefix_search", trie_ms, memory_kb);
    write_row(out, "trie_vs_linear", count, "linear_prefix_match", linear_ms, memory_kb);

    printf("trie_vs_linear    n=%-7d trie=%9.3f ms  linear=%9.3f ms\n", count, trie_ms,
           linear_ms);

    song_list_free(&tmp_list);
    trie_destroy(trie);
}

/* 第三组：前 N 名。N 远小于总数时堆占优；N 等于总数时两者趋同。 */
static void bench_topn_vs_fullsort(FILE *out, Song **refs, int count)
{
    SongList result;
    double memory_kb;
    double heap_ms = 0.0;
    double sort_ms = 0.0;
    double t0;
    double t1;
    int r;

    if (song_list_init(&result) != DS_OK) {
        return;
    }

    /* 堆和小顶堆都只占 N 个格子；N=10 时几乎不占空间。 */
    memory_kb = (double)10 * (double)sizeof(Song *) / BYTES_PER_KB;

    /* N = 10 的一轮。 */
    for (r = 0; r < BENCH_REPEAT; r++) {
        song_list_clear(&result);
        t0 = now_ms();
        heap_top_n(refs, count, 10, SORT_KEY_DURATION, &result);
        t1 = now_ms();
        g_sink += (unsigned long)result.count;
        heap_ms += (t1 - t0);
    }
    heap_ms /= (double)BENCH_REPEAT;

    song_list_clear(&result);
    full_sort_top_n(refs, count, 10, SORT_KEY_DURATION, &result);
    for (r = 0; r < BENCH_REPEAT; r++) {        song_list_clear(&result);
        t0 = now_ms();
        full_sort_top_n(refs, count, 10, SORT_KEY_DURATION, &result);
        t1 = now_ms();
        g_sink += (unsigned long)result.count;
        sort_ms += (t1 - t0);
    }
    sort_ms /= (double)BENCH_REPEAT;

    write_row(out, "topn_vs_fullsort", count, "heap_top_n_n10", heap_ms, memory_kb);
    write_row(out, "topn_vs_fullsort", count, "full_sort_top_n_n10", sort_ms, memory_kb);

    printf("topn_vs_fullsort  n=%-7d N=10      heap=%9.3f ms  fullsort=%9.3f ms\n", count,
           heap_ms, sort_ms);

    /* N 等于总数的退化情形，两者都退化成「整体排一遍」。 */
    heap_ms = 0.0;
    sort_ms = 0.0;

    /* 两个实现都先各跑一次预热，结果丢弃。 */
    song_list_clear(&result);
    heap_top_n(refs, count, count, SORT_KEY_DURATION, &result);

    for (r = 0; r < BENCH_REPEAT; r++) {
        song_list_clear(&result);
        t0 = now_ms();
        heap_top_n(refs, count, count, SORT_KEY_DURATION, &result);
        t1 = now_ms();
        g_sink += (unsigned long)result.count;
        heap_ms += (t1 - t0);
    }
    heap_ms /= (double)BENCH_REPEAT;

    song_list_clear(&result);
    full_sort_top_n(refs, count, count, SORT_KEY_DURATION, &result);
    for (r = 0; r < BENCH_REPEAT; r++) {
        song_list_clear(&result);
        t0 = now_ms();
        full_sort_top_n(refs, count, count, SORT_KEY_DURATION, &result);
        t1 = now_ms();
        g_sink += (unsigned long)result.count;
        sort_ms += (t1 - t0);
    }
    sort_ms /= (double)BENCH_REPEAT;

    /* N 等于总数时结果列表要装下全部地址。 */
    memory_kb = (double)count * (double)sizeof(Song *) / BYTES_PER_KB;
    write_row(out, "topn_vs_fullsort", count, "heap_top_n_nall", heap_ms, memory_kb);
    write_row(out, "topn_vs_fullsort", count, "full_sort_top_n_nall", sort_ms, memory_kb);

    printf("topn_vs_fullsort  n=%-7d N=总数    heap=%9.3f ms  fullsort=%9.3f ms\n", count,
           heap_ms, sort_ms);

    song_list_free(&result);
}

/* 第四组（可选佐证）：区间查询。AVL 只走落在区间里的分支，线性要全表过一遍。 */
static void bench_avl_range_vs_linear(FILE *out, const Song *songs, int count)
{
    AvlTree *tree;
    SongList result;
    double memory_kb;
    double avl_ms = 0.0;
    double linear_ms = 0.0;
    int low = 595;
    int high = 600;
    int r;
    double t0;
    double t1;

    tree = avl_create(SORT_KEY_DURATION);
    if (tree == NULL) {
        printf("[warn] avl_create 失败，跳过 avl_range_vs_linear\n");
        return;
    }
    for (int i = 0; i < count; i++) {
        avl_insert(tree, (Song *)&songs[i]);
    }
    if (song_list_init(&result) != DS_OK) {
        avl_destroy(tree);
        return;
    }

    /* AVL：每首歌一个节点，按 40 字节估算（Song* + 高度 + 两个指针）。 */
    memory_kb = (double)count * 40.0 / BYTES_PER_KB;

    /* 预热各一次，结果丢弃。 */
    song_list_clear(&result);
    avl_range_query(tree, low, high, &result);
    song_list_clear(&result);
    linear_range_collect(songs, count, SORT_KEY_DURATION, low, high, &result);

    for (r = 0; r < BENCH_REPEAT; r++) {
        song_list_clear(&result);
        t0 = now_ms();
        avl_range_query(tree, low, high, &result);
        t1 = now_ms();
        g_sink += (unsigned long)result.count;
        avl_ms += (t1 - t0);
    }
    avl_ms /= (double)BENCH_REPEAT;

    for (r = 0; r < BENCH_REPEAT; r++) {
        song_list_clear(&result);
        t0 = now_ms();
        g_sink += (unsigned long)linear_range_collect(songs, count, SORT_KEY_DURATION, low,
                                                      high, &result);
        t1 = now_ms();
        linear_ms += (t1 - t0);
    }
    linear_ms /= (double)BENCH_REPEAT;

    write_row(out, "avl_range_vs_linear", count, "avl_range_query", avl_ms, memory_kb);
    write_row(out, "avl_range_vs_linear", count, "linear_filter", linear_ms, memory_kb);

    printf("avl_range_vs_linear n=%-6d [%d,%d]  avl=%9.3f ms  linear=%9.3f ms\n", count, low,
           high, avl_ms, linear_ms);

    song_list_free(&result);
    avl_destroy(tree);
}

/* ------------------------------------------------------------------
 * 主流程
 * ------------------------------------------------------------------
 */
int main(int argc, char **argv)
{
    Song *songs = NULL;
    Song **refs = NULL;
    int count = 0;
    FILE *out;
    DsStatus status;
    double t0;
    double t1;
    double load_ms;
    double memory_kb;
    int i;

    if (argc != 3) {
        printf("用法：%s <输入CSV> <输出CSV>\n", argv[0]);
        printf("例：  %s data/songs_100k.csv results/perf_100k.csv\n", argv[0]);
        return 2;
    }

    /* 加载单独计时，不进任何用例的耗时区间。 */
    t0 = now_ms();
    status = song_store_load_csv(argv[1], &songs, &count);
    t1 = now_ms();
    load_ms = t1 - t0;

    if (status != DS_OK || songs == NULL || count <= 0) {
        printf("加载 %s 失败：%s\n", argv[1], ds_status_message(status));
        return 1;
    }
    printf("已加载 %s：%d 首，耗时 %.3f ms\n\n", argv[1], count, load_ms);

    refs = (Song **)malloc((size_t)count * sizeof(Song *));
    if (refs == NULL) {
        printf("内存不足\n");
        song_store_free(songs);
        return 1;
    }
    for (i = 0; i < count; i++) {
        refs[i] = &songs[i];
    }

    ensure_parent_dir(argv[2]);
    out = fopen(argv[2], "w");
    if (out == NULL) {
        printf("无法写入 %s\n", argv[2]);
        free(refs);
        song_store_free(songs);
        return 1;
    }

    fprintf(out, "case,scale,operation,avg_ms,memory_kb,repeat,seed\n");

    /* 加载耗时也记一行，方便说明它不占用例时间。 */
    memory_kb = (double)count * (double)sizeof(Song) / BYTES_PER_KB;
    write_row(out, "load_csv", count, "song_store_load_csv", load_ms, memory_kb);
    printf("load_csv          n=%-7d load=%9.3f ms\n", count, load_ms);

    bench_hash_vs_linear(out, songs, count);
    bench_trie_vs_linear(out, songs, count);
    bench_topn_vs_fullsort(out, refs, count);
    bench_avl_range_vs_linear(out, songs, count);

    fclose(out);
    free(refs);
    song_store_free(songs);

    printf("\n结果已写入 %s（每行：case,scale,operation,avg_ms,memory_kb,repeat,seed）\n",
           argv[2]);
    printf("校验值（防止编译器优化）：%lu\n", g_sink);
    return 0;
}
