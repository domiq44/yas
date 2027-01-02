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
#include "help_view.h"
#include "info_view.h"
#include "platform.h"
#include "keymap.h"
#include "keyconf.h"
#include "layout.h"
#include "status.h"
#include "util.h"

/* Application state: the loaded directory and the three views. */
typedef struct {
    DirList dl;
    char curdir[1024];
    char initial_dir[1024];
    char error[256]; /* last navigation error shown in the status bar */
    int has_error;
    int fullscreen;
    int quit_requested;
    int mouse_enabled;
    int last_rows; /* Last known terminal rows (for config persistence) */
    int last_cols; /* Last known terminal cols (for config persistence) */
    MEVENT mouse;
    KeyMap keymap; /* Mapping de touches configure (yas.cfg) */
    Banner banner;
    Status status;
    FilesView files;
    InfoView info;
    ContentView content;
    HelpView help;
} App;

/* app_layout: recompute the layout and resize the views. The banner spans
 * the top line; in fullscreen the content view covers the rest. */
static void app_layout(App *app) {
    int rows, cols;
    getmaxyx(stdscr, rows, cols);

    banner_resize(&app->banner, 1, cols, 0, 0);
    status_resize(&app->status, 1, cols, rows - 1, 0);

    int top = 1;                 /* first row below the banner */
    int usable = rows - top - 1; /* reserve the bottom status footer */
    if (usable < 1) usable = 1;

    if (app->fullscreen) {
        content_view_resize(&app->content, usable, cols, top, 0);
        return;
    }

    Layout l;
    layout_compute(&l, rows, cols);

    files_view_resize(&app->files, usable, l.left_w, top, 0);
    info_view_resize(&app->info, l.rtop_h, l.right_w, top, l.left_w);
    content_view_resize(&app->content, l.rbot_h, l.right_w, top + l.rtop_h, l.left_w);

    /* La fenêtre d'aide occupe tout l'espace sous le bandeau (overlay). */
    help_view_resize(&app->help, usable, cols, top, 0);
}

/* app_now_string: format the current local date/time into `buf`. */
static void app_now_string(char *buf, size_t n) {
    int r = yas_format_time(time(NULL), buf, n);
    if (r > 0 && (size_t)r + 1 < n) buf[r] = ' '; /* espace final d'alignement */
}

/* app_render_banner: draw the top banner (left: Files [dir], right: time). */
static void app_render_banner(App *app) {
    char left[1200];
    char right[64];
    snprintf(left, sizeof(left), " Files in %s", app->curdir);
    app_now_string(right, sizeof(right));
    banner_render(&app->banner, left, right);
}

/* sort_mode_name: human-readable name of a SortMode. */
static const char *sort_mode_name(SortMode m) {
    switch (m) {
    case SORT_NAME:
        return "nom";
    case SORT_EXT:
        return "ext";
    case SORT_SIZE:
        return "taille";
    case SORT_DATE:
        return "date";
    default:
        return "?";
    }
}

/* app_clear_error: forget the last navigation error. */
static void app_clear_error(App *app) {
    app->error[0] = '\0';
    app->has_error = 0;
}

/* app_set_error: format a navigation/chdir/load failure for the status bar. */
static void app_set_error(App *app, const char *path, int err) {
    status_format_error(app->error, sizeof(app->error), path, err);
    app->has_error = 1;
}

/* app_render_status: draw the bottom status bar. In fullscreen (View Window
 * maximized) it shows the viewer (View Window + Hex/Text) and the hex/text
 * toggle hints; otherwise it shows the files panel (name + sort mode + entry
 * count) and the main shortcuts. The viewer has no footer of its own; the
 * hex/text toggle is only advertised when it is maximized. */
