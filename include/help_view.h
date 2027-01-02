/*
 * @file    help_view.h
 * @brief   Fenêtre d'aide : liste des raccourcis et taille du terminal.
 * @project yas - ncurses file browser
 * @date    2026-12-30
 */
#ifndef HELP_VIEW_H
#define HELP_VIEW_H

#include "view.h"

/* Fenêtre d'aide affichant la liste des raccourcis et la taille du terminal. */
typedef struct {
    View view;   /* fenêtre bordée avec titre "Aide" */
    int visible; /* 1 si l'aide est affichée, 0 sinon */
} HelpView;

/* help_view_create: crée la fenêtre d'aide à la géométrie donnée. */
void help_view_create(HelpView *hv, int h, int w, int y, int x);

/* help_view_destroy: détruit la fenêtre d'aide. */
void help_view_destroy(HelpView *hv);

/* help_view_resize: recrée la fenêtre à une nouvelle géométrie. */
void help_view_resize(HelpView *hv, int h, int w, int y, int x);

/* help_view_show: rend l'aide visible. */
void help_view_show(HelpView *hv);

/* help_view_hide: rend l'aide invisible. */
void help_view_hide(HelpView *hv);

/* help_view_is_visible: retourne 1 si l'aide est visible. */
int help_view_is_visible(const HelpView *hv);

/* help_view_toggle: bascule la visibilité de l'aide. */
void help_view_toggle(HelpView *hv);

/* help_view_render: dessine l'aide (raccourcis + taille) si visible. */
void help_view_render(HelpView *hv, int rows, int cols);

#endif /* HELP_VIEW_H */
