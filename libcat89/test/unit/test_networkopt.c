#include "cat89.h"
#include "cat89/optimization.h"
#include <cat89/networkopt.h>
#include <stddef.h>
#ifdef CAT89_TEST_HIGHS
#include <cat89/solver_highs.h>
#endif
#include <test.h>

int cat89_test_failures = 0;

static void test_network(void)
{
    const double balance[3] = {-2.0, 0.0, 2.0};
    const cat89_networkopt_arc arc[4] = {{0, 1, {{1, 1, 0.0, 3.0}, 1.0, 0}},
                                         {1, 2, {{1, 1, 0.0, 3.0}, 2.0, 0}},
                                         {0, 2, {{1, 1, 0.0, 3.0}, 4.0, 0}},
                                         {1, 1, {{1, 1, 0.0, 3.0}, 0.0, 0}}};
    cat89_opt_problem *p = NULL;
    double x[4] = {2.0, 2.0, 0.0, 1.0};
    double value;
    int valid;
    cat89_opt_row r;
    cat89_status status;
#ifdef CAT89_TEST_HIGHS
    cat89_opt_result result;
#endif
    T_STATUS(cat89_networkopt_model(3, balance, 4, arc, NULL, &p), CAT89_OK);
    T_EQ_UL(cat89_opt_variable_count(p), 4);
    T_EQ_UL(cat89_opt_row_count(p), 3);
    status = cat89_opt_row_at(p, 1, &r);
    T_STATUS(status, CAT89_OK);
    if (status != CAT89_OK)
    {
        cat89_opt_release(p);
        return;
    }
    T_EQ_UL(r.count, 2);
    T_ASSERT(r.columns != NULL && r.values != NULL);
    if (r.count == 2 && r.columns != NULL && r.values != NULL)
    {
        T_EQ_UL(r.columns[0], 0);
        T_EQ_UL(r.columns[1], 1);
        T_ASSERT(r.values[0] == 1.0 && r.values[1] == -1.0);
    }
    T_STATUS(cat89_opt_validate(p, x, 4, 0.0, &valid, &value), CAT89_OK);
    T_ASSERT(valid && value == 6.0);
    x[1] = 1.0;
    T_STATUS(cat89_opt_validate(p, x, 4, 0.0, &valid, &value), CAT89_OK);
    T_ASSERT(!valid);
#ifdef CAT89_TEST_HIGHS
    T_STATUS(cat89_opt_solve(p, cat89_solver_highs_run, NULL, NULL, x, 4,
                             &result, &value),
             CAT89_OK);
    T_ASSERT(result == CAT89_OPT_OPTIMAL && value > 5.999999 &&
             value < 6.000001);
#endif
    cat89_opt_release(p);
}

static void test_assignment(void)
{
    const cat89_networkopt_choice choice[4] = {
        {0, 0, 3.0}, {0, 1, 1.0}, {1, 0, 2.0}, {1, 1, 5.0}};
    cat89_opt_problem *p = NULL;
    double x[7] = {0.0, 1.0, 1.0, 0.0, 1.0, 1.0, 0.0};
    double value;
    int valid;
#ifdef CAT89_TEST_HIGHS
    cat89_opt_result result;
#endif
    T_STATUS(cat89_networkopt_assignment(2, 3, 4, choice, NULL, &p), CAT89_OK);
    T_EQ_UL(cat89_opt_variable_count(p), 7);
    T_EQ_UL(cat89_opt_row_count(p), 6);
    T_STATUS(cat89_opt_validate(p, x, 7, 0.0, &valid, &value), CAT89_OK);
    T_ASSERT(valid && value == 3.0);
    x[2] = 0.0;
    x[3] = 1.0;
    T_STATUS(cat89_opt_validate(p, x, 7, 0.0, &valid, &value), CAT89_OK);
    T_ASSERT(!valid);
#ifdef CAT89_TEST_HIGHS
    T_STATUS(cat89_opt_solve(p, cat89_solver_highs_run, NULL, NULL, x, 7,
                             &result, &value),
             CAT89_OK);
    T_ASSERT(result == CAT89_OPT_OPTIMAL && value > 2.999999 &&
             value < 3.000001);
#endif
    cat89_opt_release(p);
    p = NULL;
    T_STATUS(cat89_networkopt_assignment(1, 1, 4, choice, NULL, &p),
             CAT89_INVALID);
    T_ASSERT(p == NULL);
}

static void test_empty(void)
{
    cat89_opt_problem *p = NULL;
    int valid;
    double value;
    const double balance[1] = {1.0};
    T_STATUS(cat89_networkopt_model(0, NULL, 0, NULL, NULL, &p), CAT89_OK);
    T_STATUS(cat89_opt_validate(p, NULL, 0, 0.0, &valid, &value), CAT89_OK);
    T_ASSERT(valid && value == 0.0);
    cat89_opt_release(p);
    T_STATUS(cat89_networkopt_model(1, balance, 0, NULL, NULL, &p), CAT89_OK);
    T_STATUS(cat89_opt_validate(p, NULL, 0, 0.0, &valid, &value), CAT89_OK);
    T_ASSERT(!valid);
    cat89_opt_release(p);
}

int main(void)
{
    T_START();
    test_network();
    test_assignment();
    test_empty();
    return T_END() ? 0 : 1;
}
