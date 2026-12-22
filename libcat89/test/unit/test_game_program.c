#include "cat89.h"
#include "cat89/finset_expr.h"
#include "cat89/game.h"
#include "cat89/game_search.h"
#include <assert.h>
#include <cat89/game_program.h>
#include <cat89/game_search_native.h>
#include <string.h>

static const unsigned char mutable_fields[] = {1, 0, 0};
static const size_t domains[] = {2, 2, 3};
static const size_t operands[] = {0, 1};
static const size_t one[] = {1};
static const size_t zero[] = {0};
static const cat89_expr_table fields[] = {
    {2, NULL, 0, zero, 1}, {1, NULL, 0, zero, 1}, {0, NULL, 0, one, 1}};
static const cat89_expr_node truth_nodes[] = {{CAT89_EXPR_CONST, 0, 0, 0, 1}};
static const cat89_expr_node false_nodes[] = {{CAT89_EXPR_CONST, 0, 0, 0, 0}};
static const cat89_expr_node controller_nodes[] = {
    {CAT89_EXPR_LOOKUP, 1, 0, 0, 1}};
static const cat89_expr_node winner_nodes[] = {{CAT89_EXPR_LOOKUP, 2, 0, 0, 0},
                                               {CAT89_EXPR_CONST, 2, 0, 0, 1},
                                               {CAT89_EXPR_EQ, 0, 0, 2, 0}};
static const cat89_expr_node terminal_nodes[] = {
    {CAT89_EXPR_LOOKUP, 2, 0, 0, 0},
    {CAT89_EXPR_CONST, 2, 0, 0, 0},
    {CAT89_EXPR_EQ, 0, 0, 2, 0},
    {CAT89_EXPR_NOT, 0, 0, 1, 0}};
/* NOT uses operand index 2, not the first EQ input. */
static const size_t terminal_args[] = {0, 1, 2};
static const cat89_expr_node terminal_fixed[] = {
    {CAT89_EXPR_LOOKUP, 2, 0, 0, 0},
    {CAT89_EXPR_CONST, 2, 0, 0, 0},
    {CAT89_EXPR_EQ, 0, 0, 2, 0},
    {CAT89_EXPR_NOT, 0, 2, 1, 0}};
static const cat89_expr_node one_nodes[] = {{CAT89_EXPR_CONST, 2, 0, 0, 1}};
static const cat89_expr_node two_nodes[] = {{CAT89_EXPR_CONST, 2, 0, 0, 2}};
static const cat89_game_program_expr truth = {truth_nodes, 1, NULL, 0};
static const cat89_game_program_expr falsity = {false_nodes, 1, NULL, 0};
static const cat89_game_program_expr controller = {controller_nodes, 1, NULL,
                                                   0};
static const cat89_game_program_expr winner = {winner_nodes, 3, operands, 2};
static const cat89_game_program_expr terminal = {terminal_fixed, 4,
                                                 terminal_args, 3};
static const cat89_game_program_expr to_one = {one_nodes, 1, NULL, 0};
static const cat89_game_program_expr to_two = {two_nodes, 1, NULL, 0};
static const cat89_game_program_write writes_one[] = {{0, 0, &to_one}};
static const cat89_game_program_write writes_two[] = {{0, 0, &to_two}};
static const cat89_game_program_action moves[] = {
    {0, &truth, writes_one, 1, &winner},
    {0, &truth, writes_two, 1, &winner},
    {0, &truth, writes_two, 1, NULL}};
static const cat89_game_program_feature features[] = {{&truth, 2.0}};
static const cat89_game_program_desc descriptor = {domains,
                                                   3,
                                                   0,
                                                   1,
                                                   fields,
                                                   3,
                                                   moves,
                                                   3,
                                                   1,
                                                   &controller,
                                                   &terminal,
                                                   NULL,
                                                   {&winner, &falsity},
                                                   features,
                                                   1,
                                                   0,
                                                   mutable_fields};

