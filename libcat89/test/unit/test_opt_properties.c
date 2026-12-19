#include "cat89.h"
#include <cat89/networkopt.h>
#include <cat89/openopt.h>
#include <cat89/optimization.h>
#include <cat89/polyrel.h>
#include <cat89/rewrite_opt.h>
#ifdef CAT89_TEST_HIGHS
#include <cat89/solver_highs.h>
#endif
#include <float.h>
#include <stdlib.h>
#include <test.h>

int cat89_test_failures = 0;

struct fault
{
    size_t calls;
    size_t fail;
    size_t live;
};

static int fails(struct fault *f)
{
    ++f->calls;
    return f->calls == f->fail;
}

static void *fault_alloc(void *ctx, size_t n)
{
    struct fault *f = ctx;
    void *p;
    if (fails(f))
    {
        return NULL;
    }
    p = malloc(n);
    if (p)
    {
        ++f->live;
    }
    return p;
}

static void *fault_realloc(void *ctx, void *old, size_t n)
{
    struct fault *f = ctx;
    void *p;
    int fresh = old == NULL;
    if (fails(f))
    {
        return NULL;
    }
    p = realloc(old, n);
    if (p && fresh)
    {
        ++f->live;
    }
    return p;
}

static void fault_free(void *ctx, void *p)
{
    struct fault *f = ctx;
    if (p)
    {
        T_ASSERT(f->live > 0);
        --f->live;
        free(p);
    }
}

static cat89_allocator allocator_for(struct fault *f)
{
    cat89_allocator a;
    a.ctx = f;
    a.alloc = fault_alloc;
    a.realloc = fault_realloc;
    a.free = fault_free;
    return a;
}

static cat89_opt_problem *two_variables(const cat89_allocator *a,
                                        cat89_opt_sense sense)
{
    cat89_opt_problem *p = NULL;
    const cat89_opt_variable v = {{0, 0, 0.0, 0.0}, 0.0, 0};
    size_t id;
    if (cat89_opt_new(a, sense, 0.0, &p) != CAT89_OK)
    {
        return NULL;
    }
    if (cat89_opt_add_variable(p, &v, &id) != CAT89_OK ||
        cat89_opt_add_variable(p, &v, &id) != CAT89_OK)
    {
        cat89_opt_release(p);
        return NULL;
    }
    return p;
}

static void factor_faults(void)
{
    const size_t cols[2] = {0, 1};
    const double vals[2] = {2.0, -3.0};
    size_t fail;
    for (fail = 1; fail < 64; ++fail)
    {
        struct fault tracker = {0, 0, 0};
        cat89_allocator a;
        cat89_opt_problem *p;
        size_t id = 999;
        cat89_status s;
        size_t calls;
        double x[3] = {4.0, 3.0, 0.0};
        double obj = -999.0;
        int valid;
        a = allocator_for(&tracker);
        p = two_variables(&a, CAT89_OPT_MINIMIZE);
        T_ASSERT(p != NULL);
        if (!p)
        {
            return;
        }
        tracker.calls = 0;
        tracker.fail = fail;
        s = cat89_opt_add_square(p, 2, cols, vals, 1.0, 2.0, &id);
        calls = tracker.calls;
        if (s == CAT89_OK)
        {
            T_EQ_UL(id, 2);
            T_EQ_UL(cat89_opt_variable_count(p), 3);
            T_EQ_UL(cat89_opt_row_count(p), 1);
            T_STATUS(cat89_opt_validate(p, x, 3, 0.0, &valid, &obj), CAT89_OK);
            T_ASSERT(valid && obj == 0.0);
        }
        else
        {
            T_STATUS(s, CAT89_NOMEM);
            T_EQ_UL(id, 999);
            T_EQ_UL(cat89_opt_variable_count(p), 2);
            T_EQ_UL(cat89_opt_row_count(p), 0);
            tracker.fail = 0;
            T_STATUS(cat89_opt_add_square(p, 2, cols, vals, 1.0, 2.0, &id),
                     CAT89_OK);
            T_EQ_UL(id, 2);
        }
        cat89_opt_release(p);
        T_EQ_UL(tracker.live, 0);
        if (s == CAT89_OK && calls < fail)
        {
            break;
        }
    }
    T_ASSERT(fail < 64);
}

