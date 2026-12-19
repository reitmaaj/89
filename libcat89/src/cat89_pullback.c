#include "cat89.h"
#include "cat89/limit.h"
#include "cat89_priv.h"
#include <cat89/pullback.h>
#include <stddef.h>

struct cat89_pullback
{
    unsigned long refs;
    cat89_category *category;
    cat89_pullback_ops ops;
    void *ctx;
    cat89_allocator allocator;
};

cat89_status cat89_pullback_new(cat89_category *category,
                                const cat89_pullback_ops *ops, void *ctx,
                                const cat89_allocator *allocator,
                                cat89_pullback **out)
{
    cat89_pullback *p;
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    if (category == NULL || ops == NULL || ops->make == NULL)
    {
        return CAT89_INVALID;
    }
    if (allocator == NULL)
    {
        allocator = cat89_allocator_default();
    }
    st = cat89_category_retain(category);
    if (st != CAT89_OK)
    {
        return st;
    }
    p = cat89_priv_alloc(allocator, sizeof(*p));
    if (p == NULL)
    {
        cat89_category_release(category);
        return CAT89_NOMEM;
    }
    p->refs = 1;
    p->category = category;
    p->ops = *ops;
    p->ctx = ctx;
    p->allocator = *allocator;
    *out = p;
    return CAT89_OK;
}

cat89_category *cat89_pullback_category(const cat89_pullback *p)
{
    return p == NULL ? NULL : p->category;
}

cat89_status cat89_pullback_retain(cat89_pullback *p)
{
    return p == NULL ? CAT89_INVALID : cat89_priv_ref_inc(&p->refs);
}

void cat89_pullback_release(cat89_pullback *p)
{
    if (p != NULL && cat89_priv_ref_dec(&p->refs))
    {
        if (p->ops.destroy != NULL)
        {
            p->ops.destroy(p->ctx);
        }
        cat89_category_release(p->category);
        cat89_priv_free(&p->allocator, p);
    }
}

static cat89_status shared_codomain(const cat89_pullback *p, cat89_mor *f,
                                    cat89_mor *g)
{
    const cat89_obj *a;
    const cat89_obj *b;
    cat89_status st;

    st = cat89_cod(p->category, f, &a);
    if (st != CAT89_OK)
    {
        return st;
    }
    st = cat89_cod(p->category, g, &b);
    if (st != CAT89_OK)
    {
        return st;
    }
    return cat89_obj_same(p->category, a, b) ? CAT89_OK : CAT89_DOMAIN;
}

cat89_status cat89_pullback_make(const cat89_pullback *p, cat89_mor *f,
                                 cat89_mor *g, cat89_limit **out_limit,
                                 const cat89_obj **out_a,
                                 const cat89_obj **out_b,
                                 const cat89_obj **out_c)
{
    cat89_limit *limit = NULL;
    const cat89_obj *a = NULL;
    const cat89_obj *b = NULL;
    const cat89_obj *c = NULL;
    cat89_status st;

    if (out_a != NULL)
    {
        *out_a = NULL;
    }
    if (out_b != NULL)
    {
        *out_b = NULL;
    }
    if (out_c != NULL)
    {
        *out_c = NULL;
    }
    if (out_limit == NULL)
    {
        return CAT89_INVALID;
    }
    *out_limit = NULL;
    if (p == NULL || !cat89_owns_mor(p->category, f) ||
        !cat89_owns_mor(p->category, g))
    {
        return CAT89_INVALID;
    }
    st = shared_codomain(p, f, g);
    if (st != CAT89_OK)
    {
        return st;
    }
    st = p->ops.make(p->ctx, f, g, &limit, &a, &b, &c);
    if (st != CAT89_OK)
    {
        cat89_limit_release(limit);
        return st;
    }
    if (cat89_limit_category(limit) != p->category)
    {
        cat89_limit_release(limit);
        return CAT89_INVALID;
    }
    *out_limit = limit;
    if (out_a != NULL)
    {
        *out_a = a;
    }
    if (out_b != NULL)
    {
        *out_b = b;
    }
    if (out_c != NULL)
    {
        *out_c = c;
    }
    return CAT89_OK;
}
