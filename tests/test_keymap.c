/*
 * @file    test_keymap.c
 * @brief   Unit tests for the escape-sequence decoder.
 * @project yas - ncurses file browser
 * @date    2026-11-29
 */
#include "keymap.h"
#include "test.h"

/* test_decode_lone_esc: no byte after ESC means a quit. */
TEST(test_decode_lone_esc) {
  /* Given an empty sequence (lone ESC) */
  int seq[1] = {0};

  /* When decoding it */
  KeyAction a = keymap_decode(seq, 0);

  /* Then it is a quit action */
  CHECK_INT(a, KEYACT_ESC);
}

/* test_decode_down_normal: ESC [ B is "down" (normal mode). */
TEST(test_decode_down_normal) {
  /* Given the normal-mode down sequence after ESC */
  int seq[] = {'[', 'B'};

  /* When decoding it */
  KeyAction a = keymap_decode(seq, 2);

  /* Then it is the down action */
  CHECK_INT(a, KEYACT_DOWN);
}

/* test_decode_up_application: ESC O A is "up" (application mode). */
TEST(test_decode_up_application) {
  /* Given the application-mode up sequence after ESC */
  int seq[] = {'O', 'A'};

  /* When decoding it */
  KeyAction a = keymap_decode(seq, 2);

  /* Then it is the up action */
  CHECK_INT(a, KEYACT_UP);
}

/* test_decode_left_right: ESC [ D / ESC [ C are left / right. */
TEST(test_decode_left_right) {
  /* Given the left and right sequences after ESC */
  int left[] = {'[', 'D'};
  int right[] = {'[', 'C'};

  /* When decoding them */
  KeyAction al = keymap_decode(left, 2);
  KeyAction ar = keymap_decode(right, 2);

  /* Then they map to left and right */
  CHECK_INT(al, KEYACT_LEFT);
  CHECK_INT(ar, KEYACT_RIGHT);
}

/* test_decode_home_end: ESC [ H / ESC [ F are home / end. */
TEST(test_decode_home_end) {
  /* Given the home and end sequences after ESC */
  int home[] = {'[', 'H'};
  int end[] = {'[', 'F'};

  /* When decoding them */
  KeyAction ah = keymap_decode(home, 2);
  KeyAction ae = keymap_decode(end, 2);

  /* Then they map to home and end */
  CHECK_INT(ah, KEYACT_HOME);
  CHECK_INT(ae, KEYACT_END);
}

/* test_decode_page_keys: ESC [ 5 ~ / ESC [ 6 ~ are page up / down. */
TEST(test_decode_page_keys) {
  /* Given the page-up and page-down sequences after ESC */
  int pgup[] = {'[', '5', '~'};
  int pgdn[] = {'[', '6', '~'};

  /* When decoding them */
  KeyAction au = keymap_decode(pgup, 3);
  KeyAction ad = keymap_decode(pgdn, 3);

  /* Then they map to page up and page down */
  CHECK_INT(au, KEYACT_PPAGE);
  CHECK_INT(ad, KEYACT_NPAGE);
}

/* test_decode_unknown: an unknown CSI sequence yields no action. */
TEST(test_decode_unknown) {
  /* Given an unknown sequence after ESC */
  int seq[] = {'[', 'Z'};

  /* When decoding it */
  KeyAction a = keymap_decode(seq, 2);

  /* Then no action is produced */
  CHECK_INT(a, KEYACT_NONE);
}

/* test_from_char_enter_lf: a line feed is an ENTER action. */
TEST(test_from_char_enter_lf) {
  /* Given a line-feed character */
  /* When decoding it */
  KeyAction a = keymap_from_char('\n');

  /* Then it is an ENTER action */
  CHECK_INT(a, KEYACT_ENTER);
}

/* test_from_char_enter_cr: a carriage return is an ENTER action. */
TEST(test_from_char_enter_cr) {
  /* Given a carriage-return character */
  /* When decoding it */
  KeyAction a = keymap_from_char('\r');

  /* Then it is an ENTER action */
  CHECK_INT(a, KEYACT_ENTER);
}

/* test_from_char_other: a plain letter yields no action. */
TEST(test_from_char_other) {
  /* Given a plain letter */
  /* When decoding it */
  KeyAction a = keymap_from_char('x');

  /* Then no action is produced */
  CHECK_INT(a, KEYACT_NONE);
}

