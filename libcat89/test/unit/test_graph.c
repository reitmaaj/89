#include "cat89.h"
#include <cat89/acset.h>
#include <cat89/finset.h>
#include <cat89/graph.h>
#include <cat89/presentation.h>
#ifdef CAT89_TEST_BOOST
#include <cat89/graph_boost.h>
#endif
#include <assert.h>
#include <float.h> /* IWYU pragma: keep -- DBL_MAX is used below. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct arcs
{
    size_t count;
    cat89_graph_arc value[32];
} arcs;

static cat89_status collect(void *ctx, const cat89_graph_arc *arc)
{
    arcs *a = ctx;
    assert(a->count < sizeof(a->value) / sizeof(a->value[0]));
    a->value[a->count++] = *arc;
    return CAT89_OK;
}

static arcs successors(const cat89_graph_view *v, size_t source)
{
    arcs a;
    a.count = 0;
    assert(v->successors(v->ctx, source, collect, &a) == CAT89_OK);
    return a;
}

static cat89_status goal_at(void *ctx, size_t vertex, int *out)
{
    *out = vertex == *(const size_t *)ctx;
    return CAT89_OK;
}

static cat89_status transform(void *ctx, size_t source,
                              const cat89_graph_arc *arc, int *keep,
                              double *cost)
{
    (void)source;
    *keep = arc->edge != *(const size_t *)ctx;
    *cost = arc->cost * 2.0;
    return CAT89_OK;
}

static void test_csr(void)
{
    const cat89_graph_edge_spec spec[] = {
        {2, 0, 3.0}, {0, 1, 8.0}, {0, 1, 2.0}, {1, 1, 0.0}};
    cat89_graph *g, *reverse;
    cat89_graph_view view, rv, fv;
    cat89_graph_transform filter;
    arcs a;
    size_t forbidden;
    cat89_graph_edge_spec invalid;

    assert(cat89_graph_new(4, 4, spec, NULL, &g) == CAT89_OK);
    assert(cat89_graph_view_get(g, &view) == CAT89_OK);
    assert(view.finite && view.vertices == 4);
    a = successors(&view, 0);
    assert(a.count == 2);
    assert(a.value[0].edge == 1 && a.value[0].target == 1);
    assert(a.value[1].edge == 2 && a.value[1].cost == 2.0);
    a = successors(&view, 1);
    assert(a.count == 1 && a.value[0].target == 1);
    a = successors(&view, 3);
    assert(a.count == 0);

    forbidden = 1;
    filter.base = view;
    filter.ctx = &forbidden;
    filter.apply = transform;
    assert(cat89_graph_transform_view(&filter, &fv) == CAT89_OK);
    a = successors(&fv, 0);
    assert(a.count == 1 && a.value[0].edge == 2);
    assert(a.value[0].cost == 4.0);
    assert(cat89_graph_reverse(&fv, NULL, &reverse) == CAT89_OK);
    assert(cat89_graph_view_get(reverse, &rv) == CAT89_OK);
    a = successors(&rv, 1);
    assert(a.count == 2);
    assert(a.value[0].edge == 2 && a.value[0].target == 0);
    assert(a.value[1].edge == 3 && a.value[1].target == 1);
    cat89_graph_release(reverse);
    cat89_graph_release(g);

    assert(cat89_graph_new(0, 0, NULL, NULL, &g) == CAT89_OK);
    assert(cat89_graph_view_get(g, &view) == CAT89_OK);
    assert(view.finite && view.vertices == 0);
    cat89_graph_release(g);

    invalid.source = 4;
    invalid.target = 0;
    invalid.cost = 1.0;
    assert(cat89_graph_new(4, 1, &invalid, NULL, &g) == CAT89_DOMAIN);
    assert(g == NULL);
    assert(cat89_graph_new(4, 1, NULL, NULL, &g) == CAT89_INVALID);
    assert(g == NULL);
    assert(cat89_graph_new((size_t)-1, 0, NULL, NULL, &g) == CAT89_NOMEM);
    assert(g == NULL);
}

