/* repl89_history_ext.c - extended history controls. */

#include "repl89_priv.h"
#include <stddef.h>
#include "repl89.h"

#include <repl89/history.h>

repl89_status repl89_history_add(repl89 *r, const char *text, size_t len)
{
    repl89_status err;

    err = repl89_priv_hist_add(&r->hist, text, len);
    return err;
}

void repl89_history_clear(repl89 *r)
{
    repl89_priv_hist_clear(&r->hist);
}
