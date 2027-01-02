/*
 * @file    main.c
 * @brief   Program entry point: parse args and start the app.
 * @project yas - ncurses file browser
 * @date    2026-11-29
 */
#include "app.h"
#include "main.h"
#include "version.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* yas_print_help: print the usage help to stdout. */
static void yas_print_help(void) {
    printf("yas - ncurses file browser\n");
    printf("Usage: yas [OPTION] [DIR]\n");
    printf("\n");
    printf("Options:\n");
    printf("  --help     display this help and exit\n");
    printf("  --version  output version information and exit\n");
    printf("\n");
    printf("DIR is the directory to browse (defaults to the current directory).\n");
}

/* yas_print_version: print the version to stdout. */
static void yas_print_version(void) { printf("yas version %s\n", YAS_VERSION); }

/* yas_parse_args: parse command-line arguments into *dir.
 * Returns YAS_ARG_OK when *dir is set and the app should run,
 * YAS_ARG_HELP when --help was given, YAS_ARG_VERSION when --version was given.
 * Unknown options or more than one positional argument print a usage error
 * and return YAS_ARG_OK, keeping the first positional directory (or "." if
 * none was parsed). */
YasArgResult yas_parse_args(int argc, char **argv, const char **dir) {
    *dir = ".";
    int positional = 0;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--help") == 0) { return YAS_ARG_HELP; }
        if (strcmp(argv[i], "--version") == 0) { return YAS_ARG_VERSION; }
        if (argv[i][0] == '-' && argv[i][1] != '\0') {
            fprintf(stderr, "yas: unknown option '%s'\n", argv[i]);
            fprintf(stderr, "Try 'yas --help' for more information.\n");
            return YAS_ARG_OK;
        }
        positional++;
        if (positional > 1) {
            fprintf(stderr, "yas: too many arguments\n");
            fprintf(stderr, "Try 'yas --help' for more information.\n");
            return YAS_ARG_OK;
        }
        *dir = argv[i];
    }
    return YAS_ARG_OK;
}

/* main: run yas on argv[1], or on the last directory when no argument is
 * given, returning the process exit code. */
#ifndef YAS_TEST_BUILD
int main(int argc, char **argv) {
#else
int yas_main(int argc, char **argv) {
#endif
    const char *dir = ".";
    YasArgResult r = yas_parse_args(argc, argv, &dir);
    if (r == YAS_ARG_HELP) {
        yas_print_help();
        return EXIT_SUCCESS;
    }
    if (r == YAS_ARG_VERSION) {
        yas_print_version();
        return EXIT_SUCCESS;
    }
    /* Sans argument, passer NULL pour que app_run utilise last_dir (ou "."). */
    if (argc == 1) return app_run(NULL);
    return app_run(dir);
}