static void test_span(void)
{
    const size_t source[] = {0, 0, 1, 2};
    const size_t target[] = {1, 1, 2, 2};
    const double cost[] = {9.0, 2.0, 3.0, 0.0};
    cat89_category *c;
    cat89_eq *eq;
    const cat89_obj *v, *e;
    cat89_mor *s, *t;
    cat89_graph *g;
    cat89_graph_view view;
    arcs a;

    assert(cat89_finset_category_new(NULL, &c, &eq) == CAT89_OK);
    assert(cat89_finset_obj(c, 3, &v) == CAT89_OK);
    assert(cat89_finset_obj(c, 4, &e) == CAT89_OK);
    assert(cat89_finset_mor(c, e, v, source, 4, &s) == CAT89_OK);
    assert(cat89_finset_mor(c, e, v, target, 4, &t) == CAT89_OK);
    assert(cat89_graph_from_span(c, s, t, cost, 3, NULL, &g) == CAT89_INVALID);
    assert(g == NULL);
    assert(cat89_graph_from_span(c, s, t, cost, 4, NULL, &g) == CAT89_OK);
    cat89_mor_release(c, s);
    cat89_mor_release(c, t);
    cat89_eq_release(eq);
    cat89_category_release(c);
    assert(cat89_graph_view_get(g, &view) == CAT89_OK);
    a = successors(&view, 0);
    assert(a.count == 2 && a.value[0].cost == 9.0);
    assert(a.value[1].edge == 1 && a.value[1].cost == 2.0);
    a = successors(&view, 2);
    assert(a.count == 1 && a.value[0].target == 2);
    cat89_graph_release(g);
}

static void test_acset(void)
{
    const cat89_presentation_edge incidence[] = {{1, 0}, {1, 0}};
    const size_t sizes[] = {3, 4};
    const size_t columns[] = {0, 0, 1, 2, 1, 1, 2, 2};
    const double costs[] = {8.0, 2.0, 3.0, 0.0};
    cat89_presentation *schema;
    cat89_category *c;
    cat89_eq *eq;
    const cat89_obj *instance;
    cat89_graph *g;
    cat89_graph_view view;
    arcs a;

    assert(cat89_presentation_new(2, 2, incidence, 0, NULL, NULL, &schema) ==
           CAT89_OK);
    assert(cat89_acset_category_new(schema, NULL, NULL, 2, NULL, &c, &eq) ==
           CAT89_OK);
    assert(cat89_acset_obj(c, sizes, 2, columns, 8, &instance) == CAT89_OK);
    assert(cat89_graph_from_acset(c, instance, 0, 1, costs, 4, NULL, &g) ==
           CAT89_OK);
    cat89_eq_release(eq);
    cat89_category_release(c);
    cat89_presentation_release(schema);
    assert(cat89_graph_view_get(g, &view) == CAT89_OK);
    a = successors(&view, 0);
    assert(a.count == 2 && a.value[1].edge == 1);
    assert(a.value[1].target == 1 && a.value[1].cost == 2.0);
    a = successors(&view, 1);
    assert(a.count == 1 && a.value[0].target == 2);
    cat89_graph_release(g);
}

typedef struct alloc_state
{
    size_t calls;
    size_t fail_at;
    size_t live;
} alloc_state;

static void *fault_alloc(void *ctx, size_t bytes)
{
    alloc_state *a = ctx;
    void *p;
    if (++a->calls == a->fail_at)
        return NULL;
    p = malloc(bytes);
    if (p != NULL)
        ++a->live;
    return p;
}

static void *fault_realloc(void *ctx, void *ptr, size_t bytes)
{
    alloc_state *a = ctx;
    if (ptr == NULL)
        return fault_alloc(ctx, bytes);
    if (++a->calls == a->fail_at)
        return NULL;
    return realloc(ptr, bytes);
}

