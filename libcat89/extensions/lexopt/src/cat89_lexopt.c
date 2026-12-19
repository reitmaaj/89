#include "cat89.h"
#include "cat89/optimization.h"
#include <cat89/extension.h>
#include <cat89/lexopt.h>

#include <float.h>
#include <string.h>

static int finite_number(double x)
{
    return x >= -DBL_MAX && x <= DBL_MAX;
}

static cat89_status check_stages(size_t n, size_t count,
                                 const cat89_lexopt_stage *stage)
{
    size_t i;
    size_t j;
    for (i = 0; i < count; ++i)
    {
        if ((stage[i].sense != CAT89_OPT_MINIMIZE &&
             stage[i].sense != CAT89_OPT_MAXIMIZE) ||
            !finite_number(stage[i].degradation) ||
            stage[i].degradation < 0.0 ||
            (stage[i].count && (!stage[i].columns || !stage[i].values)))
        {
            return CAT89_INVALID;
        }
        for (j = 0; j < stage[i].count; ++j)
        {
            if (stage[i].columns[j] >= n ||
                (j && stage[i].columns[j - 1] >= stage[i].columns[j]) ||
                !finite_number(stage[i].values[j]) || stage[i].values[j] == 0.0)
            {
                return CAT89_INVALID;
            }
        }
    }
    return CAT89_OK;
}

static cat89_status copy_variables(const cat89_opt_problem *source,
                                   cat89_opt_problem *target)
{
    size_t i;
    size_t id;
    double q;
    cat89_opt_variable v;
    cat89_status s;
    for (i = 0; i < cat89_opt_variable_count(source); ++i)
    {
        s = cat89_opt_quadratic_at(source, i, &q);
        if (s != CAT89_OK)
        {
            return s;
        }
        if (q != 0.0)
        {
            return CAT89_NOT_SUPPORTED;
        }
        s = cat89_opt_variable_at(source, i, &v);
        if (s != CAT89_OK)
        {
            return s;
        }
        v.cost = 0.0;
        s = cat89_opt_add_variable(target, &v, &id);
        if (s != CAT89_OK)
        {
            return s;
        }
    }
    return CAT89_OK;
}

static cat89_status copy_model(const cat89_opt_problem *source,
                               const cat89_allocator *a,
                               cat89_opt_problem **out)
{
    cat89_opt_problem *p = NULL;
    cat89_opt_row r;
    size_t i;
    cat89_status s = cat89_opt_new(a, CAT89_OPT_MINIMIZE, 0.0, &p);
    if (s == CAT89_OK)
    {
        s = copy_variables(source, p);
    }
    for (i = 0; s == CAT89_OK && i < cat89_opt_row_count(source); ++i)
    {
        s = cat89_opt_row_at(source, i, &r);
        if (s == CAT89_OK)
        {
            s = cat89_opt_add_row(p, &r);
        }
    }
    if (s != CAT89_OK)
    {
        cat89_opt_release(p);
        return s;
    }
    *out = p;
    return CAT89_OK;
}

static cat89_status set_objective(cat89_opt_problem *p,
                                  const cat89_lexopt_stage *prev,
                                  const cat89_lexopt_stage *next)
{
    size_t i;
    double sign = next->sense == CAT89_OPT_MINIMIZE ? 1.0 : -1.0;
    cat89_status s;
    if (prev)
    {
        for (i = 0; i < prev->count; ++i)
        {
            s = cat89_opt_set_cost(p, prev->columns[i], 0.0);
            if (s != CAT89_OK)
            {
                return s;
            }
        }
    }
    for (i = 0; i < next->count; ++i)
    {
        s = cat89_opt_set_cost(p, next->columns[i], sign * next->values[i]);
        if (s != CAT89_OK)
        {
            return s;
        }
    }
    return CAT89_OK;
}

