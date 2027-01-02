/*
 * @file    cwd.c
 * @brief   Implementation of the working-directory save/restore helpers.
 * @project yas - ncurses file browser
 * @date    2026-11-30
 */
#include "cwd.h"
#include "platform.h"
#include "util.h"

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static const char *config_dir_name = ".config/yas";
static const char *config_file_name = "yas.cfg";

/* cwd_config_path: build the full path to the config file in buf. */
static int cwd_config_path(char *buf, size_t n) {
    const char *home = util_home_dir();
    if (!home) return -1;
    char tmp[1024];
    int r = yas_path_join(tmp, sizeof(tmp), home, config_dir_name);
    if (r < 0) return -1;
    r = yas_path_join(buf, n, tmp, config_file_name);
    return (r >= 0) ? 0 : -1;
}

/* cwd_ensure_config_dir: create ~/.config/yas if it doesn't exist. */
int cwd_ensure_config_dir(void) {
    char path[1024];
    const char *home = util_home_dir();
    if (!home) return -1;
    int r = yas_path_join(path, sizeof(path), home, config_dir_name);
    if (r < 0) return -1;

    struct stat st;
    if (yas_stat(path, &st) == 0) {
        if (S_ISDIR(st.st_mode)) return 0;
        return -1; /* exists but not a directory */
    }

    /* Create parent directories recursively: .config then yas */
    char *p = path + strlen(home) + 1; /* skip "home" + sep */
    while (*p) {
        if (*p == yas_path_sep()) {
            *p = '\0';
            if (yas_mkdir(path, 0700) != 0 && errno != EEXIST) return -1;
            *p = yas_path_sep();
        }
        p++;
    }
    if (yas_mkdir(path, 0700) != 0 && errno != EEXIST) return -1;
    return 0;
}

/* cwd_save: store the current working directory into buf. */
int cwd_save(char *buf, size_t n) { return getcwd(buf, n) == NULL ? -1 : 0; }

/* cwd_restore: change back to a previously saved working directory. */
int cwd_restore(const char *buf) { return chdir(buf) == 0 ? 0 : -1; }

/* cwd_has_control: true when dir contains a newline or carriage return. */
static int cwd_has_control(const char *dir) { return strchr(dir, '\n') != NULL || strchr(dir, '\r') != NULL; }

/* cwd_escape_dir: encode newlines, carriage returns and backslashes so the
 * value stays on one config line; returns -1 when the escaped value does not
 * fit in buf. */
static int cwd_escape_dir(const char *src, char *buf, size_t n) {
    size_t j = 0;
    for (size_t i = 0; src[i] != '\0'; i++) {
        char c = src[i];
        if (c == '\\' || c == '\n' || c == '\r') {
            if (j + 2 > n) return -1;
            buf[j++] = '\\';
            buf[j++] = (c == '\\') ? '\\' : (c == '\n' ? 'n' : 'r');
        } else {
            if (j + 1 > n) return -1;
            buf[j++] = c;
        }
    }
    if (j + 1 > n) return -1;
    buf[j] = '\0';
    return 0;
}

/* cwd_unescape_dir: decode the escapes written by cwd_escape_dir; unknown
 * escapes are kept literally and the function returns -1 on truncation. */
static int cwd_unescape_dir(const char *src, char *buf, size_t n) {
    size_t j = 0;
    for (size_t i = 0; src[i] != '\0'; i++) {
        if (src[i] == '\\' && src[i + 1] != '\0') {
            char out;
            char c = src[++i];
            if (c == 'n')
                out = '\n';
            else if (c == 'r')
                out = '\r';
            else if (c == '\\')
                out = '\\';
            else {
                if (j + 2 > n) return -1;
                buf[j++] = '\\';
                buf[j++] = c;
                continue;
            }
            if (j + 1 > n) return -1;
            buf[j++] = out;
        } else {
            if (j + 1 > n) return -1;
            buf[j++] = src[i];
        }
    }
    if (j + 1 > n) return -1;
    buf[j] = '\0';
    return 0;
}

