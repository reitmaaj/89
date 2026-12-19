#include "cat89.h"
#include "cat89/cone.h"
#include "cat89/functor.h"
#include "cat89/limit.h"
#include "cat89/pullback.h"
#include <cat89/extension.h>
#include <cat89/finset.h>
#include <cat89/shape.h>
#include <stdlib.h>

struct pair
{
    size_t a;
    size_t b;
};

struct pb
{
    unsigned long refs;
    cat89_allocator allocator;
    cat89_category *category;
    cat89_category *shape;
    const cat89_obj *point[3];
    const cat89_obj *object[3];
    const cat89_obj *apex;
    cat89_mor *arrow[2];
    cat89_mor *leg[3];
    cat89_extension_vec pairs;
};

struct provider
{
    cat89_allocator allocator;
    cat89_category *category;
    cat89_mor *indexed_right;
    struct pair *index;
    size_t index_count;
};

static void pb_release(void *ctx)
{
    struct pb *p = ctx;
    size_t i;

    if (!cat89_extension_ref_dec(&p->refs))
    {
        return;
    }
    for (i = 0; i < 2; ++i)
    {
        cat89_mor_release(p->category, p->arrow[i]);
    }
    for (i = 0; i < 3; ++i)
    {
        cat89_mor_release(p->category, p->leg[i]);
    }
    cat89_extension_vec_free(&p->pairs, &p->allocator);
    cat89_extension_free(&p->allocator, p);
}

static struct pb *pb_new(const struct provider *provider)
{
    struct pb *p;

    p = cat89_extension_alloc(&provider->allocator, sizeof(*p));
    if (p != NULL)
    {
        p->refs = 1;
        p->allocator = provider->allocator;
        p->category = provider->category;
        p->shape = NULL;
        p->apex = NULL;
        p->arrow[0] = NULL;
        p->arrow[1] = NULL;
        p->leg[0] = NULL;
        p->leg[1] = NULL;
        p->leg[2] = NULL;
        cat89_extension_vec_init(&p->pairs, sizeof(struct pair));
    }
    return p;
}

static size_t point_index(const struct pb *p, const cat89_obj *obj)
{
    size_t i;

    for (i = 0; i < 3; ++i)
    {
        if (cat89_obj_same(p->shape, p->point[i], obj))
        {
            return i;
        }
    }
    return 3;
}

static cat89_status map_obj(void *ctx, const cat89_obj *obj,
                            const cat89_obj **out)
{
    struct pb *p = ctx;
    size_t i = point_index(p, obj);

    if (i == 3)
    {
        return CAT89_INVALID;
    }
    *out = p->object[i];
    return CAT89_OK;
}

static cat89_status owned(cat89_category *c, cat89_mor *m, cat89_mor **out)
{
    cat89_status st = cat89_mor_retain(c, m);

    if (st == CAT89_OK)
    {
        *out = m;
    }
    return st;
}

static cat89_status map_mor(void *ctx, cat89_mor *mor, cat89_mor **out)
{
    struct pb *p = ctx;
    const cat89_obj *a;
    const cat89_obj *b;
    cat89_status st;
    size_t i;
    size_t j;

    st = cat89_dom(p->shape, mor, &a);
    if (st != CAT89_OK)
    {
        return st;
    }
    st = cat89_cod(p->shape, mor, &b);
    if (st != CAT89_OK)
    {
        return st;
    }
    i = point_index(p, a);
    j = point_index(p, b);
    if (i == j && i < 3)
    {
        return cat89_identity(p->category, p->object[i], out);
    }
    if (i < 2 && j == 2)
    {
        return owned(p->category, p->arrow[i], out);
    }
    return CAT89_INVALID;
}

static cat89_status leg(void *ctx, const cat89_obj *obj, cat89_mor **out)
{
    struct pb *p = ctx;
    size_t i = point_index(p, obj);

    if (i == 3)
    {
        return CAT89_INVALID;
    }
    return owned(p->category, p->leg[i], out);
}

static int pair_compare(const void *left, const void *right)
{
    const struct pair *a = left;
    const struct pair *b = right;

    if (a->a != b->a)
    {
        return a->a < b->a ? -1 : 1;
    }
    if (a->b != b->b)
    {
        return a->b < b->b ? -1 : 1;
    }
    return 0;
}

