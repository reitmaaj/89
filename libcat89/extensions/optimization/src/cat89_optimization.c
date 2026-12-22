#include "cat89.h"
#include <cat89/extension.h>
#include <cat89/optimization.h>

#include <float.h>
#include <string.h>

typedef struct variable
{
    cat89_opt_variable linear;
    double quadratic;
} variable;

struct cat89_opt_problem
{
    cat89_allocator allocator;
    cat89_opt_sense sense;
    double offset;
    cat89_extension_vec variables;
    cat89_extension_vec rows;
};

static int finite_number(double x)
{
    return x >= -DBL_MAX && x <= DBL_MAX;
}

static int bounds_valid(cat89_opt_bounds b)
{
    return (b.has_lower == 0 || b.has_lower == 1) &&
           (b.has_upper == 0 || b.has_upper == 1) &&
           (!b.has_lower || finite_number(b.lower)) &&
           (!b.has_upper || finite_number(b.upper)) &&
           (!b.has_lower || !b.has_upper || b.lower <= b.upper);
}

static int within(double x, cat89_opt_bounds b, double t)
{
    return finite_number(x) &&
           (!b.has_lower || x >= b.lower || b.lower - x <= t) &&
           (!b.has_upper || x <= b.upper || x - b.upper <= t);
}

/* Extract fractional part using radix-two integer subtraction, avoiding
 * conversion to an integer type and any dependency on libm. */
static int integral_within(double x, double t)
{
    double p = 1.0;
    double a = x < 0.0 ? -x : x;
    while (p <= a / 2.0)
    {
        p *= 2.0;
    }
    while (p >= 1.0)
    {
        if (a >= p)
        {
            a -= p;
        }
        p /= 2.0;
    }
    return a <= t || 1.0 - a <= t;
}

cat89_status cat89_opt_new(const cat89_allocator *allocator,
                           cat89_opt_sense sense, double offset,
                           cat89_opt_problem **out)
{
    cat89_opt_problem *p;
    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    if ((sense != CAT89_OPT_MINIMIZE && sense != CAT89_OPT_MAXIMIZE) ||
        !finite_number(offset))
    {
        return CAT89_INVALID;
    }
    if (allocator == NULL)
    {
        allocator = cat89_allocator_default();
    }
    if (!allocator->alloc || !allocator->realloc || !allocator->free)
    {
        return CAT89_INVALID;
    }
    p = cat89_extension_alloc(allocator, sizeof(*p));
    if (p == NULL)
    {
        return CAT89_NOMEM;
    }
    p->allocator = *allocator;
    p->sense = sense;
    p->offset = offset;
    cat89_extension_vec_init(&p->variables, sizeof(variable));
    cat89_extension_vec_init(&p->rows, sizeof(cat89_opt_row));
    *out = p;
    return CAT89_OK;
}

void cat89_opt_release(cat89_opt_problem *p)
{
    size_t i;
    const cat89_opt_row *r;
    if (p == NULL)
    {
        return;
    }
    for (i = 0; i < p->rows.len; ++i)
    {
        r = cat89_extension_vec_at(&p->rows, i);
        cat89_extension_free(&p->allocator, (void *)r->columns);
        cat89_extension_free(&p->allocator, (void *)r->values);
    }
    cat89_extension_vec_free(&p->rows, &p->allocator);
    cat89_extension_vec_free(&p->variables, &p->allocator);
    cat89_extension_free(&p->allocator, p);
}

cat89_status cat89_opt_add_variable(cat89_opt_problem *p,
                                    const cat89_opt_variable *v, size_t *out)
{
    cat89_status s;
    variable entry;
    if (!p || !v || !out || !bounds_valid(v->bounds) ||
        !finite_number(v->cost) || (v->integral != 0 && v->integral != 1))
    {
        return CAT89_INVALID;
    }
    entry.linear = *v;
    entry.quadratic = 0.0;
    s = cat89_extension_vec_push(&p->variables, &p->allocator, &entry);
    if (s == CAT89_OK)
    {
        *out = p->variables.len - 1;
    }
    return s;
}

