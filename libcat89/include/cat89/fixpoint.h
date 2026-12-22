#ifndef CAT89_FIXPOINT_H
#define CAT89_FIXPOINT_H

#include <cat89.h>

#ifdef __cplusplus
extern "C"
{
#endif

    /* Iteration in a fixed hom-set. step returns an owned morphism with the
     * same endpoints. If the hom-set is ordered and seed is bottom (top),
     * a monotone step computes the least (greatest) fixed point.
     *
     * CAT89_NOT_FOUND means the step budget expired, NOT that no fixed point
     * exists. Zero budget performs no steps. No partial result is returned.
     * Equality and monotonicity are not assumptions of the category core. */
    typedef cat89_status (*cat89_fixpoint_step)(void *ctx, cat89_mor *current,
                                                cat89_mor **out);

    cat89_status cat89_fixpoint_iterate(cat89_category *category,
                                        const cat89_eq *eq, cat89_mor *seed,
                                        cat89_fixpoint_step step, void *ctx,
                                        size_t budget, cat89_mor **out,
                                        size_t *out_steps);

#ifdef __cplusplus
}
#endif

#endif /* CAT89_FIXPOINT_H */
