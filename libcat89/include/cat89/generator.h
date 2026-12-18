#ifndef CAT89_GENERATOR_H
#define CAT89_GENERATOR_H

#include <cat89.h>

#ifdef __cplusplus
extern "C"
{
#endif

    /* Designated elementary arrows; distinct from enumeration of all
     * morphisms or hom-sets. Generation/completeness is a provider contract. */
    typedef struct cat89_generator cat89_generator;
    typedef struct cat89_generator_iter cat89_generator_iter;

    typedef struct cat89_generator_ops
    {
        cat89_status (*open)(void *ctx, const cat89_obj *source,
                             void **out_iter);
        cat89_status (*next)(void *ctx, void *iter, cat89_mor **out_mor,
                             int *out_done);
        void (*close)(void *ctx, void *iter);
        void (*destroy)(void *ctx);
    } cat89_generator_ops;

    cat89_status cat89_generator_new(cat89_category *category,
                                     const cat89_generator_ops *ops, void *ctx,
                                     const cat89_allocator *allocator,
                                     cat89_generator **out);
    cat89_status cat89_generator_retain(cat89_generator *generators);
    void cat89_generator_release(cat89_generator *generators);
    cat89_category *cat89_generator_category(const cat89_generator *generators);

    /* The iterator retains the capability. Next returns an owned morphism,
     * or done == 1 and NULL. The wrapper validates each returned domain. */
    cat89_status cat89_generator_iter_open(cat89_generator *generators,
                                           const cat89_obj *source,
                                           cat89_generator_iter **out);
    cat89_status cat89_generator_iter_next(cat89_generator_iter *iter,
                                           cat89_mor **out_mor, int *out_done);
    void cat89_generator_iter_close(cat89_generator_iter *iter);

#ifdef __cplusplus
}
#endif

#endif /* CAT89_GENERATOR_H */
