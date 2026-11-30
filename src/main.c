/*
 * @file    main.c
 * @brief   Program entry point: parse args and start the app.
 * @project yas - ncurses file browser
 * @date    2026-11-29
 */
#include "app.h"

/* main: run yas on argv[1] (or "."), returning the process exit code. */
int main(int argc, char **argv) {
  const char *dir = (argc > 1) ? argv[1] : ".";
  return app_run(dir);
}