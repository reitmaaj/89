#include "cat89.h"
#include "cat89_priv.h"
#include <cat89/predicate.h>
#include <stddef.h>

struct cat89_predicate_doctrine
{
    unsigned long refs;
    cat89_category *category;
    const cat89_obj *truth;
    cat89_predicate_ops ops;
    cat89_status (*join)(void *, cat89_mor *, cat89_mor *, cat89_mor **);
    void *ctx;
    cat89_allocator allocator;
};

cat89_status cat89_predicate_new(cat89_category *category,
                                 const cat89_obj *truth,
                                 const cat89_predicate_ops *ops, void *ctx,
                                 const cat89_allocator *allocator,
                                 cat89_predicate_doctrine **out)
{
    cat89_predicate_doctrine *d;
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    if (!cat89_owns_obj(category, truth) || ops == NULL || ops->top == NULL ||
        ops->negate == NULL || ops->meet == NULL || ops->exists == NULL)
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
    d = cat89_priv_alloc(allocator, sizeof(*d));
    if (d == NULL)
    {
        cat89_category_release(category);
        return CAT89_NOMEM;
    }
    d->refs = 1;
    d->category = category;
    d->truth = truth;
    d->ops = *ops;
    d->join = NULL;
    d->ctx = ctx;
    d->allocator = *allocator;
    *out = d;
    return CAT89_OK;
}

cat89_status cat89_predicate_new_with_join(
    cat89_category *category, const cat89_obj *truth,
    const cat89_predicate_ops *ops,
    cat89_status (*join)(void *, cat89_mor *, cat89_mor *, cat89_mor **),
    void *ctx, const cat89_allocator *allocator, cat89_predicate_doctrine **out)
{
    cat89_status st;

    st = cat89_predicate_new(category, truth, ops, ctx, allocator, out);
    if (st == CAT89_OK)
    {
        (*out)->join = join;
    }
    return st;
}

cat89_status cat89_predicate_retain(cat89_predicate_doctrine *d)
{
    return d == NULL ? CAT89_INVALID : cat89_priv_ref_inc(&d->refs);
}

void cat89_predicate_release(cat89_predicate_doctrine *d)
{
    if (d != NULL && cat89_priv_ref_dec(&d->refs))
    {
        if (d->ops.destroy != NULL)
        {
            d->ops.destroy(d->ctx);
        }
        cat89_category_release(d->category);
        cat89_priv_free(&d->allocator, d);
    }
}

cat89_category *cat89_predicate_category(const cat89_predicate_doctrine *d)
{
    return d == NULL ? NULL : d->category;
}

const cat89_obj *cat89_predicate_truth(const cat89_predicate_doctrine *d)
{
    return d == NULL ? NULL : d->truth;
}

static cat89_status predicate_dom(const cat89_predicate_doctrine *d,
                                  const cat89_mor *p, const cat89_obj **out)
{
    const cat89_obj *cod = NULL;
    cat89_status st;

    if (d == NULL)
    {
        return CAT89_INVALID;
    }
    st = cat89_cod(d->category, p, &cod);
    if (st != CAT89_OK)
    {
        return st;
    }
    if (!cat89_obj_same(d->category, cod, d->truth))
    {
        return CAT89_DOMAIN;
    }
    return cat89_dom(d->category, p, out);
}

static cat89_status result(const cat89_predicate_doctrine *d,
                           const cat89_obj *domain, cat89_status st,
                           cat89_mor *p, cat89_mor **out)
{
    const cat89_obj *actual = NULL;

    if (st == CAT89_OK)
    {
        st = predicate_dom(d, p, &actual);
    }
    if (st == CAT89_OK && !cat89_obj_same(d->category, domain, actual))
    {
        st = CAT89_DOMAIN;
    }
    if (st != CAT89_OK)
    {
        cat89_mor_release(d->category, p);
        return st;
    }
    *out = p;
    return CAT89_OK;
}

cat89_status cat89_predicate_top(const cat89_predicate_doctrine *d,
                                 const cat89_obj *domain, cat89_mor **out)
{
    cat89_mor *p = NULL;
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    if (d == NULL || !cat89_owns_obj(d->category, domain))
    {
        return CAT89_INVALID;
    }
    st = d->ops.top(d->ctx, domain, &p);
    return result(d, domain, st, p, out);
}

cat89_status cat89_predicate_not(const cat89_predicate_doctrine *d,
                                 cat89_mor *p, cat89_mor **out)
{
    const cat89_obj *domain = NULL;
    cat89_mor *r = NULL;
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    st = predicate_dom(d, p, &domain);
    if (st != CAT89_OK)
    {
        return st;
    }
    st = d->ops.negate(d->ctx, p, &r);
    return result(d, domain, st, r, out);
}

cat89_status cat89_predicate_bottom(const cat89_predicate_doctrine *d,
                                    const cat89_obj *domain, cat89_mor **out)
{
    cat89_mor *p = NULL;
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    st = cat89_predicate_top(d, domain, &p);
    if (st == CAT89_OK)
    {
        st = cat89_predicate_not(d, p, out);
        cat89_mor_release(d->category, p);
    }
    return st;
}

static cat89_status binary(const cat89_predicate_doctrine *d, cat89_mor *p,
                           cat89_mor *q, cat89_mor **out, int joining)
{
    const cat89_obj *a = NULL;
    const cat89_obj *b = NULL;
    cat89_mor *r = NULL;
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    st = predicate_dom(d, p, &a);
    if (st == CAT89_OK)
    {
        st = predicate_dom(d, q, &b);
    }
    if (st != CAT89_OK)
    {
        return st;
    }
    if (!cat89_obj_same(d->category, a, b))
    {
        return CAT89_DOMAIN;
    }
    st = joining ? d->join(d->ctx, p, q, &r) : d->ops.meet(d->ctx, p, q, &r);
    return result(d, a, st, r, out);
}

