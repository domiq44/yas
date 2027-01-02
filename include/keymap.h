/*
 * @file    keymap.h
 * @brief   Decode raw escape sequences into navigation actions.
 * @project yas - ncurses file browser
 * @date    2026-11-29
 */
#ifndef KEYMAP_H
#define KEYMAP_H

/* A decoded keyboard action (ncurses-free, testable). */
typedef enum {
    KEYACT_NONE = 0,
    KEYACT_UP,
    KEYACT_DOWN,
    KEYACT_LEFT,
    KEYACT_RIGHT,
    KEYACT_PPAGE,
    KEYACT_NPAGE,
    KEYACT_HOME,
    KEYACT_END,
    KEYACT_ESC,
    KEYACT_ENTER,
    KEYACT_HEX,
    KEYACT_TEXT,
    KEYACT_RESIZE,
    KEYACT_TICK,
    KEYACT_MOUSE,
    KEYACT_MOUSE_TOGGLE,
    KEYACT_SORT_NAME,
    KEYACT_SORT_EXT,
    KEYACT_SORT_SIZE,
    KEYACT_SORT_DATE,
    KEYACT_HELP
} KeyAction;

/* keymap_decode: decode the bytes following an ESC byte into an action.
 * `seq[0..len-1]` are the characters after ESC; len == 0 means a lone ESC. */
KeyAction keymap_decode(const int *seq, int len);

/* keymap_from_char: map a plain character to an action
 * ('\n'/'\r' -> ENTER, 'q'/'Q' -> ESC, 'k'/'K' -> UP, 'j'/'J' -> DOWN,
 * 'b'/'B' -> PPAGE, ' '/f/F -> NPAGE, 'g' -> HOME, 'G' -> END,
 * 'h'/'H' -> HEX, 't'/'T' -> TEXT, 'm'/'M' -> MOUSE_TOGGLE, '?' -> HELP,
 * 'n'/'N' -> SORT_NAME, 'e'/'E' -> SORT_EXT, 's'/'S' -> SORT_SIZE,
 * 'd'/'D' -> SORT_DATE, KEYACT_NONE otherwise). */
KeyAction keymap_from_char(int ch);

#endif /* KEYMAP_H */
