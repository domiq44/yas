/*
 * @file    info_view.h
 * @brief   Right-top "yas version" summary view.
 * @project yas - ncurses file browser
 * @date    2026-11-29
 */
#ifndef INFO_VIEW_H
#define INFO_VIEW_H

#include "entry.h"
#include "view.h"

/* Right-hand top view: "yas version" + directory / memory summary. */
typedef struct {
    View view;
} InfoView;

/* info_view_create: create the view at the given geometry. */
void info_view_create(InfoView *iv, int h, int w, int y, int x);

/* info_view_destroy: destroy the view. */
void info_view_destroy(InfoView *iv);

/* info_view_resize: destroy and recreate the view at a new geometry. */
void info_view_resize(InfoView *iv, int h, int w, int y, int x);

/* info_view_render: render the summary for `dl`. */
void info_view_render(InfoView *iv, const DirList *dl);

#endif /* INFO_VIEW_H */
