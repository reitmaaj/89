#include "cat89.h"
#include "cat89/presentation.h"
#include <cat89/acset.h>
#include <cat89/extension.h>
#include <string.h>

struct instance
{
    struct instance *next;
    size_t *sizes;
    size_t *offsets;
    size_t *columns;
    size_t *parts;
    size_t total;
};

struct transformation
{
    struct transformation *next;
    unsigned long refs;
    const struct instance *source;
    const struct instance *target;
    size_t *map;
};

struct schema
{
    cat89_allocator allocator;
    cat89_presentation *presentation;
    size_t sorts;
    size_t edges;
    size_t *fixed;
    struct instance *objects;
    struct transformation *morphisms;
};

static const char token = 0;

static struct schema *context(const cat89_category *c)
{
    void *ctx = NULL;
    cat89_status st;

    st = cat89_extension_category_context(c, &token, &ctx);
    return st == CAT89_OK ? ctx : NULL;
}

static const struct instance *obj(const cat89_obj *o)
{
    return (const struct instance *)(const void *)o;
}

static const struct transformation *mor(const cat89_mor *m)
{
    return (const struct transformation *)(const void *)m;
}

static void drop(struct schema *s, void *p)
{
    if (p != NULL)
    {
        cat89_extension_free(&s->allocator, p);
    }
}

static cat89_status array(struct schema *s, size_t n, size_t **out)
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

static void dispose_obj(struct schema *s, struct instance *o)
{
    drop(s, o->sizes);
    drop(s, o->offsets);
    drop(s, o->columns);
    drop(s, o->parts);
    drop(s, o);
}

static void dispose_mor(struct schema *s, struct transformation *m)
{
    drop(s, m->map);
    drop(s, m);
}

static void destroy(void *ctx)
{
    struct schema *s = ctx;
    struct instance *o;
    struct transformation *m;
    cat89_allocator a = s->allocator;

    while (s->morphisms != NULL)
    {
        m = s->morphisms;
        s->morphisms = m->next;
        dispose_mor(s, m);
    }
    while (s->objects != NULL)
    {
        o = s->objects;
        s->objects = o->next;
        dispose_obj(s, o);
    }
    cat89_presentation_release(s->presentation);
    drop(s, s->fixed);
    cat89_extension_free(&a, s);
}

static int owns_obj(void *ctx, const cat89_obj *o)
{
    struct schema *s = ctx;
    struct instance *p;

    for (p = s->objects; p != NULL; p = p->next)
    {
        if ((const cat89_obj *)(const void *)p == o)
        {
            return 1;
        }
    }
    return 0;
}

static int owns_mor(void *ctx, const cat89_mor *m)
{
    struct schema *s = ctx;
    struct transformation *p;

    for (p = s->morphisms; p != NULL; p = p->next)
    {
        if ((const cat89_mor *)(const void *)p == m)
        {
            return 1;
        }
    }
    return 0;
}

static int same(void *ctx, const cat89_obj *a, const cat89_obj *b)
{
    (void)ctx;
    return a == b;
}

static cat89_status dom(void *ctx, const cat89_mor *m, const cat89_obj **out)
{
    (void)ctx;
    *out = (const cat89_obj *)(const void *)mor(m)->source;
    return CAT89_OK;
}

static cat89_status cod(void *ctx, const cat89_mor *m, const cat89_obj **out)
{
    (void)ctx;
    *out = (const cat89_obj *)(const void *)mor(m)->target;
    return CAT89_OK;
}

static cat89_status retain(void *ctx, cat89_mor *m)
{
    struct transformation *t = (struct transformation *)(void *)m;

    (void)ctx;
    return cat89_extension_ref_inc(&t->refs);
}

static void release(void *ctx, cat89_mor *m)
{
    struct schema *s = ctx;
    struct transformation *t = (struct transformation *)(void *)m;
    struct transformation **link;

    if (!cat89_extension_ref_dec(&t->refs))
    {
        return;
    }
    for (link = &s->morphisms; *link != NULL; link = &(*link)->next)
    {
        if (*link == t)
        {
            *link = t->next;
            dispose_mor(s, t);
            return;
        }
    }
}

static cat89_status new_mor(struct schema *s, const struct instance *a,
                            const struct instance *b,
                            struct transformation **out)
{
    struct transformation *t;
    cat89_status st;

    *out = NULL;
    t = cat89_extension_alloc(&s->allocator, sizeof(*t));
    if (t == NULL)
    {
        return CAT89_NOMEM;
    }
    t->refs = 1;
    t->source = a;
    t->target = b;
    st = array(s, a->total, &t->map);
    if (st != CAT89_OK)
    {
        dispose_mor(s, t);
        return st;
    }
    *out = t;
    return CAT89_OK;
}

