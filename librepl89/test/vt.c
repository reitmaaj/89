/* vt.c - deliberately small test-only ECMA-48 emulator. It supports exactly
 * the output librepl89 emits: CR, LF, cursor up/forward, cursor addressing,
 * erase line/screen, bracketed-paste toggles, and printable UTF-8. Cell
 * widths use the same libunicode89 facts as the renderer policy. */

#include "unicode89/width.h"
#include <string.h>

#include "vt.h"
#include <unicode89/grapheme.h>
#include <unicode89/termwidth.h>

static void cell_clear(vt_cell *c)
{
    c->len = 0;
    c->width = 0;
    c->cont = 0;
}

void vt_init(vt_screen *s)
{
    unsigned int r;
    unsigned int c;

    for (r = 0; r < VT_ROWS; ++r)
    {
        for (c = 0; c < VT_COLS; ++c)
        {
            cell_clear(&s->cells[r][c]);
        }
    }
    s->cols = VT_COLS;
    s->row = 0;
    s->col = 0;
    s->wrap_pending = 0;
    s->cursor_visible = 1;
}

void vt_set_cols(vt_screen *s, unsigned int cols)
{
    if (cols == 0 || cols > VT_COLS)
    {
        return;
    }
    s->cols = cols;
}

void vt_init_cols(vt_screen *s, unsigned int cols)
{
    unsigned int r;
    unsigned int c;

    if (cols == 0 || cols > VT_COLS)
    {
        cols = VT_COLS;
    }
    for (r = 0; r < VT_ROWS; ++r)
    {
        for (c = 0; c < cols; ++c)
        {
            cell_clear(&s->cells[r][c]);
        }
    }
    s->cols = cols;
    s->row = 0;
    s->col = 0;
    s->wrap_pending = 0;
    s->cursor_visible = 1;
}

static void vt_scroll(vt_screen *s)
{
    unsigned int r;
    unsigned int c;

    for (r = 1; r < VT_ROWS; ++r)
    {
        for (c = 0; c < VT_COLS; ++c)
        {
            s->cells[r - 1][c] = s->cells[r][c];
        }
    }
    for (c = 0; c < VT_COLS; ++c)
    {
        cell_clear(&s->cells[VT_ROWS - 1][c]);
    }
    s->row = VT_ROWS - 1;
}

static void vt_newline(vt_screen *s)
{
    if (s->row + 1 >= VT_ROWS)
    {
        vt_scroll(s);
    }
    else
    {
        s->row = s->row + 1;
    }
}

/* Consume a deferred autowrap before the next printable character: the
   physical cursor sits on the final cell with wrap pending; printing moves it
   to column 0 of the next row first. */
static void vt_before_print(vt_screen *s)
{
    if (s->wrap_pending)
    {
        s->col = 0;
        vt_newline(s);
        s->wrap_pending = 0;
    }
}

/* Mirror the renderer's wrap rule: the logical column is cols when wrap is
   pending. A cluster wraps whole when it would cross the right margin from
   a non-zero column, exactly once; at a row start (or when the cluster is
   wider than the terminal) it is placed anyway, overflowing the row. */
static void vt_print_prepare(vt_screen *s, int w)
{
    unsigned int col;

    col = s->col;
    if (s->wrap_pending)
    {
        col = s->cols;
    }
    if (col > 0)
    {
        if (col + (unsigned int)w > s->cols)
        {
            s->col = 0;
            s->wrap_pending = 0;
            vt_newline(s);
            return;
        }
    }
    vt_before_print(s);
}

static void vt_place(vt_screen *s, const char *p, size_t n, int width)
{
    vt_cell *cell;

    if (s->col >= VT_COLS)
    {
        return;
    }
    cell = &s->cells[s->row][s->col];
    cell_clear(cell);
    if (n > VT_CELL_MAX)
    {
        n = VT_CELL_MAX;
    }
    memcpy(cell->bytes, p, n);
    cell->len = n;
    cell->width = width;
    if (width == 2)
    {
        if (s->col + 1 < s->cols)
        {
            cell_clear(&s->cells[s->row][s->col + 1]);
            s->cells[s->row][s->col + 1].cont = 1;
        }
    }
    if (s->col + (unsigned int)width == s->cols)
    {
        s->col = s->cols - 1;
        s->wrap_pending = 1;
    }
    else
    {
        s->col = s->col + (unsigned int)width;
        s->wrap_pending = 0;
    }
}

