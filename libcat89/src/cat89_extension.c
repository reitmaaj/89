#include "cat89.h"
#include "cat89_priv.h"
#include <cat89/extension.h>
#include <stddef.h>

void *cat89_extension_alloc(const cat89_allocator *allocator, size_t size)
{
    return cat89_priv_alloc(allocator, size);
}

void *cat89_extension_realloc(const cat89_allocator *allocator, void *ptr,
                              size_t size)
{
    return cat89_priv_realloc(allocator, ptr, size);
}

void cat89_extension_free(const cat89_allocator *allocator, void *ptr)
{
    if (ptr != NULL)
    {
        cat89_priv_free(allocator, ptr);
    }
}

cat89_status cat89_extension_ref_inc(unsigned long *refs)
{
    if (refs == NULL || *refs == 0)
    {
        return CAT89_INVALID;
    }
    return cat89_priv_ref_inc(refs);
}

int cat89_extension_ref_dec(unsigned long *refs)
{
    if (refs == NULL || *refs == 0)
    {
        return 0;
    }
    return cat89_priv_ref_dec(refs);
}

cat89_status cat89_extension_size_add(size_t a, size_t b, size_t *out)
{
    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    return cat89_priv_size_add(a, b, out);
}

cat89_status cat89_extension_size_mul(size_t a, size_t b, size_t *out)
{
    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    return cat89_priv_size_mul(a, b, out);
}

void cat89_extension_vec_init(cat89_extension_vec *vec, size_t elem)
{
    if (vec != NULL)
    {
        cat89_priv_vec_init(vec, elem);
    }
}

cat89_status cat89_extension_vec_push(cat89_extension_vec *vec,
                                      const cat89_allocator *allocator,
                                      const void *elem)
{
    if (vec == NULL || vec->elem == 0 || elem == NULL)
    {
        return CAT89_INVALID;
    }
    return cat89_priv_vec_push(vec, allocator, elem);
}

void *cat89_extension_vec_at(const cat89_extension_vec *vec, size_t i)
{
    if (vec == NULL || i >= vec->len)
    {
        return NULL;
    }
    return cat89_priv_vec_at(vec, i);
}

void cat89_extension_vec_free(cat89_extension_vec *vec,
                              const cat89_allocator *allocator)
{
    if (vec != NULL)
    {
        cat89_priv_vec_free(vec, allocator);
    }
}
