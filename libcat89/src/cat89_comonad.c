#include "cat89.h"
#include "cat89/functor.h"
#include "cat89/nat.h"
#include "cat89_priv.h"
#include <cat89/comonad.h>
#include <stddef.h>

struct cat89_comonad
{
    unsigned long refs;
    cat89_allocator allocator;
    cat89_functor *functor;
    cat89_nat *counit;
    cat89_nat *comultiplication;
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

static void destroy(cat89_comonad *v)
{
    cat89_nat_release(v->comultiplication);
    cat89_nat_release(v->counit);
    cat89_functor_release(v->functor);
    cat89_priv_free(&v->allocator, v);
}

cat89_status cat89_comonad_new(cat89_functor *functor, cat89_nat *counit,
                               cat89_nat *comultiplication,
                               const cat89_allocator *allocator,
                               cat89_comonad **out)
{
    cat89_category *c = cat89_functor_source(functor);
    cat89_comonad *v;
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    if (c == NULL || !endofunctor(functor, c) || !endonat(counit, c) ||
        !endonat(comultiplication, c))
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
    v->counit = NULL;
    v->comultiplication = NULL;
    st = cat89_functor_retain(functor);
    if (st == CAT89_OK)
    {
        v->functor = functor;
        st = cat89_nat_retain(counit);
    }
    if (st == CAT89_OK)
    {
        v->counit = counit;
        st = cat89_nat_retain(comultiplication);
    }
    if (st == CAT89_OK)
    {
        v->comultiplication = comultiplication;
    }
    if (st != CAT89_OK)
    {
        destroy(v);
        return st;
    }
    *out = v;
    return CAT89_OK;
}

cat89_status cat89_comonad_retain(cat89_comonad *v)
{
    return v == NULL ? CAT89_INVALID : cat89_priv_ref_inc(&v->refs);
}

void cat89_comonad_release(cat89_comonad *v)
{
    if (v != NULL && cat89_priv_ref_dec(&v->refs))
    {
        destroy(v);
    }
}

cat89_functor *cat89_comonad_functor(const cat89_comonad *v)
{
    return v == NULL ? NULL : v->functor;
}

cat89_nat *cat89_comonad_counit(const cat89_comonad *v)
{
    return v == NULL ? NULL : v->counit;
}

cat89_nat *cat89_comonad_comultiplication(const cat89_comonad *v)
{
    return v == NULL ? NULL : v->comultiplication;
}

cat89_status cat89_comonad_check(const cat89_comonad *v, const cat89_eq *eq,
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
        st = cat89_nat_component(v->counit, obj, &f[0]);
    }
    if (st == CAT89_OK)
    {
        st = cat89_nat_component(v->counit, t, &f[1]);
    }
    if (st == CAT89_OK)
    {
        st = cat89_functor_map_mor(v->functor, f[0], &f[2]);
    }
    if (st == CAT89_OK)
    {
        st = cat89_nat_component(v->comultiplication, obj, &f[3]);
    }
    if (st == CAT89_OK)
    {
        st = cat89_identity(c, t, &f[4]);
    }
    if (st == CAT89_OK)
    {
        st = cat89_compose(c, f[1], f[3], &f[5]);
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
        st = cat89_compose(c, f[2], f[3], &f[6]);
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
        st = cat89_nat_component(v->comultiplication, t, &f[7]);
    }
    if (st == CAT89_OK)
    {
        st = cat89_functor_map_mor(v->functor, f[3], &f[8]);
    }
    if (st == CAT89_OK)
    {
        st = cat89_compose(c, f[7], f[3], &f[5]);
    }
    if (st == CAT89_OK)
    {
        st = cat89_compose(c, f[8], f[3], &f[6]);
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
