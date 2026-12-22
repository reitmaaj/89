#ifndef CAT89_FREE_H
#define CAT89_FREE_H

/* cat89/free.h - free categories from directed graphs.
 *
 * This named extension is part of the extended categorical API.
 * It includes <cat89.h> and only the extension headers its exposed
 * declarations require. */

#include <cat89.h>

#ifdef __cplusplus
extern "C"
{
#endif

    typedef struct cat89_free_graph_ops
    {
        int (*vertex_same)(void *ctx, const void *a, const void *b);

        const void *(*edge_source)(void *ctx, const void *edge);

        const void *(*edge_target)(void *ctx, const void *edge);
    } cat89_free_graph_ops;

    /* Build the free category over the provider graph. vertex_same, edge_source
     * and edge_target are required. */
    cat89_status cat89_free_category_new(const cat89_free_graph_ops *ops,
                                         void *graph_ctx,
                                         const cat89_allocator *allocator,
                                         cat89_category **out_category);

    /* Optional stable hash of a provider vertex. Equal vertices must have equal
     * hashes throughout the category lifetime. Unequal vertices may collide.
     * The callback must not allocate or fail. Equality remains vertex_same.
     * This constructor preserves the legacy graph-ops ABI and enables indexed
     * interning; the original constructor requires no hashing capability. */
    typedef size_t (*cat89_free_vertex_hash)(void *ctx, const void *vertex);

    cat89_status cat89_free_category_new_indexed(
        const cat89_free_graph_ops *ops, cat89_free_vertex_hash hash,
        void *graph_ctx, const cat89_allocator *allocator,
        cat89_category **out_category);

    /* Borrowed object handle (interned) for a graph vertex. */
    cat89_status cat89_free_obj(cat89_category *category, const void *vertex,
                                const cat89_obj **out_obj);

    /* One owned length-1 path morphism along `edge`. */
    cat89_status cat89_free_edge(cat89_category *category, const void *edge,
                                 cat89_mor **out_mor);

#ifdef __cplusplus
}
#endif

#endif /* CAT89_FREE_H */