/* cwd_restrict_config_perms: make the config file owner-only on POSIX. */
static int cwd_restrict_config_perms(const char *path) {
#ifndef _WIN32
    return chmod(path, 0600) == 0 ? 0 : -1;
#else
    (void)path;
    return 0;
#endif
}

/* cwd_load_last_dir: load last visited directory from config file. */
int cwd_load_last_dir(char *buf, size_t n) {
    char path[1024];
    if (cwd_config_path(path, sizeof(path)) != 0) return -1;

    FILE *f = fopen(path, "r");
    if (!f) return -1;

    char line[1024];
    char value[1024];
    int found = 0;
    int needs_unescape = 0;
    while (fgets(line, sizeof(line), f)) {
        size_t len = strlen(line);
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r'))
            line[--len] = '\0';
        if (strncmp(line, "last_dir=", 9) == 0) {
            snprintf(value, sizeof(value), "%s", line + 9);
            found = 1;
        } else if (strncmp(line, "last_dir_escaped=", 17) == 0) {
            needs_unescape = line[17] == '1';
        }
    }
    fclose(f);
    if (!found || value[0] == '\0') return -1;
    if (needs_unescape) return cwd_unescape_dir(value, buf, n);
    if (n == 0) return -1;
    snprintf(buf, n, "%s", value);
    return 0;
}

/* cwd_save_last_dir: save last visited directory to config file.
 * Preserve all existing lines (e.g. [keys] section) and only update
 * last_dir. */
int cwd_save_last_dir(const char *dir) {
    if (cwd_ensure_config_dir() != 0) return -1;

    char path[1024];
    if (cwd_config_path(path, sizeof(path)) != 0) return -1;

/* Charge toutes les lignes existantes pour les preservver. */
#define MAX_CFG_LINES 128
    char lines[MAX_CFG_LINES][1024];
    int line_count = 0;
    int has_dir = 0;

    FILE *f = fopen(path, "r");
    if (f) {
        char line[1024];
        while (fgets(line, sizeof(line), f) && line_count < MAX_CFG_LINES) {
            size_t len = strlen(line);
            while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r'))
                line[--len] = '\0';
            snprintf(lines[line_count], sizeof lines[line_count], "%s", line);
            if (strncmp(line, "last_dir=", 9) == 0) has_dir = 1;
            line_count++;
        }
        fclose(f);
    }

    char escaped[1024];
    int needs_escape = cwd_has_control(dir);
    if (needs_escape && cwd_escape_dir(dir, escaped, sizeof escaped) != 0) return -1;

    f = fopen(path, "w");
    if (!f) return -1;

    /* Reecrit toutes les lignes, en mettant a jour last_dir. */
    for (int i = 0; i < line_count; i++) {
        if (strncmp(lines[i], "last_dir_escaped=", 17) == 0) continue;
        if (strncmp(lines[i], "last_dir=", 9) == 0) {
            fprintf(f, "last_dir_escaped=%d\n", needs_escape ? 1 : 0);
            fprintf(f, "last_dir=%s\n", needs_escape ? escaped : dir);
        } else {
            fprintf(f, "%s\n", lines[i]);
        }
    }
    /* Ajoute last_dir si absente. */
    if (!has_dir) {
        fprintf(f, "last_dir_escaped=%d\n", needs_escape ? 1 : 0);
        fprintf(f, "last_dir=%s\n", needs_escape ? escaped : dir);
    }

    fclose(f);
    if (cwd_restrict_config_perms(path) != 0) return -1;
    return 0;
#undef MAX_CFG_LINES
}

/* cwd_parse_positive_int: parse a positive decimal int, rejecting
 * overflow, trailing garbage and non-positive values. */
