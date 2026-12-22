#ifndef CAT89_FINITE_TEST_H
#define CAT89_FINITE_TEST_H

#include "cat89.h"
#include <cat89/finite.h>
#include <stddef.h>

/* Internal test hooks; not part of the installed API. */
int cat89_test_finite_can_append(size_t count);
cat89_status cat89_test_finite_build_unchecked(cat89_finite_builder *builder,
                                               cat89_category **out_category,
                                               cat89_eq **out_eq,
                                               cat89_enum **out_enum);
void cat89_test_finite_set_mor_refs(cat89_mor *mor, unsigned long refs);

#endif
