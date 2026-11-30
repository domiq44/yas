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

/* A single directory entry (file or directory) with its metadata. */
typedef struct {
  char name[256];
  char path[1024];
  off_t size;
  time_t ctime; /* creation / change time */
  int is_dir;
} Entry;

/* An ordered, sorted list of entries for one directory. */
typedef struct {
  Entry *items;
  int count;
  int dir_count;
} DirList;

/* dirlist_load: load and sort the contents of `path` (aborts on error). */
void dirlist_load(DirList *dl, const char *path);

/* dirlist_free: release the memory held by `dl`. */
void dirlist_free(DirList *dl);

/* dirlist_count: number of entries in `dl`. */
int dirlist_count(const DirList *dl);

/* dirlist_dir_count: number of directories in `dl`. */
int dirlist_dir_count(const DirList *dl);

/* dirlist_get: entry at `index`, or NULL if out of range. */
const Entry *dirlist_get(const DirList *dl, int index);

#endif /* ENTRY_H */