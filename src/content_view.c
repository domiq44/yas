/*
 * @file    content_view.c
 * @brief   Implementation of the right-bottom "View Window" content view.
 * @project yas - ncurses file browser
 * @date    2026-11-29
 */
#include "content_view.h"
#include "utf8_console.h"
#include "util.h"

#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <wchar.h>

/* content_view_create: initialise the view geometry. */
void content_view_create(ContentView *cv, int h, int w, int y, int x) {
    view_create(&cv->view, h, w, y, x);
    cv->scroll = 0;
    cv->hexmode = 0;
    cv->total = 0;
    cv->current_path[0] = '\0';
    cv->current_valid = 0;
}

/* content_view_destroy: destroy the underlying window. */
void content_view_destroy(ContentView *cv) { view_destroy(&cv->view); }

/* content_view_resize: recreate the window at a new geometry. */
void content_view_resize(ContentView *cv, int h, int w, int y, int x) {
    view_destroy(&cv->view);
    view_create(&cv->view, h, w, y, x);
    cv->current_path[0] = '\0';
    cv->current_valid = 0;
}

/* content_view_scroll: shift the view by `delta` lines (clamped at top). */
void content_view_scroll(ContentView *cv, int delta) { cv->scroll = util_scroll_clamp(cv->scroll, delta); }

/* content_view_scroll_to_end: move to the last line/row of the current content. */
void content_view_scroll_to_end(ContentView *cv) {
    int inner = view_inner_height(&cv->view);
    if (inner < 1) inner = 1;
    int max = cv->total - inner;
    cv->scroll = max > 0 ? max : 0;
}

/* content_view_set_hex: toggle text/hex display and reset the scroll. */
void content_view_set_hex(ContentView *cv, int hex) {
    cv->hexmode = hex ? 1 : 0;
    cv->scroll = 0;
}

/* content_view_toggle_hex: flip the display mode and reset the scroll. */
void content_view_toggle_hex(ContentView *cv) {
    cv->hexmode = !cv->hexmode;
    cv->scroll = 0;
}

/* content_view_reset_selection: reset scroll and the content cache when the
 * rendered selection disappears or changes kind. */
static void content_view_reset_selection(ContentView *cv) {
    cv->scroll = 0;
    cv->current_path[0] = '\0';
    cv->current_valid = 0;
}

/* content_view_cache_valid: true when the window still shows exactly the
 * requested content (same file, metadata, mode, scroll and geometry). */
static int content_view_cache_valid(const ContentView *cv, const Entry *sel, const struct stat *st,
                                    int inner_h, int inner_w) {
    return cv->current_valid && strcmp(sel->path, cv->current_path) == 0 && cv->current_hex == cv->hexmode &&
           cv->current_size == st->st_size && cv->current_mtime == st->st_mtime &&
           cv->current_scroll == cv->scroll && cv->current_h == inner_h && cv->current_w == inner_w;
}

/* content_view_draw_scrollbar: draw the vertical scrollbar on the right. */
static void content_view_draw_scrollbar(ContentView *cv, int total, int inner_h, int inner_w) {
    if (inner_w < 1 || total <= inner_h) return;
    int thumb, pos;
    util_scrollbar(total, inner_h, cv->scroll, &thumb, &pos);
    wchar_t g_track, g_thumb;
    util_scrollbar_chars(YAS_WIDE, &g_track, &g_thumb);
    int x = inner_w;
    for (int r = 0; r < inner_h; r++)
        view_add_glyph(&cv->view, r + 1, x, (r >= pos && r < pos + thumb) ? g_thumb : g_track);
}

/* content_view_sanitize_text: convert a UTF-8 line for safe rendering.
 * Replaces control chars, invalid UTF-8 and every high byte (including UTF-8
 * continuations) with '.', truncating to inner_w bytes (byte-wise, not display
 * columns) so the frame is never overwritten.
 * Returns the number of bytes written to out (out is NUL-terminated). */
