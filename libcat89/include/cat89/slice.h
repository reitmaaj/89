#ifndef CAT89_SLICE_H
#define CAT89_SLICE_H

/* cat89/slice.h - the slice category.
 *
 * This named extension is part of the extended categorical API.
 * It includes <cat89.h> and only the extension headers its exposed
 * declarations require. */

#include <cat89.h>

#ifdef __cplusplus
extern "C"
{
#endif

    cat89_status cat89_slice_category_new(cat89_category *category,
                                          cat89_eq *eq, const cat89_obj *apex,
                                          const cat89_allocator *allocator,
                                          cat89_category **out_category);

    /* Intern the slice object f (must have codomain A; else CAT89_DOMAIN). */
    cat89_status cat89_slice_obj_new(cat89_category *slice, cat89_mor *f,
                                     const cat89_obj **out_obj);

    /* Build one owned slice morphism h from dom_obj (f) to cod_obj (g)
     * verifying g o h = f and the typing. Caller releases via
     * cat89_mor_release(slice, mor).
     */
    cat89_status cat89_slice_mor_new(cat89_category *slice,
                                     const cat89_obj *dom_obj,
                                     const cat89_obj *cod_obj, cat89_mor *h,
                                     cat89_mor **out_mor);

    /* Borrowed underlying morphism of a slice object (NULL on NULL or foreign).
     */
    const cat89_mor *cat89_slice_obj_mor(const cat89_category *slice,
                                         const cat89_obj *obj);

    /* Borrowed underlying morphism of a slice morphism (NULL on NULL or
     * foreign).
     */
    const cat89_mor *cat89_slice_mor_mor(const cat89_category *slice,
                                         const cat89_mor *mor);

#ifdef __cplusplus
}
#endif

#endif /* CAT89_SLICE_H */
