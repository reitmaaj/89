#ifndef CAT89_MONOIDAL_H
#define CAT89_MONOIDAL_H

#include <cat89.h>
#include <cat89/functor.h>
#include <cat89/iso.h>

#ifdef __cplusplus
extern "C"
{
#endif

    /* Monoidal structure; the original constructor creates a strict structure.
     * tensor is a functor C x C -> C, where its source is a libcat89 product
     * category. Strict unit and associativity are contracts; equality is only
     * required by the explicit checkers. */
    typedef struct cat89_monoidal cat89_monoidal;

    cat89_status cat89_monoidal_new(cat89_functor *tensor,
                                    const cat89_obj *unit,
                                    const cat89_allocator *allocator,
                                    cat89_monoidal **out);
    /* General monoidal structure. Coherence maps are owned isomorphism
     * witnesses, with orientation (a tensor b) tensor c -> a tensor (b tensor
     * c), I tensor a -> a, and a tensor I -> a. Naturality, inverse equations,
     * pentagon and triangle are provider contracts; local checkers are
     * separate. On failed construction ctx remains caller-owned.
     */
    typedef struct cat89_monoidal_coherence_ops
    {
        cat89_status (*associate)(void *ctx, const cat89_obj *a,
                                  const cat89_obj *b, const cat89_obj *c,
                                  cat89_iso **out);
        cat89_status (*left_unit)(void *ctx, const cat89_obj *a,
                                  cat89_iso **out);
        cat89_status (*right_unit)(void *ctx, const cat89_obj *a,
                                   cat89_iso **out);
        void (*destroy)(void *ctx);
    } cat89_monoidal_coherence_ops;

    cat89_status
    cat89_monoidal_new_coherent(cat89_functor *tensor, const cat89_obj *unit,
                                const cat89_monoidal_coherence_ops *ops,
                                void *ctx, const cat89_allocator *allocator,
                                cat89_monoidal **out);

    int cat89_monoidal_is_strict(const cat89_monoidal *m);
    cat89_status cat89_monoidal_associate(const cat89_monoidal *m,
                                          const cat89_obj *a,
                                          const cat89_obj *b,
                                          const cat89_obj *c, cat89_iso **out);
    cat89_status cat89_monoidal_left_unit(const cat89_monoidal *m,
                                          const cat89_obj *a, cat89_iso **out);
    cat89_status cat89_monoidal_right_unit(const cat89_monoidal *m,
                                           const cat89_obj *a, cat89_iso **out);

    /* Local coherence checks, applicable to strict and general structures. */
    cat89_status cat89_monoidal_check_triangle(const cat89_monoidal *m,
                                               const cat89_eq *eq,
                                               const cat89_obj *a,
                                               const cat89_obj *b, int *out);
    cat89_status cat89_monoidal_check_pentagon(
        const cat89_monoidal *m, const cat89_eq *eq, const cat89_obj *a,
        const cat89_obj *b, const cat89_obj *c, const cat89_obj *d, int *out);

    cat89_status cat89_monoidal_retain(cat89_monoidal *monoidal);
    void cat89_monoidal_release(cat89_monoidal *monoidal);
    cat89_category *cat89_monoidal_category(const cat89_monoidal *monoidal);
    cat89_functor *cat89_monoidal_tensor(const cat89_monoidal *monoidal);
    const cat89_obj *cat89_monoidal_unit(const cat89_monoidal *monoidal);

    cat89_status cat89_monoidal_tensor_obj(const cat89_monoidal *monoidal,
                                           const cat89_obj *a,
                                           const cat89_obj *b,
                                           const cat89_obj **out);
    cat89_status cat89_monoidal_tensor_mor(const cat89_monoidal *monoidal,
                                           cat89_mor *f, cat89_mor *g,
                                           cat89_mor **out);

    /* Local witnesses for strict associativity and unit laws (NOT_SUPPORTED
     * for general structures). Tensor
     * functoriality is checked with the existing functor checkers. */
    cat89_status cat89_monoidal_check_obj(const cat89_monoidal *monoidal,
                                          const cat89_obj *a,
                                          const cat89_obj *b,
                                          const cat89_obj *c, int *out_valid);
    cat89_status cat89_monoidal_check_mor(const cat89_monoidal *monoidal,
                                          const cat89_eq *eq, cat89_mor *f,
                                          cat89_mor *g, cat89_mor *h,
                                          int *out_valid);

#ifdef __cplusplus
}
#endif

#endif /* CAT89_MONOIDAL_H */
