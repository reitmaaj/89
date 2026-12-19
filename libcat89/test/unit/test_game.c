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

struct cat89_game_state
{
    size_t pile;
    size_t player;
};
typedef struct fixture
{
    size_t live;
    int fail;
} fixture;

static cat89_status make_state(fixture *f, size_t pile, size_t player,
                               cat89_game_state **out)
{
    *out = malloc(sizeof(**out));
    if (!*out)
        return CAT89_NOMEM;
    (*out)->pile = pile;
    (*out)->player = player;
    ++f->live;
    return CAT89_OK;
}
static cat89_status initial(void *ctx, cat89_game_state **out)
{
    return make_state(ctx, 10, 0, out);
}
static void release(void *ctx, cat89_game_state *s)
{
    fixture *f = ctx;
    assert(f->live);
    --f->live;
    free(s);
}
static cat89_status player(void *ctx, const cat89_game_state *s, size_t *p)
{
    (void)ctx;
    *p = s->pile ? s->player : 2;
    return CAT89_OK;
}
static cat89_status actions(void *ctx, const cat89_game_state *s,
                            cat89_game_action *a, size_t cap, size_t *n)
{
    size_t i;
    fixture *f = ctx;
    if (f->fail == 1)
        return CAT89_NOMEM;
    *n = s->pile < 2 ? s->pile : 2;
    if (a && cap < *n)
        return CAT89_DOMAIN;
    if (a)
        for (i = 0; i < *n; ++i)
            a[i] = i;
    return CAT89_OK;
}
static cat89_status child(void *ctx, const cat89_game_state *s,
                          cat89_game_action a, cat89_game_state **out)
{
    fixture *f = ctx;
    *out = NULL;
    if (f->fail == 2)
        return CAT89_NOMEM;
    if (a >= 2 || a >= s->pile)
        return CAT89_DOMAIN;
    return make_state(f, s->pile - a - 1, 1 - s->player, out);
}
static cat89_status returns(void *ctx, const cat89_game_state *s, double *v,
                            size_t n)
{
    (void)ctx;
    assert(n == 2 && s->pile == 0);
    v[s->player] = -1;
    v[1 - s->player] = 1;
    return CAT89_OK;
}
static cat89_status eval(void *ctx, const cat89_game_state *s, double *v,
                         size_t n)
{
    fixture *f = ctx;
    (void)s;
    assert(n == 2);
    if (f->fail == 3)
        return CAT89_NOMEM;
    v[0] = 0;
    v[1] = 0;
    return CAT89_OK;
}
static cat89_status bad_solver(void *ctx, const cat89_game_search_problem *p,
                               const cat89_game_search_options *o,
                               cat89_game_search_result *r)
{
    (void)ctx;
    (void)p;
    (void)o;
    r->action = 99;
    return CAT89_OK;
}
static void test_provider(cat89_game_search_problem *p, fixture *f,
                          cat89_game_search_solver solver)
{
    cat89_game_state s;
    cat89_game_search_options o;
    cat89_game_search_result r;
    size_t pile, side;
    memset(&o, 0, sizeof(o));
    p->root = &s;
    for (side = 0; side < 2; ++side)
        for (pile = 1; pile <= 12; ++pile)
        {
            s.pile = pile;
            s.player = side;
            o.depth = pile;
            assert(cat89_game_search(p, solver, NULL, &o, &r) == CAT89_OK);
            assert(r.exact && r.has_value);
            assert(r.value == (pile % 3 ? 1 : -1));
            if (pile % 3)
                assert(r.action + 1 == pile % 3);
            assert(s.pile == pile && s.player == side && f->live == 0);
        }
    s.pile = 0;
    assert(cat89_game_search(p, solver, NULL, &o, &r) == CAT89_NOT_FOUND);
    s.pile = 5;
    s.player = 0;
    o.depth = 1;
    assert(cat89_game_search(p, solver, NULL, &o, &r) == CAT89_OK);
    assert(!r.exact && r.value == 0 && f->live == 0);
    o.node_limit = 1;
    assert(cat89_game_search(p, solver, NULL, &o, &r) == CAT89_NOT_SUPPORTED);
    o.node_limit = 0;
    f->fail = 1;
    assert(cat89_game_search(p, solver, NULL, &o, &r) == CAT89_NOMEM);
    f->fail = 2;
    assert(cat89_game_search(p, solver, NULL, &o, &r) == CAT89_NOMEM);
    f->fail = 3;
    assert(cat89_game_search(p, solver, NULL, &o, &r) == CAT89_NOMEM);
    f->fail = 0;
    assert(f->live == 0);
    assert(cat89_game_search(p, bad_solver, NULL, &o, &r) == CAT89_CALLBACK);
    p->root = NULL;
}
static void test_contracts(cat89_game *g, cat89_game_search_problem *p,
                           fixture *f)
{
    cat89_game copy;
    cat89_game_state s;
    cat89_game_state *out;
    cat89_game_action a[2];
    cat89_game_search_options o;
    cat89_game_search_result r;
    size_t n, side;
    double v[2];
    s.pile = 2;
    s.player = 1;
    p->root = &s;
    memset(&o, 0, sizeof(o));
    o.depth = 2;
    assert(cat89_game_validate(NULL) == CAT89_INVALID);
    copy = *g;
    copy.player_count = 0;
    assert(cat89_game_validate(&copy) == CAT89_INVALID);
    copy = *g;
    copy.max_length = 0;
    assert(cat89_game_validate(&copy) == CAT89_INVALID);
    copy = *g;
    copy.child = NULL;
    assert(cat89_game_validate(&copy) == CAT89_INVALID);
    copy = *g;
    copy.min_utility = 2;
    assert(cat89_game_validate(&copy) == CAT89_DOMAIN);
    copy = *g;
    copy.zero_sum = 2;
    assert(cat89_game_validate(&copy) == CAT89_INVALID);
    assert(cat89_game_player(g, &s, &side) == CAT89_OK && side == 1);
    assert(cat89_game_player(g, NULL, &side) == CAT89_INVALID);
    assert(cat89_game_player(g, &s, NULL) == CAT89_INVALID);
    s.player = 7;
    assert(cat89_game_player(g, &s, &side) == CAT89_CALLBACK);
    s.player = 1;
    assert(cat89_game_actions(g, &s, NULL, 1, &n) == CAT89_INVALID);
    assert(cat89_game_actions(g, &s, a, 2, NULL) == CAT89_INVALID);
    assert(cat89_game_actions(g, &s, a, 1, &n) == CAT89_DOMAIN);
    assert(cat89_game_actions(g, &s, NULL, 0, &n) == CAT89_OK && n == 2);
    assert(cat89_game_actions(g, &s, a, 2, &n) == CAT89_OK && n == 2);
    assert(a[0] == 0 && a[1] == 1);
    assert(cat89_game_child(g, &s, 2, &out) == CAT89_DOMAIN && !out);
    assert(cat89_game_child(g, &s, 0, NULL) == CAT89_INVALID);
    assert(cat89_game_returns(g, &s, v, 2) == CAT89_DOMAIN);
    assert(cat89_game_search_evaluate(p, &s, v, 1) == CAT89_INVALID);
    assert(cat89_game_search_evaluate(p, &s, v, 2) == CAT89_OK);
    assert(v[0] == 0 && v[1] == 0);
    s.pile = 1;
    assert(cat89_game_child(g, &s, 1, &out) == CAT89_DOMAIN && !out);
    s.pile = 0;
    assert(cat89_game_actions(g, &s, NULL, 0, &n) == CAT89_OK && n == 0);
    assert(cat89_game_child(g, &s, 0, &out) == CAT89_DOMAIN && !out);
    assert(cat89_game_returns(g, &s, v, 2) == CAT89_OK);
    assert(v[0] == 1 && v[1] == -1);
    s.pile = 2;
    assert(cat89_game_search(p, NULL, NULL, &o, &r) == CAT89_INVALID);
    assert(cat89_game_search(p, cat89_game_search_native_alphabeta, NULL, NULL,
                             &r) == CAT89_INVALID);
    assert(cat89_game_search(p, cat89_game_search_native_alphabeta, NULL, &o,
                             NULL) == CAT89_INVALID);
    assert(cat89_game_search_native_alphabeta(f, p, &o, &r) == CAT89_INVALID);
    o.depth = 0;
    assert(cat89_game_search(p, cat89_game_search_native_alphabeta, NULL, &o,
                             &r) == CAT89_DOMAIN);
    o.depth = 129;
    assert(cat89_game_search(p, cat89_game_search_native_alphabeta, NULL, &o,
                             &r) == CAT89_DOMAIN);
    o.depth = 2;
    o.seed = 1;
    assert(cat89_game_search(p, cat89_game_search_native_alphabeta, NULL, &o,
                             &r) == CAT89_NOT_SUPPORTED);
    o.seed = 0;
    o.simulations = 1;
    assert(cat89_game_search(p, cat89_game_search_native_alphabeta, NULL, &o,
                             &r) == CAT89_NOT_SUPPORTED);
    o.simulations = 0;
    copy = *g;
    copy.zero_sum = 0;
    p->game = &copy;
    assert(cat89_game_search(p, cat89_game_search_native_alphabeta, NULL, &o,
                             &r) == CAT89_NOT_SUPPORTED);
    p->game = g;
    assert(f->live == 0);
    p->root = NULL;
}
int main(void)
{
    fixture f = {0, 0};
    cat89_game g = {NULL,    2,       2,      12,      -1,    1,      1,
                    initial, release, player, actions, child, returns};
    cat89_game_search_problem p;
    cat89_game_state *s;
    cat89_game_state *next;
    g.ctx = &f;
    memset(&p, 0, sizeof(p));
    p.game = &g;
    p.root = NULL;
    p.evaluate = eval;
    p.evaluate_ctx = &f;
    assert(cat89_game_validate(&g) == CAT89_OK);
    assert(g.initial(g.ctx, &s) == CAT89_OK);
    assert(cat89_game_child(&g, s, 1, &next) == CAT89_OK);
    assert(s->pile == 10 && next->pile == 8);
    g.release(g.ctx, next);
    g.release(g.ctx, s);
    assert(f.live == 0);
    test_contracts(&g, &p, &f);
    test_provider(&p, &f, cat89_game_search_native_alphabeta);
#ifdef CAT89_TEST_OPENSPIEL
    test_provider(&p, &f, cat89_game_search_openspiel_alphabeta);
    {
        cat89_game_state root = {1, 0};
        cat89_game_search_options o;
        cat89_game_search_result r;
        memset(&o, 0, sizeof(o));
        o.simulations = 32;
        o.seed = 7;
        p.root = &root;
        assert(cat89_game_search(&p, cat89_game_search_openspiel_mcts, NULL, &o,
                                 &r) == CAT89_OK);
        assert(r.action == 0 && r.has_value && !r.exact);
        assert(r.has_simulations && r.simulations >= 2 && r.simulations <= 32);
        o.mcts_puct = 1;
        o.mcts_exploration = 2.0;
        assert(cat89_game_search(&p, cat89_game_search_openspiel_mcts, NULL, &o,
                                 &r) == CAT89_OK);
        assert(r.action == 0 && r.has_simulations && r.simulations >= 2 &&
               r.simulations <= 32);
        assert(f.live == 0 && root.pile == 1);
    }
#endif
    return 0;
}
