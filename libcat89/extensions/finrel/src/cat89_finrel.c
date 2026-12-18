#include <cat89/extension.h>
#include <cat89/finrel.h>
#include <cat89/finset.h>
#include <limits.h>
#include <string.h>

static const char rel_token = 0;
#include <stdlib.h>

struct entry
{
    size_t a;
    size_t b;
};

struct rel_mor
{
    unsigned long refs;
    const cat89_obj *dom;
    const cat89_obj *cod;
    cat89_extension_vec entries;
    struct rel_mor *next;
};

struct rel_ctx
{
    cat89_allocator allocator;
    cat89_category *base;
    struct rel_mor *live;
};

static const struct rel_mor *read_mor(const cat89_mor *mor)
{
    return (const struct rel_mor *)(const void *)mor;
}

static int owns_obj(void *ctx, const cat89_obj *obj)
{
    struct rel_ctx *s = ctx;

    return cat89_owns_obj(s->base, obj);
}

static int owns_mor(void *ctx, const cat89_mor *mor)
{
    struct rel_ctx *s = ctx;
    struct rel_mor *m;

    for (m = s->live; m != NULL; m = m->next)
    {
        if ((const cat89_mor *)(const void *)m == mor)
        {
            return 1;
        }
    }
    return 0;
}

static int same(void *ctx, const cat89_obj *a, const cat89_obj *b)
{
    struct rel_ctx *s = ctx;

    return cat89_obj_same(s->base, a, b);
}

static cat89_status dom(void *ctx, const cat89_mor *mor, const cat89_obj **out)
{
    (void)ctx;
    *out = read_mor(mor)->dom;
    return CAT89_OK;
}

static cat89_status cod(void *ctx, const cat89_mor *mor, const cat89_obj **out)
{
    (void)ctx;
    *out = read_mor(mor)->cod;
    return CAT89_OK;
}

static struct rel_mor *mor_new(struct rel_ctx *s, const cat89_obj *a,
                               const cat89_obj *b)
{
    struct rel_mor *m;

    m = cat89_extension_alloc(&s->allocator, sizeof(*m));
    if (m != NULL)
    {
        m->refs = 1;
        m->dom = a;
        m->cod = b;
        m->next = NULL;
        cat89_extension_vec_init(&m->entries, sizeof(struct entry));
    }
    return m;
}

static void dispose(struct rel_ctx *s, struct rel_mor *m)
{
    cat89_extension_vec_free(&m->entries, &s->allocator);
    cat89_extension_free(&s->allocator, m);
}

