#include "cat89.h"
#include "cat89/game.h"
#include "cat89/game_search.h"
#include <cat89/game_search_native.h>
#ifdef CAT89_TEST_OPENSPIEL
#include <cat89/game_search_openspiel.h>
#endif
#include <assert.h>
#include <stdlib.h>
#include <string.h>

#define NODES 16
#define ACTIONS 4
#define SEEDS 96

struct cat89_game_state
{
    size_t node;
};

typedef struct graph
{
    size_t player[NODES];
    size_t count[NODES];
    size_t edge[NODES][ACTIONS];
    double score[NODES];
    size_t live;
    unsigned long rng;
    int bad;
} graph;

static unsigned long random_value(graph *g)
{
    g->rng = (1664525UL * g->rng + 1013904223UL) & 0xffffffffUL;
    return g->rng >> 16;
}

static void generate(graph *g, unsigned long seed)
{
    size_t i, a, remaining;
    memset(g, 0, sizeof(*g));
    g->rng = seed;
    for (i = 0; i < NODES; ++i)
    {
        g->score[i] = (double)(random_value(g) % 17UL) / 8.0 - 1.0;
        remaining = NODES - i - 1;
        g->count[i] = remaining ? (size_t)(random_value(g) % ACTIONS) + 1 : 0;
        if (i && random_value(g) % 5UL == 0)
            g->count[i] = 0;
        g->player[i] = g->count[i] ? (size_t)(random_value(g) % 2UL) : 2;
        if (remaining != 0)
        {
            for (a = 0; a < g->count[i]; ++a)
                g->edge[i][a] = i + 1 + (size_t)(random_value(g) % remaining);
        }
    }
}

static cat89_status allocate(graph *g, size_t node, cat89_game_state **out)
{
    *out = malloc(sizeof(**out));
    if (!*out)
        return CAT89_NOMEM;
    (*out)->node = node;
    ++g->live;
    return CAT89_OK;
}

static cat89_status initial(void *ctx, cat89_game_state **out)
{
    return allocate(ctx, 0, out);
}

static void release(void *ctx, cat89_game_state *s)
{
    graph *g = ctx;
    assert(g->live > 0);
    --g->live;
    free(s);
}

static cat89_status player(void *ctx, const cat89_game_state *s, size_t *p)
{
    graph *g = ctx;
    *p = g->player[s->node];
    if (g->bad == 1)
        *p = 3;
    return CAT89_OK;
}

static cat89_status actions(void *ctx, const cat89_game_state *s,
                            cat89_game_action *a, size_t cap, size_t *n)
{
    graph *g = ctx;
    size_t i;
    *n = g->count[s->node];
    if (g->bad == 2)
        *n = ACTIONS + 1;
    if (g->bad == 3)
        *n = 0;
    if (!a)
        return CAT89_OK;
    if (cap < *n)
        return CAT89_DOMAIN;
    for (i = 0; i < *n; ++i)
        a[i] = i;
    if (*n && g->bad == 4)
        a[0] = ACTIONS;
    if (*n > 1 && g->bad == 5)
        a[1] = a[0];
    return CAT89_OK;
}

static cat89_status child(void *ctx, const cat89_game_state *s,
                          cat89_game_action a, cat89_game_state **out)
{
    graph *g = ctx;
    *out = NULL;
    if (a >= g->count[s->node])
        return CAT89_DOMAIN;
    if (g->bad == 6)
        return CAT89_OK;
    if (g->bad == 7)
        return CAT89_NOMEM;
    return allocate(g, g->edge[s->node][a], out);
}

static cat89_status values(void *ctx, const cat89_game_state *s, double *v,
                           size_t n)
{
    graph *g = ctx;
    assert(n == 2);
    v[0] = g->score[s->node];
    v[1] = -v[0];
    if (g->bad == 8)
        v[0] = 2.0;
    if (g->bad == 9)
        v[0] = v[1] = 1.0;
    if (g->bad == 10)
        return CAT89_NOMEM;
    return CAT89_OK;
}

