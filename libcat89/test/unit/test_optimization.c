#include "cat89.h"
#include <cat89/openopt.h>
#include <cat89/optimization.h>
#include <stddef.h>
#ifdef CAT89_TEST_HIGHS
#include <cat89/solver_highs.h>
#endif
#include <float.h>
#include <test.h>

int cat89_test_failures = 0;

static cat89_status provider(void *ctx, const cat89_opt_problem *p,
                             const cat89_opt_options *o, double *x,
                             cat89_opt_result *result)
{
    (void)p;
    (void)o;
    x[0] = *(const double *)ctx;
    *result = CAT89_OPT_OPTIMAL;
    return CAT89_OK;
}

static void test_validation(void)
{
    cat89_opt_problem *p = NULL;
    cat89_opt_variable v = {{1, 1, 0.0, 4.0}, 2.0, 1};
    size_t col = 0;
    double coefficient = 1.0;
    cat89_opt_row row = {{1, 1, 1.0, 3.0}, 1, NULL, NULL};
    double x = 2.0;
    double value = 99.0;
    double candidate = 3.0;
    cat89_opt_result result;
    size_t id;
    int valid;
    row.columns = &col;
    row.values = &coefficient;
    T_STATUS(cat89_opt_new(NULL, CAT89_OPT_MAXIMIZE, 5.0, &p), CAT89_OK);
    T_STATUS(cat89_opt_add_variable(p, &v, &id), CAT89_OK);
    T_EQ_UL(id, 0);
    T_STATUS(cat89_opt_add_row(p, &row), CAT89_OK);
    coefficient = -1.0;
    T_STATUS(cat89_opt_validate(p, &x, 1, 1e-6, &valid, &value), CAT89_OK);
    T_ASSERT(valid && value == 9.0);
    x = 1.5;
    T_STATUS(cat89_opt_validate(p, &x, 1, 1e-6, &valid, &value), CAT89_OK);
    T_ASSERT(!valid);
    T_STATUS(
        cat89_opt_solve(p, provider, &candidate, NULL, &x, 1, &result, &value),
        CAT89_OK);
    T_ASSERT(result == CAT89_OPT_OPTIMAL && x == 3.0 && value == 11.0);
    candidate = 4.0;
    T_STATUS(
        cat89_opt_solve(p, provider, &candidate, NULL, &x, 1, &result, &value),
        CAT89_CALLBACK);
    T_ASSERT(result == CAT89_OPT_UNKNOWN && x == 3.0 && value == 11.0);
    col = 1;
    T_STATUS(cat89_opt_add_row(p, &row), CAT89_INVALID);
    T_EQ_UL(cat89_opt_row_count(p), 1);
    v.bounds.lower = 8.0;
    T_STATUS(cat89_opt_add_variable(p, &v, &id), CAT89_INVALID);
    T_EQ_UL(cat89_opt_variable_count(p), 1);
    x = DBL_MAX;
    T_STATUS(cat89_opt_validate(p, &x, 1, 0.0, &valid, &value), CAT89_OK);
    T_ASSERT(!valid);
    cat89_opt_release(p);
}

static void test_glue(void)
{
    cat89_opt_problem *a = NULL;
    cat89_opt_problem *b = NULL;
    cat89_opt_problem *p = NULL;
    cat89_opt_variable v = {{1, 1, 0.0, 3.0}, 2.0, 0};
    size_t port = 0;
    size_t id;
    double x[2] = {2.0, 2.0};
    double value;
    int valid;
    T_STATUS(cat89_opt_new(NULL, CAT89_OPT_MINIMIZE, 1.0, &a), CAT89_OK);
    T_STATUS(cat89_opt_new(NULL, CAT89_OPT_MINIMIZE, 3.0, &b), CAT89_OK);
    T_STATUS(cat89_opt_add_variable(a, &v, &id), CAT89_OK);
    v.cost = 3.0;
    T_STATUS(cat89_opt_add_variable(b, &v, &id), CAT89_OK);
    T_STATUS(cat89_openopt_glue(a, b, 1, &port, &port, NULL, &p), CAT89_OK);
    T_EQ_UL(cat89_opt_variable_count(p), 2);
    T_EQ_UL(cat89_opt_row_count(p), 1);
    cat89_opt_release(a);
    cat89_opt_release(b);
    T_STATUS(cat89_opt_validate(p, x, 2, 0.0, &valid, &value), CAT89_OK);
    T_ASSERT(valid && value == 14.0);
    x[1] = 1.0;
    T_STATUS(cat89_opt_validate(p, x, 2, 0.0, &valid, &value), CAT89_OK);
    T_ASSERT(!valid);
    cat89_opt_release(p);
}

