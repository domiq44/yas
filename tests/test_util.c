/*
 * @file    test_util.c
 * @brief   Unit tests for the util formatting helpers.
 * @project yas - ncurses file browser
 * @date    2026-11-29
 */
#include "test.h"
#include "util.h"

/* test_human_size_zero: format zero bytes. */
TEST(test_human_size_zero) {
  /* Given a human readable buffer */
  char b[16];

  /* When formatting zero bytes */
  util_human_size(0, b, sizeof b);

  /* Then it is rendered as "0.0B" */
  CHECK_STR(b, "0.0B");
}

/* test_human_size_bytes: format a sub-kilobyte count. */
TEST(test_human_size_bytes) {
  /* Given a human readable buffer */
  char b[16];

  /* When formatting 512 bytes */
  util_human_size(512, b, sizeof b);

  /* Then it is rendered in bytes */
  CHECK_STR(b, "512.0B");
}

/* test_human_size_kilobytes: format an exact kilobyte count. */
TEST(test_human_size_kilobytes) {
  /* Given a human readable buffer */
  char b[16];

  /* When formatting 1024 bytes */
  util_human_size(1024, b, sizeof b);

  /* Then it is rendered as "1.0K" */
  CHECK_STR(b, "1.0K");
}

/* test_human_size_rounding: format a fractional kilobyte count. */
TEST(test_human_size_rounding) {
  /* Given a human readable buffer */
  char b[16];

  /* When formatting 1536 bytes */
  util_human_size(1536, b, sizeof b);

  /* Then it is rendered as "1.5K" */
  CHECK_STR(b, "1.5K");
}

/* test_human_size_megabytes: format a megabyte count. */
TEST(test_human_size_megabytes) {
  /* Given a human readable buffer */
  char b[16];

  /* When formatting 1048576 bytes */
  util_human_size(1048576, b, sizeof b);

  /* Then it is rendered as "1.0M" */
  CHECK_STR(b, "1.0M");
}

/* test_format_time_length: verify the "YYYY-MM-DD HH:MM:SS" shape. */
TEST(test_format_time_length) {
  /* Given a buffer and a known time_t */
  char b[32];

  /* When formatting the epoch */
  util_format_time((time_t)0, b, sizeof b);

  /* Then the result has the "YYYY-MM-DD HH:MM:SS" shape */
  CHECK_INT(strlen(b), 19);
}

/* test_mem_available_nonempty: verify a non-empty memory string. */
TEST(test_mem_available_nonempty) {
  /* Given a buffer */
  char b[64];

  /* When querying the available memory */
  util_mem_available(b, sizeof b);

  /* Then a non-empty value is produced */
  CHECK(b[0] != '\0');
}

/* test_format_entry_line_file: a file line shows size and date/time. */
TEST(test_format_entry_line_file) {
  /* Given a file entry */
  char buf[128];

  /* When formatting its line with a name column of 20 */
  util_format_entry_line("a.txt", 5, 0, (time_t)0, buf, sizeof buf, 20);

  /* Then it shows the size (not "<dir>") and fills name_w + 30 chars */
  CHECK(strstr(buf, "5.0B") != NULL);
  CHECK(strstr(buf, "<dir>") == NULL);
  CHECK_INT(strlen(buf), 20 + 30);
}

/* test_format_entry_line_dir: a directory line shows "<dir>". */
TEST(test_format_entry_line_dir) {
  /* Given a directory entry */
  char buf[128];

  /* When formatting its line with a name column of 20 */
  util_format_entry_line("sub", 4096, 1, (time_t)0, buf, sizeof buf, 20);

  /* Then the size is replaced by "<dir>" and the width is unchanged */
  CHECK(strstr(buf, "<dir>") != NULL);
  CHECK_INT(strlen(buf), 20 + 30);
}

/* test_scroll_clamp_down: scrolling down increases the offset. */
TEST(test_scroll_clamp_down) {
  /* Given a scroll offset of 5 */
  /* When scrolling down by 3 */
  int next = util_scroll_clamp(5, 3);

  /* Then the offset is 8 */
  CHECK_INT(next, 8);
}

/* test_scroll_clamp_up_floor: scrolling above the top clamps to 0. */
TEST(test_scroll_clamp_up_floor) {
  /* Given a scroll offset of 2 */
  /* When scrolling up by 5 */
  int next = util_scroll_clamp(2, -5);

  /* Then the offset is floored at 0 */
  CHECK_INT(next, 0);
}

/* test_scroll_clamp_at_zero: scrolling up at the top stays at 0. */
TEST(test_scroll_clamp_at_zero) {
  /* Given a scroll offset of 0 */
  /* When scrolling up by 1 */
  int next = util_scroll_clamp(0, -1);

  /* Then the offset stays 0 */
  CHECK_INT(next, 0);
}

/* test_hex_line_printable: a printable row shows hex and text zones. */
TEST(test_hex_line_printable) {
  /* Given 8 printable bytes at offset 0 */
  const unsigned char data[8] = {'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H'};
  char buf[256];

  /* When formatting the hex row */
  util_format_hex_line(data, 8, 0, buf, sizeof buf);

  /* Then it has the address, hex and text zones with the right separators */
  CHECK(strstr(buf, "00000000 \xe2\x80\x96 ") != NULL);
  CHECK(strstr(buf, "41 42 43 44 45 46 47 48 - ") != NULL);
  CHECK(strstr(buf, " | ABCDEFGH") != NULL);
  CHECK(strstr(buf, "  ") == NULL);
}

