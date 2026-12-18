#include <cat89/finite.h>

#ifndef CAT89_TEST_H
#define CAT89_TEST_H

/* Test-only hooks for libcat89. Never installed; test builds only. The
 * implementations live in the library sources so white-box tests can reach
 * malformed-state fixtures without weakening the public API. */

/* Overwrite a category's reference count (overflow tests). */
void cat89_test_category_set_refs(cat89_category *category, unsigned long refs);

/* Overwrite a morphism's reference count (overflow tests). */
void cat89_test_finite_set_mor_refs(cat89_mor *mor, unsigned long refs);

/* Build a finite table without validation (malformed-law fixtures). The
 * public cat89_finite_build always validates. */
cat89_status cat89_test_finite_build_unchecked(cat89_finite_builder *builder,
                                               cat89_category **out_category,
                                               cat89_eq **out_eq,
                                               cat89_enum **out_enum);

#endif /* CAT89_TEST_H */
