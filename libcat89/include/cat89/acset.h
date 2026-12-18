#ifndef CAT89_ACSET_H
#define CAT89_ACSET_H

#include <cat89.h>
#include <cat89/presentation.h>

#ifdef __cplusplus
extern "C"
{
#endif

    /* Finite instances of a presented schema, optionally with fixed finite
     * attribute carriers. fixed[i] != 0 fixes the size of sort i and requires
     * identity components on that sort in every instance morphism. NULL fixed
     * means all sorts vary; sizes may be NULL in that case. Values are finite
     * indices, not arbitrary host-language payloads. Schema retained.
     */
    cat89_status cat89_acset_category_new(cat89_presentation *schema,
                                          const int *fixed, const size_t *sizes,
                                          size_t count,
                                          const cat89_allocator *allocator,
                                          cat89_category **out, cat89_eq **eq);

    /* Borrowed schema and fixed-carrier information. */
    const cat89_presentation *cat89_acset_schema(const cat89_category *c);
    cat89_status cat89_acset_fixed(const cat89_category *c, size_t sort,
                                   int *out_fixed, size_t *out_size);

    /* Immutable instance. Cardinalities in schema-object order; columns are
     * concatenated in generating-arrow order, each with source cardinality
     * entries and values in the target carrier. All equations are checked.
     * Instances are distinct category objects, owned until category release.
     */
    cat89_status cat89_acset_obj(cat89_category *c, const size_t *sizes,
                                 size_t count, const size_t *columns,
                                 size_t cells, const cat89_obj **out);
    cat89_status cat89_acset_size(const cat89_category *c, const cat89_obj *obj,
                                  size_t sort, size_t *out);
    cat89_status cat89_acset_apply(const cat89_category *c,
                                   const cat89_obj *obj, size_t edge,
                                   size_t element, size_t *out);

    /* Natural transformation. Components are concatenated in schema-object
     * order. Validates naturality for every generator and fixed carrier.
     * Returns one owned morphism. */
    cat89_status cat89_acset_mor(cat89_category *c, const cat89_obj *source,
                                 const cat89_obj *target,
                                 const size_t *components, size_t cells,
                                 cat89_mor **out);
    cat89_status cat89_acset_component(const cat89_category *c,
                                       const cat89_mor *mor, size_t sort,
                                       size_t element, size_t *out);

#ifdef __cplusplus
}
#endif

#endif