static int compare(const void *left, const void *right)
{
    const struct entry *a = left;
    const struct entry *b = right;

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

static cat89_status normalize(struct rel_mor *m)
{
    struct entry *e = m->entries.data;
    size_t i;
    size_t n = 0;

    if (m->entries.len > 1)
    {
        qsort(e, m->entries.len, sizeof(*e), compare);
    }
    for (i = 0; i < m->entries.len; ++i)
    {
        if (n == 0 || compare(&e[n - 1], &e[i]) != 0)
        {
            e[n++] = e[i];
        }
    }
    m->entries.len = n;
    return CAT89_OK;
}

static cat89_status finish(struct rel_ctx *s, struct rel_mor *m,
                           cat89_status st, cat89_mor **out)
{
    if (st == CAT89_OK)
    {
        st = normalize(m);
    }
    if (st != CAT89_OK)
    {
        dispose(s, m);
        return st;
    }
    m->next = s->live;
    s->live = m;
    *out = (cat89_mor *)(void *)m;
    return CAT89_OK;
}

static cat89_status identity(void *ctx, const cat89_obj *obj, cat89_mor **out)
{
    struct rel_ctx *s = ctx;
    struct rel_mor *m;
    struct entry e;
    size_t n;
    size_t i;
    cat89_status st;

    st = cat89_finset_cardinality(s->base, obj, &n);
    if (st != CAT89_OK)
    {
        return st;
    }
    m = mor_new(s, obj, obj);
    if (m == NULL)
    {
        return CAT89_NOMEM;
    }
    for (i = 0; i < n && st == CAT89_OK; ++i)
    {
        e.a = i;
        e.b = i;
        st = cat89_extension_vec_push(&m->entries, &s->allocator, &e);
    }
    return finish(s, m, st, out);
}

static size_t lower(const struct entry *entries, size_t n,
                    const struct entry *key)
{
    size_t lo = 0;
    size_t hi = n;
    size_t mid;

    while (lo < hi)
    {
        mid = lo + (hi - lo) / 2;
        if (compare(&entries[mid], key) < 0)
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

static cat89_status multiply_row(struct rel_ctx *s, struct rel_mor *m,
                                 const struct entry *f, const struct rel_mor *g)
{
    const struct entry *entries = g->entries.data;
    struct entry key;
    struct entry e;
    size_t i;
    cat89_status st;

    key.a = f->b;
    key.b = 0;
    i = lower(entries, g->entries.len, &key);
    e.a = f->a;
    while (i < g->entries.len && entries[i].a == f->b)
    {
        e.b = entries[i].b;
        st = cat89_extension_vec_push(&m->entries, &s->allocator, &e);
        if (st != CAT89_OK)
        {
            return st;
        }
        ++i;
    }
    return CAT89_OK;
}

static cat89_status compose(void *ctx, const cat89_mor *g, const cat89_mor *f,
                            cat89_mor **out)
{
    struct rel_ctx *s = ctx;
    const struct rel_mor *fm = read_mor(f);
    const struct rel_mor *gm = read_mor(g);
    const struct entry *entries = fm->entries.data;
    struct rel_mor *m;
    size_t i;
    cat89_status st = CAT89_OK;

    m = mor_new(s, fm->dom, gm->cod);
    if (m == NULL)
    {
        return CAT89_NOMEM;
    }
    for (i = 0; i < fm->entries.len && st == CAT89_OK; ++i)
    {
        st = multiply_row(s, m, &entries[i], gm);
    }
    return finish(s, m, st, out);
}

static cat89_status retain(void *ctx, cat89_mor *mor)
{
    struct rel_mor *m = (struct rel_mor *)(void *)mor;

    (void)ctx;
    return cat89_extension_ref_inc(&m->refs);
}

static void release(void *ctx, cat89_mor *mor)
{
    struct rel_ctx *s = ctx;
    struct rel_mor *m = (struct rel_mor *)(void *)mor;
    struct rel_mor **link;

    if (!cat89_extension_ref_dec(&m->refs))
    {
        return;
    }
    for (link = &s->live; *link != NULL; link = &(*link)->next)
    {
        if (*link == m)
        {
            *link = m->next;
            dispose(s, m);
            return;
        }
    }
}

static void destroy(void *ctx)
{
    struct rel_ctx *s = ctx;
    struct rel_mor *m;

    while (s->live != NULL)
    {
        m = s->live;
        s->live = m->next;
        dispose(s, m);
    }
    cat89_category_release(s->base);
    cat89_extension_free(&s->allocator, s);
}

static const cat89_category_ops ops = {dom,      cod,    identity, compose,
                                       same,     retain, release,  owns_obj,
                                       owns_mor, destroy};

static cat89_status obj_equal(void *ctx, const cat89_obj *a, const cat89_obj *b,
                              int *out)
{
    *out = same(ctx, a, b);
    return CAT89_OK;
}

static cat89_status mor_equal(void *ctx, const cat89_mor *f, const cat89_mor *g,
                              int *out)
{
    const struct rel_mor *a = read_mor(f);
    const struct rel_mor *b = read_mor(g);
    const struct entry *x = a->entries.data;
    const struct entry *y = b->entries.data;
    size_t i;

    *out = 0;
    if (!same(ctx, a->dom, b->dom) || !same(ctx, a->cod, b->cod) ||
        a->entries.len != b->entries.len)
    {
        return CAT89_OK;
    }
    for (i = 0; i < a->entries.len; ++i)
    {
        if (compare(&x[i], &y[i]) != 0)
        {
            return CAT89_OK;
        }
    }
    *out = 1;
    return CAT89_OK;
}

static const cat89_eq_ops eq_ops = {obj_equal, mor_equal, NULL};

static struct rel_ctx *context(const cat89_category *category)
{
    void *ctx = NULL;
    cat89_status st;

    st = cat89_extension_category_context(category, &rel_token, &ctx);
    return st == CAT89_OK ? ctx : NULL;
}

cat89_status cat89_finrel_category_new(cat89_category *base,
                                       const cat89_allocator *allocator,
                                       cat89_category **out, cat89_eq **out_eq)
{
    struct rel_ctx *s;
    cat89_category *category;
    cat89_status st;

    if (out_eq != NULL)
    {
        *out_eq = NULL;
    }
    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    if (!cat89_finset_is_category(base))
    {
        return CAT89_INVALID;
    }
    if (allocator == NULL)
    {
        allocator = cat89_allocator_default();
    }
    st = cat89_category_retain(base);
    if (st != CAT89_OK)
    {
        return st;
    }
    s = cat89_extension_alloc(allocator, sizeof(*s));
    if (s == NULL)
    {
        cat89_category_release(base);
        return CAT89_NOMEM;
    }
    s->allocator = *allocator;
    s->base = base;
    s->live = NULL;
    st =
        cat89_extension_category_new(&ops, s, &rel_token, allocator, &category);
    if (st != CAT89_OK)
    {
        destroy(s);
        return st;
    }
    if (out_eq != NULL)
    {
        st = cat89_eq_new(category, &eq_ops, s, allocator, out_eq);
        if (st != CAT89_OK)
        {
            cat89_category_release(category);
            return st;
        }
    }
    *out = category;
    return CAT89_OK;
}

static cat89_status span_endpoints(struct rel_ctx *s, const cat89_mor *l,
                                   const cat89_mor *r, const cat89_obj **a,
                                   const cat89_obj **b, size_t *n)
{
    const cat89_obj *x;
    const cat89_obj *y;
    cat89_status st;

    st = cat89_dom(s->base, l, &x);
    if (st == CAT89_OK)
    {
        st = cat89_dom(s->base, r, &y);
    }
    if (st == CAT89_OK && !cat89_obj_same(s->base, x, y))
    {
        st = CAT89_DOMAIN;
    }
    if (st == CAT89_OK)
    {
        st = cat89_cod(s->base, l, a);
    }
    if (st == CAT89_OK)
    {
        st = cat89_cod(s->base, r, b);
    }
    if (st == CAT89_OK)
    {
        st = cat89_finset_cardinality(s->base, x, n);
    }
    return st;
}

cat89_status cat89_finrel_from_span(cat89_category *category,
                                    const cat89_mor *l, const cat89_mor *r,
                                    cat89_mor **out)
{
    struct rel_ctx *s = context(category);
    struct rel_mor *m;
    const cat89_obj *a;
    const cat89_obj *b;
    struct entry e;
    size_t n;
    size_t i;
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    if (s == NULL)
    {
        return CAT89_INVALID;
    }
    st = span_endpoints(s, l, r, &a, &b, &n);
    if (st != CAT89_OK)
    {
        return st;
    }
    m = mor_new(s, a, b);
    if (m == NULL)
    {
        return CAT89_NOMEM;
    }
    for (i = 0; i < n && st == CAT89_OK; ++i)
    {
        st = cat89_finset_apply(s->base, l, i, &e.a);
        if (st == CAT89_OK)
        {
            st = cat89_finset_apply(s->base, r, i, &e.b);
        }
        if (st == CAT89_OK)
        {
            st = cat89_extension_vec_push(&m->entries, &s->allocator, &e);
        }
    }
    return finish(s, m, st, out);
}

cat89_status cat89_finrel_contains(const cat89_category *category,
                                   const cat89_mor *mor, size_t a, size_t b,
                                   int *out)
{
    struct rel_ctx *s = context(category);
    const struct rel_mor *m;
    const struct entry *entries;
    struct entry key;
    size_t n;
    size_t i;
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = 0;
    if (s == NULL || !cat89_owns_mor(category, mor))
    {
        return CAT89_INVALID;
    }
    m = read_mor(mor);
    st = cat89_finset_cardinality(s->base, m->dom, &n);
    if (st != CAT89_OK || a >= n)
    {
        return st == CAT89_OK ? CAT89_DOMAIN : st;
    }
    st = cat89_finset_cardinality(s->base, m->cod, &n);
    if (st != CAT89_OK || b >= n)
    {
        return st == CAT89_OK ? CAT89_DOMAIN : st;
    }
    key.a = a;
    key.b = b;
    entries = m->entries.data;
    i = lower(entries, m->entries.len, &key);
    if (i < m->entries.len && compare(&entries[i], &key) == 0)
    {
        *out = 1;
    }
    return CAT89_OK;
}

cat89_status cat89_finrel_mor_new(cat89_category *category,
                                  const cat89_obj *source,
                                  const cat89_obj *target,
                                  const cat89_finrel_pair *pairs, size_t count,
                                  cat89_mor **out)
{
    struct rel_ctx *s = context(category);
    struct rel_mor *m;
    struct entry e;
    size_t a;
    size_t b;
    size_t i;
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    if (s == NULL || (count != 0 && pairs == NULL))
    {
        return CAT89_INVALID;
    }
    st = cat89_finset_cardinality(s->base, source, &a);
    if (st == CAT89_OK)
    {
        st = cat89_finset_cardinality(s->base, target, &b);
    }
    if (st != CAT89_OK)
    {
        return st;
    }
    m = mor_new(s, source, target);
    if (m == NULL)
    {
        return CAT89_NOMEM;
    }
    for (i = 0; i < count && st == CAT89_OK; ++i)
    {
        e.a = pairs[i].source;
        e.b = pairs[i].target;
        if (e.a >= a || e.b >= b)
        {
            st = CAT89_DOMAIN;
        }
        else
        {
            st = cat89_extension_vec_push(&m->entries, &s->allocator, &e);
        }
    }
    return finish(s, m, st, out);
}

cat89_status cat89_finrel_converse(cat89_category *category,
                                   const cat89_mor *mor, cat89_mor **out)
{
    struct rel_ctx *s = context(category);
    const struct rel_mor *input;
    const struct entry *entries;
    struct rel_mor *m;
    struct entry e;
    size_t i;
    cat89_status st = CAT89_OK;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    if (s == NULL || !cat89_owns_mor(category, mor))
    {
        return CAT89_INVALID;
    }
    input = read_mor(mor);
    entries = input->entries.data;
    m = mor_new(s, input->cod, input->dom);
    if (m == NULL)
    {
        return CAT89_NOMEM;
    }
    for (i = 0; i < input->entries.len && st == CAT89_OK; ++i)
    {
        e.a = entries[i].b;
        e.b = entries[i].a;
        st = cat89_extension_vec_push(&m->entries, &s->allocator, &e);
    }
    return finish(s, m, st, out);
}

size_t cat89_finrel_count(const cat89_category *category, const cat89_mor *mor)
{
    if (context(category) == NULL || !cat89_owns_mor(category, mor))
    {
        return 0;
    }
    return read_mor(mor)->entries.len;
}
