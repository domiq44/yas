/*
 * @file    test_app.c
 * @brief   Integration test for app_run with the ncurses stub.
 * @project yas - ncurses file browser
 * @date    2026-12-30
 *
 * POSIX-only: uses mkdtemp, setenv, getcwd and /tmp paths. Not portable to
 * Windows; skipped explicitly on Windows (SKIP_RETURN_CODE 77) rather than
 * risking a false pass. See MODEL.md and README.md for details.
 */

#if !defined(_WIN32)
#include "app.h"
#include "entry.h"
#include "ncurses_stub.h"
#include "realloc_fail.h"
#include "test.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define TEST_SETENV(k, v) setenv(k, v, 1)

/* write_file: create a file with the given content (test helper). */
static void write_file(const char *path, const char *content) {
    FILE *f = fopen(path, "w");
    if (f) {
        fputs(content, f);
        fclose(f);
    }
}

/* make_tmpdir: create a temporary directory from a fixed prefix without a
 * format-truncation warning when the destination size is only known at runtime. */
static void make_tmpdir(char *base, size_t base_sz, const char *prefix) {
    size_t n = strlen(prefix);
    if (n >= base_sz) {
        base[0] = '\0';
        return;
    }
    memcpy(base, prefix, n + 1);
    if (!mkdtemp(base)) base[0] = '\0';
}

/* make_path: join base and a fixed suffix into dst, failing safely on a
 * destination that is too small. */
static void make_path(char *dst, size_t dst_sz, const char *base, const char *suffix) {
    size_t n = strlen(base);
    size_t m = strlen(suffix);
    if (n + m + 2 > dst_sz) {
        dst[0] = '\0';
        return;
    }
    memcpy(dst, base, n);
    dst[n] = '/';
    memcpy(dst + n + 1, suffix, m + 1);
}

/* make_fixture: create a temp HOME and a target directory with one file. */
static void make_fixture(char *base, size_t base_sz, char *target, size_t target_sz, char *home,
                         size_t home_sz) {
    make_tmpdir(base, base_sz, "/tmp/yas_test_app_XXXXXX");
    if (!base[0]) return;
    snprintf(target, target_sz, "%s/docs", base);
    mkdir(target, 0700);
    snprintf(home, home_sz, "%s/home", base);
    mkdir(home, 0700);

    char path[2048];
    snprintf(path, sizeof path, "%s/hello.txt", target);
    write_file(path, "hello\n");
}

/* make_nav_fixture: create a temp HOME and a parent containing sub/ and a file. */
static void make_nav_fixture(char *base, size_t base_sz, char *parent, size_t parent_sz, char *home,
                             size_t home_sz) {
    make_tmpdir(base, base_sz, "/tmp/yas_test_app_nav_XXXXXX");
    if (!base[0]) return;
    snprintf(parent, parent_sz, "%s", base);
    snprintf(home, home_sz, "%s/home", base);
    mkdir(home, 0700);
    char sub[1024];
    snprintf(sub, sizeof sub, "%s/sub", parent);
    mkdir(sub, 0700);

    char path[2048];
    snprintf(path, sizeof path, "%s/hello.txt", parent);
    write_file(path, "hello\n");
}

/* Captured status line containing an error, and whether it was seen. */
static char g_error_line[1024];
static int g_error_seen;

/* capture_refresh: remember the first refreshed status line containing an
 * error, for the integration test. */
static void capture_refresh(const WINDOW *win) {
    const char *line = ncurses_stub_window_line(win, 0);
    if (line && strstr(line, "Erreur") && !g_error_seen) {
        g_error_seen = 1;
        snprintf(g_error_line, sizeof g_error_line, "%s", line);
    }
}

/* make_reload_fail_fixture: parent with 65 entries (one 64->128 realloc) and
 * sub with 64 entries (the ".." realloc is the second one). All parent entries
 * are directories, sorted so that the first one is the reload target. */
