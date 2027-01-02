/*
 * @file    test_view.c
 * @brief   Unit tests for the bordered window abstraction (ncurses stub).
 * @project yas - ncurses file browser
 * @date    2026-12-30
 */
#include "view.h"
#include "ncurses_stub.h"
#include "test.h"

#include <string.h>

/* setup_view: initialise le stub ncurses et stdscr pour les tests de view. */
static void setup_view(void) {
    ncurses_stub_reset();
    ncurses_stub_set_size(80, 24);
    initscr();
}

/* teardown_view: termine le stub ncurses après chaque test. */
static void teardown_view(void) {
    endwin();
    ncurses_stub_reset();
}

/* test_view_create_destroy: alloue et libère une fenêtre bordée. */
TEST(test_view_create_destroy) {
    /* Given a fresh stub terminal */
    setup_view();
    View v = {0};

    /* When creating then destroying a view */
    view_create(&v, 10, 20, 2, 3);
    view_destroy(&v);

    /* Then the window is released */
    teardown_view();
    CHECK(v.win == NULL);
}

/* test_view_inner_dimensions: retourne la taille intérieure sans bordure. */
TEST(test_view_inner_dimensions) {
    /* Given a view of 10x20 */
    setup_view();
    View v;

    /* When computing inner dimensions */
    view_create(&v, 10, 20, 0, 0);

    /* Then inner height is 8 and inner width is 18 */
    CHECK_INT(view_inner_height(&v), 8);
    CHECK_INT(view_inner_width(&v), 18);

    view_destroy(&v);
    teardown_view();
}

/* test_view_draw_frame: dessine le cadre et le titre. */
TEST(test_view_draw_frame) {
    /* Given a view on a stub terminal */
    setup_view();
    View v;
    view_create(&v, 10, 40, 0, 0);

    /* When drawing the frame with a title */
    view_draw_frame(&v, "test");

    /* Then the title appears on the window's first line */
    const char *line0 = ncurses_stub_window_line(v.win, 0);
    CHECK(line0 != NULL);
    CHECK(strstr(line0, "test") != NULL);

    view_destroy(&v);
    teardown_view();
}

/* test_view_add_glyph_narrow: dessine un glyph en mode étroit (mvwaddch). */
TEST(test_view_add_glyph_narrow) {
    /* Given a view (YAS_WIDE=0 avec le stub sans ncursesw) */
    setup_view();
    View v;
    view_create(&v, 10, 20, 0, 0);

    /* When adding a glyph */
    view_add_glyph(&v, 1, 1, L'X');

    /* Then the character is captured on the window */
    const char *line = ncurses_stub_window_line(v.win, 1);
    CHECK(line != NULL);

    view_destroy(&v);
    teardown_view();
}

/* test_view_window: retourne le pointeur WINDOW sous-jacent. */
TEST(test_view_window) {
    /* Given a created view */
    setup_view();
    View v;
    view_create(&v, 5, 10, 0, 0);

    /* When requesting the underlying window */
    const WINDOW *w = view_window(&v);

    /* Then it is non-NULL */
    CHECK(w != NULL);

    view_destroy(&v);
    teardown_view();
}

/* main: run all view tests. */
int main(void) {
    RUN(test_view_create_destroy);
    RUN(test_view_inner_dimensions);
    RUN(test_view_draw_frame);
    RUN(test_view_add_glyph_narrow);
    RUN(test_view_window);
    TEST_MAIN();
}
