/*
 * 文件：tools/gen_songs.c
 * 作用：批量生成测试用的歌曲 CSV，方便压测哈希表、Trie、AVL、堆。
 *
 * 用法：
 *   gen_songs <count> <seed> <output_csv>
 *   例如：gen_songs 1000 12345 build/test_songs.csv
 *
 * 生成的 CSV 表头固定为：
 *   id,title,artist,release_date,duration_sec
 *
 * 规则：
 *   - id 从 1 到 count 连续递增；
 *   - title 是 Song_000001 这种纯 ASCII 格式；
 *   - artist 在 Artist_001 到 Artist_050 之间循环；
 *   - release_date 是 19900101..20251231 之间的合法日期；
 *   - duration_sec 在 60..600 秒之间；
 *   - 随机数自己写（xorshift64），不用 rand()，所以同一个 seed 每次结果都一样。
 *
 * 退出码：成功 0；参数不对 1；文件打不开 1；写失败 1。
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* 随机数状态。种子为 0 时 xorshift 会一直输出 0，所以初始化时要避开 0。 */
static unsigned long long rng_state = 88172645463325252ULL;

static void rng_seed(unsigned long long seed)
{
    rng_state = (seed == 0ULL) ? 88172645463325252ULL : seed;
}

/* xorshift64：三步位移异或，又快又好复现。 */
static unsigned long long rng_next(void)
{
    unsigned long long x = rng_state;

    x ^= x << 13;
    x ^= x >> 7;
    x ^= x << 17;
    rng_state = x;
    return x;
}

/* 返回 [low, high] 里的整数，两端都能取到。 */
static int rng_range(int low, int high)
{
    unsigned long long span = (unsigned long long)(high - low + 1);

    return low + (int)(rng_next() % span);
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

static void print_usage(const char *program)
{
    printf("用法：%s <count> <seed> <output_csv>\n", program);
    printf("  count      ：要生成多少首，1..10000000\n");
    printf("  seed       ：随机种子，填同一个数结果完全一样\n");
    printf("  output_csv ：输出文件路径，例如 build/test_songs.csv\n");
}

int main(int argc, char **argv)
{
    long count;
    char *end_ptr = NULL;
    unsigned long seed;
    FILE *out;
    long i;

    if (argc != 4) {
        print_usage(argv[0]);
        return 1;
    }

    count = strtol(argv[1], &end_ptr, 10);
    if (end_ptr == argv[1] || *end_ptr != '\0' || count < 1 || count > 10000000L) {
        printf("count 参数不合法：%s\n", argv[1]);
        print_usage(argv[0]);
        return 1;
    }

    {
        char *seed_end = NULL;
        unsigned long parsed = strtoul(argv[2], &seed_end, 10);

        if (seed_end == argv[2] || *seed_end != '\0') {
            printf("seed 参数不合法：%s\n", argv[2]);
            print_usage(argv[0]);
            return 1;
        }
        seed = parsed;
    }

    out = fopen(argv[3], "w");
    if (out == NULL) {
        printf("打不开输出文件：%s\n", argv[3]);
        return 1;
    }

    if (fprintf(out, "id,title,artist,release_date,duration_sec\n") < 0) {
        printf("写文件失败：%s\n", argv[3]);
        fclose(out);
        return 1;
    }

    rng_seed((unsigned long long)seed);

    for (i = 0; i < count; i++) {
        int id = (int)(i + 1);
        int artist_index = (int)(i % 50) + 1;
        int year = rng_range(1990, 2025);
        int month = rng_range(1, 12);
        int day = rng_range(1, days_in_month(year, month));
        int release_date = year * 10000 + month * 100 + day;
        int duration_sec = rng_range(60, 600);

        if (fprintf(out, "%d,Song_%06d,Artist_%03d,%d,%d\n", id, id, artist_index,
                    release_date, duration_sec) < 0) {
            printf("写文件失败：%s\n", argv[3]);
            fclose(out);
            return 1;
        }
    }

    if (fclose(out) != 0) {
        printf("关闭输出文件失败：%s\n", argv[3]);
        return 1;
    }

    printf("已生成 %ld 首歌曲，写入 %s（seed=%lu）\n", count, argv[3], seed);
    return 0;
}