static void factor_values(void)
{
    const size_t cols[2] = {0, 1};
    const double vals[2] = {2.0, -3.0};
    const size_t bad_cols[2] = {0, 0};
    const double bad_vals[2] = {2.0, 0.0};
    cat89_opt_sense senses[2] = {CAT89_OPT_MINIMIZE, CAT89_OPT_MAXIMIZE};
    size_t k;
    int i;
    int j;
    for (k = 0; k < 2; ++k)
    {
        cat89_opt_problem *p = two_variables(NULL, senses[k]);
        size_t id = 999;
        double x[4];
        double obj;
        double want;
        int valid;
        T_ASSERT(p != NULL);
        if (!p)
        {
            return;
        }
        T_STATUS(cat89_opt_add_square(p, 2, bad_cols, vals, 1.0, 1.0, &id),
                 CAT89_INVALID);
        T_STATUS(cat89_opt_add_square(p, 2, cols, bad_vals, 1.0, 1.0, &id),
                 CAT89_INVALID);
        T_STATUS(cat89_opt_add_square(p, 2, cols, vals, 1.0, 0.0, &id),
                 CAT89_INVALID);
        T_EQ_UL(id, 999);
        T_EQ_UL(cat89_opt_variable_count(p), 2);
        T_STATUS(cat89_opt_add_square(p, 2, cols, vals, 1.0, 2.0, &id),
                 CAT89_OK);
        T_EQ_UL(id, 2);
        T_STATUS(cat89_opt_add_square(p, 0, NULL, NULL, 3.0, 4.0, &id),
                 CAT89_OK);
        T_EQ_UL(id, 3);
        for (i = -5; i <= 5; ++i)
        {
            for (j = -5; j <= 5; ++j)
            {
                x[0] = (double)i;
                x[1] = (double)j;
                x[2] = 2.0 * x[0] - 3.0 * x[1] + 1.0;
                x[3] = 3.0;
                want = x[2] * x[2] + 18.0;
                if (k)
                {
                    want = -want;
                }
                T_STATUS(cat89_opt_validate(p, x, 4, 0.0, &valid, &obj),
                         CAT89_OK);
                T_ASSERT(valid && obj == want);
                x[2] += 0.25;
                T_STATUS(cat89_opt_validate(p, x, 4, 0.0, &valid, &obj),
                         CAT89_OK);
                T_ASSERT(!valid);
            }
        }
        cat89_opt_release(p);
    }
}

static void row_faults(void)
{
    const size_t cols[2] = {0, 1};
    const double vals[2] = {1.0, 2.0};
    cat89_opt_row r = {{1, 1, 5.0, 5.0}, 2, NULL, NULL};
    size_t fail;
    r.columns = cols;
    r.values = vals;
    for (fail = 1; fail < 16; ++fail)
    {
        struct fault tracker = {0, 0, 0};
        cat89_allocator a;
        cat89_opt_problem *p;
        cat89_status s;
        size_t calls;
        a = allocator_for(&tracker);
        p = two_variables(&a, CAT89_OPT_MINIMIZE);
        T_ASSERT(p != NULL);
        if (!p)
        {
            return;
        }
        tracker.calls = 0;
        tracker.fail = fail;
        s = cat89_opt_add_row(p, &r);
        calls = tracker.calls;
        if (s == CAT89_OK)
        {
            T_EQ_UL(cat89_opt_row_count(p), 1);
        }
        else
        {
            T_STATUS(s, CAT89_NOMEM);
            T_EQ_UL(cat89_opt_row_count(p), 0);
            tracker.fail = 0;
            T_STATUS(cat89_opt_add_row(p, &r), CAT89_OK);
            T_EQ_UL(cat89_opt_row_count(p), 1);
        }
        cat89_opt_release(p);
        T_EQ_UL(tracker.live, 0);
        if (s == CAT89_OK && calls < fail)
        {
            break;
        }
    }
    T_ASSERT(fail < 16);
}

