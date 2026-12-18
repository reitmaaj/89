#ifndef CAT89_COMMA_H
#define CAT89_COMMA_H

/* cat89/comma.h - the comma category.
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

    cat89_status cat89_comma_category_new(cat89_functor *left,
                                          cat89_functor *right,
                                          cat89_eq *target_eq,
                                          const cat89_allocator *allocator,
                                          cat89_category **out_category);

    /* Intern the span object (c, f, d) where f : F(c) -> G(d) in E. Returns a
     * borrowed object valid for the comma category lifetime. Rejects a span
     * whose f is not typed F(c) -> G(d) (CAT89_DOMAIN). */
    cat89_status cat89_comma_obj_new(cat89_category *comma, const cat89_obj *c,
                                     cat89_mor *f, const cat89_obj *d,
                                     const cat89_obj **out_obj);

    /* Build one owned comma morphism (u, v) from dom_obj to cod_obj, verifying
     * the commuting square and component typing; a non-commuting or ill-typed
     * square yields CAT89_INVALID. Caller releases via cat89_mor_release(comma,
     * mor). */
    cat89_status cat89_comma_mor_new(cat89_category *comma,
                                     const cat89_obj *dom_obj,
                                     const cat89_obj *cod_obj, cat89_mor *u,
                                     cat89_mor *v, cat89_mor **out_mor);

    /* Borrowed underlying components of a comma object/morphism. NULL on NULL
     * or on a handle not owned by `comma`. */
    const cat89_obj *cat89_comma_left_obj(const cat89_category *comma,
                                          const cat89_obj *obj);

    const cat89_obj *cat89_comma_right_obj(const cat89_category *comma,
                                           const cat89_obj *obj);

    const cat89_mor *cat89_comma_obj_mor(const cat89_category *comma,
                                         const cat89_obj *obj);

    const cat89_mor *cat89_comma_left_mor(const cat89_category *comma,
                                          const cat89_mor *mor);

    const cat89_mor *cat89_comma_right_mor(const cat89_category *comma,
                                           const cat89_mor *mor);

#ifdef __cplusplus
}
#endif

#endif /* CAT89_COMMA_H */
