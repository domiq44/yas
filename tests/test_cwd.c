#if !defined(_WIN32)
/*
 * @file    test_cwd.c
 * @brief   Unit tests for the working-directory save/restore helpers.
 * @project yas - ncurses file browser
 * @date    2026-11-30
 */
#include "cwd.h"
#include "test.h"

#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

#if defined(_WIN32)
#define TEST_MKDIR(p) mkdir(p)
#define TEST_SETENV(k, v) _putenv_s(k, v)
#else
#define TEST_MKDIR(p) mkdir(p, 0700)
#define TEST_SETENV(k, v) setenv(k, v, 1)
#endif

/* test_cwd_save_returns_current: saving yields the current directory. */
TEST(test_cwd_save_returns_current) {
    /* Given a buffer */
    char saved[1024];

    /* When saving the current directory */
    int rc = cwd_save(saved, sizeof saved);

    /* Then it succeeds and is non-empty */
    CHECK_INT(rc, 0);
    CHECK(saved[0] != '\0');
}

/* test_cwd_restore_roundtrip: restore returns to the saved directory. */
TEST(test_cwd_restore_roundtrip) {
    /* Given a saved directory */
    char saved[1024];
    cwd_save(saved, sizeof saved);

    /* When moving away then restoring */
    cwd_restore("/tmp");
    cwd_restore(saved);

    /* Then the current directory is the saved one again */
    char now[1024];
    getcwd(now, sizeof now);
    CHECK_STR(now, saved);
}

/* test_cwd_restore_failure: restoring an invalid path fails. */
TEST(test_cwd_restore_failure) {
    /* Given a path that does not exist */
    const char *bad = "/nonexistent/yas/dir";

    /* When restoring it */
    int rc = cwd_restore(bad);

    /* Then it reports failure */
    CHECK(rc != 0);
}

/* test_cwd_config_roundtrip: save and load last_dir from config. */
TEST(test_cwd_config_roundtrip) {
    /* Given a temporary HOME to isolate config */
    char tmpdir[1024];
    snprintf(tmpdir, sizeof(tmpdir), "/tmp/yas_test_%d", getpid());
    TEST_MKDIR(tmpdir);
    char old_home[1024];
    getcwd(old_home, sizeof(old_home));
    TEST_SETENV("HOME", tmpdir);

    /* Given a directory to save */
    const char *dir = "/some/test/path";

    /* When saving it */
    int rc_save = cwd_save_last_dir(dir);

    /* Then it succeeds */
    CHECK_INT(rc_save, 0);

    /* When loading it back */
    char loaded[1024];
    int rc_load = cwd_load_last_dir(loaded, sizeof(loaded));

    /* Then it loads the same directory */
    CHECK_INT(rc_load, 0);
    CHECK_STR(loaded, dir);

    /* Cleanup */
    TEST_SETENV("HOME", old_home);
    /* Note: leaving tmpdir for inspection if needed */
}

/* test_cwd_load_missing_config: loading non-existent config fails gracefully. */
TEST(test_cwd_load_missing_config) {
    /* Given a temporary HOME with no config */
    char tmpdir[1024];
    snprintf(tmpdir, sizeof(tmpdir), "/tmp/yas_test_%d_missing", getpid());
    TEST_MKDIR(tmpdir);
    char old_home[1024];
    getcwd(old_home, sizeof(old_home));
    TEST_SETENV("HOME", tmpdir);

    /* When loading from missing config */
    char buf[1024];
    int rc = cwd_load_last_dir(buf, sizeof(buf));

    /* Then it fails gracefully */
    CHECK(rc != 0);

    /* Cleanup */
    TEST_SETENV("HOME", old_home);
}

/* test_cwd_save_last_dir_empty: saving empty string is handled. */
TEST(test_cwd_save_last_dir_empty) {
    /* Given a temporary HOME */
    char tmpdir[1024];
    snprintf(tmpdir, sizeof(tmpdir), "/tmp/yas_test_%d_empty", getpid());
    TEST_MKDIR(tmpdir);
    char old_home[1024];
    getcwd(old_home, sizeof(old_home));
    TEST_SETENV("HOME", tmpdir);

    /* When saving empty string */
    int rc = cwd_save_last_dir("");

    /* Then it succeeds (writes empty value) */
    CHECK_INT(rc, 0);

    /* When loading it back */
    char loaded[1024];
    int rc_load = cwd_load_last_dir(loaded, sizeof(loaded));

    /* Then it loads empty (treated as not found) */
    CHECK(rc_load != 0);

    /* Cleanup */
    TEST_SETENV("HOME", old_home);
}

