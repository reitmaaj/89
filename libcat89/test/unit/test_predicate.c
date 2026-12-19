#include "cat89.h"
#include "cat89/predicate.h"
#include <cat89/finset.h>
#include <stddef.h>
#include <test.h>

int cat89_test_failures = 0;

int main(void)
{
    cat89_category *c = NULL;
    cat89_eq *eq = NULL;
    cat89_predicate_doctrine *d = NULL;
    const cat89_obj *a = NULL;
    const cat89_obj *b = NULL;
    const cat89_obj *truth;
    cat89_mor *f = NULL;
    cat89_mor *p = NULL;
    cat89_mor *q = NULL;
    cat89_mor *all = NULL;
    cat89_mor *back = NULL;
    cat89_mor *top = NULL;
    cat89_mor *join = NULL;
    size_t fm[] = {0, 0, 1};
    size_t pm[] = {1, 0, 1};
    size_t n;
    int yes;

    T_START();
    T_STATUS(cat89_finset_category_new(NULL, &c, &eq), CAT89_OK);
    T_STATUS(cat89_finset_predicate_new(c, NULL, &d), CAT89_OK);
    truth = cat89_predicate_truth(d);
    T_STATUS(cat89_finset_obj(c, 3, &a), CAT89_OK);
    T_STATUS(cat89_finset_obj(c, 4, &b), CAT89_OK);
    T_STATUS(cat89_finset_mor(c, a, b, fm, 3, &f), CAT89_OK);
    T_STATUS(cat89_finset_mor(c, a, truth, pm, 3, &p), CAT89_OK);
    T_STATUS(cat89_predicate_exists(d, f, p, &q), CAT89_OK);
    T_STATUS(cat89_finset_apply(c, q, 0, &n), CAT89_OK);
    T_EQ_UL(n, 1);
    T_STATUS(cat89_finset_apply(c, q, 2, &n), CAT89_OK);
    T_EQ_UL(n, 0);
    T_STATUS(cat89_predicate_forall(d, f, p, &all), CAT89_OK);
    T_STATUS(cat89_finset_apply(c, all, 0, &n), CAT89_OK);
    T_EQ_UL(n, 0);
    T_STATUS(cat89_finset_apply(c, all, 2, &n), CAT89_OK);
    T_EQ_UL(n, 1);
    T_STATUS(cat89_predicate_reindex(d, f, q, &back), CAT89_OK);
    T_STATUS(cat89_predicate_leq(d, eq, p, back, &yes), CAT89_OK);
    T_ASSERT(yes);
    T_STATUS(cat89_predicate_top(d, b, &top), CAT89_OK);
    T_STATUS(cat89_predicate_join(d, q, all, &join), CAT89_OK);
    T_STATUS(cat89_mor_equal(eq, top, join, &yes), CAT89_OK);
    T_ASSERT(yes);
    T_STATUS(cat89_predicate_check_adjunctions(d, eq, f, p, q, &yes), CAT89_OK);
    T_ASSERT(yes);
    T_STATUS(cat89_predicate_check_adjunctions(d, eq, f, p, all, &yes),
             CAT89_OK);
    T_ASSERT(yes);
    cat89_mor_release(c, f);
    cat89_mor_release(c, p);
    cat89_mor_release(c, q);
    cat89_mor_release(c, all);
    cat89_mor_release(c, back);
    cat89_mor_release(c, top);
    cat89_mor_release(c, join);
    cat89_predicate_release(d);
    cat89_eq_release(eq);
    cat89_category_release(c);
    return T_END() ? 0 : 1;
}
