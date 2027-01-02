/*
 * @file    view.c
 * @brief   Implementation of the bordered, titled window abstraction.
 * @project yas - ncurses file browser
 * @date    2026-11-29
 */
#include "view.h"
#include "utf8_console.h"

/* view_create: allocate the ncurses window and record its geometry. */
void view_create(View *v, int h, int w, int y, int x) {
    v->win = newwin(h, w, y, x);
    v->height = h;
    v->width = w;
}

/* view_destroy: release the window if any. */
void view_destroy(View *v) {
    if (v->win) {
        delwin(v->win);
        v->win = NULL;
    }
}

/* view_draw_frame: clear the window, draw the border and the title. */
void view_draw_frame(View *v, const char *title) {
    if (!v->win) return;
    werase(v->win);
    box(v->win, 0, 0);
    if (title && *title) {
        wattron(v->win, A_BOLD);
        yas_print_utf8(v->win, 0, 2, " %s ", title);
        wattroff(v->win, A_BOLD);
    }
}

/* view_inner_height: return the height minus the two border rows. */
int view_inner_height(const View *v) { return v->height - 2; }

/* view_inner_width: return the width minus the two border columns. */
int view_inner_width(const View *v) { return v->width - 2; }

/* view_window: return the underlying ncurses window. */
WINDOW *view_window(const View *v) { return v->win; }

/* view_add_glyph: draw a glyph, using wide output when available. */
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
void view_add_glyph(View *v, int y, int x, wchar_t g) {
    if (!v->win) return;
#if YAS_WIDE
    cchar_t cc;
    wchar_t w = g;
    setcchar(&cc, &w, A_NORMAL, 0, NULL);
    mvwadd_wch(v->win, y, x, &cc);
#else
    mvwaddch(v->win, y, x, (chtype)g);
#endif
}
