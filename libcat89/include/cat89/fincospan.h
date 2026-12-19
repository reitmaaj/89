#ifndef CAT89_FINCOSPAN_H
#define CAT89_FINCOSPAN_H

#include <cat89.h>

#ifdef __cplusplus
extern "C"
{
#endif

    /* Isomorphism classes of finite-set cospans A -> X <- B.
     * Represented by a partition of the concatenated boundary A+B, plus
     * the number of apex elements not hit by either boundary map.
     * Unused apex elements are retained, unlike corelations.
     * Composition glues along the common foot by pushout.
     */
    cat89_status cat89_fincospan_category_new(cat89_category *finset,
                                              const cat89_allocator *allocator,
                                              cat89_category **out,
                                              cat89_eq **eq);
    cat89_status cat89_fincospan_mor_new(cat89_category *category,
                                         const cat89_mor *left,
                                         const cat89_mor *right,
                                         cat89_mor **out);
    /* Reconstruct canonical apex and two feet as owned base morphisms.
     * Every output is cleared on failure; all three outputs are required.
     */
    cat89_status cat89_fincospan_legs(cat89_category *category,
                                      const cat89_mor *mor,
                                      const cat89_obj **apex, cat89_mor **left,
                                      cat89_mor **right);

#ifdef __cplusplus
}
#endif

#endif