static void fault_free(void *ctx, void *ptr)
{
    alloc_state *a = ctx;
    if (ptr != NULL)
    {
        assert(a->live != 0);
        --a->live;
        free(ptr);
    }
}

static void test_allocation(void)
{
    const cat89_graph_edge_spec spec[] = {{0, 1, 1.0}, {1, 0, 1.0}};
    cat89_allocator allocator;
    alloc_state a;
    size_t i;
    cat89_graph *g;
    cat89_graph_result *r;
    cat89_graph_analysis_result *analysis;
    cat89_status status;

    allocator.ctx = &a;
    allocator.alloc = fault_alloc;
    allocator.realloc = fault_realloc;
    allocator.free = fault_free;
    for (i = 1; i < 10; ++i)
    {
        a.calls = a.live = 0;
        a.fail_at = i;
        status = cat89_graph_new(2, 2, spec, &allocator, &g);
        assert(status == CAT89_NOMEM || status == CAT89_OK);
        if (status == CAT89_OK)
            cat89_graph_release(g);
        else
            assert(g == NULL);
        assert(a.live == 0);
        a.calls = 0;
        status = cat89_graph_result_new(3, 2, &allocator, &r);
        assert(status == CAT89_NOMEM || status == CAT89_OK);
        if (status == CAT89_OK)
            cat89_graph_result_release(r);
        else
            assert(r == NULL);
        assert(a.live == 0);
        a.calls = 0;
        status = cat89_graph_analysis_result_new(3, &allocator, &analysis);
        assert(status == CAT89_NOMEM || status == CAT89_OK);
        if (status == CAT89_OK)
            cat89_graph_analysis_result_release(analysis);
        else
            assert(analysis == NULL);
        assert(a.live == 0);
    }
}

/* A deliberately independent provider to exercise the portable contract. */
static cat89_status fake_search(void *ctx, const cat89_graph_view *view,
                                const cat89_graph_query *q,
                                const cat89_graph_options *options,
                                const cat89_allocator *allocator,
                                cat89_graph_result **out)
{
    cat89_graph_result *r;
    cat89_status status;
    int bad;
    (void)view;
    (void)options;
    bad = *(const int *)ctx;
    status = cat89_graph_result_new(0, 2, allocator, &r);
    if (status != CAT89_OK)
        return status;
    r->outcome = CAT89_GRAPH_OPTIMAL;
    r->start = q->sources[0];
    r->goal = 2;
    r->cost = 2.0;
    r->path[0].source = 0;
    r->path[0].arc.edge = 0;
    r->path[0].arc.target = 1;
    r->path[0].arc.cost = 1.0;
    r->path[1].source = bad == 1 ? 2 : 1;
    r->path[1].arc.edge = bad == 2 ? 3 : 1;
    r->path[1].arc.target = 2;
    r->path[1].arc.cost = 1.0;
    *out = r;
    return CAT89_OK;
}

typedef struct path_context
{
    cat89_category *category;
    const cat89_presentation_edge *edges;
} path_context;

static cat89_status object_at(void *ctx, size_t index, const cat89_obj **out)
{
    path_context *p = ctx;
    return cat89_presentation_obj(p->category, index, out);
}

static cat89_status morphism_at(void *ctx, size_t index, cat89_mor **out)
{
    path_context *p = ctx;
    cat89_presentation_path path;
    if (index >= 2)
        return CAT89_DOMAIN;
    path.source = p->edges[index].source;
    path.length = 1;
    path.edges = &index;
    return cat89_presentation_mor(p->category, &path, out);
}

