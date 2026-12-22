#include "cat89.h"
#include "cat89/monoidal.h"
#include "cat89_priv.h"
#include <cat89/symmetric.h>
#include <stddef.h>

struct cat89_symmetric
{
    unsigned long refs;
    cat89_allocator allocator;
    cat89_monoidal *monoidal;
    cat89_symmetric_ops ops;
    void *ctx;
};

cat89_status cat89_symmetric_new(cat89_monoidal *m,
                                 const cat89_symmetric_ops *ops, void *ctx,
                                 const cat89_allocator *allocator,
                                 cat89_symmetric **out)
{
    cat89_symmetric *s;
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    if (m == NULL || ops == NULL || ops->swap == NULL)
    {
        return CAT89_INVALID;
    }
    if (!cat89_monoidal_is_strict(m))
    {
        return CAT89_NOT_SUPPORTED;
    }
    if (allocator == NULL)
    {
        allocator = cat89_allocator_default();
    }
    st = cat89_monoidal_retain(m);
    if (st != CAT89_OK)
    {
        return st;
    }
    s = cat89_priv_alloc(allocator, sizeof(*s));
    if (s == NULL)
    {
        cat89_monoidal_release(m);
        return CAT89_NOMEM;
    }
    s->refs = 1;
    s->allocator = *allocator;
    s->monoidal = m;
    s->ops = *ops;
    s->ctx = ctx;
    *out = s;
    return CAT89_OK;
}

cat89_status cat89_symmetric_retain(cat89_symmetric *s)
{
    return s == NULL ? CAT89_INVALID : cat89_priv_ref_inc(&s->refs);
}

void cat89_symmetric_release(cat89_symmetric *s)
{
    if (s != NULL && cat89_priv_ref_dec(&s->refs))
    {
        if (s->ops.destroy != NULL)
        {
            s->ops.destroy(s->ctx);
        }
        cat89_monoidal_release(s->monoidal);
        cat89_priv_free(&s->allocator, s);
    }
}

cat89_monoidal *cat89_symmetric_monoidal(const cat89_symmetric *s)
{
    return s == NULL ? NULL : s->monoidal;
}

cat89_status cat89_symmetric_swap(const cat89_symmetric *s, const cat89_obj *a,
                                  const cat89_obj *b, cat89_mor **out)
{
    cat89_category *c;
    const cat89_obj *ab = NULL;
    const cat89_obj *ba = NULL;
    const cat89_obj *dom = NULL;
    const cat89_obj *cod = NULL;
    cat89_mor *f = NULL;
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    if (s == NULL)
    {
        return CAT89_INVALID;
    }
    c = cat89_monoidal_category(s->monoidal);
    st = cat89_monoidal_tensor_obj(s->monoidal, a, b, &ab);
    if (st == CAT89_OK)
    {
        st = cat89_monoidal_tensor_obj(s->monoidal, b, a, &ba);
    }
    if (st == CAT89_OK)
    {
        st = s->ops.swap(s->ctx, a, b, &f);
    }
    if (st == CAT89_OK)
    {
        st = cat89_dom(c, f, &dom);
    }
    if (st == CAT89_OK)
    {
        st = cat89_cod(c, f, &cod);
    }
    if (st == CAT89_OK &&
        (!cat89_obj_same(c, ab, dom) || !cat89_obj_same(c, ba, cod)))
    {
        st = CAT89_DOMAIN;
    }
    if (st != CAT89_OK)
    {
        cat89_mor_release(c, f);
        return st;
    }
    *out = f;
    return CAT89_OK;
}

cat89_status cat89_symmetric_check_involution(const cat89_symmetric *s,
                                              const cat89_eq *eq,
                                              const cat89_obj *a,
                                              const cat89_obj *b, int *out)
{
    cat89_category *c;
    cat89_mor *f = NULL;
    cat89_mor *g = NULL;
    cat89_mor *gf = NULL;
    cat89_mor *id = NULL;
    const cat89_obj *dom = NULL;
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = 0;
    c = cat89_monoidal_category(cat89_symmetric_monoidal(s));
    if (c == NULL || cat89_eq_category(eq) != c)
    {
        return CAT89_INVALID;
    }
    st = cat89_symmetric_swap(s, a, b, &f);
    if (st == CAT89_OK)
    {
        st = cat89_symmetric_swap(s, b, a, &g);
    }
    if (st == CAT89_OK)
    {
        st = cat89_compose(c, g, f, &gf);
    }
    if (st == CAT89_OK)
    {
        st = cat89_dom(c, f, &dom);
    }
    if (st == CAT89_OK)
    {
        st = cat89_identity(c, dom, &id);
    }
    if (st == CAT89_OK)
    {
        st = cat89_mor_equal(eq, gf, id, out);
    }
    cat89_mor_release(c, f);
    cat89_mor_release(c, g);
    cat89_mor_release(c, gf);
    cat89_mor_release(c, id);
    return st;
}