/* test_hex_line_nonprintable: non-printable bytes render as dots. */
TEST(test_hex_line_nonprintable) {
  /* Given a row with a non-printable byte */
  const unsigned char data[4] = {0x00, 0x01, 'X', 0xff};
  char buf[256];

  /* When formatting the hex row */
  util_format_hex_line(data, 4, 0, buf, sizeof buf);

  /* Then the text zone uses dots for non-printable bytes */
  CHECK(strstr(buf, "..X.") != NULL);
}

/* test_scrollbar_full: content fits, the thumb fills the track. */
TEST(test_scrollbar_full) {
  /* Given 5 items in a 10-row view */
  int thumb, pos;

  /* When computing the scrollbar */
  util_scrollbar(5, 10, 0, &thumb, &pos);

  /* Then the thumb fills the track at the top */
  CHECK_INT(thumb, 10);
  CHECK_INT(pos, 0);
}

/* test_scrollbar_top: a long list starts with a small thumb at the top. */
TEST(test_scrollbar_top) {
  /* Given 100 items in a 10-row view at the top */
  int thumb, pos;

  /* When computing the scrollbar */
  util_scrollbar(100, 10, 0, &thumb, &pos);

  /* Then the thumb is small and at the top */
  CHECK_INT(thumb, 1);
  CHECK_INT(pos, 0);
}

/* test_scrollbar_bottom: a long list scrolled to the end. */
TEST(test_scrollbar_bottom) {
  /* Given 100 items in a 10-row view scrolled to the end */
  int thumb, pos;

  /* When computing the scrollbar */
  util_scrollbar(100, 10, 90, &thumb, &pos);

  /* Then the thumb is at the bottom of the track */
  CHECK_INT(pos, 9);
}

/* test_scrollbar_chars_wide: wide mode selects Unicode shade glyphs. */
TEST(test_scrollbar_chars_wide) {
  /* Given wide mode */
  wchar_t track, thumb;

  /* When selecting the glyphs */
  util_scrollbar_chars(1, &track, &thumb);

  /* Then the shades U+2591 / U+2593 are used */
  CHECK_INT(track, 0x2591);
  CHECK_INT(thumb, 0x2593);
}

/* test_scrollbar_chars_narrow: narrow mode falls back to ASCII. */
TEST(test_scrollbar_chars_narrow) {
  /* Given narrow mode */
  wchar_t track, thumb;

  /* When selecting the glyphs */
  util_scrollbar_chars(0, &track, &thumb);

  /* Then '|' and '#' are used */
  CHECK_INT(track, L'|');
  CHECK_INT(thumb, L'#');
}

/* test_index_at_middle: a visible row maps to scroll + row. */
TEST(test_index_at_middle) {
  /* Given a list scrolled to 10 */
  /* When mapping visible row 3 of 100 items */
  int idx = util_index_at(10, 3, 100);

  /* Then the index is 13 */
  CHECK_INT(idx, 13);
}

/* test_index_at_out_of_range: a row past the end yields -1. */
TEST(test_index_at_out_of_range) {
  /* Given a 5-item list at the top */
  /* When mapping visible row 9 */
  int idx = util_index_at(0, 9, 5);

  /* Then the index is -1 */
  CHECK_INT(idx, -1);
}

/* test_click_action_select: clicking another row selects it. */
TEST(test_click_action_select) {
  /* Given selection 2 and a click on row 5 */
  /* When deciding the action */
  int act = util_click_action(2, 5);

  /* Then the row is selected */
  CHECK_INT(act, 0);
}

/* test_click_action_open: clicking the selected row opens it. */
TEST(test_click_action_open) {
  /* Given selection 2 and a click on row 2 */
  /* When deciding the action */
  int act = util_click_action(2, 2);

  /* Then the entry is opened */
  CHECK_INT(act, 1);
}

/* test_click_action_ignore: an invalid row is ignored. */
TEST(test_click_action_ignore) {
  /* Given selection 2 and a click outside the list (-1) */
  /* When deciding the action */
  int act = util_click_action(2, -1);

  /* Then nothing happens */
  CHECK_INT(act, 2);
}

/* main: run all util tests. */
int main(void) {
  RUN(test_human_size_zero);
  RUN(test_human_size_bytes);
  RUN(test_human_size_kilobytes);
  RUN(test_human_size_rounding);
  RUN(test_human_size_megabytes);
  RUN(test_format_time_length);
  RUN(test_mem_available_nonempty);
  RUN(test_format_entry_line_file);
  RUN(test_format_entry_line_dir);
  RUN(test_scroll_clamp_down);
  RUN(test_scroll_clamp_up_floor);
  RUN(test_scroll_clamp_at_zero);
  RUN(test_hex_line_printable);
  RUN(test_hex_line_nonprintable);
  RUN(test_scrollbar_full);
  RUN(test_scrollbar_top);
  RUN(test_scrollbar_bottom);
  RUN(test_scrollbar_chars_wide);
  RUN(test_scrollbar_chars_narrow);
  RUN(test_index_at_middle);
  RUN(test_index_at_out_of_range);
  RUN(test_click_action_select);
  RUN(test_click_action_open);
  RUN(test_click_action_ignore);
  TEST_MAIN();
}