static void test_query_contract(void)
{
    const cat89_graph_edge_spec spec[] = {{0, 1, 1.0}, {1, 2, 1.0}};
    const cat89_presentation_edge edges[] = {{0, 1}, {1, 2}};
    cat89_graph *g;
    cat89_graph_view view;
    cat89_graph_result *r;
    cat89_graph_query q;
    cat89_presentation *presentation;
    cat89_category *category;
    cat89_presentation_path path;
    path_context ctx;
    cat89_mor *m;
    size_t root, goal;
    int bad, valid;

    assert(cat89_graph_new(3, 2, spec, NULL, &g) == CAT89_OK);
    assert(cat89_graph_view_get(g, &view) == CAT89_OK);
    root = 0;
    goal = 2;
    memset(&q, 0, sizeof(q));
    q.algorithm = CAT89_GRAPH_DIJKSTRA;
    q.sources = &root;
    q.source_count = 1;
    q.goal = goal_at;
    q.ctx = &goal;
    bad = 1;
    assert(cat89_graph_search(&view, &q, NULL, fake_search, &bad, NULL, &r) ==
           CAT89_CALLBACK);
    assert(r == NULL);
    bad = 2;
    assert(cat89_graph_search(&view, &q, NULL, fake_search, &bad, NULL, &r) ==
           CAT89_OK);
    assert(cat89_graph_path_validate(&view, &q, r, &valid) == CAT89_OK);
    assert(!valid);
    cat89_graph_result_release(r);
    bad = 0;
    assert(cat89_graph_search(&view, &q, NULL, fake_search, &bad, NULL, &r) ==
           CAT89_OK);
    assert(cat89_graph_path_validate(&view, &q, r, &valid) == CAT89_OK);
    assert(valid);

    assert(cat89_presentation_new(3, 2, edges, 0, NULL, NULL, &presentation) ==
           CAT89_OK);
    assert(cat89_presentation_category_new(presentation, NULL, &category) ==
           CAT89_OK);
    ctx.category = category;
    ctx.edges = edges;
    assert(cat89_graph_path_morphism(category, r, object_at, morphism_at, &ctx,
                                     &m) == CAT89_OK);
    assert(cat89_presentation_mor_path(category, m, &path) == CAT89_OK);
    assert(path.source == 0 && path.length == 2);
    assert(path.edges[0] == 0 && path.edges[1] == 1);
    cat89_mor_release(category, m);
    cat89_category_release(category);
    cat89_presentation_release(presentation);
    cat89_graph_result_release(r);
    cat89_graph_release(g);
}

#ifdef CAT89_TEST_BOOST
static cat89_graph_result *search(const cat89_graph_view *view,
                                  cat89_graph_query *query,
                                  const cat89_graph_options *options)
{
    cat89_graph_result *r;
    assert(cat89_graph_search(view, query, options, cat89_graph_boost_search,
                              NULL, NULL, &r) == CAT89_OK);
    assert(r != NULL);
    return r;
}

static cat89_graph_analysis_result *analyze(const cat89_graph_view *view,
                                            cat89_graph_analysis kind,
                                            const cat89_graph_options *options)
{
    cat89_graph_analysis_result *r;
    assert(cat89_graph_analyze(view, kind, options, cat89_graph_boost_analyze,
                               NULL, NULL, &r) == CAT89_OK);
    assert(r != NULL);
    return r;
}

static double distance(const cat89_graph_result *r, size_t vertex)
{
    size_t i;
    for (i = 0; i < r->record_count; ++i)
        if (r->records[i].vertex == vertex)
            return r->records[i].distance;
    return DBL_MAX;
}

static void init_query(cat89_graph_query *q, cat89_graph_algorithm kind,
                       const size_t *roots, size_t count)
{
    memset(q, 0, sizeof(*q));
    q->algorithm = kind;
    q->sources = roots;
    q->source_count = count;
}

static void oracle(double dist[3][3])
{
    size_t i, j, k;
    for (k = 0; k < 3; ++k)
        for (i = 0; i < 3; ++i)
            for (j = 0; j < 3; ++j)
                if (dist[i][k] != DBL_MAX && dist[k][j] != DBL_MAX &&
                    dist[i][k] + dist[k][j] < dist[i][j])
                    dist[i][j] = dist[i][k] + dist[k][j];
}