static void make_reload_fail_fixture(char *base, size_t base_sz, char *parent, size_t parent_sz, char *sub,
                                     size_t sub_sz, char *home, size_t home_sz) {
    make_tmpdir(base, base_sz, "/tmp/yas_test_app_reload_XXXXXX");
    if (!base[0]) return;
    make_path(parent, parent_sz, base, "parent");
    mkdir(parent, 0700);
    make_path(home, home_sz, base, "home");
    mkdir(home, 0700);
    make_path(sub, sub_sz, parent, "000sub");
    mkdir(sub, 0700);

    char other[2048];
    for (int i = 1; i <= 64; i++) {
        snprintf(other, sizeof other, "%s/%03da", parent, i);
        mkdir(other, 0700);
    }

    char path[2048];
    for (int i = 0; i < 64; i++) {
        snprintf(path, sizeof path, "%s/s%02d", sub, i);
        write_file(path, "x\n");
    }
}

/* config_contains: return 1 if the yas.cfg contains `needle`. */
static int config_contains(const char *needle) {
    const char *home = getenv("HOME");
    if (!home) return 0;

    char path[2048];
    snprintf(path, sizeof path, "%s/.config/yas/yas.cfg", home);
    FILE *f = fopen(path, "r");
    if (!f) return 0;

    char line[2048];
    int found = 0;
    while (fgets(line, sizeof line, f)) {
        if (strstr(line, needle)) {
            found = 1;
            break;
        }
    }
    fclose(f);
    return found;
}

/* test_app_run_smoke: app_run processes keys, exits cleanly and persists state. */
TEST(test_app_run_smoke) {
    /* Given a temporary HOME and a directory with one readable file */
    char base[256], target[256], home[256];
    char oldcwd[1024], newcwd[1024];
    make_fixture(base, sizeof base, target, sizeof target, home, sizeof home);
    CHECK(base[0] != '\0');
    if (!base[0]) return;

    getcwd(oldcwd, sizeof oldcwd);
    TEST_SETENV("HOME", home);

    /* When running the app with navigation, sort, help, resize, mouse and quit keys */
    ncurses_stub_reset();
    ncurses_stub_set_size(80, 24);
    ncurses_stub_simulate_click(5, 5);
    ncurses_stub_simulate_getch('j');
    ncurses_stub_simulate_getch('n');
    ncurses_stub_simulate_getch('?');
    ncurses_stub_simulate_getch(KEY_RESIZE);
    ncurses_stub_simulate_getch(KEY_MOUSE);
    ncurses_stub_simulate_getch('q');
    ncurses_stub_simulate_getch('q');

    int rc = app_run(target);

    /* Then it exits successfully, restores the cwd and persists last dir/size */
    CHECK_INT(rc, 0);
    char *gc = getcwd(newcwd, sizeof newcwd);
    CHECK(gc != NULL);
    if (gc) CHECK_STR(gc, oldcwd);

    char needle[2048];
    snprintf(needle, sizeof needle, "last_dir=%s", target);
    CHECK(config_contains(needle));
    snprintf(needle, sizeof needle, "last_rows=24");
    CHECK(config_contains(needle));
    snprintf(needle, sizeof needle, "last_cols=80");
    CHECK(config_contains(needle));

    /* And the event log shows a full run: keys read, rendering, endwin */
    int getchs = 0, refreshes = 0, ended = 0;
    for (int i = 0; i < ncurses_stub_event_count(); i++) {
        const char *e = ncurses_stub_event_at(i);
        if (!e) continue;
        if (strcmp(e, "getch") == 0)
            getchs++;
        else if (strcmp(e, "refresh") == 0)
            refreshes++;
        else if (strcmp(e, "endwin") == 0)
            ended = 1;
    }
    CHECK(getchs >= 7);
    CHECK(refreshes > 0);
    CHECK(ended);

    ncurses_stub_reset();
}

