#include "cat89.h"
#include "cat89/game.h"
#include "cat89/game_search.h"
#include <cat89/game_search_native.h>
#include <float.h>
#include <stdlib.h>
#include <string.h>

typedef struct search
{
    const cat89_game_search_problem *problem;
    size_t player;
    size_t nodes;
    int cutoff;
} search;

static cat89_status visit(search *q, const cat89_game_state *s, size_t depth,
                          double alpha, double beta, double *value,
                          cat89_game_action *best)
{
    const cat89_game *g = q->problem->game;
    cat89_game_action *a;
    cat89_game_state *child;
    size_t p, n, count, i;
    double v[2], score, chosen;
    cat89_status st;
    if (q->nodes == (size_t)-1)
        return CAT89_DOMAIN;
    ++q->nodes;
    st = cat89_game_player(g, s, &p);
    if (st != CAT89_OK)
        return st;
    if (p == g->player_count)
    {
        st = cat89_game_returns(g, s, v, 2);
        if (st == CAT89_OK)
            *value = v[q->player];
        return st;
    }
    if (!depth)
    {
        q->cutoff = 1;
        st = cat89_game_search_evaluate(q->problem, s, v, 2);
        if (st == CAT89_OK)
            *value = v[q->player];
        return st;
    }
    st = cat89_game_actions(g, s, NULL, 0, &n);
    if (st != CAT89_OK)
        return st;
    if (n > (size_t)-1 / sizeof(*a))
        return CAT89_NOMEM;
    a = malloc(n * sizeof(*a));
    if (!a)
        return CAT89_NOMEM;
    st = cat89_game_actions(g, s, a, n, &count);
    if (st == CAT89_OK && count != n)
        st = CAT89_CALLBACK;
    chosen = 0.0;
    for (i = 0; st == CAT89_OK && i < n; ++i)
    {
        st = cat89_game_child(g, s, a[i], &child);
        if (st != CAT89_OK)
            break;
        st = visit(q, child, depth - 1, alpha, beta, &score, NULL);
        g->release(g->ctx, child);
        if (st != CAT89_OK)
            break;
        if (!i || (p == q->player ? score > chosen : score < chosen))
        {
            chosen = score;
            if (best)
                *best = a[i];
        }
        if (p == q->player && chosen > alpha)
            alpha = chosen;
        if (p != q->player && chosen < beta)
            beta = chosen;
        if (alpha >= beta)
            break;
    }
    free(a);
    if (st == CAT89_OK)
        *value = chosen;
    return st;
}

cat89_status cat89_game_search_native_alphabeta(
    void *ctx, const cat89_game_search_problem *p,
    const cat89_game_search_options *o, cat89_game_search_result *r)
{
    search q;
    cat89_status st;
    if (!r)
        return CAT89_INVALID;
    memset(r, 0, sizeof(*r));
    if (ctx || !p || !p->root || !p->evaluate || !o)
        return CAT89_INVALID;
    st = cat89_game_validate(p->game);
    if (st != CAT89_OK)
        return st;
    if (p->game->player_count != 2 || !p->game->zero_sum || o->simulations ||
        o->node_limit || o->seed || o->mcts_puct || o->mcts_exploration != 0.0)
        return CAT89_NOT_SUPPORTED;
    if (!o->depth || o->depth > 128)
        return CAT89_DOMAIN;
    st = cat89_game_player(p->game, p->root, &q.player);
    if (st != CAT89_OK)
        return st;
    if (q.player == 2)
        return CAT89_NOT_FOUND;
    q.problem = p;
    q.nodes = 0;
    q.cutoff = 0;
    st = visit(&q, p->root, o->depth, -DBL_MAX, DBL_MAX, &r->value, &r->action);
    if (st != CAT89_OK)
    {
        memset(r, 0, sizeof(*r));
        return st;
    }
    r->exact = !q.cutoff;
    r->has_value = 1;
    r->has_nodes = 1;
    r->nodes = q.nodes;
    return CAT89_OK;
}
