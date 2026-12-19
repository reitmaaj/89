/* dlx89_utf8.c - strict UTF-8 validation and scalar-position tracking.
 *
 * All scalar decoding is delegated to libunicode89; this layer adds the
 * whole-document validation entry point and a forward cursor that tracks byte
 * offsets, lines, and scalar columns.
 */

#include "dlx89.h"
#include "dlx89_priv.h"
#include "unicode89.h"
#include <stddef.h>

static dlx89_status null_status(size_t size)
{
    if (size != 0)
    {
        return DLX89_EINVAL;
    }
    return DLX89_OK;
}

/* Advance *pos past one decoded scalar and report its decode status. */
static void scan_decode(const unsigned char *data, size_t size, size_t *pos,
                        unicode89_status *st)
{
    size_t next;

    next = 0;
    *st = unicode89_utf8_decode(data, size, *pos, NULL, &next);
    if (*st == UNICODE89_OK)
    {
        *pos = next;
    }
}

static dlx89_status find_bad_byte(const unsigned char *data, size_t size,
                                  size_t *bad)
{
    size_t pos;
    unicode89_status st;

    pos = 0;
    st = UNICODE89_OK;
    while (pos < size)
    {
        scan_decode(data, size, &pos, &st);
        if (st != UNICODE89_OK)
        {
            *bad = pos;
            return DLX89_EUTF8;
        }
    }
    return DLX89_OK;
}

dlx89_status dlx89_priv_utf8_scan(const unsigned char *data, size_t size,
                                  size_t *bad)
{
    dlx89_status st;

    if (data == NULL)
    {
        st = null_status(size);
        return st;
    }
    st = find_bad_byte(data, size, bad);
    return st;
}

void dlx89_priv_cursor_init(dlx89_cursor *c, const unsigned char *data,
                            size_t size)
{
    c->data = data;
    c->size = size;
    c->byte = 0;
    c->line = 0;
    c->column = 0;
    c->prev_cr = 0;
}

dlx89_pos dlx89_priv_cursor_pos(const dlx89_cursor *c)
{
    dlx89_pos p;

    p.byte = c->byte;
    p.line = c->line;
    p.column = c->column;
    return p;
}

static void cursor_break_line(dlx89_cursor *c)
{
    c->line = c->line + 1;
    c->column = 0;
}

static void cursor_advance_column(dlx89_cursor *c)
{
    c->column = c->column + 1;
    c->prev_cr = 0;
}

static void advance_cr(dlx89_cursor *c)
{
    cursor_break_line(c);
    c->prev_cr = 1;
}

static void advance_lf(dlx89_cursor *c)
{
    if (c->prev_cr != 0)
    {
        c->prev_cr = 0;
        return;
    }
    cursor_break_line(c);
}

static void advance_position(dlx89_cursor *c, unsigned int scalar)
{
    if (scalar == 0x0D)
    {
        advance_cr(c);
        return;
    }
    if (scalar == 0x0A)
    {
        advance_lf(c);
        return;
    }
    cursor_advance_column(c);
}

/* Decode the scalar at the cursor without advancing it. Returns 1 with *cp
 * set, or -1 when the bytes are malformed; *next is left at the byte after
 * the scalar on success. */
static int cursor_decode(const dlx89_cursor *c, unsigned int *cp, size_t *next)
{
    unicode89_cp scalar;
    unicode89_status st;

    scalar = 0;
    *next = c->byte;
    st = unicode89_utf8_decode(c->data, c->size, c->byte, &scalar, next);
    if (st != UNICODE89_OK)
    {
        return -1;
    }
    if (cp != NULL)
    {
        *cp = scalar;
    }
    return 1;
}

int dlx89_priv_cursor_peek(const dlx89_cursor *c, unsigned int *cp)
{
    size_t next;
    int r;

    if (c->byte >= c->size)
    {
        return 0;
    }
    next = c->byte;
    r = cursor_decode(c, cp, &next);
    return r;
}

int dlx89_priv_cursor_next(dlx89_cursor *c, unsigned int *cp)
{
    unsigned int scalar;
    size_t next;
    int r;

    if (c->byte >= c->size)
    {
        return 0;
    }
    scalar = 0;
    next = c->byte;
    r = cursor_decode(c, &scalar, &next);
    if (r < 0)
    {
        return -1;
    }
    c->byte = next;
    advance_position(c, scalar);
    if (cp != NULL)
    {
        *cp = scalar;
    }
    return 1;
}

unsigned int dlx89_priv_cursor_peek_after(const dlx89_cursor *c)
{
    dlx89_cursor tmp;
    unsigned int cp;
    int r;

    tmp = *c;
    r = dlx89_priv_cursor_next(&tmp, NULL);
    if (r != 1)
    {
        return 0;
    }
    cp = 0;
    r = dlx89_priv_cursor_peek(&tmp, &cp);
    return r == 1 ? cp : 0;
}
