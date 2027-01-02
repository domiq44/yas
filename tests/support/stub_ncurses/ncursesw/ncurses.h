/* Faux en-tête ncursesw pour les tests d'affichage yas.
 * Redirige vers le stub ncurses_stub.h afin d'éviter de lier la vraie
 * bibliothèque ncurses dans les tests unitaires (conformément à AGENTS.md).
 * Ce fichier doit être placé en premier dans l'ordre des -I pour les tests ui. */

#ifndef NCURSES_W_NCURSES_H_STUB
#define NCURSES_W_NCURSES_H_STUB

#include "../ncurses_stub.h"

#endif /* NCURSES_W_NCURSES_H_STUB */
