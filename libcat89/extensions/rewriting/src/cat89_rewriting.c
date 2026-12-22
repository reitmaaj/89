#include "cat89.h"
#include "cat89/presentation.h"
#include <cat89/acset.h>
#include <cat89/extension.h>
#include <cat89/rewriting.h>
#include <stdlib.h>

#define ABSENT ((size_t)-1)

struct sort
{
    size_t k;
    size_t l;
    size_t r;
    size_t g;
    size_t d;
    size_t h;
    size_t *left_inverse;
    size_t *right_inverse;
    size_t *match_inverse;
    size_t *g_to_d;
    size_t *d_to_g;
    size_t *k_to_d;
    size_t *r_to_h;
};

struct rewrite
{
    cat89_category *category;
    const cat89_presentation *schema;
    const cat89_allocator *allocator;
    const cat89_obj *k;
    const cat89_obj *l;
    const cat89_obj *r;
    const cat89_obj *g;
    cat89_mor *left;
    cat89_mor *right;
    cat89_mor *match;
    size_t count;
    struct sort *sorts;
};

static void drop(const struct rewrite *w, void *p)
{
    if (p != NULL)
    {
        cat89_extension_free(w->allocator, p);
    }
}

static cat89_status array(const struct rewrite *w, size_t n, size_t **out)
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
    *out = cat89_extension_alloc(w->allocator, bytes);
    return *out == NULL ? CAT89_NOMEM : CAT89_OK;
}

void cat89_rewriting_result_clear(cat89_category *c, cat89_rewriting_result *r)
{
    static const cat89_rewriting_result empty = {0};

    if (r != NULL)
    {
        cat89_mor_release(c, r->interface_to_context);
        cat89_mor_release(c, r->context_to_host);
        cat89_mor_release(c, r->context_to_result);
        cat89_mor_release(c, r->replacement_to_result);
        *r = empty;
    }
}

static void free_sorts(struct rewrite *w)
{
    size_t i;
    struct sort *s;

    if (w->sorts == NULL)
    {
        return;
    }
    for (i = 0; i < w->count; ++i)
    {
        s = &w->sorts[i];
        drop(w, s->left_inverse);
        drop(w, s->right_inverse);
        drop(w, s->match_inverse);
        drop(w, s->g_to_d);
        drop(w, s->d_to_g);
        drop(w, s->k_to_d);
        drop(w, s->r_to_h);
    }
    drop(w, w->sorts);
}

static cat89_status endpoints(struct rewrite *w)
{
    const cat89_obj *k;
    const cat89_obj *l;
    cat89_status st;

    st = cat89_dom(w->category, w->left, &w->k);
    if (st == CAT89_OK)
    {
        st = cat89_cod(w->category, w->left, &w->l);
    }
    if (st == CAT89_OK)
    {
        st = cat89_dom(w->category, w->right, &k);
    }
    if (st == CAT89_OK)
    {
        st = cat89_cod(w->category, w->right, &w->r);
    }
    if (st == CAT89_OK)
    {
        st = cat89_dom(w->category, w->match, &l);
    }
    if (st == CAT89_OK)
    {
        st = cat89_cod(w->category, w->match, &w->g);
    }
    if (st == CAT89_OK && (!cat89_obj_same(w->category, w->k, k) ||
                           !cat89_obj_same(w->category, w->l, l)))
    {
        return CAT89_DOMAIN;
    }
    return st;
}

static cat89_status inverse(const struct rewrite *w, cat89_mor *mor,
                            size_t sort, size_t source, size_t target,
                            size_t **out)
{
    size_t i;
    size_t j;
    cat89_status st;

    st = array(w, target, out);
    if (st != CAT89_OK)
    {
        return st;
    }
    for (i = 0; i < target; ++i)
    {
        (*out)[i] = ABSENT;
    }
    for (i = 0; i < source; ++i)
    {
        st = cat89_acset_component(w->category, mor, sort, i, &j);
        if (st != CAT89_OK)
        {
            return st;
        }
        if (j >= target || (*out)[j] != ABSENT)
        {
            return CAT89_NOT_SUPPORTED;
        }
        (*out)[j] = i;
    }
    return CAT89_OK;
}

