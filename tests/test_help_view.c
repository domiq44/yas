/*
 * @file    test_help_view.c
 * @brief   Unit tests for the help view (ncurses stub).
 * @project yas - ncurses file browser
 * @date    2026-12-30
 */
#include "help_view.h"
#include "ncurses_stub.h"
#include "test.h"

#include <string.h>

/* setup_help_view: initialise le stub ncurses pour les tests d'aide. */
static void setup_help_view(void) {
    ncurses_stub_reset();
    ncurses_stub_set_size(80, 24);
    initscr();
}

/* teardown_help_view: termine le stub ncurses après chaque test. */
static void teardown_help_view(void) {
    endwin();
    ncurses_stub_reset();
}

/* test_help_view_create_destroy: alloue et libère la fenêtre d'aide. */
TEST(test_help_view_create_destroy) {
    /* Given a fresh stub terminal */
    setup_help_view();
    HelpView hv = {0};

    /* When creating then destroying the help view */
    help_view_create(&hv, 10, 40, 0, 0);
    help_view_destroy(&hv);

    /* Then the window is released */
    teardown_help_view();
    CHECK(hv.view.win == NULL);
    CHECK(!help_view_is_visible(&hv));
}

/* test_help_view_visibility: show/hide/toggle basculent la visibilité. */
TEST(test_help_view_visibility) {
    /* Given a help view */
    setup_help_view();
    HelpView hv;
    help_view_create(&hv, 10, 40, 0, 0);

    /* When showing the help */
    help_view_show(&hv);
    CHECK(help_view_is_visible(&hv));

    /* When hiding the help */
    help_view_hide(&hv);
    CHECK(!help_view_is_visible(&hv));

    /* When toggling twice */
    help_view_toggle(&hv);
    CHECK(help_view_is_visible(&hv));
    help_view_toggle(&hv);
    CHECK(!help_view_is_visible(&hv));

    help_view_destroy(&hv);
    teardown_help_view();
}

/* test_help_view_resize: recrée la fenêtre à une nouvelle géométrie. */
TEST(test_help_view_resize) {
    /* Given a help view */
    setup_help_view();
    HelpView hv;
    help_view_create(&hv, 10, 40, 0, 0);

    /* When resizing */
    help_view_resize(&hv, 20, 60, 5, 5);

    /* Then the new dimensions are recorded */
    help_view_destroy(&hv);
    teardown_help_view();
    CHECK(hv.view.height == 20);
    CHECK(hv.view.width == 60);
}

/* test_help_view_render: affiche les raccourcis et la taille du terminal. */
TEST(test_help_view_render) {
    /* Given a visible help view */
    setup_help_view();
    HelpView hv;
    help_view_create(&hv, 12, 60, 0, 0);
    help_view_show(&hv);

    /* When rendering the help with a 80x24 terminal */
    help_view_render(&hv, 24, 80);

    /* Then the title is captured on the window's first line */
    const char *line0 = ncurses_stub_window_line(hv.view.win, 0);
    CHECK(line0 != NULL);
    CHECK(strstr(line0, "Aide") != NULL);

    /* Then a shortcut line is captured */
    const char *line1 = ncurses_stub_window_line(hv.view.win, 1);
    CHECK(line1 != NULL);

    /* Then the terminal size line is captured on the last inner row */
    const char *size_line = ncurses_stub_window_line(hv.view.win, 9);
    CHECK(size_line != NULL);
    CHECK(strstr(size_line, "Taille terminal : 80 x 24") != NULL);

    help_view_destroy(&hv);
    teardown_help_view();
}

/* test_help_view_render_hidden: ne dessine rien quand l'aide est cachée. */
TEST(test_help_view_render_hidden) {
    /* Given a hidden help view */
    setup_help_view();
    HelpView hv;
    help_view_create(&hv, 12, 60, 0, 0);
    help_view_hide(&hv);

    /* When rendering the help while hidden */
    help_view_render(&hv, 24, 80);

    /* Then nothing is captured on the window */
    const char *line0 = ncurses_stub_window_line(hv.view.win, 0);
    CHECK(line0 == NULL || *line0 == '\0');

    help_view_destroy(&hv);
    teardown_help_view();
}

/* main: run all help_view tests. */
int main(void) {
    RUN(test_help_view_create_destroy);
    RUN(test_help_view_visibility);
    RUN(test_help_view_resize);
    RUN(test_help_view_render);
    RUN(test_help_view_render_hidden);
    TEST_MAIN();
}
