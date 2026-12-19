#include "cat89.h"
#include <cat89/extension.h>
#include <cat89/fincospan.h>
#include <cat89/finset.h>
#include <stddef.h>

#define ABSENT ((size_t)-1)

struct cospan
{
    unsigned long refs;
    struct cospan *next;
    const cat89_obj *source;
    const cat89_obj *target;
    size_t a;
    size_t b;
    size_t used;
    size_t isolated;
    size_t *boundary;
};

struct backend
{
    cat89_allocator allocator;
    cat89_category *base;
    struct cospan *live;
};

static const char token = 0;

static struct backend *context(const cat89_category *c)
{
    void *ctx = NULL;
    cat89_status st;

    st = cat89_extension_category_context(c, &token, &ctx);
    return st == CAT89_OK ? ctx : NULL;
}

static const struct cospan *read_mor(const cat89_mor *m)
{
    return (const struct cospan *)(const void *)m;
}

static void drop(struct backend *b, void *p)
{
    if (p != NULL)
    {
        cat89_extension_free(&b->allocator, p);
    }
}

static cat89_status array(struct backend *b, size_t n, size_t **out)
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
    *out = cat89_extension_alloc(&b->allocator, bytes);
    return *out == NULL ? CAT89_NOMEM : CAT89_OK;
}

static int owns_obj(void *ctx, const cat89_obj *o)
{
    struct backend *b = ctx;

    return cat89_owns_obj(b->base, o);
}

static int owns_mor(void *ctx, const cat89_mor *m)
{
    struct backend *b = ctx;
    struct cospan *p;

    for (p = b->live; p != NULL; p = p->next)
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
    struct backend *s = ctx;

    return cat89_obj_same(s->base, a, b);
}

static cat89_status dom(void *ctx, const cat89_mor *m, const cat89_obj **out)
{
    (void)ctx;
    *out = read_mor(m)->source;
    return CAT89_OK;
}

static cat89_status cod(void *ctx, const cat89_mor *m, const cat89_obj **out)
{
    (void)ctx;
    *out = read_mor(m)->target;
    return CAT89_OK;
}

static void dispose(struct backend *b, struct cospan *m)
{
    drop(b, m->boundary);
    drop(b, m);
}

static cat89_status retain(void *ctx, cat89_mor *m)
{
    struct cospan *p = (struct cospan *)(void *)m;

    (void)ctx;
    return cat89_extension_ref_inc(&p->refs);
}

static void release(void *ctx, cat89_mor *m)
{
    struct backend *b = ctx;
    struct cospan *p = (struct cospan *)(void *)m;
    struct cospan **link;

    if (!cat89_extension_ref_dec(&p->refs))
    {
        return;
    }
    for (link = &b->live; *link != NULL; link = &(*link)->next)
    {
        if (*link == p)
        {
            *link = p->next;
            dispose(b, p);
            return;
        }
    }
}

static void destroy(void *ctx)
{
    struct backend *b = ctx;
    struct cospan *p;

    while (b->live != NULL)
    {
        p = b->live;
        b->live = p->next;
        dispose(b, p);
    }
    cat89_category_release(b->base);
    cat89_extension_free(&b->allocator, b);
}

static cat89_status new_mor(struct backend *b, const cat89_obj *source,
                            const cat89_obj *target, struct cospan **out)
{
    struct cospan *m;
    size_t total;
    cat89_status st;

    *out = NULL;
    m = cat89_extension_alloc(&b->allocator, sizeof(*m));
    if (m == NULL)
    {
        return CAT89_NOMEM;
    }
    m->refs = 1;
    m->source = source;
    m->target = target;
    m->used = 0;
    m->isolated = 0;
    m->boundary = NULL;
    st = cat89_finset_cardinality(b->base, source, &m->a);
    if (st == CAT89_OK)
    {
        st = cat89_finset_cardinality(b->base, target, &m->b);
    }
    if (st == CAT89_OK)
    {
        st = cat89_extension_size_add(m->a, m->b, &total);
    }
    if (st == CAT89_OK)
    {
        st = array(b, total, &m->boundary);
    }
    if (st != CAT89_OK)
    {
        dispose(b, m);
        return st;
    }
    *out = m;
    return CAT89_OK;
}

static void publish(struct backend *b, struct cospan *m, cat89_mor **out)
{
    m->next = b->live;
    b->live = m;
    *out = (cat89_mor *)(void *)m;
}

