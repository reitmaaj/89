#include "workload.h"

#include <cat89/finset.h>
#include <cat89/fixpoint.h>
#include <cat89/finset_reachability.h>
#include <stdlib.h>
#include <string.h>

/* Payload accounting, aligned for ordinary C89 scalar types. */
union allocation
{
    size_t bytes;
    void *pointer;
    long double real;
    long integer;
};

static void account(struct counters *s, size_t bytes)
{
    s->live += bytes;
    if (s->live > s->peak)
    {
        s->peak = s->live;
    }
    ++s->allocations;
}

static void *tracked_alloc(void *ctx, size_t bytes)
{
    union allocation *p;
    if (bytes > (size_t)-1 - sizeof(*p))
    {
        return NULL;
    }
    p = malloc(sizeof(*p) + bytes);
    if (p == NULL)
    {
        return NULL;
    }
    p->bytes = bytes;
    account(ctx, bytes);
    return p + 1;
}

static void tracked_free(void *ctx, void *ptr)
{
    struct counters *s = ctx;
    union allocation *p;
    if (ptr != NULL)
    {
        p = (union allocation *)ptr - 1;
        s->live -= p->bytes;
        free(p);
    }
}

static void *tracked_realloc(void *ctx, void *ptr, size_t bytes)
{
    struct counters *s = ctx;
    union allocation *p;
    union allocation *fresh;
    size_t old;
    if (ptr == NULL)
    {
        return tracked_alloc(ctx, bytes);
    }
    if (bytes > (size_t)-1 - sizeof(*p))
    {
        return NULL;
    }
    p = (union allocation *)ptr - 1;
    old = p->bytes;
    fresh = realloc(p, sizeof(*p) + bytes);
    if (fresh == NULL)
    {
        return NULL;
    }
    p = fresh;
    p->bytes = bytes;
    s->live -= old;
    account(s, bytes);
    return p + 1;
}

struct categorical
{
    const struct network *n;
    cat89_allocator allocator;
    struct counters counts;
    cat89_category *category;
    cat89_eq *eq;
    cat89_predicate_doctrine *logic;
    cat89_pullback *pullback;
    const cat89_obj *vertices;
    const cat89_obj *edges;
    const cat89_obj *agents;
    const cat89_obj *dv;
    const cat89_obj *de;
    const cat89_obj *truth;
    cat89_mor *source;
    cat89_mor *target;
    cat89_mor *pair_source;
    cat89_mor *pair_target;
    cat89_mor *pair_edge;
    cat89_mor *seed;
    cat89_finset_reachability *reach;
    int family;
};

static const cat89_obj *ordinal(struct categorical *c, size_t n)
{
    const cat89_obj *out = NULL;
    transport_status(cat89_finset_obj(c->category, n, &out));
    return out;
}

static cat89_mor *function(struct categorical *c, const cat89_obj *a,
                          const cat89_obj *b, const size_t *map, size_t n)
{
    cat89_mor *out = NULL;
    transport_status(cat89_finset_mor(c->category, a, b, map, n, &out));
    return out;
}

static size_t apply(struct categorical *c, const cat89_mor *f, size_t i)
{
    size_t out;
    transport_status(cat89_finset_apply(c->category, f, i, &out));
    return out;
}

static void release(struct categorical *c, cat89_mor *f)
{
    cat89_mor_release(c->category, f);
}

static void build_pairs(struct categorical *c)
{
    const struct network *n = c->n;
    size_t d, e, count = n->destinations * n->edges;
    size_t *map = transport_alloc(count, sizeof(size_t));
    for (d = 0; d < n->destinations; ++d)
    {
        for (e = 0; e < n->edges; ++e)
        {
            map[d * n->edges + e] = d * n->vertices + n->source[e];
        }
    }
    c->pair_source = function(c, c->de, c->dv, map, count);
    for (d = 0; d < n->destinations; ++d)
    {
        for (e = 0; e < n->edges; ++e)
        {
            map[d * n->edges + e] = d * n->vertices + n->target[e];
        }
    }
    c->pair_target = function(c, c->de, c->dv, map, count);
    for (e = 0; e < count; ++e)
    {
        map[e] = e % n->edges;
    }
    c->pair_edge = function(c, c->de, c->edges, map, count);
    free(map);
}

