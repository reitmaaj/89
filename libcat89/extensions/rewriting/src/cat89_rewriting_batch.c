#include "cat89.h"
#include "cat89/presentation.h"
#include <cat89/acset.h>
#include <cat89/extension.h>
#include <cat89/rewriting.h>
#include <stddef.h>

#define ABSENT ((size_t)-1)

static cat89_status array(const cat89_allocator *a, size_t n, size_t width,
                          void **out)
{
    size_t bytes;
    cat89_status s;
    *out = NULL;
    s = cat89_extension_size_mul(n, width, &bytes);
    if (s != CAT89_OK)
    {
        return s;
    }
    *out = cat89_extension_alloc(a, bytes);
    return *out ? CAT89_OK : CAT89_NOMEM;
}

static cat89_status reject_conflict(void *ctx, size_t i, size_t j)
{
    (void)ctx;
    (void)i;
    (void)j;
    return CAT89_DOMAIN;
}

/* Index each surviving host element by its image in the result. */
static cat89_status survival_map(cat89_category *c,
                                 const cat89_rewriting_result *r, size_t sort,
                                 size_t ng, size_t *map)
{
    size_t i;
    size_t nd;
    size_t old;
    size_t next;
    cat89_status s = cat89_acset_size(c, r->context, sort, &nd);
    if (s != CAT89_OK)
    {
        return s;
    }
    for (i = 0; i < ng; ++i)
    {
        map[i] = ABSENT;
    }
    for (i = 0; i < nd; ++i)
    {
        s = cat89_acset_component(c, r->context_to_host, sort, i, &old);
        if (s == CAT89_OK)
        {
            s = cat89_acset_component(c, r->context_to_result, sort, i, &next);
        }
        if (s != CAT89_OK)
        {
            return s;
        }
        if (old >= ng || map[old] != ABSENT)
        {
            return CAT89_CALLBACK;
        }
        map[old] = next;
    }
    return CAT89_OK;
}

static cat89_status append_sort(cat89_category *c, const cat89_mor *match,
                                const cat89_obj *source, size_t sort, size_t ng,
                                const size_t *map, const cat89_allocator *a,
                                cat89_extension_vec *components)
{
    size_t n;
    size_t i;
    size_t old;
    cat89_status s = cat89_acset_size(c, source, sort, &n);
    if (s != CAT89_OK)
    {
        return s;
    }
    for (i = 0; i < n; ++i)
    {
        s = cat89_acset_component(c, match, sort, i, &old);
        if (s != CAT89_OK)
        {
            return s;
        }
        if (old >= ng || map[old] == ABSENT)
        {
            return CAT89_DOMAIN;
        }
        s = cat89_extension_vec_push(components, a, &map[old]);
        if (s != CAT89_OK)
        {
            return s;
        }
    }
    return CAT89_OK;
}

static cat89_status residual_sort(cat89_category *c, const cat89_obj *host,
                                  const cat89_obj *source,
                                  const cat89_rewriting_result *r,
                                  const cat89_mor *match, size_t sort,
                                  const cat89_allocator *a,
                                  cat89_extension_vec *components)
{
    size_t ng;
    void *ptr;
    size_t *map;
    cat89_status s = cat89_acset_size(c, host, sort, &ng);
    if (s != CAT89_OK)
    {
        return s;
    }
    s = array(a, ng, sizeof(*map), &ptr);
    if (s != CAT89_OK)
    {
        return s;
    }
    map = ptr;
    s = survival_map(c, r, sort, ng, map);
    if (s == CAT89_OK)
    {
        s = append_sort(c, match, source, sort, ng, map, a, components);
    }
    cat89_extension_free(a, map);
    return s;
}

static cat89_status residual(cat89_category *c, const cat89_obj *host,
                             const cat89_rewriting_result *r,
                             const cat89_mor *match, const cat89_allocator *a,
                             cat89_mor **out)
{
    const cat89_obj *source;
    size_t n = cat89_presentation_object_count(cat89_acset_schema(c));
    size_t i;
    cat89_extension_vec components;
    cat89_status s = cat89_dom(c, match, &source);
    *out = NULL;
    cat89_extension_vec_init(&components, sizeof(size_t));
    for (i = 0; i < n && s == CAT89_OK; ++i)
    {
        s = residual_sort(c, host, source, r, match, i, a, &components);
    }
    if (s == CAT89_OK)
    {
        s = cat89_acset_mor(c, source, r->result, components.data,
                            components.len, out);
    }
    cat89_extension_vec_free(&components, a);
    return s;
}

static cat89_status transport(cat89_category *c, const cat89_obj *host,
                              const cat89_rewriting_result *r, size_t n,
                              cat89_rewriting_candidate *pending,
                              const cat89_allocator *a)
{
    size_t i;
    cat89_mor *m;
    cat89_status s;
    for (i = 0; i < n; ++i)
    {
        s = residual(c, host, r, pending[i].match, a, &m);
        if (s != CAT89_OK)
        {
            return s;
        }
        cat89_mor_release(c, pending[i].match);
        pending[i].match = m;
    }
    return CAT89_OK;
}

static cat89_status apply_batch(cat89_category *c, const cat89_obj *host,
                                size_t n, cat89_rewriting_candidate *pending,
                                const cat89_allocator *a, const cat89_obj **out)
{
    size_t i;
    cat89_rewriting_result r;
    cat89_status s;
    for (i = 0; i < n; ++i)
    {
        s = cat89_rewriting_dpo(c, pending[i].left, pending[i].right,
                                pending[i].match, a, &r);
        if (s != CAT89_OK)
        {
            return s;
        }
        s = transport(c, host, &r, n - i - 1, pending + i + 1, a);
        host = r.result;
        cat89_rewriting_result_clear(c, &r);
        if (s != CAT89_OK)
        {
            return s;
        }
    }
    *out = host;
    return CAT89_OK;
}

cat89_status cat89_rewriting_batch(cat89_category *c, const cat89_obj *host,
                                   size_t count,
                                   const cat89_rewriting_candidate *candidates,
                                   const cat89_allocator *allocator,
                                   const cat89_obj **out)
{
    cat89_rewriting_candidate *pending;
    size_t retained = 0;
    size_t i;
    void *ptr;
    cat89_status s;
    if (!out)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    if (!cat89_acset_schema(c) || !cat89_owns_obj(c, host) ||
        (count && !candidates) ||
        (allocator &&
         (!allocator->alloc || !allocator->realloc || !allocator->free)))
    {
        return CAT89_INVALID;
    }
    if (count == 0)
    {
        *out = host;
        return CAT89_OK;
    }
    s = cat89_rewriting_conflicts(c, host, count, candidates, reject_conflict,
                                  NULL, allocator);
    if (s != CAT89_OK)
    {
        return s;
    }
    s = array(allocator, count, sizeof(*pending), &ptr);
    if (s != CAT89_OK)
    {
        return s;
    }
    pending = ptr;
    for (i = 0; i < count && s == CAT89_OK; ++i)
    {
        s = cat89_mor_retain(c, candidates[i].match);
        if (s == CAT89_OK)
        {
            pending[i] = candidates[i];
            ++retained;
        }
    }
    if (s == CAT89_OK)
    {
        s = apply_batch(c, host, count, pending, allocator, out);
    }
    for (i = 0; i < retained; ++i)
    {
        cat89_mor_release(c, pending[i].match);
    }
    cat89_extension_free(allocator, pending);
    return s;
}
