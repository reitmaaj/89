#include "cat89.h"
#include "cat89/optimization.h"
#include <cat89/lexopt.h>
#include <stddef.h>
#ifdef CAT89_TEST_HIGHS
#include <cat89/solver_highs.h>
#endif
#include <test.h>

int cat89_test_failures = 0;

/* Exhaustive oracle for x,y in {0,1,2,3}, independent of HiGHS. */
struct oracle
{
    size_t calls;
    size_t stop_at;
};

static cat89_status enumerate(void *ctx, const cat89_opt_problem *p,
                              const cat89_opt_options *options, double *out,
                              cat89_opt_result *result)
{
    struct oracle *o = ctx;
    int i;
    int j;
    double x[2];
    double score;
    double best = 0.0;
    int valid;
    int found = 0;
    cat89_opt_sense sense;
    double offset;
    ++o->calls;
    if (o->calls == o->stop_at)
    {
        *result = CAT89_OPT_UNKNOWN;
        return CAT89_OK;
    }
    if (cat89_opt_objective(p, &sense, &offset) != CAT89_OK ||
        sense != CAT89_OPT_MINIMIZE || offset != 0.0 ||
        cat89_opt_variable_count(p) != 2)
    {
        return CAT89_CALLBACK;
    }
    for (i = 0; i <= 3; ++i)
    {
        for (j = 0; j <= 3; ++j)
        {
            x[0] = (double)i;
            x[1] = (double)j;
            if (cat89_opt_validate(p, x, 2, options->tolerance, &valid,
                                   &score) != CAT89_OK)
            {
                return CAT89_CALLBACK;
            }
            if (valid && (!found || score < best))
            {
                out[0] = x[0];
                out[1] = x[1];
                best = score;
                found = 1;
            }
        }
    }
    *result = found ? CAT89_OPT_OPTIMAL : CAT89_OPT_INFEASIBLE;
    return CAT89_OK;
}

static cat89_opt_problem *model(void)
{
    cat89_opt_problem *p = NULL;
    cat89_opt_variable v = {{1, 1, 0.0, 3.0}, 7.0, 1};
    const size_t cols[2] = {0, 1};
    const double vals[2] = {1.0, 1.0};
    cat89_opt_row row = {{0, 1, 0.0, 3.0}, 2, NULL, NULL};
    size_t id;
    row.columns = cols;
    row.values = vals;
    if (cat89_opt_new(NULL, CAT89_OPT_MAXIMIZE, 42.0, &p) != CAT89_OK ||
        cat89_opt_add_variable(p, &v, &id) != CAT89_OK ||
        cat89_opt_add_variable(p, &v, &id) != CAT89_OK ||
        cat89_opt_add_row(p, &row) != CAT89_OK)
    {
        cat89_opt_release(p);
        return NULL;
    }
    return p;
}

