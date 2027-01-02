/*
 * @file    test_utf8_console.c
 * @brief   Unit tests for the UTF-8 to console code page conversion.
 * @project yas - ncurses file browser
 * @date    2026-12-30
 */
#include "utf8_console.h"
#include "test.h"

#include <string.h>

/* yas_utf8_to_console: copie une chaîne simple (Linux: copie directe). */
TEST(test_utf8_to_console_simple) {
    /* Given a UTF-8 string */
    const char *src = "Fichier texte.txt";
    char buf[64];

    /* When converting to console code page */
    int n = yas_utf8_to_console(src, buf, sizeof buf);

    /* Then the string is copied unchanged */
    CHECK_INT(n, (int)strlen(src));
    CHECK_STR(buf, "Fichier texte.txt");
}

/* yas_utf8_to_console: préserve les accents UTF-8 (Linux: copie directe,
 * Windows: conversion vers la code page console CP_ACP, peut raccourcir). */
TEST(test_utf8_to_console_accents) {
    /* Given a UTF-8 string with accents */
    const char *src = "Élève naïve – façade";
    char buf[128];

    /* When converting to console code page */
    int n = yas_utf8_to_console(src, buf, sizeof buf);

#if defined(_WIN32)
    /* Then the conversion succeeds but may shorten/replace unrepresentable
     * characters for the Windows console code page (CP_ACP). */
    CHECK(n >= 0);
    CHECK(n < (int)strlen(src));
#else
    /* Then accents are preserved unchanged on Unix. */
    CHECK_INT(n, (int)strlen(src));
    CHECK_STR(buf, "Élève naïve – façade");
#endif
}

/* yas_utf8_to_console: chaîne vide. */
TEST(test_utf8_to_console_empty) {
    /* Given an empty string */
    const char *src = "";
    char buf[16] = "non-vide";

    /* When converting to console code page */
    int n = yas_utf8_to_console(src, buf, sizeof buf);

    /* Then the buffer holds an empty string */
    CHECK_INT(n, 0);
    CHECK_STR(buf, "");
}

/* yas_utf8_to_console: buffer trop petit. */
TEST(test_utf8_to_console_buffer_too_small) {
    /* Given a buffer too small for the string */
    const char *src = "Trop long";
    char buf[5];

    /* When converting to console code page */
    int n = yas_utf8_to_console(src, buf, sizeof buf);

    /* Then an error is returned */
    CHECK(n < 0);
}

/* yas_utf8_to_console: paramètres NULL. */
TEST(test_utf8_to_console_null_params) {
    char buf[16];

    /* When passing NULL pointers */
    int n1 = yas_utf8_to_console(NULL, buf, sizeof buf);
    int n2 = yas_utf8_to_console("test", NULL, sizeof buf);
    int n3 = yas_utf8_to_console("test", buf, 0);

    /* Then errors are returned */
    CHECK(n1 < 0);
    CHECK(n2 < 0);
    CHECK(n3 < 0);
}

/* main: run all utf8_console tests. */
int main(void) {
    RUN(test_utf8_to_console_simple);
    RUN(test_utf8_to_console_accents);
    RUN(test_utf8_to_console_empty);
    RUN(test_utf8_to_console_buffer_too_small);
    RUN(test_utf8_to_console_null_params);
    TEST_MAIN();
}
