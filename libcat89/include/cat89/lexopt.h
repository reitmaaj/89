#ifndef CAT89_LEXOPT_H
#define CAT89_LEXOPT_H

#include <cat89.h>
#include <cat89/optimization.h>

#ifdef __cplusplus
extern "C"
{
#endif

    /* One sparse linear objective, ordered by explicit caller priority.
     * A degradation >= 0 permits that much absolute worsening from this
     * stage's attained optimum when solving subsequent stages.
     * Coefficients must be finite, nonzero and in strictly increasing
     * column order. Empty objectives are allowed. */
    typedef struct cat89_lexopt_stage
    {
        cat89_opt_sense sense;
        size_t count;
        const size_t *columns;
        const double *values;
        double degradation;
    } cat89_lexopt_stage;

    /* Solve the ordered objectives in succession, locking each earlier
     * objective with a linear row. The original model remains unchanged.
     * Its objective is ignored; any quadratic terms cause NOT_SUPPORTED.
     * At least one stage is required. The options apply per solve, not
     * globally; a nonzero relative MIP gap is rejected.
     *
     * Only when all stages report OPTIMAL does this publish x and the
     * attained stage optima (one per stage). The final x may degrade
     * earlier objectives within the given margins and solver tolerance.
     * Nonoptimal stage outcomes are returned unchanged in result;
     * completed reports how many earlier stages reported OPTIMAL.
     * No global lexicographic optimality is claimed on incomplete runs.
     * Operational failure sets result=UNKNOWN and leaves x/optima intact.
     * The provider must accept the changing row structure; a persistent
     * fixed-structure session is not suitable without a reset wrapper. */
    cat89_status
    cat89_lexopt_solve(const cat89_opt_problem *constraints, size_t stages,
                       const cat89_lexopt_stage *stage, cat89_opt_solver solver,
                       void *ctx, const cat89_opt_options *options,
                       const cat89_allocator *allocator, double *x,
                       size_t count, double *optima, size_t optima_count,
                       size_t *completed, cat89_opt_result *result);

#ifdef __cplusplus
}
#endif

#endif
