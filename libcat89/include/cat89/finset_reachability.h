#ifndef CAT89_FINSET_REACHABILITY_H
#define CAT89_FINSET_REACHABILITY_H

#include <cat89.h>

#ifdef __cplusplus
extern "C"
{
#endif

    /* Indexed least fixed point for the finite relation X <- E -> X.
     * For seed S and enabled edges P, compute
     * R = S union exists_source(P intersect target^* R).
     * Distances are first-discovery ranks, or (size_t)-1 if unreachable.
     * This is a separate capability, not a change to the category core.
     * The immutable span legs are copied; the category is retained.
     * Mutable cache: do not use one instance concurrently. */
    typedef struct cat89_finset_reachability cat89_finset_reachability;

    cat89_status cat89_finset_reachability_new(cat89_category *category,
                                               const cat89_mor *source,
                                               const cat89_mor *target,
                                               const cat89_allocator *allocator,
                                               cat89_finset_reachability **out);

    /* Family-indexed closure on F x X with the same enabled-edge
     * predicate for every fibre. The product span id_F x (s,t) is implicit:
     * no F x E morphisms or incidence index are constructed.
     * The seed and result use row-major F x X order. Storage O(E + F*X + X).
     * An empty family is valid. The ordinary constructor has one fibre. */
    cat89_status cat89_finset_reachability_new_family(
        cat89_category *category, const cat89_obj *family,
        const cat89_mor *source, const cat89_mor *target,
        const cat89_allocator *allocator, cat89_finset_reachability **out);

    void cat89_finset_reachability_release(cat89_finset_reachability *reach);

    /* seed: F x X -> [2] (X for the ordinary constructor),
     * enabled: E -> [2]. Caller owns output buffer.
     * Exact length = |F|*|X|. NULL accepted for empty output.
     * Unchanged inputs reuse the previous solution; additions to enabled
     * edges propagate decreases; deletions recompute all fibres and seed
     * changes recompute only the affected fibres.
     * All validation precedes mutation of cached semantic state. */
    cat89_status cat89_finset_reachability_update(
        cat89_finset_reachability *reach, const cat89_mor *seed,
        const cat89_mor *enabled, size_t *distance, size_t length);

#ifdef __cplusplus
}
#endif

#endif
