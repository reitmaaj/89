#include "cat89.h"
#include "cat89/cocone.h"
#include "cat89/colimit.h"
#include "cat89/cone.h"
#include "cat89/construct.h"
#include "cat89/diagram.h"
#include "cat89/functor.h"
#include "cat89/limit.h"
#include <cat89/check.h>
#include <cat89/finset.h>
#include <cat89/finset_construct.h>
#include <cat89/shape.h>
#include <stddef.h>
#include <test.h>

int cat89_test_failures = 0;

struct data
{
    cat89_category *shape;
    cat89_category *sets;
    const cat89_obj *point[3];
    const cat89_obj *image[3];
    cat89_mor *f;
    cat89_mor *g;
    size_t count;
};

static size_t index_of(struct data *d, const cat89_obj *obj)
{
    size_t i;

    for (i = 0; i < d->count; ++i)
    {
        if (cat89_obj_same(d->shape, d->point[i], obj))
        {
            break;
        }
    }
    return i;
}

static cat89_status map_obj(void *ctx, const cat89_obj *obj,
                            const cat89_obj **out)
{
    struct data *d = ctx;
    size_t i = index_of(d, obj);

    if (i == d->count)
    {
        return CAT89_INVALID;
    }
    *out = d->image[i];
    return CAT89_OK;
}

static cat89_status map_mor(void *ctx, cat89_mor *mor, cat89_mor **out)
{
    struct data *d = ctx;
    const cat89_obj *a;
    const cat89_obj *b;
    size_t i;
    size_t j;
    cat89_status st;

    st = cat89_dom(d->shape, mor, &a);
    if (st == CAT89_OK)
    {
        st = cat89_cod(d->shape, mor, &b);
    }
    if (st != CAT89_OK)
    {
        return st;
    }
    i = index_of(d, a);
    j = index_of(d, b);
    if (i == j && i < d->count)
    {
        return cat89_identity(d->sets, d->image[i], out);
    }
    if (j != 2 || i > 1)
    {
        return CAT89_INVALID;
    }
    *out = i == 0 ? d->f : d->g;
    return cat89_mor_retain(d->sets, *out);
}

static void check_identity(cat89_category *c, cat89_eq *eq, const cat89_obj *a,
                           cat89_mor *mor)
{
    cat89_mor *id = NULL;
    int equal;

    T_STATUS(cat89_identity(c, a, &id), CAT89_OK);
    T_STATUS(cat89_mor_equal(eq, mor, id, &equal), CAT89_OK);
    T_ASSERT(equal);
    cat89_mor_release(c, id);
}

static void check_diagram(enum cat89_shape_kind kind, size_t count,
                          size_t limit_size, size_t colimit_size)
{
    struct data d = {0};
    static const cat89_functor_ops ops = {map_obj, map_mor, NULL};
    cat89_eq *eq = NULL;
    cat89_enum *enumeration = NULL;
    cat89_obj_iter *it = NULL;
    cat89_diagram *diagram = NULL;
    cat89_limit *limit = NULL;
    cat89_colimit *colimit = NULL;
    cat89_cone *cone;
    cat89_cocone *cocone;
    cat89_mor *mediator = NULL;
    const cat89_construct_ops *provider = cat89_finset_construct_provider();
    size_t i;
    size_t n;
    size_t f[] = {0, 1, 0};
    size_t g[] = {0, 0, 1, 1};
    int done;
    int valid;

    d.count = count;
    T_STATUS(cat89_finset_category_new(NULL, &d.sets, &eq), CAT89_OK);
    T_STATUS(cat89_shape_category_new(kind, NULL, &d.shape, NULL, &enumeration),
             CAT89_OK);
    T_STATUS(cat89_obj_iter_open(enumeration, &it), CAT89_OK);
    for (i = 0; i < count; ++i)
    {
        T_STATUS(cat89_obj_iter_next(enumeration, it, &d.point[i], &done),
                 CAT89_OK);
        T_ASSERT(!done);
    }
    cat89_obj_iter_close(enumeration, it);
    T_STATUS(cat89_finset_obj(d.sets, 3, &d.image[0]), CAT89_OK);
    T_STATUS(cat89_finset_obj(d.sets, 4, &d.image[1]), CAT89_OK);
    T_STATUS(cat89_finset_obj(d.sets, 2, &d.image[2]), CAT89_OK);
    T_STATUS(cat89_finset_mor(d.sets, d.image[0], d.image[2], f, 3, &d.f),
             CAT89_OK);
    T_STATUS(cat89_finset_mor(d.sets, d.image[1], d.image[2], g, 4, &d.g),
             CAT89_OK);
    T_STATUS(cat89_functor_new(d.shape, d.sets, &ops, &d, NULL, &diagram),
             CAT89_OK);
    T_STATUS(cat89_construct_limit(provider, NULL, diagram, enumeration, NULL,
                                   &limit),
             CAT89_OK);
    T_STATUS(cat89_construct_colimit(provider, NULL, diagram, enumeration, NULL,
                                     &colimit),
             CAT89_OK);
    cone = cat89_limit_cone(limit);
    cocone = cat89_colimit_cocone(colimit);
    T_STATUS(cat89_finset_cardinality(d.sets, cat89_cone_apex(cone), &n),
             CAT89_OK);
    T_EQ_UL(n, limit_size);
    T_STATUS(cat89_finset_cardinality(d.sets, cat89_cocone_apex(cocone), &n),
             CAT89_OK);
    T_EQ_UL(n, colimit_size);
    T_STATUS(cat89_check_cone(cone, eq, enumeration, &valid), CAT89_OK);
    T_ASSERT(valid);
    T_STATUS(cat89_check_cocone(cocone, eq, enumeration, &valid), CAT89_OK);
    T_ASSERT(valid);
    T_STATUS(cat89_limit_factor(limit, cone, &mediator), CAT89_OK);
    check_identity(d.sets, eq, cat89_cone_apex(cone), mediator);
    cat89_mor_release(d.sets, mediator);
    T_STATUS(cat89_colimit_factor(colimit, cocone, &mediator), CAT89_OK);
    check_identity(d.sets, eq, cat89_cocone_apex(cocone), mediator);
    cat89_mor_release(d.sets, mediator);
    cat89_limit_release(limit);
    cat89_colimit_release(colimit);
    cat89_functor_release(diagram);
    cat89_mor_release(d.sets, d.f);
    cat89_mor_release(d.sets, d.g);
    cat89_enum_release(enumeration);
    cat89_category_release(d.shape);
    cat89_eq_release(eq);
    cat89_category_release(d.sets);
}

int main(void)
{
    T_START();
    check_diagram(CAT89_SHAPE_EMPTY, 0, 1, 0);
    check_diagram(CAT89_SHAPE_DISCRETE2, 2, 12, 7);
    check_diagram(CAT89_SHAPE_SPAN, 3, 6, 2);
    return T_END() ? 0 : 1;
}