/* test_cwd_save_last_dir_permissions: the config file is owner-only. */
TEST(test_cwd_save_last_dir_permissions) {
    /* Given a temporary HOME to isolate config */
    char tmpdir[1024], path[1200];
    snprintf(tmpdir, sizeof(tmpdir), "/tmp/yas_test_%d_perms", getpid());
    TEST_MKDIR(tmpdir);
    char old_home[1024];
    getcwd(old_home, sizeof(old_home));
    TEST_SETENV("HOME", tmpdir);

    /* When saving last_dir */
    CHECK_INT(cwd_save_last_dir("/some/test/path"), 0);

    /* Then the config file has mode 0600 */
    snprintf(path, sizeof(path), "%s/.config/yas/yas.cfg", tmpdir);
    struct stat st;
    CHECK_INT(stat(path, &st), 0);
    CHECK_INT((st.st_mode & 0777) == 0600, 1);

    /* Cleanup */
    TEST_SETENV("HOME", old_home);
}

/* test_cwd_config_roundtrip_control_chars: newlines, CRs and backslashes are
 * escaped in one config line and restored on load. */
TEST(test_cwd_config_roundtrip_control_chars) {
    /* Given a temporary HOME and a directory with control characters */
    char tmpdir[1024];
    snprintf(tmpdir, sizeof(tmpdir), "/tmp/yas_test_%d_control", getpid());
    TEST_MKDIR(tmpdir);
    char old_home[1024];
    getcwd(old_home, sizeof(old_home));
    TEST_SETENV("HOME", tmpdir);
    const char *dir = "/tmp/yas_ctrl_\ndir\\with\rback\\slash";

    /* When saving and loading it */
    CHECK_INT(cwd_save_last_dir(dir), 0);
    char loaded[1024];
    CHECK_INT(cwd_load_last_dir(loaded, sizeof(loaded)), 0);

    /* Then the value roundtrips exactly */
    CHECK_STR(loaded, dir);

    /* Cleanup */
    TEST_SETENV("HOME", old_home);
}

/* test_cwd_config_loads_literal_escapes_without_marker: a config written by
 * an older version keeps literal backslash escapes. */
TEST(test_cwd_config_loads_literal_escapes_without_marker) {
    /* Given a temporary HOME and a legacy config with a literal backslash-n */
    char tmpdir[1024], path[1200];
    snprintf(tmpdir, sizeof(tmpdir), "/tmp/yas_test_%d_legacy", getpid());
    TEST_MKDIR(tmpdir);
    char old_home[1024];
    getcwd(old_home, sizeof(old_home));
    TEST_SETENV("HOME", tmpdir);
    snprintf(path, sizeof(path), "%s/.config/yas/yas.cfg", tmpdir);
    CHECK_INT(cwd_ensure_config_dir(), 0);
    FILE *f = fopen(path, "w");
    CHECK(f != NULL);
    if (f) {
        fprintf(f, "last_dir_escaped=0\nlast_dir=/tmp/a\\nb\n");
        fclose(f);
    }

    /* When loading last_dir */
    char loaded[1024];
    int rc = cwd_load_last_dir(loaded, sizeof(loaded));

    /* Then the escape sequence is kept literal */
    CHECK_INT(rc, 0);
    CHECK_STR(loaded, "/tmp/a\\nb");

    /* Cleanup */
    TEST_SETENV("HOME", old_home);
}

/* test_cwd_win_size_roundtrip: save and load window size from config. */
TEST(test_cwd_win_size_roundtrip) {
    /* Given a temporary HOME to isolate config */
    char tmpdir[1024];
    snprintf(tmpdir, sizeof(tmpdir), "/tmp/yas_test_%d_winsize", getpid());
    TEST_MKDIR(tmpdir);
    char old_home[1024];
    getcwd(old_home, sizeof(old_home));
    TEST_SETENV("HOME", tmpdir);

    /* Given a window size to save */
    int save_rows = 40, save_cols = 120;

    /* When saving it */
    int rc_save = cwd_save_win_size(save_rows, save_cols);

    /* Then it succeeds */
    CHECK_INT(rc_save, 0);

    /* When loading it back */
    int load_rows = 0, load_cols = 0;
    int rc_load = cwd_load_win_size(&load_rows, &load_cols);

    /* Then it loads the same size */
    CHECK_INT(rc_load, 0);
    CHECK_INT(load_rows, save_rows);
    CHECK_INT(load_cols, save_cols);

    /* Cleanup */
    TEST_SETENV("HOME", old_home);
}

/* test_cwd_win_size_load_missing: loading missing config fails gracefully. */
TEST(test_cwd_win_size_load_missing) {
    /* Given a temporary HOME with no config */
    char tmpdir[1024];
    snprintf(tmpdir, sizeof(tmpdir), "/tmp/yas_test_%d_winsize_missing", getpid());
    TEST_MKDIR(tmpdir);
    char old_home[1024];
    getcwd(old_home, sizeof(old_home));
    TEST_SETENV("HOME", tmpdir);

    /* When loading from missing config */
    int rows = 0, cols = 0;
    int rc = cwd_load_win_size(&rows, &cols);

    /* Then it fails gracefully */
    CHECK(rc != 0);

    /* Cleanup */
    TEST_SETENV("HOME", old_home);
}

