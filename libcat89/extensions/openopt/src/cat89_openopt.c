#include "cat89.h"
#include "cat89/optimization.h"
#include <cat89/extension.h>
#include <cat89/openopt.h>
#include <stddef.h>

static cat89_status append_variables(cat89_opt_problem *out,
                                     const cat89_opt_problem *p)
{
    size_t i;
    size_t id;
    cat89_opt_variable v;
    double q;
    cat89_status s;
    for (i = 0; i < cat89_opt_variable_count(p); ++i)
    {
        s = cat89_opt_variable_at(p, i, &v);
        if (s != CAT89_OK)
        {
            return s;
        }
        s = cat89_opt_add_variable(out, &v, &id);
        if (s == CAT89_OK)
        {
            s = cat89_opt_quadratic_at(p, i, &q);
        }
        if (s == CAT89_OK)
        {
            s = cat89_opt_set_quadratic(out, id, q);
        }
        if (s != CAT89_OK)
        {
            return s;
        }
    }
    return CAT89_OK;
}

static cat89_status append_rows(cat89_opt_problem *out,
                                const cat89_opt_problem *p, size_t offset,
                                const cat89_allocator *a)
{
    size_t i;
    size_t j;
    size_t bytes;
    size_t *columns;
    cat89_opt_row r;
    cat89_status s;
    for (i = 0; i < cat89_opt_row_count(p); ++i)
    {
        s = cat89_opt_row_at(p, i, &r);
        if (s != CAT89_OK)
        {
            return s;
        }
        if (offset == 0 || r.count == 0)
        {
            s = cat89_opt_add_row(out, &r);
        }
        else
        {
            s = cat89_extension_size_mul(r.count, sizeof(size_t), &bytes);
            if (s != CAT89_OK)
            {
                return s;
            }
            columns = cat89_extension_alloc(a, bytes);
            if (!columns)
            {
                return CAT89_NOMEM;
            }
            for (j = 0; j < r.count; ++j)
            {
                columns[j] = r.columns[j] + offset;
            }
            r.columns = columns;
            s = cat89_opt_add_row(out, &r);
            cat89_extension_free(a, columns);
        }
        if (s != CAT89_OK)
        {
            return s;
        }
    }
    return CAT89_OK;
}

static cat89_status append_equalities(cat89_opt_problem *p, size_t n,
                                      const size_t *l, const size_t *r,
                                      size_t offset)
{
    size_t i;
    size_t columns[2];
    const double values[2] = {1.0, -1.0};
    cat89_opt_row row = {{1, 1, 0.0, 0.0}, 2, NULL, NULL};
    cat89_status s;
    row.columns = columns;
    row.values = values;
    for (i = 0; i < n; ++i)
    {
        columns[0] = l[i];
        columns[1] = offset + r[i];
        s = cat89_opt_add_row(p, &row);
        if (s != CAT89_OK)
        {
            return s;
        }
    }
    return CAT89_OK;
}

cat89_status cat89_openopt_glue(const cat89_opt_problem *left,
                                const cat89_opt_problem *right, size_t ports,
                                const size_t *left_ports,
                                const size_t *right_ports,
                                const cat89_allocator *allocator,
                                cat89_opt_problem **out)
{
    cat89_opt_problem *p;
    cat89_opt_sense ls;
    cat89_opt_sense rs;
    double lo;
    double ro;
    size_t nl;
    size_t nr;
    size_t total;
    size_t i;
    cat89_status s;
    if (!out)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    if (!left || !right || (ports && (!left_ports || !right_ports)))
    {
        return CAT89_INVALID;
    }
    s = cat89_opt_objective(left, &ls, &lo);
    if (s != CAT89_OK)
    {
        return s;
    }
    s = cat89_opt_objective(right, &rs, &ro);
    if (s != CAT89_OK)
    {
        return s;
    }
    if (ls != rs)
    {
        return CAT89_DOMAIN;
    }
    nl = cat89_opt_variable_count(left);
    nr = cat89_opt_variable_count(right);
    s = cat89_extension_size_add(nl, nr, &total);
    if (s != CAT89_OK)
    {
        return s;
    }
    for (i = 0; i < ports; ++i)
    {
        if (left_ports[i] >= nl || right_ports[i] >= nr)
        {
            return CAT89_DOMAIN;
        }
    }
    s = cat89_opt_new(allocator, ls, lo + ro, &p);
    if (s != CAT89_OK)
    {
        return s;
    }
    s = append_variables(p, left);
    if (s == CAT89_OK)
    {
        s = append_variables(p, right);
    }
    if (s == CAT89_OK)
    {
        s = append_rows(p, left, 0, allocator);
    }
    if (s == CAT89_OK)
    {
        s = append_rows(p, right, nl, allocator);
    }
    if (s == CAT89_OK)
    {
        s = append_equalities(p, ports, left_ports, right_ports, nl);
    }
    if (s != CAT89_OK)
    {
        cat89_opt_release(p);
        return s;
    }
    *out = p;
    return CAT89_OK;
}
