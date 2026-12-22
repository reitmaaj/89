/* string.c - owning finalized UTF-8 strings. */

#include <string.h>

#include "string89.h"
#include "string89_priv.h"

static int set_empty(string89 *out)
{
    out->data = NULL;
    out->len = 0;
    return STRING89_OK;
}

void string89_init(string89 *s)
{
    s->data = NULL;
    s->len = 0;
}

int string89_from_view(string89 *out, const string89_alloc *alloc,
                       string89_view src)
{
    unsigned char *p;
    int r;

    if (src.len == 0)
    {
        r = set_empty(out);
        return r;
    }
    p = string89_priv_malloc(alloc, src.len);
    if (p == NULL)
    {
        return STRING89_ENOMEM;
    }
    memcpy(p, src.data, src.len);
    out->data = p;
    out->len = src.len;
    return STRING89_OK;
}

int string89_copy(string89 *out, const string89_alloc *alloc,
                  const string89 *src)
{
    string89_view v;
    int r;

    if (out == src)
    {
        return STRING89_OK;
    }
    v = string89_view_of(src);
    r = string89_from_view(out, alloc, v);
    return r;
}

void string89_free(string89 *s, const string89_alloc *alloc)
{
    if (s->data != NULL)
    {
        string89_priv_free(alloc, s->data);
    }
    s->data = NULL;
    s->len = 0;
}
