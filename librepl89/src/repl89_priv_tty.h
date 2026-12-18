#ifndef REPL89_PRIV_TTY_H
#define REPL89_PRIV_TTY_H

#include <stddef.h>
#include <sys/ioctl.h>
#include <sys/types.h>
#include <termios.h>

#include "repl89_priv.h"

/* Enter raw mode on in_fd, enable bracketed paste on out_fd, and remember
   the previous termios state. Returns REPL89_ETTY when in_fd is not a tty. */
repl89_status repl89_priv_tty_enter(repl89_priv_tty *t, int in_fd, int out_fd);

/* Disable bracketed paste and restore the saved termios state. Safe to call
   when raw mode is not active. */
repl89_status repl89_priv_tty_leave(repl89_priv_tty *t);

/* Query TIOCGWINSZ on out_fd. Returns REPL89_EIO on failure. */
repl89_status repl89_priv_tty_size(repl89_priv_tty *t);

/* Write all bytes to out_fd. Returns 0 on success, -1 on error. */
int repl89_priv_tty_write(const repl89_priv_tty *t, const char *p, size_t n);

/* One read(2) from in_fd. */
ssize_t repl89_priv_tty_read(const repl89_priv_tty *t, char *p, size_t n);

#endif
