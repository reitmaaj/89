/* repl89_mem.c - fault-injectable allocation hooks. */

#include <stdlib.h>

#include "repl89_priv.h"
#include "repl89_test.h" /* IWYU pragma: keep */
/* Test-build hook definitions require the declarations above. */

static void *default_alloc(size_t n)
{
    void *p;

    p = malloc(n);
    return p;
}

static void *default_grow(void *p, size_t n)
{
    void *q;

    q = realloc(p, n);
    return q;
}

static void default_release(void *p)
{
    free(p);
}

static void *(*g_alloc)(size_t) = default_alloc;
static void *(*g_grow)(void *, size_t) = default_grow;
static void (*g_release)(void *) = default_release;

void *repl89_priv_mem_alloc(size_t n)
{
    void *p;

    p = g_alloc(n);
    return p;
}

void *repl89_priv_mem_realloc(void *p, size_t n)
{
    void *q;

    q = g_grow(p, n);
    return q;
}

void repl89_priv_mem_free(void *p)
{
    g_release(p);
}

#ifdef REPL89_TESTING
void repl89_test_mem_set_hooks(void *(*alloc)(size_t),
                               void *(*grow)(void *, size_t),
                               void (*release)(void *))
{
    g_alloc = alloc;
    g_grow = grow;
    g_release = release;
}

void repl89_test_mem_reset_hooks(void)
{
    g_alloc = default_alloc;
    g_grow = default_grow;
    g_release = default_release;
}
#endif /* REPL89_TESTING */
