#include "cat89.h"
#include "cat89/cocone.h"
#include "cat89/colimit.h"
#include "cat89/cone.h"
#include "cat89/construct.h"
#include "cat89/diagram.h"
#include "cat89/limit.h"
#include <cat89/extension.h>
#include <cat89/finset.h>
#include <cat89/finset_construct.h>
#include <stddef.h>

struct point
{
    const cat89_obj *shape;
    const cat89_obj *image;
    size_t size;
    size_t offset;
    cat89_mor *leg;
};

struct edge
{
    size_t source;
    size_t target;
    cat89_mor *image;
};

struct construction
{
    cat89_allocator allocator;
    cat89_diagram *diagram;
    cat89_category *category;
    cat89_extension_vec points;
    cat89_extension_vec edges;
    cat89_extension_vec tuples;
    const cat89_obj *apex;
    size_t cardinality;
    size_t *quotient;
};

static struct point *point_at(const struct construction *s, size_t i)
{
    return cat89_extension_vec_at(&s->points, i);
}

static struct edge *edge_at(const struct construction *s, size_t i)
{
    return cat89_extension_vec_at(&s->edges, i);
}

static void destroy(void *ctx)
{
    struct construction *s = ctx;
    size_t i;
    cat89_allocator a = s->allocator;

    for (i = 0; i < s->points.len; ++i)
    {
        cat89_mor_release(s->category, point_at(s, i)->leg);
    }
    for (i = 0; i < s->edges.len; ++i)
    {
        cat89_mor_release(s->category, edge_at(s, i)->image);
    }
    cat89_extension_vec_free(&s->points, &a);
    cat89_extension_vec_free(&s->edges, &a);
    cat89_extension_vec_free(&s->tuples, &a);
    if (s->quotient != NULL)
    {
        cat89_extension_free(&a, s->quotient);
    }
    cat89_extension_free(&a, s);
}

static cat89_status array(struct construction *s, size_t n, size_t **out)
{
    size_t bytes;
    cat89_status st;

    *out = NULL;
    if (n == 0)
    {
        return CAT89_OK;
    }
    st = cat89_extension_size_mul(n, sizeof(size_t), &bytes);
    if (st != CAT89_OK)
    {
        return st;
    }
    *out = cat89_extension_alloc(&s->allocator, bytes);
    return *out == NULL ? CAT89_NOMEM : CAT89_OK;
}

static size_t index_of(const struct construction *s, const cat89_obj *obj)
{
    size_t i;
    cat89_category *shape = cat89_diagram_source(s->diagram);

    for (i = 0; i < s->points.len; ++i)
    {
        if (cat89_obj_same(shape, point_at(s, i)->shape, obj))
        {
            break;
        }
    }
    return i;
}

static cat89_status append_point(struct construction *s, const cat89_obj *obj)
{
    struct point p = {0};
    cat89_status st;

    if (index_of(s, obj) != s->points.len)
    {
        return CAT89_INVALID;
    }
    p.shape = obj;
    st = cat89_diagram_map_obj(s->diagram, obj, &p.image);
    if (st == CAT89_OK)
    {
        st = cat89_finset_cardinality(s->category, p.image, &p.size);
    }
    if (st == CAT89_OK)
    {
        st = cat89_extension_vec_push(&s->points, &s->allocator, &p);
    }
    return st;
}

static cat89_status points(struct construction *s, cat89_enum *enumeration)
{
    cat89_obj_iter *it = NULL;
    const cat89_obj *obj;
    int done;
    cat89_status st;

    st = cat89_obj_iter_open(enumeration, &it);
    if (st != CAT89_OK)
    {
        return st;
    }
    for (;;)
    {
        st = cat89_obj_iter_next(enumeration, it, &obj, &done);
        if (st != CAT89_OK || done)
        {
            break;
        }
        st = append_point(s, obj);
        if (st != CAT89_OK)
        {
            break;
        }
    }
    cat89_obj_iter_close(enumeration, it);
    return st;
}