static void check_order(const cat89_graph_edge_spec *edges, size_t count,
                        const cat89_graph_analysis_result *r)
{
    size_t i, pos[3];
    assert(r->count == 3);
    for (i = 0; i < 3; ++i)
        pos[i] = 3;
    for (i = 0; i < 3; ++i)
    {
        assert(r->values[i] < 3 && pos[r->values[i]] == 3);
        pos[r->values[i]] = i;
    }
    for (i = 0; i < count; ++i)
        assert(pos[edges[i].source] < pos[edges[i].target]);
}

/* Exhaustive enumeration, including loops, zero costs, isolates, cycles,
 * and all directed adjacency patterns on three labelled vertices. */
static void test_all_small_graphs(void)
{
    unsigned mask, bit;
    size_t i, j, k, n;
    double weighted[3][3], hops[3][3], weak[3][3], expected;
    cat89_graph_edge_spec edges[9];
    cat89_graph *g;
    cat89_graph_view view;
    cat89_graph_query q;
    cat89_graph_result *r;
    cat89_graph_analysis_result *scc, *components, *order;
    size_t roots[2];
    int cyclic, valid;

    roots[0] = 0;
    roots[1] = 2;
    for (mask = 0; mask < 512U; ++mask)
    {
        n = 0;
        cyclic = 0;
        for (i = 0; i < 3; ++i)
            for (j = 0; j < 3; ++j)
            {
                weighted[i][j] = i == j ? 0.0 : DBL_MAX;
                hops[i][j] = weighted[i][j];
                weak[i][j] = weighted[i][j];
            }
        for (i = 0; i < 3; ++i)
            for (j = 0; j < 3; ++j)
            {
                bit = (unsigned)(i * 3 + j);
                if ((mask & (1U << bit)) != 0U)
                {
                    edges[n].source = i;
                    edges[n].target = j;
                    edges[n].cost = (double)((i * 7 + j * 3) % 5);
                    if (i != j)
                    {
                        weighted[i][j] = edges[n].cost;
                        hops[i][j] = 1.0;
                        weak[i][j] = weak[j][i] = 1.0;
                    }
                    else
                        cyclic = 1;
                    ++n;
                }
            }
        oracle(weighted);
        oracle(hops);
        oracle(weak);
        assert(cat89_graph_new(3, n, edges, NULL, &g) == CAT89_OK);
        assert(cat89_graph_view_get(g, &view) == CAT89_OK);
        scc = analyze(&view, CAT89_GRAPH_SCC, NULL);
        components = analyze(&view, CAT89_GRAPH_COMPONENTS, NULL);
        order = analyze(&view, CAT89_GRAPH_TOPOLOGICAL, NULL);
        assert(scc->outcome == CAT89_GRAPH_COMPLETE && scc->count == 3);
        assert(components->count == 3 && components->components >= 1);
        for (i = 0; i < 3; ++i)
            for (j = 0; j < 3; ++j)
            {
                assert((scc->values[i] == scc->values[j]) ==
                       (hops[i][j] != DBL_MAX && hops[j][i] != DBL_MAX));
                assert((components->values[i] == components->values[j]) ==
                       (weak[i][j] != DBL_MAX));
                if (i != j && hops[i][j] != DBL_MAX && hops[j][i] != DBL_MAX)
                    cyclic = 1;
            }
        assert(order->cyclic == cyclic);
        if (!cyclic)
            check_order(edges, n, order);
        else
            assert(order->count == 0);
        cat89_graph_analysis_result_release(order);
        cat89_graph_analysis_result_release(components);
        cat89_graph_analysis_result_release(scc);

        for (i = 0; i < 3; ++i)
        {
            init_query(&q, CAT89_GRAPH_DIJKSTRA, &i, 1);
            r = search(&view, &q, NULL);
            assert(r->outcome == CAT89_GRAPH_COMPLETE);
            for (j = 0; j < 3; ++j)
                assert(distance(r, j) == weighted[i][j]);
            cat89_graph_result_release(r);
            q.algorithm = CAT89_GRAPH_BFS;
            r = search(&view, &q, NULL);
            for (j = 0; j < 3; ++j)
                assert(distance(r, j) == hops[i][j]);
            cat89_graph_result_release(r);
            q.algorithm = CAT89_GRAPH_DFS;
            r = search(&view, &q, NULL);
            for (j = 0; j < 3; ++j)
                assert((distance(r, j) != DBL_MAX) == (hops[i][j] != DBL_MAX));
            cat89_graph_result_release(r);

            q.algorithm = CAT89_GRAPH_ASTAR;
            q.goal = goal_at;
            for (k = 0; k < 3; ++k)
            {
                q.ctx = &k;
                r = search(&view, &q, NULL);
                if (weighted[i][k] == DBL_MAX)
                    assert(r->outcome == CAT89_GRAPH_UNREACHABLE);
                else
                {
                    assert(r->outcome == CAT89_GRAPH_OPTIMAL);
                    assert(r->cost == weighted[i][k]);
                    assert(cat89_graph_path_validate(&view, &q, r, &valid) ==
                               CAT89_OK &&
                           valid);
                }
                cat89_graph_result_release(r);
            }
        }
        init_query(&q, CAT89_GRAPH_MULTI_SOURCE, roots, 2);
        r = search(&view, &q, NULL);
        for (i = 0; i < 3; ++i)
        {
            expected = weighted[0][i] < weighted[2][i] ? weighted[0][i]
                                                       : weighted[2][i];
            assert(distance(r, i) == expected);
        }
        cat89_graph_result_release(r);
        cat89_graph_release(g);
    }
}

