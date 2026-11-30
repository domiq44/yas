/*
 * @file    app.c
 * @brief   Application orchestration and event loop (ESC to quit).
 * @project yas - ncurses file browser
 * @date    2026-11-29
 */
#include "app.h"

#include "view.h"
#include <errno.h>
#include <locale.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "banner.h"
#include "content_view.h"
#include "cwd.h"
#include "entry.h"
#include "files_view.h"
#include "info_view.h"
#include "keymap.h"
#include "keyconf.h"
#include "layout.h"
#include "util.h"

/* Application state: the loaded directory and the three views. */
typedef struct {
  DirList dl;
  char curdir[1024];
  char initial_dir[1024];
  int fullscreen;
  int quit_requested;
  int mouse_enabled;
  int last_rows;   /* Last known terminal rows (for config persistence) */
  int last_cols;   /* Last known terminal cols (for config persistence) */
  MEVENT mouse;
  KeyMap keymap;   /* Mapping de touches configure (yas.cfg) */
  Banner banner;
  FilesView files;
  InfoView info;
  ContentView content;
} App;

/* app_layout: recompute the layout and resize the views. The banner spans
 * the top line; in fullscreen the content view covers the rest. */
static void app_layout(App *app) {
  int rows, cols;
  getmaxyx(stdscr, rows, cols);

  banner_resize(&app->banner, 1, cols, 0, 0);

  int top = 1; /* first row below the banner */
  int usable = rows - top;
  if (usable < 1)
    usable = 1;

  if (app->fullscreen) {
    content_view_resize(&app->content, usable, cols, top, 0);
    return;
  }

  Layout l;
  layout_compute(&l, rows, cols);

  files_view_resize(&app->files, usable, l.left_w, top, 0);
  info_view_resize(&app->info, l.rtop_h, l.right_w, top, l.left_w);
  content_view_resize(&app->content, l.rbot_h, l.right_w, top + l.rtop_h,
                      l.left_w);
}

/* app_now_string: format the current local date/time into `buf`. */
static void app_now_string(char *buf, size_t n) {
  time_t now = time(NULL);
  struct tm tm;
  localtime_r(&now, &tm);
  strftime(buf, n, "%Y-%m-%d %H:%M:%S ", &tm);
}

/* app_render_banner: draw the top banner (left: Files [dir], right: time). */
static void app_render_banner(App *app) {
  char left[1200];
  char right[64];
  snprintf(left, sizeof(left), " Files in %s", app->curdir);
  app_now_string(right, sizeof(right));
  banner_render(&app->banner, left, right);
}

/* app_render: draw the banner, the views and push them to the terminal. */
static void app_render(App *app) {
  app_render_banner(app);

  int sel = files_view_selected(&app->files);
  const Entry *entry = (sel >= 0) ? dirlist_get(&app->dl, sel) : NULL;

  if (app->fullscreen) {
    content_view_render(&app->content, entry);
    wrefresh(view_window(&app->content.view));
    return;
  }

  files_view_render(&app->files);
  info_view_render(&app->info, &app->dl);
  content_view_render(&app->content, entry);

  wrefresh(view_window(&app->files.view));
  wrefresh(view_window(&app->info.view));
  wrefresh(view_window(&app->content.view));
}

/* read_action: read one key and decode it into a KeyAction. A 1s timeout
 * yields KEYACT_TICK so the banner clock can refresh. Arrow keys are decoded
 * from their raw escape sequence so that both the normal (ESC [ B) and
 * application (ESC O B) forms are handled. Mouse events fill `app->mouse`. */