int content_view_sanitize_text(const char *src, int src_len, char *out, int out_cap, int inner_w) {
    int oi = 0;
    int col = 0;
    for (int i = 0; i < src_len && col < inner_w && oi < out_cap - 1; i++) {
        unsigned char c = (unsigned char)src[i];
        if (c == '\t') {
            out[oi++] = ' ';
            col += 1;
        } else if (c < 0x20 || c == 0x7F || c >= 0x80) {
            out[oi++] = '.';
            col += 1;
        } else {
            out[oi++] = (char)c;
            col += 1;
        }
    }
    out[oi] = '\0';
    return oi;
}

/* content_view_render: show the selected file content, or a placeholder. */
void content_view_render(ContentView *cv, const Entry *sel) {
    view_draw_frame(&cv->view, "View Window");

    if (!cv->view.win) return;

    int inner_h = view_inner_height(&cv->view);
    int inner_w = view_inner_width(&cv->view);
    if (inner_h < 1) return;

    if (!sel) {
        content_view_reset_selection(cv);
        cv->total = 0;
        yas_print_utf8(cv->view.win, 1, 1, "(no selection)");
        return;
    }
    if (sel->is_dir) {
        content_view_reset_selection(cv);
        cv->total = 0;
        yas_print_utf8(cv->view.win, 1, 1, "(directory)");
        return;
    }

    struct stat st;
    if (stat(sel->path, &st) != 0 || !S_ISREG(st.st_mode)) {
        content_view_reset_selection(cv);
        cv->total = 0;
        yas_print_utf8(cv->view.win, 1, 1, "(not a regular file)");
        return;
    }

    if (content_view_cache_valid(cv, sel, &st, inner_h, inner_w)) return;

    if (strcmp(sel->path, cv->current_path) != 0) {
        cv->scroll = 0;
        snprintf(cv->current_path, sizeof(cv->current_path), "%s", sel->path);
    }

    FILE *f = fopen(sel->path, cv->hexmode ? "rb" : "r");
    if (!f) {
        content_view_reset_selection(cv);
        cv->total = 0;
        yas_print_utf8(cv->view.win, 1, 1, "(cannot open file)");
        return;
    }

    int total = 0;

    if (cv->hexmode) {
        unsigned char buf[16];
        int row = 1;
        int idx = 0;
        unsigned long off = 0;
        size_t n;
        char line[256];
        total = (int)((sel->size + 15) / 16);
        cv->total = total;
        while (row <= inner_h && (n = fread(buf, 1, 16, f)) > 0) { /* NOLINT(clang-analyzer-unix.Stream) */
            if (idx++ < cv->scroll) {
                off += 16;
                continue;
            }
            util_format_hex_line(buf, n, off, line, sizeof(line));
            yas_print_utf8(cv->view.win, row, 1, "%.*s", inner_w, line);
            row++;
            off += 16;
        }
        fclose(f);
        cv->total = total;
        cv->current_size = st.st_size;
        cv->current_mtime = st.st_mtime;
        cv->current_hex = cv->hexmode;
        cv->current_scroll = cv->scroll;
        cv->current_h = inner_h;
        cv->current_w = inner_w;
        cv->current_valid = 1;
        content_view_draw_scrollbar(cv, total, inner_h, inner_w);
        return;
    }

    char *line = NULL;
    size_t cap = 0;
    long len;
    int row = 1;
    int idx = 0;
    while ((len = util_getline(&line, &cap, f)) != -1) {
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r'))
            line[--len] = '\0';
        if (idx++ >= cv->scroll && row <= inner_h) {
            /* Sanitize the line for safe rendering (no cursor tricks, no
             * wide/invalid UTF-8 that could overwrite the frame). */
            char clean[512];
            content_view_sanitize_text(line, (int)len, clean, sizeof(clean), inner_w);
            yas_print_utf8(cv->view.win, row, 1, "%s", clean);
            row++;
        }
        total++;
    }
    cv->total = total;
    cv->current_size = st.st_size;
    cv->current_mtime = st.st_mtime;
    cv->current_hex = cv->hexmode;
    cv->current_scroll = cv->scroll;
    cv->current_h = inner_h;
    cv->current_w = inner_w;
    cv->current_valid = 1;
    free(line);
    fclose(f);
    content_view_draw_scrollbar(cv, total, inner_h, inner_w);
}
