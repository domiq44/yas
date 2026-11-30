/*
 * @file    content_view.c
 * @brief   Implementation of the right-bottom "View Window" content view.
 * @project yas - ncurses file browser
 * @date    2026-11-29
 */
#include "content_view.h"
#include "util.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

/* content_view_create: initialise the view geometry. */
void content_view_create(ContentView *cv, int h, int w, int y, int x) {
  view_create(&cv->view, h, w, y, x);
  cv->scroll = 0;
  cv->hexmode = 0;
}

/* content_view_destroy: destroy the underlying window. */
void content_view_destroy(ContentView *cv) { view_destroy(&cv->view); }

/* content_view_resize: recreate the window at a new geometry. */
void content_view_resize(ContentView *cv, int h, int w, int y, int x) {
  view_destroy(&cv->view);
  view_create(&cv->view, h, w, y, x);
}

/* content_view_scroll: shift the view by `delta` lines (clamped at top). */
void content_view_scroll(ContentView *cv, int delta) {
  cv->scroll = util_scroll_clamp(cv->scroll, delta);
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

/* content_view_draw_bottom_banner: draw the hint bar at the bottom
 * of the viewer (fullscreen mode). Matches hex dump format:
 *   Hex    ‖ ↑↓ Alt+H=Hex Alt+T=Text Esc=Cancel
 * Aligns '‖' with hex dump body separator (column 10, 1-indexed). */
static void content_view_draw_bottom_banner(ContentView *cv, int inner_h,
                                            int inner_w) {
  if (inner_h < 1 || inner_w < 1)
    return;
  int y = inner_h;  // last inner line
  const char *mode = cv->hexmode ? "Hex" : "Text";

  /* Hex dump body separator '‖' is at inner column 10 (1-indexed):
   * col 1: '│' (left border drawn by view frame)
   * col 2-9: address (8 chars)
   * col 10: ' ' (space after address)
   * col 11: '‖' (separator)
   * We want our '‖' at col 11 to align. */
  const int sep_col = 11;  // 1-indexed column for '‖'

  char hint[256];
  /* Format: "  Hex    ‖ ..." or "  Text   ‖ ..."
   * "  Hex" = 5 chars, need 5 spaces to reach col 11 (1+5+5=11)
   * "  Text" = 6 chars, need 4 spaces to reach col 11 */
  int mode_len = (int)strlen(mode);
  int prefix_len = 2 + mode_len;  // "  " + mode
  int spaces = sep_col - prefix_len - 2;  // -2 for '‖' and one less space
  if (spaces < 1)
    spaces = 1;

  snprintf(hint, sizeof(hint), "  %s%*s\xe2\x80\x96  \xe2\x86\x91\xe2\x86\x93  Alt+H=Hex  Alt+T=Text  Esc=Cancel ",
           mode, spaces, "");

  wattron(cv->view.win, A_REVERSE);
  mvwhline(cv->view.win, y, 1, ' ', inner_w);
  mvwprintw(cv->view.win, y, 1, "%.*s", inner_w, hint);
  wattroff(cv->view.win, A_REVERSE);
}

/* content_view_draw_scrollbar: draw the vertical scrollbar on the right. */
static void content_view_draw_scrollbar(ContentView *cv, int total, int inner_h,
                                        int inner_w) {
  if (inner_w < 1 || total <= inner_h)
    return;
  int thumb, pos;
  util_scrollbar(total, inner_h, cv->scroll, &thumb, &pos);
  wchar_t g_track, g_thumb;
  util_scrollbar_chars(YAS_WIDE, &g_track, &g_thumb);
  int x = inner_w;
  for (int r = 0; r < inner_h; r++)
    view_add_glyph(&cv->view, r + 1, x,
                   (r >= pos && r < pos + thumb) ? g_thumb : g_track);
}

/* content_view_render: show the selected file content, or a placeholder. */
void content_view_render(ContentView *cv, const Entry *sel) {
  view_draw_frame(&cv->view, "View Window");

  if (!cv->view.win)
    return;

  int inner_h = view_inner_height(&cv->view);
  int inner_w = view_inner_width(&cv->view);
  if (inner_h < 1)
    return;

  if (!sel) {
    mvwprintw(cv->view.win, 1, 1, "(no selection)");
    return;
  }
  if (sel->is_dir) {
    mvwprintw(cv->view.win, 1, 1, "(directory)");
    return;
  }

  FILE *f = fopen(sel->path, cv->hexmode ? "rb" : "r");
  if (!f) {
    mvwprintw(cv->view.win, 1, 1, "(cannot open file)");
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
    while (row <= inner_h && (n = fread(buf, 1, 16, f)) > 0) {
      if (idx++ < cv->scroll) {
        off += 16;
        continue;
      }
      util_format_hex_line(buf, n, off, line, sizeof(line));
#if YAS_WIDE
      /* Print the line, drawing the UTF-8 separator (‖) as a wide
       * glyph so it renders correctly on UTF-8 terminals. */
      char *bar = strstr(line, "\xe2\x80\x96");
      if (bar) {
        *bar = '\0';
        char *after = bar + 3;
        int col = 1 + (int)strlen(line);
        mvwprintw(cv->view.win, row, 1, "%.*s", inner_w, line);
        mvwaddwstr(cv->view.win, row, col, L"\u2016");
        mvwprintw(cv->view.win, row, col + 1, "%.*s", inner_w - col, after);
      } else {
        mvwprintw(cv->view.win, row, 1, "%.*s", inner_w, line);
      }
#else
      mvwprintw(cv->view.win, row, 1, "%.*s", inner_w, line);
#endif
      row++;
      off += 16;
    }
    fclose(f);
    content_view_draw_scrollbar(cv, total, inner_h, inner_w);
    content_view_draw_bottom_banner(cv, inner_h, inner_w);
    return;
  }

  char *line = NULL;
  size_t cap = 0;
  ssize_t len;
  int row = 1;
  int idx = 0;
  while ((len = getline(&line, &cap, f)) != -1) {
    while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r'))
      line[--len] = '\0';
    if (idx++ >= cv->scroll && row <= inner_h) {
      mvwprintw(cv->view.win, row, 1, "%.*s", inner_w, line);
      row++;
    }
    total++;
  }
free(line);
    fclose(f);
    content_view_draw_scrollbar(cv, total, inner_h, inner_w);
    content_view_draw_bottom_banner(cv, inner_h, inner_w);
}