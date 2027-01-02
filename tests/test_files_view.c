/*
 * @file    test_files_view.c
 * @brief   Unit tests for the files list view (ncurses stub).
 * @project yas - ncurses file browser
 * @date    2026-12-30
 */
#include "files_view.h"
#include "entry.h"
#include "ncurses_stub.h"
#include "test.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static const char *TDIR = "/tmp/yas_test_files_view";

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

/* setup_files_view: initialise le stub ncurses pour les tests de files_view. */
static void setup_files_view(void) {
    ncurses_stub_reset();
    ncurses_stub_set_size(80, 24);
    initscr();
}

/* teardown_files_view: termine le stub ncurses après chaque test. */
static void teardown_files_view(void) {
    endwin();
    ncurses_stub_reset();
}

/* test_files_view_create_destroy: alloue et libère la vue fichiers. */
TEST(test_files_view_create_destroy) {
    /* Given a fresh stub terminal */
    setup_files_view();
    FilesView fv = {0};

    /* When creating then destroying the files view */
    files_view_create(&fv, 20, 30, 1, 0);
    files_view_destroy(&fv);

    /* Then the window is released */
    teardown_files_view();
    CHECK(fv.view.win == NULL);
}

/* test_files_view_move_selection: déplace la sélection et clampe. */
#if !defined(_WIN32)
TEST(test_files_view_move_selection) {
    /* Given a populated directory */
    given_a_populated_directory();
    setup_files_view();
    DirList dl = {0};
    dirlist_load(&dl, TDIR);
    FilesView fv;
    files_view_create(&fv, 20, 30, 1, 0);
    files_view_set_dir(&fv, &dl);

    /* When moving the selection down twice */
    files_view_move(&fv, 1);
    files_view_move(&fv, 1);

    /* Then the selection is at index 2 ("b.txt") */
    CHECK_INT(files_view_selected(&fv), 2);

    files_view_destroy(&fv);
    teardown_files_view();
    dirlist_free(&dl);
}

/* test_files_view_set_selection: saute directement à un index. */
TEST(test_files_view_set_selection) {
    /* Given a populated directory */
    given_a_populated_directory();
    setup_files_view();
    DirList dl = {0};
    dirlist_load(&dl, TDIR);
    FilesView fv;
    files_view_create(&fv, 20, 30, 1, 0);
    files_view_set_dir(&fv, &dl);

    /* When selecting index 1 ("sub") */
    files_view_set_selection(&fv, 1);

    /* Then the selection is at index 1 */
    CHECK_INT(files_view_selected(&fv), 1);

    files_view_destroy(&fv);
    teardown_files_view();
    dirlist_free(&dl);
}

/* test_files_view_index_at: mappe une ligne visible à un index de liste. */
TEST(test_files_view_index_at) {
    /* Given a populated directory */
    given_a_populated_directory();
    setup_files_view();
    DirList dl = {0};
    dirlist_load(&dl, TDIR);
    FilesView fv;
    files_view_create(&fv, 20, 30, 1, 0);
    files_view_set_dir(&fv, &dl);

    /* When asking for index at visible row 0 */
    int idx = files_view_index_at(&fv, 0);

    /* Then it returns the first entry index (0 = "..") */
    CHECK_INT(idx, 0);

    files_view_destroy(&fv);
    teardown_files_view();
    dirlist_free(&dl);
}

/* test_files_view_render: dessine la liste et la scrollbar. */
TEST(test_files_view_render) {
    /* Given a populated directory */
    given_a_populated_directory();
    setup_files_view();
    DirList dl = {0};
    dirlist_load(&dl, TDIR);
    FilesView fv;
    files_view_create(&fv, 20, 30, 1, 0);
    files_view_set_dir(&fv, &dl);

    /* When rendering the files view */
    files_view_render(&fv);

    /* Then the frame is drawn on the window */
    const char *line0 = ncurses_stub_window_line(fv.view.win, 0);
    CHECK(line0 != NULL);

    files_view_destroy(&fv);
    teardown_files_view();
    dirlist_free(&dl);
}
#endif /* !defined(_WIN32) */

/* main: run all files_view tests. */
int main(void) {
    RUN(test_files_view_create_destroy);
#if !defined(_WIN32)
    RUN(test_files_view_move_selection);
    RUN(test_files_view_set_selection);
    RUN(test_files_view_index_at);
    RUN(test_files_view_render);
#endif
    TEST_MAIN();
}
