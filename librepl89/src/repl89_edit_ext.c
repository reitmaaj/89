/* repl89_edit_ext.c - extended editing and presentation controls. */

#include "repl89_priv.h"
#include <stddef.h>
#include "repl89.h"
#include "repl89_priv_tty.h"

#include <repl89/edit.h>

repl89_status repl89_edit_submit(repl89 *r)
{
    repl89_status err;

    if (r->state != REPL89_ACTIVE)
    {
        return REPL89_ESTATE;
    }
    err = repl89_priv_session_end(r, 1);
    return err;
}

repl89_status repl89_edit_cancel(repl89 *r)
{
    repl89_status err;

    if (r->state != REPL89_ACTIVE)
    {
        return REPL89_ESTATE;
    }
    err = repl89_priv_session_end(r, 1);
    repl89_priv_edit_reset(&r->edit);
    return err;
}

repl89_status repl89_edit_insert(repl89 *r, const char *text, size_t len)
{
    repl89_status err;

    if (r->state != REPL89_ACTIVE)
    {
        return REPL89_ESTATE;
    }
    r->prefer_active = 0;
    err = repl89_priv_edit_insert(&r->edit, text, len);
    if (err != REPL89_OK)
    {
        return err;
    }
    err = repl89_priv_session_update(r, REPL89_PRIV_UPDATE_CONTENT);
    return err;
}

repl89_text repl89_edit_text_get(const repl89 *r)
{
    repl89_text t;

    t.data = r->edit.buf.data;
    t.len = r->edit.buf.len;
    return t;
}

repl89_status repl89_edit_resize(repl89 *r)
{
    unsigned int old_cols;
    unsigned int old_rows;
    repl89_status err;

    if (r->state != REPL89_ACTIVE)
    {
        return REPL89_ESTATE;
    }
    old_cols = r->tty.cols;
    old_rows = r->tty.rows;
    err = repl89_priv_tty_size(&r->tty);
    if (err != REPL89_OK)
    {
        return err;
    }
    if (r->tty.cols == old_cols)
    {
        if (r->tty.rows == old_rows)
        {
            return REPL89_OK;
        }
    }
    err = repl89_priv_session_update(r, REPL89_PRIV_UPDATE_RESIZE);
    return err;
}

repl89_status repl89_edit_hide(repl89 *r)
{
    repl89_status err;

    if (r->state != REPL89_ACTIVE)
    {
        return REPL89_ESTATE;
    }
    if (r->visible == 0)
    {
        return REPL89_ESTATE;
    }
    err = repl89_priv_session_clear(r);
    r->visible = 0;
    r->drawn = 0;
    return err;
}

repl89_status repl89_edit_show(repl89 *r)
{
    repl89_status err;

    if (r->state != REPL89_ACTIVE)
    {
        return REPL89_ESTATE;
    }
    if (r->visible != 0)
    {
        return REPL89_ESTATE;
    }
    r->visible = 1;
    err = repl89_priv_session_update(r, REPL89_PRIV_UPDATE_CONTENT);
    return err;
}
