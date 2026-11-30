/*
 * @file    test_entry.c
 * @brief   Unit tests for the directory entry model and loading.
 * @project yas - ncurses file browser
 * @date    2026-11-29
 */
#include "entry.h"
#include "test.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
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

/* given_a_populated_directory: arrange "a.txt", "b.txt" and "sub/". */
static void given_a_populated_directory(void) {
  char cmd[512];
  snprintf(cmd, sizeof cmd, "rm -rf %s && mkdir -p %s/sub", TDIR, TDIR);
  if (system(cmd) != 0) {
    g_test_fail++;
    return;
  }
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
  DirList dl;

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
  DirList dl;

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
  DirList dl;
  dirlist_load(&dl, TDIR);

  /* When requesting an out-of-range index */
  const Entry *neg = dirlist_get(&dl, -1);
  const Entry *big = dirlist_get(&dl, 999);

  /* Then NULL is returned */
  CHECK(neg == NULL);
  CHECK(big == NULL);

  dirlist_free(&dl);
}

/* test_dirlist_stat_failure: a broken symlink yields a zeroed entry. */
TEST(test_dirlist_stat_failure) {
  /* Given a directory containing a broken symlink */
  char cmd[512];
  snprintf(cmd, sizeof cmd, "rm -rf %s && mkdir -p %s", TDIR, TDIR);
  CHECK_INT(system(cmd), 0);
  char link[512], target[512];
  snprintf(target, sizeof target, "%s/nowhere", TDIR);
  snprintf(link, sizeof link, "%s/broken", TDIR);
  CHECK_INT(symlink(target, link), 0);

  DirList dl;

  /* When loading the directory list */
  dirlist_load(&dl, TDIR);

  /* Then the broken symlink is a non-directory of size 0 */
  const Entry *e = NULL;
  for (int i = 0; i < dirlist_count(&dl); i++) {
    const Entry *c = dirlist_get(&dl, i);
    if (strcmp(c->name, "broken") == 0) {
      e = c;
      break;
    }
  }
  CHECK(e != NULL);
  CHECK_INT(e->is_dir, 0);
  CHECK_INT(e->size, 0);

  dirlist_free(&dl);
}

/* test_dirlist_grows_beyond_initial_cap: many entries force a realloc. */
TEST(test_dirlist_grows_beyond_initial_cap) {
  /* Given a directory with 70 files (more than the initial capacity) */
  char cmd[512];
  snprintf(cmd, sizeof cmd, "rm -rf %s && mkdir -p %s", TDIR, TDIR);
  CHECK_INT(system(cmd), 0);
  for (int i = 0; i < 70; i++) {
    char p[512];
    snprintf(p, sizeof p, "%s/f%02d", TDIR, i);
    FILE *f = fopen(p, "w");
    if (f)
      fclose(f);
  }

  DirList dl;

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
  DirList dl;

  /* When loading the directory list */
  dirlist_load(&dl, TDIR);

  /* Then the default sort mode is SORT_NAME */
  CHECK_INT(dirlist_sort_mode(&dl), SORT_NAME);

  dirlist_free(&dl);
}

/* test_dirlist_sort_by_ext: sort by extension. */
TEST(test_dirlist_sort_by_ext) {
  /* Given a directory with files of various extensions */
  char cmd[512];
  snprintf(cmd, sizeof cmd, "rm -rf %s && mkdir -p %s", TDIR, TDIR);
  CHECK_INT(system(cmd), 0);
  char p[512];
  snprintf(p, sizeof p, "%s/a.txt", TDIR);
  make_file(p, "x");
  snprintf(p, sizeof p, "%s/b.c", TDIR);
  make_file(p, "x");
  snprintf(p, sizeof p, "%s/c.h", TDIR);
  make_file(p, "x");
  snprintf(p, sizeof p, "%s/d", TDIR);
  make_file(p, "x");

  DirList dl;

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
  char cmd[512];
  snprintf(cmd, sizeof cmd, "rm -rf %s && mkdir -p %s", TDIR, TDIR);
  CHECK_INT(system(cmd), 0);
  char p[512];
  snprintf(p, sizeof p, "%s/big", TDIR);
  make_file(p, "1234567890");
  snprintf(p, sizeof p, "%s/mid", TDIR);
  make_file(p, "12345");
  snprintf(p, sizeof p, "%s/small", TDIR);
  make_file(p, "1");

  DirList dl;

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

/* test_dirlist_sort_by_date: sort by change time. */
TEST(test_dirlist_sort_by_date) {
  /* Given two files created one second apart */
  char cmd[512];
  snprintf(cmd, sizeof cmd, "rm -rf %s && mkdir -p %s", TDIR, TDIR);
  CHECK_INT(system(cmd), 0);
  char p[512];
  snprintf(p, sizeof p, "%s/older", TDIR);
  make_file(p, "x");
  sleep(1);
  snprintf(p, sizeof p, "%s/newer", TDIR);
  make_file(p, "x");

  DirList dl;

  /* When sorting by date */
  dirlist_load(&dl, TDIR);
  dirlist_sort(&dl, SORT_DATE);

  /* Then ".." first, then older before newer */
  CHECK_INT(dirlist_count(&dl), 3);
  CHECK_STR(dirlist_get(&dl, 0)->name, "..");
  CHECK_STR(dirlist_get(&dl, 1)->name, "older");
  CHECK_STR(dirlist_get(&dl, 2)->name, "newer");
  CHECK_INT(dirlist_sort_mode(&dl), SORT_DATE);

  dirlist_free(&dl);
}

/* main: run all entry tests. */
int main(void) {
  RUN(test_dirlist_counts_and_order);
  RUN(test_parent_entry_is_dir);
  RUN(test_dirlist_get_out_of_range);
  RUN(test_dirlist_stat_failure);
  RUN(test_dirlist_grows_beyond_initial_cap);
  RUN(test_dirlist_sort_default);
  RUN(test_dirlist_sort_by_ext);
  RUN(test_dirlist_sort_by_size);
  RUN(test_dirlist_sort_by_date);
  TEST_MAIN();
}