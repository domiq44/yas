/*
 * @file    layout.c
 * @brief   Implementation of the geometry computation.
 * @project yas - ncurses file browser
 * @date    2026-11-29
 */
#include "layout.h"

/* layout_compute: split rows/cols into the banner, the three views and the
 * one-line status footer (all dims >= 1). */
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
void layout_compute(Layout *l, int rows, int cols) {
    /* Guard against terminals that report a null/zero size: every
     * dimension must stay >= 1 so newwin() never fails. */
    if (rows < 1) rows = 1;
    if (cols < 1) cols = 1;

    l->rows = rows;
    l->cols = cols;

    /* One top line for the banner and one bottom line for the status footer;
     * the views share the rest. */
    l->banner_h = 1;
    l->footer_h = 1;
    int usable = rows - l->banner_h - l->footer_h;
    if (usable < 1) usable = 1;

    int left_w = cols * 2 / 5;
    if (left_w < 1) left_w = 1;
    if (left_w > cols) left_w = cols;
    l->left_w = left_w;

    int right_w = cols - left_w;
    if (right_w < 1) right_w = 1;
    l->right_w = right_w;

    int rtop_h = usable / 3;
    if (rtop_h < 1) rtop_h = 1;
    l->rtop_h = rtop_h;

    int rbot_h = usable - rtop_h;
    if (rbot_h < 1) rbot_h = 1;
    l->rbot_h = rbot_h;
}