cat89_status cat89_opt_set_quadratic(cat89_opt_problem *p, size_t i, double q)
{
    variable *v;
    if (!p || i >= p->variables.len || !finite_number(q))
    {
        return CAT89_INVALID;
    }
    if ((p->sense == CAT89_OPT_MINIMIZE && q < 0.0) ||
        (p->sense == CAT89_OPT_MAXIMIZE && q > 0.0))
    {
        return CAT89_DOMAIN;
    }
    v = cat89_extension_vec_at(&p->variables, i);
    v->quadratic = q;
    return CAT89_OK;
}

cat89_status cat89_opt_quadratic_at(const cat89_opt_problem *p, size_t i,
                                    double *out)
{
    const variable *v;
    if (!p || !out || i >= p->variables.len)
    {
        return CAT89_INVALID;
    }
    v = cat89_extension_vec_at(&p->variables, i);
    *out = v->quadratic;
    return CAT89_OK;
}

static cat89_status copy_array(const cat89_allocator *a, const void *src,
                               size_t n, size_t width, void **out)
{
    size_t bytes;
    cat89_status s;
    *out = NULL;
    if (n == 0)
    {
        return CAT89_OK;
    }
    s = cat89_extension_size_mul(n, width, &bytes);
    if (s != CAT89_OK)
    {
        return s;
    }
    *out = cat89_extension_alloc(a, bytes);
    if (!*out)
    {
        return CAT89_NOMEM;
    }
    memcpy(*out, src, bytes);
    return CAT89_OK;
}

cat89_status cat89_opt_add_row(cat89_opt_problem *p, const cat89_opt_row *r)
{
    cat89_opt_row owned;
    void *columns = NULL;
    void *values = NULL;
    cat89_status s;
    size_t i;
    if (!p || !r || !bounds_valid(r->bounds) ||
        (r->count && (!r->columns || !r->values)))
    {
        return CAT89_INVALID;
    }
    for (i = 0; i < r->count; ++i)
    {
        if (r->columns[i] >= p->variables.len ||
            (i && r->columns[i - 1] >= r->columns[i]) ||
            !finite_number(r->values[i]) || r->values[i] == 0.0)
        {
            return CAT89_INVALID;
        }
    }
    s = copy_array(&p->allocator, r->columns, r->count, sizeof(size_t),
                   &columns);
    if (s == CAT89_OK)
    {
        s = copy_array(&p->allocator, r->values, r->count, sizeof(double),
                       &values);
    }
    if (s == CAT89_OK)
    {
        owned = *r;
        owned.columns = columns;
        owned.values = values;
        s = cat89_extension_vec_push(&p->rows, &p->allocator, &owned);
    }
    if (s != CAT89_OK)
    {
        cat89_extension_free(&p->allocator, columns);
        cat89_extension_free(&p->allocator, values);
    }
    return s;
}

size_t cat89_opt_variable_count(const cat89_opt_problem *p)
{
    return p ? p->variables.len : 0;
}

size_t cat89_opt_row_count(const cat89_opt_problem *p)
{
    return p ? p->rows.len : 0;
}

cat89_status cat89_opt_variable_at(const cat89_opt_problem *p, size_t i,
                                   cat89_opt_variable *out)
{
    if (!p || !out || i >= p->variables.len)
    {
        return CAT89_INVALID;
    }
    *out = ((const variable *)cat89_extension_vec_at(&p->variables, i))->linear;
    return CAT89_OK;
}

cat89_status cat89_opt_row_at(const cat89_opt_problem *p, size_t i,
                              cat89_opt_row *out)
{
    if (!p || !out || i >= p->rows.len)
    {
        return CAT89_INVALID;
    }
    *out = *(const cat89_opt_row *)cat89_extension_vec_at(&p->rows, i);
    return CAT89_OK;
}

cat89_status cat89_opt_objective(const cat89_opt_problem *p,
                                 cat89_opt_sense *sense, double *offset)
{
    if (!p || !sense || !offset)
    {
        return CAT89_INVALID;
    }
    *sense = p->sense;
    *offset = p->offset;
    return CAT89_OK;
}

