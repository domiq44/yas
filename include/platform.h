/*
 * @file    platform.h
 * @brief   Abstraction des appels système dépendants de l'OS.
 * @project yas - ncurses file browser
 * @date    2026-12-31
 */
#ifndef PLATFORM_H
#define PLATFORM_H

#include <stddef.h>
#include <sys/stat.h>

/* yas_mkdir: crée un répertoire avec le mode donné.
 * Retourne 0 en cas de succès, -1 en cas d'erreur (errno positionné).
 * Équivalent portable de mkdir(path, mode). */
int yas_mkdir(const char *path, mode_t mode);

/* yas_stat: remplit st avec les métadonnées du fichier.
 * Sous POSIX, utilise lstat (ne suit pas les liens symboliques) ;
 * sous Windows, utilise stat (suit les liens symboliques).
 * Retourne 0 en cas de succès, -1 en cas d'erreur. */
int yas_stat(const char *path, struct stat *st);

/* yas_path_sep: retourne le séparateur de chemin de l'OS ('/' ou '\\'). */
char yas_path_sep(void);

/* yas_path_join: joint deux composants de chemin dans dst avec le
 * séparateur de l'OS. Retourne le nombre de caractères écrits (hors NUL),
 * ou -1 si dst est trop petit. dst est toujours NUL-terminé. */
int yas_path_join(char *dst, size_t n, const char *a, const char *b);

/* yas_home_dir: retourne le répertoire home de l'utilisateur (HOME sous
 * POSIX, HOME ou USERPROFILE sous Windows), ou NULL si indéterminé. */
const char *yas_home_dir(void);

/* yas_is_root: retourne 1 si path est une racine de volume (/ sur POSIX,
 * C:\ ou \\ sur Windows), 0 sinon. */
int yas_is_root(const char *path);

/* yas_mem_available: rend la memoire disponible GB/MB dans buf.
 * Ecrit toujours buf (format "NN.NN GB" ou "NNN MB") et ne retourne
 * pas de code d'erreur. */
void yas_mem_available(char *buf, size_t n);

/* yas_get_terminal_size: retourne la taille courante du terminal dans
 * rows/cols (0 sinon). Retourne 0 en succes, -1 sinon. */
int yas_get_terminal_size(int *rows, int *cols);

/* yas_format_time: rend time_t sous forme locale "YYYY-MM-DD HH:MM:SS"
 * dans buf. Retourne le nombre d'octets écrits, ou 0 en cas d'erreur.
 * dst est toujours NUL-terminé. */
int yas_format_time(time_t t, char *buf, size_t n);

#endif /* PLATFORM_H */
