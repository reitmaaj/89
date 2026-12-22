#ifndef CAT89_ARROW_H
#define CAT89_ARROW_H

/* cat89/arrow.h - the arrow category.
 *
 * This named extension is part of the extended categorical API.
 * It includes <cat89.h> and only the extension headers its exposed
 * declarations require. */

#include <cat89.h>

#ifdef __cplusplus
extern "C"
{
#endif

    cat89_status cat89_arrow_category_new(cat89_category *base, cat89_eq *eq,
                                          const cat89_allocator *allocator,
                                          cat89_category **out_category);

    /* Intern the arrow object f : dom -> cod of C. Borrowed result. */
    cat89_status cat89_arrow_obj_new(cat89_category *arrow,
                                     const cat89_obj *dom, cat89_mor *f,
                                     const cat89_obj *cod,
                                     const cat89_obj **out_obj);

    /* Build one owned arrow morphism (u, v) from dom_obj to cod_obj, verifying
     * the commuting square. Caller releases via cat89_mor_release(arrow, mor).
     */
    cat89_status cat89_arrow_mor_new(cat89_category *arrow,
                                     const cat89_obj *dom_obj,
                                     const cat89_obj *cod_obj, cat89_mor *u,
                                     cat89_mor *v, cat89_mor **out_mor);

#ifdef __cplusplus
}
#endif

#endif /* CAT89_ARROW_H */
