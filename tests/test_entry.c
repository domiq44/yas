#if !defined(_WIN32)
/*
 * @file    test_entry.c
 * @brief   Unit tests for the directory entry model and loading.
 * @project yas - ncurses file browser
 * @date    2026-11-29
 */
#include "entry.h"
#include "test.h"
#include "realloc_fail.h"

#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static const char *TDIR = "/tmp/yas_test_entry";

/* make_file: create a file with the given content (test helper). */
static void make_file(const char *path, const char *content) {
    FILE *f = fopen(path, "w");
    if (f) {
        fputs(content, f);
        fclose(f);
    }
}

/* make_dir: create a directory and its parents if needed. */
static void make_dir(const char *path) {
    struct stat st;
    if (stat(path, &st) == 0 && S_ISDIR(st.st_mode)) return;
    char tmp[1024];
    snprintf(tmp, sizeof(tmp), "%s", path);
    char *p = tmp;
    while (*p == '/')
        p++;
    while ((p = strchr(p, '/')) != NULL) {
        *p = '\0';
        mkdir(tmp, 0700);
        *p = '/';
        p++;
    }
    mkdir(tmp, 0700);
}

/* remove_dir: recursively remove a directory and all its contents. */
static void remove_dir(const char *path) {
    DIR *d = opendir(path);
    if (!d) return;
    const struct dirent *de;
    while ((de = readdir(d)) != NULL) {
        if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0) continue;
        char child[1024];
        snprintf(child, sizeof(child), "%s/%s", path, de->d_name);
        struct stat st;
        if (stat(child, &st) == 0 && S_ISDIR(st.st_mode))
            remove_dir(child);
        else
            remove(child);
    }
    closedir(d);
    rmdir(path);
}

/* make_deep_dirs: create a chain of directories under a mkdtemp base and
 * return each prefix (deepest last) for cleanup. */
static char **make_deep_dirs(int depth, size_t seg_len, int *out_count) {
    char base[256];
    snprintf(base, sizeof base, "/tmp/yas_test_deep_%d_XXXXXX", getpid());
    char *tmpl = malloc(strlen(base) + 1);
    if (!tmpl) return NULL;
    strcpy(tmpl, base);
    if (!mkdtemp(tmpl)) {
        free(tmpl);
        return NULL;
    }

    char **paths = calloc((size_t)depth + 1, sizeof *paths);
    if (!paths) {
        rmdir(tmpl);
        free(tmpl);
        return NULL;
    }
    paths[0] = tmpl;
    *out_count = 1;

    for (int i = 0; i < depth; i++) {
        size_t plen = strlen(paths[i]);
        char *next = malloc(plen + 1 + seg_len + 1);
        if (!next) goto fail;
        memcpy(next, paths[i], plen);
        next[plen] = '/';
        memset(next + plen + 1, 'd', seg_len);
        next[plen + 1 + seg_len] = '\0';
        if (mkdir(next, 0700) != 0) {
            free(next);
            goto fail;
        }
        paths[*out_count] = next;
        (*out_count)++;
    }
    return paths;

fail:
    for (int i = *out_count - 1; i >= 0; i--) {
        rmdir(paths[i]);
        free(paths[i]);
    }
    free(paths);
    return NULL;
}

/* free_deep_paths: remove the deepest directory first, then its parents. */
static void free_deep_paths(char **paths, int count) {
    for (int i = count - 1; i >= 0; i--) {
        if (paths[i]) rmdir(paths[i]);
        free(paths[i]);
    }
    free(paths);
}

/* given_a_populated_directory: arrange "a.txt", "b.txt" and "sub/". */
static void given_a_populated_directory(void) {
    remove_dir(TDIR);
    make_dir(TDIR);
    char sub[512];
    snprintf(sub, sizeof(sub), "%s/sub", TDIR);
    make_dir(sub);
    char p[512];
    snprintf(p, sizeof p, "%s/a.txt", TDIR);
    make_file(p, "hello");
    snprintf(p, sizeof p, "%s/b.txt", TDIR);
    make_file(p, "xy");
}

