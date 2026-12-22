/* fault_mem.c - allocation seam with deterministic failure injection.
 *
 * This object replaces src/dlx89_priv_mem.c in the fault build. Every
 * allocation at the seam counts; once dlx89_test_fail_alloc_at(n) is armed,
 * allocation number n returns NULL exactly once.
 */

#include <stdlib.h>

#include <dlx89.h>

#include "dlx89_fault.h"
#include "dlx89_priv.h"

static unsigned long fault_calls = 0;
static unsigned long fault_at = 0;

void dlx89_test_alloc_reset(void)
{
    fault_calls = 0;
    fault_at = 0;
}

void dlx89_test_fail_alloc_at(unsigned long n)
{
    fault_calls = 0;
    fault_at = n;
}

unsigned long dlx89_test_alloc_calls(void)
{
    return fault_calls;
}

static int should_fail(void)
{
    fault_calls = fault_calls + 1;
    if (fault_at != 0)
    {
        if (fault_calls == fault_at)
        {
            return 1;
        }
    }
    return 0;
}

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
    if (should_fail() != 0)
    {
        return NULL;
    }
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

void *dlx89_priv_realloc(const dlx89_alloc *alloc, void *ptr, size_t size)
{
    void *mem;

    if (size == 0)
    {
        size = 1;
    }
    if (should_fail() != 0)
    {
        return NULL;
    }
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