static void build_seed(struct categorical *c)
{
    const struct network *n = c->n;
    size_t d, count = n->destinations * n->vertices;
    size_t *map = transport_alloc(count, sizeof(size_t));
    for (d = 0; d < n->destinations; ++d)
    {
        map[d * n->vertices + n->goals[d]] = 1;
    }
    c->seed = function(c, c->dv, c->truth, map, count);
    free(map);
}

struct categorical *categorical_new(const struct network *n, int indexed, int family)
{
    struct categorical *c = transport_alloc(1, sizeof(*c));
    c->n = n;
    c->family = family;
    c->allocator.ctx = &c->counts;
    c->allocator.alloc = tracked_alloc;
    c->allocator.realloc = tracked_realloc;
    c->allocator.free = tracked_free;
    transport_status(cat89_finset_category_new(&c->allocator, &c->category,
                                               &c->eq));
    transport_status(cat89_finset_predicate_new(c->category, &c->allocator,
                                                &c->logic));
    transport_status(cat89_finset_pullback_new(c->category, &c->allocator,
                                               &c->pullback));
    c->vertices = ordinal(c, n->vertices);
    c->edges = ordinal(c, n->edges);
    c->agents = ordinal(c, n->agents);
    c->dv = ordinal(c, n->destinations * n->vertices);
    c->truth = cat89_predicate_truth(c->logic);
    c->source = function(c, c->edges, c->vertices, n->source, n->edges);
    c->target = function(c, c->edges, c->vertices, n->target, n->edges);
    build_seed(c);
    if (family)
    {
        transport_status(cat89_finset_reachability_new_family(
            c->category, ordinal(c, n->destinations), c->source,
            c->target, &c->allocator, &c->reach));
        return c;
    }
    c->de = ordinal(c, n->destinations * n->edges);
    build_pairs(c);
    if (indexed)
    {
        transport_status(cat89_finset_reachability_new(
            c->category, c->pair_source, c->pair_target, &c->allocator,
            &c->reach));
        release(c, c->pair_source);
        release(c, c->pair_target);
        c->pair_source = NULL;
        c->pair_target = NULL;
    }
    return c;
}

struct closure
{
    struct categorical *c;
    cat89_mor *open;
    size_t *distance;
    size_t rank;
};

/* R' = R OR exists_pair_source(open AND pair_target^* R).
 * Record the first discovery rank, so shortest distances come from
 * categorical fixed-point inference rather than a hidden BFS. */
static cat89_status reach_step(void *ctx, cat89_mor *current, cat89_mor **out)
{
    struct closure *s = ctx;
    struct categorical *c = s->c;
    cat89_mor *reached = NULL, *allowed = NULL, *image = NULL;
    cat89_status st;
    size_t i, value, count = c->n->destinations * c->n->vertices;
    *out = NULL;
    st = cat89_predicate_reindex(c->logic, c->pair_target, current, &reached);
    if (st == CAT89_OK)
    {
        st = cat89_predicate_meet(c->logic, reached, s->open, &allowed);
    }
    if (st == CAT89_OK)
    {
        st = cat89_predicate_exists(c->logic, c->pair_source, allowed, &image);
    }
    if (st == CAT89_OK)
    {
        st = cat89_predicate_join(c->logic, current, image, out);
    }
    ++s->rank;
    for (i = 0; st == CAT89_OK && i < count; ++i)
    {
        if (s->distance[i] == UNREACHABLE)
        {
            st = cat89_finset_apply(c->category, *out, i, &value);
            if (st == CAT89_OK && value != 0)
            {
                s->distance[i] = s->rank;
            }
        }
    }
    release(c, reached);
    release(c, allowed);
    release(c, image);
    if (st != CAT89_OK)
    {
        release(c, *out);
        *out = NULL;
    }
    return st;
}

static void reachability(struct categorical *c, cat89_mor *open,
                         struct inference *out)
{
    struct closure s;
    cat89_mor *fixed = NULL;
    size_t i, count = c->n->destinations * c->n->vertices;
    s.c = c;
    s.distance = out->distance;
    s.rank = 0;
    s.open = NULL;
    for (i = 0; i < count; ++i)
    {
        s.distance[i] = apply(c, c->seed, i) != 0 ? 0 : UNREACHABLE;
    }
    transport_status(cat89_predicate_reindex(c->logic, c->pair_edge, open,
                                              &s.open));
    transport_status(cat89_fixpoint_iterate(c->category, c->eq, c->seed,
                                            reach_step, &s, c->n->vertices,
                                            &fixed, &out->iterations));
    release(c, s.open);
    release(c, fixed);
}