/* test_cwd_win_size_invalid: saving invalid size fails. */
TEST(test_cwd_win_size_invalid) {
    /* Given a temporary HOME */
    char tmpdir[1024];
    snprintf(tmpdir, sizeof(tmpdir), "/tmp/yas_test_%d_winsize_invalid", getpid());
    TEST_MKDIR(tmpdir);
    char old_home[1024];
    getcwd(old_home, sizeof(old_home));
    TEST_SETENV("HOME", tmpdir);

    /* When saving invalid size (zero/negative) */
    int rc1 = cwd_save_win_size(0, 80);
    int rc2 = cwd_save_win_size(24, 0);
    int rc3 = cwd_save_win_size(-1, -1);

    /* Then it fails */
    CHECK(rc1 != 0);
    CHECK(rc2 != 0);
    CHECK(rc3 != 0);

    /* Cleanup */
    TEST_SETENV("HOME", old_home);
}

/* test_cwd_win_size_rejects_invalid_values: malformed or non-positive sizes
 * are rejected instead of being silently parsed. */
TEST(test_cwd_win_size_rejects_invalid_values) {
    /* Given a temporary HOME with a config containing invalid sizes */
    char tmpdir[1024], path[1200];
    snprintf(tmpdir, sizeof tmpdir, "/tmp/yas_test_%d_winsize_bad", getpid());
    TEST_MKDIR(tmpdir);
    char old_home[1024];
    getcwd(old_home, sizeof old_home);
    TEST_SETENV("HOME", tmpdir);
    CHECK_INT(cwd_ensure_config_dir(), 0);
    snprintf(path, sizeof path, "%s/.config/yas/yas.cfg", tmpdir);

    const char *bad[] = {"0", "-5", "abc", "999999999999"};
    for (int i = 0; i < 4; i++) {
        FILE *f = fopen(path, "w");
        CHECK(f != NULL);
        if (!f) break;
        fprintf(f, "last_rows=%s\nlast_cols=%s\n", bad[i], bad[i]);
        fclose(f);

        int rows = 0, cols = 0;
        int rc = cwd_load_win_size(&rows, &cols);
        CHECK_INT(rc, -1);
    }

    /* Cleanup */
    TEST_SETENV("HOME", old_home);
}

/* test_cwd_win_size_preserves_dir: saving win size preserves last_dir. */
TEST(test_cwd_win_size_preserves_dir) {
    /* Given a temporary HOME with existing config containing last_dir */
    char tmpdir[1024];
    snprintf(tmpdir, sizeof(tmpdir), "/tmp/yas_test_%d_winsize_preserve", getpid());
    TEST_MKDIR(tmpdir);
    char old_home[1024];
    getcwd(old_home, sizeof(old_home));
    TEST_SETENV("HOME", tmpdir);

    /* Pre-populate config with last_dir */
    cwd_save_last_dir("/existing/path");

    /* When saving window size */
    cwd_save_win_size(30, 100);

    /* Then last_dir is preserved */
    char loaded[1024];
    int rc = cwd_load_last_dir(loaded, sizeof(loaded));
    CHECK_INT(rc, 0);
    CHECK_STR(loaded, "/existing/path");

    /* And window size is also saved */
    int rows = 0, cols = 0;
    rc = cwd_load_win_size(&rows, &cols);
    CHECK_INT(rc, 0);
    CHECK_INT(rows, 30);
    CHECK_INT(cols, 100);

    /* Cleanup */
    TEST_SETENV("HOME", old_home);
}

/* main: run all cwd tests. */
int main(void) {
    RUN(test_cwd_save_returns_current);
    RUN(test_cwd_restore_roundtrip);
    RUN(test_cwd_restore_failure);
    RUN(test_cwd_config_roundtrip);
    RUN(test_cwd_save_last_dir_permissions);
    RUN(test_cwd_config_roundtrip_control_chars);
    RUN(test_cwd_config_loads_literal_escapes_without_marker);
    RUN(test_cwd_load_missing_config);
    RUN(test_cwd_save_last_dir_empty);
    RUN(test_cwd_win_size_roundtrip);
    RUN(test_cwd_win_size_load_missing);
    RUN(test_cwd_win_size_invalid);
    RUN(test_cwd_win_size_rejects_invalid_values);
    RUN(test_cwd_win_size_preserves_dir);
    TEST_MAIN();
}
#else
int main(void) { return 0; }
#endif
