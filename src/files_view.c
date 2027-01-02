/*
 * @file    files_view.c
 * @brief   Implementation of the left scrollable files list.
 * @project yas - ncurses file browser
 * @date    2026-11-29
 */
#include "files_view.h"
#include "utf8_console.h"
#include "util.h"

#include <string.h>

/* clamp: keep `selected` in range and make the scroll follow it. */
static void clamp(FilesView *fv) {
    int n = fv->dl ? fv->dl->count : 0;

    if (fv->selected < 0) fv->selected = 0;
    if (fv->selected >= n) fv->selected = n - 1;
    if (fv->selected < 0) fv->selected = 0;

    int inner = view_inner_height(&fv->view);
    if (inner < 1) inner = 1;

    if (fv->selected < fv->scroll) fv->scroll = fv->selected;
    if (fv->selected >= fv->scroll + inner) fv->scroll = fv->selected - inner + 1;

    if (fv->scroll < 0) fv->scroll = 0;
    if (n > inner && fv->scroll > n - inner) fv->scroll = n - inner;
}

/* files_view_create: initialise the view state and geometry. */
void files_view_create(FilesView *fv, int h, int w, int y, int x) {
    view_create(&fv->view, h, w, y, x);
    fv->dl = NULL;
    fv->selected = 0;
    fv->scroll = 0;
}

/* files_view_destroy: destroy the underlying window. */
void files_view_destroy(FilesView *fv) { view_destroy(&fv->view); }

/* files_view_resize: recreate the window at a new geometry, re-clamp. */
void files_view_resize(FilesView *fv, int h, int w, int y, int x) {
    view_destroy(&fv->view);
    view_create(&fv->view, h, w, y, x);
    clamp(fv);
}

/* files_view_set_dir: bind a loaded list and reset the selection. */
void files_view_set_dir(FilesView *fv, const DirList *dl) {
    fv->dl = dl;
    fv->selected = 0;
    fv->scroll = 0;
    clamp(fv);
}

/* files_view_move: move the selection by `delta` rows (clamped). */
void files_view_move(FilesView *fv, int delta) {
    fv->selected += delta;
    clamp(fv);
}

/* files_view_set_selection: set the selection to `index` (clamped). */
void files_view_set_selection(FilesView *fv, int index) {
    fv->selected = index;
    clamp(fv);
}

/* files_view_render: draw the (title-less) list, the title lives in the
 * top banner. */
void files_view_render(FilesView *fv) {
    view_draw_frame(&fv->view, "");

    if (!fv->view.win || !fv->dl) return;

    int inner_h = view_inner_height(&fv->view);
    int inner_w = view_inner_width(&fv->view);
    if (inner_h < 1) return;

    int name_w = inner_w - 30; /* name + " " + size(8) + "  " + "YYYY-MM-DD HH:MM:SS" */
    if (name_w < 1) name_w = 1;

    for (int row = 0; row < inner_h; row++) {
        int idx = fv->scroll + row;
        if (idx >= fv->dl->count) break;

        const Entry *e = dirlist_get(fv->dl, idx);
        char line[1200];
        util_format_entry_line(e->name, e->size, e->is_dir, e->ctime, line, sizeof(line), name_w);

        if (idx == fv->selected) wattron(fv->view.win, A_REVERSE);
        yas_print_utf8(fv->view.win, row + 1, 1, "%.*s", inner_w, line);
        if (idx == fv->selected) wattroff(fv->view.win, A_REVERSE);
    }

    /* Vertical scrollbar on the rightmost inner column. */
    if (inner_w >= 1 && fv->dl->count > inner_h) {
        int thumb, pos;
        util_scrollbar(fv->dl->count, inner_h, fv->scroll, &thumb, &pos);
        wchar_t g_track, g_thumb;
        util_scrollbar_chars(YAS_WIDE, &g_track, &g_thumb);
        int x = inner_w;
        for (int r = 0; r < inner_h; r++)
            view_add_glyph(&fv->view, r + 1, x, (r >= pos && r < pos + thumb) ? g_thumb : g_track);
    }
}

/* files_view_selected: return the selected index, or -1 when empty. */
int files_view_selected(const FilesView *fv) {
    if (!fv->dl || fv->dl->count == 0) return -1;
    return fv->selected;
}

/* files_view_index_at: return the list index at a visible row, or -1. */
int files_view_index_at(const FilesView *fv, int rel_row) {
    if (!fv->dl) return -1;
    return util_index_at(fv->scroll, rel_row, fv->dl->count);
}
