#ifndef CAT89_THIN_H
#define CAT89_THIN_H

/* cat89/thin.h - thin categories from preorders.
 *
 * This named extension is part of the extended categorical API.
 * It includes <cat89.h> and only the extension headers its exposed
 * declarations require. */

#include <cat89.h>

#ifdef __cplusplus
extern "C"
{
#endif

    typedef struct cat89_thin_ops
    {
        int (*same)(void *ctx, const void *a, const void *b);

        cat89_status (*leq)(void *ctx, const void *a, const void *b,
                            int *out_leq);
    } cat89_thin_ops;

    /* Build a thin category from a preorder over opaque values. same and leq
     * are required. ctx is passed through to both callbacks. */
    cat89_status cat89_thin_category_new(const cat89_thin_ops *ops, void *ctx,
                                         const cat89_allocator *allocator,
                                         cat89_category **out_category);

    /* Return a borrowed object handle for `value` (owned by the category). */
    cat89_status cat89_thin_obj(cat89_category *category, const void *value,
                                const cat89_obj **out_obj);

    /* If a <= b, return one owned morphism a -> b; otherwise CAT89_NOT_FOUND
     * (with *out == NULL). */
    cat89_status cat89_thin_mor(cat89_category *category, const cat89_obj *a,
                                const cat89_obj *b, cat89_mor **out_mor);

#ifdef __cplusplus
}
#endif

#endif /* CAT89_THIN_H */