static cat89_status identity(void *ctx, const cat89_obj *o, cat89_mor **out)
{
    struct backend *b = ctx;
    struct cospan *m;
    size_t i;
    cat89_status st;

    st = new_mor(b, o, o, &m);
    if (st != CAT89_OK)
    {
        return st;
    }
    m->used = m->a;
    for (i = 0; i < m->a; ++i)
    {
        m->boundary[i] = i;
        m->boundary[m->a + i] = i;
    }
    publish(b, m, out);
    return CAT89_OK;
}

static size_t root(size_t *parent, size_t i)
{
    while (parent[i] != i)
    {
        parent[i] = parent[parent[i]];
        i = parent[i];
    }
    return i;
}

static void join(size_t *parent, size_t a, size_t b)
{
    a = root(parent, a);
    b = root(parent, b);
    if (a != b)
    {
        parent[b] = a;
    }
}

static cat89_status normalize(struct backend *b, struct cospan *m,
                              size_t *parent, size_t total, size_t inherited)
{
    size_t *labels = NULL;
    size_t i;
    size_t r;
    size_t hidden = inherited;
    cat89_status st;

    st = array(b, total, &labels);
    if (st != CAT89_OK)
    {
        return st;
    }
    for (i = 0; i < total; ++i)
    {
        labels[i] = ABSENT;
    }
    for (i = 0; i < m->a + m->b; ++i)
    {
        r = root(parent, m->boundary[i]);
        if (labels[r] == ABSENT)
        {
            labels[r] = m->used++;
        }
        m->boundary[i] = labels[r];
    }
    for (i = 0; i < total && st == CAT89_OK; ++i)
    {
        if (parent[i] == i && labels[i] == ABSENT)
        {
            st = cat89_extension_size_add(hidden, 1, &hidden);
        }
    }
    if (st == CAT89_OK)
    {
        m->isolated = hidden;
        /* Ensure the canonical apex cardinality is representable. */
        st = cat89_extension_size_add(hidden, m->used, &i);
    }
    drop(b, labels);
    return st;
}

static cat89_status compose(void *ctx, const cat89_mor *g, const cat89_mor *f,
                            cat89_mor **out)
{
    struct backend *b = ctx;
    const struct cospan *x = read_mor(f);
    const struct cospan *y = read_mor(g);
    struct cospan *m;
    size_t total;
    size_t hidden;
    size_t i;
    size_t *parent = NULL;
    cat89_status st;

    st = cat89_extension_size_add(x->used, y->used, &total);
    if (st == CAT89_OK)
    {
        st = cat89_extension_size_add(x->isolated, y->isolated, &hidden);
    }
    if (st != CAT89_OK)
    {
        return st;
    }
    st = new_mor(b, x->source, y->target, &m);
    if (st != CAT89_OK)
    {
        return st;
    }
    st = array(b, total, &parent);
    if (st == CAT89_OK)
    {
        for (i = 0; i < total; ++i)
        {
            parent[i] = i;
        }
        for (i = 0; i < x->b; ++i)
        {
            join(parent, x->boundary[x->a + i], x->used + y->boundary[i]);
        }
        for (i = 0; i < m->a; ++i)
        {
            m->boundary[i] = x->boundary[i];
        }
        for (i = 0; i < m->b; ++i)
        {
            m->boundary[m->a + i] = x->used + y->boundary[y->a + i];
        }
        st = normalize(b, m, parent, total, hidden);
    }
    drop(b, parent);
    if (st != CAT89_OK)
    {
        dispose(b, m);
        return st;
    }
    publish(b, m, out);
    return CAT89_OK;
}

static cat89_status obj_equal(void *ctx, const cat89_obj *a, const cat89_obj *b,
                              int *out)
{
    *out = same(ctx, a, b);
    return CAT89_OK;
}

