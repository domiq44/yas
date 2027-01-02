/*
 * @file    entry.h
 * @brief   Directory entry model and directory loading.
 * @project yas - ncurses file browser
 * @date    2026-11-29
 */
#ifndef ENTRY_H
#define ENTRY_H

#include <stddef.h>
#include <sys/types.h>
#include <time.h>

/* Sorting modes for a directory list. n (default) is by name. */
typedef enum { SORT_NAME = 0, SORT_EXT, SORT_SIZE, SORT_DATE } SortMode;

/* A single directory entry (file or directory) with its metadata.
 * Buffers are fixed-size; dirlist_load returns ENAMETOOLONG when an
 * entry's name or full path does not fit. */
typedef struct {
    char name[256];
    char path[1024];
    off_t size;
    time_t ctime; /* inode change time (st_ctime, not creation time) */
    int is_dir;
} Entry;

/* An ordered, sorted list of entries for one directory. */
typedef struct {
    Entry *items;
    int count;
    int dir_count;
    SortMode sort_mode;
} DirList;

/* dirlist_load: load and sort the contents of `path`.
 * Return 0 on success, -1 if the directory cannot be opened, allocation
 * fails, or an entry name/path does not fit (ENAMETOOLONG); `dl` must be
 * empty on entry (previous contents are freed), and is left empty on error. */
int dirlist_load(DirList *dl, const char *path);

/* dirlist_free: release the memory held by `dl`. */
void dirlist_free(DirList *dl);

/* dirlist_count: number of entries in `dl`. */
int dirlist_count(const DirList *dl);

/* dirlist_dir_count: number of directories in `dl`. */
int dirlist_dir_count(const DirList *dl);

/* dirlist_get: entry at `index`, or NULL if out of range. */
const Entry *dirlist_get(const DirList *dl, int index);

/* dirlist_sort: re-sort `dl` according to `mode` (directories stay first). */
void dirlist_sort(DirList *dl, SortMode mode);

/* dirlist_sort_mode: current sort mode of `dl`. */
SortMode dirlist_sort_mode(const DirList *dl);

#endif /* ENTRY_H */
