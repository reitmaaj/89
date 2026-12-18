#ifndef CAT89_COCONE_H
#define CAT89_COCONE_H

/* cat89/cocone.h - cocones over a diagram.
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

    typedef struct cat89_cocone cat89_cocone;

    /* Cocone: legs D(j) -> apex. */
    cat89_status cat89_cocone_new(cat89_diagram *diagram, const cat89_obj *apex,
                                  const cat89_cone_ops *ops, void *ctx,
                                  const cat89_allocator *allocator,
                                  cat89_cocone **out_cocone);

    cat89_status cat89_cocone_leg(const cat89_cocone *cocone,
                                  const cat89_obj *shape_obj,
                                  cat89_mor **out_mor);

    cat89_diagram *cat89_cocone_diagram(const cat89_cocone *cocone);

    const cat89_obj *cat89_cocone_apex(const cat89_cocone *cocone);

    cat89_category *cat89_cocone_category(const cat89_cocone *cocone);

    cat89_status cat89_cocone_retain(cat89_cocone *cocone);

    void cat89_cocone_release(cat89_cocone *cocone);

#ifdef __cplusplus
}
#endif

#endif /* CAT89_COCONE_H */