static KeyAction read_action(App *app) {
  int ch = getch();

  if (ch == ERR)
    return KEYACT_TICK; /* timeout -> refresh clock */
  if (ch == KEY_MOUSE && app->mouse_enabled) {
    if (getmouse(&app->mouse) == OK)
      return KEYACT_MOUSE;
    return KEYACT_NONE;
  }
  if (ch == KEY_RESIZE)
    return KEYACT_RESIZE;
  switch (ch) {
  case KEY_UP:
    return KEYACT_UP;
  case KEY_DOWN:
    return KEYACT_DOWN;
  case KEY_LEFT:
    return KEYACT_LEFT;
  case KEY_RIGHT:
    return KEYACT_RIGHT;
  case KEY_PPAGE:
    return KEYACT_PPAGE;
  case KEY_NPAGE:
    return KEYACT_NPAGE;
  case KEY_HOME:
    return KEYACT_HOME;
  case KEY_END:
    return KEYACT_END;
  case KEY_F(7):
  case KEY_F(8):
  case KEY_F(9):
  case KEY_F(10):
  case KEY_F(12):
    {
      int fn = 0;
      if (ch == KEY_F(7)) fn = 7;
      else if (ch == KEY_F(8)) fn = 8;
      else if (ch == KEY_F(9)) fn = 9;
      else if (ch == KEY_F(10)) fn = 10;
      else fn = 12;
      KeyAction ka = keyconf_lookup_fkey(&app->keymap, fn);
      return ka != KEYACT_NONE ? ka :
             (fn == 12 ? KEYACT_MOUSE_TOGGLE :
              fn == 7 ? KEYACT_SORT_NAME :
              fn == 8 ? KEYACT_SORT_EXT :
              fn == 9 ? KEYACT_SORT_SIZE : KEYACT_SORT_DATE);
    }
  default:
    break;
  }
  if (ch != 27) {
    KeyAction ka = keyconf_lookup_simple(&app->keymap, ch);
    return ka != KEYACT_NONE ? ka : keymap_from_char(ch);
  }

  /* Collect the bytes that follow ESC (short timeout for a lone ESC). */
  int seq[8];
  int len = 0;

  timeout(50);
  int c = getch();
  if (c == ERR) {
    timeout(1000);
    KeyAction ka = keyconf_lookup_escape(&app->keymap);
    return ka != KEYACT_NONE ? ka : KEYACT_ESC; /* lone ESC -> quit */
  }
  seq[len++] = c;

  nodelay(stdscr, TRUE);
  while (len < 8) {
    int d = getch();
    if (d == ERR)
      break;
    seq[len++] = d;
  }
  nodelay(stdscr, FALSE);
  timeout(1000);

  /* With keypad(TRUE) a lone ESC may be re-reported: treat it as ESC. */
  if (len == 1 && seq[0] == 27) {
    KeyAction ka = keyconf_lookup_escape(&app->keymap);
    return ka != KEYACT_NONE ? ka : KEYACT_ESC;
  }

  /* Mapping configure pour cette sequence post-ESC (ex: [A, [18~). */
  {
    char seq_str[16] = "";
    for (int i = 0; i < len; i++)
      seq_str[i] = (char)seq[i];
    seq_str[len] = '\0';
    KeyAction ka = keyconf_lookup_csi(&app->keymap, seq_str);
    if (ka != KEYACT_NONE)
      return ka;
  }

  return keymap_decode(seq, len);
}

/* app_enter_selected: descend into a directory, or open a file fullscreen. */
static void app_enter_selected(App *app) {
  int idx = files_view_selected(&app->files);
  const Entry *sel = dirlist_get(&app->dl, idx);
  if (!sel)
    return;

  if (!sel->is_dir) {
    /* Open the file in a full-screen, scrollable content view. */
    app->fullscreen = 1;
    app->content.scroll = 0;
    app_layout(app);
    return;
  }

  char target[1024];
  snprintf(target, sizeof(target), "%s", sel->path);

  if (chdir(target) != 0)
    return; /* keep current dir on failure */
  if (!getcwd(app->curdir, sizeof(app->curdir)))
    return;

  dirlist_free(&app->dl);
  dirlist_load(&app->dl, app->curdir);
  files_view_set_dir(&app->files, &app->dl);
}

/* app_go_up: go to the parent directory and reload; return 0 if already at
 * the initial directory (caller should then quit), 1 otherwise. */
static int app_go_up(App *app) {
  if (strcmp(app->curdir, app->initial_dir) == 0 ||
      strcmp(app->curdir, "/") == 0)
    return 0; /* back at the start/root -> quit */

  if (chdir("..") != 0)
    return 1; /* stay put, keep running */
  if (!getcwd(app->curdir, sizeof(app->curdir)))
    return 1;

  dirlist_free(&app->dl);
  dirlist_load(&app->dl, app->curdir);
  files_view_set_dir(&app->files, &app->dl);
  return 1;
}

/* app_handle_mouse: handle a mouse event (wheel scroll, left click, right
 * click). */