static void composition_faults(void)
{
    size_t i;
    cat89_opt_problem *p = two_variables(NULL, CAT89_OPT_MINIMIZE);
    const size_t cols[2] = {0, 1};
    const double vals[2] = {1.0, -1.0};
    size_t id;
    size_t port = 0;
    T_ASSERT(p != NULL);
    if (!p)
    {
        return;
    }
    T_STATUS(cat89_opt_add_square(p, 2, cols, vals, 0.0, 1.0, &id), CAT89_OK);
    for (i = 1; i < 128; ++i)
    {
        struct fault tracker = {0, 0, 0};
        cat89_allocator a;
        cat89_opt_problem *q = NULL;
        cat89_status s;
        size_t calls;
        a = allocator_for(&tracker);
        tracker.fail = i;
        s = cat89_openopt_glue(p, p, 1, &port, &port, &a, &q);
        calls = tracker.calls;
        if (s == CAT89_OK)
        {
            T_EQ_UL(cat89_opt_variable_count(q), 6);
            T_EQ_UL(cat89_opt_row_count(q), 3);
        }
        else
        {
            T_STATUS(s, CAT89_NOMEM);
            T_ASSERT(q == NULL);
        }
        cat89_opt_release(q);
        T_EQ_UL(tracker.live, 0);
        T_EQ_UL(cat89_opt_variable_count(p), 3);
        T_EQ_UL(cat89_opt_row_count(p), 1);
        if (s == CAT89_OK && calls < i)
        {
            break;
        }
    }
    T_ASSERT(i < 128);
    cat89_opt_release(p);
}

static void flow_faults(void)
{
    const double balance[3] = {-2.0, 0.0, 2.0};
    const cat89_networkopt_arc arc[3] = {{0, 1, {{1, 1, 0.0, 4.0}, 1.0, 0}},
                                         {1, 2, {{1, 1, 0.0, 4.0}, 2.0, 0}},
                                         {0, 2, {{1, 1, 0.0, 4.0}, 4.0, 0}}};
    size_t i;
    for (i = 1; i < 128; ++i)
    {
        struct fault tracker = {0, 0, 0};
        cat89_allocator a;
        cat89_opt_problem *p = NULL;
        cat89_status s;
        size_t calls;
        a = allocator_for(&tracker);
        tracker.fail = i;
        s = cat89_networkopt_model(3, balance, 3, arc, &a, &p);
        calls = tracker.calls;
        if (s == CAT89_OK)
        {
            T_EQ_UL(cat89_opt_variable_count(p), 3);
            T_EQ_UL(cat89_opt_row_count(p), 3);
        }
        else
        {
            T_STATUS(s, CAT89_NOMEM);
            T_ASSERT(p == NULL);
        }
        cat89_opt_release(p);
        T_EQ_UL(tracker.live, 0);
        if (s == CAT89_OK && calls < i)
        {
            break;
        }
    }
    T_ASSERT(i < 128);
}

struct answer
{
    cat89_status error;
    cat89_opt_result outcome;
    double value;
    int invoked;
};

static cat89_status fake_solver(void *ctx, const cat89_opt_problem *p,
                                const cat89_opt_options *o, double *x,
                                cat89_opt_result *out)
{
    struct answer *a = ctx;
    (void)o;
    ++a->invoked;
    if (cat89_opt_variable_count(p))
    {
        x[0] = a->value;
    }
    *out = a->outcome;
    return a->error;
}

static void callback_contract(void)
{
    struct answer a = {CAT89_OK, CAT89_OPT_UNKNOWN, 3.0, 0};
    cat89_opt_problem *p = NULL;
    const cat89_opt_variable v = {{1, 1, -3.0, 3.0}, 2.0, 1};
    cat89_opt_options o = {0.0, 0.0, 0};
    cat89_opt_result result;
    size_t id;
    double x;
    double obj;
    int k;
    T_STATUS(cat89_opt_new(NULL, CAT89_OPT_MAXIMIZE, 1.0, &p), CAT89_OK);
    T_STATUS(cat89_opt_add_variable(p, &v, &id), CAT89_OK);
    for (k = CAT89_OPT_UNKNOWN; k <= CAT89_OPT_INFEASIBLE_OR_UNBOUNDED; ++k)
    {
        a.outcome = (cat89_opt_result)k;
        x = 777.0;
        obj = 888.0;
        T_STATUS(cat89_opt_solve(p, fake_solver, &a, &o, &x, 1, &result, &obj),
                 CAT89_OK);
        T_ASSERT(result == a.outcome);
        if (result == CAT89_OPT_OPTIMAL || result == CAT89_OPT_FEASIBLE)
        {
            T_ASSERT(x == 3.0 && obj == 7.0);
        }
        else
        {
            T_ASSERT(x == 777.0 && obj == 888.0);
        }
    }
    a.outcome = CAT89_OPT_OPTIMAL;
    a.error = CAT89_CALLBACK;
    x = 777.0;
    obj = 888.0;
    T_STATUS(cat89_opt_solve(p, fake_solver, &a, &o, &x, 1, &result, &obj),
             CAT89_CALLBACK);
    T_ASSERT(result == CAT89_OPT_UNKNOWN && x == 777.0 && obj == 888.0);
    a.error = CAT89_OK;
    a.value = 2.5;
    T_STATUS(cat89_opt_solve(p, fake_solver, &a, &o, &x, 1, &result, &obj),
             CAT89_CALLBACK);
    T_ASSERT(result == CAT89_OPT_UNKNOWN && x == 777.0 && obj == 888.0);
    a.invoked = 0;
    o.tolerance = 0.5;
    T_STATUS(cat89_opt_solve(p, fake_solver, &a, &o, &x, 1, &result, &obj),
             CAT89_INVALID);
    T_EQ_UL(a.invoked, 0);
    cat89_opt_release(p);
}

