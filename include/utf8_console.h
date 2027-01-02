/*
 * @file    utf8_console.h
 * @brief   Conversion UTF-8 vers la code page console (Windows uniquement).
 * @project yas - ncurses file browser
 * @date    2026-12-30
 */
#ifndef UTF8_CONSOLE_H
#define UTF8_CONSOLE_H

#include <stddef.h>

/* yas_utf8_to_console: convertit une chaîne UTF-8 vers la code page de la
 * console (Windows uniquement). Sur Unix, copie la chaîne telle quelle.
 * Retourne le nombre d'octets écrits (sans le '\0'), ou une valeur
 * négative en cas d'erreur. */
int yas_utf8_to_console(const char *utf8, char *out, size_t out_sz);

/* yas_add_utf8_str: écrit une chaîne UTF-8 à la position (y, x), convertie
 * vers la code page console sous Windows pour un affichage correct des
 * accents. Équivalent de mvwaddnstr avec conversion UTF-8. */
void yas_add_utf8_str(void *win, int y, int x, const char *utf8);

/* yas_print_utf8: formate et écrit du texte UTF-8 à (y, x), converti vers
 * la code page console sous Windows. Équivalent de mvwprintw avec
 * conversion UTF-8. */
void yas_print_utf8(void *win, int y, int x, const char *fmt, ...) __attribute__((format(printf, 4, 5)));

#endif /* UTF8_CONSOLE_H */
