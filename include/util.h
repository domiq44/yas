/*
 * @file    util.h
 * @brief   Formatting helpers (sizes, dates, available memory).
 * @project yas - ncurses file browser
 * @date    2026-11-29
 */
#ifndef UTIL_H
#define UTIL_H

#include <stddef.h>
#include <sys/types.h>
#include <time.h>
#include <wchar.h>

/* util_home_dir: return the user home directory (HOME, or USERPROFILE on
 * Windows), or NULL when none is set. */
const char *util_home_dir(void);

/* util_human_size: format a byte count into a human readable string. */
void util_human_size(off_t sz, char *buf, size_t n);

/* util_format_time: format a time_t as "YYYY-MM-DD HH:MM:SS" (local time). */
void util_format_time(time_t t, char *buf, size_t n);

/* util_mem_available: write the available system memory into buf. */
void util_mem_available(char *buf, size_t n);

/* util_format_entry_line: format "name size date time" into buf
 * (size is "<dir>" when `is_dir` is set); `name_w` is the name column. */
void util_format_entry_line(const char *name, off_t size, int is_dir, time_t ctime, char *buf, size_t n,
                            int name_w);

/* util_scroll_clamp: apply `delta` to a scroll offset, floored at 0. */
int util_scroll_clamp(int current, int delta);

/* util_format_hex_line: format one 16-byte hex-dump row into buf:
 * "address|8 hex - 8 hex|text" with '|' between the three zones. */
void util_format_hex_line(const unsigned char *data, size_t len, unsigned long offset, char *buf, size_t n);

/* util_scrollbar: compute the thumb size and position for a scrollbar of
 * `inner` rows over `total` items scrolled by `scroll`. */
void util_scrollbar(int total, int inner, int scroll, int *thumb, int *pos);

/* util_scrollbar_chars: select the track/thumb glyphs (Unicode shades when
 * `wide` is set, ASCII '#'/'|' otherwise). */
void util_scrollbar_chars(int wide, wchar_t *track, wchar_t *thumb);

/* util_index_at: map a visible row to a list index (scroll + row), or -1 if
 * the row is out of range. */
int util_index_at(int scroll, int rel_row, int count);

/* util_getline: portable getline replacement reading until newline/EOF;
 * returns the number of bytes read, or -1 on EOF/error. */
long util_getline(char **lineptr, size_t *n, FILE *stream);

/* util_click_action: decide the effect of a click on `clicked` when
 * `selected` is the current selection: 0 = select, 1 = open, 2 = ignore. */
int util_click_action(int selected, int clicked);

/* util_hex_separator: return the hex-dump zone separator character ('|'). */
int util_hex_separator(void);

#endif /* UTIL_H */
