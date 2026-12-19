#ifndef CAT89_PRIV_H
#define CAT89_PRIV_H

/* cat89_priv.h - private shared helpers. Not installed. */

#include <cat89.h>
#include <cat89/extension.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>

/* Reference-count helpers. inc returns CAT89_INVALID on overflow; dec returns
 * nonzero when the count drops to zero (caller should destroy). */
cat89_status cat89_priv_ref_inc(unsigned long *refs);

int cat89_priv_ref_dec(unsigned long *refs);

/* Checked size arithmetic; CAT89_NOMEM on overflow/wrap. */
cat89_status cat89_priv_size_add(size_t a, size_t b, size_t *out);

cat89_status cat89_priv_size_mul(size_t a, size_t b, size_t *out);

/* Checked growing vector of fixed-size elements. Growth allocates a new
 * buffer, copies and frees the old one, so a failed push leaves the vector
 * unchanged. The caller supplies the allocator on every mutating call. */
typedef cat89_extension_vec cat89_priv_vec;

void cat89_priv_vec_init(cat89_priv_vec *vec, size_t elem);

cat89_status cat89_priv_vec_push(cat89_priv_vec *vec,
                                 const cat89_allocator *allocator,
                                 const void *elem);

void *cat89_priv_vec_at(const cat89_priv_vec *vec, size_t i);

void cat89_priv_vec_free(cat89_priv_vec *vec, const cat89_allocator *allocator);

/* Allocate through an allocator, never passing zero (normalized to 1 byte).
 * Returns NULL on failure. */
void *cat89_priv_alloc(const cat89_allocator *allocator, size_t size);

void *cat89_priv_realloc(const cat89_allocator *allocator, void *ptr,
                         size_t size);

void cat89_priv_free(const cat89_allocator *allocator, void *ptr);

/* Backend-private: return the category's ctx (for concrete-backend helpers). */
void *cat89_priv_category_ctx(const cat89_category *category);

/* Backend-private typed context lookup; no foreign context is inspected. */
void *cat89_priv_category_ctx_for(const cat89_category *category,
                                  cat89_status (*dom)(void *, const cat89_mor *,
                                                      const cat89_obj **));

int cat89_priv_product_is_square(const cat89_category *product,
                                 const cat89_category *category);

#endif
