#ifndef CAT89_FINSET_QUERY_H
#define CAT89_FINSET_QUERY_H

#include <cat89.h>
#include <cat89/constraint.h>

#ifdef __cplusplus
extern "C"
{
#endif

    /* Exact FinSet factorization queries, with a caller-selected solver.
     *
     * right: given g:B->C and h:A->C, find f:A->B such that g o f = h.
     * left: given f:A->B and h:A->C, find g:B->C such that g o f = h.
     *
     * SAT returns an owned morphism, independently checked against the
     * original equation. UNSAT rules out all functions of the required
     * finite type, provided the chosen solver satisfies its contract.
     * UNKNOWN makes no such claim. On all other outcomes *out_mor is NULL.
     * The caller supplies optional limits and allocation policy.
     */
    cat89_status cat89_finset_query_right(
        cat89_category *category, cat89_mor *g, cat89_mor *h,
        cat89_constraint_solver solver, void *solver_ctx,
        const cat89_constraint_options *options,
        const cat89_allocator *allocator, cat89_constraint_result *out_result,
        cat89_mor **out_mor);

    cat89_status cat89_finset_query_left(
        cat89_category *category, cat89_mor *f, cat89_mor *h,
        cat89_constraint_solver solver, void *solver_ctx,
        const cat89_constraint_options *options,
        const cat89_allocator *allocator, cat89_constraint_result *out_result,
        cat89_mor **out_mor);

#ifdef __cplusplus
}
#endif

#endif
