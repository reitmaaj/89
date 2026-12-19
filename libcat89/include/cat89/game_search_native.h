#ifndef CAT89_GAME_SEARCH_NATIVE_H
#define CAT89_GAME_SEARCH_NATIVE_H
#include <cat89.h>
#include <cat89/game_search.h>
#ifdef __cplusplus
extern "C"
{
#endif
    /* Depth-limited alpha-beta. ctx must be NULL. Node limit unsupported.
     * The depth limit must be in [1,128]. */
    cat89_status cat89_game_search_native_alphabeta(
        void *ctx, const cat89_game_search_problem *,
        const cat89_game_search_options *, cat89_game_search_result *);
#ifdef __cplusplus
}
#endif
#endif