/* test_dirlist_counts_and_order: verify counts, ordering and metadata. */
TEST(test_dirlist_counts_and_order) {
    /* Given a populated directory */
    given_a_populated_directory();
    DirList dl = {0};

    /* When loading the directory list */
    dirlist_load(&dl, TDIR);

    /* Then the counts, the ordering and the metadata are correct */
    CHECK_INT(dirlist_count(&dl), 4);     /* .., sub, a.txt, b.txt */
    CHECK_INT(dirlist_dir_count(&dl), 2); /* .. and sub */

    const Entry *e0 = dirlist_get(&dl, 0); /* ".." first (directories) */
    CHECK(e0 != NULL);
    CHECK_INT(e0->is_dir, 1);
    CHECK_STR(e0->name, "..");

    const Entry *e1 = dirlist_get(&dl, 1);
    CHECK_STR(e1->name, "sub");

    const Entry *e2 = dirlist_get(&dl, 2); /* files sorted a..z */
    CHECK_STR(e2->name, "a.txt");
    CHECK_INT(e2->size, 5);

    const Entry *e3 = dirlist_get(&dl, 3);
    CHECK_STR(e3->name, "b.txt");
    CHECK_INT(e3->size, 2);

    dirlist_free(&dl);
}

/* test_parent_entry_is_dir: the ".." entry is a reachable directory. */
TEST(test_parent_entry_is_dir) {
    /* Given a populated directory */
    given_a_populated_directory();
    DirList dl = {0};

    /* When loading the directory list */
    dirlist_load(&dl, TDIR);

    /* Then the first entry is ".." and is a directory */
    const Entry *e0 = dirlist_get(&dl, 0);
    CHECK(e0 != NULL);
    CHECK_STR(e0->name, "..");
    CHECK_INT(e0->is_dir, 1);

    dirlist_free(&dl);
}

/* test_dirlist_get_out_of_range: verify NULL for invalid indexes. */
TEST(test_dirlist_get_out_of_range) {
    /* Given a populated directory */
    given_a_populated_directory();
    DirList dl = {0};
    dirlist_load(&dl, TDIR);

    /* When requesting an out-of-range index */
    const Entry *neg = dirlist_get(&dl, -1);
    const Entry *big = dirlist_get(&dl, 999);

    /* Then NULL is returned */
    CHECK(neg == NULL);
    CHECK(big == NULL);

    dirlist_free(&dl);
}

#if !defined(_WIN32)
/* test_dirlist_broken_symlink: stat follows symlinks; a broken symlink is a
 * non-directory entry with size 0. */
TEST(test_dirlist_broken_symlink) {
    /* Given a directory containing a broken symlink */
    remove_dir(TDIR);
    make_dir(TDIR);
    char link[512], target[512];
    snprintf(target, sizeof target, "%s/nowhere", TDIR);
    snprintf(link, sizeof link, "%s/broken", TDIR);
    CHECK_INT(symlink(target, link), 0);

    DirList dl = {0};

    /* When loading the directory list */
    dirlist_load(&dl, TDIR);

    /* Then the broken symlink is listed as a non-directory entry */
    const Entry *e = NULL;
    for (int i = 0; i < dirlist_count(&dl); i++) {
        const Entry *c = dirlist_get(&dl, i);
        if (strcmp(c->name, "broken") == 0) {
            e = c;
            break;
        }
    }
    CHECK(e != NULL);
    if (e == NULL) return;
    CHECK_INT(e->is_dir, 0);
    /* stat fails for the missing target, so the entry has size 0 */
    CHECK_INT(e->size, 0);

    dirlist_free(&dl);
}

/* test_dirlist_follow_symlink_directory: stat follows symlinks; a link to a
 * directory is listed as a directory. */
TEST(test_dirlist_follow_symlink_directory) {
    /* Given a directory with a target directory and a symlink to it */
    remove_dir(TDIR);
    make_dir(TDIR);
    char target[512], link[512];
    snprintf(target, sizeof target, "%s/target", TDIR);
    snprintf(link, sizeof link, "%s/link", TDIR);
    CHECK_INT(mkdir(target, 0700), 0);
    CHECK_INT(symlink(target, link), 0);

    DirList dl = {0};

    /* When loading the directory list */
    dirlist_load(&dl, TDIR);

    /* Then the symlink is listed as a directory with the target metadata */
    const Entry *e = NULL;
    for (int i = 0; i < dirlist_count(&dl); i++) {
        const Entry *c = dirlist_get(&dl, i);
        if (strcmp(c->name, "link") == 0) {
            e = c;
            break;
        }
    }
    CHECK(e != NULL);
    if (e == NULL) {
        dirlist_free(&dl);
        return;
    }
    CHECK_INT(e->is_dir, 1);
    struct stat st;
    CHECK_INT(stat(target, &st), 0);
    CHECK_INT(e->size, (int)st.st_size);

    dirlist_free(&dl);
}
#endif