#ifdef CAT89_TEST_HIGHS
static void coupled_qp(void)
{
    const size_t cols[2] = {0, 1};
    const double a[2] = {1.0, 1.0};
    const double b[2] = {1.0, -1.0};
    cat89_opt_problem *p = two_variables(NULL, CAT89_OPT_MINIMIZE);
    size_t id;
    double x[4];
    double obj;
    cat89_opt_result result;
    T_ASSERT(p != NULL);
    if (!p)
    {
        return;
    }
    T_STATUS(cat89_opt_add_square(p, 2, cols, a, -6.0, 2.0, &id), CAT89_OK);
    T_STATUS(cat89_opt_add_square(p, 2, cols, b, -2.0, 4.0, &id), CAT89_OK);
    T_STATUS(cat89_opt_solve(p, cat89_solver_highs_run, NULL, NULL, x, 4,
                             &result, &obj),
             CAT89_OK);
    T_ASSERT(result == CAT89_OPT_OPTIMAL);
    T_ASSERT(x[0] > 3.99999 && x[0] < 4.00001);
    T_ASSERT(x[1] > 1.99999 && x[1] < 2.00001);
    T_ASSERT(obj >= 0.0 && obj < 1e-8);
    cat89_opt_release(p);
}

static void assignment_family(void)
{
    cat89_networkopt_choice edge[4] = {
        {0, 0, 0.0}, {0, 1, 0.0}, {1, 0, 0.0}, {1, 1, 0.0}};
    cat89_networkopt_choice subset[4];
    unsigned mask;
    size_t n;
    size_t i;
    double x[6];
    double obj;
    cat89_opt_result result;
    cat89_opt_problem *p;
    int direct;
    int cross;
    double expected;
    edge[0].cost = 3.0;
    edge[1].cost = 2.0;
    edge[2].cost = -1.0;
    edge[3].cost = 1.0;
    for (mask = 0; mask < 16; ++mask)
    {
        n = 0;
        for (i = 0; i < 4; ++i)
        {
            if (mask & (1U << i))
            {
                subset[n++] = edge[i];
            }
        }
        p = NULL;
        T_STATUS(cat89_networkopt_assignment(2, 2, n, subset, NULL, &p),
                 CAT89_OK);
        T_STATUS(cat89_opt_solve(p, cat89_solver_highs_run, NULL, NULL, x,
                                 n + 2, &result, &obj),
                 CAT89_OK);
        direct = (mask & 9U) == 9U;
        cross = (mask & 6U) == 6U;
        if (!direct && !cross)
        {
            T_ASSERT(result == CAT89_OPT_INFEASIBLE);
        }
        else
        {
            expected = cross ? 1.0 : 4.0;
            T_ASSERT(result == CAT89_OPT_OPTIMAL);
            T_ASSERT(obj > expected - 1e-6 && obj < expected + 1e-6);
        }
        cat89_opt_release(p);
    }
}
#endif

int main(void)
{
    T_START();
    factor_faults();
    factor_values();
    row_faults();
    composition_faults();
    flow_faults();
    callback_contract();
#ifdef CAT89_TEST_HIGHS
    coupled_qp();
    assignment_family();
#endif
    return T_END() ? 0 : 1;
}