static cat89_status sizes(struct rewrite *w, size_t i, struct sort *s)
{
    cat89_status st;

    st = cat89_acset_size(w->category, w->k, i, &s->k);
    if (st == CAT89_OK)
    {
        st = cat89_acset_size(w->category, w->l, i, &s->l);
    }
    if (st == CAT89_OK)
    {
        st = cat89_acset_size(w->category, w->r, i, &s->r);
    }
    if (st == CAT89_OK)
    {
        st = cat89_acset_size(w->category, w->g, i, &s->g);
    }
    if (st == CAT89_OK)
    {
        st = inverse(w, w->left, i, s->k, s->l, &s->left_inverse);
    }
    if (st == CAT89_OK)
    {
        st = inverse(w, w->right, i, s->k, s->r, &s->right_inverse);
    }
    if (st == CAT89_OK)
    {
        st = inverse(w, w->match, i, s->l, s->g, &s->match_inverse);
    }
    return st;
}

static cat89_status context_maps(struct rewrite *w, size_t i, struct sort *s)
{
    size_t j;
    size_t l;
    size_t g;
    cat89_status st;

    st = array(w, s->g, &s->g_to_d);
    if (st == CAT89_OK)
    {
        st = array(w, s->g, &s->d_to_g);
    }
    if (st == CAT89_OK)
    {
        st = array(w, s->k, &s->k_to_d);
    }
    if (st != CAT89_OK)
    {
        return st;
    }
    for (j = 0; j < s->g; ++j)
    {
        l = s->match_inverse[j];
        if (l != ABSENT && s->left_inverse[l] == ABSENT)
        {
            s->g_to_d[j] = ABSENT;
        }
        else
        {
            s->g_to_d[j] = s->d;
            s->d_to_g[s->d++] = j;
        }
    }
    for (j = 0; j < s->k; ++j)
    {
        st = cat89_acset_component(w->category, w->left, i, j, &l);
        if (st == CAT89_OK)
        {
            st = cat89_acset_component(w->category, w->match, i, l, &g);
        }
        if (st != CAT89_OK)
        {
            return st;
        }
        s->k_to_d[j] = s->g_to_d[g];
    }
    return CAT89_OK;
}

static cat89_status result_maps(struct rewrite *w, struct sort *s)
{
    size_t j;
    size_t k;
    cat89_status st;

    st = array(w, s->r, &s->r_to_h);
    if (st != CAT89_OK)
    {
        return st;
    }
    s->h = s->d;
    for (j = 0; j < s->r; ++j)
    {
        k = s->right_inverse[j];
        if (k == ABSENT)
        {
            s->r_to_h[j] = s->h;
            st = cat89_extension_size_add(s->h, 1, &s->h);
            if (st != CAT89_OK)
            {
                return st;
            }
        }
        else
        {
            s->r_to_h[j] = s->k_to_d[k];
        }
    }
    return CAT89_OK;
}

static cat89_status prepare(struct rewrite *w)
{
    static const struct sort empty = {0};
    size_t i;
    size_t bytes;
    cat89_status st;

    st = endpoints(w);
    if (st != CAT89_OK)
    {
        return st;
    }
    w->count = cat89_presentation_object_count(w->schema);
    st = cat89_extension_size_mul(w->count, sizeof(struct sort), &bytes);
    if (st != CAT89_OK)
    {
        return st;
    }
    if (bytes != 0)
    {
        w->sorts = cat89_extension_alloc(w->allocator, bytes);
        if (w->sorts == NULL)
        {
            return CAT89_NOMEM;
        }
    }
    for (i = 0; i < w->count; ++i)
    {
        w->sorts[i] = empty;
    }
    for (i = 0; i < w->count && st == CAT89_OK; ++i)
    {
        st = sizes(w, i, &w->sorts[i]);
        if (st == CAT89_OK)
        {
            st = context_maps(w, i, &w->sorts[i]);
        }
        if (st == CAT89_OK)
        {
            st = result_maps(w, &w->sorts[i]);
        }
    }
    return st;
}

