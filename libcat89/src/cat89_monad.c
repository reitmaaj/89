#include "cat89.h"
#include "cat89/functor.h"
#include "cat89/nat.h"
#include "cat89_priv.h"
#include <cat89/monad.h>
#include <stddef.h>

struct cat89_monad
{
    unsigned long refs;
    cat89_allocator allocator;
    cat89_functor *functor;
    cat89_nat *unit;
    cat89_nat *multiplication;
};

static int endofunctor(const cat89_functor *f, const cat89_category *c)
{
    return f != NULL && cat89_functor_source(f) == c &&
           cat89_functor_target(f) == c;
}

static int endonat(const cat89_nat *eta, const cat89_category *c)
{
    return eta != NULL && endofunctor(cat89_nat_source(eta), c) &&
           endofunctor(cat89_nat_target(eta), c);
}

static void destroy(cat89_monad *v)
{
    cat89_nat_release(v->multiplication);
    cat89_nat_release(v->unit);
    cat89_functor_release(v->functor);
    cat89_priv_free(&v->allocator, v);
}

cat89_status cat89_monad_new(cat89_functor *functor, cat89_nat *unit,
                             cat89_nat *multiplication,
                             const cat89_allocator *allocator,
                             cat89_monad **out)
{
    cat89_category *c = cat89_functor_source(functor);
    cat89_monad *v;
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    if (c == NULL || !endofunctor(functor, c) || !endonat(unit, c) ||
        !endonat(multiplication, c))
    {
        return CAT89_INVALID;
    }
    if (allocator == NULL)
    {
        allocator = cat89_allocator_default();
    }
    v = cat89_priv_alloc(allocator, sizeof(*v));
    if (v == NULL)
    {
        return CAT89_NOMEM;
    }
    v->refs = 1;
    v->allocator = *allocator;
    v->functor = NULL;
    v->unit = NULL;
    v->multiplication = NULL;
    st = cat89_functor_retain(functor);
    if (st == CAT89_OK)
    {
        v->functor = functor;
        st = cat89_nat_retain(unit);
    }
    if (st == CAT89_OK)
    {
        v->unit = unit;
        st = cat89_nat_retain(multiplication);
    }
    if (st == CAT89_OK)
    {
        v->multiplication = multiplication;
    }
    if (st != CAT89_OK)
    {
        destroy(v);
        return st;
    }
    *out = v;
    return CAT89_OK;
}

cat89_status cat89_monad_retain(cat89_monad *v)
{
    return v == NULL ? CAT89_INVALID : cat89_priv_ref_inc(&v->refs);
}

void cat89_monad_release(cat89_monad *v)
{
    if (v != NULL && cat89_priv_ref_dec(&v->refs))
    {
        destroy(v);
    }
}

cat89_functor *cat89_monad_functor(const cat89_monad *v)
{
    return v == NULL ? NULL : v->functor;
}

cat89_nat *cat89_monad_unit(const cat89_monad *v)
{
    return v == NULL ? NULL : v->unit;
}

cat89_nat *cat89_monad_multiplication(const cat89_monad *v)
{
    return v == NULL ? NULL : v->multiplication;
}

cat89_status cat89_monad_check(const cat89_monad *v, const cat89_eq *eq,
                               const cat89_obj *obj, int *out)
{
    cat89_category *c;
    const cat89_obj *t;
    cat89_mor *f[10] = {NULL, NULL, NULL, NULL, NULL,
                        NULL, NULL, NULL, NULL, NULL};
    size_t i;
    int valid = 0;
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = 0;
    if (v == NULL)
    {
        return CAT89_INVALID;
    }
    c = cat89_functor_source(v->functor);
    if (cat89_eq_category(eq) != c || !cat89_owns_obj(c, obj))
    {
        return CAT89_INVALID;
    }
    st = cat89_functor_map_obj(v->functor, obj, &t);
    if (st == CAT89_OK)
    {
        st = cat89_nat_component(v->unit, obj, &f[0]);
    }
    if (st == CAT89_OK)
    {
        st = cat89_nat_component(v->unit, t, &f[1]);
    }
    if (st == CAT89_OK)
    {
        st = cat89_functor_map_mor(v->functor, f[0], &f[2]);
    }
    if (st == CAT89_OK)
    {
        st = cat89_nat_component(v->multiplication, obj, &f[3]);
    }
    if (st == CAT89_OK)
    {
        st = cat89_identity(c, t, &f[4]);
    }
    if (st == CAT89_OK)
    {
        st = cat89_compose(c, f[3], f[1], &f[5]);
    }
    if (st == CAT89_OK)
    {
        st = cat89_mor_equal(eq, f[5], f[4], &valid);
    }
    if (st != CAT89_OK || !valid)
    {
        goto done;
    }
    if (st == CAT89_OK)
    {
        st = cat89_compose(c, f[3], f[2], &f[6]);
    }
    if (st == CAT89_OK)
    {
        st = cat89_mor_equal(eq, f[6], f[4], &valid);
    }
    if (st != CAT89_OK || !valid)
    {
        goto done;
    }
    cat89_mor_release(c, f[5]);
    cat89_mor_release(c, f[6]);
    f[5] = NULL;
    f[6] = NULL;
    if (st == CAT89_OK)
    {
        st = cat89_nat_component(v->multiplication, t, &f[7]);
    }
    if (st == CAT89_OK)
    {
        st = cat89_functor_map_mor(v->functor, f[3], &f[8]);
    }
    if (st == CAT89_OK)
    {
        st = cat89_compose(c, f[3], f[7], &f[5]);
    }
    if (st == CAT89_OK)
    {
        st = cat89_compose(c, f[3], f[8], &f[6]);
    }
    if (st == CAT89_OK)
    {
        st = cat89_mor_equal(eq, f[5], f[6], out);
    }
done:
    for (i = 0; i < 10; ++i)
    {
        cat89_mor_release(c, f[i]);
    }
    return st;
}
