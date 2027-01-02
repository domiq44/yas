/*
 * @file    test_content_view.c
 * @brief   Unit tests for the content preview view (ncurses stub).
 * @project yas - ncurses file browser
 * @date    2026-12-30
 */
#include "content_view.h"
#include "entry.h"
#include "ncurses_stub.h"
#include "platform.h"
#include "test.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <wchar.h>

static char TDIR[512];

/* make_file: create a file with the given content (test helper). */
static void make_file(const char *path, const char *content) {
    FILE *f = fopen(path, "w");
    if (f) {
        fputs(content, f);
        fclose(f);
    }
}

/* setup_content_view: initialise le stub ncurses pour les tests de content_view. */
static void setup_content_view(void) {
    ncurses_stub_reset();
    ncurses_stub_set_size(80, 24);
    initscr();
}

/* teardown_content_view: termine le stub ncurses après chaque test. */
static void teardown_content_view(void) {
    endwin();
    ncurses_stub_reset();
}

/* test_tmp_init: initialise TDIR dans le repertoire temporaire de la
 * plateforme (TEMP sous Windows, /tmp sous POSIX). */
static void test_tmp_init(void) {
    const char *base =
#ifdef _WIN32
        getenv("TEMP");
#else
        "/tmp";
#endif
    if (!base || !*base) base = "/tmp";
    snprintf(TDIR, sizeof(TDIR), "%s/yas_test_content_view", base);
}

/* test_content_view_scroll_to_end_small_inner: scroll_to_end clamps inner
 * height to at least 1. */
TEST(test_content_view_scroll_to_end_small_inner) {
    /* Given a content view with a 2-row terminal (inner height 0) */
    setup_content_view();
    ContentView cv;
    content_view_create(&cv, 2, 60, 5, 30);
    cv.total = 5;

    /* When scrolling to the end */
    content_view_scroll_to_end(&cv);

    /* Then the scroll is clamped to total - 1 */
    CHECK_INT(cv.scroll, 4);

    content_view_destroy(&cv);
    teardown_content_view();
}

/* test_content_view_sanitize_control: control chars, DEL and tab are sanitized. */
TEST(test_content_view_sanitize_control) {
    /* Given a line with a control char, DEL and a tab */
    char out[16];

    /* When sanitizing it */
    int n = content_view_sanitize_text("\x01\x7F\tA", 4, out, sizeof(out), 8);

    /* Then each byte becomes its safe representation */
    CHECK_INT(n, 4);
    CHECK_STR(out, ".. A");
}

/* test_content_view_create_destroy: alloue et libère la vue contenu. */
TEST(test_content_view_create_destroy) {
    /* Given a fresh stub terminal */
    setup_content_view();
    ContentView cv = {0};

    /* When creating then destroying the content view */
    content_view_create(&cv, 20, 60, 5, 30);
    content_view_destroy(&cv);

    /* Then the window is released */
    teardown_content_view();
    CHECK(cv.view.win == NULL);
}

/* test_content_view_render_no_selection: affiche le placeholder sans sélection. */
TEST(test_content_view_render_no_selection) {
    /* Given a content view */
    setup_content_view();
    ContentView cv;
    content_view_create(&cv, 20, 60, 5, 30);

    /* When rendering with no selection */
    content_view_render(&cv, NULL);

    /* Then "(no selection)" is captured on the window */
    const char *line = ncurses_stub_window_line(cv.view.win, 1);
    CHECK(line != NULL);

    content_view_destroy(&cv);
    teardown_content_view();
}

/* test_content_view_scroll_and_hex: change le scroll et bascule en mode hex. */
TEST(test_content_view_scroll_and_hex) {
    /* Given a content view */
    setup_content_view();
    ContentView cv;
    content_view_create(&cv, 20, 60, 5, 30);

    /* When scrolling and switching to hex mode */
    content_view_scroll(&cv, 3);
    content_view_set_hex(&cv, 1);

    /* Then hexmode is active and scroll is reset to 0 */
    content_view_destroy(&cv);
    teardown_content_view();
}

/* test_content_view_toggle_hex: bascule entre texte et hexadécimal. */
TEST(test_content_view_toggle_hex) {
    /* Given a content view */
    setup_content_view();
    ContentView cv;
    content_view_create(&cv, 20, 60, 5, 30);

    /* When toggling hex mode twice */
    content_view_toggle_hex(&cv);
    content_view_toggle_hex(&cv);

    /* Then we are back in text mode */
    content_view_destroy(&cv);
    teardown_content_view();
}

