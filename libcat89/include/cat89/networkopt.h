#ifndef CAT89_NETWORKOPT_H
#define CAT89_NETWORKOPT_H

#include <cat89.h>
#include <cat89/optimization.h>

#ifdef __cplusplus
extern "C"
{
#endif

    /* Minimum-cost directed flow. One variable per arc, in input order.
     * Each node requires incoming minus outgoing = balance[node].
     * Negative balance supplies flow; positive balance demands it.
     * Bounds must include a nonnegative lower bound. Parallel arcs and
     * self-loops are permitted; a self-loop has no balance contribution.
     * An integral arc requests an integer flow variable. */
    typedef struct cat89_networkopt_arc
    {
        size_t tail;
        size_t head;
        cat89_opt_variable flow;
    } cat89_networkopt_arc;

    cat89_status cat89_networkopt_model(size_t nodes, const double *balance,
                                        size_t arcs,
                                        const cat89_networkopt_arc *arc,
                                        const cat89_allocator *allocator,
                                        cat89_opt_problem **out);

    /* Minimum-cost injective assignment: every left item chooses exactly
     * one allowed edge, each right item at most one. Parallel choices are
     * permitted. The first edges variables correspond to input edges;
     * remaining variables are internal sink flows. No forbidden-edge
     * sentinel or dense cost matrix is required. */
    typedef struct cat89_networkopt_choice
    {
        size_t left;
        size_t right;
        double cost;
    } cat89_networkopt_choice;

    cat89_status
    cat89_networkopt_assignment(size_t left, size_t right, size_t edges,
                                const cat89_networkopt_choice *choice,
                                const cat89_allocator *allocator,
                                cat89_opt_problem **out);

#ifdef __cplusplus
}
#endif

#endif
