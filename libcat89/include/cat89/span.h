#ifndef CAT89_SPAN_H
#define CAT89_SPAN_H

#include <cat89.h>

#ifdef __cplusplus
extern "C"
{
#endif

    /* The ordinary category of isomorphism classes of finite-set spans.
     * Objects are the base FinSet's objects (borrowed); morphisms are sparse
     * natural-number matrices. Witness identities are deliberately quotiented.
     * Multiplicity arithmetic is exact within unsigned long, with overflow
     * reported as CAT89_NOMEM. */
    cat89_status cat89_span_category_new(cat89_category *finset,
                                         const cat89_allocator *allocator,
                                         cat89_category **out_category,
                                         cat89_eq **out_eq);

    /* Build the class of S -> A, S -> B from two base functions. */
    cat89_status cat89_span_mor_new(cat89_category *category,
                                    const cat89_mor *left,
                                    const cat89_mor *right, cat89_mor **out);

    cat89_status cat89_span_multiplicity(const cat89_category *category,
                                         const cat89_mor *mor, size_t a,
                                         size_t b, unsigned long *out);

#ifdef __cplusplus
}
#endif

#endif /* CAT89_SPAN_H */