/* test_app_run_navigate_reload: entering a directory reloads it and ESC goes up. */
TEST(test_app_run_navigate_reload) {
    /* Given a temporary HOME and a parent containing sub/ and hello.txt */
    char base[256], parent[256], home[256];
    char oldcwd[1024], newcwd[1024];
    make_nav_fixture(base, sizeof base, parent, sizeof parent, home, sizeof home);
    CHECK(base[0] != '\0');
    if (!base[0]) return;

    getcwd(oldcwd, sizeof oldcwd);
    TEST_SETENV("HOME", home);

    /* When selecting sub/, entering it, going up, and quitting */
    ncurses_stub_reset();
    ncurses_stub_set_size(80, 24);
    ncurses_stub_simulate_getch('j');
    ncurses_stub_simulate_getch('\n');
    ncurses_stub_simulate_getch('q');
    ncurses_stub_simulate_getch('q');

    int rc = app_run(parent);

    /* Then it returns to the parent, reloads it, and exits successfully */
    CHECK_INT(rc, 0);
    char *gc = getcwd(newcwd, sizeof newcwd);
    CHECK(gc != NULL);
    if (gc) CHECK_STR(gc, oldcwd);

    char needle[2048];
    snprintf(needle, sizeof needle, "last_dir=%s", parent);
    CHECK(config_contains(needle));
    snprintf(needle, sizeof needle, "last_rows=24");
    CHECK(config_contains(needle));
    snprintf(needle, sizeof needle, "last_cols=80");
    CHECK(config_contains(needle));

    /* And both q keys were consumed: the first went up, the second quit */
    int getchs = 0;
    for (int i = 0; i < ncurses_stub_event_count(); i++) {
        const char *e = ncurses_stub_event_at(i);
        if (e && strcmp(e, "getch") == 0) getchs++;
    }
    CHECK_INT(getchs, 4);

    ncurses_stub_reset();
}

/* capture_fullscreen_end: remember the first content line containing
 * "line 29", to verify the fullscreen End/G scroll in the integration test.
 */
static void capture_fullscreen_end(const WINDOW *win) {
    for (int row = 0; row < 24; row++) {
        const char *line = ncurses_stub_window_line(win, row);
        if (line && strstr(line, "line 29")) {
            snprintf(g_error_line, sizeof g_error_line, "%s", line);
            g_error_seen = 1;
            return;
        }
    }
}

/* capture_help: remember that the help overlay was rendered in a refresh. */
static int g_help_seen;

static void capture_help(const WINDOW *win) {
    for (int row = 0; row < 24; row++) {
        const char *line = ncurses_stub_window_line(win, row);
        if (line && strstr(line, "Aide")) {
            g_help_seen = 1;
            return;
        }
    }
}

/* test_app_run_esc_quits: a lone ESC at the initial directory quits cleanly. */
TEST(test_app_run_esc_quits) {
    /* Given a temporary HOME and a directory with one readable file */
    char base[256], target[256], home[256];
    char oldcwd[1024], newcwd[1024];
    make_fixture(base, sizeof base, target, sizeof target, home, sizeof home);
    CHECK(base[0] != '\0');
    if (!base[0]) return;

    getcwd(oldcwd, sizeof oldcwd);
    TEST_SETENV("HOME", home);

    /* When pressing a lone ESC at the initial directory */
    ncurses_stub_reset();
    ncurses_stub_set_size(80, 24);
    ncurses_stub_simulate_getch(27);

    int rc = app_run(target);

    /* Then the app exits successfully and restores the launch directory */
    CHECK_INT(rc, 0);
    char *gc = getcwd(newcwd, sizeof newcwd);
    CHECK(gc != NULL);
    if (gc) CHECK_STR(gc, oldcwd);

    ncurses_stub_reset();
}

/* test_app_run_sort_fullscreen_help: sorting, paging, viewer toggles and
 * help overlay exercise the main key dispatch and fullscreen paths. */
TEST(test_app_run_sort_fullscreen_help) {
    /* Given a temporary HOME and a directory with one readable file */
    char base[256], target[256], home[256];
    char oldcwd[1024], newcwd[1024];
    make_fixture(base, sizeof base, target, sizeof target, home, sizeof home);
    CHECK(base[0] != '\0');
    if (!base[0]) return;

    getcwd(oldcwd, sizeof oldcwd);
    TEST_SETENV("HOME", home);

    /* When sorting by all modes, paging, opening the file, toggling the
     * viewer and help, then leaving fullscreen and quitting */
    ncurses_stub_reset();
    ncurses_stub_set_size(80, 24);
    ncurses_stub_simulate_getch('n');
    ncurses_stub_simulate_getch('e');
    ncurses_stub_simulate_getch('s');
    ncurses_stub_simulate_getch('d');
    ncurses_stub_simulate_getch('j');
    ncurses_stub_simulate_getch('k');
    ncurses_stub_simulate_getch('g');
    ncurses_stub_simulate_getch('G');
    ncurses_stub_simulate_getch('b');
    ncurses_stub_simulate_getch('f');
    ncurses_stub_simulate_getch('h');
    ncurses_stub_simulate_getch('t');
    ncurses_stub_simulate_getch('\n');
    ncurses_stub_simulate_getch('G');
    ncurses_stub_simulate_getch('h');
    ncurses_stub_simulate_getch('t');
    ncurses_stub_simulate_getch('?');
    ncurses_stub_simulate_getch('?');
    ncurses_stub_simulate_getch('q');
    ncurses_stub_simulate_getch('q');

    int rc = app_run(target);

    /* Then all keys were handled, fullscreen was left, and the app exited */
    CHECK_INT(rc, 0);
    char *gc = getcwd(newcwd, sizeof newcwd);
    CHECK(gc != NULL);
    if (gc) CHECK_STR(gc, oldcwd);

    ncurses_stub_reset();
}