#ifdef CAT89_TEST_HIGHS
static void test_highs_family(void)
{
    cat89_opt_problem *p;
    cat89_opt_variable v = {{1, 1, 0.0, 1.0}, 0.0, 1};
    size_t columns[4] = {0, 1, 2, 3};
    double costs[4] = {2.0, 3.0, 4.0, 5.0};
    double coefficients[4] = {1.0, 3.0, 2.0, 4.0};
    cat89_opt_row r = {{0, 1, 0.0, 0.0}, 4, NULL, NULL};
    cat89_opt_result result;
    double x[4];
    double value;
    double best;
    double weight;
    double score;
    unsigned mask;
    size_t i;
    size_t id;
    unsigned budget;
    r.columns = columns;
    r.values = coefficients;
    for (budget = 0; budget <= 10; ++budget)
    {
        T_STATUS(cat89_opt_new(NULL, CAT89_OPT_MAXIMIZE, 0.0, &p), CAT89_OK);
        for (i = 0; i < 4; ++i)
        {
            v.cost = costs[i];
            T_STATUS(cat89_opt_add_variable(p, &v, &id), CAT89_OK);
        }
        r.bounds.upper = (double)budget;
        T_STATUS(cat89_opt_add_row(p, &r), CAT89_OK);
        best = 0.0;
        for (mask = 0; mask < 16; ++mask)
        {
            weight = 0.0;
            score = 0.0;
            for (i = 0; i < 4; ++i)
            {
                if (mask & (1U << i))
                {
                    weight += coefficients[i];
                    score += costs[i];
                }
            }
            if (weight <= (double)budget && score > best)
            {
                best = score;
            }
        }
        T_STATUS(cat89_opt_solve(p, cat89_solver_highs_run, NULL, NULL, x, 4,
                                 &result, &value),
                 CAT89_OK);
        T_ASSERT(result == CAT89_OPT_OPTIMAL);
        T_ASSERT(value >= best - 1e-6 && value <= best + 1e-6);
        cat89_opt_release(p);
    }
}

static void test_highs_lp(void)
{
    cat89_opt_problem *p;
    cat89_opt_variable v = {{1, 0, 0.0, 0.0}, 1.0, 0};
    size_t id;
    double coefficient = 2.0;
    cat89_opt_row r = {{0, 1, 0.0, 5.0}, 1, NULL, NULL};
    cat89_opt_result result;
    double x;
    double value;
    r.columns = &id;
    r.values = &coefficient;
    T_STATUS(cat89_opt_new(NULL, CAT89_OPT_MAXIMIZE, 0.0, &p), CAT89_OK);
    T_STATUS(cat89_opt_add_variable(p, &v, &id), CAT89_OK);
    T_STATUS(cat89_opt_solve(p, cat89_solver_highs_run, NULL, NULL, &x, 1,
                             &result, &value),
             CAT89_OK);
    T_ASSERT(result == CAT89_OPT_UNBOUNDED ||
             result == CAT89_OPT_INFEASIBLE_OR_UNBOUNDED);
    T_STATUS(cat89_opt_add_row(p, &r), CAT89_OK);
    T_STATUS(cat89_opt_solve(p, cat89_solver_highs_run, NULL, NULL, &x, 1,
                             &result, &value),
             CAT89_OK);
    T_ASSERT(result == CAT89_OPT_OPTIMAL && x > 2.499999 && x < 2.500001);
    r.bounds.has_lower = 1;
    r.bounds.has_upper = 0;
    r.bounds.lower = 6.0;
    T_STATUS(cat89_opt_add_row(p, &r), CAT89_OK);
    T_STATUS(cat89_opt_solve(p, cat89_solver_highs_run, NULL, NULL, &x, 1,
                             &result, &value),
             CAT89_OK);
    T_ASSERT(result == CAT89_OPT_INFEASIBLE);
    cat89_opt_release(p);
}
#endif

