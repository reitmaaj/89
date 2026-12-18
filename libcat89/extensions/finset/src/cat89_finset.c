#include <cat89/extension.h>
#include <limits.h>
#include <string.h>
#include <cat89/finset.h>
#include "cat89_finset_priv.h"

static const char finset_token = 0;

struct ordinal
{
    size_t size;
    struct ordinal *next;
};

struct function
{
    unsigned long refs;
    const struct ordinal *dom;
    const struct ordinal *cod;
    size_t *map;
    unsigned long *bits;
    int identity;
    struct function *next;
    struct function **prev;
};

struct finset_ctx
{
    cat89_allocator allocator;
    struct ordinal *objects;
    struct function *morphisms;
    const cat89_obj *recent_obj;
    const cat89_mor *recent_mor;
};

static const struct ordinal *ordinal_of(const cat89_obj *obj)
{
    return (const struct ordinal *)(const void *)obj;
}

static const struct function *function_of(const cat89_mor *mor)
{
    return (const struct function *)(const void *)mor;
}

static int owns_obj(void *ctx, const cat89_obj *obj)
{
    struct finset_ctx *fs = ctx;
    struct ordinal *o;

    if (obj != NULL && obj == fs->recent_obj)
    {
        return 1;
    }
    for (o = fs->objects; o != NULL; o = o->next)
    {
        if ((const cat89_obj *)(const void *)o == obj)
        {
            fs->recent_obj = obj;
            return 1;
        }
    }
    return 0;
}

static int owns_mor(void *ctx, const cat89_mor *mor)
{
    struct finset_ctx *fs = ctx;
    struct function *f;

    if (mor != NULL && mor == fs->recent_mor)
    {
        return 1;
    }
    for (f = fs->morphisms; f != NULL; f = f->next)
    {
        if ((const cat89_mor *)(const void *)f == mor)
        {
            fs->recent_mor = mor;
            return 1;
        }
    }
    return 0;
}

static int same(void *ctx, const cat89_obj *a, const cat89_obj *b)
{
    (void)ctx;
    return ordinal_of(a)->size == ordinal_of(b)->size;
}

static cat89_status dom(void *ctx, const cat89_mor *mor,
                        const cat89_obj **out)
{
    (void)ctx;
    *out = (const cat89_obj *)(const void *)function_of(mor)->dom;
    return CAT89_OK;
}

static cat89_status cod(void *ctx, const cat89_mor *mor,
                        const cat89_obj **out)
{
    (void)ctx;
    *out = (const cat89_obj *)(const void *)function_of(mor)->cod;
    return CAT89_OK;
}

#define WORD_BITS (sizeof(unsigned long) * CHAR_BIT)

static size_t words(size_t n)
{
    return n / WORD_BITS + (n % WORD_BITS != 0 ? 1U : 0U);
}

static size_t value_at(const struct function *f, size_t i)
{
    if (f->identity)
    {
        return i;
    }
    if (f->bits != NULL)
    {
        return (size_t)((f->bits[i / WORD_BITS] >> (i % WORD_BITS)) & 1UL);
    }
    return f->map[i];
}

static void set_at(struct function *f, size_t i, size_t value)
{
    if (f->bits != NULL)
    {
        if (value != 0)
        {
            f->bits[i / WORD_BITS] |= 1UL << (i % WORD_BITS);
        }
    }
    else
    {
        f->map[i] = value;
    }
}

static void dispose(struct finset_ctx *fs, struct function *f)
{
    if (f->map != NULL)
    {
        cat89_extension_free(&fs->allocator, f->map);
    }
    cat89_extension_free(&fs->allocator, f->bits);
    cat89_extension_free(&fs->allocator, f);
}

static cat89_status function_new(struct finset_ctx *fs,
                                const struct ordinal *a,
                                const struct ordinal *b,
                                int is_identity, struct function **out)
{
    struct function *f;
    size_t bytes;
    cat89_status st;

    *out = NULL;
    st = cat89_extension_size_mul(is_identity ? 0 : (b->size == 2 ? words(a->size) : a->size),
                             b->size == 2 ? sizeof(unsigned long) : sizeof(size_t),
                             &bytes);
    if (st != CAT89_OK)
    {
        return st;
    }
    f = cat89_extension_alloc(&fs->allocator, sizeof(*f));
    if (f == NULL)
    {
        return CAT89_NOMEM;
    }
    f->map = NULL;
    f->bits = NULL;
    f->identity = is_identity;
    if (bytes != 0 && b->size == 2)
    {
        f->bits = cat89_extension_alloc(&fs->allocator, bytes);
        if (f->bits != NULL)
        {
            memset(f->bits, 0, bytes);
        }
    }
    else if (bytes != 0)
    {
        f->map = cat89_extension_alloc(&fs->allocator, bytes);
    }
    if (bytes != 0 && f->map == NULL && f->bits == NULL)
    {
        dispose(fs, f);
        return CAT89_NOMEM;
    }
    f->refs = 1;
    f->dom = a;
    f->cod = b;
    f->next = NULL;
    f->prev = NULL;
    *out = f;
    return CAT89_OK;
}

