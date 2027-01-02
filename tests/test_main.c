/*
 * @file    test_main.c
 * @brief   Unit tests for command-line argument parsing.
 * @project yas - ncurses file browser
 * @date    2026-12-31
 */
#include "main.h"
#include "test.h"

#include <string.h>

/* stub: app_run is ncurses-dependent and not linked in this test. */
static const char *g_last_dir;

int app_run(const char *dir) {
    g_last_dir = dir;
    return 0;
}

/* test_yas_main_help: yas_main with --help prints help and exits success. */
TEST(test_yas_main_help) {
    /* Given --help on the command line */
    char *argv[] = {"yas", "--help", NULL};

    /* When running yas_main */
    int rc = yas_main(2, argv);

    /* Then it exits successfully without calling app_run */
    CHECK_INT(rc, 0);
}

/* test_yas_main_version: yas_main with --version prints version and exits success. */
TEST(test_yas_main_version) {
    /* Given --version on the command line */
    char *argv[] = {"yas", "--version", NULL};

    /* When running yas_main */
    int rc = yas_main(2, argv);

    /* Then it exits successfully without calling app_run */
    CHECK_INT(rc, 0);
}

/* test_yas_main_no_args: yas_main with no args calls app_run with NULL so
 * app_run can restore the last directory (or "."). */
TEST(test_yas_main_no_args) {
    /* Given no arguments */
    char *argv[] = {"yas", NULL};

    /* When running yas_main with no arguments */
    g_last_dir = NULL;
    int rc = yas_main(1, argv);

    /* Then it delegates to app_run with NULL and returns its code */
    CHECK_INT(rc, 0);
    CHECK(g_last_dir == NULL);
}

/* test_parse_args_no_args: no args defaults to ".". */
TEST(test_parse_args_no_args) {
    /* Given no command-line arguments */
    char *argv[] = {"yas", NULL};
    const char *dir = NULL;

    /* When parsing */
    YasArgResult r = yas_parse_args(1, argv, &dir);

    /* Then it is OK and dir defaults to "." */
    CHECK_INT(r, YAS_ARG_OK);
    CHECK_STR(dir, ".");
}

/* test_parse_args_with_dir: a positional argument becomes the directory. */
TEST(test_parse_args_with_dir) {
    /* Given a directory argument */
    char *argv[] = {"yas", "/tmp/foo", NULL};
    const char *dir = NULL;

    /* When parsing */
    YasArgResult r = yas_parse_args(2, argv, &dir);

    /* Then it is OK and dir is the argument */
    CHECK_INT(r, YAS_ARG_OK);
    CHECK_STR(dir, "/tmp/foo");
}

/* test_parse_args_help: --help yields YAS_ARG_HELP. */
TEST(test_parse_args_help) {
    /* Given --help */
    char *argv[] = {"yas", "--help", NULL};
    const char *dir = NULL;

    /* When parsing */
    YasArgResult r = yas_parse_args(2, argv, &dir);

    /* Then it requests help */
    CHECK_INT(r, YAS_ARG_HELP);
}

/* test_parse_args_version: --version yields YAS_ARG_VERSION. */
TEST(test_parse_args_version) {
    /* Given --version */
    char *argv[] = {"yas", "--version", NULL};
    const char *dir = NULL;

    /* When parsing */
    YasArgResult r = yas_parse_args(2, argv, &dir);

    /* Then it requests version */
    CHECK_INT(r, YAS_ARG_VERSION);
}

/* test_parse_args_unknown_option: unknown option prints error but continues. */
TEST(test_parse_args_unknown_option) {
    /* Given an unknown option */
    char *argv[] = {"yas", "--foo", NULL};
    const char *dir = NULL;

    /* When parsing */
    YasArgResult r = yas_parse_args(2, argv, &dir);

    /* Then it is OK with default dir (error printed to stderr) */
    CHECK_INT(r, YAS_ARG_OK);
    CHECK_STR(dir, ".");
}

/* test_parse_args_too_many_args: more than one positional arg errors but
 * keeps the first one. */
TEST(test_parse_args_too_many_args) {
    /* Given two positional arguments */
    char *argv[] = {"yas", "/tmp/foo", "/tmp/bar", NULL};
    const char *dir = NULL;

    /* When parsing */
    YasArgResult r = yas_parse_args(3, argv, &dir);

    /* Then it is OK with the first positional as dir */
    CHECK_INT(r, YAS_ARG_OK);
    CHECK_STR(dir, "/tmp/foo");
}

/* test_parse_args_dir_after_option: directory after --help still returns help. */
TEST(test_parse_args_dir_after_option) {
    /* Given --help before a directory */
    char *argv[] = {"yas", "--help", "/tmp/foo", NULL};
    const char *dir = NULL;

    /* When parsing */
    YasArgResult r = yas_parse_args(3, argv, &dir);

    /* Then help takes precedence */
    CHECK_INT(r, YAS_ARG_HELP);
}

int main(void) {
    RUN(test_yas_main_help);
    RUN(test_yas_main_version);
    RUN(test_yas_main_no_args);
    RUN(test_parse_args_no_args);
    RUN(test_parse_args_with_dir);
    RUN(test_parse_args_help);
    RUN(test_parse_args_version);
    RUN(test_parse_args_unknown_option);
    RUN(test_parse_args_too_many_args);
    RUN(test_parse_args_dir_after_option);
    TEST_MAIN();
}
