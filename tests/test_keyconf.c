#if !defined(_WIN32)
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

#if defined(_WIN32)
#define TEST_MKDIR(p) mkdir(p)
#define TEST_SETENV(k, v) _putenv_s(k, v)
#else
#define TEST_MKDIR(p) mkdir(p, 0700)
#define TEST_SETENV(k, v) setenv(k, v, 1)
#endif

/* make_config: ecrire un fichier yas.cfg dans $HOME/.config/yas/. */
static void make_config(const char *content) {
    const char *home = getenv("HOME");
    if (!home) return;
    char dir[1536];
    snprintf(dir, sizeof dir, "%s/.config/yas", home);
    char cmd[2048];
    snprintf(cmd, sizeof cmd, "mkdir -p %s", dir);
    system(cmd);
    char path[1536];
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

    /* Then '\n' est ENTER, ESC quitte, pas de touches de fonction par défaut */
    CHECK_INT(keyconf_lookup_simple(&km, '\n'), KEYACT_ENTER);
    CHECK_INT(keyconf_lookup_simple(&km, 'x'), KEYACT_NONE);

    /* Then aucune touche de fonction par défaut (toutes retournent NONE) */
    CHECK_INT(keyconf_lookup_fkey(&km, 7), KEYACT_NONE);
    CHECK_INT(keyconf_lookup_fkey(&km, 8), KEYACT_NONE);
    CHECK_INT(keyconf_lookup_fkey(&km, 9), KEYACT_NONE);
    CHECK_INT(keyconf_lookup_fkey(&km, 10), KEYACT_NONE);
    CHECK_INT(keyconf_lookup_fkey(&km, 12), KEYACT_NONE);
    CHECK_INT(keyconf_lookup_fkey(&km, 1), KEYACT_NONE);

    /* Then ESC seul quitte */
    CHECK_INT(keyconf_lookup_escape(&km), KEYACT_ESC);
}

/* test_load_sort_date: surcharge la touche de tri par date. */
TEST(test_load_sort_date) {
    /* Given un HOME temporaire et un yas.cfg surchargeant sort_date */
    char tmpdir[1024];
    snprintf(tmpdir, sizeof(tmpdir), "/tmp/yas_test_%d", getpid());
    TEST_MKDIR(tmpdir);
    char old_home[1024];
    getcwd(old_home, sizeof(old_home));
    TEST_SETENV("HOME", tmpdir);
    make_config("[keys]\nsort_date=x\n");

    /* When on charge le keymap */
    KeyMap km;
    keyconf_defaults(&km);
    int rc = keyconf_load(&km);

    /* Then 'x' trie par date (surcharge du simple) */
    CHECK_INT(rc, 0);
    CHECK_INT(keyconf_lookup_simple(&km, 'x'), KEYACT_SORT_DATE);

    /* Cleanup */
    TEST_SETENV("HOME", old_home);
}

/* test_load_quit_simple: quit peut etre remappe vers une lettre simple. */
TEST(test_load_quit_simple) {
    /* Given un HOME temporaire et un yas.cfg qui reimpute quit=a */
    char tmpdir[1024];
    snprintf(tmpdir, sizeof(tmpdir), "/tmp/yas_test_%d_quit_simple", getpid());
    TEST_MKDIR(tmpdir);
    char old_home[1024];
    getcwd(old_home, sizeof(old_home));
    TEST_SETENV("HOME", tmpdir);
    make_config("[keys]\nquit=a\n");

    /* When on charge le keymap */
    KeyMap km;
    keyconf_defaults(&km);
    int rc = keyconf_load(&km);

    /* Then 'a' declenche le comportement quit (ESC) */
    CHECK_INT(rc, 0);
    CHECK_INT(keyconf_lookup_simple(&km, 'a'), KEYACT_ESC);

    /* Cleanup */
    TEST_SETENV("HOME", old_home);
}

/* test_load_quit_csi: quit peut etre remappe vers une sequence CSI. */
TEST(test_load_quit_csi) {
    /* Given un HOME temporaire et un yas.cfg qui reimpute quit=[18~ */
    char tmpdir[1024];
    snprintf(tmpdir, sizeof(tmpdir), "/tmp/yas_test_%d_quit_csi", getpid());
    TEST_MKDIR(tmpdir);
    char old_home[1024];
    getcwd(old_home, sizeof(old_home));
    TEST_SETENV("HOME", tmpdir);
    make_config("[keys]\nquit=[18~\n");

    /* When on charge le keymap */
    KeyMap km;
    keyconf_defaults(&km);
    int rc = keyconf_load(&km);

    /* Then la sequence CSI declenche le comportement quit (ESC) */
    CHECK_INT(rc, 0);
    CHECK_INT(keyconf_lookup_csi(&km, "[18~"), KEYACT_ESC);

    /* Cleanup */
    TEST_SETENV("HOME", old_home);
}

