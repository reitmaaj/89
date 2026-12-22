/* unicode89_width.c - terminal display width and Unicode-whitespace word wrap.
 */

#include "../include/unicode89.h"
#include <stddef.h>
#include "unicode89_priv.h"
#include <unicode89/width.h>

/* Binary-search helpers over sorted, non-overlapping ranges. */
static size_t bs_mid(size_t lo, size_t hi)
{
    size_t span;

    span = hi - lo;
    span = span / 2;
    return lo + span;
}

static size_t bs_step(size_t mid)
{
    return mid + 1;
}

static int wrange_before(const unicode89_priv_wrange *t, size_t i,
                         unicode89_cp cp)
{
    if (cp < t[i].lo)
    {
        return 1;
    }
    return 0;
}

static int wrange_after(const unicode89_priv_wrange *t, size_t i,
                        unicode89_cp cp)
{
    if (cp > t[i].hi)
    {
        return 1;
    }
    return 0;
}

static int wrange_type(const unicode89_priv_wrange *t, size_t i)
{
    return t[i].type;
}

static int width_type_at(unicode89_cp cp)
{
    size_t lo;
    size_t hi;

    lo = 0;
    hi = unicode89_priv_width_count;
    while (lo < hi)
    {
        size_t mid;

        mid = bs_mid(lo, hi);
        if (wrange_before(unicode89_priv_width_ranges, mid, cp))
        {
            hi = mid;
        }
        else
        {
            if (wrange_after(unicode89_priv_width_ranges, mid, cp))
            {
                lo = bs_step(mid);
            }
            else
            {
                return wrange_type(unicode89_priv_width_ranges, mid);
            }
        }
    }
    return 4;
}

int unicode89_width(unicode89_cp cp, unicode89_width_ambig a)
{
    int sc;
    int t;

    sc = unicode89_is_scalar(cp);
    if (!sc)
    {
        return -1;
    }
    t = width_type_at(cp);
    if (t == 0)
    {
        return -1;
    }
    if (t == 1)
    {
        return 0;
    }
    if (t == 2)
    {
        return 2;
    }
    if (t == 3)
    {
        if (a == UNICODE89_WIDTH_AMBIG_WIDE)
        {
            return 2;
        }
        return 1;
    }
    return 1;
}

/* Display width of cp in cells, clamping control/unprintable scalars to 0. */
static int cp_disp_width(unicode89_cp cp, unicode89_width_ambig a)
{
    int w;

    w = unicode89_width(cp, a);
    if (w < 0)
    {
        w = 0;
    }
    return w;
}

/* Advance past one non-whitespace scalar, adding its width to *w and its byte
   length to *i. Returns 1 when a printable non-whitespace scalar was consumed;
   returns 0 at end of input, on whitespace, or on a control, leaving *i and
   *w unchanged. */
static int word_next(const unsigned char *s, size_t n, unicode89_width_ambig a,
                     size_t *i, int *w)
{
    size_t next;
    unicode89_status st;
    int ws;
    int cw;
    unicode89_cp cp;

    if (*i >= n)
    {
        return 0;
    }
    st = unicode89_utf8_decode(s, n, *i, &cp, &next);
    if (st != UNICODE89_OK)
    {
        return 0;
    }
    ws = unicode89_width_is_whitespace(cp);
    if (ws)
    {
        return 0;
    }
    cw = cp_disp_width(cp, a);
    *w = *w + cw;
    *i = next;
    return 1;
}

/* Measure the maximal non-whitespace run at s. Stores its byte length in
 *byte_len and its display width in *width. */
static void word_measure(const unsigned char *s, size_t n,
                         unicode89_width_ambig a, size_t *byte_len, int *width)
{
    size_t i;
    int w;
    int go;

    i = 0;
    w = 0;
    go = 1;
    while (go != 0)
    {
        go = word_next(s, n, a, &i, &w);
    }
    *byte_len = i;
    *width = w;
}

/* Return 1 when col > 0 and col + ww exceeds max_cols (a break is needed
   before this word). */
static int need_break(int col, int ww, int max_cols)
{
    if (col <= 0)
    {
        return 0;
    }
    if (col + ww <= max_cols)
    {
        return 0;
    }
    return 1;
}

/* Record a break offset at i (bounded by cap) and reset the current column. */
static void apply_break(size_t *breaks, size_t cap, size_t i, size_t *break_i,
                        int *col)
{
    if (*break_i < cap)
    {
        breaks[*break_i] = i;
    }
    *break_i = *break_i + 1;
    *col = 0;
}

/* Consume a single whitespace scalar of width cp_disp_width(cp). */
static void ws_advance(unicode89_cp cp, size_t next, unicode89_width_ambig a,
                       size_t *i, int *col)
{
    int w;

    w = cp_disp_width(cp, a);
    *col = *col + w;
    *i = next;
}

/* Process one logical token starting at *i: a whitespace scalar or a whole
   non-whitespace word. Records a break before an overflowing word. Returns 1
   while input remains, 0 at end of input or on malformed UTF-8. */
static int wrap_step(const unsigned char *s, size_t n, int max_cols,
                     unicode89_width_ambig a, size_t *breaks, size_t cap,
                     size_t *i, size_t *break_i, int *col)
{
    size_t next;
    unicode89_status st;
    int ws;
    int ww;
    int emit;
    size_t wlen;
    unicode89_cp cp;

    st = unicode89_utf8_decode(s, n, *i, &cp, &next);
    if (st != UNICODE89_OK)
    {
        return 0;
    }
    ws = unicode89_width_is_whitespace(cp);
    if (ws)
    {
        ws_advance(cp, next, a, i, col);
        return 1;
    }
    word_measure(s + *i, n - *i, a, &wlen, &ww);
    emit = need_break(*col, ww, max_cols);
    if (emit != 0)
    {
        apply_break(breaks, cap, *i, break_i, col);
    }
    *col = *col + ww;
    *i = *i + wlen;
    return 1;
}

int unicode89_width_wrap(const unsigned char *s, size_t n, int max_cols,
                         unicode89_width_ambig a, size_t *breaks, size_t cap)
{
    size_t i;
    size_t break_i;
    int col;
    int go;

    i = 0;
    break_i = 0;
    col = 0;
    go = 1;
    while (go != 0)
    {
        go = wrap_step(s, n, max_cols, a, breaks, cap, &i, &break_i, &col);
    }
    return (int)break_i;
}