static int g_fullscreen_seen;
static int g_fullscreen_hello;
static int g_fullscreen_ccc;

static void capture_fullscreen_status(const WINDOW *win) {
    for (int row = 0; row < 24; row++) {
        const char *line = ncurses_stub_window_line(win, row);
        if (line && strstr(line, "View Window")) {
            g_fullscreen_seen = 1;
            return;
        }
    }
}

static void capture_fullscreen_hello(const WINDOW *win) {
    for (int row = 0; row < 24; row++) {
        const char *line = ncurses_stub_window_line(win, row);
        if (!line) continue;
        if (strstr(line, "View Window")) g_fullscreen_seen = 1;
        if (strstr(line, "hello")) g_fullscreen_hello = 1;
    }
}

static void capture_fullscreen_ccc(const WINDOW *win) {
    for (int row = 0; row < 24; row++) {
        const char *line = ncurses_stub_window_line(win, row);
        if (line && strstr(line, "ccc")) g_fullscreen_ccc = 1;
    }
}

/* test_app_run_mouse_second_click_opens: a second click on the selected file
 * opens it in the fullscreen viewer. */
TEST(test_app_run_mouse_second_click_opens) {
    /* Given a temporary HOME and a directory with one readable file */
    char base[256], target[256], home[256];
    char oldcwd[1024], newcwd[1024];
    make_fixture(base, sizeof base, target, sizeof target, home, sizeof home);
    CHECK(base[0] != '\0');
    if (!base[0]) return;

    getcwd(oldcwd, sizeof oldcwd);
    TEST_SETENV("HOME", home);
    g_fullscreen_seen = 0;

    /* When clicking the hello.txt row twice, then leaving fullscreen and quitting */
    ncurses_stub_reset();
    ncurses_stub_set_size(80, 24);
    ncurses_stub_set_refresh_callback(capture_fullscreen_status);
    ncurses_stub_simulate_getch(KEY_MOUSE);
    ncurses_stub_simulate_click(2, 4);
    ncurses_stub_simulate_getch(KEY_MOUSE);
    ncurses_stub_simulate_click(2, 4);
    ncurses_stub_simulate_getch('q');
    ncurses_stub_simulate_getch('q');

    int rc = app_run(target);
    ncurses_stub_set_refresh_callback(NULL);

    /* Then the file opened fullscreen and the app exited cleanly */
    CHECK_INT(rc, 0);
    CHECK(g_fullscreen_seen);
    char *gc = getcwd(newcwd, sizeof newcwd);
    CHECK(gc != NULL);
    if (gc) CHECK_STR(gc, oldcwd);

    ncurses_stub_reset();
}

static void send_mouse_event(unsigned long long bstate, int x, int y) {
    ncurses_stub_simulate_getch(KEY_MOUSE);
    ncurses_stub_simulate_mouse_event(bstate, x, y);
}

/* test_app_run_mouse_wheel_right_click: scrolling the list and right-clicking
 * to go up exercises the non-fullscreen mouse paths. */