static int validate_rows(const cat89_opt_problem *p, const double *x, double t)
{
    size_t i;
    size_t j;
    double sum;
    const cat89_opt_row *r;
    for (i = 0; i < p->rows.len; ++i)
    {
        r = cat89_extension_vec_at(&p->rows, i);
        sum = 0.0;
        for (j = 0; j < r->count; ++j)
        {
            sum += r->values[j] * x[r->columns[j]];
        }
        if (!within(sum, r->bounds, t))
        {
            return 0;
        }
    }
    return 1;
}

cat89_status cat89_opt_validate(const cat89_opt_problem *p, const double *x,
                                size_t count, double t, int *valid,
                                double *objective)
{
    size_t i;
    double sum;
    const variable *v;
    if (!valid)
    {
        return CAT89_INVALID;
    }
    *valid = 0;
    if (!p || !objective || count != p->variables.len || (count && !x) ||
        !finite_number(t) || t < 0.0 || t >= 0.5)
    {
        return CAT89_INVALID;
    }
    sum = p->offset;
    for (i = 0; i < count; ++i)
    {
        v = cat89_extension_vec_at(&p->variables, i);
        if (!within(x[i], v->linear.bounds, t) ||
            (v->linear.integral && !integral_within(x[i], t)))
        {
            return CAT89_OK;
        }
        sum += v->linear.cost * x[i];
        if (v->quadratic != 0.0)
        {
            sum += (v->quadratic * x[i]) * (0.5 * x[i]);
        }
    }
    if (finite_number(sum) && validate_rows(p, x, t))
    {
        *objective = sum;
        *valid = 1;
    }
    return CAT89_OK;
}

cat89_status cat89_opt_solve(const cat89_opt_problem *p,
                             cat89_opt_solver solver, void *ctx,
                             const cat89_opt_options *options, double *x,
                             size_t count, cat89_opt_result *result,
                             double *objective)
{
    const cat89_opt_options defaults = {1e-6, 0.0, 0};
    cat89_opt_result outcome = CAT89_OPT_UNKNOWN;
    cat89_status s;
    double *tmp;
    double value;
    size_t bytes;
    size_t i;
    int valid;
    if (!result)
    {
        return CAT89_INVALID;
    }
    *result = CAT89_OPT_UNKNOWN;
    if (!options)
    {
        options = &defaults;
    }
    if (!p || !solver || !objective || count != p->variables.len ||
        (count && !x) || !finite_number(options->tolerance) ||
        options->tolerance < 0.0 || options->tolerance >= 0.5 ||
        !finite_number(options->relative_gap) || options->relative_gap < 0.0)
    {
        return CAT89_INVALID;
    }
    s = cat89_extension_size_mul(count, sizeof(double), &bytes);
    if (s != CAT89_OK)
    {
        return s;
    }
    tmp = cat89_extension_alloc(&p->allocator, bytes);
    if (!tmp)
    {
        return CAT89_NOMEM;
    }
    for (i = 0; i < count; ++i)
    {
        tmp[i] = 0.0;
    }
    s = solver(ctx, p, options, tmp, &outcome);
    if (s == CAT89_OK && (outcome < CAT89_OPT_UNKNOWN ||
                          outcome > CAT89_OPT_INFEASIBLE_OR_UNBOUNDED))
    {
        s = CAT89_CALLBACK;
    }
    if (s == CAT89_OK &&
        (outcome == CAT89_OPT_OPTIMAL || outcome == CAT89_OPT_FEASIBLE))
    {
        s = cat89_opt_validate(p, tmp, count, options->tolerance, &valid,
                               &value);
        if (s == CAT89_OK && !valid)
        {
            s = CAT89_CALLBACK;
        }
        if (s == CAT89_OK)
        {
            if (count)
            {
                memcpy(x, tmp, bytes);
            }
            *objective = value;
        }
    }
    cat89_extension_free(&p->allocator, tmp);
    if (s == CAT89_OK)
    {
        *result = outcome;
    }
    return s;
}

