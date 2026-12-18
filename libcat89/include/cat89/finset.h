#ifndef CAT89_FINSET_H
#define CAT89_FINSET_H

/* Finite ordinals and total functions. No global enumeration. */
#include <cat89.h>
#include <cat89/predicate.h>
#include <cat89/pullback.h>
#include <cat89/symmetric.h>

#ifdef __cplusplus
extern "C"
{
#endif

    cat89_status cat89_finset_category_new(const cat89_allocator *allocator,
                                           cat89_category **out_category,
                                           cat89_eq **out_eq);

    /* Recognize the concrete backend without inspecting foreign contexts. */
    int cat89_finset_is_category(const cat89_category *category);

    /* Borrowed interned object, valid for the category lifetime. */
    cat89_status cat89_finset_obj(cat89_category *category, size_t cardinality,
                                  const cat89_obj **out_obj);

    /* Copies exactly length indices. Length must equal the domain cardinality.
     * Each index must be smaller than the codomain cardinality. */
    cat89_status cat89_finset_mor(cat89_category *category,
                                  const cat89_obj *dom, const cat89_obj *cod,
                                  const size_t *mapping, size_t length,
                                  cat89_mor **out_mor);

    cat89_status cat89_finset_cardinality(const cat89_category *category,
                                          const cat89_obj *obj,
                                          size_t *out_size);

    cat89_status cat89_finset_apply(const cat89_category *category,
                                    const cat89_mor *mor, size_t index,
                                    size_t *out_index);

    /* Copy a complete function into caller storage; no borrowed payload.
     * Length must equal the domain cardinality. Empty functions accept NULL. */
    cat89_status cat89_finset_copy(const cat89_category *category,
                                   const cat89_mor *mor, size_t *out,
                                   size_t length);

    /* Direct finite-set pullbacks; no enumeration of the ambient category. */
    cat89_status cat89_finset_pullback_new(cat89_category *category,
                                           const cat89_allocator *allocator,
                                           cat89_pullback **out);

    /* Cartesian tensor using row-major finite ordinals and singleton unit. */
    cat89_status cat89_finset_cartesian_new(cat89_category *category,
                                            const cat89_allocator *allocator,
                                            cat89_symmetric **out);

    /* Boolean predicates are characteristic functions X -> [2]. */
    cat89_status cat89_finset_predicate_new(cat89_category *category,
                                            const cat89_allocator *allocator,
                                            cat89_predicate_doctrine **out);

#ifdef __cplusplus
}
#endif

#endif /* CAT89_FINSET_H */
