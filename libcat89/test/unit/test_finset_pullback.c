#include "cat89.h"
#include "cat89/cone.h"
#include "cat89/limit.h"
#include "cat89/pullback.h"
#include <cat89/check.h>
#include <cat89/finset.h>
#include <stddef.h>
#include <test.h>

int cat89_test_failures = 0;

static void test_pullback(void)
{
    cat89_category *c = NULL;
    cat89_eq *eq = NULL;
    cat89_pullback *pb = NULL;
    cat89_limit *limit = NULL, *second = NULL, *third = NULL;
    cat89_cone *cone;
    const cat89_obj *a = NULL;
    const cat89_obj *b = NULL;
    const cat89_obj *z = NULL;
    const cat89_obj *pa = NULL;
    const cat89_obj *pc = NULL;
    cat89_mor *f = NULL, *other = NULL;
    cat89_mor *g = NULL;
    cat89_mor *p = NULL;
    cat89_mor *u = NULL;
    cat89_mor *id = NULL;
    size_t fm[] = {0, 1, 0};
    size_t gm[] = {0, 0, 1, 1};
    size_t hm[] = {1, 1, 1, 1};
    size_t n;
    int equal;

    T_STATUS(cat89_finset_category_new(NULL, &c, &eq), CAT89_OK);
    T_STATUS(cat89_finset_obj(c, 3, &a), CAT89_OK);
    T_STATUS(cat89_finset_obj(c, 4, &b), CAT89_OK);
    T_STATUS(cat89_finset_obj(c, 2, &z), CAT89_OK);
    T_STATUS(cat89_finset_mor(c, a, z, fm, 3, &f), CAT89_OK);
    T_STATUS(cat89_finset_mor(c, b, z, gm, 4, &g), CAT89_OK);
    T_STATUS(cat89_finset_pullback_new(c, NULL, &pb), CAT89_OK);
    T_STATUS(cat89_pullback_make(pb, f, g, &limit, &pa, NULL, &pc), CAT89_OK);
    cone = cat89_limit_cone(limit);
    T_STATUS(cat89_finset_cardinality(c, cat89_cone_apex(cone), &n), CAT89_OK);
    T_EQ_UL(n, 6);
    T_STATUS(cat89_cone_leg(cone, pa, &p), CAT89_OK);
    T_STATUS(cat89_finset_apply(c, p, 4, &n), CAT89_OK);
    T_EQ_UL(n, 2);
    T_STATUS(cat89_limit_factor(limit, cone, &u), CAT89_OK);
    T_STATUS(cat89_identity(c, cat89_cone_apex(cone), &id), CAT89_OK);
    T_STATUS(cat89_mor_equal(eq, u, id, &equal), CAT89_OK);
    T_ASSERT(equal);
    T_STATUS(cat89_pullback_make(pb, f, g, &second, NULL, NULL, NULL),
             CAT89_OK);
    T_STATUS(cat89_finset_cardinality(
                 c, cat89_cone_apex(cat89_limit_cone(second)), &n),
             CAT89_OK);
    T_EQ_UL(n, 6);
    T_STATUS(cat89_finset_mor(c, b, z, hm, 4, &other), CAT89_OK);
    T_STATUS(cat89_pullback_make(pb, f, other, &third, NULL, NULL, NULL),
             CAT89_OK);
    T_STATUS(cat89_finset_cardinality(
                 c, cat89_cone_apex(cat89_limit_cone(third)), &n),
             CAT89_OK);
    T_EQ_UL(n, 4);
    T_STATUS(cat89_finset_apply(c, p, 4, &n), CAT89_OK);
    T_EQ_UL(n, 2);
    cat89_limit_release(second);
    cat89_limit_release(third);
    cat89_mor_release(c, other);
    cat89_mor_release(c, f);
    cat89_mor_release(c, g);
    cat89_pullback_release(pb);
    cat89_mor_release(c, p);
    cat89_mor_release(c, u);
    cat89_mor_release(c, id);
    cat89_limit_release(limit);
    cat89_eq_release(eq);
    cat89_category_release(c);
}

int main(void)
{
    T_START();
    test_pullback();
    return T_END() ? 0 : 1;
}