static cat89_status append_edge(struct construction *s, cat89_mor *mor)
{
    struct edge e = {0};
    cat89_category *shape = cat89_diagram_source(s->diagram);
    const cat89_obj *a;
    const cat89_obj *b;
    cat89_status st;

    st = cat89_dom(shape, mor, &a);
    if (st == CAT89_OK)
    {
        st = cat89_cod(shape, mor, &b);
    }
    if (st != CAT89_OK)
    {
        return st;
    }
    e.source = index_of(s, a);
    e.target = index_of(s, b);
    if (e.source == s->points.len || e.target == s->points.len)
    {
        return CAT89_INVALID;
    }
    st = cat89_diagram_map_mor(s->diagram, mor, &e.image);
    if (st == CAT89_OK)
    {
        st = cat89_dom(s->category, e.image, &a);
    }
    if (st == CAT89_OK)
    {
        st = cat89_cod(s->category, e.image, &b);
    }
    if (st == CAT89_OK &&
        (!cat89_obj_same(s->category, a, point_at(s, e.source)->image) ||
         !cat89_obj_same(s->category, b, point_at(s, e.target)->image)))
    {
        st = CAT89_CALLBACK;
    }
    if (st == CAT89_OK)
    {
        st = cat89_extension_vec_push(&s->edges, &s->allocator, &e);
    }
    if (st != CAT89_OK)
    {
        cat89_mor_release(s->category, e.image);
    }
    return st;
}

static cat89_status edges(struct construction *s, cat89_enum *enumeration)
{
    cat89_mor_iter *it = NULL;
    cat89_mor *mor;
    int done;
    cat89_status st;
    cat89_category *shape = cat89_diagram_source(s->diagram);

    st = cat89_mor_iter_open(enumeration, &it);
    if (st != CAT89_OK)
    {
        return st;
    }
    for (;;)
    {
        st = cat89_mor_iter_next(enumeration, it, &mor, &done);
        if (st != CAT89_OK || done)
        {
            break;
        }
        st = append_edge(s, mor);
        cat89_mor_release(shape, mor);
        if (st != CAT89_OK)
        {
            break;
        }
    }
    cat89_mor_iter_close(enumeration, it);
    return st;
}

static cat89_status collect(cat89_diagram *diagram, cat89_enum *enumeration,
                            const cat89_allocator *allocator,
                            struct construction **out)
{
    struct construction *s;
    cat89_status st;

    *out = NULL;
    if (diagram == NULL || enumeration == NULL ||
        cat89_enum_category(enumeration) != cat89_diagram_source(diagram) ||
        !cat89_finset_is_category(cat89_diagram_target(diagram)))
    {
        return CAT89_INVALID;
    }
    if (allocator == NULL)
    {
        allocator = cat89_allocator_default();
    }
    s = cat89_extension_alloc(allocator, sizeof(*s));
    if (s == NULL)
    {
        return CAT89_NOMEM;
    }
    s->allocator = *allocator;
    s->diagram = diagram;
    s->category = cat89_diagram_target(diagram);
    s->apex = NULL;
    s->cardinality = 0;
    s->quotient = NULL;
    cat89_extension_vec_init(&s->points, sizeof(struct point));
    cat89_extension_vec_init(&s->edges, sizeof(struct edge));
    cat89_extension_vec_init(&s->tuples, sizeof(size_t));
    st = points(s, enumeration);
    if (st == CAT89_OK)
    {
        st = edges(s, enumeration);
    }
    if (st != CAT89_OK)
    {
        destroy(s);
        return st;
    }
    *out = s;
    return CAT89_OK;
}

static cat89_status product_size(struct construction *s, size_t *out)
{
    size_t i;
    cat89_status st;

    *out = 0;
    for (i = 0; i < s->points.len; ++i)
    {
        if (point_at(s, i)->size == 0)
        {
            return CAT89_OK;
        }
    }
    *out = 1;
    for (i = s->points.len; i != 0;)
    {
        struct point *p = point_at(s, --i);

        p->offset = *out;
        st = cat89_extension_size_mul(*out, p->size, out);
        if (st != CAT89_OK)
        {
            return st;
        }
    }
    return CAT89_OK;
}

static size_t digit(const struct point *p, size_t code)
{
    return (code / p->offset) % p->size;
}

