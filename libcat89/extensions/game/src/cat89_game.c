#include "cat89.h"
#include <cat89/game.h>
#include <float.h>
#include <stddef.h>

cat89_status cat89_game_validate(const cat89_game *g)
{
    if (!g || !g->initial || !g->release || !g->player || !g->actions ||
        !g->child || !g->returns || !g->player_count || !g->action_count ||
        !g->max_length || (g->zero_sum != 0 && g->zero_sum != 1))
        return CAT89_INVALID;
    if (!(g->min_utility >= -DBL_MAX && g->max_utility <= DBL_MAX &&
          g->min_utility <= g->max_utility))
        return CAT89_DOMAIN;
    return CAT89_OK;
}

cat89_status cat89_game_player(const cat89_game *g, const cat89_game_state *s,
                               size_t *p)
{
    cat89_status st;
    if (!s || !p)
        return CAT89_INVALID;
    st = cat89_game_validate(g);
    if (st != CAT89_OK)
        return st;
    st = g->player(g->ctx, s, p);
    if (st != CAT89_OK)
        return st;
    return *p <= g->player_count ? CAT89_OK : CAT89_CALLBACK;
}

cat89_status cat89_game_actions(const cat89_game *g, const cat89_game_state *s,
                                cat89_game_action *a, size_t cap, size_t *n)
{
    size_t p, i;
    cat89_status st;
    if (!n || (!a && cap))
        return CAT89_INVALID;
    *n = 0;
    st = cat89_game_player(g, s, &p);
    if (st != CAT89_OK)
        return st;
    st = g->actions(g->ctx, s, a, cap, n);
    if (st != CAT89_OK)
        return st;
    if (*n > g->action_count || (a && *n > cap) ||
        ((*n == 0) != (p == g->player_count)))
        return CAT89_CALLBACK;
    if (a)
        for (i = 0; i < *n; ++i)
            if (a[i] >= g->action_count || (i && a[i - 1] >= a[i]))
                return CAT89_CALLBACK;
    return CAT89_OK;
}

cat89_status cat89_game_child(const cat89_game *g, const cat89_game_state *s,
                              cat89_game_action a, cat89_game_state **out)
{
    cat89_status st;
    size_t p;
    if (!out)
        return CAT89_INVALID;
    *out = NULL;
    st = cat89_game_player(g, s, &p);
    if (st != CAT89_OK)
        return st;
    if (p == g->player_count || a >= g->action_count)
        return CAT89_DOMAIN;
    /* Backend must reject illegal in-range actions. */
    st = g->child(g->ctx, s, a, out);
    if (st != CAT89_OK)
    {
        if (*out)
            g->release(g->ctx, *out);
        *out = NULL;
        return st;
    }
    return *out ? CAT89_OK : CAT89_CALLBACK;
}

cat89_status cat89_game_returns(const cat89_game *g, const cat89_game_state *s,
                                double *v, size_t n)
{
    cat89_status st;
    size_t p, i;
    double sum = 0.0;
    if (!v)
        return CAT89_INVALID;
    st = cat89_game_player(g, s, &p);
    if (st != CAT89_OK)
        return st;
    if (n != g->player_count || p != n)
        return CAT89_DOMAIN;
    st = g->returns(g->ctx, s, v, n);
    if (st != CAT89_OK)
        return st;
    for (i = 0; i < n; ++i)
    {
        if (!(v[i] >= g->min_utility && v[i] <= g->max_utility))
            return CAT89_CALLBACK;
        sum += v[i];
    }
    if (g->zero_sum && !(sum >= -1e-9 && sum <= 1e-9))
        return CAT89_CALLBACK;
    return CAT89_OK;
}
