#ifndef CAT89_COLIMIT_H
#define CAT89_COLIMIT_H

/* cat89/colimit.h - colimits.
 *
 * This named extension is part of the extended categorical API.
 * It includes <cat89.h> and only the extension headers its exposed
 * declarations require. */

#include <cat89.h>
#include <cat89/cocone.h>

#ifdef __cplusplus
extern "C"
{
#endif

    typedef struct cat89_colimit cat89_colimit;

    /* Colimit: owns a cocone; factor maps candidate cocones to mediating
     * morphisms colimit.apex -> candidate.apex. */
    typedef struct cat89_colimit_ops
    {
        cat89_status (*factor)(void *ctx, const cat89_cocone *candidate,
                               cat89_mor **out_mor);

        void (*destroy)(void *ctx);
    } cat89_colimit_ops;

    cat89_status cat89_colimit_new(cat89_cocone *cocone,
                                   const cat89_colimit_ops *ops, void *ctx,
                                   const cat89_allocator *allocator,
                                   cat89_colimit **out_colimit);

    cat89_status cat89_colimit_factor(const cat89_colimit *colimit,
                                      const cat89_cocone *candidate,
                                      cat89_mor **out_mor);

    cat89_cocone *cat89_colimit_cocone(const cat89_colimit *colimit);

    cat89_category *cat89_colimit_category(const cat89_colimit *colimit);

    cat89_status cat89_colimit_retain(cat89_colimit *colimit);

    void cat89_colimit_release(cat89_colimit *colimit);

#ifdef __cplusplus
}
#endif

#endif /* CAT89_COLIMIT_H */
