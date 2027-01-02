/*
 * @file    platform.c
 * @brief   Implémentation des wrappers d'appels système portables.
 * @project yas - ncurses file browser
 * @date    2026-12-31
 */
#include "platform.h"
#include "utf8_console.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <sys/ioctl.h>
#include <unistd.h>
#endif

/* yas_mkdir: crée un répertoire avec le mode donné.
 * Sous Windows (MinGW), mkdir ne prend qu'un argument (le mode est ignoré).
 * Sous POSIX, le mode est appliqué. */
int yas_mkdir(const char *path, mode_t mode) {
#ifdef _WIN32
    if (mkdir(path) != 0 && errno != EEXIST) return -1;
#else
    if (mkdir(path, mode) != 0 && errno != EEXIST) return -1;
#endif
    return 0;
}

/* yas_stat: récupère les métadonnées sans suivre les liens symboliques.
 * Sous POSIX, utilise lstat ; sous Windows, utilise stat. */
int yas_stat(const char *path, struct stat *st) {
#ifdef _WIN32
    return stat(path, st);
#else
    return lstat(path, st);
#endif
}

/* yas_path_sep: retourne le séparateur de chemin de l'OS. */
char yas_path_sep(void) {
#ifdef _WIN32
    return '\\';
#else
    return '/';
#endif
}

/* yas_path_join: joint deux composants de chemin dans dst avec le
 * séparateur de l'OS. Retourne le nombre de caractères écrits (hors NUL),
 * ou -1 si dst est trop petit. dst est toujours NUL-terminé. */
int yas_path_join(char *dst, size_t n, const char *a, const char *b) {
    char sep = yas_path_sep();
    int r = snprintf(dst, n, "%s%c%s", a, sep, b);
    if (r < 0 || (size_t)r >= n) return -1;
    return r;
}

/* yas_home_dir: retourne le répertoire home de l'utilisateur (HOME sous
 * POSIX, HOME ou USERPROFILE sous Windows), ou NULL si indéterminé. */
const char *yas_home_dir(void) {
    const char *home = getenv("HOME");
    if (!home || !*home) home = getenv("USERPROFILE");
    return (home && *home) ? home : NULL;
}

/* yas_is_root: retourne 1 si path est une racine de volume (/ sur POSIX,
 * C:\ ou \\ sur Windows), 0 sinon. */
int yas_is_root(const char *path) {
#ifdef _WIN32
    if (path[0] == '\\' && path[1] == '\0') return 1;
    if (path[0] == '/' && path[1] == '\0') return 1;
    if (path[0] && path[1] == ':' && path[2] == '\\' && path[3] == '\0') return 1;
    if (path[0] && path[1] == ':' && path[2] == '/' && path[3] == '\0') return 1;
    return 0;
#else
    return strcmp(path, "/") == 0;
#endif
}

/* yas_utf8_to_console: convertit une chaîne UTF-8 vers la code page de la
 * console (Windows uniquement). Sur Unix, copie la chaîne telle quelle. */
int yas_utf8_to_console(const char *utf8, char *out, size_t out_sz) {
    if (!utf8 || !out || out_sz == 0) return -1;
#ifdef _WIN32
    /* UTF-8 → wide char (UTF-16 sur Windows). */
    int wlen = MultiByteToWideChar(CP_UTF8, 0, utf8, -1, NULL, 0);
    if (wlen <= 0) return -1;
    wchar_t *wbuf = (wchar_t *)malloc((size_t)wlen * sizeof(wchar_t));
    if (!wbuf) return -1;
    if (MultiByteToWideChar(CP_UTF8, 0, utf8, -1, wbuf, wlen) == 0) {
        free(wbuf);
        return -1;
    }
    /* Wide char → code page console (CP_ACP). */
    int clen = WideCharToMultiByte(CP_ACP, 0, wbuf, -1, NULL, 0, NULL, NULL);
    if (clen <= 0) {
        free(wbuf);
        return -1;
    }
    if ((size_t)clen > out_sz) {
        free(wbuf);
        return -2; /* buffer trop petit */
    }
    WideCharToMultiByte(CP_ACP, 0, wbuf, -1, out, (int)out_sz, NULL, NULL);
    free(wbuf);
    return clen - 1; /* sans le '\0' terminal */
#else
    size_t n = strlen(utf8);
    if (n >= out_sz) return -2; /* buffer trop petit */
    memcpy(out, utf8, n + 1);
    return (int)n;
#endif /* _WIN32 */
}

