#include "cat89.h"
#include "cat89/constraint.h"
#include <cat89/finset.h>
#include <cat89/finset_query.h>
#include <cat89/solver_native.h>
#include <stddef.h>
#ifdef CAT89_TEST_Z3
#include <cat89/solver_z3.h>
#endif
#include <test.h>

int cat89_test_failures = 0;

static void factorization(cat89_constraint_solver solver)
{
    cat89_category *c = NULL;
    cat89_eq *eq = NULL;
    const cat89_obj *a;
    const cat89_obj *b;
    const cat89_obj *d;
    const cat89_obj *zero;
    cat89_mor *f = NULL;
    cat89_mor *g = NULL;
    cat89_mor *h = NULL;
    cat89_mor *bad = NULL;
    cat89_mor *witness = NULL;
    cat89_mor *composite = NULL;
    cat89_mor *empty = NULL;
    cat89_constraint_result result;
    size_t fm[3] = {0, 1, 0};
    size_t gm[4] = {0, 1, 1, 0};
    size_t hm[3] = {1, 0, 1};
    size_t bm[3] = {1, 0, 0};
    int equal;

    T_STATUS(cat89_finset_category_new(NULL, &c, &eq), CAT89_OK);
    T_STATUS(cat89_finset_obj(c, 3, &a), CAT89_OK);
    T_STATUS(cat89_finset_obj(c, 4, &b), CAT89_OK);
    T_STATUS(cat89_finset_obj(c, 2, &d), CAT89_OK);
    T_STATUS(cat89_finset_obj(c, 0, &zero), CAT89_OK);
    T_STATUS(cat89_finset_mor(c, a, b, fm, 3, &f), CAT89_OK);
    T_STATUS(cat89_finset_mor(c, b, d, gm, 4, &g), CAT89_OK);
    T_STATUS(cat89_finset_mor(c, a, d, hm, 3, &h), CAT89_OK);
    T_STATUS(cat89_finset_mor(c, a, d, bm, 3, &bad), CAT89_OK);

    T_STATUS(cat89_finset_query_right(c, g, h, solver, NULL, NULL, NULL,
                                      &result, &witness),
             CAT89_OK);
    T_ASSERT(result == CAT89_CONSTRAINT_SAT);
    T_STATUS(cat89_compose(c, g, witness, &composite), CAT89_OK);
    T_STATUS(cat89_mor_equal(eq, composite, h, &equal), CAT89_OK);
    T_ASSERT(equal);
    cat89_mor_release(c, composite);
    cat89_mor_release(c, witness);

    T_STATUS(cat89_finset_query_left(c, f, h, solver, NULL, NULL, NULL, &result,
                                     &witness),
             CAT89_OK);
    T_ASSERT(result == CAT89_CONSTRAINT_SAT);
    T_STATUS(cat89_compose(c, witness, f, &composite), CAT89_OK);
    T_STATUS(cat89_mor_equal(eq, composite, h, &equal), CAT89_OK);
    T_ASSERT(equal);
    cat89_mor_release(c, composite);
    cat89_mor_release(c, witness);

    T_STATUS(cat89_finset_query_left(c, f, bad, solver, NULL, NULL, NULL,
                                     &result, &witness),
             CAT89_OK);
    T_ASSERT(result == CAT89_CONSTRAINT_UNSAT);
    T_ASSERT(witness == NULL);

    T_STATUS(cat89_finset_mor(c, zero, d, NULL, 0, &empty), CAT89_OK);
    T_STATUS(cat89_finset_query_right(c, empty, h, solver, NULL, NULL, NULL,
                                      &result, &witness),
             CAT89_OK);
    T_ASSERT(result == CAT89_CONSTRAINT_UNSAT);
    T_ASSERT(witness == NULL);
    T_STATUS(cat89_finset_query_right(c, empty, empty, solver, NULL, NULL, NULL,
                                      &result, &witness),
             CAT89_OK);
    T_ASSERT(result == CAT89_CONSTRAINT_SAT);
    cat89_mor_release(c, witness);

    T_STATUS(cat89_finset_query_right(c, g, f, solver, NULL, NULL, NULL,
                                      &result, &witness),
             CAT89_DOMAIN);
    T_ASSERT(result == CAT89_CONSTRAINT_UNKNOWN);
    T_ASSERT(witness == NULL);
    cat89_mor_release(c, empty);
    cat89_mor_release(c, bad);
    cat89_mor_release(c, h);
    cat89_mor_release(c, g);
    cat89_mor_release(c, f);
    cat89_eq_release(eq);
    cat89_category_release(c);
}

int main(void)
{
    T_START();
    factorization(cat89_solver_native_run);
#ifdef CAT89_TEST_Z3
    factorization(cat89_solver_z3_run);
#endif
    return T_END() ? 0 : 1;
}