static size_t lower(const struct pair *pairs, size_t n, const struct pair *key)
{
    size_t lo = 0;
    size_t hi = n;
    size_t mid;

    while (lo < hi)
    {
        mid = lo + (hi - lo) / 2;
        if (pair_compare(&pairs[mid], key) < 0)
        {
            lo = mid + 1;
        }
        else
        {
            hi = mid;
        }
    }
    return lo;
}

static cat89_status array_new(const cat89_allocator *allocator, size_t n,
                              size_t elem, void **out)
{
    size_t bytes;
    cat89_status st;

    *out = NULL;
    if (n == 0)
    {
        return CAT89_OK;
    }
    st = cat89_extension_size_mul(n, elem, &bytes);
    if (st != CAT89_OK)
    {
        return st;
    }
    *out = cat89_extension_alloc(allocator, bytes);
    return *out == NULL ? CAT89_NOMEM : CAT89_OK;
}

static cat89_status index_right(struct pb *p, size_t n, struct pair **out)
{
    void *mem;
    struct pair *index;
    size_t i;
    cat89_status st;

    *out = NULL;
    st = array_new(&p->allocator, n, sizeof(*index), &mem);
    if (st != CAT89_OK)
    {
        return st;
    }
    index = mem;
    for (i = 0; i < n; ++i)
    {
        st = cat89_finset_apply(p->category, p->arrow[1], i, &index[i].a);
        if (st != CAT89_OK)
        {
            cat89_extension_free(&p->allocator, index);
            return st;
        }
        index[i].b = i;
    }
    if (n > 1)
    {
        qsort(index, n, sizeof(*index), pair_compare);
    }
    *out = index;
    return CAT89_OK;
}

static cat89_status match_left(struct pb *p, size_t i, const struct pair *index,
                               size_t n)
{
    struct pair key;
    struct pair match;
    size_t j;
    cat89_status st;

    st = cat89_finset_apply(p->category, p->arrow[0], i, &key.a);
    if (st != CAT89_OK)
    {
        return st;
    }
    key.b = 0;
    j = lower(index, n, &key);
    match.a = i;
    while (j < n && index[j].a == key.a)
    {
        match.b = index[j].b;
        st = cat89_extension_vec_push(&p->pairs, &p->allocator, &match);
        if (st != CAT89_OK)
        {
            return st;
        }
        ++j;
    }
    return CAT89_OK;
}

static cat89_status ensure_index(struct provider *provider, struct pb *p,
                                 size_t n)
{
    struct pair *index = NULL;
    cat89_status st;
    if (provider->indexed_right == p->arrow[1])
    {
        return CAT89_OK;
    }
    st = index_right(p, n, &index);
    if (st != CAT89_OK)
    {
        return st;
    }
    st = cat89_mor_retain(p->category, p->arrow[1]);
    if (st != CAT89_OK)
    {
        cat89_extension_free(&p->allocator, index);
        return st;
    }
    cat89_mor_release(provider->category, provider->indexed_right);
    cat89_extension_free(&provider->allocator, provider->index);
    provider->indexed_right = p->arrow[1];
    provider->index = index;
    provider->index_count = n;
    return CAT89_OK;
}

static cat89_status matches(struct pb *p, struct provider *provider)
{
    size_t a;
    size_t b;
    size_t i;
    cat89_status st;

    st = cat89_finset_cardinality(p->category, p->object[0], &a);
    if (st == CAT89_OK)
    {
        st = cat89_finset_cardinality(p->category, p->object[1], &b);
    }
    if (st == CAT89_OK)
    {
        st = ensure_index(provider, p, b);
    }
    if (st == CAT89_OK)
    {
        for (i = 0; i < a && st == CAT89_OK; ++i)
        {
            st = match_left(p, i, provider->index, provider->index_count);
        }
    }
    return st;
}

static cat89_status projection(struct pb *p, size_t which)
{
    void *mem;
    size_t *map;
    const struct pair *pairs = p->pairs.data;
    size_t i;
    cat89_status st;

    st = array_new(&p->allocator, p->pairs.len, sizeof(*map), &mem);
    if (st != CAT89_OK)
    {
        return st;
    }
    map = mem;
    for (i = 0; i < p->pairs.len; ++i)
    {
        map[i] = which == 0 ? pairs[i].a : pairs[i].b;
    }
    st = cat89_finset_mor(p->category, p->apex, p->object[which], map,
                          p->pairs.len, &p->leg[which]);
    if (map != NULL)
    {
        cat89_extension_free(&p->allocator, map);
    }
    return st;
}

