/*
 * @file    test_platform.c
 * @brief   Unit tests for the platform abstraction wrappers.
 * @project yas - ncurses file browser
 * @date    2026-12-31
 */
#include "platform.h"
#include "test.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <sys/stat.h>
#include <unistd.h>

static const char *TDIR = "yas_test_platform";

/* test_mkdir_create: yas_mkdir crée un nouveau répertoire. */
TEST(test_mkdir_create) {
    /* Given aucun répertoire de test */
    /* When yas_mkdir crée le répertoire */
    int rc = yas_mkdir(TDIR, 0700);

    /* Then ça réussit */
    CHECK_INT(rc, 0);

    /* Then le répertoire existe et est accessible */
    struct stat st;
    CHECK_INT(yas_stat(TDIR, &st), 0);
    CHECK_INT(S_ISDIR(st.st_mode), 1);

    /* Nettoyage */
    rmdir(TDIR);
}

/* test_mkdir_exist: yas_mkdir sur un répertoire existant réussit (EEXIST). */
TEST(test_mkdir_exist) {
    /* Given un répertoire déjà créé */
    yas_mkdir(TDIR, 0700);

    /* When yas_mkdir est appelé à nouveau sur le même chemin */
    int rc = yas_mkdir(TDIR, 0700);

    /* Then ça réussit (EEXIST est géré en interne) */
    CHECK_INT(rc, 0);

    /* Nettoyage */
    rmdir(TDIR);
}

/* test_mkdir_invalid_path: yas_mkdir avec un chemin invalide échoue. */
TEST(test_mkdir_invalid_path) {
    /* Given un chemin dans un répertoire inexistant */
    /* When yas_mkdir tente de créer le répertoire */
    int rc = yas_mkdir("/nonexistent_dir_xyz/yas_test", 0700);

    /* Then ça échoue */
    CHECK_INT(rc, -1);
}

/* test_stat_existing: yas_stat remplit st pour un fichier existant. */
TEST(test_stat_existing) {
    /* Given un fichier existant */
    yas_mkdir(TDIR, 0700);

    /* When yas_stat est appelé sur ce répertoire */
    struct stat st;
    int rc = yas_stat(TDIR, &st);

    /* Then ça réussit et st est rempli */
    CHECK_INT(rc, 0);
    CHECK_INT(S_ISDIR(st.st_mode), 1);

    /* Nettoyage */
    rmdir(TDIR);
}

/* test_stat_missing: yas_stat retourne -1 pour un fichier inexistant. */
TEST(test_stat_missing) {
    /* Given un chemin qui n'existe pas */
    /* When yas_stat est appelé */
    struct stat st;
    int rc = yas_stat("/nonexistent_file_xyz_12345", &st);

    /* Then ça retourne -1 */
    CHECK_INT(rc, -1);
}

/* test_path_sep: yas_path_sep retourne le séparateur de l'OS. */
TEST(test_path_sep) {
    /* Given aucun input */
    /* When yas_path_sep est appelé */
    char sep = yas_path_sep();

    /* Then c'est '/' ou '\\' */
    CHECK(sep == '/' || sep == '\\');
}

/* test_path_join: yas_path_join assemble deux composants. */
TEST(test_path_join) {
    /* Given un buffer et deux composants */
    char dst[256];

    /* When yas_path_join est appelé */
    int r = yas_path_join(dst, sizeof dst, "foo", "bar");

    /* Then le résultat contient les deux composants séparés par le sep */
    CHECK_INT(r, 3 + 1 + 3);
    CHECK(dst[0] == 'f');
    CHECK(dst[3] == yas_path_sep());
    CHECK_STR(dst + 4, "bar");
    CHECK(dst[r] == '\0');
}

/* test_path_join_too_small: yas_path_join échoue si le buffer est trop petit. */
TEST(test_path_join_too_small) {
    /* Given un buffer de 4 octets */
    char dst[4];
    dst[0] = '\0';

    /* When yas_path_join tente d'y écrire "foo/bar" */
    int r = yas_path_join(dst, sizeof dst, "foo", "bar");

    /* Then ça retourne -1 et le buffer est NUL-termine */
    CHECK_INT(r, -1);
    CHECK(dst[0] == '\0' || dst[0] == 'f');
    CHECK(dst[3] == '\0');
}

/* test_home_dir: yas_home_dir retourne une valeur non-NULL si HOME est défini. */
TEST(test_home_dir) {
    /* Given HOME est défini dans l'environnement */
    /* When yas_home_dir est appelé */
    const char *home = yas_home_dir();

    /* Then une valeur non-vide est retournée */
    CHECK(home != NULL);
    CHECK(*home != '\0');
}

/* test_is_root_root: yas_is_root retourne 1 pour la racine "/". */
TEST(test_is_root_root) {
    /* Given le chemin racine */
    /* When yas_is_root est appelé */
    int rc = yas_is_root("/");

    /* Then ça retourne 1 */
    CHECK_INT(rc, 1);
}

/* test_is_root_not_root: yas_is_root retourne 0 pour un chemin non-racine. */
TEST(test_is_root_not_root) {
    /* Given un chemin qui n'est pas une racine */
    /* When yas_is_root est appelé */
    int rc = yas_is_root("/foo");

    /* Then ça retourne 0 */
    CHECK_INT(rc, 0);
}

/* test_is_root_empty: yas_is_root retourne 0 pour une chaine vide. */
TEST(test_is_root_empty) {
    /* Given une chaine vide */
    /* When yas_is_root est appelé */
    int rc = yas_is_root("");

    /* Then ça retourne 0 */
    CHECK_INT(rc, 0);
}

/* test_format_time: yas_format_time produit une date formatee. */
TEST(test_format_time) {
    /* Given le timestamp 0 (epoch) */
    char buf[32];

    /* When yas_format_time est appelé */
    int r = yas_format_time(0, buf, sizeof buf);

    /* Then le format est "YYYY-MM-DD HH:MM:SS" (19 caracteres) */
    CHECK_INT(r, 19);
    CHECK(buf[4] == '-');
    CHECK(buf[7] == '-');
    CHECK(buf[10] == ' ');
    CHECK(buf[13] == ':');
    CHECK(buf[16] == ':');
    CHECK(buf[19] == '\0');
}

int main(void) {
    RUN(test_mkdir_create);
    RUN(test_mkdir_exist);
    RUN(test_mkdir_invalid_path);
    RUN(test_stat_existing);
    RUN(test_stat_missing);
    RUN(test_path_sep);
    RUN(test_path_join);
    RUN(test_path_join_too_small);
    RUN(test_home_dir);
    RUN(test_is_root_root);
    RUN(test_is_root_not_root);
    RUN(test_is_root_empty);
    RUN(test_format_time);
    TEST_MAIN();
}