static int cwd_parse_positive_int(const char *s, int *out) {
    char *end = NULL;
    errno = 0;
    long v = strtol(s, &end, 10);
    while (*end == ' ' || *end == '\t' || *end == '\r' || *end == '\n')
        end++;
    if (errno == ERANGE || end == s || v <= 0 || v > INT_MAX || *end != '\0') return -1;
    *out = (int)v;
    return 0;
}

/* cwd_load_win_size: load last window size (rows, cols) from config. */
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
int cwd_load_win_size(int *rows, int *cols) {
    char path[1024];
    if (cwd_config_path(path, sizeof(path)) != 0) return -1;

    FILE *f = fopen(path, "r");
    if (!f) return -1;

    char line[1024];
    int got_rows = 0, got_cols = 0;
    while (fgets(line, sizeof(line), f)) {
        if (strncmp(line, "last_rows=", 10) == 0) {
            int r;
            if (cwd_parse_positive_int(line + 10, &r) == 0) {
                *rows = r;
                got_rows = 1;
            }
        } else if (strncmp(line, "last_cols=", 10) == 0) {
            int c;
            if (cwd_parse_positive_int(line + 10, &c) == 0) {
                *cols = c;
                got_cols = 1;
            }
        }
    }
    fclose(f);
    return (got_rows && got_cols) ? 0 : -1;
}

/* cwd_save_win_size: save window size (rows, cols) to config file.
 * Preserve all existing lines (e.g. [keys] section) and only update
 * last_dir, last_rows, last_cols. */
int cwd_save_win_size(int rows, int cols) {
    if (rows <= 0 || cols <= 0) return -1;
    if (cwd_ensure_config_dir() != 0) return -1;

    char path[1024];
    if (cwd_config_path(path, sizeof(path)) != 0) return -1;

/* Charge toutes les lignes existantes pour les preservver. */
#define MAX_CFG_LINES 128
    char lines[MAX_CFG_LINES][1024];
    int line_count = 0;
    int has_dir = 0, has_rows = 0, has_cols = 0;
    char existing_dir[1024] = "";

    FILE *f = fopen(path, "r");
    if (f) {
        char line[1024];
        while (fgets(line, sizeof(line), f) && line_count < MAX_CFG_LINES) {
            size_t len = strlen(line);
            while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r'))
                line[--len] = '\0';
            snprintf(lines[line_count], sizeof lines[line_count], "%s", line);
            if (strncmp(line, "last_dir=", 9) == 0) {
                strncpy(existing_dir, line + 9, sizeof(existing_dir) - 1);
                existing_dir[sizeof(existing_dir) - 1] = '\0';
                has_dir = 1;
            } else if (strncmp(line, "last_rows=", 10) == 0) {
                has_rows = 1;
            } else if (strncmp(line, "last_cols=", 10) == 0) {
                has_cols = 1;
            }
            line_count++;
        }
        fclose(f);
    }

    f = fopen(path, "w");
    if (!f) return -1;

    /* Reecrit toutes les lignes, en mettant a jour last_dir/rows/cols. */
    for (int i = 0; i < line_count; i++) {
        if (strncmp(lines[i], "last_dir=", 9) == 0) {
            if (*existing_dir) fprintf(f, "last_dir=%s\n", existing_dir);
        } else if (strncmp(lines[i], "last_rows=", 10) == 0) {
            fprintf(f, "last_rows=%d\n", rows);
        } else if (strncmp(lines[i], "last_cols=", 10) == 0) {
            fprintf(f, "last_cols=%d\n", cols);
        } else {
            fprintf(f, "%s\n", lines[i]);
        }
    }
    /* Ajoute les cles manquantes a la fin. */
    if (!has_dir && *existing_dir) fprintf(f, "last_dir=%s\n", existing_dir);
    if (!has_rows) fprintf(f, "last_rows=%d\n", rows);
    if (!has_cols) fprintf(f, "last_cols=%d\n", cols);

    fclose(f);
    if (cwd_restrict_config_perms(path) != 0) return -1;
    return 0;
#undef MAX_CFG_LINES
}
