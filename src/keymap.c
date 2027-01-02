/*
 * @file    keymap.c
 * @brief   Implementation of the escape-sequence decoder.
 * @project yas - ncurses file browser
 * @date    2026-11-29
 */
#include "keymap.h"

/* keymap_decode: map the post-ESC bytes to a KeyAction (pure). */
KeyAction keymap_decode(const int *seq, int len) {
    if (len <= 0) return KEYACT_ESC; /* lone ESC */

    int c0 = seq[0];

    /* CSI / SS3 sequences: ESC [ A, ESC O A, ... */
    if ((c0 == '[' || c0 == 'O') && len >= 2) {
        switch (seq[1]) {
        case 'A':
            return KEYACT_UP;
        case 'B':
            return KEYACT_DOWN;
        case 'C':
            return KEYACT_RIGHT;
        case 'D':
            return KEYACT_LEFT;
        case 'H':
            return KEYACT_HOME;
        case 'F':
            return KEYACT_END;
        default:
            break;
        }
    }

    /* CSI with a numeric parameter and a trailing '~': ESC [ 5 ~ / ESC [ 6 ~
     * are page up / page down (navigation keys, NOT function keys). */
    if (c0 == '[' && len >= 3) {
        if (seq[1] == '5' && seq[2] == '~') return KEYACT_PPAGE;
        if (seq[1] == '6' && seq[2] == '~') return KEYACT_NPAGE;
    }

    /* ALT+letter arrives as ESC followed by the letter. */
    if (len == 1) {
        if (seq[0] == 'h' || seq[0] == 'H') return KEYACT_HEX;
        if (seq[0] == 't' || seq[0] == 'T') return KEYACT_TEXT;
    }

    return KEYACT_NONE;
}

/* keymap_from_char: map a plain character to an action
 * ('\n'/'\r' -> ENTER, 'q'/'Q' -> ESC/quit, 'k'/'j' -> UP/DOWN,
 * 'b'/' ' -> PPAGE/NPAGE, 'g'/'G' -> HOME/END,
 * 'h'/'t' -> HEX/TEXT, '?' -> HELP, 'm' -> MOUSE_TOGGLE,
 * Ctrl-L -> RESIZE/redraw, 'n'/'e'/'s'/'d' -> SORT_NAME/EXT/SIZE/DATE,
 * KEYACT_NONE otherwise). */
KeyAction keymap_from_char(int ch) {
    switch (ch) {
    case '\n':
    case '\r':
        return KEYACT_ENTER;
    case 'q':
    case 'Q':
        return KEYACT_ESC;
    case '\f':
        return KEYACT_RESIZE;
    case 'k':
    case 'K':
        return KEYACT_UP;
    case 'j':
    case 'J':
        return KEYACT_DOWN;
    case 'b':
    case 'B':
        return KEYACT_PPAGE;
    case ' ':
    case 'f':
    case 'F':
        return KEYACT_NPAGE;
    case 'g':
        return KEYACT_HOME;
    case 'G':
        return KEYACT_END;
    case 'h':
    case 'H':
        return KEYACT_HEX;
    case 't':
    case 'T':
        return KEYACT_TEXT;
    case 'm':
    case 'M':
        return KEYACT_MOUSE_TOGGLE;
    case '?':
        return KEYACT_HELP;
    case 'n':
    case 'N':
        return KEYACT_SORT_NAME;
    case 'e':
    case 'E':
        return KEYACT_SORT_EXT;
    case 's':
    case 'S':
        return KEYACT_SORT_SIZE;
    case 'd':
    case 'D':
        return KEYACT_SORT_DATE;
    default:
        return KEYACT_NONE;
    }
}