static void publish(struct schema *s, struct transformation *t, cat89_mor **out)
{
    t->next = s->morphisms;
    s->morphisms = t;
    *out = (cat89_mor *)(void *)t;
}

static cat89_status identity(void *ctx, const cat89_obj *o, cat89_mor **out)
{
    struct schema *s = ctx;
    const struct instance *a = obj(o);
    struct transformation *t;
    size_t i;
    size_t j;
    cat89_status st;

    st = new_mor(s, a, a, &t);
    if (st != CAT89_OK)
    {
        return st;
    }
    for (i = 0; i < s->sorts; ++i)
    {
        for (j = 0; j < a->sizes[i]; ++j)
        {
            t->map[a->parts[i] + j] = j;
        }
    }
    publish(s, t, out);
    return CAT89_OK;
}

static cat89_status compose(void *ctx, const cat89_mor *g, const cat89_mor *f,
                            cat89_mor **out)
{
    struct schema *s = ctx;
    const struct transformation *a = mor(f);
    const struct transformation *b = mor(g);
    struct transformation *t;
    size_t i;
    size_t j;
    size_t k;
    cat89_status st;

    st = new_mor(s, a->source, b->target, &t);
    if (st != CAT89_OK)
    {
        return st;
    }
    for (i = 0; i < s->sorts; ++i)
    {
        for (j = 0; j < a->source->sizes[i]; ++j)
        {
            k = a->source->parts[i] + j;
            t->map[k] = b->map[b->source->parts[i] + a->map[k]];
        }
    }
    publish(s, t, out);
    return CAT89_OK;
}

static cat89_status obj_equal(void *ctx, const cat89_obj *a, const cat89_obj *b,
                              int *out)
{
    (void)ctx;
    *out = a == b;
    return CAT89_OK;
}

static cat89_status mor_equal(void *ctx, const cat89_mor *f, const cat89_mor *g,
                              int *out)
{
    const struct transformation *a = mor(f);
    const struct transformation *b = mor(g);
    size_t i;

    (void)ctx;
    *out = 0;
    if (a->source != b->source || a->target != b->target)
    {
        return CAT89_OK;
    }
    for (i = 0; i < a->source->total; ++i)
    {
        if (a->map[i] != b->map[i])
        {
            return CAT89_OK;
        }
    }
    *out = 1;
    return CAT89_OK;
}

static const cat89_category_ops ops = {dom,      cod,    identity, compose,
                                       same,     retain, release,  owns_obj,
                                       owns_mor, destroy};
static const cat89_eq_ops equality = {obj_equal, mor_equal, NULL};

cat89_status cat89_acset_category_new(cat89_presentation *p, const int *fixed,
                                      const size_t *sizes, size_t count,
                                      const cat89_allocator *allocator,
                                      cat89_category **out, cat89_eq **eq)
{
    struct schema *s;
    cat89_category *category = NULL;
    size_t i;
    size_t n;
    cat89_status st;

    if (eq != NULL)
    {
        *eq = NULL;
    }
    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    if (p == NULL || count != cat89_presentation_object_count(p) ||
        (fixed != NULL && sizes == NULL))
    {
        return CAT89_INVALID;
    }
    if (allocator == NULL)
    {
        allocator = cat89_allocator_default();
    }
    if (allocator->alloc == NULL || allocator->free == NULL)
    {
        return CAT89_INVALID;
    }
    st = cat89_presentation_retain(p);
    if (st != CAT89_OK)
    {
        return st;
    }
    s = cat89_extension_alloc(allocator, sizeof(*s));
    if (s == NULL)
    {
        cat89_presentation_release(p);
        return CAT89_NOMEM;
    }
    s->allocator = *allocator;
    s->presentation = p;
    s->sorts = count;
    s->edges = cat89_presentation_edge_count(p);
    s->objects = NULL;
    s->morphisms = NULL;
    s->fixed = NULL;
    st = cat89_extension_size_mul(count, 2, &n);
    if (st == CAT89_OK)
    {
        st = array(s, n, &s->fixed);
    }
    if (st == CAT89_OK && count != 0 && s->fixed == NULL)
    {
        st = CAT89_NOMEM;
    }
    if (st == CAT89_OK)
    {
        for (i = 0; i < count; ++i)
        {
            s->fixed[2 * i] = fixed != NULL && fixed[i] != 0 ? 1 : 0;
            s->fixed[2 * i + 1] = s->fixed[2 * i] ? sizes[i] : 0;
        }
        st =
            cat89_extension_category_new(&ops, s, &token, allocator, &category);
    }
    if (st != CAT89_OK)
    {
        destroy(s);
        return st;
    }
    if (eq != NULL)
    {
        st = cat89_eq_new(category, &equality, s, allocator, eq);
        if (st != CAT89_OK)
        {
            cat89_category_release(category);
            return st;
        }
    }
    *out = category;
    return CAT89_OK;
}