static cat89_status compatible(struct construction *s, size_t code, int *out)
{
    size_t i;
    size_t value;
    cat89_status st;

    *out = 0;
    for (i = 0; i < s->edges.len; ++i)
    {
        struct edge *e = edge_at(s, i);

        st = cat89_finset_apply(s->category, e->image,
                                digit(point_at(s, e->source), code), &value);
        if (st != CAT89_OK)
        {
            return st;
        }
        if (value != digit(point_at(s, e->target), code))
        {
            return CAT89_OK;
        }
    }
    *out = 1;
    return CAT89_OK;
}

static cat89_status limit_tuples(struct construction *s)
{
    size_t total;
    size_t code;
    int ok;
    cat89_status st;

    st = product_size(s, &total);
    if (st != CAT89_OK)
    {
        return st;
    }
    for (code = 0; code < total; ++code)
    {
        st = compatible(s, code, &ok);
        if (st != CAT89_OK)
        {
            return st;
        }
        if (ok)
        {
            st = cat89_extension_vec_push(&s->tuples, &s->allocator, &code);
            if (st != CAT89_OK)
            {
                return st;
            }
        }
    }
    s->cardinality = s->tuples.len;
    return CAT89_OK;
}

static size_t root(size_t *parent, size_t x)
{
    while (parent[x] != x)
    {
        parent[x] = parent[parent[x]];
        x = parent[x];
    }
    return x;
}

static cat89_status union_edges(struct construction *s, size_t *parent)
{
    size_t i;
    size_t j;
    size_t value;
    size_t a;
    size_t b;
    cat89_status st;

    for (i = 0; i < s->edges.len; ++i)
    {
        struct edge *e = edge_at(s, i);
        struct point *p = point_at(s, e->source);
        struct point *q = point_at(s, e->target);

        for (j = 0; j < p->size; ++j)
        {
            st = cat89_finset_apply(s->category, e->image, j, &value);
            if (st != CAT89_OK)
            {
                return st;
            }
            a = root(parent, p->offset + j);
            b = root(parent, q->offset + value);
            if (a != b)
            {
                if (a < b)
                {
                    parent[b] = a;
                }
                else
                {
                    parent[a] = b;
                }
            }
        }
    }
    return CAT89_OK;
}

static cat89_status colimit_classes(struct construction *s)
{
    size_t total = 0;
    size_t i;
    size_t r;
    size_t *parent = NULL;
    cat89_status st = CAT89_OK;

    for (i = 0; i < s->points.len && st == CAT89_OK; ++i)
    {
        point_at(s, i)->offset = total;
        st = cat89_extension_size_add(total, point_at(s, i)->size, &total);
    }
    if (st == CAT89_OK)
    {
        st = array(s, total, &parent);
    }
    if (st == CAT89_OK)
    {
        st = array(s, total, &s->quotient);
    }
    if (st == CAT89_OK)
    {
        for (i = 0; i < total; ++i)
        {
            parent[i] = i;
        }
        st = union_edges(s, parent);
    }
    if (st == CAT89_OK)
    {
        for (i = 0; i < total; ++i)
        {
            r = root(parent, i);
            if (r == i)
            {
                s->quotient[i] = s->cardinality++;
            }
            else
            {
                s->quotient[i] = s->quotient[r];
            }
        }
    }
    if (parent != NULL)
    {
        cat89_extension_free(&s->allocator, parent);
    }
    return st;
}

static cat89_status limit_leg(struct construction *s, struct point *p)
{
    size_t *map = NULL;
    size_t i;
    const size_t *codes = s->tuples.data;
    cat89_status st;

    st = array(s, s->cardinality, &map);
    if (st == CAT89_OK)
    {
        for (i = 0; i < s->cardinality; ++i)
        {
            map[i] = digit(p, codes[i]);
        }
        st = cat89_finset_mor(s->category, s->apex, p->image, map,
                              s->cardinality, &p->leg);
    }
    if (map != NULL)
    {
        cat89_extension_free(&s->allocator, map);
    }
    return st;
}