/* given_n_files: replace TDIR with a directory holding n regular files. */
static void given_n_files(int n) {
    remove_dir(TDIR);
    make_dir(TDIR);
    for (int i = 0; i < n; i++) {
        char p[512];
        snprintf(p, sizeof p, "%s/f%02d", TDIR, i);
        FILE *f = fopen(p, "w");
        if (f) fclose(f);
    }
}

/* test_dirlist_load_replaces_existing: a second load releases the old list. */
TEST(test_dirlist_load_replaces_existing) {
    /* Given a populated directory already loaded */
    given_a_populated_directory();
    DirList dl = {0};
    dirlist_load(&dl, TDIR);
    CHECK_INT(dirlist_count(&dl), 4);

    char other[512], zpath[600];
    snprintf(other, sizeof other, "%s/other", TDIR);
    snprintf(zpath, sizeof zpath, "%s/z.txt", other);
    make_dir(other);
    make_file(zpath, "x");

    /* When loading the other directory into the same list */
    int rc = dirlist_load(&dl, other);

    /* Then the old entries are released and the new list is used */
    CHECK_INT(rc, 0);
    CHECK_INT(dirlist_count(&dl), 2);
    CHECK_STR(dirlist_get(&dl, 1)->name, "z.txt");

    dirlist_free(&dl);
}

/* test_dirlist_load_failure_clears_existing: failure releases the old list. */
TEST(test_dirlist_load_failure_clears_existing) {
    /* Given a populated directory already loaded */
    given_a_populated_directory();
    DirList dl = {0};
    dirlist_load(&dl, TDIR);
    CHECK_INT(dirlist_count(&dl), 4);

    /* When loading a missing path into the same list */
    char missing[512];
    snprintf(missing, sizeof missing, "%s/no_such_directory", TDIR);
    int rc = dirlist_load(&dl, missing);

    /* Then it fails and the list is empty */
    CHECK_INT(rc, -1);
    CHECK_INT(dirlist_count(&dl), 0);
    CHECK(dirlist_get(&dl, 0) == NULL);

    dirlist_free(&dl);
}

#if !defined(_WIN32) && defined(YAS_REALLOC_WRAP_TEST)
/* test_dirlist_load_realloc_failure_mid: a realloc failure mid-list leaves
 * dl empty and releases the partial list. */
TEST(test_dirlist_load_realloc_failure_mid) {
    /* Given a directory with 70 entries, beyond the initial capacity */
    given_n_files(70);
    DirList dl = {0};

    /* When the first realloc during the load fails */
    realloc_fail_enable(1);
    int rc = dirlist_load(&dl, TDIR);
    realloc_fail_disable();

    /* Then the load fails and the list is empty */
    CHECK_INT(rc, -1);
    CHECK_INT(dirlist_count(&dl), 0);
    CHECK(dirlist_get(&dl, 0) == NULL);
    dirlist_free(&dl);
}

/* test_dirlist_load_realloc_failure_tail: the realloc adding ".." failing
 * leaves dl empty and releases the partial list. */
TEST(test_dirlist_load_realloc_failure_tail) {
    /* Given a directory with exactly the initial capacity of entries */
    given_n_files(64);
    DirList dl = {0};

    /* When the realloc that adds ".." fails */
    realloc_fail_enable(1);
    int rc = dirlist_load(&dl, TDIR);
    realloc_fail_disable();

    /* Then the load fails and the list is empty */
    CHECK_INT(rc, -1);
    CHECK_INT(dirlist_count(&dl), 0);
    CHECK(dirlist_get(&dl, 0) == NULL);
    dirlist_free(&dl);
}

