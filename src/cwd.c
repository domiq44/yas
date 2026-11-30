/*
 * @file    cwd.c
 * @brief   Implementation of the working-directory save/restore helpers.
 * @project yas - ncurses file browser
 * @date    2026-11-30
 */
#include "cwd.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static const char *config_dir_name = ".config/yas";
static const char *config_file_name = "yas.cfg";

/* cwd_config_path: build the full path to the config file in buf. */
static int cwd_config_path(char *buf, size_t n)
{
    const char *home = getenv("HOME");
    if (!home || !*home)
        return -1;
    int r = snprintf(buf, n, "%s/%s/%s", home, config_dir_name, config_file_name);
    return (r >= 0 && (size_t)r < n) ? 0 : -1;
}

/* cwd_ensure_config_dir: create ~/.config/yas if it doesn't exist. */
int cwd_ensure_config_dir(void)
{
    char path[1024];
    const char *home = getenv("HOME");
    if (!home || !*home)
        return -1;
    int r = snprintf(path, sizeof(path), "%s/%s", home, config_dir_name);
    if (r < 0 || (size_t)r >= sizeof(path))
        return -1;

    struct stat st;
    if (stat(path, &st) == 0) {
        if (S_ISDIR(st.st_mode))
            return 0;
        return -1; /* exists but not a directory */
    }

    /* Create parent directories recursively: .config then yas */
    char *p = path + strlen(home) + 1; /* skip "home/" */
    while (*p) {
        if (*p == '/') {
            *p = '\0';
            if (mkdir(path, 0700) != 0 && errno != EEXIST)
                return -1;
            *p = '/';
        }
        p++;
    }
    if (mkdir(path, 0700) != 0 && errno != EEXIST)
        return -1;
    return 0;
}

/* cwd_save: store the current working directory into buf. */
int cwd_save(char *buf, size_t n) { return getcwd(buf, n) == NULL ? -1 : 0; }

/* cwd_restore: change back to a previously saved working directory. */
int cwd_restore(const char *buf) { return chdir(buf) == 0 ? 0 : -1; }

/* cwd_load_last_dir: load last visited directory from config file. */
int cwd_load_last_dir(char *buf, size_t n)
{
    char path[1024];
    if (cwd_config_path(path, sizeof(path)) != 0)
        return -1;

    FILE *f = fopen(path, "r");
    if (!f)
        return -1;

    char line[1024];
    int found = 0;
    while (fgets(line, sizeof(line), f)) {
        if (strncmp(line, "last_dir=", 9) == 0) {
            char *val = line + 9;
            val[strcspn(val, "\n")] = '\0';
            if (*val) {
                strncpy(buf, val, n - 1);
                buf[n - 1] = '\0';
                found = 1;
            }
            break;
        }
    }
    fclose(f);
    return found ? 0 : -1;
}

/* cwd_save_last_dir: save last visited directory to config file.
 * Preserve all existing lines (e.g. [keys] section) and only update
 * last_dir. */
int cwd_save_last_dir(const char *dir)
{
    if (cwd_ensure_config_dir() != 0)
        return -1;

    char path[1024];
    if (cwd_config_path(path, sizeof(path)) != 0)
        return -1;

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
            strcpy(lines[line_count], line);
            if (strncmp(line, "last_dir=", 9) == 0)
                has_dir = 1;
            line_count++;
        }
        fclose(f);
    }

    f = fopen(path, "w");
    if (!f)
        return -1;

    /* Reecrit toutes les lignes, en mettant a jour last_dir. */
    for (int i = 0; i < line_count; i++) {
        if (strncmp(lines[i], "last_dir=", 9) == 0) {
            fprintf(f, "last_dir=%s\n", dir);
        } else {
            fprintf(f, "%s\n", lines[i]);
        }
    }
    /* Ajoute last_dir si absente. */
    if (!has_dir)
        fprintf(f, "last_dir=%s\n", dir);

    fclose(f);
    return 0;
    #undef MAX_CFG_LINES
}

/* cwd_load_win_size: load last window size (rows, cols) from config. */
int cwd_load_win_size(int *rows, int *cols)
{
    char path[1024];
    if (cwd_config_path(path, sizeof(path)) != 0)
        return -1;

    FILE *f = fopen(path, "r");
    if (!f)
        return -1;

    char line[1024];
    int got_rows = 0, got_cols = 0;
    while (fgets(line, sizeof(line), f)) {
        if (strncmp(line, "last_rows=", 10) == 0) {
            int r = atoi(line + 10);
            if (r > 0) {
                *rows = r;
                got_rows = 1;
            }
        } else if (strncmp(line, "last_cols=", 10) == 0) {
            int c = atoi(line + 10);
            if (c > 0) {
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
int cwd_save_win_size(int rows, int cols)
{
    if (rows <= 0 || cols <= 0)
        return -1;
    if (cwd_ensure_config_dir() != 0)
        return -1;

    char path[1024];
    if (cwd_config_path(path, sizeof(path)) != 0)
        return -1;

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
            strcpy(lines[line_count], line);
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
    if (!f)
        return -1;

    /* Reecrit toutes les lignes, en mettant a jour last_dir/rows/cols. */
    for (int i = 0; i < line_count; i++) {
        if (strncmp(lines[i], "last_dir=", 9) == 0) {
            if (*existing_dir)
                fprintf(f, "last_dir=%s\n", existing_dir);
        } else if (strncmp(lines[i], "last_rows=", 10) == 0) {
            fprintf(f, "last_rows=%d\n", rows);
        } else if (strncmp(lines[i], "last_cols=", 10) == 0) {
            fprintf(f, "last_cols=%d\n", cols);
        } else {
            fprintf(f, "%s\n", lines[i]);
        }
    }
    /* Ajoute les cles manquantes a la fin. */
    if (!has_dir && *existing_dir)
        fprintf(f, "last_dir=%s\n", existing_dir);
    if (!has_rows)
        fprintf(f, "last_rows=%d\n", rows);
    if (!has_cols)
        fprintf(f, "last_cols=%d\n", cols);

    fclose(f);
    return 0;
    #undef MAX_CFG_LINES
}