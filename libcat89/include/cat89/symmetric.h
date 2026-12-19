#ifndef CAT89_SYMMETRIC_H
#define CAT89_SYMMETRIC_H

#include <cat89.h>
#include <cat89/monoidal.h>

#ifdef __cplusplus
extern "C"
{
#endif

    /* A symmetry on a strict monoidal category. Naturality, the hexagon,
     * and involution are provider contracts. */
    typedef struct cat89_symmetric cat89_symmetric;

    typedef struct cat89_symmetric_ops
    {
        cat89_status (*swap)(void *ctx, const cat89_obj *a, const cat89_obj *b,
                             cat89_mor **out);
        void (*destroy)(void *ctx);
    } cat89_symmetric_ops;

    cat89_status cat89_symmetric_new(cat89_monoidal *monoidal,
                                     const cat89_symmetric_ops *ops, void *ctx,
                                     const cat89_allocator *allocator,
                                     cat89_symmetric **out);
    cat89_status cat89_symmetric_retain(cat89_symmetric *symmetric);
    void cat89_symmetric_release(cat89_symmetric *symmetric);
    cat89_monoidal *cat89_symmetric_monoidal(const cat89_symmetric *symmetric);
    cat89_status cat89_symmetric_swap(const cat89_symmetric *symmetric,
                                      const cat89_obj *a, const cat89_obj *b,
                                      cat89_mor **out);
    cat89_status
    cat89_symmetric_check_involution(const cat89_symmetric *symmetric,
                                     const cat89_eq *eq, const cat89_obj *a,
                                     const cat89_obj *b, int *out_valid);

    cat89_status
    cat89_symmetric_check_naturality(const cat89_symmetric *symmetric,
                                     const cat89_eq *eq, cat89_mor *f,
                                     cat89_mor *g, int *out_valid);

    /* Strict hexagon; the other follows with involution. */
    cat89_status cat89_symmetric_check_hexagon(const cat89_symmetric *symmetric,
                                               const cat89_eq *eq,
                                               const cat89_obj *a,
                                               const cat89_obj *b,
                                               const cat89_obj *c,
                                               int *out_valid);

#ifdef __cplusplus
}
#endif

#endif /* CAT89_SYMMETRIC_H */
