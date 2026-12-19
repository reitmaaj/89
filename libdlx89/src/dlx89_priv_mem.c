/* dlx89_priv_mem.c - the allocation seam.
 *
 * Every allocation in libdlx89 goes through these three functions. A test
 * build links a replacement object in place of this file so each allocation
 * point can be made to fail deterministically.
 */

#include <stdlib.h>

#include <dlx89.h>

#include "dlx89_priv.h"

static void *default_alloc(void *userdata, size_t size)
{
    void *mem;

    (void)userdata;
    mem = malloc(size);
    return mem;
}

static void *default_realloc(void *userdata, void *ptr, size_t size)
{
    void *mem;

    (void)userdata;
    mem = realloc(ptr, size);
    return mem;
}

static void default_free(void *userdata, void *ptr)
{
    (void)userdata;
    free(ptr);
}

static void *selected_alloc(const dlx89_alloc *alloc, size_t size)
{
    void *mem;

    if (alloc != NULL)
    {
        if (alloc->alloc != NULL)
        {
            mem = alloc->alloc(alloc->userdata, size);
            return mem;
        }
    }
    mem = malloc(size);
    return mem;
}

static void *selected_realloc(const dlx89_alloc *alloc, void *ptr, size_t size)
{
    void *mem;

    if (alloc != NULL)
    {
        if (alloc->realloc != NULL)
        {
            mem = alloc->realloc(alloc->userdata, ptr, size);
            return mem;
        }
    }
    mem = realloc(ptr, size);
    return mem;
}

void dlx89_alloc_init(dlx89_alloc *alloc)
{
    if (alloc == NULL)
    {
        return;
    }
    alloc->alloc = default_alloc;
    alloc->realloc = default_realloc;
    alloc->free = default_free;
    alloc->userdata = NULL;
}

void *dlx89_priv_malloc(const dlx89_alloc *alloc, size_t size)
{
    void *mem;

    if (size == 0)
    {
        size = 1;
    }
    mem = selected_alloc(alloc, size);
    return mem;
}

void *dlx89_priv_realloc(const dlx89_alloc *alloc, void *ptr, size_t size)
{
    void *mem;

    if (size == 0)
    {
        size = 1;
    }
    mem = selected_realloc(alloc, ptr, size);
    return mem;
}

void dlx89_priv_free(const dlx89_alloc *alloc, void *ptr)
{
    if (ptr == NULL)
    {
        return;
    }
    if (alloc != NULL)
    {
        if (alloc->free != NULL)
        {
            alloc->free(alloc->userdata, ptr);
            return;
        }
    }
    free(ptr);
}
