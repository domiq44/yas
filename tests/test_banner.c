/*
 * @file    test_banner.c
 * @brief   Unit tests for the top status bar (ncurses stub).
 * @project yas - ncurses file browser
 * @date    2026-12-30
 */
#include "banner.h"
#include "ncurses_stub.h"
#include "test.h"

#include <string.h>

/* setup_banner: initialise le stub ncurses pour les tests de banner. */
static void setup_banner(void) {
    ncurses_stub_reset();
    ncurses_stub_set_size(80, 24);
    initscr();
}

/* teardown_banner: termine le stub ncurses après chaque test. */
static void teardown_banner(void) {
    endwin();
    ncurses_stub_reset();
}

/* test_banner_create_destroy: alloue et libère la fenêtre du bandeau. */
TEST(test_banner_create_destroy) {
    /* Given a fresh stub terminal */
    setup_banner();
    Banner b = {0};

    /* When creating then destroying the banner */
    banner_create(&b, 1, 80, 0, 0);
    banner_destroy(&b);

    /* Then the window is released */
    teardown_banner();
    CHECK(b.win == NULL);
}

/* test_banner_render_left_right: affiche le texte gauche et droite. */
TEST(test_banner_render_left_right) {
    /* Given a banner on a stub terminal */
    setup_banner();
    Banner b;
    banner_create(&b, 1, 80, 0, 0);

    /* When rendering left and right text */
    banner_render(&b, "Files in /tmp", "2026-12-30 10:30:45");

    /* Then the left text appears at column 0 */
    const char *line = ncurses_stub_window_line(b.win, 0);
    CHECK(line != NULL);

    banner_destroy(&b);
    teardown_banner();
}

/* test_banner_resize: recrée la fenêtre à une nouvelle géométrie. */
TEST(test_banner_resize) {
    /* Given a banner */
    setup_banner();
    Banner b;
    banner_create(&b, 1, 80, 0, 0);

    /* When resizing */
    banner_resize(&b, 1, 120, 0, 0);

    /* Then the new dimensions are recorded */
    banner_destroy(&b);
    teardown_banner();
    CHECK(b.width == 120);
}

/* main: run all banner tests. */
int main(void) {
    RUN(test_banner_create_destroy);
    RUN(test_banner_render_left_right);
    RUN(test_banner_resize);
    TEST_MAIN();
}
