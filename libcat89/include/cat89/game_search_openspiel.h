#ifndef CAT89_GAME_SEARCH_OPENSPIEL_H
#define CAT89_GAME_SEARCH_OPENSPIEL_H
#include <cat89.h>
#include <cat89/game_search.h>
#ifdef __cplusplus
extern "C"
{
#endif
    /* Optional OpenSpiel providers. ctx must be NULL. Alpha-beta supports
     * depth 1..128; MCTS supports simulation budgets and seed. Neither
     * currently supports a mandatory node limit. */
    cat89_status cat89_game_search_openspiel_alphabeta(
        void *ctx, const cat89_game_search_problem *,
        const cat89_game_search_options *, cat89_game_search_result *);
    cat89_status cat89_game_search_openspiel_mcts(
        void *ctx, const cat89_game_search_problem *,
        const cat89_game_search_options *, cat89_game_search_result *);
#ifdef __cplusplus
}
#endif
#endif
