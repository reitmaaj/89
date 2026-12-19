#include "cat89.h"
#include "cat89/openopt.h"
#include "cat89/optimization.h"
#include <cat89/extension.h>
#include <cat89/polyrel.h>
#include <stddef.h>

static const char token = 0;

typedef struct space
{
    size_t dimension;
    struct space *next;
} space;

typedef struct arrow
{
    unsigned long refs;
    const cat89_obj *dom;
    const cat89_obj *cod;
    cat89_openopt *graph;
    struct arrow *next;
} arrow;

typedef struct context
{
    cat89_allocator allocator;
    cat89_polyrel_kind kind;
    space *objects;
    arrow *morphisms;
} context;

static const space *read_obj(const cat89_obj *o)
{
    return (const space *)(const void *)o;
}

static const arrow *read_mor(const cat89_mor *m)
{
    return (const arrow *)(const void *)m;
}

static context *get_context(const cat89_category *c)
{
    void *p = NULL;
    return cat89_extension_category_context(c, &token, &p) == CAT89_OK ? p
                                                                       : NULL;
}

static int owns_obj(void *ctx, const cat89_obj *o)
{
    const context *c = ctx;
    const space *s;
    for (s = c->objects; s; s = s->next)
    {
        if ((const cat89_obj *)(const void *)s == o)
        {
            return 1;
        }
    }
    return 0;
}

static int owns_mor(void *ctx, const cat89_mor *m)
{
    const context *c = ctx;
    const arrow *a;
    for (a = c->morphisms; a; a = a->next)
    {
        if ((const cat89_mor *)(const void *)a == m)
        {
            return 1;
        }
    }
    return 0;
}

static int same(void *ctx, const cat89_obj *a, const cat89_obj *b)
{
    (void)ctx;
    return read_obj(a)->dimension == read_obj(b)->dimension;
}

static cat89_status dom(void *ctx, const cat89_mor *m, const cat89_obj **out)
{
    (void)ctx;
    *out = read_mor(m)->dom;
    return CAT89_OK;
}

static cat89_status cod(void *ctx, const cat89_mor *m, const cat89_obj **out)
{
    (void)ctx;
    *out = read_mor(m)->cod;
    return CAT89_OK;
}

static cat89_status finish(context *c, const cat89_obj *dom_obj,
                           const cat89_obj *cod_obj, cat89_openopt *g,
                           cat89_mor **out)
{
    arrow *a = cat89_extension_alloc(&c->allocator, sizeof(*a));
    if (!a)
    {
        cat89_openopt_release(g);
        return CAT89_NOMEM;
    }
    a->refs = 1;
    a->dom = dom_obj;
    a->cod = cod_obj;
    a->graph = g;
    a->next = c->morphisms;
    c->morphisms = a;
    *out = (cat89_mor *)(void *)a;
    return CAT89_OK;
}

static cat89_status identity(void *ctx, const cat89_obj *o, cat89_mor **out)
{
    context *c = ctx;
    cat89_openopt *g;
    cat89_status s = cat89_openopt_identity(
        read_obj(o)->dimension, CAT89_OPT_MINIMIZE, &c->allocator, &g);
    return s == CAT89_OK ? finish(c, o, o, g, out) : s;
}

static cat89_status compose(void *ctx, const cat89_mor *g, const cat89_mor *f,
                            cat89_mor **out)
{
    context *c = ctx;
    const arrow *a = read_mor(f);
    const arrow *b = read_mor(g);
    cat89_openopt *graph;
    cat89_status s =
        cat89_openopt_compose(b->graph, a->graph, &c->allocator, &graph);
    return s == CAT89_OK ? finish(c, a->dom, b->cod, graph, out) : s;
}

static cat89_status retain(void *ctx, cat89_mor *m)
{
    arrow *a = (arrow *)(void *)m;
    (void)ctx;
    return cat89_extension_ref_inc(&a->refs);
}

static void dispose(context *c, arrow *a)
{
    cat89_openopt_release(a->graph);
    cat89_extension_free(&c->allocator, a);
}

static void release(void *ctx, cat89_mor *m)
{
    context *c = ctx;
    arrow *a = (arrow *)(void *)m;
    arrow **p;
    if (!cat89_extension_ref_dec(&a->refs))
    {
        return;
    }
    for (p = &c->morphisms; *p; p = &(*p)->next)
    {
        if (*p == a)
        {
            *p = a->next;
            dispose(c, a);
            return;
        }
    }
}

static void destroy(void *ctx)
{
    context *c = ctx;
    arrow *a;
    space *s;
    while (c->morphisms)
    {
        a = c->morphisms;
        c->morphisms = a->next;
        dispose(c, a);
    }
    while (c->objects)
    {
        s = c->objects;
        c->objects = s->next;
        cat89_extension_free(&c->allocator, s);
    }
    cat89_extension_free(&c->allocator, c);
}

static const cat89_category_ops ops = {dom,      cod,    identity, compose,
                                       same,     retain, release,  owns_obj,
                                       owns_mor, destroy};

cat89_status cat89_polyrel_category_new(cat89_polyrel_kind kind,
                                        const cat89_allocator *allocator,
                                        cat89_category **out)
{
    context *c;
    cat89_status s;
    if (!out)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    if (kind < CAT89_POLYREL_LINEAR || kind > CAT89_POLYREL_RELATION)
    {
        return CAT89_INVALID;
    }
    if (!allocator)
    {
        allocator = cat89_allocator_default();
    }
    if (!allocator->alloc || !allocator->realloc || !allocator->free)
    {
        return CAT89_INVALID;
    }
    c = cat89_extension_alloc(allocator, sizeof(*c));
    if (!c)
    {
        return CAT89_NOMEM;
    }
    c->allocator = *allocator;
    c->kind = kind;
    c->objects = NULL;
    c->morphisms = NULL;
    s = cat89_extension_category_new(&ops, c, &token, allocator, out);
    if (s != CAT89_OK)
    {
        destroy(c);
    }
    return s;
}

