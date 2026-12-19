#include "cat89.h"
#include "cat89_priv.h"
#include <cat89/generator.h>
#include <stddef.h>

struct cat89_generator
{
    unsigned long refs;
    cat89_category *category;
    cat89_generator_ops ops;
    void *ctx;
    cat89_allocator allocator;
};

struct cat89_generator_iter
{
    cat89_generator *owner;
    const cat89_obj *source;
    void *inner;
    int done;
};

cat89_status cat89_generator_new(cat89_category *category,
                                 const cat89_generator_ops *ops, void *ctx,
                                 const cat89_allocator *allocator,
                                 cat89_generator **out)
{
    cat89_generator *g;
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    if (category == NULL || ops == NULL || ops->open == NULL ||
        ops->next == NULL || ops->close == NULL)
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
    g = cat89_priv_alloc(allocator, sizeof(*g));
    if (g == NULL)
    {
        cat89_category_release(category);
        return CAT89_NOMEM;
    }
    g->refs = 1;
    g->category = category;
    g->ops = *ops;
    g->ctx = ctx;
    g->allocator = *allocator;
    *out = g;
    return CAT89_OK;
}

cat89_status cat89_generator_retain(cat89_generator *g)
{
    return g == NULL ? CAT89_INVALID : cat89_priv_ref_inc(&g->refs);
}

void cat89_generator_release(cat89_generator *g)
{
    if (g != NULL && cat89_priv_ref_dec(&g->refs))
    {
        if (g->ops.destroy != NULL)
        {
            g->ops.destroy(g->ctx);
        }
        cat89_category_release(g->category);
        cat89_priv_free(&g->allocator, g);
    }
}

cat89_category *cat89_generator_category(const cat89_generator *g)
{
    return g == NULL ? NULL : g->category;
}

cat89_status cat89_generator_iter_open(cat89_generator *g,
                                       const cat89_obj *source,
                                       cat89_generator_iter **out)
{
    cat89_generator_iter *iter;
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    if (g == NULL || !cat89_owns_obj(g->category, source))
    {
        return CAT89_INVALID;
    }
    st = cat89_generator_retain(g);
    if (st != CAT89_OK)
    {
        return st;
    }
    iter = cat89_priv_alloc(&g->allocator, sizeof(*iter));
    if (iter == NULL)
    {
        cat89_generator_release(g);
        return CAT89_NOMEM;
    }
    iter->owner = g;
    iter->source = source;
    iter->inner = NULL;
    iter->done = 0;
    st = g->ops.open(g->ctx, source, &iter->inner);
    if (st != CAT89_OK)
    {
        cat89_priv_free(&g->allocator, iter);
        cat89_generator_release(g);
        return st;
    }
    *out = iter;
    return CAT89_OK;
}

static cat89_status validate(cat89_generator_iter *iter, cat89_mor *mor,
                             int done)
{
    const cat89_obj *dom;
    cat89_category *c = iter->owner->category;
    cat89_status st;

    if (done == 1)
    {
        return mor == NULL ? CAT89_OK : CAT89_INVALID;
    }
    if (done != 0)
    {
        return CAT89_INVALID;
    }
    st = cat89_dom(c, mor, &dom);
    if (st != CAT89_OK)
    {
        return st;
    }
    return cat89_obj_same(c, dom, iter->source) ? CAT89_OK : CAT89_DOMAIN;
}

cat89_status cat89_generator_iter_next(cat89_generator_iter *iter,
                                       cat89_mor **out_mor, int *out_done)
{
    cat89_mor *mor = NULL;
    int done = 0;
    cat89_status st;
    cat89_generator *g;

    if (out_mor != NULL)
    {
        *out_mor = NULL;
    }
    if (out_done != NULL)
    {
        *out_done = 0;
    }
    if (iter == NULL || out_mor == NULL || out_done == NULL)
    {
        return CAT89_INVALID;
    }
    if (iter->done)
    {
        *out_done = 1;
        return CAT89_OK;
    }
    g = iter->owner;
    st = g->ops.next(g->ctx, iter->inner, &mor, &done);
    if (st == CAT89_OK)
    {
        st = validate(iter, mor, done);
    }
    if (st != CAT89_OK)
    {
        cat89_mor_release(g->category, mor);
        return st;
    }
    iter->done = done;
    *out_mor = mor;
    *out_done = done;
    return CAT89_OK;
}

void cat89_generator_iter_close(cat89_generator_iter *iter)
{
    cat89_generator *g;

    if (iter == NULL)
    {
        return;
    }
    g = iter->owner;
    g->ops.close(g->ctx, iter->inner);
    cat89_priv_free(&g->allocator, iter);
    cat89_generator_release(g);
}