TEST(test_app_run_mouse_wheel_right_click) {
    /* Given a temporary HOME and a parent containing sub/ and hello.txt */
    char base[256], parent[256], home[256];
    char oldcwd[1024], newcwd[1024];
    make_nav_fixture(base, sizeof base, parent, sizeof parent, home, sizeof home);
    CHECK(base[0] != '\0');
    if (!base[0]) return;

    getcwd(oldcwd, sizeof oldcwd);
    TEST_SETENV("HOME", home);

    /* When entering sub/, scrolling, right-clicking to go up, then quitting */
    ncurses_stub_reset();
    ncurses_stub_set_size(80, 24);
    ncurses_stub_simulate_getch('j');
    ncurses_stub_simulate_getch('j');
    ncurses_stub_simulate_getch('\n');
    send_mouse_event(BUTTON5_PRESSED, 2, 4);
    send_mouse_event(BUTTON3_CLICKED, 2, 4);
    ncurses_stub_simulate_getch('q');

    int rc = app_run(parent);

    /* Then it returned to the parent and exited cleanly */
    CHECK_INT(rc, 0);
    char *gc = getcwd(newcwd, sizeof newcwd);
    CHECK(gc != NULL);
    if (gc) CHECK_STR(gc, oldcwd);

    ncurses_stub_reset();
}

/* test_app_run_mouse_wheel_up_fullscreen_right_click: wheeling in the
 * fullscreen viewer and right-clicking to leave it cover the fullscreen
 * mouse paths. */
TEST(test_app_run_mouse_wheel_up_fullscreen_right_click) {
    /* Given a temporary HOME and a directory with one readable file */
    char base[256], target[256], home[256];
    char oldcwd[1024], newcwd[1024];
    make_fixture(base, sizeof base, target, sizeof target, home, sizeof home);
    CHECK(base[0] != '\0');
    if (!base[0]) return;

    getcwd(oldcwd, sizeof oldcwd);
    TEST_SETENV("HOME", home);

    /* When opening the file, wheeling up in fullscreen, right-clicking to
     * leave, and quitting */
    ncurses_stub_reset();
    ncurses_stub_set_size(80, 24);
    ncurses_stub_simulate_getch('j');
    ncurses_stub_simulate_getch('\n');
    send_mouse_event(BUTTON4_PRESSED, 2, 4);
    send_mouse_event(BUTTON3_CLICKED, 2, 4);
    ncurses_stub_simulate_getch('q');

    int rc = app_run(target);

    /* Then the app exited cleanly */
    CHECK_INT(rc, 0);
    char *gc = getcwd(newcwd, sizeof newcwd);
    CHECK(gc != NULL);
    if (gc) CHECK_STR(gc, oldcwd);

    ncurses_stub_reset();
}

/* test_app_run_mouse_double_click_opens: a double-click on a file opens it
 * directly without the intermediate single-click selection. */
TEST(test_app_run_mouse_double_click_opens) {
    /* Given a temporary HOME and a directory with one readable file */
    char base[256], target[256], home[256];
    char oldcwd[1024], newcwd[1024];
    make_fixture(base, sizeof base, target, sizeof target, home, sizeof home);
    CHECK(base[0] != '\0');
    if (!base[0]) return;

    getcwd(oldcwd, sizeof oldcwd);
    TEST_SETENV("HOME", home);
    g_fullscreen_seen = 0;
    g_fullscreen_hello = 0;

    /* Add a second file so hello.txt is not the only entry and can be
     * double-clicked while a different entry is selected. */
    char second[1024];
    snprintf(second, sizeof second, "%s/second.txt", target);
    write_file(second, "second\n");

    /* When moving off hello.txt, double-clicking it, then leaving
     * fullscreen/quitting */
    ncurses_stub_reset();
    ncurses_stub_set_size(80, 24);
    ncurses_stub_set_refresh_callback(capture_fullscreen_hello);
    ncurses_stub_simulate_getch('k');
    send_mouse_event(BUTTON1_DOUBLE_CLICKED, 2, 2);
    ncurses_stub_simulate_getch('q');
    ncurses_stub_simulate_getch('q');

    int rc = app_run(target);
    ncurses_stub_set_refresh_callback(NULL);

    /* Then hello.txt opened fullscreen and the app exited cleanly */
    CHECK_INT(rc, 0);
    CHECK(g_fullscreen_seen);
    CHECK(g_fullscreen_hello);
    char *gc = getcwd(newcwd, sizeof newcwd);
    CHECK(gc != NULL);
    if (gc) CHECK_STR(gc, oldcwd);

    ncurses_stub_reset();
}

/* test_app_run_fullscreen_end_scrolls: opening a file and pressing End/G
 * scrolls it to the last lines before leaving fullscreen. */
