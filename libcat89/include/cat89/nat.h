#ifndef CAT89_NAT_H
#define CAT89_NAT_H

/* cat89/nat.h - natural transformations.
 *
 * This named extension is part of the extended categorical API.
 * It includes <cat89.h> and only the extension headers its exposed
 * declarations require. */

#include <cat89.h>
#include <cat89/functor.h>

#ifdef __cplusplus
extern "C"
{
#endif

    typedef struct cat89_nat cat89_nat;

    typedef struct cat89_nat_ops
    {
        cat89_status (*component)(void *ctx, const cat89_obj *obj,
                                  cat89_mor **out_mor);

        void (*destroy)(void *ctx);
    } cat89_nat_ops;

    /* Construct eta : source_functor => target_functor. Requires the two
     * functors to share source and target categories (instance identity).
     * Retains both functors. ops must be non-null with a component callback. */
    cat89_status cat89_nat_new(cat89_functor *source_functor,
                               cat89_functor *target_functor,
                               const cat89_nat_ops *ops, void *ctx,
                               const cat89_allocator *allocator,
                               cat89_nat **out_nat);

    /* Borrowed source/target functors. */
    cat89_functor *cat89_nat_source(const cat89_nat *nat);

    cat89_functor *cat89_nat_target(const cat89_nat *nat);

    /* Component at object A of the shared source category: one owned morphism
     * F(A) -> G(A) in the target category. */
    cat89_status cat89_nat_component(const cat89_nat *nat, const cat89_obj *obj,
                                     cat89_mor **out_mor);

    /* Identity natural transformation 1_F : F => F: component_A = 1_{F(A)}. */
    cat89_status cat89_nat_identity(cat89_functor *functor,
                                    const cat89_allocator *allocator,
                                    cat89_nat **out_nat);

    cat89_status cat89_nat_retain(cat89_nat *nat);

    void cat89_nat_release(cat89_nat *nat);

    /* Vertical composition: out = beta o alpha : source(alpha) => target(beta).
     * Requires target(alpha) == source(beta) (functor instance). Component A is
     * beta_A o alpha_A in the shared target category. */
    cat89_status cat89_nat_compose_vertical(cat89_nat *beta, cat89_nat *alpha,
                                            const cat89_allocator *allocator,
                                            cat89_nat **out_nat);

    /* Left whiskering by functor H (D -> E) of alpha : F => G (C -> D):
     * component_A = H(alpha_A); result H o F => H o G over C -> E. */
    cat89_status cat89_nat_whisker_left(cat89_functor *h, cat89_nat *alpha,
                                        const cat89_allocator *allocator,
                                        cat89_nat **out_nat);

    /* Right whiskering of alpha : F => G (C -> D) by functor K (C' -> C):
     * component_X = alpha_{K(X)}; result F o K => G o K over C' -> D. */
    cat89_status cat89_nat_whisker_right(cat89_nat *alpha, cat89_functor *k,
                                         const cat89_allocator *allocator,
                                         cat89_nat **out_nat);

#ifdef __cplusplus
}
#endif

#endif /* CAT89_NAT_H */
