/* view.c - validation, boundaries, subviews, equality, ordering, search. */

#include <string.h>

#include "string89.h"
#include "string89_priv.h"
#include "unicode89.h"

static const unsigned char *slice_at(const unsigned char *base, size_t offset)
{
    if (offset == 0)
    {
        return base;
    }
    return base + offset;
}

static size_t min_len(size_t a, size_t b)
{
    if (a < b)
    {
        return a;
    }
    return b;
}

static int sign_of(int c)
{
    if (c < 0)
    {
        return -1;
    }
    if (c > 0)
    {
        return 1;
    }
    return 0;
}

static int common_prefix(string89_view a, string89_view b, size_t n)
{
    int c;

    if (n == 0)
    {
        return 0;
    }
    c = memcmp(a.data, b.data, n);
    c = sign_of(c);
    return c;
}

static int length_order(size_t a, size_t b)
{
    if (a < b)
    {
        return -1;
    }
    if (a > b)
    {
        return 1;
    }
    return 0;
}

int string89_view_init(string89_view *out, const unsigned char *data,
                       size_t len)
{
    int ok;
    string89_view v;

    ok = string89_priv_data_ok(data, len);
    if (ok == 0)
    {
        return STRING89_EINVAL;
    }
    ok = unicode89_utf8_valid(data, len);
    if (ok == 0)
    {
        return STRING89_EUTF8;
    }
    v.data = data;
    v.len = len;
    *out = v;
    return STRING89_OK;
}

string89_view string89_view_of(const string89 *s)
{
    string89_view v;

    v.data = s->data;
    v.len = s->len;
    return v;
}

string89_view string89_buf_view(const string89_buf *s)
{
    string89_view v;

    v.data = s->data;
    v.len = s->len;
    return v;
}

int string89_view_is_boundary(string89_view s, size_t offset)
{
    unicode89_status st;

    if (offset == 0)
    {
        return 1;
    }
    if (offset == s.len)
    {
        return 1;
    }
    if (offset > s.len)
    {
        return 0;
    }
    st = unicode89_utf8_prev(s.data, s.len, offset, NULL, NULL);
    if (st == UNICODE89_OK)
    {
        return 1;
    }
    return 0;
}

int string89_view_sub(string89_view s, size_t offset, size_t len,
                      string89_view *out)
{
    size_t end;
    int r;
    int b;
    string89_view v;

    r = string89_priv_add(offset, len, &end);
    if (r != STRING89_OK)
    {
        return r;
    }
    if (end > s.len)
    {
        return STRING89_ERANGE;
    }
    b = string89_view_is_boundary(s, offset);
    if (b == 0)
    {
        return STRING89_EBOUND;
    }
    b = string89_view_is_boundary(s, end);
    if (b == 0)
    {
        return STRING89_EBOUND;
    }
    v.data = slice_at(s.data, offset);
    v.len = len;
    *out = v;
    return STRING89_OK;
}

int string89_view_equal(string89_view a, string89_view b)
{
    int c;

    if (a.len != b.len)
    {
        return 0;
    }
    if (a.len == 0)
    {
        return 1;
    }
    c = memcmp(a.data, b.data, a.len);
    if (c == 0)
    {
        return 1;
    }
    return 0;
}

int string89_view_compare(string89_view a, string89_view b)
{
    size_t n;
    int c;

    n = min_len(a.len, b.len);
    c = common_prefix(a, b, n);
    if (c != 0)
    {
        return c;
    }
    c = length_order(a.len, b.len);
    return c;
}

static int match_at(string89_view haystack, string89_view needle, size_t at)
{
    int c;

    c = memcmp(haystack.data + at, needle.data, needle.len);
    if (c == 0)
    {
        return 1;
    }
    return 0;
}

static int found_at(size_t at, size_t *offset)
{
    *offset = at;
    return STRING89_OK;
}

int string89_view_find(string89_view haystack, string89_view needle,
                       size_t from, size_t *offset)
{
    size_t i;
    int b;
    int hit;
    int r;

    if (from > haystack.len)
    {
        return STRING89_ERANGE;
    }
    b = string89_view_is_boundary(haystack, from);
    if (b == 0)
    {
        return STRING89_EBOUND;
    }
    if (needle.len == 0)
    {
        r = found_at(from, offset);
        return r;
    }
    for (i = from; needle.len <= haystack.len - i; ++i)
    {
        hit = match_at(haystack, needle, i);
        if (hit != 0)
        {
            r = found_at(i, offset);
            return r;
        }
    }
    *offset = STRING89_NPOS;
    return STRING89_OK;
}
