#ifndef MAIN_H
#define MAIN_H

/* YasArgResult: outcome of command-line argument parsing. */
typedef enum {
    YAS_ARG_OK = 0,     /* continue, *dir holds the starting directory */
    YAS_ARG_HELP = 1,   /* print help and exit EXIT_SUCCESS */
    YAS_ARG_VERSION = 2 /* print version and exit EXIT_SUCCESS */
} YasArgResult;

/* yas_parse_args: parse command-line arguments into *dir.
 * Returns YAS_ARG_OK when *dir is set and the app should run,
 * YAS_ARG_HELP when --help was given, YAS_ARG_VERSION when --version was given. */
YasArgResult yas_parse_args(int argc, char **argv, const char **dir);

#ifdef YAS_TEST_BUILD
/* yas_main: testable entry point for main(). */
int yas_main(int argc, char **argv);
#endif

#endif /* MAIN_H */
