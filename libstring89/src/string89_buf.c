/* buf.c - owning mutable UTF-8 builders. */

#include <string.h>

#include "string89.h"
#include "string89_priv.h"
#include "unicode89.h"

void string89_buf_init(string89_buf *s)
{
    s->data = NULL;
    s->len = 0;
    s->cap = 0;
}

void string89_buf_clear(string89_buf *s)
{
    s->len = 0;
}

void string89_buf_free(string89_buf *s, const string89_alloc *alloc)
{
    if (s->data != NULL)
    {
        string89_priv_free(alloc, s->data);
    }
    s->data = NULL;
    s->len = 0;
    s->cap = 0;
}

int string89_buf_reserve(string89_buf *s, const string89_alloc *alloc,
                         size_t capacity)
{
    unsigned char *p;
    size_t nc;

    if (capacity <= s->cap)
    {
        return STRING89_OK;
    }
    nc = string89_priv_grow_cap(s->cap, capacity);
    if (nc == 0)
    {
        return STRING89_ERANGE;
    }
    p = string89_priv_realloc(alloc, s->data, nc);
    if (p == NULL)
    {
        return STRING89_ENOMEM;
    }
    s->data = p;
    s->cap = nc;
    return STRING89_OK;
}

/* Move the tail right and copy in a non-overlapping external source. */
static void insert_bytes(string89_buf *s, size_t offset,
                         const unsigned char *src, size_t n)
{
    size_t tail;

    tail = s->len - offset;
    if (tail != 0)
    {
        memmove(s->data + offset + n, s->data + offset, tail);
    }
    if (n != 0)
    {
        memcpy(s->data + offset, src, n);
    }
    s->len = s->len + n;
}

/* Remove [offset, offset + len) and splice in an external source. */
static void replace_bytes(string89_buf *s, size_t offset, size_t len,
                          const unsigned char *src, size_t n)
{
    size_t tail;

    tail = s->len - offset - len;
    if (tail != 0)
    {
        memmove(s->data + offset + n, s->data + offset + len, tail);
    }
    if (n != 0)
    {
        memcpy(s->data + offset, src, n);
    }
    s->len = s->len - len + n;
}

int string89_buf_set(string89_buf *s, const string89_alloc *alloc,
                     string89_view src)
{
    int r;

    r = string89_buf_reserve(s, alloc, src.len);
    if (r != STRING89_OK)
    {
        return r;
    }
    if (src.len != 0)
    {
        memcpy(s->data, src.data, src.len);
    }
    s->len = src.len;
    return STRING89_OK;
}

int string89_buf_append(string89_buf *s, const string89_alloc *alloc,
                        string89_view src)
{
    size_t need;
    int r;

    if (src.len == 0)
    {
        return STRING89_OK;
    }
    r = string89_priv_add(s->len, src.len, &need);
    if (r != STRING89_OK)
    {
        return r;
    }
    r = string89_buf_reserve(s, alloc, need);
    if (r != STRING89_OK)
    {
        return r;
    }
    memcpy(s->data + s->len, src.data, src.len);
    s->len = need;
    return STRING89_OK;
}

int string89_buf_insert(string89_buf *s, const string89_alloc *alloc,
                        size_t offset, string89_view src)
{
    string89_view cur;
    size_t need;
    int b;
    int r;

    if (offset > s->len)
    {
        return STRING89_ERANGE;
    }
    cur = string89_buf_view(s);
    b = string89_view_is_boundary(cur, offset);
    if (b == 0)
    {
        return STRING89_EBOUND;
    }
    if (src.len == 0)
    {
        return STRING89_OK;
    }
    r = string89_priv_add(s->len, src.len, &need);
    if (r != STRING89_OK)
    {
        return r;
    }
    r = string89_buf_reserve(s, alloc, need);
    if (r != STRING89_OK)
    {
        return r;
    }
    insert_bytes(s, offset, src.data, src.len);
    return STRING89_OK;
}

int string89_buf_erase(string89_buf *s, size_t offset, size_t len)
{
    size_t end;
    size_t tail;
    int r;
    int b;
    string89_view cur;

    r = string89_priv_add(offset, len, &end);
    if (r != STRING89_OK)
    {
        return r;
    }
    if (end > s->len)
    {
        return STRING89_ERANGE;
    }
    cur = string89_buf_view(s);
    b = string89_view_is_boundary(cur, offset);
    if (b == 0)
    {
        return STRING89_EBOUND;
    }
    b = string89_view_is_boundary(cur, end);
    if (b == 0)
    {
        return STRING89_EBOUND;
    }
    tail = s->len - end;
    if (tail != 0)
    {
        memmove(s->data + offset, s->data + end, tail);
    }
    s->len = s->len - len;
    return STRING89_OK;
}

int string89_buf_replace(string89_buf *s, const string89_alloc *alloc,
                         size_t offset, size_t len, string89_view src)
{
    size_t end;
    size_t base;
    size_t newlen;
    int r;
    int b;
    string89_view cur;

    r = string89_priv_add(offset, len, &end);
    if (r != STRING89_OK)
    {
        return r;
    }
    if (end > s->len)
    {
        return STRING89_ERANGE;
    }
    if (len == 0)
    {
        r = string89_buf_insert(s, alloc, offset, src);
        return r;
    }
    if (src.len == 0)
    {
        r = string89_buf_erase(s, offset, len);
        return r;
    }
    cur = string89_buf_view(s);
    b = string89_view_is_boundary(cur, offset);
    if (b == 0)
    {
        return STRING89_EBOUND;
    }
    b = string89_view_is_boundary(cur, end);
    if (b == 0)
    {
        return STRING89_EBOUND;
    }
    base = s->len - len;
    r = string89_priv_add(base, src.len, &newlen);
    if (r != STRING89_OK)
    {
        return r;
    }
    r = string89_buf_reserve(s, alloc, newlen);
    if (r != STRING89_OK)
    {
        return r;
    }
    replace_bytes(s, offset, len, src.data, src.len);
    return STRING89_OK;
}

int string89_buf_append_cp(string89_buf *s, const string89_alloc *alloc,
                           unicode89_cp cp)
{
    unsigned char tmp[4];
    string89_view v;
    int w;
    int r;

    w = unicode89_utf8_encode(cp, tmp);
    if (w == 0)
    {
        return STRING89_EINVAL;
    }
    v.data = tmp;
    v.len = (size_t)w;
    r = string89_buf_append(s, alloc, v);
    return r;
}

int string89_buf_insert_cp(string89_buf *s, const string89_alloc *alloc,
                           size_t offset, unicode89_cp cp)
{
    unsigned char tmp[4];
    string89_view v;
    int w;
    int r;

    w = unicode89_utf8_encode(cp, tmp);
    if (w == 0)
    {
        return STRING89_EINVAL;
    }
    v.data = tmp;
    v.len = (size_t)w;
    r = string89_buf_insert(s, alloc, offset, v);
    return r;
}

int string89_take(string89 *out, string89_buf *src)
{
    if (out->data != NULL)
    {
        return STRING89_EINVAL;
    }
    if (out->len != 0)
    {
        return STRING89_EINVAL;
    }
    out->data = src->data;
    out->len = src->len;
    src->data = NULL;
    src->len = 0;
    src->cap = 0;
    return STRING89_OK;
}
