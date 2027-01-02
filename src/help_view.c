/*
 * @file    help_view.c
 * @brief   Implémentation de la fenêtre d'aide (raccourcis + taille).
 * @project yas - ncurses file browser
 * @date    2026-12-30
 */
#include "help_view.h"
#include "utf8_console.h"
#include "util.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

/* yas_add_utf8_str: écrit une chaîne UTF-8 à la position (y, x), convertie
 * vers la code page console sous Windows pour un affichage correct des
 * accents. Équivalent de mvwaddnstr avec conversion UTF-8. */
void yas_add_utf8_str(void *win, int y, int x, const char *utf8) {
    if (!utf8 || !win) return;
    char buf[512];
    int n = yas_utf8_to_console(utf8, buf, sizeof buf);
    if (n < 0) return;
    mvwaddnstr((WINDOW *)win, y, x, buf, n);
}

/* yas_print_utf8: formate et écrit du texte UTF-8 à (y, x), converti vers
 * la code page console sous Windows. Équivalent de mvwprintw avec
 * conversion UTF-8. */
void yas_print_utf8(void *win, int y, int x, const char *fmt, ...) {
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    yas_add_utf8_str(win, y, x, buf);
}

/* help_view_create: initialise la fenêtre d'aide (cachée par défaut). */
void help_view_create(HelpView *hv, int h, int w, int y, int x) {
    view_create(&hv->view, h, w, y, x);
    hv->visible = 0;
}

/* help_view_destroy: détruit la fenêtre d'aide. */
void help_view_destroy(HelpView *hv) {
    view_destroy(&hv->view);
    hv->visible = 0;
}

/* help_view_resize: recrée la fenêtre à une nouvelle géométrie. */
void help_view_resize(HelpView *hv, int h, int w, int y, int x) {
    view_destroy(&hv->view);
    view_create(&hv->view, h, w, y, x);
}

/* help_view_show: rend l'aide visible. */
void help_view_show(HelpView *hv) { hv->visible = 1; }

/* help_view_hide: rend l'aide invisible. */
void help_view_hide(HelpView *hv) { hv->visible = 0; }

/* help_view_is_visible: retourne 1 si l'aide est visible. */
int help_view_is_visible(const HelpView *hv) { return hv->visible; }

/* help_view_toggle: bascule la visibilité de l'aide. */
void help_view_toggle(HelpView *hv) { hv->visible = !hv->visible; }

/* help_view_render: dessine l'aide (raccourcis + taille) si visible. */
void help_view_render(HelpView *hv, int rows, int cols) {
    if (!hv->visible || !hv->view.win) return;

    view_draw_frame(&hv->view, "Aide");

    int inner_h = view_inner_height(&hv->view);
    int inner_w = view_inner_width(&hv->view);
    if (inner_h < 1 || inner_w < 1) return;

    struct {
        const char *key;
        const char *action;
    } kb_shortcuts[] = {
        {"Flèches ^v / k j", "Navigation liste / défilement contenu"},
        {"Page^ / b, Pagev / espace", "Défilement par page"},
        {"Home / g, End / G", "Première / dernière entrée"},
        {"n / e / s / d", "Tri par nom / extension / taille / date"},
        {"Entrée", "Ouvrir (dossier ou fichier plein écran)"},
        {"Échap / q", "Quitter plein écran → remonter → quitter"},
        {"Alt+H / h, Alt+T / t", "Basculer hexadécimal ↔ texte"},
        {"m", "Activer / désactiver la souris"},
        {"?", "Afficher / masquer cette aide"},
        {"Ctrl-L", "Redessiner l'écran"},
    };
    struct {
        const char *key;
        const char *action;
    } mouse_shortcuts[] = {
        {"Clic gauche", "Sélectionner une ligne"},
        {"Double-clic", "Ouvrir l'entrée sélectionnée"},
        {"Molette", "Défilement liste ou contenu"},
    };
    int nb_kb = (int)(sizeof(kb_shortcuts) / sizeof(kb_shortcuts[0]));
    int nb_mouse = (int)(sizeof(mouse_shortcuts) / sizeof(mouse_shortcuts[0]));

    int row = 1;
    int sep_row = inner_h - 2;  /* ligne du séparateur */
    int size_row = inner_h - 1; /* ligne de la taille du terminal */

    /* Colonne touche sur 26 caractères, tronquée si trop longue. */
    int key_w = 26;
    if (key_w > inner_w - 4) key_w = inner_w - 4;
    if (key_w < 1) key_w = 1;
    int act_x = key_w + 2;

    /* Section clavier. */
    wattron(hv->view.win, A_BOLD);
    yas_print_utf8(hv->view.win, row, 1, "%s", "Clavier :");
    wattroff(hv->view.win, A_BOLD);
    row++;
    for (int i = 0; i < nb_kb && row < sep_row; i++) {
        wattron(hv->view.win, A_BOLD);
        yas_print_utf8(hv->view.win, row, 1, "%.*s", key_w, kb_shortcuts[i].key);
        wattroff(hv->view.win, A_BOLD);
        yas_print_utf8(hv->view.win, row, act_x, "%s", kb_shortcuts[i].action);
        row++;
    }

    /* Section souris. */
    if (row + 1 < sep_row) {
        row++;
        wattron(hv->view.win, A_BOLD);
        yas_print_utf8(hv->view.win, row, 1, "%s", "Souris :");
        wattroff(hv->view.win, A_BOLD);
        row++;
        for (int i = 0; i < nb_mouse && row < sep_row; i++) {
            wattron(hv->view.win, A_BOLD);
            yas_print_utf8(hv->view.win, row, 1, "%.*s", key_w, mouse_shortcuts[i].key);
            wattroff(hv->view.win, A_BOLD);
            yas_print_utf8(hv->view.win, row, act_x, "%s", mouse_shortcuts[i].action);
            row++;
        }
    }

    /* Ligne de séparation entre les raccourcis et la taille. */
    if (sep_row > 0 && sep_row < inner_h) { mvwhline(hv->view.win, sep_row, 1, '-', inner_w - 2); }

    /* Taille du terminal en gras sur la dernière ligne intérieure. */
    char size_buf[64];
    snprintf(size_buf, sizeof(size_buf), "Taille terminal : %d x %d", cols, rows);
    int slen = (int)strlen(size_buf);
    if (slen > inner_w - 2) slen = inner_w - 2;
    if (slen < 1) slen = 1;

    wattron(hv->view.win, A_BOLD);
    yas_print_utf8(hv->view.win, size_row, 1, "%.*s", slen, size_buf);
    wattroff(hv->view.win, A_BOLD);
}
