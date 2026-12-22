#ifndef CAT89_FINREL_H
#define CAT89_FINREL_H

#include <cat89.h>

#ifdef __cplusplus
extern "C"
{
#endif

    /* Finite sets and binary relations. Objects are borrowed from a retained
     * FinSet backend. Relations are sparse Boolean matrices; duplicate pairs
     * are identified explicitly. Composition uses existential relational join.
     */
    typedef struct cat89_finrel_pair
    {
        size_t source;
        size_t target;
    } cat89_finrel_pair;

    cat89_status cat89_finrel_category_new(cat89_category *finset,
                                           const cat89_allocator *allocator,
                                           cat89_category **out, cat89_eq **eq);
    cat89_status cat89_finrel_mor_new(cat89_category *category,
                                      const cat89_obj *source,
                                      const cat89_obj *target,
                                      const cat89_finrel_pair *pairs,
                                      size_t count, cat89_mor **out);
    /* Image of a span S -> A, S -> B, forgetting multiplicity. */
    cat89_status cat89_finrel_from_span(cat89_category *category,
                                        const cat89_mor *left,
                                        const cat89_mor *right,
                                        cat89_mor **out);
    cat89_status cat89_finrel_contains(const cat89_category *category,
                                       const cat89_mor *mor, size_t a, size_t b,
                                       int *out);
    cat89_status cat89_finrel_converse(cat89_category *category,
                                       const cat89_mor *mor, cat89_mor **out);
    size_t cat89_finrel_count(const cat89_category *category,
                              const cat89_mor *mor);

#ifdef __cplusplus
}
#endif

#endif