static unsigned int vt_base_cell(const vt_screen *s)
{
    unsigned int c;

    c = s->col;
    if (c > VT_COLS)
    {
        c = VT_COLS;
    }
    while (c != 0)
    {
        c = c - 1;
        if (!s->cells[s->row][c].cont)
        {
            return c;
        }
    }
    return 0;
}

static void vt_put_zero(vt_screen *s, const char *p, size_t n)
{
    vt_cell *cell;
    unsigned int c;

    c = vt_base_cell(s);
    cell = &s->cells[s->row][c];
    if (cell->len + n <= VT_CELL_MAX)
    {
        memcpy(cell->bytes + cell->len, p, n);
        cell->len = cell->len + n;
    }
}

/* Advance by one grapheme cluster and measure it with the same terminal
   cluster policy the renderer uses, so emulated cells agree with the
   renderer for presentation selectors, joined emoji, keycaps, and so on. */
static size_t vt_put_utf8(vt_screen *s, const char *p, size_t n, size_t i)
{
    size_t next;
    int w;

    next = unicode89_grapheme_next((const unsigned char *)p, n, i);
    w = unicode89_termwidth_cluster((const unsigned char *)p, n, i, next,
                                    UNICODE89_WIDTH_AMBIG_NARROW);
    if (w < 0)
    {
        w = 0;
    }
    if (w == 0)
    {
        vt_put_zero(s, p + i, next - i);
    }
    else
    {
        vt_print_prepare(s, w);
        vt_place(s, p + i, next - i, w);
    }
    return next;
}

static void vt_apply(vt_screen *s, char final, const int *params, int np,
                     int priv)
{
    int n;
    unsigned int u;

    n = 1;
    if (np > 0 && params[0] > 0)
    {
        n = params[0];
    }
    u = (unsigned int)n;
    if (final == 'A')
    {
        s->wrap_pending = 0;
        if (s->row < u)
        {
            s->row = 0;
        }
        else
        {
            s->row = s->row - u;
        }
    }
    else if (final == 'B')
    {
        s->wrap_pending = 0;
        s->row = s->row + u;
        while (s->row >= VT_ROWS)
        {
            vt_scroll(s);
        }
    }
    else if (final == 'C')
    {
        s->wrap_pending = 0;
        s->col = s->col + u;
        if (s->col > s->cols)
        {
            s->col = s->cols;
        }
    }
    else if (final == 'D')
    {
        s->wrap_pending = 0;
        if (s->col < u)
        {
            s->col = 0;
        }
        else
        {
            s->col = s->col - u;
        }
    }
    else if (final == 'H' || final == 'f')
    {
        int r;
        int c;

        r = 1;
        c = 1;
        if (np > 0 && params[0] > 0)
        {
            r = params[0];
        }
        if (np > 1 && params[1] > 0)
        {
            c = params[1];
        }
        s->wrap_pending = 0;
        s->row = (unsigned int)(r - 1);
        s->col = (unsigned int)(c - 1);
        if (s->row >= VT_ROWS)
        {
            s->row = VT_ROWS - 1;
        }
        if (s->col >= s->cols)
        {
            s->col = s->cols - 1;
        }
    }
    else if (final == 'K')
    {
        unsigned int c;

        if (np > 0 && params[0] == 2)
        {
            for (c = 0; c < s->cols; ++c)
            {
                cell_clear(&s->cells[s->row][c]);
            }
        }
        else
        {
            for (c = s->col; c < s->cols; ++c)
            {
                cell_clear(&s->cells[s->row][c]);
            }
        }
    }
    else if (final == 'J')
    {
        unsigned int c;

        if (np == 0 || params[0] == 0)
        {
            for (c = s->col; c < s->cols; ++c)
            {
                cell_clear(&s->cells[s->row][c]);
            }
        }
    }
    else if (final == 'h' || final == 'l')
    {
        if (priv && np > 0 && params[0] == 25)
        {
            if (final == 'h')
            {
                s->cursor_visible = 1;
            }
            else
            {
                s->cursor_visible = 0;
            }
        }
    }
}

static size_t vt_escape(vt_screen *s, const char *p, size_t n, size_t i)
{
    size_t j;
    int params[4];
    int np;
    int cur;
    int has;
    int priv;
    char final;

    j = i + 1;
    if (j >= n)
    {
        return n;
    }
    if (p[j] != '[')
    {
        return j + 1;
    }
    j = j + 1;
    params[0] = 0;
    params[1] = 0;
    params[2] = 0;
    params[3] = 0;
    np = 0;
    cur = 0;
    has = 0;
    priv = 0;
    while (j < n)
    {
        char c;

        c = p[j];
        if (c >= '0' && c <= '9')
        {
            cur = cur * 10 + (c - '0');
            has = 1;
            j = j + 1;
        }
        else if (c == ';')
        {
            if (np < 4)
            {
                params[np] = cur;
                np = np + 1;
            }
            cur = 0;
            has = 0;
            j = j + 1;
        }
        else if (c == '?')
        {
            priv = 1;
            j = j + 1;
        }
        else
        {
            break;
        }
    }
    if (j >= n)
    {
        return n;
    }
    if (has && np < 4)
    {
        params[np] = cur;
        np = np + 1;
    }
    final = p[j];
    j = j + 1;
    vt_apply(s, final, params, np, priv);
    return j;
}

