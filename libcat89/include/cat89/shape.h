#ifndef CAT89_SHAPE_H
#define CAT89_SHAPE_H

/* cat89/shape.h - finite diagram shape categories.
 *
 * This named extension is part of the extended categorical API.
 * It includes <cat89.h> and only the extension headers its exposed
 * declarations require. */

#include <cat89.h>

#ifdef __cplusplus
extern "C"
{
#endif

    enum cat89_shape_kind
    {
        CAT89_SHAPE_EMPTY = 0,
        CAT89_SHAPE_DISCRETE2,
        CAT89_SHAPE_PARALLEL,
        CAT89_SHAPE_SPAN,
        CAT89_SHAPE_COSPAN
    };

    /* Build the named shape category plus its eq and enum capabilities. Any of
     * out_eq / out_enum may be NULL to skip. */
    cat89_status cat89_shape_category_new(enum cat89_shape_kind kind,
                                          const cat89_allocator *allocator,
                                          cat89_category **out_category,
                                          cat89_eq **out_eq,
                                          cat89_enum **out_enum);

#ifdef __cplusplus
}
#endif

#endif /* CAT89_SHAPE_H */