cat89_status cat89_opt_set_cost(cat89_opt_problem *p, size_t i, double cost)
{
    variable *v;
    if (!p || i >= p->variables.len || !finite_number(cost))
    {
        return CAT89_INVALID;
    }
    v = cat89_extension_vec_at(&p->variables, i);
    v->linear.cost = cost;
    return CAT89_OK;
}

cat89_status cat89_opt_set_variable_bounds(cat89_opt_problem *p, size_t i,
                                           cat89_opt_bounds bounds)
{
    variable *v;
    if (!p || i >= p->variables.len || !bounds_valid(bounds))
    {
        return CAT89_INVALID;
    }
    v = cat89_extension_vec_at(&p->variables, i);
    v->linear.bounds = bounds;
    return CAT89_OK;
}

cat89_status cat89_opt_set_row_bounds(cat89_opt_problem *p, size_t i,
                                      cat89_opt_bounds bounds)
{
    cat89_opt_row *r;
    if (!p || i >= p->rows.len || !bounds_valid(bounds))
    {
        return CAT89_INVALID;
    }
    r = cat89_extension_vec_at(&p->rows, i);
    r->bounds = bounds;
    return CAT89_OK;
}

cat89_status cat89_opt_set_offset(cat89_opt_problem *p, double offset)
{
    if (!p || !finite_number(offset))
    {
        return CAT89_INVALID;
    }
    p->offset = offset;
    return CAT89_OK;
}

cat89_status cat89_opt_add_square(cat89_opt_problem *p, size_t count,
                                  const size_t *columns, const double *values,
                                  double offset, double weight, size_t *out)
{
    size_t i;
    size_t n;
    size_t bytes;
    size_t id;
    size_t old_count;
    size_t *col = NULL;
    double *val = NULL;
    cat89_status s;
    cat89_opt_variable v = {{0, 0, 0.0, 0.0}, 0.0, 0};
    cat89_opt_row r = {{1, 1, 0.0, 0.0}, 0, NULL, NULL};
    if (!p || !out || (count && (!columns || !values)) ||
        !finite_number(offset) || !finite_number(weight) || weight <= 0.0)
    {
        return CAT89_INVALID;
    }
    old_count = p->variables.len;
    for (i = 0; i < count; ++i)
    {
        if (columns[i] >= old_count || (i && columns[i - 1] >= columns[i]) ||
            !finite_number(values[i]) || values[i] == 0.0)
        {
            return CAT89_INVALID;
        }
    }
    s = cat89_extension_size_add(count, 1, &n);
    if (s == CAT89_OK)
    {
        s = cat89_extension_size_mul(n, sizeof(*col), &bytes);
    }
    if (s != CAT89_OK)
    {
        return s;
    }
    col = cat89_extension_alloc(&p->allocator, bytes);
    if (!col)
    {
        return CAT89_NOMEM;
    }
    s = cat89_extension_size_mul(n, sizeof(*val), &bytes);
    if (s == CAT89_OK)
    {
        val = cat89_extension_alloc(&p->allocator, bytes);
        if (!val)
        {
            s = CAT89_NOMEM;
        }
    }
    if (s == CAT89_OK)
    {
        for (i = 0; i < count; ++i)
        {
            col[i] = columns[i];
            val[i] = -values[i];
        }
        col[count] = old_count;
        val[count] = 1.0;
        r.bounds.lower = offset;
        r.bounds.upper = offset;
        r.count = n;
        r.columns = col;
        r.values = val;
        s = cat89_opt_add_variable(p, &v, &id);
        if (s == CAT89_OK)
        {
            s = cat89_opt_set_quadratic(
                p, id, p->sense == CAT89_OPT_MINIMIZE ? weight : -weight);
        }
        if (s == CAT89_OK)
        {
            s = cat89_opt_add_row(p, &r);
        }
        if (s != CAT89_OK)
        {
            p->variables.len = old_count;
        }
        else
        {
            *out = id;
        }
    }
    cat89_extension_free(&p->allocator, col);
    cat89_extension_free(&p->allocator, val);
    return s;
}