/* test_realloc: opaque realloc helper so the failure path stays explicit
 * without tripping the compiler's use-after-free heuristic. */
__attribute__((noinline)) static void *test_realloc(void *ptr, size_t size) { return realloc(ptr, size); }

/* test_realloc_fail_disable_restores_allocation: arming then disabling the
 * wrapper restores normal realloc behaviour. */
TEST(test_realloc_fail_disable_restores_allocation) {
    /* Given a live block and the wrapper armed to fail the next realloc */
    void *p = malloc(16);
    void *original = p;
    CHECK(p != NULL);
    if (!p) return;

    realloc_fail_enable(1);
    void *failed = test_realloc(p, 32);

    /* Then the armed realloc fails and the original block remains valid */
    CHECK_INT(failed, NULL);
    realloc_fail_disable();

    /* When reallocating the original block after disabling */
    void *ok = test_realloc(original, 32);

    /* Then it succeeds and the block can be freed */
    CHECK(ok != NULL);
    if (ok) free(ok);
}
#endif

/* test_dirlist_load_path_too_long: a joined path exceeding Entry.path fails
 * with ENAMETOOLONG and leaves the list empty. */
TEST(test_dirlist_load_path_too_long) {
    /* Given a deep directory whose joined path exceeds Entry.path (1024) */
    int count = 0;
    char **paths = make_deep_dirs(24, 50, &count);
    CHECK(paths != NULL);
    if (!paths) return;

    char file[2048];
    snprintf(file, sizeof file, "%s/f", paths[count - 1]);
    FILE *fp = fopen(file, "w");
    CHECK(fp != NULL);
    if (fp) fclose(fp);

    DirList dl = {0};
    errno = 0;

    /* When loading the deepest directory */
    int rc = dirlist_load(&dl, paths[count - 1]);

    /* Then it fails with ENAMETOOLONG and leaves the list empty */
    CHECK_INT(rc, -1);
    CHECK_INT(errno, ENAMETOOLONG);
    CHECK_INT(dirlist_count(&dl), 0);
    CHECK(dirlist_get(&dl, 0) == NULL);

    remove(file);
    free_deep_paths(paths, count);
}

/* test_dirlist_load_name_max: a 255-char filename is stored untruncated.
 * POSIX NAME_MAX is 255 and Entry.name has room for the terminator. */
TEST(test_dirlist_load_name_max) {
    /* Given an empty directory containing a file whose name is the POSIX maximum */
    remove_dir(TDIR);
    make_dir(TDIR);
    char name[256];
    memset(name, 'x', sizeof name - 1);
    name[255] = '\0';

    char path[1024];
    snprintf(path, sizeof path, "%s/%s", TDIR, name);
    make_file(path, "x");

    DirList dl = {0};

    /* When loading the directory */
    int rc = dirlist_load(&dl, TDIR);
    CHECK_INT(rc, 0);

    /* Then the entry keeps the full 255-char name and path */
    const Entry *e = NULL;
    for (int i = 0; i < dirlist_count(&dl); i++) {
        const Entry *c = dirlist_get(&dl, i);
        if (c && strcmp(c->name, name) == 0) {
            e = c;
            break;
        }
    }
    CHECK(e != NULL);
    if (e) {
        CHECK_INT((int)strlen(e->name), 255);
        CHECK_STR(e->path, path);
    }

    dirlist_free(&dl);
    remove(path);
}

/* test_dirlist_load_missing_path: a missing path returns -1 and leaves the list empty. */
TEST(test_dirlist_load_missing_path) {
    /* Given a directory path that does not exist */
    char missing[512];
    snprintf(missing, sizeof missing, "%s/no_such_directory", TDIR);
    DirList dl = {0};

    /* When loading the missing path */
    int rc = dirlist_load(&dl, missing);

    /* Then the load fails and the list stays empty */
    CHECK_INT(rc, -1);
    CHECK_INT(dirlist_count(&dl), 0);
    CHECK(dirlist_get(&dl, 0) == NULL);

    dirlist_free(&dl);
}

