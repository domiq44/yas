/*
 * @file    info_view.c
 * @brief   Implementation of the right-top "yas version" summary view.
 * @project yas - ncurses file browser
 * @date    2026-11-29
 */
#include "info_view.h"
#include "utf8_console.h"
#include "util.h"
#include "version.h"

#include <stdio.h>

/* info_view_create: initialise the view geometry. */
void info_view_create(InfoView *iv, int h, int w, int y, int x) { view_create(&iv->view, h, w, y, x); }

/* info_view_destroy: destroy the underlying window. */
void info_view_destroy(InfoView *iv) { view_destroy(&iv->view); }

/* info_view_resize: recreate the window at a new geometry. */
void info_view_resize(InfoView *iv, int h, int w, int y, int x) {
    view_destroy(&iv->view);
    view_create(&iv->view, h, w, y, x);
}

/* info_view_render: draw version, counts and available memory. */
void info_view_render(InfoView *iv, const DirList *dl) {
    view_draw_frame(&iv->view, "yas version");

    if (!iv->view.win) return;

    char mem[64];
    util_mem_available(mem, sizeof(mem));

    int row = 1;
    yas_print_utf8(iv->view.win, row++, 1, "yas version %s", YAS_VERSION);
    yas_print_utf8(iv->view.win, row++, 1, "Files in dir : %d", dirlist_count(dl));
    yas_print_utf8(iv->view.win, row++, 1, "Directories  : %d", dirlist_dir_count(dl));
    yas_print_utf8(iv->view.win, row++, 1, "Mem available: %s", mem);
}
