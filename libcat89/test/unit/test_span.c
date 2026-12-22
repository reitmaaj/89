#include "cat89.h"
#include <cat89/check.h>
#include <cat89/finset.h>
#include <cat89/span.h>
#include <stddef.h>
#include <test.h>

int cat89_test_failures = 0;

int main(void)
{
    cat89_category *base = NULL;
    cat89_category *c = NULL;
    cat89_eq *eq = NULL;
    const cat89_obj *a = NULL;
    const cat89_obj *w = NULL;
    cat89_mor *l = NULL;
    cat89_mor *r = NULL;
    cat89_mor *f = NULL;
    cat89_mor *g = NULL;
    cat89_mor *gf = NULL;
    size_t lm[] = {0, 0, 1};
    size_t rm[] = {1, 1, 0};
    unsigned long count;
    int valid;

    T_START();
    T_STATUS(cat89_finset_category_new(NULL, &base, NULL), CAT89_OK);
    T_STATUS(cat89_finset_obj(base, 2, &a), CAT89_OK);
    T_STATUS(cat89_finset_obj(base, 3, &w), CAT89_OK);
    T_STATUS(cat89_span_category_new(base, NULL, &c, &eq), CAT89_OK);
    T_STATUS(cat89_finset_mor(base, w, a, lm, 3, &l), CAT89_OK);
    T_STATUS(cat89_finset_mor(base, w, a, rm, 3, &r), CAT89_OK);
    T_STATUS(cat89_span_mor_new(c, l, r, &f), CAT89_OK);
    T_STATUS(cat89_span_mor_new(c, r, l, &g), CAT89_OK);
    T_STATUS(cat89_span_multiplicity(c, f, 0, 1, &count), CAT89_OK);
    T_EQ_UL(count, 2);
    T_STATUS(cat89_compose(c, g, f, &gf), CAT89_OK);
    T_STATUS(cat89_span_multiplicity(c, gf, 0, 0, &count), CAT89_OK);
    T_EQ_UL(count, 4);
    T_STATUS(cat89_span_multiplicity(c, gf, 1, 1, &count), CAT89_OK);
    T_EQ_UL(count, 1);
    T_STATUS(cat89_span_multiplicity(c, gf, 0, 1, &count), CAT89_OK);
    T_EQ_UL(count, 0);
    T_STATUS(cat89_check_left_identity(c, eq, f, &valid), CAT89_OK);
    T_ASSERT(valid);
    T_STATUS(cat89_check_associativity(c, eq, f, g, f, &valid), CAT89_OK);
    T_ASSERT(valid);
    cat89_mor_release(base, l);
    cat89_mor_release(base, r);
    cat89_mor_release(c, f);
    cat89_mor_release(c, g);
    cat89_mor_release(c, gf);
    cat89_eq_release(eq);
    cat89_category_release(c);
    cat89_category_release(base);
    return T_END() ? 0 : 1;
}
