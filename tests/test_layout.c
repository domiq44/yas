/*
 * @file    test_layout.c
 * @brief   Unit tests for the layout geometry computation.
 * @project yas - ncurses file browser
 * @date    2026-11-29
 */
#include "layout.h"
#include "test.h"

/* test_layout_80x24: verify the split on a standard terminal. */
TEST(test_layout_80x24) {
  /* Given a standard 80x24 terminal */
  Layout l;

  /* When computing the layout */
  layout_compute(&l, 24, 80);

  /* Then the banner and the three views split the space as expected */
  CHECK_INT(l.banner_h, 1);
  CHECK_INT(l.left_w, 32); /* 80 * 2 / 5 */
  CHECK_INT(l.right_w, 48);
  CHECK_INT(l.rtop_h, 7); /* (24 - 1) / 3 */
  CHECK_INT(l.rbot_h, 16);
}

/* test_layout_zero_size_is_safe: verify a zero-size terminal is handled. */
TEST(test_layout_zero_size_is_safe) {
  /* Given a terminal that reports a zero size */
  Layout l;

  /* When computing the layout */
  layout_compute(&l, 0, 0);

  /* Then every dimension stays positive and the left view fits */
  CHECK(l.left_w >= 1);
  CHECK(l.right_w >= 1);
  CHECK(l.rtop_h >= 1);
  CHECK(l.rbot_h >= 1);
  CHECK(l.left_w <= l.cols);
}

/* test_layout_tiny_is_safe: verify a 1x1 terminal is handled. */
TEST(test_layout_tiny_is_safe) {
  /* Given a 1x1 terminal */
  Layout l;

  /* When computing the layout */
  layout_compute(&l, 1, 1);

  /* Then every dimension stays positive */
  CHECK(l.left_w >= 1);
  CHECK(l.right_w >= 1);
  CHECK(l.rtop_h >= 1);
  CHECK(l.rbot_h >= 1);
}

/* main: run all layout tests. */
int main(void) {
  RUN(test_layout_80x24);
  RUN(test_layout_zero_size_is_safe);
  RUN(test_layout_tiny_is_safe);
  TEST_MAIN();
}