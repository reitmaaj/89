#ifndef CAT89_SOLVER_NATIVE_H
#define CAT89_SOLVER_NATIVE_H

#include <cat89.h>
#include <cat89/constraint.h>

#ifdef __cplusplus
extern "C"
{
#endif

    /* Exhaustive finite-domain reference solver. Work limit counts tested
     * complete assignments. Timeout is unsupported (strict C89 portability).
     * Use through cat89_constraint_solve for independent witness validation.
     */
    cat89_status
    cat89_solver_native_run(void *ctx, const cat89_constraint_problem *problem,
                            const cat89_constraint_options *options,
                            size_t *assignment, cat89_constraint_result *out);

#ifdef __cplusplus
}
#endif

#endif
