#ifndef CAT89_MONAD_H
#define CAT89_MONAD_H

#include <cat89.h>
#include <cat89/nat.h>

#ifdef __cplusplus
extern "C"
{
#endif

    /* Unit Id => T, multiplication TT => T.
     * The two natural transformations and the endofunctor are retained.
     * Their common ambient category is checked. Identification of Id and TT
     * with the corresponding functors and naturality are provider contracts.
     * Local law checks verify both unit laws and associativity.
     */
    typedef struct cat89_monad cat89_monad;

    cat89_status cat89_monad_new(cat89_functor *functor, cat89_nat *unit,
                                 cat89_nat *multiplication,
                                 const cat89_allocator *allocator,
                                 cat89_monad **out);
    cat89_status cat89_monad_retain(cat89_monad *value);
    void cat89_monad_release(cat89_monad *value);
    cat89_functor *cat89_monad_functor(const cat89_monad *value);
    cat89_nat *cat89_monad_unit(const cat89_monad *value);
    cat89_nat *cat89_monad_multiplication(const cat89_monad *value);
    cat89_status cat89_monad_check(const cat89_monad *value, const cat89_eq *eq,
                                   const cat89_obj *obj, int *out);

#ifdef __cplusplus
}
#endif

#endif