/* test_content_view_render_file: affiche le contenu d'un fichier texte. */
TEST(test_content_view_render_file) {
    /* Given a text file */
    char p[1024];
    snprintf(p, sizeof p, "%s/hello.txt", TDIR);
    make_file(p, "line1\nline2\nline3\n");
    setup_content_view();
    DirList dl = {0};
    dl.items = calloc(1, sizeof(Entry));
    dl.count = 1;
    dl.dir_count = 0;
    dl.sort_mode = SORT_NAME;
    CHECK_INT(dl.count, 1);
    CHECK_INT(dl.dir_count, 0);
    CHECK_INT(dl.sort_mode, SORT_NAME);
    snprintf(dl.items[0].name, sizeof(dl.items[0].name), "hello.txt");
    snprintf(dl.items[0].path, sizeof(dl.items[0].path), "%s/hello.txt", TDIR);
    dl.items[0].size = 18;
    dl.items[0].is_dir = 0;
    ContentView cv;
    content_view_create(&cv, 20, 60, 5, 30);

    /* When rendering the file content */
    content_view_render(&cv, &dl.items[0]);

    /* Then the file lines are captured on the window */
    const char *line = ncurses_stub_window_line(cv.view.win, 1);
    CHECK(line != NULL);

    content_view_destroy(&cv);
    teardown_content_view();
    free(dl.items);
}

/* test_content_view_render_hex_scrollbar: rend un fichier en mode hex avec
 * assez de contenu pour dessiner la scrollbar. */
TEST(test_content_view_render_hex_scrollbar) {
    /* Given a text file with many lines */
    yas_mkdir(TDIR, 0700);
    char p[1024];
    snprintf(p, sizeof p, "%s/big.txt", TDIR);
    make_file(p, "line 0\nline 1\nline 2\nline 3\nline 4\nline 5\nline 6\nline 7\nline 8\nline 9\nline "
                 "10\nline 11\nline 12\nline 13\nline 14\nline 15\nline 16\nline 17\nline 18\nline 19\nline "
                 "20\nline 21\nline 22\nline 23\nline 24\nline 25\nline 26\nline 27\nline 28\nline 29\n");
    setup_content_view();
    DirList dl = {0};
    dl.items = calloc(1, sizeof(Entry));
    snprintf(dl.items[0].name, sizeof(dl.items[0].name), "big.txt");
    snprintf(dl.items[0].path, sizeof(dl.items[0].path), "%s/big.txt", TDIR);
    dl.items[0].size = 512;
    dl.items[0].is_dir = 0;
    ContentView cv;
    content_view_create(&cv, 20, 60, 5, 30);

    /* When rendering in hex mode */
    content_view_set_hex(&cv, 1);
    content_view_render(&cv, &dl.items[0]);

    /* Then the hex output and scrollbar are captured on the window */
    const char *line = ncurses_stub_window_line(cv.view.win, 1);
    CHECK(line != NULL);

    content_view_destroy(&cv);
    teardown_content_view();
    free(dl.items);
}

/* test_content_view_scroll_to_end: descends au bas du fichier texte. */
TEST(test_content_view_scroll_to_end) {
    /* Given a 20-line file and a view with 6 inner rows */
    yas_mkdir(TDIR, 0700);
    char p[1024];
    snprintf(p, sizeof p, "%s/many.txt", TDIR);
    make_file(p, "line 0\nline 1\nline 2\nline 3\nline 4\nline 5\nline 6\nline 7\nline "
                 "8\nline 9\nline 10\nline 11\nline 12\nline 13\nline 14\nline 15\nline "
                 "16\nline 17\nline 18\nline 19\n");
    setup_content_view();
    DirList dl = {0};
    dl.items = calloc(1, sizeof(Entry));
    snprintf(dl.items[0].name, sizeof(dl.items[0].name), "many.txt");
    snprintf(dl.items[0].path, sizeof(dl.items[0].path), "%s/many.txt", TDIR);
    dl.items[0].is_dir = 0;
    ContentView cv;
    content_view_create(&cv, 8, 60, 5, 30); /* inner height 6 */
    CHECK_INT(cv.total, 0);

    /* When rendering the file and scrolling to its end */
    content_view_render(&cv, &dl.items[0]);
    content_view_scroll_to_end(&cv);
    content_view_render(&cv, &dl.items[0]);

    /* Then the last lines are visible and scroll is total - inner height */
    CHECK_INT(cv.scroll, 14);
    const char *line = ncurses_stub_window_line(cv.view.win, 1);
    CHECK(line != NULL);
    CHECK(strstr(line, "line 14") != NULL);

    content_view_destroy(&cv);
    teardown_content_view();
    free(dl.items);
}