static void app_render_status(App *app) {
    char left[256];
    char right[256];

    if (app->has_error) {
        snprintf(left, sizeof(left), "%s", app->error);
        snprintf(right, sizeof(right), "q: quitter  ?: aide");
    } else if (app->fullscreen) {
        snprintf(left, sizeof(left), "View Window | %s", app->content.hexmode ? "Hex" : "Text");
        snprintf(right, sizeof(right), "?: aide  Alt+H/Alt+T: Hex/Text  Esc/q: retour");
    } else {
        int n = dirlist_count(&app->dl);
        snprintf(left, sizeof(left), "Fichiers | tri: %s | %d entrées",
                 sort_mode_name(dirlist_sort_mode(&app->dl)), n);
        snprintf(right, sizeof(right), "?: aide  Alt+H/Alt+T: Hex/Text  Enter: ouvrir  q: quitter");
    }
    status_render(&app->status, left, right);
}

/* app_render: draw the banner, the views and push them to the terminal. */
static void app_render(App *app) {
    int rows, cols;
    getmaxyx(stdscr, rows, cols);
    app_render_banner(app);

    int sel = files_view_selected(&app->files);
    const Entry *entry = (sel >= 0) ? dirlist_get(&app->dl, sel) : NULL;

    if (app->fullscreen) {
        content_view_render(&app->content, entry);
        wrefresh(view_window(&app->content.view));
        if (help_view_is_visible(&app->help) && view_window(&app->help.view)) {
            help_view_render(&app->help, rows, cols);
            wrefresh(view_window(&app->help.view));
        }
        app_render_status(app);
        return;
    }

    files_view_render(&app->files);
    info_view_render(&app->info, &app->dl);
    content_view_render(&app->content, entry);

    wrefresh(view_window(&app->files.view));
    wrefresh(view_window(&app->info.view));
    wrefresh(view_window(&app->content.view));

    /* Overlay d'aide par-dessus les vues quand visible. */
    if (help_view_is_visible(&app->help)) {
        help_view_render(&app->help, rows, cols);
        wrefresh(view_window(&app->help.view));
    }

    app_render_status(app);
}

/* read_escape_sequence: read the bytes following ESC. Uses a short 50ms
 * timeout for the first byte (to detect a lone ESC) then non-blocking reads
 * for the remaining bytes. Returns the number of bytes read (0 for lone ESC).
 * Fills `app->mouse` is not relevant here. */
static int read_escape_sequence(int *seq, int max_len) {
    int len = 0;

    timeout(50);
    int c = getch();
    if (c == ERR) {
        timeout(1000);
        return 0; /* lone ESC */
    }
    seq[len++] = c;

    nodelay(stdscr, TRUE);
    while (len < max_len) {
        int d = getch();
        if (d == ERR) break;
        seq[len++] = d;
    }
    nodelay(stdscr, FALSE);
    timeout(1000);

    return len;
}

/* decode_escape_action: decode a post-ESC byte sequence into a KeyAction.
 * Handles a re-reported lone ESC (len==1 && seq[0]==27), configured CSI
 * sequences, and the built-in keymap decoder. */
static KeyAction decode_escape_action(App *app, const int *seq, int len) {
    /* With keypad(TRUE) a lone ESC may be re-reported: treat it as ESC. */
    if (len == 1 && seq[0] == 27) {
        KeyAction ka = keyconf_lookup_escape(&app->keymap);
        return ka != KEYACT_NONE ? ka : KEYACT_ESC;
    }

    /* Mapping configure pour cette sequence post-ESC (ex: [A, [18~). */
    char seq_str[16] = "";
    for (int i = 0; i < len; i++)
        seq_str[i] = (char)seq[i];
    seq_str[len] = '\0';
    KeyAction ka = keyconf_lookup_csi(&app->keymap, seq_str);
    if (ka != KEYACT_NONE) return ka;

    return keymap_decode(seq, len);
}

/* read_action: read one key and decode it into a KeyAction. A 1s timeout
 * yields KEYACT_TICK so the banner clock can refresh. Arrow keys are decoded
 * from their raw escape sequence so that both the normal (ESC [ B) and
 * application (ESC O B) forms are handled. Mouse events fill `app->mouse`. */