typedef struct heuristic_context
{
    size_t goal;
    double h[4];
} heuristic_context;

static cat89_status heuristic(void *ctx, size_t vertex, double *out)
{
    heuristic_context *h = ctx;
    if (vertex >= 4)
        return CAT89_DOMAIN;
    *out = h->h[vertex];
    return CAT89_OK;
}

static cat89_status heuristic_goal(void *ctx, size_t vertex, int *out)
{
    heuristic_context *h = ctx;
    *out = vertex == h->goal;
    return CAT89_OK;
}

static void test_reopening_parallel(void)
{
    const cat89_graph_edge_spec spec[] = {
        {0, 1, 5.0}, {0, 2, 1.0}, {2, 1, 9.0}, {2, 1, 1.0}, {1, 3, 5.0}};
    cat89_graph *g;
    cat89_graph_view view;
    cat89_graph_query q;
    cat89_graph_result *r;
    heuristic_context h;
    cat89_graph_transform filter;
    cat89_graph_view fv;
    size_t source, forbidden;
    int valid;
    source = 0;
    h.goal = 3;
    h.h[0] = 0.0;
    h.h[1] = 0.0;
    h.h[2] = 6.0;
    h.h[3] = 0.0;
    assert(cat89_graph_new(4, 5, spec, NULL, &g) == CAT89_OK);
    assert(cat89_graph_view_get(g, &view) == CAT89_OK);
    init_query(&q, CAT89_GRAPH_ASTAR, &source, 1);
    q.goal = heuristic_goal;
    q.heuristic = heuristic;
    q.heuristic_admissible = 1;
    q.ctx = &h;
    r = search(&view, &q, NULL);
    assert(r->outcome == CAT89_GRAPH_OPTIMAL && r->cost == 7.0);
    assert(r->expanded == 5 && r->path_count == 3);
    assert(r->path[1].arc.edge == 3);
    assert(cat89_graph_path_validate(&view, &q, r, &valid) == CAT89_OK);
    assert(valid);
    forbidden = 3;
    filter.base = view;
    filter.ctx = &forbidden;
    filter.apply = transform;
    assert(cat89_graph_transform_view(&filter, &fv) == CAT89_OK);
    assert(cat89_graph_path_validate(&fv, &q, r, &valid) == CAT89_OK);
    assert(!valid);
    cat89_graph_result_release(r);
    r = search(&fv, &q, NULL);
    assert(r->cost == 20.0);
    cat89_graph_result_release(r);
    q.heuristic_admissible = 0;
    r = search(&view, &q, NULL);
    assert(r->outcome == CAT89_GRAPH_FEASIBLE);
    cat89_graph_result_release(r);
    q.heuristic_admissible = 1;
    h.h[3] = 1.0;
    assert(cat89_graph_search(&view, &q, NULL, cat89_graph_boost_search, NULL,
                              NULL, &r) == CAT89_DOMAIN);
    assert(r == NULL);
    cat89_graph_release(g);
}

