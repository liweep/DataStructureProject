/*
 * 文件：tests/test_util.h
 * 作用：极简测试宏，不依赖任何第三方库。
 *
 * 怎么用：
 *   每个测试文件（tests/test_xxx.c）最前面 #include "test_util.h"，
 *   然后在 main 里用 DS_CHECK / DS_CHECK_EQ_INT / DS_CHECK_STR_EQ 逐条检查，
 *   最后一定要调用 DS_TEST_SUMMARY("测试名字"); 它负责打印统计并返回退出码。
 *
 * 测试失败先别慌：
 *   绝大多数 FAIL 是因为 src 里对应的核心函数还没实现（现在它们只是返回占位值）。
 *   先去 src/ 里找到对应的 .c 文件，按注释把那个函数写完，再重新编译运行，
 *   对应的测试就会变绿。不要为了让测试通过去改测试本身。
 *
 * 输出约定：
 *   [PASS] 说明文字
 *   [FAIL] 说明文字
 *   最后一行：测试名字: pass=N fail=M
 *   fail 大于 0 时 main 返回 1，ctest 就判定这个测试失败。
 */
#ifndef DS_TEST_UTIL_H
#define DS_TEST_UTIL_H

#include <stdio.h>
#include <string.h>

/* 两个计数器，每个测试文件单独编译，所以直接放 static 不会冲突。 */
static int ds_test_pass_count = 0;
static int ds_test_fail_count = 0;

/*
 * 最普通的检查：条件为真算通过。
 * cond 只会被计算一次（因为它只在 if 里出现一次）。
 */
#define DS_CHECK(cond, msg)                                                    \
    do {                                                                      \
        if (cond) {                                                           \
            ds_test_pass_count++;                                             \
            printf("[PASS] %s\n", (msg));                                     \
        } else {                                                              \
            ds_test_fail_count++;                                             \
            printf("[FAIL] %s\n", (msg));                                     \
        }                                                                     \
    } while (0)

/*
 * 整数比较：actual 和 expected 各自先存进临时变量，保证只计算一次
 * （避免 i++ 这种写法被算两遍导致结果错乱）。
 */
#define DS_CHECK_EQ_INT(actual, expected, msg)                                 \
    do {                                                                      \
        long long ds_t_actual = (long long)(actual);                          \
        long long ds_t_expected = (long long)(expected);                      \
        if (ds_t_actual == ds_t_expected) {                                   \
            ds_test_pass_count++;                                             \
            printf("[PASS] %s\n", (msg));                                     \
        } else {                                                              \
            ds_test_fail_count++;                                             \
            printf("[FAIL] %s (实际=%lld, 期望=%lld)\n", (msg),               \
                   ds_t_actual, ds_t_expected);                               \
        }                                                                     \
    } while (0)

/*
 * 字符串比较：用 strcmp，两边都先存进临时变量。
 * 任何一边是 NULL 都算失败，这样不会因为空指针直接崩溃。
 */
#define DS_CHECK_STR_EQ(actual, expected, msg)                                 \
    do {                                                                      \
        const char *ds_t_actual = (actual);                                   \
        const char *ds_t_expected = (expected);                               \
        if (ds_t_actual != NULL && ds_t_expected != NULL                      \
            && strcmp(ds_t_actual, ds_t_expected) == 0) {                     \
            ds_test_pass_count++;                                             \
            printf("[PASS] %s\n", (msg));                                     \
        } else {                                                              \
            ds_test_fail_count++;                                             \
            printf("[FAIL] %s (实际=\"%s\", 期望=\"%s\")\n", (msg),           \
                   ds_t_actual == NULL ? "(空指针)" : ds_t_actual,            \
                   ds_t_expected == NULL ? "(空指针)" : ds_t_expected);       \
        }                                                                     \
    } while (0)

/*
 * 收尾：打印 "名字: pass=N fail=M"，有失败就返回 1，全通过返回 0。
 * 只能在 main 里用，因为它自带 return。
 */
#define DS_TEST_SUMMARY(name)                                                  \
    do {                                                                      \
        printf("%s: pass=%d fail=%d\n", (name), ds_test_pass_count,           \
               ds_test_fail_count);                                           \
        return ds_test_fail_count > 0 ? 1 : 0;                                \
    } while (0)

#endif /* DS_TEST_UTIL_H */
