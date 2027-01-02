/*
 * @file    app.h
 * @brief   Application entry point (orchestration + event loop).
 * @project yas - ncurses file browser
 * @date    2026-11-29
 */
#ifndef APP_H
#define APP_H

/* app_run: run the yas application for `dir` (NULL/"." -> current dir). */
int app_run(const char *dir);

#endif /* APP_H */
