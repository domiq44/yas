/*
 * @file    banner.h
 * @brief   Top status bar: "Files [dir]" on the left, date/time on the right.
 * @project yas - ncurses file browser
 * @date    2026-11-29
 */
#ifndef BANNER_H
#define BANNER_H

#include "view.h"

/* A single-line top banner (no border). */
typedef struct {
    WINDOW *win;
    int height;
    int width;
} Banner;

/* banner_create: create the banner window at the given geometry. */
void banner_create(Banner *b, int h, int w, int y, int x);

/* banner_destroy: destroy the banner window (safe on an empty banner). */
void banner_destroy(Banner *b);

/* banner_resize: destroy and recreate the banner at a new geometry. */
void banner_resize(Banner *b, int h, int w, int y, int x);

/* banner_render: draw `left` (left-aligned) and `right` (right-aligned). */
void banner_render(Banner *b, const char *left, const char *right);

#endif /* BANNER_H */