static cat89_status mor_equal(void *ctx, const cat89_mor *f, const cat89_mor *g,
                              int *out)
{
    const struct cospan *a = read_mor(f);
    const struct cospan *b = read_mor(g);
    size_t i;

    *out = 0;
    if (!same(ctx, a->source, b->source) || !same(ctx, a->target, b->target) ||
        a->used != b->used || a->isolated != b->isolated)
    {
        return CAT89_OK;
    }
    for (i = 0; i < a->a + a->b; ++i)
    {
        if (a->boundary[i] != b->boundary[i])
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

cat89_status cat89_fincospan_category_new(cat89_category *base,
                                          const cat89_allocator *allocator,
                                          cat89_category **out, cat89_eq **eq)
{
    struct backend *b;
    cat89_category *c = NULL;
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
    b = cat89_extension_alloc(allocator, sizeof(*b));
    if (b == NULL)
    {
        cat89_category_release(base);
        return CAT89_NOMEM;
    }
    b->base = base;
    b->allocator = *allocator;
    b->live = NULL;
    st = cat89_extension_category_new(&ops, b, &token, allocator, &c);
    if (st != CAT89_OK)
    {
        destroy(b);
        return st;
    }
    if (eq != NULL)
    {
        st = cat89_eq_new(c, &equality, b, allocator, eq);
        if (st != CAT89_OK)
        {
            cat89_category_release(c);
            return st;
        }
    }
    *out = c;
    return CAT89_OK;
}

static cat89_status endpoints(struct backend *b, const cat89_mor *left,
                              const cat89_mor *right, const cat89_obj **a,
                              const cat89_obj **d, size_t *n)
{
    const cat89_obj *x;
    const cat89_obj *y;
    cat89_status st;

    st = cat89_cod(b->base, left, &x);
    if (st == CAT89_OK)
    {
        st = cat89_cod(b->base, right, &y);
    }
    if (st == CAT89_OK && !cat89_obj_same(b->base, x, y))
    {
        st = CAT89_DOMAIN;
    }
    if (st == CAT89_OK)
    {
        st = cat89_dom(b->base, left, a);
    }
    if (st == CAT89_OK)
    {
        st = cat89_dom(b->base, right, d);
    }
    if (st == CAT89_OK)
    {
        st = cat89_finset_cardinality(b->base, x, n);
    }
    return st;
}

static cat89_status canonicalize(struct backend *b, struct cospan *m,
                                 const cat89_mor *left, const cat89_mor *right,
                                 size_t n)
{
    /* Only boundary elements need storage, even if the apex is huge. */
    size_t i;
    size_t j;
    size_t value;
    size_t *seen = NULL;
    size_t total = m->a + m->b;
    cat89_status st;

    st = array(b, total, &seen);
    for (i = 0; i < total && st == CAT89_OK; ++i)
    {
        st = i < m->a ? cat89_finset_apply(b->base, left, i, &value)
                      : cat89_finset_apply(b->base, right, i - m->a, &value);
        if (st != CAT89_OK)
        {
            break;
        }
        for (j = 0; j < m->used && seen[j] != value; ++j)
        {
        }
        if (j == m->used)
        {
            seen[m->used++] = value;
        }
        m->boundary[i] = j;
    }
    if (st == CAT89_OK)
    {
        m->isolated = n - m->used;
    }
    drop(b, seen);
    return st;
}

cat89_status cat89_fincospan_mor_new(cat89_category *c, const cat89_mor *left,
                                     const cat89_mor *right, cat89_mor **out)
{
    struct backend *b = context(c);
    struct cospan *m;
    const cat89_obj *a;
    const cat89_obj *d;
    size_t n;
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
    st = endpoints(b, left, right, &a, &d, &n);
    if (st == CAT89_OK)
    {
        st = new_mor(b, a, d, &m);
    }
    if (st != CAT89_OK)
    {
        return st;
    }
    st = canonicalize(b, m, left, right, n);
    if (st != CAT89_OK)
    {
        dispose(b, m);
        return st;
    }
    publish(b, m, out);
    return CAT89_OK;
}

cat89_status cat89_fincospan_legs(cat89_category *c, const cat89_mor *mor,
                                  const cat89_obj **apex, cat89_mor **left,
                                  cat89_mor **right)
{
    struct backend *b = context(c);
    const struct cospan *m;
    const cat89_obj *x;
    cat89_mor *l = NULL;
    cat89_mor *r = NULL;
    cat89_status st;

    if (apex != NULL)
    {
        *apex = NULL;
    }
    if (left != NULL)
    {
        *left = NULL;
    }
    if (right != NULL)
    {
        *right = NULL;
    }
    if (apex == NULL || left == NULL || right == NULL || left == right ||
        b == NULL || !cat89_owns_mor(c, mor))
    {
        return CAT89_INVALID;
    }
    m = read_mor(mor);
    st = cat89_finset_obj(b->base, m->used + m->isolated, &x);
    if (st == CAT89_OK)
    {
        st = cat89_finset_mor(b->base, m->source, x, m->boundary, m->a, &l);
    }
    if (st == CAT89_OK)
    {
        st = cat89_finset_mor(b->base, m->target, x,
                              m->b == 0 ? NULL : m->boundary + m->a, m->b, &r);
    }
    if (st != CAT89_OK)
    {
        cat89_mor_release(b->base, l);
        cat89_mor_release(b->base, r);
        return st;
    }
    *apex = x;
    *left = l;
    *right = r;
    return CAT89_OK;
}