/* test_load_fkey_ignored: les affectations F-keys sont ignorees avec un
 * avertissement ; les mappings simples restent applicables. */
TEST(test_load_fkey_ignored) {
    /* Given un HOME temporaire et un yas.cfg avec F-keys et une touche simple */
    char tmpdir[1024];
    snprintf(tmpdir, sizeof tmpdir, "/tmp/yas_test_%d_fkey_ignored", getpid());
    TEST_MKDIR(tmpdir);
    char old_home[1024];
    getcwd(old_home, sizeof old_home);
    TEST_SETENV("HOME", tmpdir);
    make_config("[keys]\nsort_name=q\nquit=F1\nescape=F3\nsort_size=F2\n");

    /* When on charge le keymap */
    KeyMap km;
    keyconf_defaults(&km);
    int rc = keyconf_load(&km);

    /* Then les F-keys sont ignorees et le simple reste actif */
    CHECK_INT(rc, 0);
    CHECK_INT(keyconf_lookup_simple(&km, 'q'), KEYACT_SORT_NAME);
    CHECK_INT(keyconf_lookup_fkey(&km, 1), KEYACT_NONE);
    CHECK_INT(keyconf_lookup_fkey(&km, 2), KEYACT_NONE);
    CHECK_INT(keyconf_lookup_fkey(&km, 3), KEYACT_NONE);
    CHECK_INT(keyconf_lookup_escape(&km), KEYACT_ESC);

    /* Cleanup */
    TEST_SETENV("HOME", old_home);
}

/* test_load_escape_quit: surcharge ESC. */
TEST(test_load_escape_quit) {
    /* Given un yas.cfg avec quit=ESC (valeur par défaut) */
    char tmpdir[1024];
    snprintf(tmpdir, sizeof(tmpdir), "/tmp/yas_test_%d_esc", getpid());
    TEST_MKDIR(tmpdir);
    char old_home[1024];
    getcwd(old_home, sizeof(old_home));
    TEST_SETENV("HOME", tmpdir);
    make_config("[keys]\nquit=ESC\n");

    /* When on charge le keymap */
    KeyMap km;
    keyconf_defaults(&km);
    int rc = keyconf_load(&km);

    /* Then ESC reste quitter */
    CHECK_INT(rc, 0);
    CHECK_INT(keyconf_lookup_escape(&km), KEYACT_ESC);

    /* Cleanup */
    TEST_SETENV("HOME", old_home);
}

/* test_create_default: creer un yas.cfg par défaut s'il est absent. */
TEST(test_create_default) {
    /* Given un HOME temporaire sans yas.cfg */
    char tmpdir[1024];
    snprintf(tmpdir, sizeof(tmpdir), "/tmp/yas_test_%d_default", getpid());
    TEST_MKDIR(tmpdir);
    char old_home[1024];
    getcwd(old_home, sizeof(old_home));
    TEST_SETENV("HOME", tmpdir);
    char path[1536];
    snprintf(path, sizeof path, "%s/.config/yas/yas.cfg", tmpdir);

    /* When on crée le défaut */
    int rc = keyconf_create_default();

    /* Then le fichier existe et contient les touches par défaut */
    CHECK_INT(rc, 0);
    FILE *f = fopen(path, "r");
    CHECK(f != NULL);
    if (f == NULL) return;
    char buf[4096];
    size_t n = fread(buf, 1, sizeof(buf) - 1, f);
    buf[n] = '\0';
    fclose(f);
    CHECK(strstr(buf, "sort_name = n") != NULL);
    CHECK(strstr(buf, "sort_ext  = e") != NULL);
    CHECK(strstr(buf, "sort_size = s") != NULL);
    CHECK(strstr(buf, "sort_date = d") != NULL);
    CHECK(strstr(buf, "quit = ESC") != NULL);

    /* Then créer à nouveau ne fait pas d'erreur (fichier existant) */
    int rc2 = keyconf_create_default();
    CHECK_INT(rc2, 0);

    /* Cleanup */
    TEST_SETENV("HOME", old_home);
}

/* test_load_no_home: sans HOME, le chargement echoue. */
TEST(test_load_no_home) {
    /* Given un HOME vide */
    char old_home[1024];
    getcwd(old_home, sizeof old_home);
    TEST_SETENV("HOME", "");

    /* When on charge le keymap */
    KeyMap km;
    keyconf_defaults(&km);
    int rc = keyconf_load(&km);

    /* Then le chargement echoue */
    CHECK_INT(rc, -1);

    /* Cleanup */
    TEST_SETENV("HOME", old_home);
}