cat89_status cat89_predicate_meet(const cat89_predicate_doctrine *d,
                                  cat89_mor *p, cat89_mor *q, cat89_mor **out)
{
    return binary(d, p, q, out, 0);
}

cat89_status cat89_predicate_join(const cat89_predicate_doctrine *d,
                                  cat89_mor *p, cat89_mor *q, cat89_mor **out)
{
    cat89_mor *np = NULL;
    cat89_mor *nq = NULL;
    cat89_mor *r = NULL;
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    if (d == NULL)
    {
        return CAT89_INVALID;
    }
    if (d->join != NULL)
    {
        return binary(d, p, q, out, 1);
    }
    st = cat89_predicate_not(d, p, &np);
    if (st == CAT89_OK)
    {
        st = cat89_predicate_not(d, q, &nq);
    }
    if (st == CAT89_OK)
    {
        st = cat89_predicate_meet(d, np, nq, &r);
    }
    if (st == CAT89_OK)
    {
        st = cat89_predicate_not(d, r, out);
    }
    cat89_mor_release(d->category, np);
    cat89_mor_release(d->category, nq);
    cat89_mor_release(d->category, r);
    return st;
}

cat89_status cat89_predicate_leq(const cat89_predicate_doctrine *d,
                                 const cat89_eq *eq, cat89_mor *p, cat89_mor *q,
                                 int *out)
{
    cat89_mor *r = NULL;
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = 0;
    if (d == NULL || cat89_eq_category(eq) != d->category)
    {
        return CAT89_INVALID;
    }
    st = cat89_predicate_meet(d, p, q, &r);
    if (st == CAT89_OK)
    {
        st = cat89_mor_equal(eq, p, r, out);
        cat89_mor_release(d->category, r);
    }
    return st;
}

cat89_status cat89_predicate_reindex(const cat89_predicate_doctrine *d,
                                     cat89_mor *f, cat89_mor *p,
                                     cat89_mor **out)
{
    const cat89_obj *domain = NULL;
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    st = predicate_dom(d, p, &domain);
    if (st != CAT89_OK)
    {
        return st;
    }
    return cat89_compose(d->category, p, f, out);
}

cat89_status cat89_predicate_exists(const cat89_predicate_doctrine *d,
                                    cat89_mor *f, cat89_mor *p, cat89_mor **out)
{
    const cat89_obj *a = NULL;
    const cat89_obj *b = NULL;
    const cat89_obj *domain = NULL;
    cat89_mor *r = NULL;
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    st = predicate_dom(d, p, &domain);
    if (st == CAT89_OK)
    {
        st = cat89_dom(d->category, f, &a);
    }
    if (st == CAT89_OK)
    {
        st = cat89_cod(d->category, f, &b);
    }
    if (st != CAT89_OK)
    {
        return st;
    }
    if (!cat89_obj_same(d->category, domain, a))
    {
        return CAT89_DOMAIN;
    }
    st = d->ops.exists(d->ctx, f, p, &r);
    return result(d, b, st, r, out);
}

cat89_status cat89_predicate_forall(const cat89_predicate_doctrine *d,
                                    cat89_mor *f, cat89_mor *p, cat89_mor **out)
{
    cat89_mor *np = NULL;
    cat89_mor *r = NULL;
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    if (d == NULL)
    {
        return CAT89_INVALID;
    }
    st = cat89_predicate_not(d, p, &np);
    if (st == CAT89_OK)
    {
        st = cat89_predicate_exists(d, f, np, &r);
    }
    if (st == CAT89_OK)
    {
        st = cat89_predicate_not(d, r, out);
    }
    cat89_mor_release(d->category, np);
    cat89_mor_release(d->category, r);
    return st;
}

static cat89_status check_pair(const cat89_predicate_doctrine *d,
                               const cat89_eq *eq, cat89_mor *a, cat89_mor *b,
                               cat89_mor *c, cat89_mor *e, int *out)
{
    int left = 0;
    int right = 0;
    cat89_status st;

    st = cat89_predicate_leq(d, eq, a, b, &left);
    if (st == CAT89_OK)
    {
        st = cat89_predicate_leq(d, eq, c, e, &right);
    }
    if (st == CAT89_OK)
    {
        *out = left == right;
    }
    return st;
}

cat89_status
cat89_predicate_check_adjunctions(const cat89_predicate_doctrine *d,
                                  const cat89_eq *eq, cat89_mor *f,
                                  cat89_mor *p, cat89_mor *q, int *out)
{
    cat89_mor *image = NULL;
    cat89_mor *preimage = NULL;
    cat89_mor *all = NULL;
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = 0;
    if (d == NULL || cat89_eq_category(eq) != d->category)
    {
        return CAT89_INVALID;
    }
    st = cat89_predicate_exists(d, f, p, &image);
    if (st == CAT89_OK)
    {
        st = cat89_predicate_reindex(d, f, q, &preimage);
    }
    if (st == CAT89_OK)
    {
        st = check_pair(d, eq, image, q, p, preimage, out);
    }
    if (st == CAT89_OK && *out)
    {
        *out = 0;
        st = cat89_predicate_forall(d, f, p, &all);
        if (st == CAT89_OK)
        {
            st = check_pair(d, eq, preimage, p, q, all, out);
        }
    }
    cat89_mor_release(d->category, image);
    cat89_mor_release(d->category, preimage);
    cat89_mor_release(d->category, all);
    return st;
}