/* test_from_char_quit: 'q' no longer produces a quit action. */
TEST(test_from_char_quit) {
  /* Given the letter 'q' */
  /* When decoding it */
  KeyAction a = keymap_from_char('q');

  /* Then no action is produced (quit is ESC-only) */
  CHECK_INT(a, KEYACT_NONE);
}

/* test_alt_h: ALT+H (ESC 'h') switches to hex mode. */
TEST(test_alt_h) {
  /* Given the ALT+H sequence after ESC */
  int seq[] = {'h'};

  /* When decoding it */
  KeyAction a = keymap_decode(seq, 1);

  /* Then it is the hex action */
  CHECK_INT(a, KEYACT_HEX);
}

/* test_alt_t: ALT+T (ESC 't') switches to text mode. */
TEST(test_alt_t) {
  /* Given the ALT+T sequence after ESC */
  int seq[] = {'t'};

  /* When decoding it */
  KeyAction a = keymap_decode(seq, 1);

  /* Then it is the text action */
  CHECK_INT(a, KEYACT_TEXT);
}

/* test_decode_f12: ESC [ 24 ~ is F12 (mouse toggle). */
TEST(test_decode_f12) {
  /* Given the F12 sequence after ESC */
  int seq[] = {'[', '2', '4', '~'};

  /* When decoding it */
  KeyAction a = keymap_decode(seq, 4);

  /* Then it is the mouse toggle action */
  CHECK_INT(a, KEYACT_MOUSE_TOGGLE);
}

/* test_decode_f7: ESC [ 18 ~ is F7 (sort by name). */
TEST(test_decode_f7) {
  /* Given the F7 sequence after ESC */
  int seq[] = {'[', '1', '8', '~'};

  /* When decoding it */
  KeyAction a = keymap_decode(seq, 4);

  /* Then it is the sort-by-name action */
  CHECK_INT(a, KEYACT_SORT_NAME);
}

/* test_decode_f8: ESC [ 19 ~ is F8 (sort by extension). */
TEST(test_decode_f8) {
  /* Given the F8 sequence after ESC */
  int seq[] = {'[', '1', '9', '~'};

  /* When decoding it */
  KeyAction a = keymap_decode(seq, 4);

  /* Then it is the sort-by-extension action */
  CHECK_INT(a, KEYACT_SORT_EXT);
}

/* test_decode_f9: ESC [ 20 ~ is F9 (sort by size). */
TEST(test_decode_f9) {
  /* Given the F9 sequence after ESC */
  int seq[] = {'[', '2', '0', '~'};

  /* When decoding it */
  KeyAction a = keymap_decode(seq, 4);

  /* Then it is the sort-by-size action */
  CHECK_INT(a, KEYACT_SORT_SIZE);
}

/* test_from_char_date_d: 'd' is SORT_DATE. */
TEST(test_from_char_date_d) {
  /* Given the letter d */
  /* When decoding it */
  KeyAction a = keymap_from_char('d');

  /* Then it is the sort-by-date action */
  CHECK_INT(a, KEYACT_SORT_DATE);
}

/* test_from_char_date_D: 'D' is SORT_DATE. */
TEST(test_from_char_date_D) {
  /* Given the letter D */
  /* When decoding it */
  KeyAction a = keymap_from_char('D');

  /* Then it is the sort-by-date action */
  CHECK_INT(a, KEYACT_SORT_DATE);
}

/* main: run all keymap tests. */
int main(void) {
  RUN(test_decode_lone_esc);
  RUN(test_decode_down_normal);
  RUN(test_decode_up_application);
  RUN(test_decode_left_right);
  RUN(test_decode_home_end);
  RUN(test_decode_page_keys);
  RUN(test_decode_unknown);
  RUN(test_from_char_enter_lf);
  RUN(test_from_char_enter_cr);
  RUN(test_from_char_date_d);
  RUN(test_from_char_date_D);
  RUN(test_from_char_other);
  RUN(test_from_char_quit);
  RUN(test_alt_h);
  RUN(test_alt_t);
  RUN(test_decode_f7);
  RUN(test_decode_f8);
  RUN(test_decode_f9);
  RUN(test_decode_f12);
  TEST_MAIN();
}