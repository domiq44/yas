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
    const int seq[1] = {0};

    /* When decoding it */
    KeyAction a = keymap_decode(seq, 0);

    /* Then it is a quit action */
    CHECK_INT(a, KEYACT_ESC);
}

/* test_decode_down_normal: ESC [ B is "down" (normal mode). */
TEST(test_decode_down_normal) {
    /* Given the normal-mode down sequence after ESC */
    const int seq[] = {'[', 'B'};

    /* When decoding it */
    KeyAction a = keymap_decode(seq, 2);

    /* Then it is the down action */
    CHECK_INT(a, KEYACT_DOWN);
}

/* test_decode_up_application: ESC O A is "up" (application mode). */
TEST(test_decode_up_application) {
    /* Given the application-mode up sequence after ESC */
    const int seq[] = {'O', 'A'};

    /* When decoding it */
    KeyAction a = keymap_decode(seq, 2);

    /* Then it is the up action */
    CHECK_INT(a, KEYACT_UP);
}

/* test_decode_left_right: ESC [ D / ESC [ C are left / right. */
TEST(test_decode_left_right) {
    /* Given the left and right sequences after ESC */
    const int left[] = {'[', 'D'};
    const int right[] = {'[', 'C'};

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
    const int home[] = {'[', 'H'};
    const int end[] = {'[', 'F'};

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
    const int pgup[] = {'[', '5', '~'};
    const int pgdn[] = {'[', '6', '~'};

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
    const int seq[] = {'[', 'Z'};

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

/* test_from_char_other: an unrelated plain letter yields no action. */
TEST(test_from_char_other) {
    /* Given an unrelated letter */
    /* When decoding it */
    KeyAction a = keymap_from_char('x');

    /* Then no action is produced */
    CHECK_INT(a, KEYACT_NONE);
}

/* test_from_char_quit: 'q'/'Q' produces ESC/quit (alternative to ESC key). */
TEST(test_from_char_quit) {
    /* Given the letter 'q' */
    /* When decoding it */
    KeyAction a = keymap_from_char('q');

    /* Then it is the ESC/quit action */
    CHECK_INT(a, KEYACT_ESC);
}

/* test_from_char_quit_upper: 'Q' produces ESC/quit. */
TEST(test_from_char_quit_upper) {
    /* Given the letter 'Q' */
    /* When decoding it */
    KeyAction a = keymap_from_char('Q');

    /* Then it is the ESC/quit action */
    CHECK_INT(a, KEYACT_ESC);
}

/* test_from_char_nav: navigation letters map to actions. */
TEST(test_from_char_nav) {
    /* Given navigation letters */
    /* When decoding them */
    KeyAction up = keymap_from_char('k');
    KeyAction down = keymap_from_char('j');
    KeyAction pup = keymap_from_char('b');
    KeyAction pdn = keymap_from_char(' ');
    KeyAction home = keymap_from_char('g');
    KeyAction end = keymap_from_char('G');

    /* Then they map to the corresponding actions */
    CHECK_INT(up, KEYACT_UP);
    CHECK_INT(down, KEYACT_DOWN);
    CHECK_INT(pup, KEYACT_PPAGE);
    CHECK_INT(pdn, KEYACT_NPAGE);
    CHECK_INT(home, KEYACT_HOME);
    CHECK_INT(end, KEYACT_END);
}

/* test_from_char_page_f: f/F are the page-down mnemonic. */
TEST(test_from_char_page_f) {
    /* Given the page-down key f and its uppercase */
    /* When decoding them */
    KeyAction lower = keymap_from_char('f');
    KeyAction upper = keymap_from_char('F');

    /* Then both request a page down */
    CHECK_INT(lower, KEYACT_NPAGE);
    CHECK_INT(upper, KEYACT_NPAGE);
}

/* test_from_char_actions: action letters map to actions. */
TEST(test_from_char_actions) {
    /* Given action letters */
    /* When decoding them */
    KeyAction hex = keymap_from_char('h');
    KeyAction text = keymap_from_char('t');
    KeyAction help = keymap_from_char('?');
    KeyAction quit = keymap_from_char('q');

    /* Then they map to the corresponding actions */
    CHECK_INT(hex, KEYACT_HEX);
    CHECK_INT(text, KEYACT_TEXT);
    CHECK_INT(help, KEYACT_HELP);
    CHECK_INT(quit, KEYACT_ESC);
}

/* test_from_char_sort: sort letters map to actions. */
TEST(test_from_char_sort) {
    /* Given sort letters */
    /* When decoding them */
    KeyAction name = keymap_from_char('n');
    KeyAction ext = keymap_from_char('e');
    KeyAction size = keymap_from_char('s');
    KeyAction date = keymap_from_char('d');

    /* Then they map to the corresponding sort actions */
    CHECK_INT(name, KEYACT_SORT_NAME);
    CHECK_INT(ext, KEYACT_SORT_EXT);
    CHECK_INT(size, KEYACT_SORT_SIZE);
    CHECK_INT(date, KEYACT_SORT_DATE);
}

/* test_from_char_uppercase: uppercase letters work too. */
TEST(test_from_char_uppercase) {
    /* Given uppercase navigation/action letters */
    /* When decoding them */
    KeyAction up = keymap_from_char('K');
    KeyAction down = keymap_from_char('J');
    KeyAction hex = keymap_from_char('H');
    KeyAction name = keymap_from_char('N');

    /* Then they map to the same actions as lowercase */
    CHECK_INT(up, KEYACT_UP);
    CHECK_INT(down, KEYACT_DOWN);
    CHECK_INT(hex, KEYACT_HEX);
    CHECK_INT(name, KEYACT_SORT_NAME);
}

/* test_from_char_alt_h: ALT+H (ESC 'h') switches to hex mode. */
TEST(test_alt_h) {
    /* Given the ALT+H sequence after ESC */
    const int seq[] = {'h'};

    /* When decoding it */
    KeyAction a = keymap_decode(seq, 1);

    /* Then it is the hex action */
    CHECK_INT(a, KEYACT_HEX);
}

/* test_alt_t: ALT+T (ESC 't') switches to text mode. */
TEST(test_alt_t) {
    /* Given the ALT+T sequence after ESC */
    const int seq[] = {'t'};

    /* When decoding it */
    KeyAction a = keymap_decode(seq, 1);

    /* Then it is the text action */
    CHECK_INT(a, KEYACT_TEXT);
}

/* test_from_char_mouse: 'm'/'M' toggles mouse (was F12). */
TEST(test_from_char_mouse) {
    /* Given the letter 'm' */
    /* When decoding it */
    KeyAction a = keymap_from_char('m');

    /* Then it is the mouse toggle action */
    CHECK_INT(a, KEYACT_MOUSE_TOGGLE);
}

/* test_from_char_mouse_upper: 'M' toggles mouse. */
TEST(test_from_char_mouse_upper) {
    /* Given the letter 'M' */
    /* When decoding it */
    KeyAction a = keymap_from_char('M');

    /* Then it is the mouse toggle action */
    CHECK_INT(a, KEYACT_MOUSE_TOGGLE);
}

/* test_from_char_redraw: Ctrl-L redraws the screen. */
TEST(test_from_char_redraw) {
    /* Given the Ctrl-L control character */
    /* When decoding it */
    KeyAction a = keymap_from_char('\f');

    /* Then it is the resize/redraw action */
    CHECK_INT(a, KEYACT_RESIZE);
}

/* test_decode_page_only: only page up/down remain as CSI sequences (no F-keys). */
TEST(test_decode_page_only) {
    /* Given page up / down CSI sequences */
    const int pgup[] = {'[', '5', '~'};
    const int pgdn[] = {'[', '6', '~'};

    /* When decoding them */
    KeyAction au = keymap_decode(pgup, 3);
    KeyAction ad = keymap_decode(pgdn, 3);

    /* Then they map to page up / down (F-keys are gone) */
    CHECK_INT(au, KEYACT_PPAGE);
    CHECK_INT(ad, KEYACT_NPAGE);
}

/* test_decode_fkey_unknown: a former F-key sequence now yields no action. */
TEST(test_decode_fkey_unknown) {
    /* Given an old F-key sequence (e.g. F7) */
    const int seq[] = {'[', '1', '8', '~'};

    /* When decoding it */
    KeyAction a = keymap_decode(seq, 4);

    /* Then no action is produced (F-keys removed) */
    CHECK_INT(a, KEYACT_NONE);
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
    RUN(test_from_char_other);
    RUN(test_from_char_quit);
    RUN(test_from_char_quit_upper);
    RUN(test_from_char_nav);
    RUN(test_from_char_page_f);
    RUN(test_from_char_actions);
    RUN(test_from_char_sort);
    RUN(test_from_char_uppercase);
    RUN(test_from_char_mouse);
    RUN(test_from_char_mouse_upper);
    RUN(test_from_char_redraw);
    RUN(test_alt_h);
    RUN(test_alt_t);
    RUN(test_decode_page_only);
    RUN(test_decode_fkey_unknown);
    TEST_MAIN();
}
