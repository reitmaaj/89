#ifndef CAT89_ORDINAL_QUERY_H
#define CAT89_ORDINAL_QUERY_H

#include <cat89.h>

#ifdef __cplusplus
extern "C"
{
#endif

    /* Generic finite binding and equality-join primitives. All matrices are
     * row-major; zero-width rows represent the unique empty tuple. */
    typedef struct cat89_query_index cat89_query_index;

    /* Enumerate the Cartesian product in lexicographic order, optionally
     * fixing selected coordinates. fixed_mask == NULL means no fixed values.
     * A zero domain gives zero rows. The limit bounds rows, not scalar cells.
     * CAT89_NOT_FOUND indicates budget exhaustion. Count is set only on
     * success. Passing out == NULL with capacity == 0 requests the count alone.
     */
    cat89_status cat89_query_rows(const size_t *domains, size_t width,
                                  const size_t *fixed_mask, const size_t *fixed,
                                  size_t limit, size_t *out, size_t capacity,
                                  size_t *count);

    /* Choose a remaining conjunction by the product of unbound cardinalities.
     * masks contains terms x width Boolean dependency flags. remaining and
     * bound are Boolean vectors. Ties follow declaration order. Overflowing
     * costs saturate at SIZE_MAX. CAT89_NOT_FOUND means no remaining term.
     */
    cat89_status cat89_query_choose(const size_t *domains, size_t width,
                                    const size_t *masks, size_t terms,
                                    const size_t *remaining,
                                    const size_t *bound, size_t *choice);

    /* Build an owned hash index of enabled rows. The key matrix is copied.
     * Equal keys retain ascending original row ordinals; hash collisions
     * are resolved by exact tuple equality. enabled == NULL selects all.
     */
    cat89_status cat89_query_index_new(const size_t *keys, size_t rows,
                                       size_t width, const size_t *enabled,
                                       const cat89_allocator *allocator,
                                       cat89_query_index **out);
    void cat89_query_index_release(cat89_query_index *index);

    /* For each input row return its first matching enabled row, or the
     * sentinel equal to the indexed row count. Disabled probes never match.
     */
    cat89_status cat89_query_probe(const cat89_query_index *index,
                                   const size_t *keys, size_t rows,
                                   const size_t *enabled, size_t *heads);

    /* Stable unique rows: output representative row ordinals in first-seen
     * order, plus an owner ordinal for each input row. Arrays have rows
     * entries; unique_count gives the used representative prefix.
     */
    cat89_status cat89_query_distinct(const size_t *keys, size_t rows,
                                      size_t width,
                                      const cat89_allocator *allocator,
                                      size_t *representatives, size_t *owners,
                                      size_t *unique_count);

    /* Stream matching pairs in outer-row then inner-row order. heads comes
     * from probe. Initialize row and next to zero; next encodes a pending
     * witness ordinal plus one (zero means start of current row).
     * Reuse the same heads/index until row == rows. Limit must be positive.
     * Output arrays have limit entries. No allocation or dense join product.
     */
    cat89_status cat89_query_pairs(const cat89_query_index *index,
                                   const size_t *heads, size_t rows,
                                   size_t *row, size_t *next, size_t limit,
                                   size_t *owners, size_t *witnesses,
                                   size_t *count);

#ifdef __cplusplus
}
#endif

#endif