void vt_feed(vt_screen *s, const char *p, size_t n)
{
    size_t i;
    unsigned char b;

    i = 0;
    while (i < n)
    {
        b = (unsigned char)p[i];
        if (b == 0x1B)
        {
            i = vt_escape(s, p, n, i);
        }
        else if (b == '\r')
        {
            s->col = 0;
            s->wrap_pending = 0;
            i = i + 1;
        }
        else if (b == '\n')
        {
            vt_newline(s);
            s->wrap_pending = 0;
            i = i + 1;
        }
        else if (b < 0x80)
        {
            /* A single ASCII byte is its own cluster unless followed by
               UTF-8 (e.g. a keycap sequence built on an ASCII base). */
            if (i + 1 < n)
            {
                if ((unsigned char)p[i + 1] >= 0x80)
                {
                    i = vt_put_utf8(s, p, n, i);
                    continue;
                }
            }
            vt_print_prepare(s, 1);
            vt_place(s, p + i, 1, 1);
            i = i + 1;
        }
        else
        {
            i = vt_put_utf8(s, p, n, i);
        }
    }
}

void vt_row_text(const vt_screen *s, unsigned int row, char *out, size_t cap)
{
    unsigned int c;
    size_t len;
    size_t n;

    if (cap == 0)
    {
        return;
    }
    len = 0;
    for (c = 0; c < s->cols; ++c)
    {
        if (s->cells[row][c].cont)
        {
            continue;
        }
        n = s->cells[row][c].len;
        if (len + n + 1 > cap)
        {
            break;
        }
        memcpy(out + len, s->cells[row][c].bytes, n);
        len = len + n;
    }
    out[len] = 0;
}

void vt_resize(vt_screen *s, unsigned int new_cols)
{
    vt_cell out[VT_ROWS][VT_COLS];
    unsigned int out_row;
    unsigned int out_col;
    unsigned int cur_row;
    unsigned int cur_col;
    unsigned int r;
    unsigned int j;
    unsigned int c;
    unsigned int w;
    int cursor_done;

    if (new_cols == 0 || new_cols > VT_COLS)
    {
        return;
    }
    for (r = 0; r < VT_ROWS; ++r)
    {
        for (c = 0; c < VT_COLS; ++c)
        {
            cell_clear(&out[r][c]);
        }
    }
    out_row = 0;
    out_col = 0;
    cur_row = 0;
    cur_col = 0;
    cursor_done = 0;
    for (r = 0; r < VT_ROWS; ++r)
    {
        for (j = 0; j < s->cols; ++j)
        {
            if (r == s->row && j == s->col && cursor_done == 0)
            {
                cur_row = out_row;
                cur_col = out_col;
                cursor_done = 1;
            }
            if (s->cells[r][j].cont)
            {
                continue;
            }
            if (s->cells[r][j].len == 0)
            {
                continue;
            }
            w = (unsigned int)s->cells[r][j].width;
            if (out_col + w > new_cols)
            {
                out_row = out_row + 1;
                out_col = 0;
            }
            if (out_row < VT_ROWS)
            {
                out[out_row][out_col] = s->cells[r][j];
                if (w == 2)
                {
                    if (out_col + 1 < VT_COLS)
                    {
                        cell_clear(&out[out_row][out_col + 1]);
                        out[out_row][out_col + 1].cont = 1;
                    }
                }
            }
            out_col = out_col + w;
        }
        if (r == s->row && cursor_done == 0)
        {
            cur_row = out_row;
            cur_col = out_col;
            cursor_done = 1;
        }
        out_row = out_row + 1;
        out_col = 0;
        if (out_row >= VT_ROWS)
        {
            break;
        }
    }
    for (r = 0; r < VT_ROWS; ++r)
    {
        for (c = 0; c < VT_COLS; ++c)
        {
            s->cells[r][c] = out[r][c];
        }
    }
    s->cols = new_cols;
    s->row = cur_row;
    s->col = cur_col;
    s->wrap_pending = 0;
}
