#include <cat89.h>
#include <cat89/fixpoint.h>
#include <stddef.h>

static cat89_status parallel(cat89_category *c, cat89_mor *a, cat89_mor *b)
{
    const cat89_obj *x;
    const cat89_obj *y;
    cat89_status st;

    st = cat89_dom(c, a, &x);
    if (st == CAT89_OK)
    {
        st = cat89_dom(c, b, &y);
    }
    if (st != CAT89_OK)
    {
        return st;
    }
    if (!cat89_obj_same(c, x, y))
    {
        return CAT89_DOMAIN;
    }
    st = cat89_cod(c, a, &x);
    if (st == CAT89_OK)
    {
        st = cat89_cod(c, b, &y);
    }
    if (st != CAT89_OK)
    {
        return st;
    }
    return cat89_obj_same(c, x, y) ? CAT89_OK : CAT89_DOMAIN;
}

cat89_status cat89_fixpoint_iterate(cat89_category *c, const cat89_eq *eq,
                                    cat89_mor *seed, cat89_fixpoint_step step,
                                    void *ctx, size_t budget, cat89_mor **out,
                                    size_t *out_steps)
{
    cat89_mor *current;
    cat89_mor *next;
    cat89_status st;
    size_t i;
    int equal;

    if (out_steps != NULL)
    {
        *out_steps = 0;
    }
    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    if (c == NULL || cat89_eq_category(eq) != c || !cat89_owns_mor(c, seed) ||
        step == NULL)
    {
        return CAT89_INVALID;
    }
    st = cat89_mor_retain(c, seed);
    if (st != CAT89_OK)
    {
        return st;
    }
    current = seed;
    for (i = 0; i < budget; ++i)
    {
        next = NULL;
        st = step(ctx, current, &next);
        if (out_steps != NULL)
        {
            *out_steps = i + 1;
        }
        if (st == CAT89_OK)
        {
            st = parallel(c, current, next);
        }
        if (st == CAT89_OK)
        {
            st = cat89_mor_equal(eq, current, next, &equal);
        }
        cat89_mor_release(c, current);
        if (st != CAT89_OK)
        {
            cat89_mor_release(c, next);
            return st;
        }
        if (equal)
        {
            *out = next;
            return CAT89_OK;
        }
        current = next;
    }
    cat89_mor_release(c, current);
    return CAT89_NOT_FOUND;
}
