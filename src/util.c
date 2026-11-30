/*
 * @file    util.c
 * @brief   Implementation of the formatting helpers.
 * @project yas - ncurses file browser
 * @date    2026-11-29
 */
#include "util.h"

#include <ctype.h>
#include <stdio.h>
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

/* util_format_time: render a time_t as local "YYYY-MM-DD HH:MM:SS". */
void util_format_time(time_t t, char *buf, size_t n) {
  struct tm tm;
  localtime_r(&t, &tm);
  strftime(buf, n, "%Y-%m-%d %H:%M:%S", &tm);
}

/* util_mem_available: read MemAvailable from /proc/meminfo. */
void util_mem_available(char *buf, size_t n) {
  FILE *f = fopen("/proc/meminfo", "r");
  if (f) {
    char line[256];
    while (fgets(line, sizeof(line), f)) {
      if (strncmp(line, "MemAvailable:", 13) == 0) {
        unsigned long kb = 0;
        if (sscanf(line + 13, "%lu", &kb) == 1) {
          double gb = (double)kb / 1024.0 / 1024.0;
          if (gb >= 1.0)
            snprintf(buf, n, "%.2f GB", gb);
          else
            snprintf(buf, n, "%.1f MB", (double)kb / 1024.0);
          fclose(f);
          return;
        }
      }
    }
    fclose(f);
  }
  snprintf(buf, n, "unknown");
}

/* util_format_entry_line: render "name size date time" (size = "<dir>" if dir).
 */
void util_format_entry_line(const char *name, off_t size, int is_dir,
                            time_t ctime, char *buf, size_t n, int name_w) {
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

/* util_format_hex_line: build "address|hex|text" for one 16-byte row. */
void util_format_hex_line(const unsigned char *data, size_t len,
                          unsigned long offset, char *buf, size_t n) {
  size_t cap = sizeof(char) * n;
  int p = 0;

  p += snprintf(buf + p, cap - p, "%08lx \xe2\x80\x96 ", offset);

  for (int i = 0; i < 8; i++)
    p += snprintf(buf + p, cap - p, i ? " %02x" : "%02x",
                  i < (int)len ? data[i] : 0);
  p += snprintf(buf + p, cap - p, " - ");
  for (int i = 8; i < 16; i++)
    p += snprintf(buf + p, cap - p, i > 8 ? " %02x" : "%02x",
                  i < (int)len ? data[i] : 0);

  p += snprintf(buf + p, cap - p, " | ");
  for (int i = 0; i < (int)len && i < 16; i++) {
    unsigned char c = data[i];
    p += snprintf(buf + p, cap - p, "%c", isprint(c) ? c : '.');
  }
}

/* util_scrollbar: compute thumb size/position (pure). */
void util_scrollbar(int total, int inner, int scroll, int *thumb, int *pos) {
  if (inner <= 0 || total <= inner) {
    *thumb = inner > 0 ? inner : 0;
    *pos = 0;
    return;
  }
  int t = inner * inner / total;
  if (t < 1)
    t = 1;
  int maxpos = inner - t;
  int p = (scroll * maxpos) / (total - inner);
  if (p < 0)
    p = 0;
  if (p > maxpos)
    p = maxpos;
  *thumb = t;
  *pos = p;
}

/* util_scrollbar_chars: pick the track/thumb glyphs (pure). */
void util_scrollbar_chars(int wide, wchar_t *track, wchar_t *thumb) {
  if (wide) {
    *track = L'\u2591'; /* light shade  */
    *thumb = L'\u2593'; /* dark shade   */
  } else {
    *track = L'|';
    *thumb = L'#';
  }
}

/* util_index_at: map a visible row to a list index (pure). */
int util_index_at(int scroll, int rel_row, int count) {
  int idx = scroll + rel_row;
  if (rel_row < 0 || idx < 0 || idx >= count)
    return -1;
  return idx;
}

/* util_click_action: select/open/ignore decision (pure). */
int util_click_action(int selected, int clicked) {
  if (clicked < 0)
    return 2; /* ignore */
  if (clicked == selected)
    return 1; /* open */
  return 0;   /* select */
}