static cat89_status column(struct rewrite *w, size_t edge,
                           const cat89_presentation_edge *e, int result,
                           cat89_extension_vec *cols)
{
    const struct sort *a = &w->sorts[e->source];
    const struct sort *b = &w->sorts[e->target];
    size_t i;
    size_t j;
    size_t value;
    cat89_status st;

    /* Context must be a subfunctor of G: dangling arrows are rejected. */
    for (i = 0; i < a->d; ++i)
    {
        st = cat89_acset_apply(w->category, w->g, edge, a->d_to_g[i], &j);
        if (st != CAT89_OK)
        {
            return st;
        }
        value = b->g_to_d[j];
        if (value == ABSENT)
        {
            return CAT89_NOT_FOUND;
        }
        st = cat89_extension_vec_push(cols, w->allocator, &value);
        if (st != CAT89_OK)
        {
            return st;
        }
    }
    if (result)
    {
        for (i = 0; i < a->r; ++i)
        {
            if (a->right_inverse[i] != ABSENT)
            {
                continue;
            }
            st = cat89_acset_apply(w->category, w->r, edge, i, &j);
            if (st != CAT89_OK)
            {
                return st;
            }
            value = b->r_to_h[j];
            st = cat89_extension_vec_push(cols, w->allocator, &value);
            if (st != CAT89_OK)
            {
                return st;
            }
        }
    }
    return CAT89_OK;
}

static cat89_status instance(struct rewrite *w, int result,
                             const cat89_obj **out)
{
    size_t *sizes = NULL;
    size_t i;
    size_t edges = cat89_presentation_edge_count(w->schema);
    cat89_presentation_edge e;
    cat89_extension_vec cols;
    cat89_status st;

    cat89_extension_vec_init(&cols, sizeof(size_t));
    st = array(w, w->count, &sizes);
    for (i = 0; st == CAT89_OK && i < w->count; ++i)
    {
        sizes[i] = result ? w->sorts[i].h : w->sorts[i].d;
    }
    for (i = 0; st == CAT89_OK && i < edges; ++i)
    {
        st = cat89_presentation_edge_at(w->schema, i, &e);
        if (st == CAT89_OK)
        {
            st = column(w, i, &e, result, &cols);
        }
    }
    if (st == CAT89_OK)
    {
        st = cat89_acset_obj(w->category, sizes, w->count, cols.data, cols.len,
                             out);
    }
    cat89_extension_vec_free(&cols, w->allocator);
    drop(w, sizes);
    return st;
}

enum mapping
{
    K_TO_D,
    D_TO_G,
    D_TO_H,
    R_TO_H
};

static cat89_status append_map(struct rewrite *w, const struct sort *s,
                               enum mapping which, cat89_extension_vec *map)
{
    const size_t *values;
    size_t count;
    size_t i;
    size_t value;
    cat89_status st;

    switch (which)
    {
    case K_TO_D:
        values = s->k_to_d;
        count = s->k;
        break;
    case D_TO_G:
        values = s->d_to_g;
        count = s->d;
        break;
    case D_TO_H:
        values = NULL;
        count = s->d;
        break;
    default:
        values = s->r_to_h;
        count = s->r;
        break;
    }
    for (i = 0; i < count; ++i)
    {
        value = values == NULL ? i : values[i];
        st = cat89_extension_vec_push(map, w->allocator, &value);
        if (st != CAT89_OK)
        {
            return st;
        }
    }
    return CAT89_OK;
}

