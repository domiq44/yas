/*
 * @file    layout.h
 * @brief   Geometry computation for the three views.
 * @project yas - ncurses file browser
 * @date    2026-11-29
 */
#ifndef LAYOUT_H
#define LAYOUT_H

/* Computed geometry for the banner, the three views and the status footer. */
typedef struct {
    int rows;
    int cols;
    int banner_h;
    int footer_h;
    int left_w;
    int right_w;
    int rtop_h;
    int rbot_h;
} Layout;

/* layout_compute: compute the layout from the terminal dimensions. */
void layout_compute(Layout *l, int rows, int cols);

#endif /* LAYOUT_H */