static cat89_status prior(void *ctx, const cat89_game_state *s,
                          const cat89_game_action *a, size_t n, double *v)
{
    graph *g = ctx;
    size_t i;
    (void)s;
    for (i = 0; i < n; ++i)
    {
        assert(a[i] == i);
        v[i] = i ? 0.0 : 1.0;
    }
    if (g->bad == 11)
        v[0] = -1;
    if (g->bad == 12)
        v[0] = 0.5;
    if (g->bad == 13)
        return CAT89_NOMEM;
    return CAT89_OK;
}

static cat89_game model(graph *g)
{
    cat89_game out = {NULL,    2,       ACTIONS, NODES,   -1,    1,     1,
                      initial, release, player,  actions, child, values};
    out.ctx = g;
    return out;
}

static cat89_game_search_problem problem(const cat89_game *g,
                                         const cat89_game_state *s)
{
    cat89_game_search_problem out;
    memset(&out, 0, sizeof(out));
    out.game = g;
    out.root = s;
    out.evaluate = values;
    out.evaluate_ctx = g->ctx;
    return out;
}

/* Independent exhaustive oracle. No calls to the library, no pruning,
 * no action ordering assumptions, and no state allocation. */
static double oracle(const graph *g, size_t i, size_t depth, size_t side)
{
    size_t a;
    double v, best;
    if (!g->count[i] || !depth)
        return side ? -g->score[i] : g->score[i];
    best = oracle(g, g->edge[i][0], depth - 1, side);
    for (a = 1; a < g->count[i]; ++a)
    {
        v = oracle(g, g->edge[i][a], depth - 1, side);
        if (g->player[i] == side ? v > best : v < best)
            best = v;
    }
    return best;
}

static void oracle_test(cat89_game_search_solver solver)
{
    unsigned long seed;
    graph g;
    cat89_game game;
    cat89_game_state root;
    cat89_game_search_problem p;
    cat89_game_search_options o;
    cat89_game_search_result r;
    size_t i, depth;
    memset(&o, 0, sizeof(o));
    for (seed = 1; seed <= SEEDS; ++seed)
    {
        generate(&g, seed);
        game = model(&g);
        p = problem(&game, &root);
        for (i = 0; i < NODES; ++i)
        {
            root.node = i;
            for (depth = 1; depth <= NODES; depth += 3)
            {
                o.depth = depth;
                if (!g.count[i])
                {
                    assert(cat89_game_search(&p, solver, NULL, &o, &r) ==
                           CAT89_NOT_FOUND);
                    continue;
                }
                assert(cat89_game_search(&p, solver, NULL, &o, &r) == CAT89_OK);
                assert(r.action < g.count[i]);
                assert(r.has_value);
                assert(r.value == oracle(&g, i, depth, g.player[i]));
                assert(r.value ==
                       oracle(&g, g.edge[i][r.action], depth - 1, g.player[i]));
                if (depth == NODES)
                    assert(r.exact);
                assert(g.live == 0 && root.node == i);
            }
        }
    }
}

