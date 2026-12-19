#include "cat89.h"
#include <cat89/constraint.h>
#include <cat89/solver_native.h>
#include <stddef.h>
#ifdef CAT89_TEST_Z3
#include <cat89/solver_z3.h>
#endif
#include <test.h>

int cat89_test_failures = 0;

static cat89_status bad_solver(void *ctx, const cat89_constraint_problem *p,
                               const cat89_constraint_options *options,
                               size_t *a, cat89_constraint_result *out)
{
    (void)ctx;
    (void)p;
    (void)options;
    a[0] = 999;
    *out = CAT89_CONSTRAINT_SAT;
    return CAT89_OK;
}

static void test_outcomes(void)
{
    cat89_constraint_problem *p = NULL;
    cat89_constraint_options limit = {1, 0};
    cat89_constraint_result result;
    size_t variable;
    size_t a[2] = {99, 99};
    size_t vars[2] = {0, 1};
    size_t allowed[2] = {1, 2};
    int valid;

    T_STATUS(cat89_constraint_new(NULL, &p), CAT89_OK);
    T_STATUS(cat89_constraint_variable(p, 3, &variable), CAT89_OK);
    T_EQ_UL(variable, 0);
    T_STATUS(cat89_constraint_variable(p, 3, &variable), CAT89_OK);
    T_EQ_UL(variable, 1);
    T_STATUS(cat89_constraint_table(p, 2, vars, 1, allowed), CAT89_OK);
    allowed[0] = 0; /* The problem owns a copy. */
    T_STATUS(cat89_constraint_unequal(p, 0, 1), CAT89_OK);
    T_STATUS(cat89_constraint_solve(p, cat89_solver_native_run, NULL, &limit, a,
                                    2, &result),
             CAT89_OK);
    T_ASSERT(result == CAT89_CONSTRAINT_UNKNOWN);
    T_EQ_UL(a[0], 99);
    T_EQ_UL(a[1], 99);
    T_STATUS(cat89_constraint_solve(p, bad_solver, NULL, NULL, a, 2, &result),
             CAT89_CALLBACK);
    T_ASSERT(result == CAT89_CONSTRAINT_UNKNOWN);
    T_EQ_UL(a[0], 99);
    T_STATUS(cat89_constraint_solve(p, cat89_solver_native_run, NULL, NULL, a,
                                    2, &result),
             CAT89_OK);
    T_ASSERT(result == CAT89_CONSTRAINT_SAT);
    T_EQ_UL(a[0], 1);
    T_EQ_UL(a[1], 2);
    T_STATUS(cat89_constraint_validate(p, a, 2, &valid), CAT89_OK);
    T_ASSERT(valid);
    T_STATUS(cat89_constraint_equal(p, 0, 1), CAT89_OK);
    T_STATUS(cat89_constraint_solve(p, cat89_solver_native_run, NULL, NULL, a,
                                    2, &result),
             CAT89_OK);
    T_ASSERT(result == CAT89_CONSTRAINT_UNSAT);
    T_EQ_UL(a[0], 1);
    T_EQ_UL(a[1], 2);
    cat89_constraint_release(p);
}

static void test_empty_and_errors(void)
{
    cat89_constraint_problem *p = NULL;
    cat89_constraint_result result;
    size_t v;
    size_t value = 3;
    size_t var = 0;
    size_t a = 99;
    cat89_constraint_options timeout = {0, 1};

    T_STATUS(cat89_constraint_new(NULL, &p), CAT89_OK);
    T_STATUS(cat89_constraint_solve(p, cat89_solver_native_run, NULL, NULL,
                                    NULL, 0, &result),
             CAT89_OK);
    T_ASSERT(result == CAT89_CONSTRAINT_SAT);
    T_STATUS(cat89_constraint_table(p, 0, NULL, 1, NULL), CAT89_OK);
    T_STATUS(cat89_constraint_table(p, 0, NULL, 0, NULL), CAT89_OK);
    T_STATUS(cat89_constraint_solve(p, cat89_solver_native_run, NULL, NULL,
                                    NULL, 0, &result),
             CAT89_OK);
    T_ASSERT(result == CAT89_CONSTRAINT_UNSAT);
    cat89_constraint_release(p);
    p = NULL;
    T_STATUS(cat89_constraint_new(NULL, &p), CAT89_OK);
    T_STATUS(cat89_constraint_variable(p, 0, &v), CAT89_OK);
    T_STATUS(cat89_constraint_equal(p, 0, 1), CAT89_INVALID);
    T_STATUS(cat89_constraint_table(p, 1, &var, 1, &value), CAT89_DOMAIN);
    T_EQ_UL(cat89_constraint_relation_count(p), 0);
    T_STATUS(cat89_constraint_solve(p, cat89_solver_native_run, NULL, &timeout,
                                    &a, 1, &result),
             CAT89_NOT_SUPPORTED);
    T_ASSERT(result == CAT89_CONSTRAINT_UNKNOWN);
    T_STATUS(cat89_constraint_solve(p, cat89_solver_native_run, NULL, NULL, &a,
                                    1, &result),
             CAT89_OK);
    T_ASSERT(result == CAT89_CONSTRAINT_UNSAT);
    T_EQ_UL(a, 99);
    cat89_constraint_release(p);
}

static void test_finite_tables(void)
{
    unsigned mask;
    size_t i;
    size_t n;
    size_t vars[2] = {0, 1};
    size_t tuples[8];
    size_t v;
    size_t a[2];
    cat89_constraint_problem *p;
    cat89_constraint_result result;
#ifdef CAT89_TEST_Z3
    cat89_constraint_result z3;
    size_t b[2];
    int valid;
#endif

    for (mask = 0; mask < 16; ++mask)
    {
        n = 0;
        for (i = 0; i < 4; ++i)
        {
            if ((mask & (1U << i)) != 0)
            {
                tuples[n * 2] = i / 2;
                tuples[n * 2 + 1] = i % 2;
                ++n;
            }
        }
        p = NULL;
        T_STATUS(cat89_constraint_new(NULL, &p), CAT89_OK);
        T_STATUS(cat89_constraint_variable(p, 2, &v), CAT89_OK);
        T_STATUS(cat89_constraint_variable(p, 2, &v), CAT89_OK);
        T_STATUS(cat89_constraint_table(p, 2, vars, n, tuples), CAT89_OK);
        T_STATUS(cat89_constraint_solve(p, cat89_solver_native_run, NULL, NULL,
                                        a, 2, &result),
                 CAT89_OK);
        T_ASSERT(result ==
                 (mask == 0 ? CAT89_CONSTRAINT_UNSAT : CAT89_CONSTRAINT_SAT));
#ifdef CAT89_TEST_Z3
        T_STATUS(cat89_constraint_solve(p, cat89_solver_z3_run, NULL, NULL, b,
                                        2, &z3),
                 CAT89_OK);
        T_ASSERT(z3 == result);
        if (z3 == CAT89_CONSTRAINT_SAT)
        {
            T_STATUS(cat89_constraint_validate(p, b, 2, &valid), CAT89_OK);
            T_ASSERT(valid);
        }
#endif
        cat89_constraint_release(p);
    }
}

int main(void)
{
    T_START();
    test_outcomes();
    test_empty_and_errors();
    test_finite_tables();
    return T_END() ? 0 : 1;
}