TEST(test_app_run_fullscreen_end_scrolls) {
    /* Given a temporary HOME and a directory with a 30-line file */
    char base[256], target[256], home[256];
    char oldcwd[1024], newcwd[1024];
    make_fixture(base, sizeof base, target, sizeof target, home, sizeof home);
    CHECK(base[0] != '\0');
    if (!base[0]) return;

    char path[2048];
    snprintf(path, sizeof path, "%s/hello.txt", target);
    write_file(path, "line 0\nline 1\nline 2\nline 3\nline 4\nline 5\nline 6\nline "
                     "7\nline 8\nline 9\nline 10\nline 11\nline 12\nline 13\nline "
                     "14\nline 15\nline 16\nline 17\nline 18\nline 19\nline 20\nline "
                     "21\nline 22\nline 23\nline 24\nline 25\nline 26\nline 27\nline "
                     "28\nline 29\n");

    getcwd(oldcwd, sizeof oldcwd);
    TEST_SETENV("HOME", home);
    g_error_seen = 0;
    g_error_line[0] = '\0';

    /* When opening the file, scrolling to its end, then leaving fullscreen
     * and quitting */
    ncurses_stub_reset();
    ncurses_stub_set_size(80, 24);
    ncurses_stub_set_refresh_callback(capture_fullscreen_end);
    ncurses_stub_simulate_getch('j');
    ncurses_stub_simulate_getch('\n');
    ncurses_stub_simulate_getch('G');
    ncurses_stub_simulate_getch('q');
    ncurses_stub_simulate_getch('q');

    int rc = app_run(target);
    ncurses_stub_set_refresh_callback(NULL);

    /* Then the last line was rendered and the app exited cleanly */
    CHECK_INT(rc, 0);
    CHECK(g_error_seen);
    CHECK(strstr(g_error_line, "line 29") != NULL);
    char *gc = getcwd(newcwd, sizeof newcwd);
    CHECK(gc != NULL);
    if (gc) CHECK_STR(gc, oldcwd);

    ncurses_stub_reset();
}

TEST(test_app_run_fullscreen_help_visible) {
    /* Given a temporary HOME and a directory with one readable file */
    char base[256], target[256], home[256];
    char oldcwd[1024], newcwd[1024];
    make_fixture(base, sizeof base, target, sizeof target, home, sizeof home);
    CHECK(base[0] != '\0');
    if (!base[0]) return;

    getcwd(oldcwd, sizeof oldcwd);
    TEST_SETENV("HOME", home);
    g_help_seen = 0;

    /* When opening a file, showing the help overlay, hiding it, then leaving
     * fullscreen and quitting */
    ncurses_stub_reset();
    ncurses_stub_set_size(80, 24);
    ncurses_stub_set_refresh_callback(capture_help);
    ncurses_stub_simulate_getch('j');
    ncurses_stub_simulate_getch('\n');
    ncurses_stub_simulate_getch('?');
    ncurses_stub_simulate_getch('?');
    ncurses_stub_simulate_getch('q');
    ncurses_stub_simulate_getch('q');

    int rc = app_run(target);
    ncurses_stub_set_refresh_callback(NULL);

    /* Then the help overlay was rendered in fullscreen and the app exited cleanly */
    CHECK_INT(rc, 0);
    CHECK(g_help_seen);
    char *gc = getcwd(newcwd, sizeof newcwd);
    CHECK(gc != NULL);
    if (gc) CHECK_STR(gc, oldcwd);

    ncurses_stub_reset();
}

#if defined(YAS_REALLOC_WRAP_TEST)
/* test_app_run_navigate_reload_error: a failed reload restores the previous
 * directory and shows the error in the status bar instead of failing silently. */
