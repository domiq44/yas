/*
 * @file    banner.c
 * @brief   Implementation of the top status bar.
 * @project yas - ncurses file browser
 * @date    2026-11-29
 */
#include "banner.h"

#include <string.h>

/* banner_create: allocate the banner window and record its geometry. */
void banner_create(Banner *b, int h, int w, int y, int x) {
  b->win = newwin(h, w, y, x);
  b->height = h;
  b->width = w;
}

/* banner_destroy: release the window if any. */
void banner_destroy(Banner *b) {
  if (b->win) {
    delwin(b->win);
    b->win = NULL;
  }
}

/* banner_resize: recreate the window at a new geometry. */
void banner_resize(Banner *b, int h, int w, int y, int x) {
  banner_destroy(b);
  banner_create(b, h, w, y, x);
}

/* banner_render: fill the line with a reverse-video bar, then print the
 * left text left-aligned and the right text right-aligned. */
void banner_render(Banner *b, const char *left, const char *right) {
  if (!b->win)
    return;

  int w = b->width;
  if (w < 1)
    return;

  werase(b->win);
  wattron(b->win, A_REVERSE);
  mvwhline(b->win, 0, 0, ' ', w);

  if (left && *left)
    mvwprintw(b->win, 0, 0, "%.*s", w, left);

  if (right && *right) {
    int rw = (int)strlen(right);
    int x = w - rw;
    if (x < 0)
      x = 0;
    mvwprintw(b->win, 0, x, "%.*s", w - x, right);
  }

  wattroff(b->win, A_REVERSE);
  wrefresh(b->win);
}