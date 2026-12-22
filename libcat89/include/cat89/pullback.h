#ifndef CAT89_PULLBACK_H
#define CAT89_PULLBACK_H

#include <cat89.h>
#include <cat89/limit.h>

#ifdef __cplusplus
extern "C"
{
#endif

    /* A constructive capability, distinct from exhaustive discovery. */
    typedef struct cat89_pullback cat89_pullback;

    typedef struct cat89_pullback_ops
    {
        cat89_status (*make)(void *ctx, cat89_mor *f, cat89_mor *g,
                             cat89_limit **out_limit, const cat89_obj **out_a,
                             const cat89_obj **out_b, const cat89_obj **out_c);

        void (*destroy)(void *ctx);
    } cat89_pullback_ops;

    /* The capability retains category. On failure ctx remains caller-owned. */
    cat89_status cat89_pullback_new(cat89_category *category,
                                    const cat89_pullback_ops *ops, void *ctx,
                                    const cat89_allocator *allocator,
                                    cat89_pullback **out);

    cat89_category *cat89_pullback_category(const cat89_pullback *pullback);
    cat89_status cat89_pullback_retain(cat89_pullback *pullback);
    void cat89_pullback_release(cat89_pullback *pullback);

    /* The returned limit is over the diagram A -> C <- B. Optional point
     * outputs are borrowed from the limit's shape. The provider promises
     * the universal property, including factorization. */
    cat89_status cat89_pullback_make(const cat89_pullback *pullback,
                                     cat89_mor *f, cat89_mor *g,
                                     cat89_limit **out_limit,
                                     const cat89_obj **out_a,
                                     const cat89_obj **out_b,
                                     const cat89_obj **out_c);

#ifdef __cplusplus
}
#endif

#endif /* CAT89_PULLBACK_H */
