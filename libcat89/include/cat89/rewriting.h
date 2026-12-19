#ifndef CAT89_REWRITING_H
#define CAT89_REWRITING_H

#include <cat89.h>

#ifdef __cplusplus
extern "C"
{
#endif

    /* Monic double-pushout rewriting in the finite ACSet instance category.
     *
     * rule: L <- K -> R; match: L -> G. Every component of the three
     * morphisms must be injective. For a dangling match, return NOT_FOUND;
     * for nonmonic input, NOT_SUPPORTED.
     *
     * On success the result owns the four arrows in the two pushout squares:
     *
     *       L <- K -> R
     *       |    |    |
     *       G <- D -> H
     *
     * D and H are borrowed category objects. On failure the result is empty.
     * As with all ACSet objects, any constructed intermediate objects survive
     * until category release, even if a subsequent allocation fails.
     */
    typedef struct cat89_rewriting_result
    {
        const cat89_obj *context;
        const cat89_obj *result;
        cat89_mor *interface_to_context;
        cat89_mor *context_to_host;
        cat89_mor *context_to_result;
        cat89_mor *replacement_to_result;
    } cat89_rewriting_result;

    cat89_status cat89_rewriting_dpo(cat89_category *category, cat89_mor *left,
                                     cat89_mor *right, cat89_mor *match,
                                     const cat89_allocator *allocator,
                                     cat89_rewriting_result *out);
    void cat89_rewriting_result_clear(cat89_category *category,
                                      cat89_rewriting_result *result);

    /* Borrowed monic rule/match triple, with the same typing as dpo(). */
    typedef struct cat89_rewriting_candidate
    {
        cat89_mor *left;
        cat89_mor *right;
        cat89_mor *match;
    } cat89_rewriting_candidate;

    /* Check admissibility without constructing context/result objects.
     * Dangling matches return NOT_FOUND; nonmonic matches NOT_SUPPORTED. */
    cat89_status
    cat89_rewriting_check(cat89_category *category,
                          const cat89_rewriting_candidate *candidate,
                          const cat89_allocator *allocator);

    /* Both candidates must be individually admissible on the same host.
     * Parallel independence means neither deletes an element used by the
     * other's match, sort by sort. No objects are added to the category. */
    cat89_status cat89_rewriting_parallel_independent(
        cat89_category *category, const cat89_rewriting_candidate *a,
        const cat89_rewriting_candidate *b, const cat89_allocator *allocator,
        int *out);

    /* Apply an already selected parallel-independent batch. All candidates
     * must match the specified original host. Apply in supplied order while
     * transporting later matches along the surviving context inclusions.
     * Result is a borrowed category object; no host is mutated. On failure
     * *out is NULL; intermediate objects may remain category-owned, as for
     * dpo(). An empty batch returns the original host. */
    cat89_status cat89_rewriting_batch(
        cat89_category *category, const cat89_obj *host, size_t count,
        const cat89_rewriting_candidate *candidates,
        const cat89_allocator *allocator, const cat89_obj **out);

    /* Enumerate unique unordered delete-use conflicts (i < j) among
     * individually admissible candidates. NULL host infers the common host
     * from the first candidate; non-NULL host must belong to category.
     * All candidates are checked before any visitor call. Visitor order is
     * deterministic but not a public sorting contract. A non-OK visitor
     * status stops traversal and is propagated. No host objects constructed. */
    typedef cat89_status (*cat89_rewriting_conflict_visit)(void *ctx, size_t i,
                                                           size_t j);
    cat89_status
    cat89_rewriting_conflicts(cat89_category *category, const cat89_obj *host,
                              size_t count,
                              const cat89_rewriting_candidate *candidates,
                              cat89_rewriting_conflict_visit visit, void *ctx,
                              const cat89_allocator *allocator);

#ifdef __cplusplus
}
#endif

#endif
