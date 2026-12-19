#ifndef CAT89_CONSTRAINT_H
#define CAT89_CONSTRAINT_H

#include <cat89.h>

#ifdef __cplusplus
extern "C"
{
#endif

    /* Finite-domain constraint problems. Variables range over [0, domain).
     * A zero domain is permitted and makes the problem unsatisfiable.
     * The builder owns copies of all relations. Do not mutate it during solve.
     */
    typedef struct cat89_constraint_problem cat89_constraint_problem;

    typedef enum cat89_constraint_kind
    {
        CAT89_CONSTRAINT_EQUAL = 0,
        CAT89_CONSTRAINT_UNEQUAL = 1,
        CAT89_CONSTRAINT_TABLE = 2
    } cat89_constraint_kind;

    /* Borrowed view, invalidated by mutation or destruction of the problem.
     * TABLE contains rows allowed assignments to the listed variables, stored
     * row-major. Zero rows forbids every assignment. A zero-arity table with
     * at least one row accepts the empty tuple. Equal/unequal have arity 2.
     */
    typedef struct cat89_constraint_relation
    {
        cat89_constraint_kind kind;
        size_t arity;
        size_t rows;
        const size_t *variables;
        const size_t *values;
    } cat89_constraint_relation;

    cat89_status cat89_constraint_new(const cat89_allocator *allocator,
                                      cat89_constraint_problem **out);
    void cat89_constraint_release(cat89_constraint_problem *problem);

    cat89_status cat89_constraint_variable(cat89_constraint_problem *problem,
                                           size_t domain, size_t *out_variable);
    cat89_status cat89_constraint_equal(cat89_constraint_problem *problem,
                                        size_t a, size_t b);
    cat89_status cat89_constraint_unequal(cat89_constraint_problem *problem,
                                          size_t a, size_t b);
    cat89_status cat89_constraint_table(cat89_constraint_problem *problem,
                                        size_t arity, const size_t *variables,
                                        size_t rows, const size_t *values);
    size_t
    cat89_constraint_variable_count(const cat89_constraint_problem *problem);
    size_t
    cat89_constraint_relation_count(const cat89_constraint_problem *problem);
    cat89_status
    cat89_constraint_domain(const cat89_constraint_problem *problem,
                            size_t variable, size_t *out);
    cat89_status
    cat89_constraint_relation_at(const cat89_constraint_problem *problem,
                                 size_t index, cat89_constraint_relation *out);

    /* Independently check a complete assignment. Out-of-domain values are
     * invalid assignments, not malformed API calls. */
    cat89_status
    cat89_constraint_validate(const cat89_constraint_problem *problem,
                              const size_t *assignment, size_t count,
                              int *out_valid);

    typedef enum cat89_constraint_result
    {
        CAT89_CONSTRAINT_UNKNOWN = 0,
        CAT89_CONSTRAINT_SAT = 1,
        CAT89_CONSTRAINT_UNSAT = 2
    } cat89_constraint_result;

    /* Zero means no requested limit. Work units are provider-specific.
     * A provider unable to honor a requested limit returns NOT_SUPPORTED.
     * Reaching a limit without establishing a conclusion returns UNKNOWN.
     */
    typedef struct cat89_constraint_options
    {
        size_t work_limit;
        unsigned timeout_ms;
    } cat89_constraint_options;

    /* Provider receives a private output buffer with variable_count entries.
     * SAT requires a complete assignment; UNSAT requires exhaustive proof
     * for this finite problem; UNKNOWN makes neither claim.
     */
    typedef cat89_status (*cat89_constraint_solver)(
        void *ctx, const cat89_constraint_problem *problem,
        const cat89_constraint_options *options, size_t *assignment,
        cat89_constraint_result *out_result);

    /* Dispatch and independently validate SAT witnesses. The caller's
     * assignment is unchanged except on a successful SAT result. On any
     * operational error out_result is UNKNOWN. A NULL options pointer means
     * no limits. The solver must not mutate the problem.
     */
    cat89_status cat89_constraint_solve(const cat89_constraint_problem *problem,
                                        cat89_constraint_solver solver,
                                        void *ctx,
                                        const cat89_constraint_options *options,
                                        size_t *assignment, size_t count,
                                        cat89_constraint_result *out_result);

#ifdef __cplusplus
}
#endif

#endif
