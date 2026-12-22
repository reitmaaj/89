/* cat89_test_fixtures.c - exhaustive law verification over finite fixtures.
 *
 * The exhaustive identity/associativity sweep now lives in the library
 * (cat89_check_category_exhaustive, W5); this test drives it over every
 * reference fixture and independently cross-checks the object/morphism
 * cardinalities. test_exhaustive.c additionally compares the library's law-case
 * count against an independently written loop. */
#include "cat89.h"
#include <cat89/check.h>
#include <stdlib.h>

#include "finite_categories.h"
#include <test.h>

int cat89_test_failures = 0;

static cat89_status partial_obj_open(void *ctx, cat89_obj_iter **out)
{
    return cat89_obj_iter_open(ctx, out);
}

static void partial_obj_close(void *ctx, cat89_obj_iter *iter)
{
    cat89_obj_iter_close(ctx, iter);
}

static cat89_status partial_mor_open(void *ctx, cat89_mor_iter **out)
{
    return cat89_mor_iter_open(ctx, out);
}

static void partial_mor_close(void *ctx, cat89_mor_iter *iter)
{
    cat89_mor_iter_close(ctx, iter);
}

static cat89_status partial_hom_open(void *ctx, const cat89_obj *dom,
                                      const cat89_obj *cod,
                                      cat89_mor_iter **out)
{
    /* This adapter is used with the terminal fixture, where the only
     * hom-set contains every morphism. */
    (void)dom;
    (void)cod;
    return cat89_mor_iter_open(ctx, out);
}

static void check_partial_enumeration(void)
{
    static const cat89_enum_ops ops = {
        partial_obj_open, NULL, partial_obj_close,
        partial_mor_open, NULL, partial_mor_close,
        partial_hom_open, NULL
    };
    cat89_category *cat = NULL;
    cat89_eq *eq = NULL;
    cat89_enum *enumeration = NULL;
    cat89_enum *partial = NULL;
    cat89_obj_iter *oi = NULL;
    cat89_mor_iter *mi = NULL;
    const cat89_obj *object = NULL;
    const cat89_obj *result_obj;
    cat89_mor *identity = NULL;
    cat89_mor *result_mor;
    int done = 0;

    T_STATUS(cat89_fixture_build(CAT89_FIX_TERMINAL, &cat, &eq,
                                 &enumeration), CAT89_OK);
    T_STATUS(cat89_obj_iter_open(enumeration, &oi), CAT89_OK);
    T_STATUS(cat89_obj_iter_next(enumeration, oi, &object, &done),
             CAT89_OK);
    T_ASSERT(!done && object != NULL);
    cat89_obj_iter_close(enumeration, oi);
    T_STATUS(cat89_identity(cat, object, &identity), CAT89_OK);
    T_STATUS(cat89_enum_new(cat, &ops, enumeration, NULL, &partial),
             CAT89_OK);

    T_STATUS(cat89_obj_iter_open(partial, &oi), CAT89_OK);
    result_obj = object;
    T_STATUS(cat89_obj_iter_next(partial, oi, &result_obj, &done),
             CAT89_NOT_SUPPORTED);
    T_ASSERT(result_obj == NULL && done == 0);
    cat89_obj_iter_close(partial, oi);

    T_STATUS(cat89_mor_iter_open(partial, &mi), CAT89_OK);
    result_mor = identity;
    T_STATUS(cat89_mor_iter_next(partial, mi, &result_mor, &done),
             CAT89_NOT_SUPPORTED);
    T_ASSERT(result_mor == NULL && done == 0);
    cat89_mor_iter_close(partial, mi);

    T_STATUS(cat89_hom_iter_open(partial, object, object, &mi), CAT89_OK);
    result_mor = identity;
    T_STATUS(cat89_hom_iter_next(partial, mi, &result_mor, &done),
             CAT89_NOT_SUPPORTED);
    T_ASSERT(result_mor == NULL && done == 0);
    cat89_hom_iter_close(partial, mi);

    cat89_enum_release(partial);
    cat89_mor_release(cat, identity);
    cat89_eq_release(eq);
    cat89_enum_release(enumeration);
    cat89_category_release(cat);
}

static unsigned long count_objects(cat89_enum *enumeration)
{
    cat89_obj_iter *it = NULL;
    const cat89_obj *obj = NULL;
    int done = 0;
    unsigned long n = 0;

    if (cat89_obj_iter_open(enumeration, &it) != CAT89_OK)
    {
        return 0;
    }
    done = 0;
    while (!done)
    {
        obj = NULL;
        cat89_obj_iter_next(enumeration, it, &obj, &done);
        if (!done)
        {
            n = n + 1;
        }
    }
    cat89_obj_iter_close(enumeration, it);
    return n;
}

/* Count all morphisms (owned) and release them. */
static unsigned long count_morphisms(cat89_category *cat,
                                     cat89_enum *enumeration)
{
    cat89_mor_iter *it = NULL;
    cat89_mor *mor = NULL;
    int done = 0;
    unsigned long n = 0;

    if (cat89_mor_iter_open(enumeration, &it) != CAT89_OK)
    {
        return 0;
    }
    done = 0;
    while (!done)
    {
        mor = NULL;
        cat89_mor_iter_next(enumeration, it, &mor, &done);
        if (!done)
        {
            cat89_mor_release(cat, mor);
            n = n + 1;
        }
    }
    cat89_mor_iter_close(enumeration, it);
    return n;
}

static void check_fixture(enum cat89_fixture_kind kind,
                          unsigned long expect_obj, unsigned long expect_mor)
{
    cat89_category *cat = NULL;
    cat89_eq *eq = NULL;
    cat89_enum *enumeration = NULL;
    cat89_check_result res;
    unsigned long no;

    T_STATUS(cat89_fixture_build(kind, &cat, &eq, &enumeration), CAT89_OK);
    T_ASSERT(cat != NULL);

    no = count_objects(enumeration);
    T_EQ_UL(no, expect_obj);
    T_EQ_UL(count_morphisms(cat, enumeration), expect_mor);

    /* the exhaustive law sweep now lives in the library */
    res.checked = 0;
    res.failed = 0;
    T_STATUS(cat89_check_category_exhaustive(cat, eq, enumeration, &res),
             CAT89_OK);
    T_EQ_UL(res.failed, 0);
    T_ASSERT(res.checked > 0);

    cat89_eq_release(eq);
    cat89_enum_release(enumeration);
    cat89_category_release(cat);
}

int main(void)
{
    T_START();
    check_partial_enumeration();
    check_fixture(CAT89_FIX_TERMINAL, 1, 1);
    check_fixture(CAT89_FIX_DISCRETE2, 2, 2);
    check_fixture(CAT89_FIX_ARROW, 2, 3);
    check_fixture(CAT89_FIX_COMP2, 3, 6);
    check_fixture(CAT89_FIX_C2_GROUPOID, 1, 2);
    return T_END() ? 0 : 1;
}
