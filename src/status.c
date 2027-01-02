/*
 * @file    status.c
 * @brief   Implementation of the bottom status bar.
 * @project yas - ncurses file browser
 * @date    2026-12-30
 */
#include "status.h"
#include "utf8_console.h"

#include <stdio.h>
#include <string.h>

/* status_create: allocate the status window and record its geometry. */
void status_create(Status *s, int h, int w, int y, int x) {
    s->win = newwin(h, w, y, x);
    s->height = h;
    s->width = w;
}

/* status_destroy: release the window if any. */
void status_destroy(Status *s) {
    if (s->win) {
        delwin(s->win);
        s->win = NULL;
    }
}

/* status_resize: recreate the window at a new geometry. */
void status_resize(Status *s, int h, int w, int y, int x) {
    status_destroy(s);
    status_create(s, h, w, y, x);
}

/* status_render: fill the line with a reverse-video bar, then print the
 * left text left-aligned and the right text right-aligned. */
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
void status_render(Status *s, const char *left, const char *right) {
    if (!s->win) return;

    int w = s->width;
    if (w < 1) return;

    werase(s->win);
    wattron(s->win, A_REVERSE);
    mvwhline(s->win, 0, 0, ' ', w);

    if (left && *left) yas_print_utf8(s->win, 0, 0, "%.*s", w, left);

    if (right && *right) {
        int rw = (int)strlen(right);
        int x = w - rw;
        if (x < 0) x = 0;
        yas_print_utf8(s->win, 0, x, "%.*s", w - x, right);
    }

    wattroff(s->win, A_REVERSE);
    wrefresh(s->win);
}

/* status_format_error: format a navigation/load error for the status bar. */
void status_format_error(char *buf, size_t n, const char *path, int err) {
    if (!buf || n == 0) return;
    snprintf(buf, n, "Erreur: impossible d'ouvrir '%s': %s", path ? path : "", strerror(err));
}