static cat89_status arrow(struct rewrite *w, enum mapping which,
                          const cat89_obj *source, const cat89_obj *target,
                          cat89_mor **out)
{
    cat89_extension_vec map;
    size_t i;
    cat89_status st = CAT89_OK;

    cat89_extension_vec_init(&map, sizeof(size_t));
    for (i = 0; st == CAT89_OK && i < w->count; ++i)
    {
        st = append_map(w, &w->sorts[i], which, &map);
    }
    if (st == CAT89_OK)
    {
        st = cat89_acset_mor(w->category, source, target, map.data, map.len,
                             out);
    }
    cat89_extension_vec_free(&map, w->allocator);
    return st;
}

static cat89_status build(struct rewrite *w, cat89_rewriting_result *r)
{
    cat89_status st;

    st = instance(w, 0, &r->context);
    if (st == CAT89_OK)
    {
        st = instance(w, 1, &r->result);
    }
    if (st == CAT89_OK)
    {
        st = arrow(w, K_TO_D, w->k, r->context, &r->interface_to_context);
    }
    if (st == CAT89_OK)
    {
        st = arrow(w, D_TO_G, r->context, w->g, &r->context_to_host);
    }
    if (st == CAT89_OK)
    {
        st = arrow(w, D_TO_H, r->context, r->result, &r->context_to_result);
    }
    if (st == CAT89_OK)
    {
        st = arrow(w, R_TO_H, w->r, r->result, &r->replacement_to_result);
    }
    return st;
}

cat89_status cat89_rewriting_dpo(cat89_category *category, cat89_mor *left,
                                 cat89_mor *right, cat89_mor *match,
                                 const cat89_allocator *allocator,
                                 cat89_rewriting_result *out)
{
    struct rewrite w = {0};
    static const cat89_rewriting_result empty = {0};
    cat89_rewriting_result r = {0};
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = empty;
    w.category = category;
    w.schema = cat89_acset_schema(category);
    w.allocator = allocator;
    w.left = left;
    w.right = right;
    w.match = match;
    if (w.schema == NULL)
    {
        return CAT89_INVALID;
    }
    st = prepare(&w);
    if (st == CAT89_OK)
    {
        st = build(&w, &r);
    }
    free_sorts(&w);
    if (st != CAT89_OK)
    {
        cat89_rewriting_result_clear(category, &r);
        return st;
    }
    *out = r;
    return CAT89_OK;
}

static cat89_status check_dangling(const struct rewrite *w)
{
    size_t i;
    size_t j;
    size_t target;
    cat89_presentation_edge e;
    const struct sort *a;
    const struct sort *b;
    cat89_status s;
    for (i = 0; i < cat89_presentation_edge_count(w->schema); ++i)
    {
        s = cat89_presentation_edge_at(w->schema, i, &e);
        if (s != CAT89_OK)
        {
            return s;
        }
        a = &w->sorts[e.source];
        b = &w->sorts[e.target];
        for (j = 0; j < a->d; ++j)
        {
            s = cat89_acset_apply(w->category, w->g, i, a->d_to_g[j], &target);
            if (s != CAT89_OK)
            {
                return s;
            }
            if (b->g_to_d[target] == ABSENT)
            {
                return CAT89_NOT_FOUND;
            }
        }
    }
    return CAT89_OK;
}

static cat89_status
candidate_prepare(struct rewrite *w, cat89_category *c,
                  const cat89_rewriting_candidate *candidate,
                  const cat89_allocator *a)
{
    cat89_status s;
    if (!candidate || (a && (!a->alloc || !a->realloc || !a->free)))
    {
        return CAT89_INVALID;
    }
    w->category = c;
    w->schema = cat89_acset_schema(c);
    w->allocator = a;
    w->left = candidate->left;
    w->right = candidate->right;
    w->match = candidate->match;
    if (!w->schema)
    {
        return CAT89_INVALID;
    }
    s = prepare(w);
    return s == CAT89_OK ? check_dangling(w) : s;
}