static KeyAction read_action(App *app) {
    int ch = getch();

    if (ch == ERR) return KEYACT_TICK; /* timeout -> refresh clock */
    if (ch == KEY_MOUSE && app->mouse_enabled) {
        if (getmouse(&app->mouse) == OK) return KEYACT_MOUSE;
        return KEYACT_NONE;
    }
    if (ch == KEY_RESIZE) return KEYACT_RESIZE;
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
    default:
        break;
    }
    if (ch != 27) {
        KeyAction ka = keyconf_lookup_simple(&app->keymap, ch);
        return ka != KEYACT_NONE ? ka : keymap_from_char(ch);
    }

    /* ESC: collect the bytes that follow and decode the action. */
    int seq[8];
    int len = read_escape_sequence(seq, 8);
    return decode_escape_action(app, seq, len);
}

/* app_reload: reload the directory list from app->curdir, keeping the
 * previous list when the load fails. Return 0 on success, -1 otherwise. */
static int app_reload(App *app) {
    DirList next = {0};
    if (dirlist_load(&next, app->curdir) != 0) {
        app_set_error(app, app->curdir, errno);
        return -1;
    }
    app_clear_error(app);
    dirlist_free(&app->dl);
    app->dl = next;
    files_view_set_dir(&app->files, &app->dl);
    return 0;
}

/* app_enter_selected: descend into a directory, or open a file fullscreen. */
static void app_enter_selected(App *app) {
    int idx = files_view_selected(&app->files);
    const Entry *sel = dirlist_get(&app->dl, idx);
    if (!sel) return;

    if (!sel->is_dir) {
        /* Open the file in a full-screen, scrollable content view. */
        app_clear_error(app);
        app->fullscreen = 1;
        app->content.scroll = 0;
        app_layout(app);
        return;
    }

    char prev[1024];
    if (!getcwd(prev, sizeof(prev))) {
        app_set_error(app, app->curdir, errno);
        return;
    }

    char target[1024];
    snprintf(target, sizeof(target), "%s", sel->path);

    if (chdir(target) != 0) {
        app_set_error(app, target, errno);
        return; /* keep current dir on failure */
    }
    if (!getcwd(app->curdir, sizeof(app->curdir))) {
        int err = errno;
        chdir(prev);
        snprintf(app->curdir, sizeof(app->curdir), "%s", prev);
        app_set_error(app, target, err);
        return;
    }
    if (app_reload(app) != 0) {
        chdir(prev);
        snprintf(app->curdir, sizeof(app->curdir), "%s", prev);
        return;
    }
}

/* app_go_up: go to the parent directory and reload; return 0 if already at
 * the initial directory (caller should then quit), 1 otherwise. */
static int app_go_up(App *app) {
    if (strcmp(app->curdir, app->initial_dir) == 0 || yas_is_root(app->curdir))
        return 0; /* back at the start/root -> quit */

    char prev[1024];
    if (!getcwd(prev, sizeof(prev))) {
        app_set_error(app, app->curdir, errno);
        return 1;
    }
    if (chdir("..") != 0) {
        app_set_error(app, app->curdir, errno);
        return 1; /* stay put, keep running */
    }
    if (!getcwd(app->curdir, sizeof(app->curdir))) {
        int err = errno;
        chdir(prev);
        snprintf(app->curdir, sizeof(app->curdir), "%s", prev);
        app_set_error(app, prev, err);
        return 1;
    }
    if (app_reload(app) != 0) {
        chdir(prev);
        snprintf(app->curdir, sizeof(app->curdir), "%s", prev);
        return 1;
    }
    return 1;
}

/* app_handle_mouse: handle a mouse event (wheel scroll, left click, right
 * click). */