TEST(test_app_run_navigate_reload_error) {
    /* Given a parent with 65 entries (one 64->128 realloc) and a sub with 64
     * entries, so the ".." realloc is the second matching one */
    char base[256], parent[256], sub[256], home[256];
    make_reload_fail_fixture(base, sizeof base, parent, sizeof parent, sub, sizeof sub, home, sizeof home);
    CHECK(base[0] != '\0');
    if (!base[0]) return;

    TEST_SETENV("HOME", home);

    /* When the initial load consumes the first matching realloc and entering
     * sub consumes the second, the reload fails deterministically */
    g_error_seen = 0;
    g_error_line[0] = '\0';
    ncurses_stub_reset();
    ncurses_stub_set_size(200, 50);
    ncurses_stub_set_refresh_callback(capture_refresh);
    realloc_fail_enable_new_size((size_t)(128 * sizeof(Entry)), 2);

    ncurses_stub_simulate_getch('j');
    ncurses_stub_simulate_getch('\n');
    ncurses_stub_simulate_getch('q');

    int rc = app_run(parent);
    realloc_fail_disable();
    ncurses_stub_set_refresh_callback(NULL);

    /* Then it exits, restores the parent, and shows the error/status */
    CHECK_INT(rc, 0);
    CHECK(g_error_seen);
    CHECK(strstr(g_error_line, "Erreur") != NULL);
    CHECK(strstr(g_error_line, sub) != NULL);

    char needle[2048];
    snprintf(needle, sizeof needle, "last_dir=%s", parent);
    CHECK(config_contains(needle));
    snprintf(needle, sizeof needle, "last_dir=%s", sub);
    CHECK(!config_contains(needle));

    ncurses_stub_reset();
}
#endif /* YAS_REALLOC_WRAP_TEST */
/* test_app_run_arrow_keys_select_and_open: three DOWN keys then Enter open
 * the third file in the fullscreen viewer. */
TEST(test_app_run_arrow_keys_select_and_open) {
    /* Given a temporary HOME and a directory with several files */
    char base[256], target[256], home[256];
    char oldcwd[1024], newcwd[1024];
    make_fixture(base, sizeof base, target, sizeof target, home, sizeof home);
    CHECK(base[0] != '\0');
    if (!base[0]) return;

    char path[1024];
    snprintf(path, sizeof path, "%s/aaa.txt", target);
    write_file(path, "aaa\n");
    snprintf(path, sizeof path, "%s/bbb.txt", target);
    write_file(path, "bbb\n");
    snprintf(path, sizeof path, "%s/ccc.txt", target);
    write_file(path, "ccc\n");

    getcwd(oldcwd, sizeof oldcwd);
    TEST_SETENV("HOME", home);
    g_fullscreen_ccc = 0;

    /* When moving down twice and opening the selection */
    ncurses_stub_reset();
    ncurses_stub_set_size(80, 24);
    ncurses_stub_set_refresh_callback(capture_fullscreen_ccc);
    ncurses_stub_simulate_getch(KEY_DOWN);
    ncurses_stub_simulate_getch(KEY_DOWN);
    ncurses_stub_simulate_getch(KEY_DOWN);
    ncurses_stub_simulate_getch('\n');
    ncurses_stub_simulate_getch('q');
    ncurses_stub_simulate_getch('q');

    int rc = app_run(target);
    ncurses_stub_set_refresh_callback(NULL);

    /* Then ccc.txt opened fullscreen and the app exited cleanly */
    CHECK_INT(rc, 0);
    CHECK(g_fullscreen_ccc);
    char *gc = getcwd(newcwd, sizeof newcwd);
    CHECK(gc != NULL);
    if (gc) CHECK_STR(gc, oldcwd);

    ncurses_stub_reset();
}

#endif /* !_WIN32 */

#if defined(_WIN32)
#include <stdio.h>
#endif

/* main: run all app tests, or skip explicitly on Windows. */
int main(void) {
#if defined(_WIN32)
    printf("test_app: skipped on Windows (POSIX integration test)\n");
    return 77;
#else
    RUN(test_app_run_smoke);
    RUN(test_app_run_navigate_reload);
    RUN(test_app_run_arrow_keys_select_and_open);
    RUN(test_app_run_esc_quits);
    RUN(test_app_run_sort_fullscreen_help);
    RUN(test_app_run_mouse_second_click_opens);
    RUN(test_app_run_mouse_wheel_right_click);
    RUN(test_app_run_mouse_wheel_up_fullscreen_right_click);
    RUN(test_app_run_mouse_double_click_opens);
    RUN(test_app_run_fullscreen_end_scrolls);
    RUN(test_app_run_fullscreen_help_visible);
#if defined(YAS_REALLOC_WRAP_TEST)
    RUN(test_app_run_navigate_reload_error);
#endif
    TEST_MAIN();
#endif
}
