#include "cat89.h"
#include <cat89/check.h>
#include <cat89/finset.h>
#include <stddef.h>
#include <test.h>

int cat89_test_failures = 0;

static void test_functions(void)
{
    cat89_category *c = NULL;
    cat89_category *other = NULL;
    cat89_eq *eq = NULL;
    const cat89_obj *a = NULL;
    const cat89_obj *b = NULL;
    const cat89_obj *z = NULL;
    const cat89_obj *foreign = NULL;
    cat89_mor *f = NULL;
    cat89_mor *g = NULL;
    cat89_mor *h = NULL;
    cat89_mor *empty = NULL;
    cat89_mor *bad = NULL;
    size_t fm[] = {2, 0};
    size_t gm[] = {1, 0, 0};
    size_t n = 0;
    int valid = 0;

    T_STATUS(cat89_finset_category_new(NULL, &c, &eq), CAT89_OK);
    T_STATUS(cat89_finset_category_new(NULL, &other, NULL), CAT89_OK);
    T_STATUS(cat89_finset_obj(c, 2, &a), CAT89_OK);
    T_STATUS(cat89_finset_obj(c, 3, &b), CAT89_OK);
    T_STATUS(cat89_finset_obj(c, 0, &z), CAT89_OK);
    T_STATUS(cat89_finset_obj(other, 2, &foreign), CAT89_OK);
    T_STATUS(cat89_finset_mor(c, a, b, fm, 2, &f), CAT89_OK);
    T_STATUS(cat89_finset_mor(c, b, a, gm, 3, &g), CAT89_OK);
    T_STATUS(cat89_compose(c, g, f, &h), CAT89_OK);
    T_STATUS(cat89_finset_apply(c, h, 0, &n), CAT89_OK);
    T_EQ_UL(n, 0);
    T_STATUS(cat89_finset_apply(c, h, 1, &n), CAT89_OK);
    T_EQ_UL(n, 1);
    T_STATUS(cat89_check_left_identity(c, eq, f, &valid), CAT89_OK);
    T_ASSERT(valid);
    T_STATUS(cat89_check_right_identity(c, eq, f, &valid), CAT89_OK);
    T_ASSERT(valid);
    T_STATUS(cat89_check_associativity(c, eq, f, g, f, &valid), CAT89_OK);
    T_ASSERT(valid);
    T_STATUS(cat89_finset_mor(c, z, z, NULL, 0, &empty), CAT89_OK);
    T_STATUS(cat89_finset_apply(c, empty, 0, &n), CAT89_DOMAIN);
    T_STATUS(cat89_finset_mor(c, a, z, fm, 2, &bad), CAT89_DOMAIN);
    T_ASSERT(bad == NULL);
    T_STATUS(cat89_finset_mor(c, a, b, fm, 1, &bad), CAT89_INVALID);
    T_STATUS(cat89_finset_mor(c, foreign, b, fm, 2, &bad), CAT89_INVALID);
    T_STATUS(cat89_finset_cardinality(other, a, &n), CAT89_INVALID);

    cat89_mor_release(c, f);
    cat89_mor_release(c, g);
    cat89_mor_release(c, h);
    cat89_mor_release(c, empty);
    cat89_eq_release(eq);
    cat89_category_release(c);
    cat89_category_release(other);
}

int main(void)
{
    T_START();
    test_functions();
    return T_END() ? 0 : 1;
}