static void app_handle_mouse(App *app) {
  MEVENT *m = &app->mouse;

  if (m->bstate & BUTTON4_PRESSED) { /* wheel up */
    if (app->fullscreen)
      content_view_scroll(&app->content, -3);
    else
      files_view_move(&app->files, -3);
    return;
  }
  if (m->bstate & BUTTON5_PRESSED) { /* wheel down */
    if (app->fullscreen)
      content_view_scroll(&app->content, 3);
    else
      files_view_move(&app->files, 3);
    return;
  }

  /* Right click -> ESC behavior (exit fullscreen / go up / quit at initial). */
  if (m->bstate &
      (BUTTON3_CLICKED | BUTTON3_PRESSED | BUTTON3_DOUBLE_CLICKED)) {
    if (app->fullscreen) {
      app->fullscreen = 0;
      app_layout(app);
    } else if (!app_go_up(app)) {
      app->quit_requested = 1;
    }
    return;
  }

  if (!(m->bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) ||
      app->fullscreen)
    return;

  /* Only clicks inside the files list are handled. */
  WINDOW *w = view_window(&app->files.view);
  int by, bx, h, ww;
  getbegyx(w, by, bx);
  getmaxyx(w, h, ww);
  if (m->y <= by || m->y >= by + h - 1 || m->x <= bx || m->x >= bx + ww - 1)
    return;

  int idx = files_view_index_at(&app->files, m->y - (by + 1));
  if (idx < 0)
    return;

  /* A double-click always opens the clicked entry. */
  if (m->bstate & BUTTON1_DOUBLE_CLICKED) {
    files_view_set_selection(&app->files, idx);
    app_enter_selected(app);
    return;
  }

  int act = util_click_action(files_view_selected(&app->files), idx);
  if (act == 1)
    app_enter_selected(app); /* 2nd click opens */
  else if (act == 0)
    files_view_set_selection(&app->files, idx);
}

/* app_handle_key: apply a decoded action to the application state. */
static void app_handle_key(App *app, KeyAction action) {
  int page = 1;
  int inner = view_inner_height(&app->files.view);
  if (inner > 0)
    page = inner;

  switch (action) {
  case KEYACT_MOUSE:
    app_handle_mouse(app);
    break;
  case KEYACT_UP:
    if (app->fullscreen)
      content_view_scroll(&app->content, -1);
    else
      files_view_move(&app->files, -1);
    break;
  case KEYACT_DOWN:
    if (app->fullscreen)
      content_view_scroll(&app->content, 1);
    else
      files_view_move(&app->files, 1);
    break;
  case KEYACT_PPAGE:
    if (app->fullscreen)
      content_view_scroll(&app->content, -page);
    else
      files_view_move(&app->files, -page);
    break;
  case KEYACT_NPAGE:
    if (app->fullscreen)
      content_view_scroll(&app->content, page);
    else
      files_view_move(&app->files, page);
    break;
  case KEYACT_HOME:
    if (app->fullscreen)
      app->content.scroll = 0;
    else
      files_view_set_selection(&app->files, 0);
    break;
  case KEYACT_END:
    if (!app->fullscreen)
      files_view_set_selection(&app->files, dirlist_count(&app->dl) - 1);
    break;
  case KEYACT_ENTER:
    app_enter_selected(app);
    break;
  case KEYACT_HEX:
  case KEYACT_TEXT:
    if (app->fullscreen)
      content_view_toggle_hex(&app->content);
    break;
  case KEYACT_MOUSE_TOGGLE:
    app->mouse_enabled = !app->mouse_enabled;
    if (app->mouse_enabled)
      mousemask(ALL_MOUSE_EVENTS, NULL);
    else
      mousemask(0, NULL);
    break;
  case KEYACT_SORT_NAME:
    dirlist_sort(&app->dl, SORT_NAME);
    files_view_set_selection(&app->files, files_view_selected(&app->files));
    break;
  case KEYACT_SORT_EXT:
    dirlist_sort(&app->dl, SORT_EXT);
    files_view_set_selection(&app->files, files_view_selected(&app->files));
    break;
  case KEYACT_SORT_SIZE:
    dirlist_sort(&app->dl, SORT_SIZE);
    files_view_set_selection(&app->files, files_view_selected(&app->files));
    break;
  case KEYACT_SORT_DATE:
    dirlist_sort(&app->dl, SORT_DATE);
    files_view_set_selection(&app->files, files_view_selected(&app->files));
    break;
  case KEYACT_RESIZE:
    endwin();
    refresh();
    {
      int rows, cols;
      getmaxyx(stdscr, rows, cols);
      app->last_rows = rows;
      app->last_cols = cols;
    }
    app_layout(app);
    clear();
    refresh();
    break;
  default:
    break;
  }
}