static cat89_status make_legs(struct construction *s, int dual)
{
    struct point *p;
    const size_t *map;
    size_t i;
    cat89_status st;

    st = cat89_finset_obj(s->category, s->cardinality, &s->apex);
    for (i = 0; i < s->points.len && st == CAT89_OK; ++i)
    {
        p = point_at(s, i);
        if (dual)
        {
            map = p->size == 0 ? NULL : s->quotient + p->offset;
            st = cat89_finset_mor(s->category, p->image, s->apex, map, p->size,
                                  &p->leg);
        }
        else
        {
            st = limit_leg(s, p);
        }
    }
    return st;
}

static cat89_status leg(void *ctx, const cat89_obj *obj, cat89_mor **out)
{
    struct construction *s = ctx;
    size_t i = index_of(s, obj);
    cat89_status st;

    if (i == s->points.len)
    {
        return CAT89_INVALID;
    }
    st = cat89_mor_retain(s->category, point_at(s, i)->leg);
    if (st == CAT89_OK)
    {
        *out = point_at(s, i)->leg;
    }
    return st;
}

static cat89_status check_leg(struct construction *s, cat89_mor *m,
                              const cat89_obj *source, const cat89_obj *target)
{
    const cat89_obj *a;
    const cat89_obj *b;
    cat89_status st;

    st = cat89_dom(s->category, m, &a);
    if (st == CAT89_OK)
    {
        st = cat89_cod(s->category, m, &b);
    }
    if (st == CAT89_OK && (!cat89_obj_same(s->category, a, source) ||
                           !cat89_obj_same(s->category, b, target)))
    {
        st = CAT89_DOMAIN;
    }
    return st;
}

static size_t tuple_index(const struct construction *s, size_t code)
{
    const size_t *codes = s->tuples.data;
    size_t lo = 0;
    size_t hi = s->cardinality;
    size_t mid;

    while (lo < hi)
    {
        mid = lo + (hi - lo) / 2;
        if (codes[mid] < code)
        {
            lo = mid + 1;
        }
        else
        {
            hi = mid;
        }
    }
    if (lo == s->cardinality || codes[lo] != code)
    {
        return s->cardinality;
    }
    return lo;
}

static cat89_status accumulate(struct construction *s, const cat89_cone *cone,
                               size_t n, size_t *codes)
{
    size_t i;
    size_t j;
    size_t value;
    struct point *p;
    cat89_mor *m;
    cat89_status st = CAT89_OK;

    for (i = 0; i < n; ++i)
    {
        codes[i] = 0;
    }
    for (i = 0; i < s->points.len && st == CAT89_OK; ++i)
    {
        p = point_at(s, i);
        m = NULL;
        st = cat89_cone_leg(cone, p->shape, &m);
        if (st == CAT89_OK)
        {
            st = check_leg(s, m, cat89_cone_apex(cone), p->image);
        }
        for (j = 0; j < n && st == CAT89_OK; ++j)
        {
            st = cat89_finset_apply(s->category, m, j, &value);
            if (st == CAT89_OK)
            {
                codes[j] += value * p->offset;
            }
        }
        cat89_mor_release(s->category, m);
    }
    return st;
}

static cat89_status limit_factor(void *ctx, const cat89_cone *cone,
                                 cat89_mor **out)
{
    struct construction *s = ctx;
    size_t n;
    size_t i;
    size_t *map = NULL;
    cat89_status st;

    st = cat89_finset_cardinality(s->category, cat89_cone_apex(cone), &n);
    if (st == CAT89_OK && n != 0 && s->cardinality == 0)
    {
        return CAT89_NOT_FOUND;
    }
    if (st == CAT89_OK)
    {
        st = array(s, n, &map);
    }
    if (st == CAT89_OK)
    {
        st = accumulate(s, cone, n, map);
    }
    for (i = 0; st == CAT89_OK && i < n; ++i)
    {
        map[i] = tuple_index(s, map[i]);
        if (map[i] == s->cardinality)
        {
            st = CAT89_NOT_FOUND;
        }
    }
    if (st == CAT89_OK)
    {
        st = cat89_finset_mor(s->category, cat89_cone_apex(cone), s->apex, map,
                              n, out);
    }
    if (map != NULL)
    {
        cat89_extension_free(&s->allocator, map);
    }
    return st;
}

