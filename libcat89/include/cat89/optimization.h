#ifndef CAT89_OPTIMIZATION_H
#define CAT89_OPTIMIZATION_H

#include <cat89.h>

#ifdef __cplusplus
extern "C"
{
#endif

    /* Sparse linear and convex quadratic optimization, independent of
     * finite-domain constraints. Bounds carry explicit presence flags; absent
     * bounds are unbounded. Rows contain strictly increasing column indices
     * with nonzero finite coefficients. Builders copy data and do not mutate on
     * failure. */
    typedef struct cat89_opt_problem cat89_opt_problem;

    typedef struct cat89_opt_bounds
    {
        int has_lower;
        int has_upper;
        double lower;
        double upper;
    } cat89_opt_bounds;

    typedef struct cat89_opt_variable
    {
        cat89_opt_bounds bounds;
        double cost;
        int integral;
    } cat89_opt_variable;

    typedef struct cat89_opt_row
    {
        cat89_opt_bounds bounds;
        size_t count;
        const size_t *columns;
        const double *values;
    } cat89_opt_row;

    typedef enum cat89_opt_sense
    {
        CAT89_OPT_MINIMIZE = 0,
        CAT89_OPT_MAXIMIZE = 1
    } cat89_opt_sense;

    typedef enum cat89_opt_result
    {
        CAT89_OPT_UNKNOWN = 0,
        CAT89_OPT_OPTIMAL,
        CAT89_OPT_FEASIBLE,
        CAT89_OPT_INFEASIBLE,
        CAT89_OPT_UNBOUNDED,
        CAT89_OPT_INFEASIBLE_OR_UNBOUNDED
    } cat89_opt_result;

    /* Absolute witness tolerance, in original model units.
     * Zero time_limit_ms means no requested time limit.
     * A zero gap requests zero relative MIP gap. */
    typedef struct cat89_opt_options
    {
        double tolerance;
        double relative_gap;
        unsigned time_limit_ms;
    } cat89_opt_options;

    cat89_status cat89_opt_new(const cat89_allocator *allocator,
                               cat89_opt_sense sense, double offset,
                               cat89_opt_problem **out);
    void cat89_opt_release(cat89_opt_problem *problem);
    cat89_status cat89_opt_add_variable(cat89_opt_problem *problem,
                                        const cat89_opt_variable *variable,
                                        size_t *out);
    /* Set a diagonal Hessian coefficient q: objective adds q*x[i]^2/2.
     * For minimization q >= 0; for maximization q <= 0. Zero clears it.
     * Quadratic integer models are not supported by the HiGHS provider.
     * General convex quadratic forms can use factor rows and auxiliaries. */
    cat89_status cat89_opt_set_quadratic(cat89_opt_problem *problem, size_t i,
                                         double coefficient);
    /* Add a weighted square (weight/2)*(sum a_i*x_i + offset)^2 to
     * minimization, or subtract it for maximization. Weight must be positive
     * and finite. Introduces a continuous auxiliary column y and one equality
     * y - sum a_i*x_i = offset. Input columns must be strictly increasing;
     * coefficients must be finite and nonzero. On failure neither counts nor
     * output index change. Multiple factors represent any supplied PSD
     * factorization without accepting an unverified Hessian. */
    cat89_status cat89_opt_add_square(cat89_opt_problem *problem, size_t count,
                                      const size_t *columns,
                                      const double *values, double offset,
                                      double weight, size_t *out);
    cat89_status cat89_opt_quadratic_at(const cat89_opt_problem *problem,
                                        size_t i, double *out);
    /* Parametric updates retain the matrix sparsity and variable integrality.
     * Existing borrowed row coefficient arrays remain valid. */
    cat89_status cat89_opt_set_cost(cat89_opt_problem *problem, size_t i,
                                    double cost);
    cat89_status cat89_opt_set_variable_bounds(cat89_opt_problem *problem,
                                               size_t i,
                                               cat89_opt_bounds bounds);
    cat89_status cat89_opt_set_row_bounds(cat89_opt_problem *problem, size_t i,
                                          cat89_opt_bounds bounds);
    cat89_status cat89_opt_set_offset(cat89_opt_problem *problem,
                                      double offset);
    cat89_status cat89_opt_add_row(cat89_opt_problem *problem,
                                   const cat89_opt_row *row);
    size_t cat89_opt_variable_count(const cat89_opt_problem *problem);
    size_t cat89_opt_row_count(const cat89_opt_problem *problem);
    cat89_status cat89_opt_variable_at(const cat89_opt_problem *problem,
                                       size_t i, cat89_opt_variable *out);
    /* Borrowed row arrays remain valid until problem release. */
    cat89_status cat89_opt_row_at(const cat89_opt_problem *problem, size_t i,
                                  cat89_opt_row *out);
    cat89_status cat89_opt_objective(const cat89_opt_problem *problem,
                                     cat89_opt_sense *sense, double *offset);

    /* A valid complete primal witness yields a recomputed objective.
     * Infeasible or nonfinite witnesses return OK with valid=0.
     * A malformed API call returns INVALID. */
    cat89_status cat89_opt_validate(const cat89_opt_problem *problem,
                                    const double *x, size_t count,
                                    double tolerance, int *valid,
                                    double *objective);

    /* The provider writes a private complete assignment on OPTIMAL/FEASIBLE.
     * Other outcomes do not imply a primal witness. OPTIMAL and negative
     * conclusions are numerical provider claims, not exact certificates. */
    typedef cat89_status (*cat89_opt_solver)(void *ctx,
                                             const cat89_opt_problem *problem,
                                             const cat89_opt_options *options,
                                             double *x,
                                             cat89_opt_result *result);

    /* On error result is UNKNOWN. Caller assignment and objective are changed
     * only after independent validation of a feasible/optimal witness.
     * NULL options selects tolerance=1e-6, relative_gap=0, no time limit. */
    cat89_status cat89_opt_solve(const cat89_opt_problem *problem,
                                 cat89_opt_solver solver, void *ctx,
                                 const cat89_opt_options *options, double *x,
                                 size_t count, cat89_opt_result *result,
                                 double *objective);

#ifdef __cplusplus
}
#endif

#endif