const cat89_presentation *cat89_acset_schema(const cat89_category *c)
{
    struct schema *s = context(c);

    return s == NULL ? NULL : s->presentation;
}

cat89_status cat89_acset_fixed(const cat89_category *c, size_t sort,
                               int *out_fixed, size_t *out_size)
{
    struct schema *s = context(c);

    if (out_fixed == NULL || out_size == NULL)
    {
        return CAT89_INVALID;
    }
    *out_fixed = 0;
    *out_size = 0;
    if (s == NULL || sort >= s->sorts)
    {
        return CAT89_INVALID;
    }
    *out_fixed = s->fixed[2 * sort] != 0;
    *out_size = s->fixed[2 * sort + 1];
    return CAT89_OK;
}

static cat89_status dimensions(struct schema *s, struct instance *o,
                               const size_t *sizes, size_t cells)
{
    size_t i;
    size_t offset = 0;
    cat89_presentation_edge edge;
    cat89_status st;

    for (i = 0; i < s->sorts; ++i)
    {
        if (s->fixed[2 * i] && sizes[i] != s->fixed[2 * i + 1])
        {
            return CAT89_DOMAIN;
        }
        o->sizes[i] = sizes[i];
        o->parts[i] = o->total;
        st = cat89_extension_size_add(o->total, sizes[i], &o->total);
        if (st != CAT89_OK)
        {
            return st;
        }
    }
    for (i = 0; i < s->edges; ++i)
    {
        st = cat89_presentation_edge_at(s->presentation, i, &edge);
        if (st != CAT89_OK)
        {
            return st;
        }
        o->offsets[i] = offset;
        st = cat89_extension_size_add(offset, sizes[edge.source], &offset);
        if (st != CAT89_OK)
        {
            return st;
        }
    }
    return offset == cells ? CAT89_OK : CAT89_DOMAIN;
}

static cat89_status valid_columns(struct schema *s, struct instance *o)
{
    size_t i;
    size_t j;
    cat89_presentation_edge e;
    cat89_status st;

    for (i = 0; i < s->edges; ++i)
    {
        st = cat89_presentation_edge_at(s->presentation, i, &e);
        if (st != CAT89_OK)
        {
            return st;
        }
        for (j = 0; j < o->sizes[e.source]; ++j)
        {
            if (o->columns[o->offsets[i] + j] >= o->sizes[e.target])
            {
                return CAT89_DOMAIN;
            }
        }
    }
    return CAT89_OK;
}

static size_t evaluate(const struct instance *o,
                       const cat89_presentation_path *path, size_t value)
{
    size_t i;

    for (i = 0; i < path->length; ++i)
    {
        value = o->columns[o->offsets[path->edges[i]] + value];
    }
    return value;
}

static cat89_status equations(struct schema *s, struct instance *o)
{
    size_t i;
    size_t j;
    size_t n = cat89_presentation_equation_count(s->presentation);
    cat89_presentation_equation e;
    cat89_status st;

    for (i = 0; i < n; ++i)
    {
        st = cat89_presentation_equation_at(s->presentation, i, &e);
        if (st != CAT89_OK)
        {
            return st;
        }
        for (j = 0; j < o->sizes[e.left.source]; ++j)
        {
            if (evaluate(o, &e.left, j) != evaluate(o, &e.right, j))
            {
                return CAT89_DOMAIN;
            }
        }
    }
    return CAT89_OK;
}