static void malformed_test(cat89_game_search_solver solver)
{
    graph g;
    cat89_game game;
    cat89_game_state root;
    cat89_game_search_problem p;
    cat89_game_search_options o;
    cat89_game_search_result r;
    cat89_game_state *out;
    cat89_game_action a[ACTIONS];
    double v[ACTIONS];
    size_t n;
    int bad;
    generate(&g, 42);
    g.count[0] = 2;
    g.player[0] = 0;
    g.edge[0][0] = 1;
    g.edge[0][1] = 2;
    g.count[1] = 0;
    g.player[1] = 2;
    g.count[2] = 0;
    g.player[2] = 2;
    game = model(&g);
    root.node = 0;
    p = problem(&game, &root);
    memset(&o, 0, sizeof(o));
    o.depth = 2;
    for (bad = 1; bad <= 10; ++bad)
    {
        g.bad = bad;
        memset(&r, 0xff, sizeof(r));
        assert(cat89_game_search(&p, solver, NULL, &o, &r) ==
               (bad == 7 || bad == 10 ? CAT89_NOMEM : CAT89_CALLBACK));
        assert(!r.has_value && !r.exact && !r.has_nodes && !r.has_simulations);
        assert(root.node == 0 && g.live == 0);
    }
    g.bad = 0;
    assert(cat89_game_child(&game, &root, 0, &out) == CAT89_OK);
    assert(out->node == 1 && root.node == 0 && g.live == 1);
    game.release(game.ctx, out);
    assert(cat89_game_actions(&game, &root, a, ACTIONS, &n) == CAT89_OK);
    assert(n == 2);
    assert(cat89_game_search_prior(&p, &root, a, n, v) == CAT89_OK);
    assert(v[0] == 0.5 && v[1] == 0.5);
    p.prior = prior;
    p.prior_ctx = &g;
    assert(cat89_game_search_prior(&p, &root, a, n, v) == CAT89_OK);
    assert(v[0] == 1.0 && v[1] == 0.0);
    for (bad = 11; bad <= 13; ++bad)
    {
        g.bad = bad;
        assert(cat89_game_search_prior(&p, &root, a, n, v) ==
               (bad == 13 ? CAT89_NOMEM : CAT89_CALLBACK));
    }
    g.bad = 0;
    a[1] = a[0];
    assert(cat89_game_search_prior(&p, &root, a, n, v) == CAT89_DOMAIN);
    assert(cat89_game_search_prior(&p, &root, a, 0, v) == CAT89_INVALID);
}

#ifdef CAT89_TEST_OPENSPIEL
static void mcts_test(void)
{
    graph g;
    cat89_game game;
    cat89_game_state root;
    cat89_game_search_problem p;
    cat89_game_search_options o;
    cat89_game_search_result a, b;
    size_t seed;
    generate(&g, 13);
    g.count[0] = 2;
    g.player[0] = 0;
    g.edge[0][0] = 1;
    g.edge[0][1] = 2;
    g.count[1] = g.count[2] = 0;
    g.player[1] = g.player[2] = 2;
    g.score[1] = 1;
    g.score[2] = -1;
    game = model(&g);
    root.node = 0;
    p = problem(&game, &root);
    memset(&o, 0, sizeof(o));
    o.simulations = 128;
    for (seed = 0; seed < 16; ++seed)
    {
        o.seed = seed;
        assert(cat89_game_search(&p, cat89_game_search_openspiel_mcts, NULL, &o,
                                 &a) == CAT89_OK);
        assert(cat89_game_search(&p, cat89_game_search_openspiel_mcts, NULL, &o,
                                 &b) == CAT89_OK);
        assert(a.action == 0 && a.action == b.action);
        assert(a.value == 1 && a.value == b.value);
        assert(a.has_simulations && a.simulations == o.simulations);
        assert(!a.exact && g.live == 0 && root.node == 0);
    }
    p.prior = prior;
    p.prior_ctx = &g;
    o.mcts_puct = 1;
    assert(cat89_game_search(&p, cat89_game_search_openspiel_mcts, NULL, &o,
                             &a) == CAT89_OK);
    assert(a.action == 0);
    g.bad = 12;
    assert(cat89_game_search(&p, cat89_game_search_openspiel_mcts, NULL, &o,
                             &a) == CAT89_CALLBACK);
    assert(g.live == 0 && root.node == 0);
}
#endif

int main(void)
{
    oracle_test(cat89_game_search_native_alphabeta);
    malformed_test(cat89_game_search_native_alphabeta);
#ifdef CAT89_TEST_OPENSPIEL
    oracle_test(cat89_game_search_openspiel_alphabeta);
    malformed_test(cat89_game_search_openspiel_alphabeta);
    mcts_test();
#endif
    return 0;
}
