#ifndef CAT89_SOLVER_Z3_H
#define CAT89_SOLVER_Z3_H

#include <cat89.h>
#include <cat89/constraint.h>

#ifdef __cplusplus
extern "C"
{
#endif

    /* Optional Z3 adapter for finite-domain problems. No Z3 declarations enter
     * this public header. Each solve creates and destroys an independent Z3
     * context. work_limit maps to Z3 rlimit, timeout_ms to its solver timeout.
     * A limit greater than UINT_MAX is unsupported. Z3 resource management
     * is independent of the problem's allocator.
     */
    cat89_status cat89_solver_z3_run(void *ctx,
                                     const cat89_constraint_problem *problem,
                                     const cat89_constraint_options *options,
                                     size_t *assignment,
                                     cat89_constraint_result *out);

#ifdef __cplusplus
}
#endif

#endif