static void app_handle_mouse(App *app) {
    const MEVENT *m = &app->mouse;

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
    if (m->bstate & (BUTTON3_CLICKED | BUTTON3_PRESSED | BUTTON3_DOUBLE_CLICKED)) {
        if (app->fullscreen) {
            app->fullscreen = 0;
            app_layout(app);
        } else if (!app_go_up(app)) {
            app->quit_requested = 1;
        }
        return;
    }

    if (!(m->bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) || app->fullscreen) return;

    /* Only clicks inside the files list are handled. */
    WINDOW *w = view_window(&app->files.view);
    if (!w) return;
    int by, bx, h, ww;
    getbegyx(w, by, bx);
    getmaxyx(w, h, ww);
    if (m->y <= by || m->y >= by + h - 1 || m->x <= bx || m->x >= bx + ww - 1) return;

    int idx = files_view_index_at(&app->files, m->y - (by + 1));
    if (idx < 0) return;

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
    app_clear_error(app);
    int page = 1;
    int inner = app->fullscreen ? view_inner_height(&app->content.view) : view_inner_height(&app->files.view);
    if (inner > 0) page = inner;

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
        if (app->fullscreen)
            content_view_scroll_to_end(&app->content);
        else
            files_view_set_selection(&app->files, dirlist_count(&app->dl) - 1);
        break;
    case KEYACT_ENTER:
        app_enter_selected(app);
        break;
    case KEYACT_HEX:
    case KEYACT_TEXT:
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
    case KEYACT_HELP:
        help_view_toggle(&app->help);
        break;
    case KEYACT_RESIZE: {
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

/* app_sync_terminal_size: resynchronise la disposition si la taille du
 * terminal a change (detectee via yas_get_terminal_size, portable). */
static void app_sync_terminal_size(App *app) {
    int rows, cols;
    if (yas_get_terminal_size(&rows, &cols) != 0) return;
    if (rows <= 0 || cols <= 0) return;
    int cur_rows, cur_cols;
    getmaxyx(stdscr, cur_rows, cur_cols);
    if (getenv("YAS_DEBUG_RESIZE")) {
        FILE *lf = fopen("yas_debug.log", "a");
        if (lf) {
            fprintf(lf, "app: read=%dx%d maxyx=%dx%d last=%dx%d\n", rows, cols, cur_rows, cur_cols,
                    app->last_rows, app->last_cols);
            fflush(lf);
            fclose(lf);
        }
        fprintf(stderr, "app: read=%dx%d maxyx=%dx%d last=%dx%d\n", rows, cols, cur_rows, cur_cols,
                app->last_rows, app->last_cols);
    }
    if (rows == app->last_rows && cols == app->last_cols) return;
    resizeterm(rows, cols);
    /* Fallback si resizeterm n'a pas mis a jour LINES/COLS (Windows). */
    int r2, c2;
    getmaxyx(stdscr, r2, c2);
    if (r2 != rows || c2 != cols) {
        LINES = rows;
        COLS = cols;
        wresize(stdscr, rows, cols);
    }
    app->last_rows = rows;
    app->last_cols = cols;
    app_layout(app);
    clearok(stdscr, TRUE);
    refresh();
    if (getenv("YAS_DEBUG_RESIZE")) {
        int pr, pc;
        getmaxyx(stdscr, pr, pc);
        FILE *lf = fopen("yas_debug.log", "a");
        if (lf) {
            fprintf(lf, "app: resized -> maxyx=%dx%d\n", pr, pc);
            fflush(lf);
            fclose(lf);
        }
        fprintf(stderr, "app: resized -> maxyx=%dx%d\n", pr, pc);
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
    if (cwd_save(startdir, sizeof(startdir)) != 0) startdir[0] = '\0';

    if (chdir(target) != 0) {
        /* A stale saved last_dir must not prevent startup. */
        if (have_config && target == config_dir) {
            target = ".";
            if (chdir(target) != 0) {
                fprintf(stderr, "yas: cannot chdir to '%s': %s\n", target, strerror(errno));
                return EXIT_FAILURE;
            }
        } else {
            fprintf(stderr, "yas: cannot chdir to '%s': %s\n", target, strerror(errno));
            return EXIT_FAILURE;
        }
    }

    App app;
    memset(&app, 0, sizeof(app));
    app.mouse_enabled = 1; /* mouse capture on by default */

    /* Chargement du mapping de touches (yas.cfg, sans ncurses).
     * keyconf_defaults applique les valeurs par défaut ; keyconf_load
     * surcharge avec ~/.config/yas/yas.cfg s'il existe. Aucune ecriture
     * implicite du fichier de config n'est effectuee au lancement. */
    keyconf_defaults(&app.keymap);
    keyconf_load(&app.keymap);

    if (!getcwd(app.curdir, sizeof(app.curdir))) {
        perror("getcwd");
        return EXIT_FAILURE;
    }

    if (dirlist_load(&app.dl, app.curdir) != 0) {
        fprintf(stderr, "yas: cannot load '%s': %s\n", app.curdir, strerror(errno));
        return EXIT_FAILURE;
    }
    snprintf(app.initial_dir, sizeof(app.initial_dir), "%s", app.curdir);

    initscr();
    cbreak();
    noecho();
    keypad(stdscr, TRUE); /* translate special keys; required for mouse */
    set_escdelay(50);     /* fast lone-ESC / ALT detection */
    if (app.mouse_enabled) mousemask(ALL_MOUSE_EVENTS, NULL);
    curs_set(0);
    start_color();
    use_default_colors();

    /* Use the real terminal size. Do not force it from the config: the
     * terminal already knows its size, and emitting "\033[8;...t" (CSI 8)
     * can shrink/grow the window unexpectedly, e.g. on Windows, which
     * made the first launch render small until the next resize/relaunch. */
    int rows, cols;
    getmaxyx(stdscr, rows, cols);
    app.last_rows = rows;
    app.last_cols = cols;

    files_view_create(&app.files, 1, 1, 0, 0);
    info_view_create(&app.info, 1, 1, 0, 0);
    content_view_create(&app.content, 1, 1, 0, 0);
    banner_create(&app.banner, 1, 1, 0, 0);
    help_view_create(&app.help, 1, 1, 0, 0);
    files_view_set_dir(&app.files, &app.dl);

    app_layout(&app);
    refresh();
    app_render(&app);

    timeout(1000); /* 1s tick so the banner clock refreshes */

    for (;;) {
        KeyAction action = read_action(&app);
        if (action == KEYACT_TICK) {
            app_render_banner(&app);
            app_sync_terminal_size(&app);
            continue;
        }
        if (action == KEYACT_ESC) {
            app_clear_error(&app);
            if (help_view_is_visible(&app.help)) {
                help_view_hide(&app.help); /* cacher l'aide au lieu de quitter */
            } else if (app.fullscreen) {
                app.fullscreen = 0; /* leave fullscreen content view */
                app_layout(&app);
            } else if (!app_go_up(&app)) {
                break; /* ESC at initial dir -> quit */
            }
        } else {
            app_handle_key(&app, action);
        }
        if (app.quit_requested) break;
        app_render(&app);
    }

    endwin();

    content_view_destroy(&app.content);
    info_view_destroy(&app.info);
    files_view_destroy(&app.files);
    banner_destroy(&app.banner);
    status_destroy(&app.status);
    help_view_destroy(&app.help);
    dirlist_free(&app.dl);

    /* Save last visited directory to config. */
    cwd_save_last_dir(app.curdir);

    /* Save last window size to config (best-effort). */
    if (app.last_rows > 0 && app.last_cols > 0) cwd_save_win_size(app.last_rows, app.last_cols);

    /* Always leave the process back in its launch directory. */
    if (startdir[0]) cwd_restore(startdir);
    return EXIT_SUCCESS;
}