static void release_many(cat89_category *c, cat89_mor **arrows, size_t n)
{
    size_t i;

    for (i = 0; i < n; ++i)
    {
        cat89_mor_release(c, arrows[i]);
    }
}

static cat89_status compare_paths(cat89_category *c, const cat89_eq *eq,
                                  cat89_mor *f, cat89_mor *g, cat89_mor *h,
                                  cat89_mor *k, int *out)
{
    cat89_mor *left = NULL;
    cat89_mor *right = NULL;
    cat89_status st;

    st = cat89_compose(c, g, f, &left);
    if (st == CAT89_OK)
    {
        st = cat89_compose(c, k, h, &right);
    }
    if (st == CAT89_OK)
    {
        st = cat89_mor_equal(eq, left, right, out);
    }
    cat89_mor_release(c, left);
    cat89_mor_release(c, right);
    return st;
}

cat89_status cat89_symmetric_check_naturality(const cat89_symmetric *s,
                                              const cat89_eq *eq, cat89_mor *f,
                                              cat89_mor *g, int *out)
{
    cat89_monoidal *m = cat89_symmetric_monoidal(s);
    cat89_category *c = cat89_monoidal_category(m);
    const cat89_obj *a = NULL;
    const cat89_obj *b = NULL;
    const cat89_obj *x = NULL;
    const cat89_obj *y = NULL;
    cat89_mor *arrows[4] = {NULL, NULL, NULL, NULL};
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = 0;
    if (c == NULL || cat89_eq_category(eq) != c)
    {
        return CAT89_INVALID;
    }
    st = cat89_dom(c, f, &a);
    if (st == CAT89_OK)
    {
        st = cat89_dom(c, g, &b);
    }
    if (st == CAT89_OK)
    {
        st = cat89_cod(c, f, &x);
    }
    if (st == CAT89_OK)
    {
        st = cat89_cod(c, g, &y);
    }
    if (st == CAT89_OK)
    {
        st = cat89_symmetric_swap(s, a, b, &arrows[0]);
    }
    if (st == CAT89_OK)
    {
        st = cat89_monoidal_tensor_mor(m, g, f, &arrows[1]);
    }
    if (st == CAT89_OK)
    {
        st = cat89_monoidal_tensor_mor(m, f, g, &arrows[2]);
    }
    if (st == CAT89_OK)
    {
        st = cat89_symmetric_swap(s, x, y, &arrows[3]);
    }
    if (st == CAT89_OK)
    {
        st = compare_paths(c, eq, arrows[0], arrows[1], arrows[2], arrows[3],
                           out);
    }
    release_many(c, arrows, 4);
    return st;
}

cat89_status cat89_symmetric_check_hexagon(const cat89_symmetric *s,
                                           const cat89_eq *eq,
                                           const cat89_obj *a,
                                           const cat89_obj *b,
                                           const cat89_obj *c, int *out)
{
    cat89_monoidal *m = cat89_symmetric_monoidal(s);
    cat89_category *category = cat89_monoidal_category(m);
    const cat89_obj *bc = NULL;
    cat89_mor *arrows[8] = {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL};
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = 0;
    if (category == NULL || cat89_eq_category(eq) != category)
    {
        return CAT89_INVALID;
    }
    st = cat89_monoidal_tensor_obj(m, b, c, &bc);
    if (st == CAT89_OK)
    {
        st = cat89_symmetric_swap(s, a, bc, &arrows[0]);
    }
    if (st == CAT89_OK)
    {
        st = cat89_symmetric_swap(s, a, b, &arrows[1]);
    }
    if (st == CAT89_OK)
    {
        st = cat89_identity(category, c, &arrows[2]);
    }
    if (st == CAT89_OK)
    {
        st = cat89_monoidal_tensor_mor(m, arrows[1], arrows[2], &arrows[3]);
    }
    if (st == CAT89_OK)
    {
        st = cat89_identity(category, b, &arrows[4]);
    }
    if (st == CAT89_OK)
    {
        st = cat89_symmetric_swap(s, a, c, &arrows[5]);
    }
    if (st == CAT89_OK)
    {
        st = cat89_monoidal_tensor_mor(m, arrows[4], arrows[5], &arrows[6]);
    }
    if (st == CAT89_OK)
    {
        st = cat89_compose(category, arrows[6], arrows[3], &arrows[7]);
    }
    if (st == CAT89_OK)
    {
        st = cat89_mor_equal(eq, arrows[0], arrows[7], out);
    }
    release_many(category, arrows, 8);
    return st;
}
