#ifndef CAT89_GAME_H
#define CAT89_GAME_H

#include <cat89.h>

#ifdef __cplusplus
extern "C"
{
#endif

    /* V1: finite, sequential, deterministic, perfect-information games with
     * terminal rewards. States are immutable; the caller owns the model/context
     * for the duration of all operations. Each successful initial/child
     * callback returns one owned state, released by release. Errors return
     * NULL. Legal actions are strictly increasing IDs in [0, action_count). A
     * terminal state reports player == player_count and no legal actions. A
     * nonterminal state reports a valid player and at least one action. The
     * enumeration callback supports a NULL buffer with capacity zero to obtain
     * the count, and must not write past capacity.
     */
    typedef struct cat89_game_state cat89_game_state;
    typedef size_t cat89_game_action;

    typedef struct cat89_game
    {
        void *ctx;
        size_t player_count;
        size_t action_count;
        size_t max_length;
        double min_utility;
        double max_utility;
        int zero_sum;
        cat89_status (*initial)(void *, cat89_game_state **);
        void (*release)(void *, cat89_game_state *);
        cat89_status (*player)(void *, const cat89_game_state *, size_t *);
        cat89_status (*actions)(void *, const cat89_game_state *,
                                cat89_game_action *, size_t, size_t *);
        cat89_status (*child)(void *, const cat89_game_state *,
                              cat89_game_action, cat89_game_state **);
        cat89_status (*returns)(void *, const cat89_game_state *, double *,
                                size_t);
    } cat89_game;

    cat89_status cat89_game_validate(const cat89_game *game);
    cat89_status cat89_game_player(const cat89_game *game,
                                   const cat89_game_state *state,
                                   size_t *player);
    cat89_status cat89_game_actions(const cat89_game *game,
                                    const cat89_game_state *state,
                                    cat89_game_action *actions, size_t capacity,
                                    size_t *count);
    cat89_status cat89_game_child(const cat89_game *game,
                                  const cat89_game_state *state,
                                  cat89_game_action action,
                                  cat89_game_state **out);
    cat89_status cat89_game_returns(const cat89_game *game,
                                    const cat89_game_state *state,
                                    double *values, size_t count);

#ifdef __cplusplus
}
#endif
#endif
