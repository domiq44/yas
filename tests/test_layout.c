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

    /* Then the banner and footer are one line each, the columns split
     * 2/5-3/5, and the rows share the space left by the chrome */
    CHECK_INT(l.banner_h, 1);
    CHECK_INT(l.footer_h, 1);
    CHECK_INT(l.left_w, 80 * 2 / 5);
    CHECK_INT(l.right_w, 80 - l.left_w);

    const int usable = 24 - l.banner_h - l.footer_h;
    CHECK_INT(l.rtop_h, usable / 3);
    CHECK_INT(l.rbot_h, usable - l.rtop_h);
}

/* test_layout_minimum_rows: three rows leave one usable row and clamp. */
TEST(test_layout_minimum_rows) {
    /* Given a 3x80 terminal (banner + footer leave one usable row) */
    Layout l;

    /* When computing the layout */
    layout_compute(&l, 3, 80);

    /* Then every view stays at least one row tall */
    CHECK_INT(l.banner_h, 1);
    CHECK_INT(l.footer_h, 1);
    CHECK_INT(l.rtop_h, 1);
    CHECK_INT(l.rbot_h, 1);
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
    RUN(test_layout_minimum_rows);
    RUN(test_layout_zero_size_is_safe);
    RUN(test_layout_tiny_is_safe);
    TEST_MAIN();
}
