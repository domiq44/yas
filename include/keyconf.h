/*
 * @file    keyconf.h
 * @brief   Mapping de touches configurables depuis ~/.config/yas/config.
 * @project yas - ncurses file browser
 * @date    2026-11-30
 */
#ifndef KEYCONF_H
#define KEYCONF_H

#include "keymap.h"

/* Table de mapping touche -> action (sans ncurses, testable). */
typedef struct {
    KeyAction simple[256];   /* par caractere simple ('d', '\n', ...) */
    KeyAction fkey[16];      /* par touche fonction F1..F15 */
    KeyAction escape;        /* par ESC seul */
    /* Sequences post-ESC configurees (ex: "[A", "[18~"). */
    char csi_seqs[8][16];
    KeyAction csi_actions[8];
    int csi_count;
} KeyMap;

/* keyconf_defaults: remplir `km` avec les mappings par défaut de yas. */
void keyconf_defaults(KeyMap *km);

/* keyconf_load: charger ~/.config/yas/config (section [keys]) et surcharger
 * les mappings par défaut. Retourne 0 si succes, -1 sinon. */
int keyconf_load(KeyMap *km);

/* keyconf_lookup_simple: action configuree pour le caractere `ch`,
 * ou KEYACT_NONE si non redefinie. */
KeyAction keyconf_lookup_simple(const KeyMap *km, int ch);

/* keyconf_lookup_fkey: action configuree pour F(`n`), ou KEYACT_NONE. */
KeyAction keyconf_lookup_fkey(const KeyMap *km, int n);

/* keyconf_lookup_escape: action configuree pour ESC seul, ou KEYACT_NONE. */
KeyAction keyconf_lookup_escape(const KeyMap *km);

/* keyconf_lookup_csi: action configuree pour la sequence post-ESC `seq`,
 * ou KEYACT_NONE si non redefinie. */
KeyAction keyconf_lookup_csi(const KeyMap *km, const char *seq);

/* keyconf_create_default: ecrire un yas.cfg par défaut avec toutes les
 * touches documentées (tri, viewer texte/hex, quit) si le fichier
 * n'existe pas encore. Retourne 0 si succes, -1 sinon. */
int keyconf_create_default(void);

#endif /* KEYCONF_H */