cat89_status cat89_rewriting_check(cat89_category *c,
                                   const cat89_rewriting_candidate *candidate,
                                   const cat89_allocator *a)
{
    struct rewrite w = {0};
    cat89_status s = candidate_prepare(&w, c, candidate, a);
    free_sorts(&w);
    return s;
}

static int independent(const struct rewrite *a, const struct rewrite *b)
{
    size_t i;
    size_t j;
    const struct sort *x;
    const struct sort *y;
    for (i = 0; i < a->count; ++i)
    {
        x = &a->sorts[i];
        y = &b->sorts[i];
        for (j = 0; j < x->g; ++j)
        {
            if ((x->g_to_d[j] == ABSENT && y->match_inverse[j] != ABSENT) ||
                (y->g_to_d[j] == ABSENT && x->match_inverse[j] != ABSENT))
            {
                return 0;
            }
        }
    }
    return 1;
}

cat89_status
cat89_rewriting_parallel_independent(cat89_category *c,
                                     const cat89_rewriting_candidate *a,
                                     const cat89_rewriting_candidate *b,
                                     const cat89_allocator *allocator, int *out)
{
    struct rewrite x = {0};
    struct rewrite y = {0};
    cat89_status s;
    if (!out)
    {
        return CAT89_INVALID;
    }
    *out = 0;
    s = candidate_prepare(&x, c, a, allocator);
    if (s == CAT89_OK)
    {
        s = candidate_prepare(&y, c, b, allocator);
    }
    if (s == CAT89_OK)
    {
        if (!cat89_obj_same(c, x.g, y.g))
        {
            s = CAT89_DOMAIN;
        }
        else
        {
            *out = independent(&x, &y);
        }
    }
    free_sorts(&x);
    free_sorts(&y);
    return s;
}

/* An inverted index of match uses, sorted by (sort, element) and with
 * deletions first. A per-candidate adjacency chain permits scanning only
 * intersecting footprints. Each pair is emitted once using a stamp array. */
struct footprint
{
    size_t sort;
    size_t element;
    size_t candidate;
    int deletes;
    size_t first;
    size_t limit;
    size_t next;
};

static cat89_status footprint_add(const struct rewrite *w, size_t candidate,
                                  cat89_extension_vec *uses)
{
    size_t i;
    size_t j;
    size_t element;
    struct footprint u = {0};
    cat89_status s;
    u.candidate = candidate;
    for (i = 0; i < w->count; ++i)
    {
        u.sort = i;
        for (j = 0; j < w->sorts[i].l; ++j)
        {
            s = cat89_acset_component(w->category, w->match, i, j, &element);
            if (s != CAT89_OK)
            {
                return s;
            }
            u.element = element;
            u.deletes = w->sorts[i].left_inverse[j] == ABSENT;
            s = cat89_extension_vec_push(uses, w->allocator, &u);
            if (s != CAT89_OK)
            {
                return s;
            }
        }
    }
    return CAT89_OK;
}

static cat89_status collect_footprints(cat89_category *c, const cat89_obj *host,
                                       size_t n,
                                       const cat89_rewriting_candidate *cand,
                                       const cat89_allocator *a,
                                       cat89_extension_vec *uses)
{
    size_t i;
    cat89_status s;
    for (i = 0; i < n; ++i)
    {
        struct rewrite w = {0};
        s = candidate_prepare(&w, c, &cand[i], a);
        if (s == CAT89_OK && host && !cat89_obj_same(c, host, w.g))
        {
            s = CAT89_DOMAIN;
        }
        if (s == CAT89_OK)
        {
            host = w.g;
            s = footprint_add(&w, i, uses);
        }
        free_sorts(&w);
        if (s != CAT89_OK)
        {
            return s;
        }
    }
    return CAT89_OK;
}

static int footprint_compare(const void *va, const void *vb)
{
    const struct footprint *a = va;
    const struct footprint *b = vb;
    if (a->sort != b->sort)
    {
        return a->sort < b->sort ? -1 : 1;
    }
    if (a->element != b->element)
    {
        return a->element < b->element ? -1 : 1;
    }
    if (a->deletes != b->deletes)
    {
        return a->deletes ? -1 : 1;
    }
    if (a->candidate != b->candidate)
    {
        return a->candidate < b->candidate ? -1 : 1;
    }
    return 0;
}

