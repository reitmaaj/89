#ifndef CAT89_COSLICE_H
#define CAT89_COSLICE_H

/* cat89/coslice.h - the coslice category.
 *
 * This named extension is part of the extended categorical API.
 * It includes <cat89.h> and only the extension headers its exposed
 * declarations require. */

#include <cat89.h>

#ifdef __cplusplus
extern "C"
{
#endif

    cat89_status cat89_coslice_category_new(cat89_category *category,
                                            cat89_eq *eq,
                                            const cat89_obj *source,
                                            const cat89_allocator *allocator,
                                            cat89_category **out_category);

    /* Intern the coslice object f (must have domain `source`; else
     * CAT89_DOMAIN).
     */
    cat89_status cat89_coslice_obj_new(cat89_category *coslice, cat89_mor *f,
                                       const cat89_obj **out_obj);

    /* Build one owned coslice morphism k from dom_obj (f) to cod_obj (g)
     * verifying k o f = g and the typing. Caller releases via
     * cat89_mor_release(coslice, mor). */
    cat89_status cat89_coslice_mor_new(cat89_category *coslice,
                                       const cat89_obj *dom_obj,
                                       const cat89_obj *cod_obj, cat89_mor *k,
                                       cat89_mor **out_mor);

    /* Borrowed underlying morphism of a coslice object/morphism (NULL on NULL
     * or foreign). */
    const cat89_mor *cat89_coslice_obj_mor(const cat89_category *coslice,
                                           const cat89_obj *obj);

    const cat89_mor *cat89_coslice_mor_mor(const cat89_category *coslice,
                                           const cat89_mor *mor);

#ifdef __cplusplus
}
#endif

#endif /* CAT89_COSLICE_H */
