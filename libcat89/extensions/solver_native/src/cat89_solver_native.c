#include "cat89.h"
#include "cat89/constraint.h"
#include <cat89/solver_native.h>
#include <stddef.h>

static cat89_status initialize(const cat89_constraint_problem *p, size_t *a,
                               size_t n, int *empty)
{
    size_t i;
    size_t domain;
    cat89_status st;

    *empty = 0;
    for (i = 0; i < n; ++i)
    {
        st = cat89_constraint_domain(p, i, &domain);
        if (st != CAT89_OK)
        {
            return st;
        }
        a[i] = 0;
        if (domain == 0)
        {
            *empty = 1;
            return CAT89_OK;
        }
    }
    return CAT89_OK;
}

static cat89_status advance(const cat89_constraint_problem *p, size_t *a,
                            size_t n, int *done)
{
    size_t domain;
    cat89_status st;

    *done = 0;
    while (n != 0)
    {
        --n;
        st = cat89_constraint_domain(p, n, &domain);
        if (st != CAT89_OK)
        {
            return st;
        }
        if (a[n] < domain - 1)
        {
            ++a[n];
            return CAT89_OK;
        }
        a[n] = 0;
    }
    *done = 1;
    return CAT89_OK;
}

cat89_status cat89_solver_native_run(void *ctx,
                                     const cat89_constraint_problem *p,
                                     const cat89_constraint_options *options,
                                     size_t *a, cat89_constraint_result *out)
{
    size_t n;
    size_t steps = 0;
    cat89_status st;
    int done;
    int valid;

    (void)ctx;
    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = CAT89_CONSTRAINT_UNKNOWN;
    if (p == NULL || options == NULL)
    {
        return CAT89_INVALID;
    }
    n = cat89_constraint_variable_count(p);
    if (n != 0 && a == NULL)
    {
        return CAT89_INVALID;
    }
    if (options->timeout_ms != 0)
    {
        return CAT89_NOT_SUPPORTED;
    }
    st = initialize(p, a, n, &done);
    while (st == CAT89_OK && !done)
    {
        if (options->work_limit != 0)
        {
            if (steps == options->work_limit)
            {
                return CAT89_OK;
            }
            ++steps;
        }
        st = cat89_constraint_validate(p, a, n, &valid);
        if (st != CAT89_OK)
        {
            return st;
        }
        if (valid)
        {
            *out = CAT89_CONSTRAINT_SAT;
            return CAT89_OK;
        }
        st = advance(p, a, n, &done);
    }
    if (st == CAT89_OK)
    {
        *out = CAT89_CONSTRAINT_UNSAT;
    }
    return st;
}
