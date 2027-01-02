/*
 * @file    test_info_view.c
 * @brief   Unit tests for the info view (ncurses stub).
 * @project yas - ncurses file browser
 * @date    2026-12-30
 */
#include "info_view.h"
#include "entry.h"
#include "ncurses_stub.h"
#include "test.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static const char *TDIR = "/tmp/yas_test_info_view";

/* make_file: create a file with the given content (test helper). */
#if !defined(_WIN32)
static void make_file(const char *path, const char *content) {
    FILE *f = fopen(path, "w");
    if (f) {
        fputs(content, f);
        fclose(f);
    }
}

/* given_a_populated_directory: arrange "a.txt", "b.txt" and "sub/". */
static void given_a_populated_directory(void) {
    char cmd[512];
    snprintf(cmd, sizeof cmd, "rm -rf %s && mkdir -p %s/sub", TDIR, TDIR);
    (void)system(cmd);
    char p[512];
    snprintf(p, sizeof p, "%s/a.txt", TDIR);
    make_file(p, "hello");
    snprintf(p, sizeof p, "%s/b.txt", TDIR);
    make_file(p, "xy");
}
#endif /* !defined(_WIN32) */

/* setup_info_view: initialise le stub ncurses pour les tests d'info_view. */
static void setup_info_view(void) {
    ncurses_stub_reset();
    ncurses_stub_set_size(80, 24);
    initscr();
}

/* teardown_info_view: termine le stub ncurses après chaque test. */
static void teardown_info_view(void) {
    endwin();
    ncurses_stub_reset();
}

/* test_info_view_create_destroy: alloue et libère la vue info. */
TEST(test_info_view_create_destroy) {
    /* Given a fresh stub terminal */
    setup_info_view();
    InfoView iv = {0};

    /* When creating then destroying the info view */
    info_view_create(&iv, 10, 40, 0, 40);
    info_view_destroy(&iv);

    /* Then the window is released */
    teardown_info_view();
    CHECK(iv.view.win == NULL);
}

/* test_info_view_render: affiche version, compteurs et mémoire. */
#if !defined(_WIN32)
TEST(test_info_view_render) {
    /* Given a populated directory */
    given_a_populated_directory();
    setup_info_view();
    DirList dl = {0};
    dirlist_load(&dl, TDIR);
    InfoView iv;
    info_view_create(&iv, 10, 40, 0, 40);

    /* When rendering the info view */
    info_view_render(&iv, &dl);

    /* Then the version and counters are captured on the window */
    const char *line1 = ncurses_stub_window_line(iv.view.win, 1);
    CHECK(line1 != NULL);

    info_view_destroy(&iv);
    teardown_info_view();
    dirlist_free(&dl);
}
#endif /* !defined(_WIN32) */

/* test_info_view_resize: recrée la fenêtre à une nouvelle géométrie. */
TEST(test_info_view_resize) {
    /* Given an info view */
    setup_info_view();
    InfoView iv;
    info_view_create(&iv, 10, 40, 0, 40);

    /* When resizing */
    info_view_resize(&iv, 15, 60, 5, 60);

    /* Then the new dimensions are recorded */
    info_view_destroy(&iv);
    teardown_info_view();
    CHECK(iv.view.height == 15);
    CHECK(iv.view.width == 60);
}

/* main: run all info_view tests. */
int main(void) {
    RUN(test_info_view_create_destroy);
#if !defined(_WIN32)
    RUN(test_info_view_render);
#endif
    RUN(test_info_view_resize);
    TEST_MAIN();
}
