/*
 * @file    keymap.c
 * @brief   Implementation of the escape-sequence decoder.
 * @project yas - ncurses file browser
 * @date    2026-11-29
 */
#include "keymap.h"

/* keymap_decode: map the post-ESC bytes to a KeyAction (pure). */
KeyAction keymap_decode(const int *seq, int len) {
  if (len <= 0)
    return KEYACT_ESC; /* lone ESC */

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

  /* CSI with a numeric parameter and a trailing '~': ESC [ 5 ~, ESC [ 6 ~, ESC [ 24 ~ (F12),
   * ESC [ 18 ~ (F7), ESC [ 19 ~ (F8), ESC [ 20 ~ (F9), ESC [ 21 ~ (F10). */
  if (c0 == '[' && len >= 3) {
    if (seq[1] == '5' && seq[2] == '~')
      return KEYACT_PPAGE;
    if (seq[1] == '6' && seq[2] == '~')
      return KEYACT_NPAGE;
    if (seq[1] == '2' && seq[2] == '4' && len >= 4 && seq[3] == '~')
      return KEYACT_MOUSE_TOGGLE; /* F12 */
    if (len >= 4 && seq[len - 1] == '~') {
      int num = 0;
      for (int i = 1; i < len - 1; i++) {
        if (seq[i] < '0' || seq[i] > '9') {
          num = -1;
          break;
        }
        num = num * 10 + (seq[i] - '0');
      }
      if (num >= 0) {
        switch (num) {
        case 18:
          return KEYACT_SORT_NAME;  /* F7 */
        case 19:
          return KEYACT_SORT_EXT;   /* F8 */
        case 20:
          return KEYACT_SORT_SIZE;  /* F9 */
        default:
          break;
        }
      }
    }
  }

  /* ALT+letter arrives as ESC followed by the letter. */
  if (len == 1) {
    if (seq[0] == 'h' || seq[0] == 'H')
      return KEYACT_HEX;
    if (seq[0] == 't' || seq[0] == 'T')
      return KEYACT_TEXT;
  }

  return KEYACT_NONE;
}

/* keymap_from_char: map a plain character to an action
 * ('d'/'D' -> SORT_DATE, '\n'/'\r' -> ENTER, else NONE). */
KeyAction keymap_from_char(int ch) {
  if (ch == 'd' || ch == 'D')
    return KEYACT_SORT_DATE;
  if (ch == '\n' || ch == '\r')
    return KEYACT_ENTER;
  return KEYACT_NONE;
}