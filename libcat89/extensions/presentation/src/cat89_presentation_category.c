#include "cat89.h"
#include <cat89/extension.h>
#include <cat89/presentation.h>
#include <string.h>

struct object
{
    size_t index;
};

struct arrow
{
    unsigned long refs;
    struct arrow *next;
    const struct object *source;
    const struct object *target;
    size_t length;
    size_t *word;
};

struct backend
{
    cat89_allocator allocator;
    cat89_presentation *p;
    struct object *objects;
    size_t count;
    struct arrow *live;
};

static const char token = 0;

static struct backend *context(const cat89_category *c)
{
    void *ctx = NULL;
    cat89_status st;

    st = cat89_extension_category_context(c, &token, &ctx);
    return st == CAT89_OK ? ctx : NULL;
}

static const struct arrow *as_arrow(const cat89_mor *m)
{
    return (const struct arrow *)(const void *)m;
}

static const struct object *as_object(const cat89_obj *o)
{
    return (const struct object *)(const void *)o;
}

static cat89_status dom(void *ctx, const cat89_mor *m, const cat89_obj **out)
{
    (void)ctx;
    *out = (const cat89_obj *)(const void *)as_arrow(m)->source;
    return CAT89_OK;
}

static cat89_status cod(void *ctx, const cat89_mor *m, const cat89_obj **out)
{
    (void)ctx;
    *out = (const cat89_obj *)(const void *)as_arrow(m)->target;
    return CAT89_OK;
}

static int same(void *ctx, const cat89_obj *a, const cat89_obj *b)
{
    (void)ctx;
    return a == b;
}

static int owns_obj(void *ctx, const cat89_obj *obj)
{
    struct backend *b = ctx;
    size_t i;

    for (i = 0; i < b->count; ++i)
    {
        if ((const cat89_obj *)(const void *)&b->objects[i] == obj)
        {
            return 1;
        }
    }
    return 0;
}

static int owns_mor(void *ctx, const cat89_mor *mor)
{
    struct backend *b = ctx;
    struct arrow *m;

    for (m = b->live; m != NULL; m = m->next)
    {
        if ((const cat89_mor *)(const void *)m == mor)
        {
            return 1;
        }
    }
    return 0;
}

static void dispose(struct backend *b, struct arrow *m)
{
    if (m->word != NULL)
    {
        cat89_extension_free(&b->allocator, m->word);
    }
    cat89_extension_free(&b->allocator, m);
}

static cat89_status retain(void *ctx, cat89_mor *mor)
{
    struct arrow *m = (struct arrow *)(void *)mor;

    (void)ctx;
    return cat89_extension_ref_inc(&m->refs);
}

static void release(void *ctx, cat89_mor *mor)
{
    struct backend *b = ctx;
    struct arrow *m = (struct arrow *)(void *)mor;
    struct arrow **link;

    if (!cat89_extension_ref_dec(&m->refs))
    {
        return;
    }
    for (link = &b->live; *link != NULL; link = &(*link)->next)
    {
        if (*link == m)
        {
            *link = m->next;
            dispose(b, m);
            return;
        }
    }
}

static void destroy(void *ctx)
{
    struct backend *b = ctx;
    struct arrow *m;
    cat89_allocator a = b->allocator;

    while (b->live != NULL)
    {
        m = b->live;
        b->live = m->next;
        dispose(b, m);
    }
    if (b->objects != NULL)
    {
        cat89_extension_free(&a, b->objects);
    }
    cat89_presentation_release(b->p);
    cat89_extension_free(&a, b);
}

