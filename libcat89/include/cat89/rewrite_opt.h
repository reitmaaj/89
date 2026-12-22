#ifndef CAT89_REWRITE_OPT_H
#define CAT89_REWRITE_OPT_H

#include <cat89.h>
#include <cat89/optimization.h>
#include <cat89/rewriting.h>

#ifdef __cplusplus
extern "C"
{
#endif

    /* Maximum-weight parallel-independent subset of monic DPO candidates on
     * one host. Variable i denotes admission of candidate i. Each candidate
     * must be individually admissible; malformed/dangling candidates fail
     * construction, never silently disappear. Additional sparse rows express
     * resource budgets or application-specific conflicts over those variables.
     * Pairwise delete-use conflicts are derived from actual matches.
     * This constructs a selection model; it does not apply the rewrites. */
    cat89_status cat89_rewrite_opt_model(
        cat89_category *category, size_t count,
        const cat89_rewriting_candidate *candidates, const double *weights,
        size_t extra_count, const cat89_opt_row *extra,
        const cat89_allocator *allocator, cat89_opt_problem **out);

#ifdef __cplusplus
}
#endif

#endif