/* app_run: set up ncurses, run the loop until ESC, then clean up. */
int app_run(const char *dir) {
  /* Determine target directory: argv[1] > config last_dir > "." */
  char config_dir[1024];
  int have_config = (cwd_load_last_dir(config_dir, sizeof(config_dir)) == 0);
  const char *target = (dir && *dir) ? dir : (have_config ? config_dir : ".");

  /* Enable UTF-8 so wide glyphs (e.g. the hex-dump separator) render. */
  setlocale(LC_ALL, "");

  /* Remember the launch directory so we can restore it on exit. */
  char startdir[1024];
  if (cwd_save(startdir, sizeof(startdir)) != 0)
    startdir[0] = '\0';

  if (chdir(target) != 0) {
    fprintf(stderr, "yas: cannot chdir to '%s': %s\n", target, strerror(errno));
    return EXIT_FAILURE;
  }

  App app;
  memset(&app, 0, sizeof(app));
  app.mouse_enabled = 1; /* mouse capture on by default */

  /* Chargement du mapping de touches (yas.cfg, sans ncurses). */
  keyconf_defaults(&app.keymap);
  keyconf_create_default(); /* crée yas.cfg par défaut s'il est absent */
  keyconf_load(&app.keymap);

  if (!getcwd(app.curdir, sizeof(app.curdir))) {
    perror("getcwd");
    return EXIT_FAILURE;
  }

  dirlist_load(&app.dl, app.curdir);
  snprintf(app.initial_dir, sizeof(app.initial_dir), "%s", app.curdir);

  initscr();
  cbreak();
  noecho();
  keypad(stdscr, TRUE); /* translate special keys; required for mouse */
  set_escdelay(50);     /* fast lone-ESC / ALT detection */
  if (app.mouse_enabled)
    mousemask(ALL_MOUSE_EVENTS, NULL);
  curs_set(0);
  start_color();
  use_default_colors();

  /* Try to restore window size from config (best-effort, terminal may ignore). */
  int saved_rows = 0, saved_cols = 0;
  if (cwd_load_win_size(&saved_rows, &saved_cols) == 0) {
    printf("\033[8;%d;%dt", saved_rows, saved_cols);
    fflush(stdout);
    app.last_rows = saved_rows;
    app.last_cols = saved_cols;
  } else {
    int rows, cols;
    getmaxyx(stdscr, rows, cols);
    app.last_rows = rows;
    app.last_cols = cols;
  }

  files_view_create(&app.files, 1, 1, 0, 0);
  info_view_create(&app.info, 1, 1, 0, 0);
  content_view_create(&app.content, 1, 1, 0, 0);
  banner_create(&app.banner, 1, 1, 0, 0);
  files_view_set_dir(&app.files, &app.dl);

  app_layout(&app);
  refresh();
  app_render(&app);

  timeout(1000); /* 1s tick so the banner clock refreshes */

  KeyAction action;
  for (;;) {
    action = read_action(&app);
    if (action == KEYACT_TICK) {
      app_render_banner(&app); /* refresh the clock only */
      continue;
    }
    if (action == KEYACT_ESC) {
      if (app.fullscreen) {
        app.fullscreen = 0; /* leave fullscreen content view */
        app_layout(&app);
      } else if (!app_go_up(&app)) {
        break; /* ESC at initial dir -> quit */
      }
    } else {
      app_handle_key(&app, action);
    }
    if (app.quit_requested)
      break;
    app_render(&app);
  }

  endwin();

  content_view_destroy(&app.content);
  info_view_destroy(&app.info);
  files_view_destroy(&app.files);
  banner_destroy(&app.banner);
  dirlist_free(&app.dl);

  /* Save last visited directory to config. */
  cwd_save_last_dir(app.curdir);

  /* Save last window size to config (best-effort). */
  if (app.last_rows > 0 && app.last_cols > 0)
    cwd_save_win_size(app.last_rows, app.last_cols);

  /* Always leave the process back in its launch directory. */
  if (startdir[0])
    cwd_restore(startdir);
  return EXIT_SUCCESS;
}