cat89_status cat89_acset_obj(cat89_category *c, const size_t *sizes,
                             size_t count, const size_t *columns, size_t cells,
                             const cat89_obj **out)
{
    struct schema *s = context(c);
    struct instance *o;
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    if (s == NULL || count != s->sorts || (count != 0 && sizes == NULL) ||
        (cells != 0 && columns == NULL))
    {
        return CAT89_INVALID;
    }
    o = cat89_extension_alloc(&s->allocator, sizeof(*o));
    if (o == NULL)
    {
        return CAT89_NOMEM;
    }
    o->sizes = NULL;
    o->offsets = NULL;
    o->parts = NULL;
    o->columns = NULL;
    o->total = 0;
    st = array(s, count, &o->sizes);
    if (st == CAT89_OK)
    {
        st = array(s, count, &o->parts);
    }
    if (st == CAT89_OK)
    {
        st = array(s, s->edges, &o->offsets);
    }
    if (st == CAT89_OK)
    {
        st = dimensions(s, o, sizes, cells);
    }
    if (st == CAT89_OK)
    {
        st = array(s, cells, &o->columns);
    }
    if (st == CAT89_OK && cells != 0)
    {
        memcpy(o->columns, columns, cells * sizeof(size_t));
    }
    if (st == CAT89_OK)
    {
        st = valid_columns(s, o);
    }
    if (st == CAT89_OK)
    {
        st = equations(s, o);
    }
    if (st != CAT89_OK)
    {
        dispose_obj(s, o);
        return st;
    }
    o->next = s->objects;
    s->objects = o;
    *out = (const cat89_obj *)(const void *)o;
    return CAT89_OK;
}

cat89_status cat89_acset_size(const cat89_category *c, const cat89_obj *o,
                              size_t sort, size_t *out)
{
    struct schema *s = context(c);

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = 0;
    if (s == NULL || sort >= s->sorts || !cat89_owns_obj(c, o))
    {
        return CAT89_INVALID;
    }
    *out = obj(o)->sizes[sort];
    return CAT89_OK;
}

cat89_status cat89_acset_apply(const cat89_category *c, const cat89_obj *o,
                               size_t edge, size_t element, size_t *out)
{
    struct schema *s = context(c);
    cat89_presentation_edge e;
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = 0;
    if (s == NULL || !cat89_owns_obj(c, o))
    {
        return CAT89_INVALID;
    }
    st = cat89_presentation_edge_at(s->presentation, edge, &e);
    if (st != CAT89_OK)
    {
        return st;
    }
    if (element >= obj(o)->sizes[e.source])
    {
        return CAT89_DOMAIN;
    }
    *out = obj(o)->columns[obj(o)->offsets[edge] + element];
    return CAT89_OK;
}

static cat89_status check_components(struct schema *s, const struct instance *a,
                                     const struct instance *b,
                                     const size_t *map)
{
    size_t i;
    size_t j;
    size_t value;
    cat89_presentation_edge e;
    cat89_status st;

    for (i = 0; i < s->sorts; ++i)
    {
        for (j = 0; j < a->sizes[i]; ++j)
        {
            value = map[a->parts[i] + j];
            if (value >= b->sizes[i] || (s->fixed[2 * i] && value != j))
            {
                return CAT89_DOMAIN;
            }
        }
    }
    for (i = 0; i < s->edges; ++i)
    {
        st = cat89_presentation_edge_at(s->presentation, i, &e);
        if (st != CAT89_OK)
        {
            return st;
        }
        for (j = 0; j < a->sizes[e.source]; ++j)
        {
            value = map[a->parts[e.source] + j];
            if (b->columns[b->offsets[i] + value] !=
                map[a->parts[e.target] + a->columns[a->offsets[i] + j]])
            {
                return CAT89_DOMAIN;
            }
        }
    }
    return CAT89_OK;
}

cat89_status cat89_acset_mor(cat89_category *c, const cat89_obj *source,
                             const cat89_obj *target, const size_t *components,
                             size_t cells, cat89_mor **out)
{
    struct schema *s = context(c);
    const struct instance *a;
    const struct instance *b;
    struct transformation *t;
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    if (s == NULL || !cat89_owns_obj(c, source) || !cat89_owns_obj(c, target) ||
        (cells != 0 && components == NULL))
    {
        return CAT89_INVALID;
    }
    a = obj(source);
    b = obj(target);
    if (cells != a->total)
    {
        return CAT89_DOMAIN;
    }
    st = check_components(s, a, b, components);
    if (st == CAT89_OK)
    {
        st = new_mor(s, a, b, &t);
    }
    if (st != CAT89_OK)
    {
        return st;
    }
    if (cells != 0)
    {
        memcpy(t->map, components, cells * sizeof(size_t));
    }
    publish(s, t, out);
    return CAT89_OK;
}

cat89_status cat89_acset_component(const cat89_category *c, const cat89_mor *m,
                                   size_t sort, size_t element, size_t *out)
{
    struct schema *s = context(c);
    const struct transformation *t;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = 0;
    if (s == NULL || sort >= s->sorts || !cat89_owns_mor(c, m))
    {
        return CAT89_INVALID;
    }
    t = mor(m);
    if (element >= t->source->sizes[sort])
    {
        return CAT89_DOMAIN;
    }
    *out = t->map[t->source->parts[sort] + element];
    return CAT89_OK;
}
