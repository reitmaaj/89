#include "cat89.h"
#include "cat89/constraint.h"
#include "cat89/presentation.h"
#include <cat89/acset.h>
#include <cat89/acset_query.h>
#include <cat89/extension.h>
#include <stddef.h>

struct query
{
    cat89_category *c;
    const cat89_obj *source;
    const cat89_obj *target;
    const cat89_presentation *schema;
    const cat89_allocator *allocator;
    cat89_constraint_problem *problem;
    size_t *offsets;
    size_t total;
    int injective;
};

static cat89_status array(const struct query *q, size_t n, size_t **out)
{
    size_t bytes;
    cat89_status st;

    *out = NULL;
    if (n == 0)
    {
        return CAT89_OK;
    }
    st = cat89_extension_size_mul(n, sizeof(size_t), &bytes);
    if (st != CAT89_OK)
    {
        return st;
    }
    *out = cat89_extension_alloc(q->allocator, bytes);
    return *out == NULL ? CAT89_NOMEM : CAT89_OK;
}

static void drop(const struct query *q, void *p)
{
    if (p != NULL)
    {
        cat89_extension_free(q->allocator, p);
    }
}

static cat89_status sort_variables(struct query *q, size_t sort)
{
    size_t a;
    size_t b;
    size_t i;
    size_t j;
    size_t id;
    size_t fixed_size;
    int fixed;
    cat89_status st;

    st = cat89_acset_size(q->c, q->source, sort, &a);
    if (st == CAT89_OK)
    {
        st = cat89_acset_size(q->c, q->target, sort, &b);
    }
    if (st == CAT89_OK)
    {
        st = cat89_acset_fixed(q->c, sort, &fixed, &fixed_size);
    }
    if (st != CAT89_OK)
    {
        return st;
    }
    q->offsets[sort] = q->total;
    st = cat89_extension_size_add(q->total, a, &q->total);
    for (i = 0; st == CAT89_OK && i < a; ++i)
    {
        st = cat89_constraint_variable(q->problem, b, &id);
        if (st == CAT89_OK && fixed)
        {
            st = cat89_constraint_table(q->problem, 1, &id, 1, &i);
        }
        if (q->injective && !fixed)
        {
            for (j = 0; st == CAT89_OK && j < i; ++j)
            {
                st = cat89_constraint_unequal(q->problem, id,
                                              q->offsets[sort] + j);
            }
        }
    }
    return st;
}

static cat89_status arrow_relation(struct query *q, size_t index)
{
    cat89_presentation_edge e;
    size_t a;
    size_t b;
    size_t i;
    size_t cells;
    size_t vars[2];
    size_t value;
    size_t *table = NULL;
    cat89_status st;

    st = cat89_presentation_edge_at(q->schema, index, &e);
    if (st == CAT89_OK)
    {
        st = cat89_acset_size(q->c, q->source, e.source, &a);
    }
    if (st == CAT89_OK)
    {
        st = cat89_acset_size(q->c, q->target, e.source, &b);
    }
    if (st == CAT89_OK)
    {
        st = cat89_extension_size_mul(b, 2, &cells);
    }
    if (st == CAT89_OK)
    {
        st = array(q, cells, &table);
    }
    if (st != CAT89_OK)
    {
        return st;
    }
    for (i = 0; st == CAT89_OK && i < b; ++i)
    {
        table[2 * i] = i;
        st = cat89_acset_apply(q->c, q->target, index, i, &table[2 * i + 1]);
    }
    for (i = 0; st == CAT89_OK && i < a; ++i)
    {
        st = cat89_acset_apply(q->c, q->source, index, i, &value);
        if (st == CAT89_OK)
        {
            vars[0] = q->offsets[e.source] + i;
            vars[1] = q->offsets[e.target] + value;
            st = cat89_constraint_table(q->problem, 2, vars, b, table);
        }
    }
    drop(q, table);
    return st;
}

static cat89_status encode(struct query *q)
{
    size_t i;
    size_t n = cat89_presentation_object_count(q->schema);
    size_t m = cat89_presentation_edge_count(q->schema);
    cat89_status st;

    st = cat89_constraint_new(q->allocator, &q->problem);
    if (st == CAT89_OK)
    {
        st = array(q, n, &q->offsets);
    }
    for (i = 0; st == CAT89_OK && i < n; ++i)
    {
        st = sort_variables(q, i);
    }
    for (i = 0; st == CAT89_OK && i < m; ++i)
    {
        st = arrow_relation(q, i);
    }
    return st;
}

cat89_status cat89_acset_query_match(
    cat89_category *category, const cat89_obj *source, const cat89_obj *target,
    int injective, cat89_constraint_solver solver, void *solver_ctx,
    const cat89_constraint_options *options, const cat89_allocator *allocator,
    cat89_constraint_result *result, cat89_mor **out)
{
    struct query q = {0};
    size_t *assignment = NULL;
    cat89_constraint_result solved;
    cat89_status st;

    if (result != NULL)
    {
        *result = CAT89_CONSTRAINT_UNKNOWN;
    }
    if (out != NULL)
    {
        *out = NULL;
    }
    if (out == NULL || result == NULL || solver == NULL ||
        !cat89_owns_obj(category, source) || !cat89_owns_obj(category, target))
    {
        return CAT89_INVALID;
    }
    q.schema = cat89_acset_schema(category);
    if (q.schema == NULL)
    {
        return CAT89_INVALID;
    }
    q.c = category;
    q.source = source;
    q.target = target;
    q.allocator = allocator;
    q.injective = injective;
    st = encode(&q);
    if (st == CAT89_OK)
    {
        st = array(&q, q.total, &assignment);
    }
    if (st == CAT89_OK)
    {
        st = cat89_constraint_solve(q.problem, solver, solver_ctx, options,
                                    assignment, q.total, &solved);
    }
    if (st == CAT89_OK && solved == CAT89_CONSTRAINT_SAT)
    {
        st =
            cat89_acset_mor(category, source, target, assignment, q.total, out);
    }
    if (st == CAT89_OK)
    {
        *result = solved;
    }
    drop(&q, assignment);
    drop(&q, q.offsets);
    cat89_constraint_release(q.problem);
    return st;
}
