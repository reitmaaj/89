/* alloc.c - allocator resolution and checked size arithmetic for libstring89.
 */

#include <stdlib.h>

#include "string89.h"
#include "string89_priv.h"

void *string89_priv_malloc(const string89_alloc *alloc, size_t size)
{
    void *p;

    if (alloc == NULL)
    {
        p = malloc(size);
        return p;
    }
    p = alloc->malloc_fn(alloc->ctx, size);
    return p;
}

void *string89_priv_realloc(const string89_alloc *alloc, void *ptr, size_t size)
{
    void *p;

    if (alloc == NULL)
    {
        p = realloc(ptr, size);
        return p;
    }
    p = alloc->realloc_fn(alloc->ctx, ptr, size);
    return p;
}

void string89_priv_free(const string89_alloc *alloc, void *ptr)
{
    if (alloc == NULL)
    {
        free(ptr);
        return;
    }
    alloc->free_fn(alloc->ctx, ptr);
}

int string89_priv_add(size_t a, size_t b, size_t *out)
{
    if (b > STRING89_NPOS - a)
    {
        return STRING89_ERANGE;
    }
    *out = a + b;
    return STRING89_OK;
}

static size_t double_cap(size_t n)
{
    return n * 2;
}

static int too_big_to_double(size_t n)
{
    return (n > STRING89_NPOS / 2);
}

size_t string89_priv_grow_cap(size_t cap, size_t need)
{
    size_t n;
    int over;

    n = cap;
    if (n < 16)
    {
        n = 16;
    }
    while (n < need)
    {
        over = too_big_to_double(n);
        if (over != 0)
        {
            return 0;
        }
        n = double_cap(n);
    }
    return n;
}

int string89_priv_data_ok(const unsigned char *data, size_t len)
{
    if (data == NULL)
    {
        if (len != 0)
        {
            return 0;
        }
    }
    return 1;
}
