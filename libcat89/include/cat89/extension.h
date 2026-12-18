#ifndef CAT89_EXTENSION_H
#define CAT89_EXTENSION_H

#include <cat89.h>

#ifdef __cplusplus
extern "C"
{
#endif

    /* Controlled construction points for independent backends.
     *
     * A backend uses a private, unique token with static storage duration.
     * Tokens identify implementations, not mathematical objects or categories.
     * No global registry is involved. A token must remain valid for the
     * category lifetime and must not be shared by incompatible backends.
     *
     * The ordinary constructor remains available for anonymous backends.
     * On failure, ctx remains caller-owned. The token is borrowed.
     */
    cat89_status cat89_extension_category_new(const cat89_category_ops *ops,
                                              void *ctx, const void *token,
                                              const cat89_allocator *allocator,
                                              cat89_category **out);

    /* Borrow the context only when the token matches. A matching backend may
     * have a NULL context. A missing/mismatched token is CAT89_DOMAIN.
     * On failure, *out is NULL. No foreign context is inspected.
     * The category must remain live while the context is used.
     */
    cat89_status
    cat89_extension_category_context(const cat89_category *category,
                                     const void *token, void **out);

    /* Shared implementation helpers. All accept the default allocator when
     * allocator is NULL. Zero allocation sizes are normalized to one byte.
     * Reference counters and vectors belong to the extension, not the core.
     * The checked arithmetic leaves *out unchanged on overflow.
     */
    void *cat89_extension_alloc(const cat89_allocator *allocator, size_t size);
    void *cat89_extension_realloc(const cat89_allocator *allocator, void *ptr,
                                  size_t size);
    void cat89_extension_free(const cat89_allocator *allocator, void *ptr);
    cat89_status cat89_extension_ref_inc(unsigned long *refs);
    int cat89_extension_ref_dec(unsigned long *refs);
    cat89_status cat89_extension_size_add(size_t a, size_t b, size_t *out);
    cat89_status cat89_extension_size_mul(size_t a, size_t b, size_t *out);

    /* Internal storage owned by the extension. Initialize once with a nonzero
     * element width; use the same allocator for every push and free. A failed
     * push leaves the vector unchanged. at() returns a borrowed pointer, valid
     * until a mutating operation; it returns NULL for an out-of-range index.
     * Callers may reduce len (truncate), but must not change other fields.
     */
    typedef struct cat89_extension_vec
    {
        void *data;
        size_t len;
        size_t cap;
        size_t elem;
    } cat89_extension_vec;

    void cat89_extension_vec_init(cat89_extension_vec *vec, size_t elem);
    cat89_status cat89_extension_vec_push(cat89_extension_vec *vec,
                                          const cat89_allocator *allocator,
                                          const void *elem);
    void *cat89_extension_vec_at(const cat89_extension_vec *vec, size_t i);
    void cat89_extension_vec_free(cat89_extension_vec *vec,
                                  const cat89_allocator *allocator);

#ifdef __cplusplus
}
#endif

#endif
