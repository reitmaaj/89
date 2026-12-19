#ifndef CAT89_COMONAD_H
#define CAT89_COMONAD_H

#include <cat89.h>
#include <cat89/nat.h>

#ifdef __cplusplus
extern "C"
{
#endif

    /* Counit T => Id, comultiplication T => TT.
     * The two natural transformations and the endofunctor are retained.
     * Their common ambient category is checked. Identification of Id and TT
     * with the corresponding functors and naturality are provider contracts.
     * Local law checks verify both counit laws and coassociativity.
     */
    typedef struct cat89_comonad cat89_comonad;

    cat89_status cat89_comonad_new(cat89_functor *functor, cat89_nat *counit,
                                   cat89_nat *comultiplication,
                                   const cat89_allocator *allocator,
                                   cat89_comonad **out);
    cat89_status cat89_comonad_retain(cat89_comonad *value);
    void cat89_comonad_release(cat89_comonad *value);
    cat89_functor *cat89_comonad_functor(const cat89_comonad *value);
    cat89_nat *cat89_comonad_counit(const cat89_comonad *value);
    cat89_nat *cat89_comonad_comultiplication(const cat89_comonad *value);
    cat89_status cat89_comonad_check(const cat89_comonad *value,
                                     const cat89_eq *eq, const cat89_obj *obj,
                                     int *out);

#ifdef __cplusplus
}
#endif

#endif
