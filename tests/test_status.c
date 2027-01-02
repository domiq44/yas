/*
 * @file    test_status.c
 * @brief   Unit tests for the bottom status bar (ncurses stub).
 * @project yas - ncurses file browser
 * @date    2026-12-30
 */
#include "ncurses_stub.h"
#include "status.h"
#include "test.h"

#include <errno.h>
#include <string.h>

/* setup_status: initialise le stub ncurses pour les tests de status. */
static void setup_status(void) {
    ncurses_stub_reset();
    ncurses_stub_set_size(80, 24);
    initscr();
}

/* teardown_status: termine le stub ncurses après chaque test. */
static void teardown_status(void) {
    endwin();
    ncurses_stub_reset();
}

/* test_status_create_destroy: alloue et libère la fenêtre du status. */
TEST(test_status_create_destroy) {
    /* Given a fresh stub terminal */
    setup_status();
    Status s = {0};

    /* When creating then destroying the status */
    status_create(&s, 1, 80, 23, 0);
    status_destroy(&s);

    /* Then the window is released */
    teardown_status();
    CHECK(s.win == NULL);
}

/* test_status_render_left_right: affiche le texte gauche et droite. */
TEST(test_status_render_left_right) {
    /* Given a status on a stub terminal */
    setup_status();
    Status s;
    status_create(&s, 1, 80, 23, 0);

    /* When rendering left and right text */
    status_render(&s, "Fichiers | tri: nom | 3 entrées", "?: aide  Enter: ouvrir  q: quitter");

    /* Then the window has content (line 0 non vide) */
    const char *line = ncurses_stub_window_line(s.win, 0);
    CHECK(line != NULL);

    status_destroy(&s);
    teardown_status();
}

/* test_status_format_error: formate un message d'erreur de chargement. */
TEST(test_status_format_error) {
    /* Given a missing path and ENOENT */
    char msg[256];

    /* When formatting the error */
    status_format_error(msg, sizeof msg, "/tmp/yas_no_such_directory", ENOENT);

    /* Then the message mentions the error, the path and strerror() */
    CHECK(strstr(msg, "Erreur") != NULL);
    CHECK(strstr(msg, "/tmp/yas_no_such_directory") != NULL);
    CHECK(strstr(msg, strerror(ENOENT)) != NULL);
}

/* test_status_resize: recrée la fenêtre à une nouvelle géométrie. */
TEST(test_status_resize) {
    /* Given a status */
    setup_status();
    Status s;
    status_create(&s, 1, 80, 23, 0);

    /* When resizing */
    status_resize(&s, 1, 120, 23, 0);

    /* Then the new dimensions are recorded */
    status_destroy(&s);
    teardown_status();
    CHECK(s.width == 120);
}

/* main: run all status tests. */
int main(void) {
    RUN(test_status_create_destroy);
    RUN(test_status_render_left_right);
    RUN(test_status_format_error);
    RUN(test_status_resize);
    TEST_MAIN();
}
