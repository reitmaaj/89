#ifndef CAT89_ACSET_QUERY_H
#define CAT89_ACSET_QUERY_H

#include <cat89.h>
#include <cat89/constraint.h>

#ifdef __cplusplus
extern "C"
{
#endif

    /* Find a natural transformation between instances of the same schema.
     * If injective != 0, require injective components at every sort.
     * SAT returns an owned, independently validated instance morphism.
     * UNSAT applies to all maps of these finite carriers under the stated
     * injectivity restriction; UNKNOWN does not establish nonexistence.
     */
    cat89_status
    cat89_acset_query_match(cat89_category *category, const cat89_obj *source,
                            const cat89_obj *target, int injective,
                            cat89_constraint_solver solver, void *solver_ctx,
                            const cat89_constraint_options *options,
                            const cat89_allocator *allocator,
                            cat89_constraint_result *result, cat89_mor **out);

#ifdef __cplusplus
}
#endif

#endif
