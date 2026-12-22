#include "cat89.h"
#include "cat89/predicate.h"
#include "cat89_finset_priv.h"
#include <cat89/extension.h>
#include <cat89/finset.h>
#include <string.h>

struct logic
{
    cat89_category *category;
    const cat89_obj *truth;
    cat89_allocator allocator;
};

static cat89_status top(void *ctx, const cat89_obj *obj, cat89_mor **out)
{
    struct logic *l = ctx;
    return cat89_priv_finset_top(l->category, obj, l->truth, out);
}

static cat89_status negate(void *ctx, cat89_mor *p, cat89_mor **out)
{
    struct logic *l = ctx;
    return cat89_priv_finset_boolean(l->category, p, NULL, 0, out);
}

static cat89_status meet(void *ctx, cat89_mor *p, cat89_mor *q, cat89_mor **out)
{
    struct logic *l = ctx;
    return cat89_priv_finset_boolean(l->category, p, q, 1, out);
}

static cat89_status join(void *ctx, cat89_mor *p, cat89_mor *q, cat89_mor **out)
{
    struct logic *l = ctx;
    return cat89_priv_finset_boolean(l->category, p, q, 2, out);
}

static cat89_status exists(void *ctx, cat89_mor *f, cat89_mor *p,
                           cat89_mor **out)
{
    struct logic *l = ctx;
    return cat89_priv_finset_exists(l->category, f, p, out);
}

static void destroy(void *ctx)
{
    struct logic *l = ctx;

    cat89_extension_free(&l->allocator, l);
}

static const cat89_predicate_ops ops = {top, negate, meet, exists, destroy};

cat89_status cat89_finset_predicate_new(cat89_category *category,
                                        const cat89_allocator *allocator,
                                        cat89_predicate_doctrine **out)
{
    struct logic *l;
    const cat89_obj *truth;
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    if (!cat89_finset_is_category(category))
    {
        return CAT89_INVALID;
    }
    if (allocator == NULL)
    {
        allocator = cat89_allocator_default();
    }
    st = cat89_finset_obj(category, 2, &truth);
    if (st != CAT89_OK)
    {
        return st;
    }
    l = cat89_extension_alloc(allocator, sizeof(*l));
    if (l == NULL)
    {
        return CAT89_NOMEM;
    }
    l->category = category;
    l->truth = truth;
    l->allocator = *allocator;
    st = cat89_predicate_new_with_join(category, truth, &ops, join, l,
                                       allocator, out);
    if (st != CAT89_OK)
    {
        destroy(l);
    }
    return st;
}
