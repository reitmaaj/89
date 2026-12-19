#include "cat89.h"
#include "cat89/openopt.h"
#include "cat89/optimization.h"
#include <cat89/extension.h>
#include <cat89/polyrel.h>
#include <stddef.h>

#include <float.h>

static cat89_status feasibility(const cat89_opt_problem *p)
{
    cat89_opt_sense sense;
    double offset;
    double q;
    size_t i;
    cat89_opt_variable v;
    cat89_status s = cat89_opt_objective(p, &sense, &offset);
    if (s != CAT89_OK)
    {
        return s;
    }
    if (sense != CAT89_OPT_MINIMIZE || offset != 0.0)
    {
        return CAT89_DOMAIN;
    }
    for (i = 0; i < cat89_opt_variable_count(p); ++i)
    {
        s = cat89_opt_variable_at(p, i, &v);
        if (s != CAT89_OK)
        {
            return s;
        }
        s = cat89_opt_quadratic_at(p, i, &q);
        if (s != CAT89_OK)
        {
            return s;
        }
        if (v.integral || v.cost != 0.0 || q != 0.0)
        {
            return CAT89_DOMAIN;
        }
    }
    return CAT89_OK;
}

cat89_status cat89_polyrel_new(const cat89_opt_problem *p, size_t inputs,
                               const size_t *input, size_t outputs,
                               const size_t *output,
                               const cat89_allocator *allocator,
                               cat89_openopt **out)
{
    cat89_status s;
    if (!out)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    s = feasibility(p);
    if (s != CAT89_OK)
    {
        return s;
    }
    return cat89_openopt_new(p, inputs, input, outputs, output, allocator, out);
}

static cat89_status alloc_array(const cat89_allocator *a, size_t n,
                                size_t width, void **out)
{
    size_t bytes;
    cat89_status s;
    *out = NULL;
    s = cat89_extension_size_mul(n, width, &bytes);
    if (s != CAT89_OK)
    {
        return s;
    }
    *out = cat89_extension_alloc(a, bytes);
    return *out ? CAT89_OK : CAT89_NOMEM;
}

static cat89_status affine_row(cat89_opt_problem *p, size_t inputs,
                               size_t output, const cat89_polyrel_affine_row *r,
                               const cat89_allocator *a)
{
    size_t n;
    size_t i;
    size_t *col = NULL;
    double *val = NULL;
    void *ptr;
    cat89_opt_row row = {{1, 1, 0.0, 0.0}, 0, NULL, NULL};
    cat89_status s;
    if (r->count && (!r->columns || !r->values))
    {
        return CAT89_INVALID;
    }
    for (i = 0; i < r->count; ++i)
    {
        if (r->columns[i] >= inputs ||
            (i && r->columns[i - 1] >= r->columns[i]))
        {
            return CAT89_INVALID;
        }
    }
    s = cat89_extension_size_add(r->count, 1, &n);
    if (s != CAT89_OK)
    {
        return s;
    }
    s = alloc_array(a, n, sizeof(*col), &ptr);
    col = ptr;
    if (s == CAT89_OK)
    {
        s = alloc_array(a, n, sizeof(*val), &ptr);
        val = ptr;
    }
    if (s == CAT89_OK)
    {
        for (i = 0; i < r->count; ++i)
        {
            col[i] = r->columns[i];
            val[i] = -r->values[i];
        }
        col[r->count] = output;
        val[r->count] = 1.0;
        row.bounds.lower = r->offset;
        row.bounds.upper = r->offset;
        row.count = n;
        row.columns = col;
        row.values = val;
        s = cat89_opt_add_row(p, &row);
    }
    cat89_extension_free(a, col);
    cat89_extension_free(a, val);
    return s;
}

cat89_status cat89_polyrel_affine(size_t inputs, size_t outputs,
                                  const cat89_polyrel_affine_row *rows,
                                  const cat89_allocator *allocator,
                                  cat89_openopt **out)
{
    cat89_opt_problem *p = NULL;
    const cat89_opt_variable v = {{0, 0, 0.0, 0.0}, 0.0, 0};
    size_t n;
    size_t i;
    size_t *ports;
    void *ptr;
    cat89_status s;
    if (!out)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    if ((outputs && !rows) ||
        (allocator &&
         (!allocator->alloc || !allocator->realloc || !allocator->free)))
    {
        return CAT89_INVALID;
    }
    s = cat89_extension_size_add(inputs, outputs, &n);
    if (s != CAT89_OK)
    {
        return s;
    }
    s = alloc_array(allocator, n, sizeof(*ports), &ptr);
    if (s != CAT89_OK)
    {
        return s;
    }
    ports = ptr;
    s = cat89_opt_new(allocator, CAT89_OPT_MINIMIZE, 0.0, &p);
    for (i = 0; i < n && s == CAT89_OK; ++i)
    {
        s = cat89_opt_add_variable(p, &v, &ports[i]);
    }
    for (i = 0; i < outputs && s == CAT89_OK; ++i)
    {
        s = affine_row(p, inputs, inputs + i, &rows[i], allocator);
    }
    if (s == CAT89_OK)
    {
        s = cat89_polyrel_new(p, inputs, ports, outputs, ports + inputs,
                              allocator, out);
    }
    cat89_opt_release(p);
    cat89_extension_free(allocator, ports);
    return s;
}

static cat89_status fix_ports(cat89_opt_problem *p, size_t n,
                              const size_t *ports, const double *values)
{
    size_t i;
    const double one = 1.0;
    cat89_opt_row row = {{1, 1, 0.0, 0.0}, 1, NULL, NULL};
    cat89_status s;
    row.values = &one;
    for (i = 0; i < n; ++i)
    {
        row.columns = &ports[i];
        row.bounds.lower = values[i];
        row.bounds.upper = values[i];
        s = cat89_opt_add_row(p, &row);
        if (s != CAT89_OK)
        {
            return s;
        }
    }
    return CAT89_OK;
}

cat89_status cat89_polyrel_membership(const cat89_openopt *r, const double *x,
                                      size_t nx, const double *y, size_t ny,
                                      const cat89_allocator *allocator,
                                      cat89_opt_problem **out)
{
    const cat89_opt_problem *source;
    cat89_opt_problem *empty;
    cat89_opt_problem *p = NULL;
    cat89_status s;
    if (!out)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    if (!r || nx != cat89_openopt_input_count(r) ||
        ny != cat89_openopt_output_count(r) || (nx && !x) || (ny && !y))
    {
        return CAT89_INVALID;
    }
    source = cat89_openopt_problem(r);
    s = feasibility(source);
    if (s != CAT89_OK)
    {
        return s;
    }
    s = cat89_opt_new(allocator, CAT89_OPT_MINIMIZE, 0.0, &empty);
    if (s != CAT89_OK)
    {
        return s;
    }
    s = cat89_openopt_glue(source, empty, 0, NULL, NULL, allocator, &p);
    cat89_opt_release(empty);
    if (s == CAT89_OK)
    {
        s = fix_ports(p, nx, cat89_openopt_inputs(r), x);
    }
    if (s == CAT89_OK)
    {
        s = fix_ports(p, ny, cat89_openopt_outputs(r), y);
    }
    if (s != CAT89_OK)
    {
        cat89_opt_release(p);
        return s;
    }
    *out = p;
    return CAT89_OK;
}
