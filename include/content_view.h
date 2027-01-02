/*
 * @file    content_view.h
 * @brief   Right-bottom view showing the selected file content.
 * @project yas - ncurses file browser
 * @date    2026-11-29
 */
#ifndef CONTENT_VIEW_H
#define CONTENT_VIEW_H

#include "entry.h"
#include "view.h"

/* Right-hand bottom view: "View Window" showing the selected file. */
typedef struct {
    View view;
    int scroll;
    int hexmode;
    int total; /* total lines/rows of the current content (0 before first render) */
    char current_path[1024];
    off_t current_size;
    time_t current_mtime;
    int current_hex;
    int current_scroll;
    int current_h;
    int current_w;
    int current_valid;
} ContentView;

/* content_view_create: create the view at the given geometry. */
void content_view_create(ContentView *cv, int h, int w, int y, int x);

/* content_view_destroy: destroy the view. */
void content_view_destroy(ContentView *cv);

/* content_view_resize: destroy and recreate the view at a new geometry. */
void content_view_resize(ContentView *cv, int h, int w, int y, int x);

/* content_view_scroll: move the content vertically by `delta` lines. */
void content_view_scroll(ContentView *cv, int delta);

/* content_view_scroll_to_end: move to the last line/row of the current content. */
void content_view_scroll_to_end(ContentView *cv);

/* content_view_set_hex: switch between text (0) and hex (1) display. */
void content_view_set_hex(ContentView *cv, int hex);

/* content_view_toggle_hex: flip between text and hex display. */
void content_view_toggle_hex(ContentView *cv);

/* content_view_sanitize_text: convert a UTF-8 line for safe rendering.
 * Replaces control chars, invalid UTF-8 and every high byte (including UTF-8
 * continuations) with '.', truncating to inner_w bytes (byte-wise, not display
 * columns). Returns the number of bytes written (NUL-terminated). */
int content_view_sanitize_text(const char *src, int src_len, char *out, int out_cap, int inner_w);

/* content_view_render: render `sel` content (NULL -> "(no selection)"). */
void content_view_render(ContentView *cv, const Entry *sel);

#endif /* CONTENT_VIEW_H */