static void index_footprints(struct footprint *u, size_t n, size_t *head)
{
    size_t first = 0;
    size_t end;
    size_t deleted;
    size_t i;
    while (first < n)
    {
        end = first + 1;
        while (end < n && u[end].sort == u[first].sort &&
               u[end].element == u[first].element)
        {
            ++end;
        }
        deleted = first;
        while (deleted < end && u[deleted].deletes)
        {
            ++deleted;
        }
        /* Pure read groups never produce conflicts. */
        if (deleted != first)
        {
            for (i = first; i < end; ++i)
            {
                u[i].first = first;
                u[i].limit = u[i].deletes ? end : deleted;
                u[i].next = head[u[i].candidate];
                head[u[i].candidate] = i;
            }
        }
        first = end;
    }
}

static cat89_status emit_conflicts(const struct footprint *u, size_t n,
                                   const size_t *head, size_t *seen,
                                   cat89_rewriting_conflict_visit visit,
                                   void *ctx)
{
    size_t i;
    size_t k;
    size_t p;
    size_t j;
    cat89_status s;
    for (i = 0; i < n; ++i)
    {
        for (k = head[i]; k != ABSENT; k = u[k].next)
        {
            for (p = u[k].first; p < u[k].limit; ++p)
            {
                j = u[p].candidate;
                if (j > i && seen[j] != i)
                {
                    seen[j] = i;
                    s = visit(ctx, i, j);
                    if (s != CAT89_OK)
                    {
                        return s;
                    }
                }
            }
        }
    }
    return CAT89_OK;
}

static cat89_status visit_index(cat89_extension_vec *uses, size_t n,
                                cat89_rewriting_conflict_visit visit, void *ctx,
                                const cat89_allocator *a)
{
    struct footprint *u = uses->data;
    size_t *head = NULL;
    size_t *seen = NULL;
    size_t i;
    size_t bytes;
    cat89_status s;
    if (uses->len < 2)
    {
        return CAT89_OK;
    }
    s = cat89_extension_size_mul(n, sizeof(size_t), &bytes);
    if (s != CAT89_OK)
    {
        return s;
    }
    head = cat89_extension_alloc(a, bytes);
    seen = cat89_extension_alloc(a, bytes);
    if (!head || !seen)
    {
        s = CAT89_NOMEM;
    }
    else
    {
        for (i = 0; i < n; ++i)
        {
            head[i] = ABSENT;
            seen[i] = ABSENT;
        }
        qsort(u, uses->len, sizeof(*u), footprint_compare);
        index_footprints(u, uses->len, head);
        s = emit_conflicts(u, n, head, seen, visit, ctx);
    }
    cat89_extension_free(a, head);
    cat89_extension_free(a, seen);
    return s;
}

cat89_status
cat89_rewriting_conflicts(cat89_category *c, const cat89_obj *host,
                          size_t count,
                          const cat89_rewriting_candidate *candidates,
                          cat89_rewriting_conflict_visit visit, void *ctx,
                          const cat89_allocator *allocator)
{
    cat89_extension_vec uses;
    cat89_status s;
    if (!cat89_acset_schema(c) || (host && !cat89_owns_obj(c, host)) ||
        (count && !candidates) || !visit ||
        (allocator &&
         (!allocator->alloc || !allocator->realloc || !allocator->free)))
    {
        return CAT89_INVALID;
    }
    cat89_extension_vec_init(&uses, sizeof(struct footprint));
    s = collect_footprints(c, host, count, candidates, allocator, &uses);
    if (s == CAT89_OK)
    {
        s = visit_index(&uses, count, visit, ctx, allocator);
    }
    cat89_extension_vec_free(&uses, allocator);
    return s;
}
