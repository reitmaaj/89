#ifndef CAT89_GAME_PROGRAM_H
#define CAT89_GAME_PROGRAM_H
#include <cat89.h>
#include <cat89/finset_expr.h>
#include <cat89/game.h>

#ifdef __cplusplus
extern "C"
{
#endif

    /* Grounded deterministic finite-function games. Descriptors and all arrays
     * are immutable and borrowed until the program and all states are released.
     * Expressions use the existing typed finite DAG evaluator, with stored
     * fields as lookup tables and no input columns. A write targets a fixed
     * ground cell. Reads always refer to the predecessor. Postconditions refer
     * to the resulting state and filter admission. Invariants are assertions,
     * not implicit legality filters. This is a finite executable model, not an
     * enumeration of the reachable state space.
     */
    typedef struct cat89_game_program_expr
    {
        const cat89_expr_node *nodes;
        size_t node_count;
        const size_t *operands;
        size_t operand_count;
    } cat89_game_program_expr;

    typedef struct cat89_game_program_write
    {
        size_t field;
        size_t cell;
        const cat89_game_program_expr *value;
    } cat89_game_program_write;

    typedef struct cat89_game_program_action
    {
        size_t player;
        const cat89_game_program_expr *guard;
        const cat89_game_program_write *writes;
        size_t write_count;
        const cat89_game_program_expr *ensures;
    } cat89_game_program_action;

    typedef struct cat89_game_program_feature
    {
        const cat89_game_program_expr *when;
        double weight;
    } cat89_game_program_feature;

    typedef struct cat89_game_program_desc
    {
        const size_t *domains;
        size_t type_count;
        size_t bool_type;
        size_t player_type;
        const cat89_expr_table *fields;
        size_t field_count;
        const cat89_game_program_action *actions;
        size_t action_count;
        size_t max_length;
        const cat89_game_program_expr *controller;
        const cat89_game_program_expr *terminal;
        const cat89_game_program_expr *invariant;
        const cat89_game_program_expr *win[2];
        const cat89_game_program_feature *features;
        size_t feature_count;
        int terminal_no_actions; /* terminal if the controller has no legal move
                                  */
        const unsigned char
            *mutable_fields; /* NULL: all mutable; otherwise 0/1 */
    } cat89_game_program_desc;

    typedef struct cat89_game_program cat89_game_program;

    cat89_status cat89_game_program_new(const cat89_game_program_desc *,
                                        cat89_game_program **out);
    void cat89_game_program_release(cat89_game_program *program);

    /* Borrowed callback descriptor. States returned by the descriptor or
     * state_new must be released via game->release before releasing program. */
    const cat89_game *
    cat89_game_program_game(const cat89_game_program *program);
    size_t cat89_game_program_cells(const cat89_game_program *program);

    /* Import/export flat row-major field tables in declared order. Revision
     * counts committed plies; max_length is a checked model bound. */
    cat89_status cat89_game_program_state_new(cat89_game_program *program,
                                              const size_t *values,
                                              size_t count, size_t revision,
                                              cat89_game_state **out);
    cat89_status
    cat89_game_program_state_copy(const cat89_game_program *program,
                                  const cat89_game_state *state, size_t *values,
                                  size_t count, size_t *revision);

    /* Zero-sum normalized feature evaluation; can be passed directly as
     * a game search evaluator callback with program as the context. */
    cat89_status cat89_game_program_evaluate(void *program,
                                             const cat89_game_state *state,
                                             double *values, size_t count);

    /* Count legal action sequences of exactly depth plies, without evaluation.
     * A terminal state contributes zero at positive depth, one at depth zero.
     * The expanded budget counts states whose menus are examined (0 unlimited).
     * On budget exhaustion return NOT_FOUND, publish no partial count.
     * Depth above 16 is rejected. Outputs are zeroed on entry.
     */
    cat89_status cat89_game_program_perft(cat89_game_program *program,
                                          const cat89_game_state *state,
                                          size_t depth, size_t expanded_limit,
                                          size_t *leaves, size_t *expanded);

#ifdef __cplusplus
}
#endif
#endif
