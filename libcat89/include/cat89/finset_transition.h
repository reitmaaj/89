#ifndef CAT89_FINSET_TRANSITION_H
#define CAT89_FINSET_TRANSITION_H

#include <cat89.h>
#include <cat89/finset.h>

#ifdef __cplusplus
extern "C"
{
#endif

    /* A point assignment to a member of an ordered family of finite functions.
     * Field identifies a function; cell and value identify ordinals of its
     * domain and codomain. The caller computes all assignments from one
     * pre-state. This operation never evaluates assignments sequentially.
     */
    typedef struct cat89_finset_write
    {
        size_t field;
        size_t cell;
        size_t value;
    } cat89_finset_write;

    /* Apply simultaneous assignments to an immutable family of finite maps.
     * Both arrays have field_count entries, and must not overlap. On success
     * every output owns one reference, including unchanged maps (retained).
     * The input maps are never mutated. Output maps preserve endpoints.
     *
     * Duplicate (field, cell) assignments, even to the same value, return
     * CAT89_NOT_FOUND. An out-of-range ordinal returns CAT89_DOMAIN; malformed
     * pointers or foreign maps return CAT89_INVALID. On any failure all
     * writable output entries are NULL and temporary references are released.
     * Zero counts accept NULL arrays. The scratch allocator may be NULL.
     */
    cat89_status cat89_finset_transition_apply(
        cat89_category *category, cat89_mor *const *before, size_t field_count,
        const cat89_finset_write *writes, size_t write_count,
        const cat89_allocator *allocator, cat89_mor **after);

#ifdef __cplusplus
}
#endif

#endif