/* yas_mem_available: rend la memoire disponible GB/MB dans buf. */
void yas_mem_available(char *buf, size_t n) {
#ifdef _WIN32
    MEMORYSTATUSEX ms;
    ms.dwLength = sizeof(ms);
    if (GlobalMemoryStatusEx(&ms)) {
        double gb = (double)ms.ullAvailPhys / (1024.0 * 1024.0 * 1024.0);
        if (gb >= 1.0)
            snprintf(buf, n, "%.2f GB", gb);
        else
            snprintf(buf, n, "%.1f MB", (double)ms.ullAvailPhys / (1024.0 * 1024.0));
        return;
    }
    snprintf(buf, n, "unknown");
    return;
#else
    FILE *f = fopen("/proc/meminfo", "r");
    if (f) {
        char line[256];
        while (fgets(line, sizeof(line), f)) {
            if (strncmp(line, "MemAvailable:", 13) == 0) {
                char *end = NULL;
                unsigned long kb = strtoul(line + 13, &end, 10);
                if (errno != ERANGE && end != line + 13) {
                    double gb = (double)kb / 1024.0 / 1024.0;
                    if (gb >= 1.0)
                        snprintf(buf, n, "%.2f GB", gb);
                    else
                        snprintf(buf, n, "%.1f MB", (double)kb / 1024.0);
                    fclose(f);
                    return;
                }
            }
        }
        fclose(f);
    }
    snprintf(buf, n, "unknown");
#endif
}

/* yas_get_terminal_size: retourne la taille courante du terminal.
 * Sous POSIX, ioctl TIOCGWINSZ ; sous Windows, la taille du tampon (dwSize). */
int yas_get_terminal_size(int *rows, int *cols) {
    if (!rows || !cols) return -1;
#ifdef _WIN32
    CONSOLE_SCREEN_BUFFER_INFO info;
    if (!GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &info)) return -1;
    if (getenv("YAS_DEBUG_RESIZE")) {
        FILE *lf = fopen("yas_debug.log", "a");
        if (lf) {
            fprintf(lf, "platform: sr=%dx%d dw=%dx%d\n", info.srWindow.Right - info.srWindow.Left + 1,
                    info.srWindow.Bottom - info.srWindow.Top + 1, info.dwSize.X, info.dwSize.Y);
            fflush(lf);
            fclose(lf);
        }
        fprintf(stderr, "platform: sr=%dx%d dw=%dx%d\n", info.srWindow.Right - info.srWindow.Left + 1,
                info.srWindow.Bottom - info.srWindow.Top + 1, info.dwSize.X, info.dwSize.Y);
    }
    *rows = info.dwSize.Y;
    *cols = info.dwSize.X;
#else
    struct winsize ws;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) != 0) return -1;
    if (ws.ws_row == 0 || ws.ws_col == 0) return -1;
    *rows = ws.ws_row;
    *cols = ws.ws_col;
#endif
    return (*rows > 0 && *cols > 0) ? 0 : -1;
}

/* yas_format_time: rend time_t sous forme locale "YYYY-MM-DD HH:MM:SS"
 * dans buf. Retourne le nombre d'octets écrits, ou 0 en cas d'erreur.
 * dst est toujours NUL-terminé. */
int yas_format_time(time_t t, char *buf, size_t n) {
    struct tm tm;
#ifdef _WIN32
    const struct tm *ptm = localtime(&t);
    if (!ptm) {
        buf[0] = '\0';
        return 0;
    }
    tm = *ptm;
#else
    if (localtime_r(&t, &tm) == NULL) {
        buf[0] = '\0';
        return 0;
    }
#endif
    size_t r = strftime(buf, n, "%Y-%m-%d %H:%M:%S", &tm);
    return (int)r;
}