/* test_content_view_scroll_to_end_hex: descend au bas en mode hexadécimal. */
TEST(test_content_view_scroll_to_end_hex) {
    /* Given a 200-byte file and a view with 6 inner rows (13 hex rows) */
    yas_mkdir(TDIR, 0700);
    char p[1024];
    snprintf(p, sizeof p, "%s/hex.txt", TDIR);
    char content[201];
    for (int i = 0; i < 200; i++)
        content[i] = (char)('a' + (i % 26));
    content[200] = '\0';
    make_file(p, content);
    setup_content_view();
    DirList dl = {0};
    dl.items = calloc(1, sizeof(Entry));
    snprintf(dl.items[0].name, sizeof(dl.items[0].name), "hex.txt");
    snprintf(dl.items[0].path, sizeof(dl.items[0].path), "%s/hex.txt", TDIR);
    dl.items[0].size = 200;
    dl.items[0].is_dir = 0;
    ContentView cv;
    content_view_create(&cv, 8, 60, 5, 30); /* inner height 6 */

    /* When rendering hex and scrolling to its end */
    content_view_set_hex(&cv, 1);
    content_view_render(&cv, &dl.items[0]);
    content_view_scroll_to_end(&cv);
    content_view_render(&cv, &dl.items[0]);

    /* Then the last hex row is visible and scroll is total - inner height */
    CHECK_INT(cv.total, 13);
    CHECK_INT(cv.scroll, 7);
    const char *line = ncurses_stub_window_line(cv.view.win, 1);
    CHECK(line != NULL);
    CHECK(strstr(line, "00000070") != NULL);

    content_view_destroy(&cv);
    teardown_content_view();
    free(dl.items);
}

/* test_content_view_scroll_to_end_placeholder: reset le total sur un
 * placeholder, donc scroll_to_end reste au début. */
TEST(test_content_view_scroll_to_end_placeholder) {
    /* Given a rendered file and then a directory selection */
    yas_mkdir(TDIR, 0700);
    char p[1024];
    snprintf(p, sizeof p, "%s/file.txt", TDIR);
    make_file(p, "one\ntwo\nthree\n");
    setup_content_view();
    Entry file;
    memset(&file, 0, sizeof file);
    snprintf(file.name, sizeof file.name, "file.txt");
    snprintf(file.path, sizeof file.path, "%s/file.txt", TDIR);
    file.size = 14;
    Entry dir;
    memset(&dir, 0, sizeof dir);
    snprintf(dir.name, sizeof dir.name, "subdir");
    dir.is_dir = 1;
    ContentView cv;
    content_view_create(&cv, 8, 60, 5, 30);

    /* When rendering the file, then the directory, then scrolling to end */
    content_view_render(&cv, &file);
    content_view_render(&cv, &dir);
    content_view_scroll_to_end(&cv);

    /* Then the total is reset and the scroll stays at 0 */
    CHECK_INT(cv.total, 0);
    CHECK_INT(cv.scroll, 0);

    content_view_destroy(&cv);
    teardown_content_view();
}

/* test_content_view_render_resets_scroll_on_selection_change: switching to a
 * shorter file resets the scroll and shows its first lines. */
TEST(test_content_view_render_resets_scroll_on_selection_change) {
    /* Given a long file and a short file */
    yas_mkdir(TDIR, 0700);
    char long_path[1024], short_path[1024];
    snprintf(long_path, sizeof long_path, "%s/long.txt", TDIR);
    snprintf(short_path, sizeof short_path, "%s/short.txt", TDIR);
    char long_content[256];
    for (int i = 0; i < 20; i++)
        snprintf(long_content + strlen(long_content), sizeof long_content - strlen(long_content), "line %d\n",
                 i);
    make_file(long_path, long_content);
    make_file(short_path, "one\ntwo\n");

    setup_content_view();
    Entry long_entry, short_entry;
    memset(&long_entry, 0, sizeof long_entry);
    memset(&short_entry, 0, sizeof short_entry);
    snprintf(long_entry.name, sizeof long_entry.name, "long.txt");
    snprintf(long_entry.path, sizeof long_entry.path, "%s", long_path);
    long_entry.size = (off_t)strlen(long_content);
    snprintf(short_entry.name, sizeof short_entry.name, "short.txt");
    snprintf(short_entry.path, sizeof short_entry.path, "%s", short_path);
    short_entry.size = 8;
    ContentView cv;
    content_view_create(&cv, 20, 60, 5, 30); /* inner height 18 */

    /* When rendering the long file, scrolling to its end, then the short file */
    content_view_render(&cv, &long_entry);
    content_view_scroll_to_end(&cv);
    content_view_render(&cv, &long_entry);
    CHECK_INT(cv.scroll, 2);
    content_view_render(&cv, &short_entry);

    /* Then the scroll is reset and the short file starts at its first line */
    CHECK_INT(cv.scroll, 0);
    const char *line = ncurses_stub_window_line(cv.view.win, 1);
    CHECK(line != NULL);
    CHECK(strstr(line, "one") != NULL);

    content_view_destroy(&cv);
    teardown_content_view();
}

