#ifndef CAT89_OPERAD_H
#define CAT89_OPERAD_H

#include <cat89.h>

#ifdef __cplusplus
extern "C"
{
#endif

    /* Representation-neutral nonsymmetric coloured operad. Colours and
     * operations are provider-owned opaque values. All arguments must be live
     * values of the specified provider. Profiles borrow their input arrays.
     * Substitution is partial insertion at a single input slot.
     * Unit and substitution laws are provider contracts.
     */
    typedef struct cat89_operad_operation cat89_operad_operation;

    typedef struct cat89_operad_profile
    {
        const void *output;
        size_t count;
        const void *const *inputs;
    } cat89_operad_profile;

    typedef struct cat89_operad_ops
    {
        int (*same_color)(void *ctx, const void *a, const void *b);
        cat89_status (*profile)(void *ctx, const cat89_operad_operation *op,
                                cat89_operad_profile *out);
        cat89_status (*identity)(void *ctx, const void *color,
                                 cat89_operad_operation **out);
        cat89_status (*insert)(void *ctx, const cat89_operad_operation *outer,
                               size_t slot, const cat89_operad_operation *inner,
                               cat89_operad_operation **out);
        void (*release)(void *ctx, cat89_operad_operation *op);
    } cat89_operad_ops;

    cat89_status cat89_operad_identity(const cat89_operad_ops *ops, void *ctx,
                                       const void *color,
                                       cat89_operad_operation **out);
    cat89_status cat89_operad_insert(const cat89_operad_ops *ops, void *ctx,
                                     const cat89_operad_operation *outer,
                                     size_t slot,
                                     const cat89_operad_operation *inner,
                                     cat89_operad_operation **out);
    void cat89_operad_release(const cat89_operad_ops *ops, void *ctx,
                              cat89_operad_operation *op);

#ifdef __cplusplus
}
#endif

#endif