cat89_status cat89_polyrel_obj(cat89_category *category, size_t dimension,
                               const cat89_obj **out)
{
    context *c = get_context(category);
    space *s;
    if (!out)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    if (!c)
    {
        return CAT89_INVALID;
    }
    for (s = c->objects; s; s = s->next)
    {
        if (s->dimension == dimension)
        {
            *out = (const cat89_obj *)(const void *)s;
            return CAT89_OK;
        }
    }
    s = cat89_extension_alloc(&c->allocator, sizeof(*s));
    if (!s)
    {
        return CAT89_NOMEM;
    }
    s->dimension = dimension;
    s->next = c->objects;
    c->objects = s;
    *out = (const cat89_obj *)(const void *)s;
    return CAT89_OK;
}

cat89_status cat89_polyrel_dimension(const cat89_category *category,
                                     const cat89_obj *obj, size_t *out)
{
    if (!out || !get_context(category) || !cat89_owns_obj(category, obj))
    {
        return CAT89_INVALID;
    }
    *out = read_obj(obj)->dimension;
    return CAT89_OK;
}

cat89_status cat89_polyrel_map(cat89_category *category,
                               const cat89_obj *source, const cat89_obj *target,
                               const cat89_polyrel_affine_row *rows,
                               size_t count, cat89_mor **out)
{
    context *c = get_context(category);
    cat89_openopt *g;
    size_t n;
    size_t m;
    size_t i;
    cat89_status s;
    if (!out)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    if (!c || (count && !rows))
    {
        return CAT89_INVALID;
    }
    s = cat89_polyrel_dimension(category, source, &n);
    if (s == CAT89_OK)
    {
        s = cat89_polyrel_dimension(category, target, &m);
    }
    if (s != CAT89_OK)
    {
        return s;
    }
    if (m != count)
    {
        return CAT89_DOMAIN;
    }
    if (c->kind == CAT89_POLYREL_LINEAR)
    {
        for (i = 0; i < count; ++i)
        {
            if (rows[i].offset != 0.0)
            {
                return CAT89_DOMAIN;
            }
        }
    }
    s = cat89_polyrel_affine(n, m, rows, &c->allocator, &g);
    return s == CAT89_OK ? finish(c, source, target, g, out) : s;
}

cat89_status cat89_polyrel_mor(cat89_category *category,
                               const cat89_openopt *relation, cat89_mor **out)
{
    context *c = get_context(category);
    const cat89_obj *a;
    const cat89_obj *b;
    cat89_openopt *g;
    size_t n;
    size_t m;
    cat89_status s;
    if (!out)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    if (!c || !relation)
    {
        return CAT89_INVALID;
    }
    if (c->kind != CAT89_POLYREL_RELATION)
    {
        return CAT89_NOT_SUPPORTED;
    }
    n = cat89_openopt_input_count(relation);
    m = cat89_openopt_output_count(relation);
    s = cat89_polyrel_obj(category, n, &a);
    if (s == CAT89_OK)
    {
        s = cat89_polyrel_obj(category, m, &b);
    }
    if (s == CAT89_OK)
    {
        s = cat89_polyrel_new(
            cat89_openopt_problem(relation), n, cat89_openopt_inputs(relation),
            m, cat89_openopt_outputs(relation), &c->allocator, &g);
    }
    return s == CAT89_OK ? finish(c, a, b, g, out) : s;
}

const cat89_openopt *cat89_polyrel_graph(const cat89_category *category,
                                         const cat89_mor *mor)
{
    if (!get_context(category) || !cat89_owns_mor(category, mor))
    {
        return NULL;
    }
    return read_mor(mor)->graph;
}

cat89_status cat89_polyrel_direct_sum(cat89_category *category,
                                      const cat89_mor *a, const cat89_mor *b,
                                      cat89_mor **out)
{
    context *c = get_context(category);
    const arrow *x;
    const arrow *y;
    const cat89_obj *dom_obj;
    const cat89_obj *cod_obj;
    cat89_openopt *g;
    size_t n;
    size_t m;
    cat89_status s;
    if (!out)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    if (!c || !cat89_owns_mor(category, a) || !cat89_owns_mor(category, b))
    {
        return CAT89_INVALID;
    }
    x = read_mor(a);
    y = read_mor(b);
    s = cat89_extension_size_add(read_obj(x->dom)->dimension,
                                 read_obj(y->dom)->dimension, &n);
    if (s == CAT89_OK)
    {
        s = cat89_extension_size_add(read_obj(x->cod)->dimension,
                                     read_obj(y->cod)->dimension, &m);
    }
    if (s == CAT89_OK)
    {
        s = cat89_polyrel_obj(category, n, &dom_obj);
    }
    if (s == CAT89_OK)
    {
        s = cat89_polyrel_obj(category, m, &cod_obj);
    }
    if (s == CAT89_OK)
    {
        s = cat89_openopt_tensor(x->graph, y->graph, &c->allocator, &g);
    }
    return s == CAT89_OK ? finish(c, dom_obj, cod_obj, g, out) : s;
}
