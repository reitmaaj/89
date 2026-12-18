#ifndef CAT89_ADJUNCTION_H
#define CAT89_ADJUNCTION_H

#include <cat89.h>
#include <cat89/functor.h>
#include <cat89/nat.h>

#ifdef __cplusplus
extern "C"
{
#endif

    /* F : C -> D, G : D -> C, unit : Id_C => GF, counit : FG => Id_D.
     * The constructor checks ambient category compatibility. Identification
     * of composite/identity functors and naturality are provider contracts;
     * the triangle checkers verify individual object witnesses. */
    typedef struct cat89_adjunction cat89_adjunction;

    cat89_status cat89_adjunction_new(cat89_functor *left, cat89_functor *right,
                                      cat89_nat *unit, cat89_nat *counit,
                                      const cat89_allocator *allocator,
                                      cat89_adjunction **out);
    cat89_status cat89_adjunction_retain(cat89_adjunction *adjunction);
    void cat89_adjunction_release(cat89_adjunction *adjunction);
    cat89_functor *cat89_adjunction_left(const cat89_adjunction *adjunction);
    cat89_functor *cat89_adjunction_right(const cat89_adjunction *adjunction);
    cat89_nat *cat89_adjunction_unit(const cat89_adjunction *adjunction);
    cat89_nat *cat89_adjunction_counit(const cat89_adjunction *adjunction);

    cat89_status cat89_adjunction_check_left(const cat89_adjunction *adjunction,
                                             const cat89_eq *target_eq,
                                             const cat89_obj *obj, int *out);
    cat89_status
    cat89_adjunction_check_right(const cat89_adjunction *adjunction,
                                 const cat89_eq *source_eq,
                                 const cat89_obj *obj, int *out);

#ifdef __cplusplus
}
#endif

#endif /* CAT89_ADJUNCTION_H */
