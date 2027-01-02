/*
 * @file    files_view.h
 * @brief   Left scrollable list of directory entries.
 * @project yas - ncurses file browser
 * @date    2026-11-29
 */
#ifndef FILES_VIEW_H
#define FILES_VIEW_H

#include "entry.h"
#include "view.h"

/* Left-hand scrollable list of the directory entries. */
typedef struct {
    View view;
    const DirList *dl;
    int selected;
    int scroll;
} FilesView;

/* files_view_create: create the view at the given geometry. */
void files_view_create(FilesView *fv, int h, int w, int y, int x);

/* files_view_destroy: destroy the view. */
void files_view_destroy(FilesView *fv);

/* files_view_resize: destroy and recreate the view at a new geometry. */
void files_view_resize(FilesView *fv, int h, int w, int y, int x);

/* files_view_set_dir: bind the view to a loaded directory list. */
void files_view_set_dir(FilesView *fv, const DirList *dl);

/* files_view_move: move the selection by `delta` rows (clamped). */
void files_view_move(FilesView *fv, int delta);

/* files_view_set_selection: jump the selection to `index` (clamped). */
void files_view_set_selection(FilesView *fv, int index);

/* files_view_render: draw the list. */
void files_view_render(FilesView *fv);

/* files_view_selected: selected index, or -1 when the list is empty. */
int files_view_selected(const FilesView *fv);

/* files_view_index_at: index shown at `rel_row` (0 = first visible), or -1. */
int files_view_index_at(const FilesView *fv, int rel_row);

#endif /* FILES_VIEW_H */