static void publish(struct finset_ctx *fs, struct function *f,
                    cat89_mor **out)
{
    f->next = fs->morphisms;
    f->prev = &fs->morphisms;
    if (f->next != NULL)
    {
        f->next->prev = &f->next;
    }
    fs->morphisms = f;
    *out = (cat89_mor *)(void *)f;
}

static cat89_status identity(void *ctx, const cat89_obj *obj,
                             cat89_mor **out)
{
    struct finset_ctx *fs = ctx;
    struct function *f;
    cat89_status st;

    st = function_new(fs, ordinal_of(obj), ordinal_of(obj), 1, &f);
    if (st != CAT89_OK)
    {
        return st;
    }
    publish(fs, f, out);
    return CAT89_OK;
}

static cat89_status compose(void *ctx, const cat89_mor *g,
                            const cat89_mor *f, cat89_mor **out)
{
    struct finset_ctx *fs = ctx;
    const struct function *left = function_of(f);
    const struct function *right = function_of(g);
    struct function *result;
    size_t i;
    cat89_status st;

    if (left->identity || right->identity)
    {
        cat89_mor *m = (cat89_mor *)(void *)(left->identity ? right : left);
        st = cat89_extension_ref_inc(&((struct function *)(void *)m)->refs);
        if (st == CAT89_OK)
        {
            *out = m;
        }
        return st;
    }
    st = function_new(fs, left->dom, right->cod, 0, &result);
    if (st != CAT89_OK)
    {
        return st;
    }
    for (i = 0; i < left->dom->size; ++i)
    {
        set_at(result, i, value_at(right, value_at(left, i)));
    }
    publish(fs, result, out);
    return CAT89_OK;
}

static cat89_status retain(void *ctx, cat89_mor *mor)
{
    struct function *f = (struct function *)(void *)mor;

    (void)ctx;
    return cat89_extension_ref_inc(&f->refs);
}

static void release(void *ctx, cat89_mor *mor)
{
    struct finset_ctx *fs = ctx;
    struct function *f = (struct function *)(void *)mor;
    if (!cat89_extension_ref_dec(&f->refs))
    {
        return;
    }
    if (fs->recent_mor == mor)
    {
        fs->recent_mor = NULL;
    }
    *f->prev = f->next;
    if (f->next != NULL)
    {
        f->next->prev = f->prev;
    }
    dispose(fs, f);
}

static void destroy(void *ctx)
{
    struct finset_ctx *fs = ctx;
    struct ordinal *o;
    struct function *f;

    while (fs->morphisms != NULL)
    {
        f = fs->morphisms;
        fs->morphisms = f->next;
        dispose(fs, f);
    }
    while (fs->objects != NULL)
    {
        o = fs->objects;
        fs->objects = o->next;
        cat89_extension_free(&fs->allocator, o);
    }
    cat89_extension_free(&fs->allocator, fs);
}

static const cat89_category_ops ops = {
    dom, cod, identity, compose, same, retain, release, owns_obj, owns_mor,
    destroy};

static cat89_status obj_equal(void *ctx, const cat89_obj *a,
                              const cat89_obj *b, int *out)
{
    *out = same(ctx, a, b);
    return CAT89_OK;
}

static cat89_status mor_equal(void *ctx, const cat89_mor *a,
                              const cat89_mor *b, int *out)
{
    const struct function *f = function_of(a);
    const struct function *g = function_of(b);
    size_t i;

    (void)ctx;
    *out = 0;
    if (f->dom->size != g->dom->size || f->cod->size != g->cod->size)
    {
        return CAT89_OK;
    }
    if (f == g || (f->identity && g->identity))
    {
        *out = 1;
        return CAT89_OK;
    }
    if (f->bits != NULL && g->bits != NULL)
    {
        *out = memcmp(f->bits, g->bits,
                      words(f->dom->size) * sizeof(unsigned long)) == 0;
        return CAT89_OK;
    }
    for (i = 0; i < f->dom->size; ++i)
    {
        if (value_at(f, i) != value_at(g, i))
        {
            return CAT89_OK;
        }
    }
    *out = 1;
    return CAT89_OK;
}

static const cat89_eq_ops eq_ops = {obj_equal, mor_equal, NULL};

static struct finset_ctx *context(const cat89_category *category)
{
    void *ctx = NULL;
    cat89_status st;