static cat89_status setup_legs(struct pb *p, struct provider *provider)
{
    cat89_status st;

    st = matches(p, provider);
    if (st == CAT89_OK)
    {
        st = cat89_finset_obj(p->category, p->pairs.len, &p->apex);
    }
    if (st == CAT89_OK)
    {
        st = projection(p, 0);
    }
    if (st == CAT89_OK)
    {
        st = projection(p, 1);
    }
    if (st == CAT89_OK)
    {
        st = cat89_compose(p->category, p->arrow[0], p->leg[0], &p->leg[2]);
    }
    return st;
}

static cat89_status factor_index(struct pb *p, cat89_mor **legs, size_t i,
                                 size_t *out)
{
    struct pair key;
    const struct pair *pairs = p->pairs.data;
    size_t j;
    size_t c;
    size_t d;
    cat89_status st;

    st = cat89_finset_apply(p->category, legs[0], i, &key.a);
    if (st == CAT89_OK)
    {
        st = cat89_finset_apply(p->category, legs[1], i, &key.b);
    }
    if (st != CAT89_OK)
    {
        return st;
    }
    j = lower(pairs, p->pairs.len, &key);
    if (j == p->pairs.len || pair_compare(&pairs[j], &key) != 0)
    {
        return CAT89_NOT_FOUND;
    }
    st = cat89_finset_apply(p->category, legs[2], i, &c);
    if (st == CAT89_OK)
    {
        st = cat89_finset_apply(p->category, p->leg[2], j, &d);
    }
    if (st != CAT89_OK)
    {
        return st;
    }
    if (c != d)
    {
        return CAT89_NOT_FOUND;
    }
    *out = j;
    return CAT89_OK;
}

static cat89_status factor_leg(struct pb *p, const cat89_cone *candidate,
                               size_t which, cat89_mor **out)
{
    const cat89_obj *a;
    const cat89_obj *b;
    cat89_status st;

    st = cat89_cone_leg(candidate, p->point[which], out);
    if (st == CAT89_OK)
    {
        st = cat89_dom(p->category, *out, &a);
    }
    if (st == CAT89_OK)
    {
        st = cat89_cod(p->category, *out, &b);
    }
    if (st == CAT89_OK &&
        (!cat89_obj_same(p->category, a, cat89_cone_apex(candidate)) ||
         !cat89_obj_same(p->category, b, p->object[which])))
    {
        st = CAT89_DOMAIN;
    }
    return st;
}

static cat89_status factor(void *ctx, const cat89_cone *candidate,
                           cat89_mor **out)
{
    struct pb *p = ctx;
    cat89_mor *legs[3] = {NULL, NULL, NULL};
    size_t n;
    size_t i;
    void *mem = NULL;
    size_t *map;
    const cat89_obj *apex = cat89_cone_apex(candidate);
    cat89_status st;

    st = cat89_finset_cardinality(p->category, apex, &n);
    for (i = 0; i < 3 && st == CAT89_OK; ++i)
    {
        st = factor_leg(p, candidate, i, &legs[i]);
    }
    if (st == CAT89_OK)
    {
        st = array_new(&p->allocator, n, sizeof(size_t), &mem);
    }
    map = mem;
    if (st == CAT89_OK)
    {
        for (i = 0; i < n && st == CAT89_OK; ++i)
        {
            st = factor_index(p, legs, i, &map[i]);
        }
    }
    if (st == CAT89_OK)
    {
        st = cat89_finset_mor(p->category, apex, p->apex, map, n, out);
    }
    for (i = 0; i < 3; ++i)
    {
        cat89_mor_release(p->category, legs[i]);
    }
    if (mem != NULL)
    {
        cat89_extension_free(&p->allocator, mem);
    }
    return st;
}

static const cat89_functor_ops diagram_ops = {map_obj, map_mor, pb_release};
static const cat89_cone_ops cone_ops = {leg, pb_release};
static const cat89_limit_ops limit_ops = {factor, NULL};

