/*
 * @file    entry.c
 * @brief   Implementation of the directory entry model and loading.
 * @project yas - ncurses file browser
 * @date    2026-11-29
 */
#include "entry.h"

#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

/* cmp_entry: order directories first, then entries by name (strcoll). */
static int cmp_entry(const void *a, const void *b) {
  const Entry *ea = a;
  const Entry *eb = b;
  if (ea->is_dir != eb->is_dir)
    return ea->is_dir ? -1 : 1; /* directories first */
  return strcoll(ea->name, eb->name);
}

/* dirlist_load: read `path`, stat each entry, sort the list (aborts on error).
 */
void dirlist_load(DirList *dl, const char *path) {
  dl->items = NULL;
  dl->count = 0;
  dl->dir_count = 0;

  DIR *d = opendir(path);
  if (!d) {
    fprintf(stderr, "yas: cannot open '%s': %s\n", path, strerror(errno));
    exit(EXIT_FAILURE);
  }

  int cap = 64;
  dl->items = calloc(cap, sizeof(Entry));
  if (!dl->items) {
    perror("calloc");
    closedir(d);
    exit(EXIT_FAILURE);
  }

  struct dirent *de;
  while ((de = readdir(d)) != NULL) {
    if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0)
      continue;

    if (dl->count == cap) {
      cap *= 2;
      Entry *tmp = realloc(dl->items, cap * sizeof(Entry));
      if (!tmp) {
        perror("realloc");
        closedir(d);
        exit(EXIT_FAILURE);
      }
      dl->items = tmp;
    }

    Entry *e = &dl->items[dl->count];
    memset(e, 0, sizeof(*e));
    snprintf(e->name, sizeof(e->name), "%s", de->d_name);
    snprintf(e->path, sizeof(e->path), "%s/%s", path, de->d_name);

    struct stat st;
    if (stat(e->path, &st) == 0) {
      e->size = st.st_size;
      e->ctime = st.st_ctime;
      e->is_dir = S_ISDIR(st.st_mode);
    } else {
      e->size = 0;
      e->ctime = time(NULL);
      e->is_dir = 0;
    }
    if (e->is_dir)
      dl->dir_count++;
    dl->count++;
  }
  closedir(d);

  /* Add a ".." entry so the parent directory is reachable, unless we
   * are already at the filesystem root. */
  if (strcmp(path, "/") != 0) {
    if (dl->count == cap) {
      cap *= 2;
      Entry *tmp = realloc(dl->items, cap * sizeof(Entry));
      if (!tmp) {
        perror("realloc");
        exit(EXIT_FAILURE);
      }
      dl->items = tmp;
    }
    Entry *e = &dl->items[dl->count];
    memset(e, 0, sizeof(*e));
    snprintf(e->name, sizeof(e->name), "..");
    snprintf(e->path, sizeof(e->path), "%s/..", path);
    struct stat st;
    if (stat(e->path, &st) == 0) {
      e->size = st.st_size;
      e->ctime = st.st_ctime;
    } else {
      e->ctime = time(NULL);
    }
    e->is_dir = 1;
    dl->dir_count++;
    dl->count++;
  }

  qsort(dl->items, dl->count, sizeof(Entry), cmp_entry);
}

/* dirlist_free: free the entries array and reset the list. */
void dirlist_free(DirList *dl) {
  free(dl->items);
  dl->items = NULL;
  dl->count = 0;
  dl->dir_count = 0;
}

/* dirlist_count: return the number of entries. */
int dirlist_count(const DirList *dl) { return dl->count; }

/* dirlist_dir_count: return the number of directories. */
int dirlist_dir_count(const DirList *dl) { return dl->dir_count; }

/* dirlist_get: return the entry at `index`, or NULL if out of range. */
const Entry *dirlist_get(const DirList *dl, int index) {
  if (index < 0 || index >= dl->count)
    return NULL;
  return &dl->items[index];
}