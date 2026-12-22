#ifndef STRING89_PRIV_H
#define STRING89_PRIV_H

#include <stddef.h>

#include "string89.h"

/* Resolved allocator calls; alloc == NULL selects the C library. */
void *string89_priv_malloc(const string89_alloc *alloc, size_t size);
void *string89_priv_realloc(const string89_alloc *alloc, void *ptr,
                            size_t size);
void string89_priv_free(const string89_alloc *alloc, void *ptr);

/* Checked addition. Returns STRING89_OK or STRING89_ERANGE. */
int string89_priv_add(size_t a, size_t b, size_t *out);

/* Next capacity for a growth from cap to need; 0 when doubling would
 * overflow size_t. */
size_t string89_priv_grow_cap(size_t cap, size_t need);

/* 1 when data/len is a representable empty-or-valid pair. */
int string89_priv_data_ok(const unsigned char *data, size_t len);

#endif