/* test_dirlist_load_success: a valid directory returns 0 and is populated. */
TEST(test_dirlist_load_success) {
    /* Given a populated directory */
    given_a_populated_directory();
    DirList dl = {0};

    /* When loading the directory list */
    int rc = dirlist_load(&dl, TDIR);

    /* Then the load succeeds and lists the expected entries */
    CHECK_INT(rc, 0);
    CHECK_INT(dirlist_count(&dl), 4);

    dirlist_free(&dl);
}

/* test_dirlist_grows_beyond_initial_cap: many entries force a realloc. */
TEST(test_dirlist_grows_beyond_initial_cap) {
    /* Given a directory with 70 files (more than the initial capacity) */
    remove_dir(TDIR);
    make_dir(TDIR);
    for (int i = 0; i < 70; i++) {
        char p[512];
        snprintf(p, sizeof p, "%s/f%02d", TDIR, i);
        FILE *f = fopen(p, "w");
        if (f) fclose(f);
    }

    DirList dl = {0};

    /* When loading the directory list */
    dirlist_load(&dl, TDIR);

    /* Then all 70 files plus ".." are present */
    CHECK_INT(dirlist_count(&dl), 71);
    CHECK_INT(dirlist_dir_count(&dl), 1);

    dirlist_free(&dl);
}

/* test_dirlist_sort_default: default sort is by name. */
TEST(test_dirlist_sort_default) {
    /* Given a populated directory */
    given_a_populated_directory();
    DirList dl = {0};

    /* When loading the directory list */
    dirlist_load(&dl, TDIR);

    /* Then the default sort mode is SORT_NAME */
    CHECK_INT(dirlist_sort_mode(&dl), SORT_NAME);

    dirlist_free(&dl);
}

/* test_dirlist_sort_by_ext: sort by extension. */
TEST(test_dirlist_sort_by_ext) {
    /* Given a directory with files of various extensions */
    remove_dir(TDIR);
    make_dir(TDIR);
    char p[512];
    snprintf(p, sizeof p, "%s/a.txt", TDIR);
    make_file(p, "x");
    snprintf(p, sizeof p, "%s/b.c", TDIR);
    make_file(p, "x");
    snprintf(p, sizeof p, "%s/c.h", TDIR);
    make_file(p, "x");
    snprintf(p, sizeof p, "%s/d", TDIR);
    make_file(p, "x");

    DirList dl = {0};

    /* When sorting by extension */
    dirlist_load(&dl, TDIR);
    dirlist_sort(&dl, SORT_EXT);

    /* Then ".." is first, then no-extension, then .c, .h, .txt */
    CHECK_INT(dirlist_count(&dl), 5);
    CHECK_STR(dirlist_get(&dl, 0)->name, "..");
    CHECK_STR(dirlist_get(&dl, 1)->name, "d");
    CHECK_STR(dirlist_get(&dl, 2)->name, "b.c");
    CHECK_STR(dirlist_get(&dl, 3)->name, "c.h");
    CHECK_STR(dirlist_get(&dl, 4)->name, "a.txt");
    CHECK_INT(dirlist_sort_mode(&dl), SORT_EXT);

    dirlist_free(&dl);
}

/* test_dirlist_sort_by_size: sort by file size. */
TEST(test_dirlist_sort_by_size) {
    /* Given a directory with files of various sizes */
    remove_dir(TDIR);
    make_dir(TDIR);
    char p[512];
    snprintf(p, sizeof p, "%s/big", TDIR);
    make_file(p, "1234567890");
    snprintf(p, sizeof p, "%s/mid", TDIR);
    make_file(p, "12345");
    snprintf(p, sizeof p, "%s/small", TDIR);
    make_file(p, "1");

    DirList dl = {0};

    /* When sorting by size */
    dirlist_load(&dl, TDIR);
    dirlist_sort(&dl, SORT_SIZE);

    /* Then ".." first, then smallest to largest */
    CHECK_INT(dirlist_count(&dl), 4);
    CHECK_STR(dirlist_get(&dl, 0)->name, "..");
    CHECK_STR(dirlist_get(&dl, 1)->name, "small");
    CHECK_STR(dirlist_get(&dl, 2)->name, "mid");
    CHECK_STR(dirlist_get(&dl, 3)->name, "big");
    CHECK_INT(dirlist_sort_mode(&dl), SORT_SIZE);

    dirlist_free(&dl);
}

