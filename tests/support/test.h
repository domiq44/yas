/*
 * @file    test.h
 * @brief   Minimal single-header unit-testing framework (no deps).
 * @project yas - ncurses file browser
 * @date    2026-11-29
 */
#ifndef YAS_TEST_H
#define YAS_TEST_H

/* Each test file is its own executable: define TEST() functions, RUN() them
 * from main(), and finish with TEST_MAIN(). */

#include <stdio.h>
#include <string.h>

static int g_test_run = 0;
static int g_test_fail = 0;
static const char *g_test_name = "";

/* TEST: declare a test function. */
#define TEST(name) static void name(void)

/* RUN: execute a test function, recording its name. */
#define RUN(fn)                                                                                              \
    do {                                                                                                     \
        g_test_name = #fn;                                                                                   \
        g_test_run++;                                                                                        \
        fn();                                                                                                \
    } while (0)

/* CHECK: assert a condition, reporting failures with file/line. */
#define CHECK(cond)                                                                                          \
    do {                                                                                                     \
        if (!(cond)) {                                                                                       \
            g_test_fail++;                                                                                   \
            fprintf(stderr, "    FAIL %s:%d  %s  [%s]\n", __FILE__, __LINE__, #cond, g_test_name);           \
        }                                                                                                    \
    } while (0)

/* CHECK_STR: assert two strings are equal. */
#define CHECK_STR(actual, expected)                                                                          \
    do {                                                                                                     \
        const char *_a = (actual);                                                                           \
        const char *_e = (expected);                                                                         \
        if (_a == NULL || strcmp(_a, _e) != 0) {                                                             \
            g_test_fail++;                                                                                   \
            fprintf(stderr, "    FAIL %s:%d  \"%s\" != \"%s\"  [%s]\n", __FILE__, __LINE__,                  \
                    _a ? _a : "(null)", _e, g_test_name);                                                    \
        }                                                                                                    \
    } while (0)

/* CHECK_INT: assert two integers are equal. */
#define CHECK_INT(actual, expected)                                                                          \
    do {                                                                                                     \
        long _a = (long)(actual);                                                                            \
        long _e = (long)(expected);                                                                          \
        if (_a != _e) {                                                                                      \
            g_test_fail++;                                                                                   \
            fprintf(stderr, "    FAIL %s:%d  %ld != %ld  [%s]\n", __FILE__, __LINE__, _a, _e, g_test_name);  \
        }                                                                                                    \
    } while (0)

/* TEST_MAIN: print the summary and return the process exit code. */
#define TEST_MAIN()                                                                                          \
    do {                                                                                                     \
        printf("  %d run, %d failed\n", g_test_run, g_test_fail);                                            \
        return g_test_fail == 0 ? 0 : 1;                                                                     \
    } while (0)

#endif /* YAS_TEST_H */