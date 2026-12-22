#include "cat89.h"
#include "cat89/optimization.h"
#include "cat89/rewriting.h"
#include <cat89/rewrite_opt.h>
#include <stddef.h>

static cat89_status add_candidates(cat89_opt_problem *p, size_t n,
                                   const double *weights)
{
    cat89_opt_variable v = {{1, 1, 0.0, 1.0}, 0.0, 1};
    size_t i;
    size_t id;
    cat89_status s;
    for (i = 0; i < n; ++i)
    {
        v.cost = weights[i];
        s = cat89_opt_add_variable(p, &v, &id);
        if (s != CAT89_OK)
        {
            return s;
        }
    }
    return CAT89_OK;
}

static cat89_status add_conflict(void *ctx, size_t i, size_t j)
{
    size_t columns[2];
    const double values[2] = {1.0, 1.0};
    cat89_opt_row row = {{0, 1, 0.0, 1.0}, 2, NULL, NULL};
    columns[0] = i;
    columns[1] = j;
    row.columns = columns;
    row.values = values;
    return cat89_opt_add_row(ctx, &row);
}

cat89_status cat89_rewrite_opt_model(
    cat89_category *c, size_t count,
    const cat89_rewriting_candidate *candidates, const double *weights,
    size_t extra_count, const cat89_opt_row *extra,
    const cat89_allocator *allocator, cat89_opt_problem **out)
{
    cat89_opt_problem *p = NULL;
    cat89_status s;
    size_t i;
    if (!out)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    if (!c || (count && (!candidates || !weights)) || (extra_count && !extra))
    {
        return CAT89_INVALID;
    }
    s = cat89_opt_new(allocator, CAT89_OPT_MAXIMIZE, 0.0, &p);
    if (s == CAT89_OK)
    {
        s = add_candidates(p, count, weights);
    }
    if (s == CAT89_OK)
    {
        s = cat89_rewriting_conflicts(c, NULL, count, candidates, add_conflict,
                                      p, allocator);
    }
    for (i = 0; i < extra_count && s == CAT89_OK; ++i)
    {
        s = cat89_opt_add_row(p, &extra[i]);
    }
    if (s != CAT89_OK)
    {
        cat89_opt_release(p);
        return s;
    }
    *out = p;
    return CAT89_OK;
}
