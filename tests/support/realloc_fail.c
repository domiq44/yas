/*
 * @file    realloc_fail.c
 * @brief   Test wrapper that fails realloc after a configured call count.
 * @project yas - ncurses file browser
 * @date    2026-12-30
 */
#include "realloc_fail.h"

#include <stddef.h>

static int enabled;
static int target_call;
static int call_count;

static int size_enabled;
static size_t size_new;
static int size_target;
static int size_count;

/* realloc_fail_enable: arm failure for the call-th wrapped realloc. */
void realloc_fail_enable(int call) {
    enabled = 1;
    target_call = call;
    call_count = 0;
}

/* realloc_fail_enable_new_size: arm failure for the call-th realloc whose
 * new size matches `new_size`. The wrapper disarms itself after the failure. */
void realloc_fail_enable_new_size(size_t new_size, int call) {
    size_enabled = 1;
    size_new = new_size;
    size_target = call;
    size_count = 0;
}

/* realloc_fail_disable: restore normal realloc behaviour. */
void realloc_fail_disable(void) {
    enabled = 0;
    size_enabled = 0;
}

void *__real_realloc(void *ptr, size_t size);

/* __wrap_realloc: call the real realloc, or fail when armed. */
void *__wrap_realloc(void *ptr, size_t size) {
    if (size_enabled) {
        if (size == size_new) {
            size_count++;
            if (size_count == size_target) {
                size_enabled = 0;
                return NULL;
            }
        }
    } else if (enabled) {
        call_count++;
        if (call_count == target_call) return NULL;
    }
    return __real_realloc(ptr, size);
}
