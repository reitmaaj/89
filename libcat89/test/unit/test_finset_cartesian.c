#include "cat89.h"
#include "cat89/monoidal.h"
#include "cat89/symmetric.h"
#include <cat89/finset.h>
#include <stddef.h>
#include <test.h>

int cat89_test_failures = 0;

int main(void)
{
    cat89_category *c = NULL;
    cat89_eq *eq = NULL;
    cat89_symmetric *s = NULL;
    cat89_monoidal *m;
    const cat89_obj *a = NULL;
    const cat89_obj *b = NULL;
    const cat89_obj *ab = NULL;
    cat89_mor *f = NULL;
    cat89_mor *g = NULL;
    cat89_mor *fg = NULL;
    size_t fm[] = {1, 0};
    size_t gm[] = {2, 1, 0};
    size_t n;
    int valid;

    T_START();
    T_STATUS(cat89_finset_category_new(NULL, &c, &eq), CAT89_OK);
    T_STATUS(cat89_finset_obj(c, 2, &a), CAT89_OK);
    T_STATUS(cat89_finset_obj(c, 3, &b), CAT89_OK);
    T_STATUS(cat89_finset_cartesian_new(c, NULL, &s), CAT89_OK);
    m = cat89_symmetric_monoidal(s);
    T_STATUS(cat89_monoidal_tensor_obj(m, a, b, &ab), CAT89_OK);
    T_STATUS(cat89_finset_cardinality(c, ab, &n), CAT89_OK);
    T_EQ_UL(n, 6);
    T_STATUS(cat89_finset_mor(c, a, a, fm, 2, &f), CAT89_OK);
    T_STATUS(cat89_finset_mor(c, b, b, gm, 3, &g), CAT89_OK);
    T_STATUS(cat89_monoidal_tensor_mor(m, f, g, &fg), CAT89_OK);
    T_STATUS(cat89_finset_apply(c, fg, 0, &n), CAT89_OK);
    T_EQ_UL(n, 5);
    T_STATUS(cat89_monoidal_check_obj(m, a, b, a, &valid), CAT89_OK);
    T_ASSERT(valid);
    T_STATUS(cat89_monoidal_check_mor(m, eq, f, g, f, &valid), CAT89_OK);
    T_ASSERT(valid);
    T_STATUS(cat89_symmetric_check_involution(s, eq, a, b, &valid), CAT89_OK);
    T_ASSERT(valid);
    T_STATUS(cat89_symmetric_check_naturality(s, eq, f, g, &valid), CAT89_OK);
    T_ASSERT(valid);
    T_STATUS(cat89_symmetric_check_hexagon(s, eq, a, b, a, &valid), CAT89_OK);
    T_ASSERT(valid);
    cat89_mor_release(c, f);
    cat89_mor_release(c, g);
    cat89_mor_release(c, fg);
    cat89_symmetric_release(s);
    cat89_eq_release(eq);
    cat89_category_release(c);
    return T_END() ? 0 : 1;
}