typedef struct line_context
{
    size_t calls;
    cat89_status failure;
    double weight;
} line_context;

static cat89_status line(void *ctx, size_t source, cat89_graph_emit emit,
                         void *emit_ctx)
{
    line_context *c = ctx;
    cat89_graph_arc arc;
    ++c->calls;
    if (c->failure != CAT89_OK)
        return c->failure;
    if (source > (size_t)-1 - 17)
        return CAT89_OK;
    arc.edge = source;
    arc.target = source + 17;
    arc.cost = c->weight;
    return emit(emit_ctx, &arc);
}

static int cancel_now(void *ctx)
{
    size_t *calls = ctx;
    ++*calls;
    return *calls >= 5;
}

static void test_implicit_limits(void)
{
    cat89_graph_view view;
    cat89_graph_query q;
    cat89_graph_options opts;
    cat89_graph_result *r;
    cat89_graph_analysis_result *a;
    line_context c;
    size_t root, goal, calls;
    int valid;

    c.calls = 0;
    c.failure = CAT89_OK;
    c.weight = 2.0;
    view.ctx = &c;
    view.successors = line;
    view.finite = 0;
    view.vertices = 0;
    root = 100000;
    goal = root + 17 * 6;
    init_query(&q, CAT89_GRAPH_ASTAR, &root, 1);
    q.goal = goal_at;
    q.ctx = &goal;
    memset(&opts, 0, sizeof(opts));
    opts.max_discovered = 20;
    r = search(&view, &q, &opts);
    assert(r->outcome == CAT89_GRAPH_OPTIMAL);
    assert(r->cost == 12.0 && r->path_count == 6);
    assert(c.calls == 6 && r->discovered == 7 && r->expanded == 7);
    assert(cat89_graph_path_validate(&view, &q, r, &valid) == CAT89_OK);
    assert(valid && c.calls == 12);
    cat89_graph_result_release(r);

    opts.max_discovered = 3;
    r = search(&view, &q, &opts);
    assert(r->outcome == CAT89_GRAPH_LIMIT && r->discovered == 3);
    assert(r->path_count == 0);
    cat89_graph_result_release(r);
    opts.max_discovered = 0;
    opts.max_expanded = 2;
    r = search(&view, &q, &opts);
    assert(r->outcome == CAT89_GRAPH_LIMIT && r->expanded == 2);
    cat89_graph_result_release(r);
    opts.max_expanded = 0;
    opts.max_examined_edges = 2;
    r = search(&view, &q, &opts);
    assert(r->outcome == CAT89_GRAPH_LIMIT && r->generated_edges == 2);
    assert(r->examined_edges == 2);
    cat89_graph_result_release(r);
    opts.max_examined_edges = 0;
    calls = 0;
    opts.cancelled = cancel_now;
    opts.cancel_ctx = &calls;
    r = search(&view, &q, &opts);
    assert(r->outcome == CAT89_GRAPH_CANCELLED);
    cat89_graph_result_release(r);
    opts.cancelled = NULL;
    opts.max_memory = 1024;
    assert(cat89_graph_search(&view, &q, &opts, cat89_graph_boost_search, NULL,
                              NULL, &r) == CAT89_NOT_SUPPORTED);
    assert(r == NULL);
    opts.max_memory = 0;
    assert(cat89_graph_analyze(&view, CAT89_GRAPH_SCC, &opts,
                               cat89_graph_boost_analyze, NULL, NULL,
                               &a) == CAT89_NOT_SUPPORTED);
    assert(a == NULL);
    c.failure = CAT89_NOMEM;
    assert(cat89_graph_search(&view, &q, &opts, cat89_graph_boost_search, NULL,
                              NULL, &r) == CAT89_NOMEM);
    assert(r == NULL);
    c.failure = CAT89_OK;
    c.weight = -1.0;
    assert(cat89_graph_search(&view, &q, &opts, cat89_graph_boost_search, NULL,
                              NULL, &r) == CAT89_DOMAIN);
    assert(r == NULL);
    c.weight = DBL_MAX;
    assert(cat89_graph_search(&view, &q, &opts, cat89_graph_boost_search, NULL,
                              NULL, &r) == CAT89_DOMAIN);
    assert(r == NULL);
}