static cat89_status points(struct pb *p, cat89_enum *enumeration)
{
    cat89_obj_iter *iter;
    size_t i;
    int done;
    cat89_status st;

    st = cat89_obj_iter_open(enumeration, &iter);
    if (st != CAT89_OK)
    {
        return st;
    }
    for (i = 0; i < 3 && st == CAT89_OK; ++i)
    {
        st = cat89_obj_iter_next(enumeration, iter, &p->point[i], &done);
        if (st == CAT89_OK && done)
        {
            st = CAT89_INVALID;
        }
    }
    cat89_obj_iter_close(enumeration, iter);
    return st;
}

static cat89_status setup(struct pb *p, struct provider *provider, cat89_mor *f,
                          cat89_mor *g)
{
    cat89_status st;

    st = cat89_dom(p->category, f, &p->object[0]);
    if (st == CAT89_OK)
    {
        st = cat89_dom(p->category, g, &p->object[1]);
    }
    if (st == CAT89_OK)
    {
        st = cat89_cod(p->category, f, &p->object[2]);
    }
    if (st == CAT89_OK)
    {
        st = owned(p->category, f, &p->arrow[0]);
    }
    if (st == CAT89_OK)
    {
        st = owned(p->category, g, &p->arrow[1]);
    }
    if (st == CAT89_OK)
    {
        st = setup_legs(p, provider);
    }
    return st;
}

static cat89_status build_limit(struct pb *p, cat89_limit **out)
{
    cat89_enum *enumeration = NULL;
    cat89_functor *diagram = NULL;
    cat89_cone *cone = NULL;
    cat89_status st;

    st = cat89_shape_category_new(CAT89_SHAPE_SPAN, &p->allocator, &p->shape,
                                  NULL, &enumeration);
    if (st == CAT89_OK)
    {
        st = points(p, enumeration);
    }
    if (st == CAT89_OK)
    {
        st = cat89_functor_new(p->shape, p->category, &diagram_ops, p,
                               &p->allocator, &diagram);
        if (st == CAT89_OK)
        {
            ++p->refs;
        }
    }
    if (st == CAT89_OK)
    {
        st = cat89_cone_new(diagram, p->apex, &cone_ops, p, &p->allocator,
                            &cone);
        if (st == CAT89_OK)
        {
            ++p->refs;
        }
    }
    if (st == CAT89_OK)
    {
        st = cat89_limit_new(cone, &limit_ops, p, &p->allocator, out);
    }
    cat89_cone_release(cone);
    cat89_functor_release(diagram);
    cat89_enum_release(enumeration);
    cat89_category_release(p->shape);
    return st;
}

static cat89_status make(void *ctx, cat89_mor *f, cat89_mor *g,
                         cat89_limit **out, const cat89_obj **a,
                         const cat89_obj **b, const cat89_obj **c)
{
    struct provider *provider = ctx;
    struct pb *p = pb_new(provider);
    cat89_status st;

    if (p == NULL)
    {
        return CAT89_NOMEM;
    }
    st = setup(p, provider, f, g);
    if (st == CAT89_OK)
    {
        st = build_limit(p, out);
    }
    if (st == CAT89_OK)
    {
        *a = p->point[0];
        *b = p->point[1];
        *c = p->point[2];
    }
    pb_release(p);
    return st;
}

static void provider_destroy(void *ctx)
{
    struct provider *p = ctx;

    cat89_mor_release(p->category, p->indexed_right);
    cat89_extension_free(&p->allocator, p->index);
    cat89_extension_free(&p->allocator, p);
}

static const cat89_pullback_ops provider_ops = {make, provider_destroy};

cat89_status cat89_finset_pullback_new(cat89_category *category,
                                       const cat89_allocator *allocator,
                                       cat89_pullback **out)
{
    struct provider *p;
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
    p = cat89_extension_alloc(allocator, sizeof(*p));
    if (p == NULL)
    {
        return CAT89_NOMEM;
    }
    p->allocator = *allocator;
    p->category = category;
    p->indexed_right = NULL;
    p->index = NULL;
    p->index_count = 0;
    st = cat89_pullback_new(category, &provider_ops, p, allocator, out);
    if (st != CAT89_OK)
    {
        provider_destroy(p);
    }
    return st;
}