/* test_dirlist_sort_by_date: sort by change time using explicit ctimes. */
TEST(test_dirlist_sort_by_date) {
    /* Given three entries with known change times, the first being a directory */
    DirList dl = {0};
    dl.items = calloc(3, sizeof(Entry));
    CHECK(dl.items != NULL);
    if (!dl.items) return;

    Entry *e0 = &dl.items[0];
    snprintf(e0->name, sizeof e0->name, "..");
    snprintf(e0->path, sizeof e0->path, "/tmp/..");
    e0->ctime = 3000;
    e0->is_dir = 1;

    Entry *e1 = &dl.items[1];
    snprintf(e1->name, sizeof e1->name, "older");
    snprintf(e1->path, sizeof e1->path, "/tmp/older");
    e1->ctime = 1000;
    e1->is_dir = 0;

    Entry *e2 = &dl.items[2];
    snprintf(e2->name, sizeof e2->name, "newer");
    snprintf(e2->path, sizeof e2->path, "/tmp/newer");
    e2->ctime = 2000;
    e2->is_dir = 0;
    dl.count = 3;
    dl.dir_count = 1;

    /* When sorting by date */
    dirlist_sort(&dl, SORT_DATE);

    /* Then the directory comes first, then older before newer */
    CHECK_INT(dl.count, 3);
    CHECK_STR(e0->name, "..");
    CHECK_STR(e1->name, "older");
    CHECK_STR(e2->name, "newer");
    CHECK_INT(dl.sort_mode, SORT_DATE);

    dirlist_free(&dl);
}

/* test_dirlist_load_null_args: NULL arguments yield -1 and EINVAL. */
TEST(test_dirlist_load_null_args) {
    /* Given NULL arguments */
    /* When loading with NULL dl */
    int rc = dirlist_load(NULL, TDIR);

    /* Then it fails with EINVAL */
    CHECK_INT(rc, -1);
    CHECK_INT(errno, EINVAL);

    /* When loading with NULL path */
    DirList dl = {0};
    rc = dirlist_load(&dl, NULL);

    /* Then it fails with EINVAL and the list stays empty */
    CHECK_INT(rc, -1);
    CHECK_INT(errno, EINVAL);
    CHECK_INT(dirlist_count(&dl), 0);
    dirlist_free(&dl);
}

/* test_dirlist_sort_empty_list: sorting an empty list is a no-op. */
TEST(test_dirlist_sort_empty_list) {
    /* Given an empty list */
    DirList dl = {0};

    /* When sorting it */
    dirlist_sort(&dl, SORT_EXT);

    /* Then it stays empty with the new sort mode */
    CHECK_INT(dirlist_count(&dl), 0);
    CHECK_INT(dirlist_sort_mode(&dl), SORT_EXT);
    dirlist_free(&dl);
}

/* main: run all entry tests. */
int main(void) {
    RUN(test_dirlist_counts_and_order);
    RUN(test_parent_entry_is_dir);
    RUN(test_dirlist_get_out_of_range);
    RUN(test_dirlist_load_missing_path);
    RUN(test_dirlist_load_path_too_long);
    RUN(test_dirlist_load_null_args);
    RUN(test_dirlist_load_success);
    RUN(test_dirlist_load_replaces_existing);
    RUN(test_dirlist_load_failure_clears_existing);
#if !defined(_WIN32) && defined(YAS_REALLOC_WRAP_TEST)
    RUN(test_dirlist_load_realloc_failure_mid);
    RUN(test_dirlist_load_realloc_failure_tail);
    RUN(test_realloc_fail_disable_restores_allocation);
#endif
#if !defined(_WIN32)
    RUN(test_dirlist_broken_symlink);
    RUN(test_dirlist_follow_symlink_directory);
    RUN(test_dirlist_load_name_max);
#endif
    RUN(test_dirlist_grows_beyond_initial_cap);
    RUN(test_dirlist_sort_default);
    RUN(test_dirlist_sort_by_ext);
    RUN(test_dirlist_sort_by_size);
    RUN(test_dirlist_sort_by_date);
    RUN(test_dirlist_sort_empty_list);
    TEST_MAIN();
}
#else
int main(void) { return 0; }
#endif