static void test_multisource_and_empty(void)
{
    const cat89_graph_edge_spec spec[] = {
        {0, 2, 10.0}, {1, 2, 1.0}, {2, 3, 1.0}};
    const size_t roots[] = {0, 1, 1};
    size_t goal;
    cat89_graph *g;
    cat89_graph_view view;
    cat89_graph_query q;
    cat89_graph_result *r;
    cat89_graph_analysis_result *a;
    cat89_graph_options options;
    int valid;

    assert(cat89_graph_new(4, 3, spec, NULL, &g) == CAT89_OK);
    assert(cat89_graph_view_get(g, &view) == CAT89_OK);
    init_query(&q, CAT89_GRAPH_MULTI_SOURCE, roots, 3);
    goal = 3;
    q.goal = goal_at;
    q.ctx = &goal;
    r = search(&view, &q, NULL);
    assert(r->outcome == CAT89_GRAPH_OPTIMAL && r->cost == 2.0);
    assert(r->start == 1 && r->goal == 3 && r->path_count == 2);
    assert(r->path[0].arc.edge == 1 && r->path[1].arc.edge == 2);
    assert(cat89_graph_path_validate(&view, &q, r, &valid) == CAT89_OK);
    assert(valid && r->discovered == 4);
    cat89_graph_result_release(r);
    goal = 1;
    r = search(&view, &q, NULL);
    assert(r->outcome == CAT89_GRAPH_OPTIMAL);
    assert(r->start == 1 && r->goal == 1 && r->path_count == 0);
    assert(r->cost == 0.0);
    cat89_graph_result_release(r);
    memset(&options, 0, sizeof(options));
    options.max_discovered = 2;
    a = analyze(&view, CAT89_GRAPH_TOPOLOGICAL, &options);
    assert(a->outcome == CAT89_GRAPH_LIMIT && a->count == 0);
    cat89_graph_analysis_result_release(a);
    cat89_graph_release(g);
    assert(cat89_graph_new(0, 0, NULL, NULL, &g) == CAT89_OK);
    assert(cat89_graph_view_get(g, &view) == CAT89_OK);
    a = analyze(&view, CAT89_GRAPH_COMPONENTS, NULL);
    assert(a->outcome == CAT89_GRAPH_COMPLETE && a->count == 0);
    assert(a->components == 0);
    cat89_graph_analysis_result_release(a);
    a = analyze(&view, CAT89_GRAPH_SCC, NULL);
    assert(a->outcome == CAT89_GRAPH_COMPLETE && a->count == 0);
    cat89_graph_analysis_result_release(a);
    a = analyze(&view, CAT89_GRAPH_TOPOLOGICAL, NULL);
    assert(a->outcome == CAT89_GRAPH_COMPLETE && a->count == 0 && !a->cyclic);
    cat89_graph_analysis_result_release(a);
    cat89_graph_release(g);
}
#endif

int main(void)
{
    test_csr();
    test_span();
    test_acset();
    test_allocation();
    test_query_contract();
#ifdef CAT89_TEST_BOOST
    test_reopening_parallel();
    test_implicit_limits();
    test_multisource_and_empty();
    test_all_small_graphs();
    puts("Boost.Graph exhaustive and implicit-search tests: PASS");
#endif
    puts("Portable graph tests: PASS");
    return 0;
}