/* test_load_alt_key: Alt+X est stocke comme sequence CSI. */
TEST(test_load_alt_key) {
    /* Given un HOME temporaire et un yas.cfg avec Alt+x */
    char tmpdir[1024];
    snprintf(tmpdir, sizeof tmpdir, "/tmp/yas_test_%d_alt", getpid());
    TEST_MKDIR(tmpdir);
    char old_home[1024];
    getcwd(old_home, sizeof old_home);
    TEST_SETENV("HOME", tmpdir);
    make_config("[keys]\nsort_name=Alt+x\n");

    /* When on charge le keymap */
    KeyMap km;
    keyconf_defaults(&km);
    int rc = keyconf_load(&km);

    /* Then la sequence post-ESC 'x' trie par nom */
    CHECK_INT(rc, 0);
    CHECK_INT(keyconf_lookup_csi(&km, "x"), KEYACT_SORT_NAME);

    /* Cleanup */
    TEST_SETENV("HOME", old_home);
}

/* test_load_invalid_value: une valeur inconnue est ignoree. */
TEST(test_load_invalid_value) {
    /* Given un HOME temporaire et un yas.cfg avec une valeur invalide */
    char tmpdir[1024];
    snprintf(tmpdir, sizeof tmpdir, "/tmp/yas_test_%d_invalid", getpid());
    TEST_MKDIR(tmpdir);
    char old_home[1024];
    getcwd(old_home, sizeof old_home);
    TEST_SETENV("HOME", tmpdir);
    make_config("[keys]\nsort_name=foo\n");

    /* When on charge le keymap */
    KeyMap km;
    keyconf_defaults(&km);
    int rc = keyconf_load(&km);

    /* Then la touche simple 'f' reste non redefinie */
    CHECK_INT(rc, 0);
    CHECK_INT(keyconf_lookup_simple(&km, 'f'), KEYACT_NONE);

    /* Cleanup */
    TEST_SETENV("HOME", old_home);
}

/* test_load_missing: fichier absent ne fait pas planter. */
TEST(test_load_missing) {
    /* Given un HOME temporaire sans yas.cfg */
    char tmpdir[1024];
    snprintf(tmpdir, sizeof(tmpdir), "/tmp/yas_test_%d_missing", getpid());
    TEST_MKDIR(tmpdir);
    char old_home[1024];
    getcwd(old_home, sizeof(old_home));
    TEST_SETENV("HOME", tmpdir);

    /* When on charge le keymap */
    KeyMap km;
    keyconf_defaults(&km);
    int rc = keyconf_load(&km);

    /* Then echec silencieux, les defaults sont conserves (pas de F-keys) */
    CHECK_INT(rc, -1);
    CHECK_INT(keyconf_lookup_fkey(&km, 10), KEYACT_NONE);

    /* Cleanup */
    TEST_SETENV("HOME", old_home);
}

/* test_load_csi_sequence: surcharge une sequence post-ESC. */
TEST(test_load_csi_sequence) {
    /* Given un yas.cfg surchargeant [18~ (F7) en sort_size */
    char tmpdir[1024];
    snprintf(tmpdir, sizeof(tmpdir), "/tmp/yas_test_%d_csi", getpid());
    TEST_MKDIR(tmpdir);
    char old_home[1024];
    getcwd(old_home, sizeof(old_home));
    TEST_SETENV("HOME", tmpdir);
    make_config("[keys]\nsort_size=[18~\n");

    /* When on charge le keymap */
    KeyMap km;
    keyconf_defaults(&km);
    int rc = keyconf_load(&km);

    /* Then [18~ trie par taille */
    CHECK_INT(rc, 0);
    CHECK_INT(keyconf_lookup_csi(&km, "[18~"), KEYACT_SORT_SIZE);

    /* Cleanup */
    TEST_SETENV("HOME", old_home);
}

/* test_load_custom_keys: touches personnalisees avec espaces autour du '='.
 * Reproduit le cas utilisateur: sort_name = n, sort_ext = e, etc. */
TEST(test_load_custom_keys) {
    /* Given un yas.cfg avec touches personnalisees */
    char tmpdir[1024];
    snprintf(tmpdir, sizeof(tmpdir), "/tmp/yas_test_%d_custom", getpid());
    TEST_MKDIR(tmpdir);
    char old_home[1024];
    getcwd(old_home, sizeof(old_home));
    TEST_SETENV("HOME", tmpdir);
    make_config("[keys]\n"
                "sort_name = n\n"
                "sort_ext  = e\n"
                "sort_size = s\n"
                "sort_date = d\n"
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
    CHECK_INT(keyconf_lookup_escape(&km), KEYACT_ESC);

    /* Cleanup */
    TEST_SETENV("HOME", old_home);
}

/* main: run all keyconf tests. */
int main(void) {
    RUN(test_defaults);
    RUN(test_load_sort_date);
    RUN(test_load_quit_simple);
    RUN(test_load_quit_csi);
    RUN(test_load_fkey_ignored);
    RUN(test_load_no_home);
    RUN(test_load_alt_key);
    RUN(test_load_invalid_value);
    RUN(test_load_escape_quit);
    RUN(test_create_default);
    RUN(test_load_custom_keys);
    RUN(test_load_missing);
    RUN(test_load_csi_sequence);
    TEST_MAIN();
}

#else
int main(void) { return 0; }
#endif
