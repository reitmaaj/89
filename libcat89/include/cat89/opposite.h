#ifndef CAT89_OPPOSITE_H
#define CAT89_OPPOSITE_H

/* cat89/opposite.h - the opposite category.
 *
 * This named extension is part of the extended categorical API.
 * It includes <cat89.h> and only the extension headers its exposed
 * declarations require. */

#include <cat89.h>

#ifdef __cplusplus
extern "C"
{
#endif

    cat89_status cat89_opposite_new(cat89_category *base,
                                    const cat89_allocator *allocator,
                                    cat89_category **out_category);

    /* Wrap a base morphism as an opposite-category morphism (borrowed input,
     * one owned output in the opposite category). */
    cat89_status cat89_opposite_mor(cat89_category *opposite,
                                    cat89_mor *base_mor, cat89_mor **out_mor);

    /* Borrowed underlying base morphism of an opposite morphism. NULL on NULL
     * or foreign. */
    const cat89_mor *cat89_opposite_base_mor(const cat89_category *opposite,
                                             const cat89_mor *op_mor);

#ifdef __cplusplus
}
#endif

#endif /* CAT89_OPPOSITE_H */