static cat89_status make(struct backend *b, const struct object *source,
                         const struct object *target, const size_t *left,
                         size_t n, const size_t *right, size_t k,
                         cat89_mor **out)
{
    size_t count;
    size_t bytes;
    struct arrow *m;
    cat89_status st;

    st = cat89_extension_size_add(n, k, &count);
    if (st == CAT89_OK)
    {
        st = cat89_extension_size_mul(count, sizeof(size_t), &bytes);
    }
    if (st != CAT89_OK)
    {
        return st;
    }
    m = cat89_extension_alloc(&b->allocator, sizeof(*m));
    if (m == NULL)
    {
        return CAT89_NOMEM;
    }
    m->word = NULL;
    if (count != 0)
    {
        m->word = cat89_extension_alloc(&b->allocator, bytes);
        if (m->word == NULL)
        {
            dispose(b, m);
            return CAT89_NOMEM;
        }
        if (n != 0)
        {
            memcpy(m->word, left, n * sizeof(size_t));
        }
        if (k != 0)
        {
            memcpy(m->word + n, right, k * sizeof(size_t));
        }
    }
    m->refs = 1;
    m->source = source;
    m->target = target;
    m->length = count;
    m->next = b->live;
    b->live = m;
    *out = (cat89_mor *)(void *)m;
    return CAT89_OK;
}

static cat89_status identity(void *ctx, const cat89_obj *obj, cat89_mor **out)
{
    const struct object *o = as_object(obj);

    return make(ctx, o, o, NULL, 0, NULL, 0, out);
}

static cat89_status compose(void *ctx, const cat89_mor *g, const cat89_mor *f,
                            cat89_mor **out)
{
    const struct arrow *a = as_arrow(f);
    const struct arrow *b = as_arrow(g);

    return make(ctx, a->source, b->target, a->word, a->length, b->word,
                b->length, out);
}

static const cat89_category_ops ops = {dom,      cod,    identity, compose,
                                       same,     retain, release,  owns_obj,
                                       owns_mor, destroy};

cat89_status cat89_presentation_category_new(cat89_presentation *p,
                                             const cat89_allocator *allocator,
                                             cat89_category **out)
{
    struct backend *b;
    size_t bytes;
    size_t i;
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    if (p == NULL)
    {
        return CAT89_INVALID;
    }
    if (allocator == NULL)
    {
        allocator = cat89_allocator_default();
    }
    st = cat89_presentation_retain(p);
    if (st != CAT89_OK)
    {
        return st;
    }
    b = cat89_extension_alloc(allocator, sizeof(*b));
    if (b == NULL)
    {
        cat89_presentation_release(p);
        return CAT89_NOMEM;
    }
    b->allocator = *allocator;
    b->p = p;
    b->objects = NULL;
    b->count = cat89_presentation_object_count(p);
    b->live = NULL;
    st = cat89_extension_size_mul(b->count, sizeof(struct object), &bytes);
    if (st == CAT89_OK && b->count != 0)
    {
        b->objects = cat89_extension_alloc(allocator, bytes);
        if (b->objects == NULL)
        {
            st = CAT89_NOMEM;
        }
    }
    if (st == CAT89_OK)
    {
        for (i = 0; i < b->count; ++i)
        {
            b->objects[i].index = i;
        }
        st = cat89_extension_category_new(&ops, b, &token, allocator, out);
    }
    if (st != CAT89_OK)
    {
        destroy(b);
    }
    return st;
}

cat89_status cat89_presentation_obj(cat89_category *c, size_t index,
                                    const cat89_obj **out)
{
    struct backend *b = context(c);

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    if (b == NULL || index >= b->count)
    {
        return CAT89_INVALID;
    }
    *out = (const cat89_obj *)(const void *)&b->objects[index];
    return CAT89_OK;
}

cat89_status cat89_presentation_mor(cat89_category *c,
                                    const cat89_presentation_path *path,
                                    cat89_mor **out)
{
    struct backend *b = context(c);
    size_t target;
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    if (b == NULL)
    {
        return CAT89_INVALID;
    }
    st = cat89_presentation_target(b->p, path, &target);
    if (st != CAT89_OK)
    {
        return st;
    }
    return make(b, &b->objects[path->source], &b->objects[target], path->edges,
                path->length, NULL, 0, out);
}

cat89_status cat89_presentation_mor_path(const cat89_category *c,
                                         const cat89_mor *mor,
                                         cat89_presentation_path *out)
{
    const struct arrow *m;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    out->source = 0;
    out->length = 0;
    out->edges = NULL;
    if (context(c) == NULL || !cat89_owns_mor(c, mor))
    {
        return CAT89_INVALID;
    }
    m = as_arrow(mor);
    out->source = m->source->index;
    out->length = m->length;
    out->edges = m->word;
    return CAT89_OK;
}
