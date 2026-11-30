/*
 * @file    test_keyconf.c
 * @brief   Unit tests for the keyconf configurable keymap.
 * @project yas - ncurses file browser
 * @date    2026-11-30
 */
#include "keyconf.h"
#include "test.h"

#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/* make_config: ecrire un fichier yas.cfg dans $HOME/.config/yas/. */
static void make_config(const char *content) {
  const char *home = getenv("HOME");
  if (!home)
    return;
  char dir[1024];
  snprintf(dir, sizeof dir, "%s/.config/yas", home);
  char cmd[1024];
  snprintf(cmd, sizeof cmd, "mkdir -p %s", dir);
  system(cmd);
  char path[1024];
  snprintf(path, sizeof path, "%s/.config/yas/yas.cfg", home);
  FILE *f = fopen(path, "w");
  if (f) {
    fputs(content, f);
    fclose(f);
  }
}

/* test_defaults: les mappings par défaut sont corrects. */
TEST(test_defaults) {
  /* Given un keymap par défaut */
  KeyMap km;
  keyconf_defaults(&km);

  /* Then '\n' est ENTER, ESC quitte, F10 trie par date */
  CHECK_INT(keyconf_lookup_simple(&km, '\n'), KEYACT_ENTER);
  CHECK_INT(keyconf_lookup_simple(&km, 'x'), KEYACT_NONE);

  /* Then F7/F8/F9/F10 trient, F12 bascule la souris */
  CHECK_INT(keyconf_lookup_fkey(&km, 7), KEYACT_SORT_NAME);
  CHECK_INT(keyconf_lookup_fkey(&km, 8), KEYACT_SORT_EXT);
  CHECK_INT(keyconf_lookup_fkey(&km, 9), KEYACT_SORT_SIZE);
  CHECK_INT(keyconf_lookup_fkey(&km, 10), KEYACT_SORT_DATE);
  CHECK_INT(keyconf_lookup_fkey(&km, 12), KEYACT_MOUSE_TOGGLE);
  CHECK_INT(keyconf_lookup_fkey(&km, 1), KEYACT_NONE);

  /* Then ESC seul quitte */
  CHECK_INT(keyconf_lookup_escape(&km), KEYACT_ESC);
}

/* test_load_sort_date: surcharge la touche de tri par date. */
TEST(test_load_sort_date) {
  /* Given un HOME temporaire et un yas.cfg surchargeant sort_date */
  char tmpdir[1024];
  snprintf(tmpdir, sizeof(tmpdir), "/tmp/yas_test_%d", getpid());
  mkdir(tmpdir, 0700);
  char old_home[1024];
  getcwd(old_home, sizeof(old_home));
  setenv("HOME", tmpdir, 1);
  make_config("[keys]\nsort_date=x\n");

  /* When on charge le keymap */
  KeyMap km;
  keyconf_defaults(&km);
  int rc = keyconf_load(&km);

  /* Then 'x' trie par date (surcharge du simple) */
  CHECK_INT(rc, 0);
  CHECK_INT(keyconf_lookup_simple(&km, 'x'), KEYACT_SORT_DATE);

  /* Cleanup */
  setenv("HOME", old_home, 1);
}

/* test_load_fkey: surcharge une touche fonction. */
TEST(test_load_fkey) {
  /* Given un HOME temporaire et un yas.cfg surchargeant F7 */
  char tmpdir[1024];
  snprintf(tmpdir, sizeof(tmpdir), "/tmp/yas_test_%d_fkey", getpid());
  mkdir(tmpdir, 0700);
  char old_home[1024];
  getcwd(old_home, sizeof(old_home));
  setenv("HOME", tmpdir, 1);
  make_config("[keys]\nsort_ext=F7\n");

  /* When on charge le keymap */
  KeyMap km;
  keyconf_defaults(&km);
  int rc = keyconf_load(&km);

  /* Then F7 trie par extension au lieu du nom */
  CHECK_INT(rc, 0);
  CHECK_INT(keyconf_lookup_fkey(&km, 7), KEYACT_SORT_EXT);

  /* Cleanup */
  setenv("HOME", old_home, 1);
}

/* test_load_escape: surcharge ESC. */
TEST(test_load_escape_quit) {
  /* Given un yas.cfg avec quit=ESC (valeur par défaut) */
  char tmpdir[1024];
  snprintf(tmpdir, sizeof(tmpdir), "/tmp/yas_test_%d_esc", getpid());
  mkdir(tmpdir, 0700);
  char old_home[1024];
  getcwd(old_home, sizeof(old_home));
  setenv("HOME", tmpdir, 1);
  make_config("[keys]\nquit=ESC\n");

  /* When on charge le keymap */
  KeyMap km;
  keyconf_defaults(&km);
  int rc = keyconf_load(&km);

  /* Then ESC reste quitter */
  CHECK_INT(rc, 0);
  CHECK_INT(keyconf_lookup_escape(&km), KEYACT_ESC);

  /* Cleanup */
  setenv("HOME", old_home, 1);
}

