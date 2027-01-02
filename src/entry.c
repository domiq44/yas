/*
 * @file    entry.c
 * @brief   Implementation of the directory entry model and loading.
 * @project yas - ncurses file browser
 * @date    2026-11-29
 */
#include "entry.h"
#include "platform.h"

#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

/* cmp_dirs_first: directories first, else equal. */
static int cmp_dirs_first(const Entry *a, const Entry *b) {
    if (a->is_dir != b->is_dir) return a->is_dir ? -1 : 1;
    return 0;
}

/* cmp_entry: order directories first, then entries by name (strcoll). */
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
static int cmp_name(const void *a, const void *b) {
    const Entry *ea = a;
    const Entry *eb = b;
    int d = cmp_dirs_first(ea, eb);
    if (d) return d;
    return strcoll(ea->name, eb->name);
}

/* entry_extension: return the part after the last '.', or "" when none
 * (a leading dot such as ".bashrc" counts as no extension). */
static const char *entry_extension(const char *name) {
    const char *dot = strrchr(name, '.');
    if (!dot || dot == name) return "";
    return dot + 1;
}

/* cmp_ext: directories first, then by extension, then by name. */
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
static int cmp_ext(const void *a, const void *b) {
    const Entry *ea = a;
    const Entry *eb = b;
    int d = cmp_dirs_first(ea, eb);
    if (d) return d;
    int c = strcoll(entry_extension(ea->name), entry_extension(eb->name));
    if (c) return c;
    return strcoll(ea->name, eb->name);
}

/* cmp_size: directories first, then by size, then by name. */
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
static int cmp_size(const void *a, const void *b) {
    const Entry *ea = a;
    const Entry *eb = b;
    int d = cmp_dirs_first(ea, eb);
    if (d) return d;
    if (ea->size < eb->size) return -1;
    if (ea->size > eb->size) return 1;
    return strcoll(ea->name, eb->name);
}

/* cmp_date: directories first, then by ctime, then by name. */
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
static int cmp_date(const void *a, const void *b) {
    const Entry *ea = a;
    const Entry *eb = b;
    int d = cmp_dirs_first(ea, eb);
    if (d) return d;
    if (ea->ctime < eb->ctime) return -1;
    if (ea->ctime > eb->ctime) return 1;
    return strcoll(ea->name, eb->name);
}

/* entry_is_root: return 1 when `path` is a filesystem root ("/", a drive
 * root, or a UNC root), so that no ".." entry is prepended. */
static int entry_is_root(const char *path) { return yas_is_root(path); }

/* dirlist_load: read `path`, stat each entry, sort the list.
 * Return 0 on success, -1 if the directory cannot be opened, allocation
 * fails, or an entry name/path does not fit (ENAMETOOLONG). `dl` must be
 * empty on entry; on any error it is left empty and freed by us. */
int dirlist_load(DirList *dl, const char *path) {
    if (!dl || !path) {
        errno = EINVAL;
        return -1;
    }

    dirlist_free(dl);

    DirList next = {0};
    DIR *d = opendir(path);
    if (!d) return -1;

    int cap = 64;
    next.items = calloc(cap, sizeof(Entry));
    if (!next.items) {
        closedir(d);
        errno = ENOMEM;
        return -1;
    }

    const struct dirent *de;
    int rc = 0;
    while ((de = readdir(d)) != NULL) {
        if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0) continue;

        if (next.count == cap) {
            cap *= 2;
            Entry *tmp = realloc(next.items, cap * sizeof(Entry));
            if (!tmp) {
                errno = ENOMEM;
                rc = -1;
                break;
            }
            next.items = tmp;
        }

        Entry *e = &next.items[next.count];
        memset(e, 0, sizeof(*e));
        int n = snprintf(e->name, sizeof(e->name), "%s", de->d_name);
        if (n < 0 || (size_t)n >= sizeof(e->name)) {
            errno = ENAMETOOLONG;
            rc = -1;
            break;
        }
        if (yas_path_join(e->path, sizeof(e->path), path, de->d_name) < 0) {
            errno = ENAMETOOLONG;
            rc = -1;
            break;
        }

        struct stat st;
        if (yas_stat(e->path, &st) == 0) {
            e->size = st.st_size;
            e->ctime = st.st_ctime;
            e->is_dir = S_ISDIR(st.st_mode);
        } else {
            e->size = 0;
            e->ctime = time(NULL);
            e->is_dir = 0;
        }
        if (e->is_dir) next.dir_count++;
        next.count++;
    }
    closedir(d);
    if (rc != 0) {
        dirlist_free(&next);
        return -1;
    }

    /* Add a ".." entry so the parent directory is reachable, unless we
     * are already at the filesystem root. */
    if (!entry_is_root(path)) {
        if (next.count == cap) {
            cap *= 2;
            Entry *tmp = realloc(next.items, cap * sizeof(Entry));
            if (!tmp) {
                errno = ENOMEM;
                dirlist_free(&next);
                return -1;
            }
            next.items = tmp;
        }
        Entry *e = &next.items[next.count];
        memset(e, 0, sizeof(*e));
        int n = snprintf(e->name, sizeof(e->name), "..");
        if (n < 0 || (size_t)n >= sizeof(e->name)) {
            dirlist_free(&next);
            errno = ENAMETOOLONG;
            return -1;
        }
        if (yas_path_join(e->path, sizeof(e->path), path, "..") < 0) {
            dirlist_free(&next);
            errno = ENAMETOOLONG;
            return -1;
        }
        struct stat st;
        if (yas_stat(e->path, &st) == 0) {
            e->size = st.st_size;
            e->ctime = st.st_ctime;
        } else {
            e->ctime = time(NULL);
        }
        e->is_dir = 1;
        next.dir_count++;
        next.count++;
    }

    qsort(next.items, next.count, sizeof(Entry), cmp_name);
    *dl = next;
    return 0;
}

/* dirlist_sort: re-sort `dl` according to `mode` (directories stay first). */
void dirlist_sort(DirList *dl, SortMode mode) {
    if (!dl->items || dl->count == 0) {
        dl->sort_mode = mode;
        return;
    }
    int (*cmp)(const void *, const void *);
    switch (mode) {
    case SORT_EXT:
        cmp = cmp_ext;
        break;
    case SORT_SIZE:
        cmp = cmp_size;
        break;
    case SORT_DATE:
        cmp = cmp_date;
        break;
    default:
        cmp = cmp_name;
        break;
    }
    qsort(dl->items, dl->count, sizeof(Entry), cmp);
    dl->sort_mode = mode;
}

/* dirlist_sort_mode: return the current sort mode of `dl`. */
SortMode dirlist_sort_mode(const DirList *dl) { return dl->sort_mode; }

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
    if (index < 0 || index >= dl->count) return NULL;
    return &dl->items[index];
}
