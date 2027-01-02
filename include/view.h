/*
 * @file    view.h
 * @brief   Bordered, titled sub-window abstraction.
 * @project yas - ncurses file browser
 * @date    2026-11-29
 */
#ifndef VIEW_H
#define VIEW_H

#include <wchar.h>

/* Central ncurses include (portable): use the wide (ncursesw) header when
 * available so UTF-8 glyphs render; fall back to the narrow one otherwise. */
#if defined(__has_include)
#if __has_include(<ncursesw/ncurses.h>)
#define NCURSES_WIDECHAR 1
#include <ncursesw/ncurses.h>
#define YAS_WIDE 1
#else
#include <ncurses.h>
#define YAS_WIDE 0
#endif
#else
#include <ncurses.h>
#define YAS_WIDE 0
#endif

/* A bordered, titled sub-window. Single responsibility: geometry + frame. */
typedef struct {
    WINDOW *win;
    int height;
    int width;
} View;

/* view_create: create a window of `h`x`w` at (`y`,`x`). */
void view_create(View *v, int h, int w, int y, int x);

/* view_destroy: destroy the window (safe on an empty view). */
void view_destroy(View *v);

/* view_draw_frame: erase, draw the border and the title at column 2. */
void view_draw_frame(View *v, const char *title);

/* view_inner_height: interior height (inside the border). */
int view_inner_height(const View *v);

/* view_inner_width: interior width (inside the border). */
int view_inner_width(const View *v);

/* view_window: underlying ncurses window. */
WINDOW *view_window(const View *v);

/* view_add_glyph: draw a (possibly wide) glyph at (y,x), with an ASCII
 * fallback when the build lacks wide-char support. */
void view_add_glyph(View *v, int y, int x, wchar_t g);

#endif /* VIEW_H */