static void stage_family(cat89_opt_solver solver, void *ctx)
{
    cat89_opt_problem *p = model();
    size_t c0 = 0;
    size_t c1 = 1;
    double one = 1.0;
    cat89_lexopt_stage stage[2] = {{CAT89_OPT_MAXIMIZE, 1, NULL, NULL, 0.0},
                                   {CAT89_OPT_MAXIMIZE, 1, NULL, NULL, 0.0}};
    double x[2];
    double optima[2];
    size_t completed;
    int allowance;
    cat89_opt_result result;
    cat89_status status;
    cat89_opt_variable old;
    cat89_opt_sense sense;
    double offset;
    stage[0].columns = &c0;
    stage[0].values = &one;
    stage[1].columns = &c1;
    stage[1].values = &one;
    T_ASSERT(p != NULL);
    if (!p)
    {
        return;
    }
    for (allowance = 0; allowance <= 3; ++allowance)
    {
        stage[0].degradation = (double)allowance;
        status = cat89_lexopt_solve(p, 2, stage, solver, ctx, NULL, NULL, x, 2,
                                    optima, 2, &completed, &result);
        T_STATUS(status, CAT89_OK);
        if (status != CAT89_OK)
        {
            cat89_opt_release(p);
            return;
        }
        T_ASSERT(result == CAT89_OPT_OPTIMAL);
        T_EQ_UL(completed, 2);
        if (result != CAT89_OPT_OPTIMAL || completed != 2)
        {
            cat89_opt_release(p);
            return;
        }
        T_ASSERT(optima[0] > 2.999999 && optima[0] < 3.000001);
        T_ASSERT(optima[1] > (double)allowance - 1e-6 &&
                 optima[1] < (double)allowance + 1e-6);
        T_ASSERT(x[0] > 3.0 - (double)allowance - 1e-6 &&
                 x[0] < 3.0 - (double)allowance + 1e-6);
        T_ASSERT(x[1] > (double)allowance - 1e-6 &&
                 x[1] < (double)allowance + 1e-6);
    }
    stage[0].sense = CAT89_OPT_MINIMIZE;
    stage[0].degradation = 0.0;
    status = cat89_lexopt_solve(p, 2, stage, solver, ctx, NULL, NULL, x, 2,
                                optima, 2, &completed, &result);
    T_STATUS(status, CAT89_OK);
    if (status != CAT89_OK)
    {
        cat89_opt_release(p);
        return;
    }
    T_ASSERT(result == CAT89_OPT_OPTIMAL && completed == 2);
    if (result != CAT89_OPT_OPTIMAL || completed != 2)
    {
        cat89_opt_release(p);
        return;
    }
    T_ASSERT(x[0] > -1e-6 && x[0] < 1e-6);
    T_ASSERT(x[1] > 2.999999 && x[1] < 3.000001);
    status = cat89_opt_objective(p, &sense, &offset);
    T_STATUS(status, CAT89_OK);
    if (status == CAT89_OK)
    {
        T_ASSERT(sense == CAT89_OPT_MAXIMIZE && offset == 42.0);
    }
    status = cat89_opt_variable_at(p, 0, &old);
    T_STATUS(status, CAT89_OK);
    if (status == CAT89_OK)
    {
        T_ASSERT(old.cost == 7.0);
    }
    T_EQ_UL(cat89_opt_row_count(p), 1);
    cat89_opt_release(p);
}

static void incomplete(void)
{
    cat89_opt_problem *p = model();
    struct oracle o = {0, 2};
    const size_t col = 0;
    const double one = 1.0;
    cat89_lexopt_stage stage[2] = {{CAT89_OPT_MAXIMIZE, 1, NULL, NULL, 0.0},
                                   {CAT89_OPT_MINIMIZE, 1, NULL, NULL, 0.0}};
    double x[2] = {777.0, 888.0};
    double optima[2] = {111.0, 222.0};
    size_t completed;
    cat89_opt_result result;
    cat89_opt_options gap = {1e-6, 0.1, 0};
    stage[0].columns = &col;
    stage[0].values = &one;
    stage[1].columns = &col;
    stage[1].values = &one;
    T_ASSERT(p != NULL);
    if (!p)
    {
        return;
    }
    T_STATUS(cat89_lexopt_solve(p, 2, stage, enumerate, &o, NULL, NULL, x, 2,
                                optima, 2, &completed, &result),
             CAT89_OK);
    T_EQ_UL(completed, 1);
    T_ASSERT(result == CAT89_OPT_UNKNOWN);
    T_ASSERT(x[0] == 777.0 && x[1] == 888.0);
    T_ASSERT(optima[0] == 111.0 && optima[1] == 222.0);
    o.calls = 0;
    T_STATUS(cat89_lexopt_solve(p, 2, stage, enumerate, &o, &gap, NULL, x, 2,
                                optima, 2, &completed, &result),
             CAT89_INVALID);
    T_EQ_UL(o.calls, 0);
    stage[1].degradation = -1.0;
    T_STATUS(cat89_lexopt_solve(p, 2, stage, enumerate, &o, NULL, NULL, x, 2,
                                optima, 2, &completed, &result),
             CAT89_INVALID);
    T_EQ_UL(o.calls, 0);
    cat89_opt_release(p);
}

int main(void)
{
    struct oracle o = {0, 0};
    T_START();
    stage_family(enumerate, &o);
    incomplete();
#ifdef CAT89_TEST_HIGHS
    stage_family(cat89_solver_highs_run, NULL);
#endif
    return T_END() ? 0 : 1;
}