static void test_quadratic(void)
{
    cat89_opt_problem *p = NULL;
    cat89_opt_problem *q = NULL;
    cat89_opt_problem *joined = NULL;
    cat89_opt_variable v = {{0, 0, 0.0, 0.0}, -4.0, 0};
    size_t id;
    double x[2] = {2.0, 2.0};
    double value;
    int valid;
#ifdef CAT89_TEST_HIGHS
    cat89_opt_result result;
#endif
    T_STATUS(cat89_opt_new(NULL, CAT89_OPT_MINIMIZE, 5.0, &p), CAT89_OK);
    T_STATUS(cat89_opt_add_variable(p, &v, &id), CAT89_OK);
    T_STATUS(cat89_opt_set_quadratic(p, id, -2.0), CAT89_DOMAIN);
    T_STATUS(cat89_opt_set_quadratic(p, id, 2.0), CAT89_OK);
    T_STATUS(cat89_opt_validate(p, x, 1, 0.0, &valid, &value), CAT89_OK);
    T_ASSERT(valid && value == 1.0);
    T_STATUS(cat89_opt_new(NULL, CAT89_OPT_MINIMIZE, 0.0, &q), CAT89_OK);
    T_STATUS(cat89_opt_add_variable(q, &v, &id), CAT89_OK);
    T_STATUS(cat89_opt_set_quadratic(q, id, 2.0), CAT89_OK);
    T_STATUS(cat89_openopt_glue(p, q, 1, &id, &id, NULL, &joined), CAT89_OK);
    T_STATUS(cat89_opt_validate(joined, x, 2, 0.0, &valid, &value), CAT89_OK);
    T_ASSERT(valid && value == -3.0);
#ifdef CAT89_TEST_HIGHS
    T_STATUS(cat89_opt_solve(joined, cat89_solver_highs_run, NULL, NULL, x, 2,
                             &result, &value),
             CAT89_OK);
    T_ASSERT(result == CAT89_OPT_OPTIMAL);
    T_ASSERT(x[0] > 1.99999 && x[0] < 2.00001);
    T_ASSERT(x[1] > 1.99999 && x[1] < 2.00001);
#endif
    cat89_opt_release(joined);
    cat89_opt_release(q);
    cat89_opt_release(p);
}

#ifdef CAT89_TEST_HIGHS
static void test_diagnostics(void)
{
    cat89_opt_problem *p = NULL;
    cat89_opt_variable v = {{1, 0, 0.0, 0.0}, 1.0, 0};
    size_t id;
    double coefficient = 1.0;
    cat89_opt_row row = {{1, 0, 3.0, 0.0}, 1, NULL, NULL};
    double warm = 4.0;
    double x = -1.0;
    double value = -1.0;
    double cd = -999.0;
    double rd = -999.0;
    cat89_opt_result result;
    cat89_solver_highs_info info;
    row.columns = &id;
    row.values = &coefficient;
    T_STATUS(cat89_opt_new(NULL, CAT89_OPT_MINIMIZE, 0.0, &p), CAT89_OK);
    T_STATUS(cat89_opt_add_variable(p, &v, &id), CAT89_OK);
    T_STATUS(cat89_opt_add_row(p, &row), CAT89_OK);
    T_STATUS(cat89_solver_highs_solve(p, NULL, &warm, 1, &x, 1, &result, &value,
                                      &cd, 1, &rd, 1, &info),
             CAT89_OK);
    T_ASSERT(result == CAT89_OPT_OPTIMAL && info.has_dual);
    T_ASSERT(x > 2.999999 && x < 3.000001);
    T_ASSERT(cd > -1e-6 && cd < 1e-6);
    T_ASSERT(rd > 0.999999 && rd < 1.000001);
    warm = 2.0;
    T_STATUS(cat89_solver_highs_solve(p, NULL, &warm, 1, &x, 1, &result, &value,
                                      &cd, 1, &rd, 1, &info),
             CAT89_DOMAIN);
    T_ASSERT(result == CAT89_OPT_UNKNOWN && !info.has_dual);
    T_ASSERT(x > 2.999999 && x < 3.000001);
    cat89_opt_release(p);
}
#endif