static cat89_status assign_classes(struct construction *s,
                                   const cat89_cocone *cone, size_t *map)
{
    size_t i;
    size_t j;
    size_t k;
    size_t value;
    struct point *p;
    cat89_mor *m;
    cat89_status st = CAT89_OK;

    for (i = 0; i < s->cardinality; ++i)
    {
        map[i] = (size_t)-1;
    }
    for (i = 0; i < s->points.len && st == CAT89_OK; ++i)
    {
        p = point_at(s, i);
        m = NULL;
        st = cat89_cocone_leg(cone, p->shape, &m);
        if (st == CAT89_OK)
        {
            st = check_leg(s, m, p->image, cat89_cocone_apex(cone));
        }
        for (j = 0; j < p->size && st == CAT89_OK; ++j)
        {
            k = s->quotient[p->offset + j];
            st = cat89_finset_apply(s->category, m, j, &value);
            if (st == CAT89_OK)
            {
                if (map[k] != (size_t)-1 && map[k] != value)
                {
                    st = CAT89_NOT_FOUND;
                }
                else
                {
                    map[k] = value;
                }
            }
        }
        cat89_mor_release(s->category, m);
    }
    return st;
}

static cat89_status colimit_factor(void *ctx, const cat89_cocone *cone,
                                   cat89_mor **out)
{
    struct construction *s = ctx;
    size_t *map = NULL;
    cat89_status st;

    st = array(s, s->cardinality, &map);
    if (st == CAT89_OK)
    {
        st = assign_classes(s, cone, map);
    }
    if (st == CAT89_OK)
    {
        st = cat89_finset_mor(s->category, s->apex, cat89_cocone_apex(cone),
                              map, s->cardinality, out);
    }
    if (map != NULL)
    {
        cat89_extension_free(&s->allocator, map);
    }
    return st;
}

static const cat89_cone_ops cone_ops = {leg, destroy};
static const cat89_limit_ops limit_ops = {limit_factor, NULL};
static const cat89_colimit_ops colimit_ops = {colimit_factor, NULL};

static cat89_status make_limit(void *ctx, cat89_diagram *diagram,
                               cat89_enum *shape,
                               const cat89_allocator *allocator,
                               cat89_limit **out)
{
    struct construction *s = NULL;
    cat89_cone *cone = NULL;
    cat89_status st;

    (void)ctx;
    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    st = collect(diagram, shape, allocator, &s);
    if (st != CAT89_OK)
    {
        return st;
    }
    st = limit_tuples(s);
    if (st == CAT89_OK)
    {
        st = make_legs(s, 0);
    }
    if (st == CAT89_OK)
    {
        st = cat89_cone_new(diagram, s->apex, &cone_ops, s, &s->allocator,
                            &cone);
    }
    if (st != CAT89_OK)
    {
        destroy(s);
        return st;
    }
    st = cat89_limit_new(cone, &limit_ops, s, &s->allocator, out);
    cat89_cone_release(cone);
    return st;
}

static cat89_status make_colimit(void *ctx, cat89_diagram *diagram,
                                 cat89_enum *shape,
                                 const cat89_allocator *allocator,
                                 cat89_colimit **out)
{
    struct construction *s = NULL;
    cat89_cocone *cone = NULL;
    cat89_status st;

    (void)ctx;
    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    st = collect(diagram, shape, allocator, &s);
    if (st != CAT89_OK)
    {
        return st;
    }
    st = colimit_classes(s);
    if (st == CAT89_OK)
    {
        st = make_legs(s, 1);
    }
    if (st == CAT89_OK)
    {
        st = cat89_cocone_new(diagram, s->apex, &cone_ops, s, &s->allocator,
                              &cone);
    }
    if (st != CAT89_OK)
    {
        destroy(s);
        return st;
    }
    st = cat89_colimit_new(cone, &colimit_ops, s, &s->allocator, out);
    cat89_cocone_release(cone);
    return st;
}

const cat89_construct_ops *cat89_finset_construct_provider(void)
{
    static const cat89_construct_ops ops = {make_limit, make_colimit};

    return &ops;
}