    st = cat89_extension_category_context(category, &finset_token, &ctx);
    return st == CAT89_OK ? ctx : NULL;
}

cat89_status cat89_finset_category_new(const cat89_allocator *allocator,
                                      cat89_category **out_category,
                                      cat89_eq **out_eq)
{
    struct finset_ctx *fs;
    cat89_category *category;
    cat89_status st;

    if (out_eq != NULL)
    {
        *out_eq = NULL;
    }
    if (out_category == NULL)
    {
        return CAT89_INVALID;
    }
    *out_category = NULL;
    if (allocator == NULL)
    {
        allocator = cat89_allocator_default();
    }
    if (allocator->alloc == NULL || allocator->free == NULL ||
        allocator->realloc == NULL)
    {
        return CAT89_INVALID;
    }
    fs = cat89_extension_alloc(allocator, sizeof(*fs));
    if (fs == NULL)
    {
        return CAT89_NOMEM;
    }
    fs->allocator = *allocator;
    fs->objects = NULL;
    fs->morphisms = NULL;
    fs->recent_obj = NULL;
    fs->recent_mor = NULL;
    st = cat89_extension_category_new(&ops, fs, &finset_token, allocator,
                                      &category);
    if (st != CAT89_OK)
    {
        destroy(fs);
        return st;
    }
    if (out_eq != NULL)
    {
        st = cat89_eq_new(category, &eq_ops, NULL, allocator, out_eq);
        if (st != CAT89_OK)
        {
            cat89_category_release(category);
            return st;
        }
    }
    *out_category = category;
    return CAT89_OK;
}

cat89_status cat89_finset_obj(cat89_category *category, size_t cardinality,
                             const cat89_obj **out_obj)
{
    struct finset_ctx *fs = context(category);
    struct ordinal *o;

    if (out_obj == NULL)
    {
        return CAT89_INVALID;
    }
    *out_obj = NULL;
    if (fs == NULL)
    {
        return CAT89_INVALID;
    }
    for (o = fs->objects; o != NULL; o = o->next)
    {
        if (o->size == cardinality)
        {
            *out_obj = (const cat89_obj *)(const void *)o;
            return CAT89_OK;
        }
    }
    o = cat89_extension_alloc(&fs->allocator, sizeof(*o));
    if (o == NULL)
    {
        return CAT89_NOMEM;
    }
    o->size = cardinality;
    o->next = fs->objects;
    fs->objects = o;
    *out_obj = (const cat89_obj *)(const void *)o;
    return CAT89_OK;
}

cat89_status cat89_finset_mor(cat89_category *category, const cat89_obj *a,
                             const cat89_obj *b, const size_t *mapping,
                             size_t length, cat89_mor **out_mor)
{
    struct finset_ctx *fs = context(category);
    struct function *f;
    size_t i;
    cat89_status st;

    if (out_mor == NULL)
    {
        return CAT89_INVALID;
    }
    *out_mor = NULL;
    if (fs == NULL || !cat89_owns_obj(category, a) ||
        !cat89_owns_obj(category, b))
    {
        return CAT89_INVALID;
    }
    if (length != ordinal_of(a)->size || (length != 0 && mapping == NULL))
    {
        return CAT89_INVALID;
    }
    for (i = 0; i < length; ++i)
    {
        if (mapping[i] >= ordinal_of(b)->size)
        {
            return CAT89_DOMAIN;
        }
    }
    st = function_new(fs, ordinal_of(a), ordinal_of(b), 0, &f);
    if (st != CAT89_OK)
    {
        return st;
    }
    for (i = 0; i < length; ++i)
    {
        set_at(f, i, mapping[i]);
    }
    publish(fs, f, out_mor);
    return CAT89_OK;
}

cat89_status cat89_finset_cardinality(const cat89_category *category,
                                     const cat89_obj *obj, size_t *out_size)
{
    if (out_size == NULL)
    {
        return CAT89_INVALID;
    }
    *out_size = 0;
    if (context(category) == NULL || !cat89_owns_obj(category, obj))
    {
        return CAT89_INVALID;
    }
    *out_size = ordinal_of(obj)->size;
    return CAT89_OK;
}

cat89_status cat89_finset_apply(const cat89_category *category,
                               const cat89_mor *mor, size_t index,
                               size_t *out_index)
{
    const struct function *f;

    if (out_index == NULL)
    {
        return CAT89_INVALID;
    }
    *out_index = 0;
    if (context(category) == NULL || !cat89_owns_mor(category, mor))
    {
        return CAT89_INVALID;
    }
    f = function_of(mor);
    if (index >= f->dom->size)
    {
        return CAT89_DOMAIN;
    }
    *out_index = value_at(f, index);
    return CAT89_OK;
}

