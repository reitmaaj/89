#include "cat89.h"
#include "cat89/iso.h"
#include "cat89/monoidal.h"
#include "cat89/symmetric.h"
#include <cat89/check.h>
#include <cat89/finset.h>
#include <stddef.h>
#include <test.h>

int cat89_test_failures = 0;

static cat89_status associate(void *ctx, const cat89_obj *a, const cat89_obj *b,
                              const cat89_obj *c, cat89_iso **out)
{
    return cat89_monoidal_associate(ctx, a, b, c, out);
}

static cat89_status left(void *ctx, const cat89_obj *a, cat89_iso **out)
{
    return cat89_monoidal_left_unit(ctx, a, out);
}

static cat89_status right(void *ctx, const cat89_obj *a, cat89_iso **out)
{
    return cat89_monoidal_right_unit(ctx, a, out);
}

int main(void)
{
    static const cat89_monoidal_coherence_ops ops = {associate, left, right,
                                                     NULL};
    cat89_category *c = NULL;
    cat89_eq *eq = NULL;
    cat89_symmetric *s = NULL;
    cat89_monoidal *strict;
    cat89_monoidal *general = NULL;
    cat89_iso *iso = NULL;
    const cat89_obj *a;
    const cat89_obj *b;
    const cat89_obj *d;
    const cat89_obj *z;
    int valid;

    T_START();
    T_STATUS(cat89_finset_category_new(NULL, &c, &eq), CAT89_OK);
    T_STATUS(cat89_finset_cartesian_new(c, NULL, &s), CAT89_OK);
    strict = cat89_symmetric_monoidal(s);
    T_ASSERT(cat89_monoidal_is_strict(strict));
    T_STATUS(cat89_monoidal_new_coherent(cat89_monoidal_tensor(strict),
                                         cat89_monoidal_unit(strict), &ops,
                                         strict, NULL, &general),
             CAT89_OK);
    T_ASSERT(!cat89_monoidal_is_strict(general));
    T_STATUS(cat89_finset_obj(c, 2, &a), CAT89_OK);
    T_STATUS(cat89_finset_obj(c, 3, &b), CAT89_OK);
    T_STATUS(cat89_finset_obj(c, 4, &d), CAT89_OK);
    T_STATUS(cat89_finset_obj(c, 0, &z), CAT89_OK);
    T_STATUS(cat89_monoidal_associate(general, a, b, d, &iso), CAT89_OK);
    T_STATUS(cat89_check_iso(iso, eq, &valid), CAT89_OK);
    T_ASSERT(valid);
    cat89_iso_release(iso);
    T_STATUS(cat89_monoidal_check_triangle(general, eq, a, b, &valid),
             CAT89_OK);
    T_ASSERT(valid);
    T_STATUS(cat89_monoidal_check_pentagon(general, eq, a, b, d, a, &valid),
             CAT89_OK);
    T_ASSERT(valid);
    T_STATUS(cat89_monoidal_check_pentagon(general, eq, a, z, d, a, &valid),
             CAT89_OK);
    T_ASSERT(valid);
    T_STATUS(cat89_monoidal_check_obj(NULL, a, b, d, &valid), CAT89_INVALID);
    T_ASSERT(!valid);
    T_STATUS(cat89_monoidal_check_mor(NULL, eq, NULL, NULL, NULL, &valid),
             CAT89_INVALID);
    T_ASSERT(!valid);
    T_STATUS(cat89_monoidal_check_obj(general, a, b, d, &valid),
             CAT89_NOT_SUPPORTED);
    T_ASSERT(!valid);
    cat89_monoidal_release(general);
    cat89_symmetric_release(s);
    cat89_eq_release(eq);
    cat89_category_release(c);
    return T_END() ? 0 : 1;
}