static cat89_status lock_stage(cat89_opt_problem *p,
                               const cat89_lexopt_stage *stage, double value)
{
    cat89_opt_row r = {{0, 0, 0.0, 0.0}, 0, NULL, NULL};
    double limit;
    if (!stage->count)
    {
        return CAT89_OK;
    }
    if (stage->sense == CAT89_OPT_MINIMIZE)
    {
        limit = value + stage->degradation;
        r.bounds.has_upper = 1;
        r.bounds.upper = limit;
    }
    else
    {
        limit = value - stage->degradation;
        r.bounds.has_lower = 1;
        r.bounds.lower = limit;
    }
    if (!finite_number(limit))
    {
        return CAT89_DOMAIN;
    }
    r.count = stage->count;
    r.columns = stage->columns;
    r.values = stage->values;
    return cat89_opt_add_row(p, &r);
}

static cat89_status run_stages(cat89_opt_problem *p, size_t stages,
                               const cat89_lexopt_stage *stage,
                               cat89_opt_solver solver, void *ctx,
                               const cat89_opt_options *options, double *x,
                               size_t count, double *optima, size_t *completed,
                               cat89_opt_result *result)
{
    size_t i;
    double value;
    cat89_status s;
    for (i = 0; i < stages; ++i)
    {
        s = set_objective(p, i ? &stage[i - 1] : NULL, &stage[i]);
        if (s != CAT89_OK)
        {
            return s;
        }
        s = cat89_opt_solve(p, solver, ctx, options, x, count, result, &value);
        if (s != CAT89_OK)
        {
            return s;
        }
        if (*result != CAT89_OPT_OPTIMAL)
        {
            return CAT89_OK;
        }
        value = stage[i].sense == CAT89_OPT_MINIMIZE ? value : -value;
        optima[i] = value;
        *completed = i + 1;
        if (i + 1 < stages)
        {
            s = lock_stage(p, &stage[i], value);
            if (s != CAT89_OK)
            {
                return s;
            }
        }
    }
    return CAT89_OK;
}

cat89_status cat89_lexopt_solve(const cat89_opt_problem *constraints,
                                size_t stages, const cat89_lexopt_stage *stage,
                                cat89_opt_solver solver, void *ctx,
                                const cat89_opt_options *options,
                                const cat89_allocator *allocator, double *x,
                                size_t count, double *optima,
                                size_t optima_count, size_t *completed,
                                cat89_opt_result *result)
{
    cat89_opt_problem *p = NULL;
    double *tmp = NULL;
    double *values = NULL;
    size_t xb;
    size_t vb;
    cat89_status s;
    if (!completed || !result)
    {
        return CAT89_INVALID;
    }
    *completed = 0;
    *result = CAT89_OPT_UNKNOWN;
    if (!constraints || !stages || !stage || !solver ||
        count != cat89_opt_variable_count(constraints) || (count && !x) ||
        !optima || optima_count != stages ||
        (options && options->relative_gap != 0.0) ||
        (allocator &&
         (!allocator->alloc || !allocator->realloc || !allocator->free)))
    {
        return CAT89_INVALID;
    }
    s = check_stages(count, stages, stage);
    if (s == CAT89_OK)
    {
        s = cat89_extension_size_mul(count, sizeof(double), &xb);
    }
    if (s == CAT89_OK)
    {
        s = cat89_extension_size_mul(stages, sizeof(double), &vb);
    }
    if (s != CAT89_OK)
    {
        return s;
    }
    tmp = cat89_extension_alloc(allocator, xb);
    values = cat89_extension_alloc(allocator, vb);
    if (!tmp || !values)
    {
        s = CAT89_NOMEM;
    }
    else
    {
        s = copy_model(constraints, allocator, &p);
    }
    if (s == CAT89_OK)
    {
        s = run_stages(p, stages, stage, solver, ctx, options, tmp, count,
                       values, completed, result);
    }
    if (s == CAT89_OK && *completed == stages && *result == CAT89_OPT_OPTIMAL)
    {
        if (count)
        {
            memcpy(x, tmp, xb);
        }
        memcpy(optima, values, vb);
    }
    if (s != CAT89_OK)
    {
        *result = CAT89_OPT_UNKNOWN;
    }
    cat89_opt_release(p);
    cat89_extension_free(allocator, tmp);
    cat89_extension_free(allocator, values);
    return s;
}