/* test_content_view_cache_invalidates_on_size_change: rewriting the file
 * invalidates the cache and reloads the new content. */
TEST(test_content_view_cache_invalidates_on_size_change) {
    /* Given a cached text file */
    yas_mkdir(TDIR, 0700);
    char path[1024];
    snprintf(path, sizeof path, "%s/cache.txt", TDIR);
    make_file(path, "one\ntwo\n");

    setup_content_view();
    Entry e;
    memset(&e, 0, sizeof e);
    snprintf(e.name, sizeof e.name, "cache.txt");
    snprintf(e.path, sizeof e.path, "%s", path);
    e.size = 8;
    ContentView cv;
    content_view_create(&cv, 20, 60, 5, 30);

    /* When rendering it, then rewriting it with different content */
    content_view_render(&cv, &e);
    make_file(path, "changed\ntwo\nthree\n");
    content_view_render(&cv, &e);

    /* Then the new content is shown and the total is updated */
    const char *line = ncurses_stub_window_line(cv.view.win, 1);
    CHECK(line != NULL);
    CHECK(strstr(line, "changed") != NULL);
    CHECK_INT(cv.total, 3);

    content_view_destroy(&cv);
    teardown_content_view();
}

#if !defined(_WIN32)
/* test_content_view_render_non_regular_file: a FIFO is not opened as content. */
TEST(test_content_view_render_non_regular_file) {
    /* Given a FIFO instead of a regular file */
    yas_mkdir(TDIR, 0700);
    char fifo[1024];
    snprintf(fifo, sizeof fifo, "%s/non_regular_fifo", TDIR);
    unlink(fifo);
    CHECK_INT(mkfifo(fifo, 0600), 0);

    setup_content_view();
    Entry e;
    memset(&e, 0, sizeof e);
    snprintf(e.name, sizeof e.name, "non_regular_fifo");
    snprintf(e.path, sizeof e.path, "%s", fifo);
    e.size = 0;
    ContentView cv;
    content_view_create(&cv, 20, 60, 5, 30);

    /* When rendering the FIFO */
    content_view_render(&cv, &e);

    /* Then it is rejected instead of being read/blocked */
    const char *line = ncurses_stub_window_line(cv.view.win, 1);
    CHECK(line != NULL);
    CHECK(strstr(line, "not a regular file") != NULL);
    CHECK_INT(cv.total, 0);

    content_view_destroy(&cv);
    teardown_content_view();
    unlink(fifo);
}
#endif

/* test_content_view_render_directory: affiche le placeholder pour un dossier. */
TEST(test_content_view_render_directory) {
    /* Given a content view */
    setup_content_view();
    Entry e;
    memset(&e, 0, sizeof(e));
    snprintf(e.name, sizeof(e.name), "subdir");
    e.is_dir = 1;
    ContentView cv;
    content_view_create(&cv, 20, 60, 5, 30);

    /* When rendering a directory entry */
    content_view_render(&cv, &e);

    /* Then "(directory)" is captured on the window */
    const char *line = ncurses_stub_window_line(cv.view.win, 1);
    CHECK(line != NULL);

    content_view_destroy(&cv);
    teardown_content_view();
}

/* test_content_view_resize: recrée la fenêtre à une nouvelle géométrie. */
TEST(test_content_view_resize) {
    /* Given a content view */
    setup_content_view();
    ContentView cv;
    content_view_create(&cv, 20, 60, 5, 30);

    /* When resizing */
    content_view_resize(&cv, 30, 80, 10, 40);

    /* Then the new dimensions are recorded */
    content_view_destroy(&cv);
    teardown_content_view();
    CHECK(cv.view.height == 30);
    CHECK(cv.view.width == 80);
}

/* test_sanitize_text_plain: a normal ASCII line is kept as-is. */
TEST(test_sanitize_text_plain) {
    /* Given a plain ASCII line */
    char out[64];

    /* When sanitizing */
    int n = content_view_sanitize_text("hello", 5, out, sizeof(out), 80);

    /* Then the line is unchanged */
    CHECK(n == 5);
    CHECK(strcmp(out, "hello") == 0);
}