int cat89_finset_is_category(const cat89_category *category)
{
    return context(category) != NULL;
}

/* Backend-private kernels: validate all handles before touching payloads. */
static cat89_status truth_result(struct finset_ctx *fs,
                                  const struct ordinal *domain,
                                  const struct ordinal *truth,
                                  struct function **out)
{
    return function_new(fs, domain, truth, 0, out);
}

static void mask_tail(struct function *f)
{
    size_t rem = f->dom->size % WORD_BITS;
    if (rem != 0)
    {
        f->bits[words(f->dom->size) - 1] &= (1UL << rem) - 1UL;
    }
}

cat89_status cat89_priv_finset_top(cat89_category *c, const cat89_obj *a,
                                   const cat89_obj *truth, cat89_mor **out)
{
    struct finset_ctx *fs = context(c);
    struct function *r;
    size_t i;
    cat89_status st;
    *out = NULL;
    if (fs == NULL || !cat89_owns_obj(c, a) || !cat89_owns_obj(c, truth) ||
        ordinal_of(truth)->size != 2)
    {
        return CAT89_INVALID;
    }
    st = truth_result(fs, ordinal_of(a), ordinal_of(truth), &r);
    if (st == CAT89_OK)
    {
        for (i = 0; i < words(r->dom->size); ++i)
        {
            r->bits[i] = ~0UL;
        }
        mask_tail(r);
        publish(fs, r, out);
    }
    return st;
}

cat89_status cat89_priv_finset_boolean(cat89_category *c, cat89_mor *p,
                                       cat89_mor *q, int op, cat89_mor **out)
{
    struct finset_ctx *fs = context(c);
    const struct function *a, *b = NULL;
    struct function *r;
    cat89_status st;
    size_t i, x, y;
    *out = NULL;
    if (fs == NULL || !cat89_owns_mor(c, p) ||
        (op != 0 && !cat89_owns_mor(c, q)))
    {
        return CAT89_INVALID;
    }
    a = function_of(p);
    if (op != 0)
    {
        b = function_of(q);
    }
    if (a->cod->size != 2 || (b != NULL &&
        (b->cod->size != 2 || a->dom->size != b->dom->size)))
    {
        return CAT89_DOMAIN;
    }
    st = truth_result(fs, a->dom, a->cod, &r);
    if (st != CAT89_OK)
    {
        return st;
    }
    if (a->bits != NULL && (b == NULL || b->bits != NULL))
    {
        for (i = 0; i < words(a->dom->size); ++i)
        {
            r->bits[i] = op == 0 ? ~a->bits[i] :
                (op == 1 ? a->bits[i] & b->bits[i] : a->bits[i] | b->bits[i]);
        }
        mask_tail(r);
    }
    else
    {
        for (i = 0; i < a->dom->size; ++i)
        {
            x = value_at(a, i);
            y = b == NULL ? 0 : value_at(b, i);
            set_at(r, i, op == 0 ? 1 - x : (op == 1 ? x & y : x | y));
        }
    }
    publish(fs, r, out);
    return CAT89_OK;
}

cat89_status cat89_priv_finset_exists(cat89_category *c, cat89_mor *f,
                                      cat89_mor *p, cat89_mor **out)
{
    struct finset_ctx *fs = context(c);
    const struct function *map, *pred;
    struct function *r;
    size_t i;
    cat89_status st;
    *out = NULL;
    if (fs == NULL || !cat89_owns_mor(c, f) || !cat89_owns_mor(c, p))
    {
        return CAT89_INVALID;
    }
    map = function_of(f);
    pred = function_of(p);
    if (pred->cod->size != 2 || pred->dom->size != map->dom->size)
    {
        return CAT89_DOMAIN;
    }
    st = truth_result(fs, map->cod, pred->cod, &r);
    if (st != CAT89_OK)
    {
        return st;
    }
    for (i = 0; i < map->dom->size; ++i)
    {
        if (value_at(pred, i) != 0)
        {
            set_at(r, value_at(map, i), 1);
        }
    }
    publish(fs, r, out);
    return CAT89_OK;
}

cat89_status cat89_finset_copy(const cat89_category *c, const cat89_mor *mor,
                               size_t *out, size_t length)
{
    const struct function *f;
    size_t i;
    if (context(c) == NULL || !cat89_owns_mor(c, mor))
    {
        return CAT89_INVALID;
    }
    f = function_of(mor);
    if (length != f->dom->size || (length != 0 && out == NULL))
    {
        return CAT89_DOMAIN;
    }
    if (f->map != NULL)
    {
        memcpy(out, f->map, length * sizeof(size_t));
        return CAT89_OK;
    }
    for (i = 0; i < length; ++i)
    {
        out[i] = value_at(f, i);
    }
    return CAT89_OK;
}
