#include "cat89.h"
#include "cat89/functor.h"
#include "cat89/nat.h"
#include "cat89_priv.h"
#include <cat89/adjunction.h>
#include <stddef.h>

struct cat89_adjunction
{
    unsigned long refs;
    cat89_allocator allocator;
    cat89_functor *left;
    cat89_functor *right;
    cat89_nat *unit;
    cat89_nat *counit;
};

static int endofunctor(const cat89_functor *f, const cat89_category *c)
{
    return cat89_functor_source(f) == c && cat89_functor_target(f) == c;
}

static int endonat(const cat89_nat *n, const cat89_category *c)
{
    return n != NULL && endofunctor(cat89_nat_source(n), c) &&
           endofunctor(cat89_nat_target(n), c);
}

static void destroy(cat89_adjunction *a)
{
    cat89_functor_release(a->left);
    cat89_functor_release(a->right);
    cat89_nat_release(a->unit);
    cat89_nat_release(a->counit);
    cat89_priv_free(&a->allocator, a);
}

static cat89_status retain_parts(cat89_adjunction *a, cat89_functor *left,
                                 cat89_functor *right, cat89_nat *unit,
                                 cat89_nat *counit)
{
    cat89_status st;

    st = cat89_functor_retain(left);
    if (st == CAT89_OK)
    {
        a->left = left;
        st = cat89_functor_retain(right);
    }
    if (st == CAT89_OK)
    {
        a->right = right;
        st = cat89_nat_retain(unit);
    }
    if (st == CAT89_OK)
    {
        a->unit = unit;
        st = cat89_nat_retain(counit);
    }
    if (st == CAT89_OK)
    {
        a->counit = counit;
    }
    return st;
}

cat89_status cat89_adjunction_new(cat89_functor *left, cat89_functor *right,
                                  cat89_nat *unit, cat89_nat *counit,
                                  const cat89_allocator *allocator,
                                  cat89_adjunction **out)
{
    cat89_category *c = cat89_functor_source(left);
    cat89_category *d = cat89_functor_target(left);
    cat89_adjunction *a;
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    if (c == NULL || d == NULL || cat89_functor_source(right) != d ||
        cat89_functor_target(right) != c || !endonat(unit, c) ||
        !endonat(counit, d))
    {
        return CAT89_INVALID;
    }
    if (allocator == NULL)
    {
        allocator = cat89_allocator_default();
    }
    a = cat89_priv_alloc(allocator, sizeof(*a));
    if (a == NULL)
    {
        return CAT89_NOMEM;
    }
    a->refs = 1;
    a->allocator = *allocator;
    a->left = NULL;
    a->right = NULL;
    a->unit = NULL;
    a->counit = NULL;
    st = retain_parts(a, left, right, unit, counit);
    if (st != CAT89_OK)
    {
        destroy(a);
        return st;
    }
    *out = a;
    return CAT89_OK;
}

cat89_status cat89_adjunction_retain(cat89_adjunction *a)
{
    return a == NULL ? CAT89_INVALID : cat89_priv_ref_inc(&a->refs);
}

void cat89_adjunction_release(cat89_adjunction *a)
{
    if (a != NULL && cat89_priv_ref_dec(&a->refs))
    {
        destroy(a);
    }
}

cat89_functor *cat89_adjunction_left(const cat89_adjunction *a)
{
    return a == NULL ? NULL : a->left;
}

cat89_functor *cat89_adjunction_right(const cat89_adjunction *a)
{
    return a == NULL ? NULL : a->right;
}

cat89_nat *cat89_adjunction_unit(const cat89_adjunction *a)
{
    return a == NULL ? NULL : a->unit;
}

cat89_nat *cat89_adjunction_counit(const cat89_adjunction *a)
{
    return a == NULL ? NULL : a->counit;
}

static cat89_status triangle(cat89_category *c, const cat89_eq *eq,
                             const cat89_obj *obj, cat89_mor *first,
                             cat89_mor *second, int *out)
{
    cat89_mor *composite = NULL;
    cat89_mor *id = NULL;
    cat89_status st;

    st = cat89_compose(c, second, first, &composite);
    if (st == CAT89_OK)
    {
        st = cat89_identity(c, obj, &id);
    }
    if (st == CAT89_OK)
    {
        st = cat89_mor_equal(eq, composite, id, out);
    }
    cat89_mor_release(c, composite);
    cat89_mor_release(c, id);
    return st;
}

cat89_status cat89_adjunction_check_left(const cat89_adjunction *a,
                                         const cat89_eq *eq,
                                         const cat89_obj *obj, int *out)
{
    cat89_category *c;
    cat89_category *d;
    const cat89_obj *fobj;
    cat89_mor *eta = NULL;
    cat89_mor *feta = NULL;
    cat89_mor *eps = NULL;
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = 0;
    if (a == NULL)
    {
        return CAT89_INVALID;
    }
    c = cat89_functor_source(a->left);
    d = cat89_functor_target(a->left);
    if (cat89_eq_category(eq) != d)
    {
        return CAT89_INVALID;
    }
    st = cat89_functor_map_obj(a->left, obj, &fobj);
    if (st == CAT89_OK)
    {
        st = cat89_nat_component(a->unit, obj, &eta);
    }
    if (st == CAT89_OK)
    {
        st = cat89_functor_map_mor(a->left, eta, &feta);
    }
    if (st == CAT89_OK)
    {
        st = cat89_nat_component(a->counit, fobj, &eps);
    }
    if (st == CAT89_OK)
    {
        st = triangle(d, eq, fobj, feta, eps, out);
    }
    cat89_mor_release(c, eta);
    cat89_mor_release(d, feta);
    cat89_mor_release(d, eps);
    return st;
}

cat89_status cat89_adjunction_check_right(const cat89_adjunction *a,
                                          const cat89_eq *eq,
                                          const cat89_obj *obj, int *out)
{
    cat89_category *c;
    cat89_category *d;
    const cat89_obj *gobj;
    cat89_mor *eta = NULL;
    cat89_mor *eps = NULL;
    cat89_mor *geps = NULL;
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = 0;
    if (a == NULL)
    {
        return CAT89_INVALID;
    }
    c = cat89_functor_source(a->left);
    d = cat89_functor_target(a->left);
    if (cat89_eq_category(eq) != c)
    {
        return CAT89_INVALID;
    }
    st = cat89_functor_map_obj(a->right, obj, &gobj);
    if (st == CAT89_OK)
    {
        st = cat89_nat_component(a->unit, gobj, &eta);
    }
    if (st == CAT89_OK)
    {
        st = cat89_nat_component(a->counit, obj, &eps);
    }
    if (st == CAT89_OK)
    {
        st = cat89_functor_map_mor(a->right, eps, &geps);
    }
    if (st == CAT89_OK)
    {
        st = triangle(c, eq, gobj, eta, geps, out);
    }
    cat89_mor_release(c, eta);
    cat89_mor_release(d, eps);
    cat89_mor_release(c, geps);
    return st;
}