/* The pullback enumerates exactly (agent, outgoing edge) pairs.
 * Reindex open and occupied predicates to the pullback apex. Distance
 * comparison and edge-indexed output are the small application-specific
 * final projection, not a second graph search. */
static void local_inference(struct categorical *c, const struct world *w,
                            cat89_mor *open, struct inference *out)
{
    const struct network *n = c->n;
    cat89_mor *position, *all = NULL, *occupied = NULL;
    cat89_mor *pa = NULL, *pe = NULL, *destination = NULL;
    cat89_mor *available = NULL, *contacts = NULL;
    cat89_limit *limit = NULL;
    cat89_cone *cone;
    const cat89_obj *left = NULL, *right = NULL;
    size_t i, a, e, x, y, count;
    const size_t *distance;
    size_t *occupant = transport_alloc(n->vertices, sizeof(size_t));

    memset(out->move, 0, n->edges * sizeof(size_t));
    memset(out->visible, 0, n->edges * sizeof(size_t));
    for (a = 0; a < n->agents; ++a)
    {
        occupant[w->position[a]] = a + 1;
    }
    position = function(c, c->agents, c->vertices, w->position, n->agents);
    transport_status(cat89_predicate_top(c->logic, c->agents, &all));
    transport_status(cat89_predicate_exists(c->logic, position, all, &occupied));
    transport_status(cat89_pullback_make(c->pullback, position, c->source,
                                         &limit, &left, &right, NULL));
    cone = cat89_limit_cone(limit);
    transport_status(cat89_cone_leg(cone, left, &pa));
    transport_status(cat89_cone_leg(cone, right, &pe));
    transport_status(cat89_compose(c->category, c->target, pe, &destination));
    transport_status(cat89_predicate_reindex(c->logic, pe, open, &available));
    transport_status(cat89_predicate_reindex(c->logic, destination, occupied,
                                              &contacts));
    transport_status(cat89_finset_cardinality(c->category, cat89_cone_apex(cone),
                                               &count));
    for (i = 0; i < count; ++i)
    {
        if (apply(c, available, i) == 0)
        {
            continue;
        }
        a = apply(c, pa, i);
        e = apply(c, pe, i);
        x = w->position[a];
        y = apply(c, destination, i);
        distance = out->distance + w->assignment[a] * n->vertices;
        if (apply(c, contacts, i) != 0)
        {
            out->visible[e] = occupant[y];
        }
        else if (distance[x] != UNREACHABLE && distance[y] < distance[x])
        {
            out->move[e] = a + 1;
        }
    }
    release(c, contacts);
    release(c, available);
    release(c, destination);
    release(c, pe);
    release(c, pa);
    cat89_limit_release(limit);
    release(c, occupied);
    release(c, all);
    release(c, position);
    free(occupant);
}

void categorical_infer(struct categorical *c, const struct world *w,
                       struct inference *out)
{
    cat89_mor *open = function(c, c->edges, c->truth, w->open, c->n->edges);
    if (c->family)
    {
        transport_status(cat89_finset_reachability_update(
            c->reach, c->seed, open, out->distance,
            c->n->destinations * c->n->vertices));
        out->iterations = 0;
    }
    else if (c->reach != NULL)
    {
        cat89_mor *lifted = NULL;
        transport_status(cat89_predicate_reindex(c->logic, c->pair_edge,
                                                  open, &lifted));
        transport_status(cat89_finset_reachability_update(
            c->reach, c->seed, lifted, out->distance,
            c->n->destinations * c->n->vertices));
        release(c, lifted);
        out->iterations = 0;
    }
    else
    {
        reachability(c, open, out);
    }
    local_inference(c, w, open, out);
    release(c, open);
}

struct counters categorical_free(struct categorical *c)
{
    struct counters result;
    cat89_finset_reachability_release(c->reach);
    release(c, c->seed);
    release(c, c->pair_edge);
    release(c, c->pair_target);
    release(c, c->pair_source);
    release(c, c->target);
    release(c, c->source);
    cat89_pullback_release(c->pullback);
    cat89_predicate_release(c->logic);
    cat89_eq_release(c->eq);
    cat89_category_release(c->category);
    result = c->counts;
    transport_require(result.live == 0, "native allocations remain live");
    free(c);
    return result;
}
