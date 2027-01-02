/*
 * @file    realloc_fail.h
 * @brief   Test hooks to make realloc fail after N calls.
 * @project yas - ncurses file browser
 * @date    2026-12-30
 */
#ifndef REALLOC_FAIL_H
#define REALLOC_FAIL_H

#include <stddef.h>

/* Enable failing the `call`-th wrapped realloc call (1-based). */
void realloc_fail_enable(int call);

/* Enable failing the `call`-th wrapped realloc with the given new size. */
void realloc_fail_enable_new_size(size_t new_size, int call);

/* Re-enable normal realloc behaviour. */
void realloc_fail_disable(void);

#endif /* REALLOC_FAIL_H */
