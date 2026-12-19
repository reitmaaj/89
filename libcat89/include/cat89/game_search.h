#ifndef CAT89_GAME_SEARCH_H
#define CAT89_GAME_SEARCH_H

#include <cat89.h>
#include <cat89/game.h>

#ifdef __cplusplus
extern "C"
{
#endif

    typedef cat89_status (*cat89_game_search_evaluator)(
        void *ctx, const cat89_game_state *state, double *values, size_t count);

    /* Fill probabilities in the order of the supplied legal action IDs.
     * Optional; absent prior means uniform. Values must sum to one. */
    typedef cat89_status (*cat89_game_search_prior_fn)(
        void *ctx, const cat89_game_state *state,
        const cat89_game_action *actions, size_t count, double *probabilities);

    typedef struct cat89_game_search_problem
    {
        const cat89_game *game;
        const cat89_game_state *root;
        cat89_game_search_evaluator evaluate;
        void *evaluate_ctx;
        cat89_game_search_prior_fn prior;
        void *prior_ctx;
    } cat89_game_search_problem;

    /* Zero means unspecified for a budget. A provider must reject a nonzero
     * unsupported budget. Depth counts individual actions, not full turns.
     * V1 searches from the current player's perspective.
     */
    typedef struct cat89_game_search_options
    {
        size_t depth;
        size_t simulations;
        size_t node_limit;
        size_t seed;
        int mcts_puct;           /* 0 UCT, 1 PUCT */
        double mcts_exploration; /* 0 selects sqrt(2); positive otherwise */
    } cat89_game_search_options;

    typedef struct cat89_game_search_result
    {
        cat89_game_action action;
        double value;
        int exact;
        int has_value;
        int has_nodes;
        size_t nodes;
        int has_simulations;
        size_t simulations;
    } cat89_game_search_result;

    typedef cat89_status (*cat89_game_search_solver)(
        void *ctx, const cat89_game_search_problem *,
        const cat89_game_search_options *, cat89_game_search_result *);

    cat89_status cat89_game_search(const cat89_game_search_problem *problem,
                                   cat89_game_search_solver solver, void *ctx,
                                   const cat89_game_search_options *options,
                                   cat89_game_search_result *result);

    /* Evaluate nonterminal state; require finite values in the utility range.
     */
    cat89_status
    cat89_game_search_evaluate(const cat89_game_search_problem *problem,
                               const cat89_game_state *state, double *values,
                               size_t count);

    /* Validates and computes a distribution over an already enumerated legal
     * action list. No implicit renormalization of malformed priors. */
    cat89_status cat89_game_search_prior(
        const cat89_game_search_problem *problem, const cat89_game_state *state,
        const cat89_game_action *actions, size_t count, double *probabilities);

#ifdef __cplusplus
}
#endif
#endif