static void test_parameters(void)
{
    cat89_opt_problem *p = NULL;
    cat89_opt_variable v = {{1, 1, 0.0, 9.0}, 2.0, 0};
    cat89_opt_bounds bound = {0, 1, 0.0, 4.0};
    cat89_opt_row r = {{0, 1, 0.0, 5.0}, 1, NULL, NULL};
    size_t id;
    double coefficient = 1.0;
    double x = 4.0;
    double value;
    int valid;
#ifdef CAT89_TEST_HIGHS
    cat89_opt_result result;
    cat89_solver_highs_session *session = NULL;
#endif
    r.columns = &id;
    r.values = &coefficient;
    T_STATUS(cat89_opt_new(NULL, CAT89_OPT_MAXIMIZE, 0.0, &p), CAT89_OK);
    T_STATUS(cat89_opt_add_variable(p, &v, &id), CAT89_OK);
    T_STATUS(cat89_opt_add_row(p, &r), CAT89_OK);
#ifdef CAT89_TEST_HIGHS
    T_STATUS(cat89_solver_highs_session_new(&session), CAT89_OK);
    T_STATUS(cat89_opt_solve(p, cat89_solver_highs_session_run, session, NULL,
                             &x, 1, &result, &value),
             CAT89_OK);
    T_ASSERT(result == CAT89_OPT_OPTIMAL && x > 4.999999 && x < 5.000001);
#endif
    T_STATUS(cat89_opt_set_row_bounds(p, 0, bound), CAT89_OK);
    T_STATUS(cat89_opt_set_cost(p, 0, 3.0), CAT89_OK);
    T_STATUS(cat89_opt_set_offset(p, 1.0), CAT89_OK);
    x = 4.0;
    T_STATUS(cat89_opt_validate(p, &x, 1, 0.0, &valid, &value), CAT89_OK);
    T_ASSERT(valid && value == 13.0);
#ifdef CAT89_TEST_HIGHS
    T_STATUS(cat89_opt_solve(p, cat89_solver_highs_session_run, session, NULL,
                             &x, 1, &result, &value),
             CAT89_OK);
    T_ASSERT(result == CAT89_OPT_OPTIMAL && value > 12.999999 &&
             value < 13.000001);
    T_STATUS(cat89_opt_add_row(p, &r), CAT89_OK);
    T_STATUS(cat89_opt_solve(p, cat89_solver_highs_session_run, session, NULL,
                             &x, 1, &result, &value),
             CAT89_DOMAIN);
    T_ASSERT(result == CAT89_OPT_UNKNOWN);
    cat89_solver_highs_session_reset(session);
    T_STATUS(cat89_opt_solve(p, cat89_solver_highs_session_run, session, NULL,
                             &x, 1, &result, &value),
             CAT89_OK);
    T_ASSERT(result == CAT89_OPT_OPTIMAL);
    cat89_solver_highs_session_release(session);
#endif
    cat89_opt_release(p);
}

int main(void)
{
    T_START();
    test_validation();
    test_glue();
    test_quadratic();
    test_parameters();
#ifdef CAT89_TEST_HIGHS
    test_highs_family();
    test_highs_lp();
    test_diagnostics();
#endif
    return T_END() ? 0 : 1;
}