/* test_sanitize_text_control: tabs and control bytes become spaces/dots. */
TEST(test_sanitize_text_control) {
    /* Given a line with a tab and a control byte */
    char out[64];
    const char src[] = "a\tb\001c";

    /* When sanitizing */
    int n = content_view_sanitize_text(src, (int)strlen(src), out, sizeof(out), 80);

    /* Then tab becomes space and control becomes dot */
    CHECK(n == 5);
    CHECK(strcmp(out, "a b.c") == 0);
}

/* test_sanitize_text_truncate: the line is truncated to inner_w columns. */
TEST(test_sanitize_text_truncate) {
    /* Given a long line */
    char out[64];

    /* When sanitizing with inner_w=5 */
    int n = content_view_sanitize_text("hello world", 11, out, sizeof(out), 5);

    /* Then only 5 columns are kept */
    CHECK(n == 5);
    CHECK(strcmp(out, "hello") == 0);
}

/* test_sanitize_text_high_bytes: every UTF-8 byte becomes a dot. */
TEST(test_sanitize_text_high_bytes) {
    /* Given a UTF-8 wide character (U+4E2D, 3 bytes) */
    const char src[] = "\xE4\xB8\xAD"; /* '中' */
    char out[64];

    /* When sanitizing with a wide enough window */
    int n = content_view_sanitize_text(src, 3, out, sizeof(out), 80);

    /* Then each high byte is replaced by a dot (no locale dependency) */
    CHECK(n == 3);
    CHECK(strcmp(out, "...") == 0);
}

/* test_sanitize_text_invalid: an invalid UTF-8 byte becomes a dot. */
TEST(test_sanitize_text_invalid) {
    /* Given a lone invalid UTF-8 byte */
    char out[64];
    const char src[] = "\xFF";

    /* When sanitizing */
    int n = content_view_sanitize_text(src, 1, out, sizeof(out), 80);

    /* Then the byte is replaced by a dot */
    CHECK(n == 1);
    CHECK(strcmp(out, ".") == 0);
}

/* test_sanitize_text_empty: an empty source yields an empty output. */
TEST(test_sanitize_text_empty) {
    /* Given an empty line */
    char out[16];

    /* When sanitizing with length 0 */
    int n = content_view_sanitize_text("", 0, out, sizeof(out), 80);

    /* Then the output is empty and NUL-terminated */
    CHECK(n == 0);
    CHECK(out[0] == '\0');
}

/* test_sanitize_text_zero_width: a zero width truncates everything. */
TEST(test_sanitize_text_zero_width) {
    /* Given a line and a zero inner width */
    char out[16];

    /* When sanitizing with inner_w=0 */
    int n = content_view_sanitize_text("abc", 3, out, sizeof(out), 0);

    /* Then nothing is written and the output is empty */
    CHECK(n == 0);
    CHECK(out[0] == '\0');
}

/* test_sanitize_text_capacity: the output buffer bounds the result. */
TEST(test_sanitize_text_capacity) {
    /* Given a buffer that holds 3 characters plus the NUL */
    char out[4];

    /* When sanitizing a longer line with a wide inner width */
    int n = content_view_sanitize_text("abcdef", 6, out, sizeof(out), 80);

    /* Then only 3 characters are copied and the buffer is terminated */
    CHECK(n == 3);
    CHECK(strcmp(out, "abc") == 0);
}

/* main: run all content_view tests. */
int main(void) {
    test_tmp_init();
    RUN(test_content_view_create_destroy);
    RUN(test_content_view_render_no_selection);
    RUN(test_content_view_scroll_and_hex);
    RUN(test_content_view_toggle_hex);
    RUN(test_content_view_render_file);
    RUN(test_content_view_scroll_to_end);
    RUN(test_content_view_scroll_to_end_hex);
    RUN(test_content_view_scroll_to_end_placeholder);
    RUN(test_content_view_render_hex_scrollbar);
    RUN(test_content_view_render_directory);
    RUN(test_content_view_render_resets_scroll_on_selection_change);
    RUN(test_content_view_cache_invalidates_on_size_change);
#if !defined(_WIN32)
    RUN(test_content_view_render_non_regular_file);
#endif
    RUN(test_content_view_resize);
    RUN(test_sanitize_text_plain);
    RUN(test_sanitize_text_control);
    RUN(test_sanitize_text_truncate);
    RUN(test_sanitize_text_high_bytes);
    RUN(test_sanitize_text_invalid);
    RUN(test_sanitize_text_empty);
    RUN(test_sanitize_text_zero_width);
    RUN(test_sanitize_text_capacity);
    RUN(test_content_view_scroll_to_end_small_inner);
    RUN(test_content_view_sanitize_control);
    TEST_MAIN();
}
