/*
 * @file    status.h
 * @brief   Bottom status bar: panel name + sort mode + entry count left,
 *          useful shortcuts right.
 * @project yas - ncurses file browser
 * @date    2026-12-30
 */
#ifndef STATUS_H
#define STATUS_H

#include "view.h"

/* A single-line bottom status bar (no border). */
typedef struct {
    WINDOW *win;
    int height;
    int width;
} Status;

/* status_create: create the status window at the given geometry. */
void status_create(Status *s, int h, int w, int y, int x);

/* status_destroy: destroy the status window (safe on an empty status). */
void status_destroy(Status *s);

/* status_resize: destroy and recreate the status at a new geometry. */
void status_resize(Status *s, int h, int w, int y, int x);

/* status_render: fill the line with a reverse-video bar, then print the
 * left text left-aligned and the right text right-aligned. */
void status_render(Status *s, const char *left, const char *right);

/* status_format_error: format a navigation/load error for the status bar. */
void status_format_error(char *buf, size_t n, const char *path, int err);

#endif /* STATUS_H */
