#ifndef CAT89_CONE_H
#define CAT89_CONE_H

/* cat89/cone.h - cones over a diagram.
 *
 * This named extension is part of the extended categorical API.
 * It includes <cat89.h> and only the extension headers its exposed
 * declarations require. */

#include <cat89.h>
#include <cat89/diagram.h>

#ifdef __cplusplus
extern "C"
{
#endif

    typedef struct cat89_cone cat89_cone;

    typedef struct cat89_cone_ops
    {
        cat89_status (*leg)(void *ctx, const cat89_obj *shape_obj,
                            cat89_mor **out_mor);

        void (*destroy)(void *ctx);
    } cat89_cone_ops;

    /* Construct a cone over `diagram` with the given borrowed apex. Retains the
     * diagram. ops must be non-null with a leg callback. */
    cat89_status cat89_cone_new(cat89_diagram *diagram, const cat89_obj *apex,
                                const cat89_cone_ops *ops, void *ctx,
                                const cat89_allocator *allocator,
                                cat89_cone **out_cone);

    /* One owned leg morphism apex -> D(j) in the ambient category. */
    cat89_status cat89_cone_leg(const cat89_cone *cone,
                                const cat89_obj *shape_obj,
                                cat89_mor **out_mor);

    cat89_diagram *cat89_cone_diagram(const cat89_cone *cone);

    const cat89_obj *cat89_cone_apex(const cat89_cone *cone);

    cat89_category *cat89_cone_category(const cat89_cone *cone);

    cat89_status cat89_cone_retain(cat89_cone *cone);

    void cat89_cone_release(cat89_cone *cone);

#ifdef __cplusplus
}
#endif

#endif /* CAT89_CONE_H */
