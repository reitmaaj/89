#ifndef CAT89_SOLVER_HIGHS_H
#define CAT89_SOLVER_HIGHS_H

#include <cat89.h>
#include <cat89/optimization.h>

#ifdef __cplusplus
extern "C"
{
#endif

    /* Optional HiGHS LP/MILP provider. ctx must be NULL.
     * No external solver types enter this public header. */
    cat89_status cat89_solver_highs_run(void *ctx,
                                        const cat89_opt_problem *problem,
                                        const cat89_opt_options *options,
                                        double *x, cat89_opt_result *result);

    /* Provider-specific numerical diagnostics. Dual arrays, when requested,
     * contain reduced costs and row duals in HiGHS's objective convention.
     * No exact certificate is implied. A MIP solution has no LP duals.
     * The bound/gap are provider reports, not independently verified. */
    typedef struct cat89_solver_highs_info
    {
        int has_dual;
        int has_bound;
        int has_gap;
        double bound;
        double relative_gap;
        int time_limit;
    } cat89_solver_highs_info;

    /* Optional complete feasible primal warm start. A NULL start with count
     * zero disables it. A non-NULL start must match the column count.
     * Optional dual buffers must match dimensions; absent buffers use NULL
     * and zero count. Outputs remain unchanged on operational failure except
     * result=UNKNOWN and zeroed info. Dual buffers change only on has_dual.
     * This is a fresh-context warm start, not persistent basis reuse. */
    cat89_status cat89_solver_highs_solve(
        const cat89_opt_problem *problem, const cat89_opt_options *options,
        const double *start, size_t start_count, double *x, size_t count,
        cat89_opt_result *result, double *objective, double *column_dual,
        size_t column_count, double *row_dual, size_t row_count,
        cat89_solver_highs_info *info);

    /* Persistent solver context for repeated fixed-structure optimization.
     * The first nonempty solve loads the model. Subsequent solves may change
     * costs, offset, and column/row bounds, but not matrix coefficients,
     * dimensions, integrality, sense or Hessian. Structural mismatch returns
     * DOMAIN; reset explicitly to load a different structure. Operational
     * provider failures discard the loaded model. No concurrent use.
     * HiGHS may reuse its LP basis; reuse is not guaranteed for every solve.
     * Use session_run as the solver argument to cat89_opt_solve. */
    typedef struct cat89_solver_highs_session cat89_solver_highs_session;

    cat89_status
    cat89_solver_highs_session_new(cat89_solver_highs_session **out);
    void cat89_solver_highs_session_reset(cat89_solver_highs_session *session);
    void
    cat89_solver_highs_session_release(cat89_solver_highs_session *session);
    cat89_status
    cat89_solver_highs_session_run(void *ctx, const cat89_opt_problem *problem,
                                   const cat89_opt_options *options, double *x,
                                   cat89_opt_result *result);

#ifdef __cplusplus
}
#endif

#endif
