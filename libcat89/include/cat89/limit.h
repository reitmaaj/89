#ifndef CAT89_LIMIT_H
#define CAT89_LIMIT_H

/* cat89/limit.h - limits.
 *
 * This named extension is part of the extended categorical API.
 * It includes <cat89.h> and only the extension headers its exposed
 * declarations require. */

#include <cat89.h>
#include <cat89/cone.h>

#ifdef __cplusplus
extern "C"
{
#endif

    typedef struct cat89_limit cat89_limit;

    typedef struct cat89_limit_ops
    {
        cat89_status (*factor)(void *ctx, const cat89_cone *candidate,
                               cat89_mor **out_mor);

        void (*destroy)(void *ctx);
    } cat89_limit_ops;

    /* Construct a limit whose limiting cone is `cone`. Retains the cone. */
    cat89_status cat89_limit_new(cat89_cone *cone, const cat89_limit_ops *ops,
                                 void *ctx, const cat89_allocator *allocator,
                                 cat89_limit **out_limit);

    /* For a candidate cone over the same diagram, return the unique mediating
     * morphism candidate.apex -> limit.apex (owned, in the ambient category).
     */
    cat89_status cat89_limit_factor(const cat89_limit *limit,
                                    const cat89_cone *candidate,
                                    cat89_mor **out_mor);

    cat89_cone *cat89_limit_cone(const cat89_limit *limit);

    cat89_category *cat89_limit_category(const cat89_limit *limit);

    cat89_status cat89_limit_retain(cat89_limit *limit);

    void cat89_limit_release(cat89_limit *limit);

#ifdef __cplusplus
}
#endif

#endif /* CAT89_LIMIT_H */
