/*
 * @file    util.c
 * @brief   Implementation of the formatting helpers.
 * @project yas - ncurses file browser
 * @date    2026-11-29
 */
#include "util.h"
#include "platform.h"

#include <ctype.h>
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* util_human_size: scale a byte count to B/K/M/... and format it. */
void util_human_size(off_t sz, char *buf, size_t n) {
    static const char *units[] = {"B", "K", "M", "G", "T", "P"};
    double s = (double)sz;
    int u = 0;
    while (s >= 1024.0 && u < 5) {
        s /= 1024.0;
        u++;
    }
    snprintf(buf, n, "%.1f%s", s, units[u]);
}

/* util_home_dir: return the user home directory, or NULL when unset. */
const char *util_home_dir(void) { return yas_home_dir(); }

/* util_format_time: render a time_t as local "YYYY-MM-DD HH:MM:SS". */
void util_format_time(time_t t, char *buf, size_t n) { yas_format_time(t, buf, n); }

/* util_mem_available: report available memory (see platform). */
void util_mem_available(char *buf, size_t n) { yas_mem_available(buf, n); }

/* util_format_entry_line: render "name size date time" (size = "<dir>" if dir).
 */
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
void util_format_entry_line(const char *name, off_t size, int is_dir, time_t ctime, char *buf, size_t n,
                            int name_w) {
    char sz[16], dt[32];
    if (is_dir)
        snprintf(sz, sizeof(sz), "<dir>");
    else
        util_human_size(size, sz, sizeof(sz));
    util_format_time(ctime, dt, sizeof(dt));
    snprintf(buf, n, "%-*.*s %8s  %s", name_w, name_w, name, sz, dt);
}

/* util_scroll_clamp: return the new offset after `delta`, never below 0. */
int util_scroll_clamp(int current, int delta) {
    int next = current + delta;
    return next < 0 ? 0 : next;
}

/* util_buf_append: append formatted text to buf without ever writing past
 * n-1 bytes; buf is always NUL-terminated. Returns the total length written. */
static int util_buf_append(char *buf, size_t n, size_t *pos, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    if (*pos < n) {
        int r = vsnprintf(buf + *pos, n - *pos, fmt, ap);
        int written = r < 0 ? 0 : r;
        if ((size_t)written > n - *pos) written = (int)(n - *pos);
        *pos += (size_t)written;
    }
    va_end(ap);
    if (*pos >= n) *pos = n - 1;
    buf[*pos] = '\0';
    return (int)*pos;
}

/* util_format_hex_line: build "address|hex|text" for one 16-byte row.
 * Bounds-safe: never writes past buf[n-1], always NUL-terminates. */
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
void util_format_hex_line(const unsigned char *data, size_t len, unsigned long offset, char *buf, size_t n) {
    size_t p = 0;
    if (n == 0) return;

    util_buf_append(buf, n, &p, "%08lx | ", offset);

    for (int i = 0; i < 8; i++)
        util_buf_append(buf, n, &p, i ? " %02x" : "%02x", i < (int)len ? data[i] : 0);
    util_buf_append(buf, n, &p, " - ");
    for (int i = 8; i < 16; i++)
        util_buf_append(buf, n, &p, i > 8 ? " %02x" : "%02x", i < (int)len ? data[i] : 0);

    util_buf_append(buf, n, &p, " | ");
    for (int i = 0; i < (int)len && i < 16; i++) {
        unsigned char c = data[i];
        util_buf_append(buf, n, &p, "%c", isprint(c) ? c : '.');
    }
}

/* util_scrollbar: compute thumb size/position (pure). */
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
void util_scrollbar(int total, int inner, int scroll, int *thumb, int *pos) {
    if (inner <= 0 || total <= inner) {
        *thumb = inner > 0 ? inner : 0;
        *pos = 0;
        return;
    }
    int t = inner * inner / total;
    if (t < 1) t = 1;
    int maxpos = inner - t;
    int p = (scroll * maxpos) / (total - inner);
    if (p < 0) p = 0;
    if (p > maxpos) p = maxpos;
    *thumb = t;
    *pos = p;
}

/* util_scrollbar_chars: pick the track/thumb glyphs (pure). */
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
void util_scrollbar_chars(int wide, wchar_t *track, wchar_t *thumb) {
    if (wide) {
        *track = L'\u2591'; /* light shade  */
        *thumb = L'\u2593'; /* dark shade   */
    } else {
        *track = L'|';
        *thumb = L'#';
    }
}

/* util_hex_separator: return the single-char hex-dump zone separator ('|'). */
int util_hex_separator(void) { return '|'; }

/* util_index_at: map a visible row to a list index (pure). */
int util_index_at(int scroll, int rel_row, int count) {
    int idx = scroll + rel_row;
    if (rel_row < 0 || idx < 0 || idx >= count) return -1;
    return idx;
}

/* util_click_action: select/open/ignore decision (pure). */
int util_click_action(int selected, int clicked) {
    if (clicked < 0) return 2;         /* ignore */
    if (clicked == selected) return 1; /* open */
    return 0;                          /* select */
}

/* util_getline: portable getline replacement (reads until newline/EOF). */
long util_getline(char **lineptr, size_t *n, FILE *stream) {
    if (!lineptr || !n || !stream) return -1;
    size_t cap = *n;
    char *buf = *lineptr;
    size_t len = 0;
    int c;
    if (!buf) {
        cap = 0;
        buf = NULL;
    }
    while ((c = fgetc(stream)) != EOF) {
        if (len + 1 >= cap) {
            size_t ncap = cap ? cap * 2 : 128;
            char *nb = realloc(buf, ncap);
            if (!nb) {
                *lineptr = buf;
                *n = cap;
                return -1;
            }
            buf = nb;
            cap = ncap;
        }
        buf[len++] = (char)c;
        if (c == '\n') break;
    }
    if (len == 0 && c == EOF) {
        *lineptr = buf;
        *n = cap;
        return -1;
    }
    buf[len] = '\0';
    *lineptr = buf;
    *n = cap;
    return (long)len;
}
