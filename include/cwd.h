/*
 * @file    cwd.h
 * @brief   Save and restore the process working directory.
 * @project yas - ncurses file browser
 * @date    2026-11-30
 */
#ifndef CWD_H
#define CWD_H

#include <stddef.h>

/* cwd_save: write the current working directory into buf; 0 on success. */
int cwd_save(char *buf, size_t n);

/* cwd_restore: chdir back to a previously saved directory; 0 on success. */
int cwd_restore(const char *buf);

/* cwd_load_last_dir: load last visited directory from config file.
 * Returns 0 on success (dir copied to buf), -1 if not found or error. */
int cwd_load_last_dir(char *buf, size_t n);

/* cwd_save_last_dir: save last visited directory to config file.
 * Returns 0 on success, -1 on error. */
int cwd_save_last_dir(const char *dir);

/* cwd_load_win_size: load last window size (rows, cols) from config.
 * Returns 0 on success (values set), -1 if not found or error. */
int cwd_load_win_size(int *rows, int *cols);

/* cwd_save_win_size: save window size (rows, cols) to config file.
 * Returns 0 on success, -1 on error. */
int cwd_save_win_size(int rows, int cols);

/* cwd_ensure_config_dir: create ~/.config/yas if it doesn't exist.
 * Returns 0 on success, -1 on error. */
int cwd_ensure_config_dir(void);

#endif /* CWD_H */
