#ifndef REPL89_TEST_H
#define REPL89_TEST_H

#include <stddef.h>
#include <sys/ioctl.h>
#include <sys/types.h>
#include <termios.h>

#include "../include/repl89.h"

/* Test-only hooks for librepl89. Never installed; test builds only. The
 * implementations live in the library sources (repl89_priv_mem.c,
 * repl89_priv_tty.c). */

/* Replace the allocation functions; reset restores the C library ones. */
void repl89_test_mem_set_hooks(void *(*alloc)(size_t),
                               void *(*grow)(void *, size_t),
                               void (*release)(void *));
void repl89_test_mem_reset_hooks(void);

/* Replace the terminal syscalls; reset restores the real ones. */
void repl89_test_tty_set_hooks(int (*getattr)(int, struct termios *),
                               int (*setattr)(int, int,
                                              const struct termios *),
                               int (*winsize)(int, struct winsize *),
                               ssize_t (*rd)(int, void *, size_t),
                               ssize_t (*wr)(int, const void *, size_t));
void repl89_test_tty_reset_hooks(void);

#endif /* REPL89_TEST_H */