int main(void)
{
    cat89_game_program *p;
    cat89_game_program_desc d;
    const cat89_game *g;
    cat89_game_state *root, *next;
    cat89_game_action legal[3];
    size_t n, v[3], rev, expanded;
    double score[2];
    cat89_game_search_problem problem;
    cat89_game_search_options opts;
    cat89_game_search_result result;
    (void)terminal_nodes;
    assert(cat89_game_program_new(&descriptor, &p) == CAT89_OK);
    g = cat89_game_program_game(p);
    assert(g && cat89_game_program_cells(p) == 3);
    assert(g->initial(g->ctx, &root) == CAT89_OK);
    assert(cat89_game_actions(g, root, legal, 3, &n) == CAT89_OK);
    assert(n == 2 && legal[0] == 0 && legal[1] == 2);
    assert(cat89_game_program_perft(p, root, 0, 0, &n, &expanded) == CAT89_OK);
    assert(n == 1 && expanded == 0);
    assert(cat89_game_program_perft(p, root, 1, 0, &n, &expanded) == CAT89_OK);
    assert(n == 2 && expanded == 1);
    assert(cat89_game_program_perft(p, root, 2, 0, &n, &expanded) == CAT89_OK);
    assert(n == 0 && expanded == 3);
    assert(cat89_game_program_perft(p, root, 2, 1, &n, &expanded) ==
           CAT89_NOT_FOUND);
    assert(n == 0 && expanded == 0);
    assert(cat89_game_child(g, root, 1, &next) == CAT89_DOMAIN && !next);
    assert(cat89_game_child(g, root, 0, &next) == CAT89_OK);
    assert(cat89_game_program_state_copy(p, next, v, 3, &rev) == CAT89_OK);
    assert(v[0] == 1 && rev == 1);
    assert(cat89_game_returns(g, next, score, 2) == CAT89_OK && score[0] == 1);
    g->release(g->ctx, next);
    assert(cat89_game_program_state_copy(p, root, v, 3, &rev) == CAT89_OK);
    assert(v[0] == 0 && rev == 0);
    assert(cat89_game_program_evaluate(p, root, score, 2) == CAT89_OK);
    assert(score[0] > 0.66 && score[0] < 0.67);
    memset(&problem, 0, sizeof(problem));
    problem.game = g;
    problem.root = root;
    problem.evaluate = cat89_game_program_evaluate;
    problem.evaluate_ctx = p;
    memset(&opts, 0, sizeof(opts));
    opts.depth = 1;
    assert(cat89_game_search(&problem, cat89_game_search_native_alphabeta, NULL,
                             &opts, &result) == CAT89_OK);
    assert(result.action == 0 && result.value == 1 && result.exact);
    v[0] = 3;
    assert(cat89_game_program_state_new(p, v, 3, 0, &next) == CAT89_DOMAIN);
    assert(!next);
    v[0] = 0;
    v[1] = 1;
    assert(cat89_game_program_state_new(p, v, 3, 0, &next) == CAT89_DOMAIN);
    v[1] = 0;
    assert(cat89_game_program_state_new(p, v, 3, 0, &next) == CAT89_OK);
    g->release(g->ctx, next);
    g->release(g->ctx, root);
    cat89_game_program_release(p);
    d = descriptor;
    d.terminal = &falsity;
    d.terminal_no_actions = 1;
    {
        cat89_game_program_action blocked = moves[1];
        size_t actor;
        d.actions = &blocked;
        d.action_count = 1;
        d.max_length = 2;
        assert(cat89_game_program_new(&d, &p) == CAT89_OK);
        g = cat89_game_program_game(p);
        assert(g->initial(g->ctx, &root) == CAT89_OK);
        assert(cat89_game_player(g, root, &actor) == CAT89_OK && actor == 2);
        assert(cat89_game_actions(g, root, NULL, 0, &n) == CAT89_OK && n == 0);
        assert(cat89_game_returns(g, root, score, 2) == CAT89_OK &&
               score[0] == 0);
        g->release(g->ctx, root);
        cat89_game_program_release(p);
    }
    d = descriptor;
    d.controller = &truth;
    assert(cat89_game_program_new(&d, &p) == CAT89_DOMAIN && !p);
    return 0;
}