/* test_create_default: creer un yas.cfg par défaut s'il est absent. */
TEST(test_create_default) {
  /* Given un HOME temporaire sans yas.cfg */
  char tmpdir[1024];
  snprintf(tmpdir, sizeof(tmpdir), "/tmp/yas_test_%d_default", getpid());
  mkdir(tmpdir, 0700);
  char old_home[1024];
  getcwd(old_home, sizeof(old_home));
  setenv("HOME", tmpdir, 1);
  char path[1024];
  snprintf(path, sizeof path, "%s/.config/yas/yas.cfg", tmpdir);

  /* When on crée le défaut */
  int rc = keyconf_create_default();

  /* Then le fichier existe et contient les touches par défaut */
  CHECK_INT(rc, 0);
  FILE *f = fopen(path, "r");
  CHECK(f != NULL);
  char buf[4096];
  size_t n = fread(buf, 1, sizeof(buf) - 1, f);
  buf[n] = '\0';
  fclose(f);
  CHECK(strstr(buf, "sort_name = F7") != NULL);
  CHECK(strstr(buf, "sort_ext  = F8") != NULL);
  CHECK(strstr(buf, "sort_size = F9") != NULL);
  CHECK(strstr(buf, "sort_date = F10") != NULL);
  CHECK(strstr(buf, "toggle_hex = Alt+H") != NULL);
  CHECK(strstr(buf, "toggle_text = Alt+T") != NULL);
  CHECK(strstr(buf, "quit = ESC") != NULL);

  /* Then créer à nouveau ne fait pas d'erreur (fichier existant) */
  int rc2 = keyconf_create_default();
  CHECK_INT(rc2, 0);

  /* Cleanup */
  setenv("HOME", old_home, 1);
}

/* test_load_missing: fichier absent ne fait pas planter. */
TEST(test_load_missing) {
  /* Given un HOME temporaire sans yas.cfg */
  char tmpdir[1024];
  snprintf(tmpdir, sizeof(tmpdir), "/tmp/yas_test_%d_missing", getpid());
  mkdir(tmpdir, 0700);
  char old_home[1024];
  getcwd(old_home, sizeof(old_home));
  setenv("HOME", tmpdir, 1);

  /* When on charge le keymap */
  KeyMap km;
  keyconf_defaults(&km);
  int rc = keyconf_load(&km);

  /* Then echec silencieux, les defaults sont conserves */
  CHECK_INT(rc, -1);
  CHECK_INT(keyconf_lookup_fkey(&km, 10), KEYACT_SORT_DATE);

  /* Cleanup */
  setenv("HOME", old_home, 1);
}

/* test_load_csi_sequence: surcharge une sequence post-ESC. */
TEST(test_load_csi_sequence) {
  /* Given un yas.cfg surchargeant [18~ (F7) en sort_size */
  char tmpdir[1024];
  snprintf(tmpdir, sizeof(tmpdir), "/tmp/yas_test_%d_csi", getpid());
  mkdir(tmpdir, 0700);
  char old_home[1024];
  getcwd(old_home, sizeof(old_home));
  setenv("HOME", tmpdir, 1);
  make_config("[keys]\nsort_size=[18~\n");

  /* When on charge le keymap */
  KeyMap km;
  keyconf_defaults(&km);
  int rc = keyconf_load(&km);

  /* Then [18~ trie par taille */
  CHECK_INT(rc, 0);
  CHECK_INT(keyconf_lookup_csi(&km, "[18~"), KEYACT_SORT_SIZE);

  /* Cleanup */
  setenv("HOME", old_home, 1);
}

/* test_load_custom_keys: touches personnalisees avec espaces autour du '='.
 * Reproduit le cas utilisateur: sort_name = n, sort_ext = e, etc. */
TEST(test_load_custom_keys) {
  /* Given un yas.cfg avec touches personnalisees */
  char tmpdir[1024];
  snprintf(tmpdir, sizeof(tmpdir), "/tmp/yas_test_%d_custom", getpid());
  mkdir(tmpdir, 0700);
  char old_home[1024];
  getcwd(old_home, sizeof(old_home));
  setenv("HOME", tmpdir, 1);
  make_config("[keys]\n"
              "sort_name = n\n"
              "sort_ext  = e\n"
              "sort_size = s\n"
              "sort_date = d\n"
              "toggle_hex = Alt+H\n"
              "toggle_text = Alt+T\n"
              "quit = ESC\n");

  /* When on charge le keymap */
  KeyMap km;
  keyconf_defaults(&km);
  int rc = keyconf_load(&km);

  /* Then les touches personnalisees sont recognisees */
  CHECK_INT(rc, 0);
  CHECK_INT(keyconf_lookup_simple(&km, 'n'), KEYACT_SORT_NAME);
  CHECK_INT(keyconf_lookup_simple(&km, 'e'), KEYACT_SORT_EXT);
  CHECK_INT(keyconf_lookup_simple(&km, 's'), KEYACT_SORT_SIZE);
  CHECK_INT(keyconf_lookup_simple(&km, 'd'), KEYACT_SORT_DATE);
  CHECK_INT(keyconf_lookup_csi(&km, "H"), KEYACT_HEX);   /* Alt+H -> "H" */
  CHECK_INT(keyconf_lookup_csi(&km, "T"), KEYACT_TEXT);  /* Alt+T -> "T" */
  CHECK_INT(keyconf_lookup_escape(&km), KEYACT_ESC);

  /* Cleanup */
  setenv("HOME", old_home, 1);
}

/* main: run all keyconf tests. */
int main(void) {
  RUN(test_defaults);
  RUN(test_load_sort_date);
  RUN(test_load_fkey);
  RUN(test_load_escape_quit);
  RUN(test_create_default);
  RUN(test_load_custom_keys);
  RUN(test_load_missing);
  RUN(test_load_csi_sequence);
  TEST_MAIN();
}
