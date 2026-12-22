#include "cat89.h"
#include "cat89/constraint.h"
#include <cat89/extension.h>
#include <cat89/finset.h>
#include <cat89/finset_query.h>
#include <stddef.h>

struct query
{
    cat89_category *category;
    cat89_mor *known;
    cat89_mor *target;
    const cat89_obj *source;
    const cat89_obj *destination;
    size_t variables;
    size_t domain;
    size_t inputs;
    const cat89_allocator *allocator;
    cat89_constraint_problem *problem;
    int right;
};

static cat89_status endpoints(struct query *q)
{
    const cat89_obj *a;
    const cat89_obj *b;
    const cat89_obj *c;
    const cat89_obj *d;
    cat89_status st;

    st = cat89_dom(q->category, q->known, &a);
    if (st == CAT89_OK)
    {
        st = cat89_cod(q->category, q->known, &b);
    }
    if (st == CAT89_OK)
    {
        st = cat89_dom(q->category, q->target, &c);
    }
    if (st == CAT89_OK)
    {
        st = cat89_cod(q->category, q->target, &d);
    }
    if (st != CAT89_OK)
    {
        return st;
    }
    if (q->right)
    {
        if (!cat89_obj_same(q->category, b, d))
        {
            return CAT89_DOMAIN;
        }
        q->source = c;
        q->destination = a;
    }
    else
    {
        if (!cat89_obj_same(q->category, a, c))
        {
            return CAT89_DOMAIN;
        }
        q->source = b;
        q->destination = d;
    }
    st = cat89_finset_cardinality(q->category, c, &q->inputs);
    if (st == CAT89_OK)
    {
        st = cat89_finset_cardinality(q->category, q->source, &q->variables);
    }
    if (st == CAT89_OK)
    {
        st = cat89_finset_cardinality(q->category, q->destination, &q->domain);
    }
    return st;
}

static cat89_status allocate(const cat89_allocator *allocator, size_t count,
                             size_t **out)
{
    size_t bytes;
    cat89_status st;

    *out = NULL;
    if (count == 0)
    {
        return CAT89_OK;
    }
    st = cat89_extension_size_mul(count, sizeof(size_t), &bytes);
    if (st != CAT89_OK)
    {
        return st;
    }
    *out = cat89_extension_alloc(allocator, bytes);
    return *out == NULL ? CAT89_NOMEM : CAT89_OK;
}

static cat89_status variables(struct query *q)
{
    size_t i;
    size_t id;
    cat89_status st;

    for (i = 0; i < q->variables; ++i)
    {
        st = cat89_constraint_variable(q->problem, q->domain, &id);
        if (st != CAT89_OK)
        {
            return st;
        }
    }
    return CAT89_OK;
}

static cat89_status right_table(struct query *q, size_t input, size_t *allowed)
{
    size_t wanted;
    size_t actual;
    size_t i;
    size_t rows = 0;
    cat89_status st;

    st = cat89_finset_apply(q->category, q->target, input, &wanted);
    if (st != CAT89_OK)
    {
        return st;
    }
    for (i = 0; i < q->domain; ++i)
    {
        st = cat89_finset_apply(q->category, q->known, i, &actual);
        if (st != CAT89_OK)
        {
            return st;
        }
        if (actual == wanted)
        {
            allowed[rows++] = i;
        }
    }
    return cat89_constraint_table(q->problem, 1, &input, rows, allowed);
}

static cat89_status right_constraints(struct query *q)
{
    size_t *allowed = NULL;
    size_t i;
    cat89_status st;

    if (q->inputs == 0)
    {
        return CAT89_OK;
    }
    st = allocate(q->allocator, q->domain, &allowed);
    for (i = 0; st == CAT89_OK && i < q->inputs; ++i)
    {
        st = right_table(q, i, allowed);
    }
    cat89_extension_free(q->allocator, allowed);
    return st;
}

static cat89_status left_constraints(struct query *q)
{
    size_t i;
    size_t variable;
    size_t wanted;
    cat89_status st = CAT89_OK;

    for (i = 0; st == CAT89_OK && i < q->inputs; ++i)
    {
        st = cat89_finset_apply(q->category, q->known, i, &variable);
        if (st == CAT89_OK)
        {
            st = cat89_finset_apply(q->category, q->target, i, &wanted);
        }
        if (st == CAT89_OK)
        {
            st = cat89_constraint_table(q->problem, 1, &variable, 1, &wanted);
        }
    }
    return st;
}

static cat89_status verify(struct query *q, cat89_mor *candidate)
{
    cat89_mor *composite = NULL;
    size_t i;
    size_t actual;
    size_t wanted;
    cat89_status st;

    st = q->right ? cat89_compose(q->category, q->known, candidate, &composite)
                  : cat89_compose(q->category, candidate, q->known, &composite);
    for (i = 0; st == CAT89_OK && i < q->inputs; ++i)
    {
        st = cat89_finset_apply(q->category, composite, i, &actual);
        if (st == CAT89_OK)
        {
            st = cat89_finset_apply(q->category, q->target, i, &wanted);
        }
        if (st == CAT89_OK && actual != wanted)
        {
            st = CAT89_CALLBACK;
        }
    }
    cat89_mor_release(q->category, composite);
    return st;
}

static cat89_status solve(struct query *q, cat89_constraint_solver solver,
                          void *ctx, const cat89_constraint_options *options,
                          cat89_constraint_result *out, cat89_mor **mor)
{
    size_t *assignment = NULL;
    cat89_mor *candidate = NULL;
    cat89_constraint_result result;
    cat89_status st;

    st = allocate(q->allocator, q->variables, &assignment);
    if (st == CAT89_OK)
    {
        st = cat89_constraint_solve(q->problem, solver, ctx, options,
                                    assignment, q->variables, &result);
    }
    if (st == CAT89_OK && result == CAT89_CONSTRAINT_SAT)
    {
        st = cat89_finset_mor(q->category, q->source, q->destination,
                              assignment, q->variables, &candidate);
        if (st == CAT89_OK)
        {
            st = verify(q, candidate);
        }
    }
    cat89_extension_free(q->allocator, assignment);
    if (st == CAT89_OK)
    {
        *out = result;
        *mor = candidate;
    }
    else
    {
        cat89_mor_release(q->category, candidate);
    }
    return st;
}

static cat89_status run(struct query *q, cat89_constraint_solver solver,
                        void *ctx, const cat89_constraint_options *options,
                        cat89_constraint_result *out, cat89_mor **mor)
{
    cat89_status st;

    if (out != NULL)
    {
        *out = CAT89_CONSTRAINT_UNKNOWN;
    }
    if (mor != NULL)
    {
        *mor = NULL;
    }
    if (out == NULL || mor == NULL || solver == NULL ||
        !cat89_finset_is_category(q->category))
    {
        return CAT89_INVALID;
    }
    st = endpoints(q);
    if (st == CAT89_OK)
    {
        st = cat89_constraint_new(q->allocator, &q->problem);
    }
    if (st == CAT89_OK)
    {
        st = variables(q);
    }
    if (st == CAT89_OK)
    {
        st = q->right ? right_constraints(q) : left_constraints(q);
    }
    if (st == CAT89_OK)
    {
        st = solve(q, solver, ctx, options, out, mor);
    }
    cat89_constraint_release(q->problem);
    return st;
}

cat89_status cat89_finset_query_right(cat89_category *category, cat89_mor *g,
                                      cat89_mor *h,
                                      cat89_constraint_solver solver, void *ctx,
                                      const cat89_constraint_options *options,
                                      const cat89_allocator *allocator,
                                      cat89_constraint_result *out,
                                      cat89_mor **mor)
{
    struct query q = {0};

    q.category = category;
    q.known = g;
    q.target = h;
    q.right = 1;
    q.allocator = allocator;
    return run(&q, solver, ctx, options, out, mor);
}

cat89_status cat89_finset_query_left(cat89_category *category, cat89_mor *f,
                                     cat89_mor *h,
                                     cat89_constraint_solver solver, void *ctx,
                                     const cat89_constraint_options *options,
                                     const cat89_allocator *allocator,
                                     cat89_constraint_result *out,
                                     cat89_mor **mor)
{
    struct query q = {0};

    q.category = category;
    q.known = f;
    q.target = h;
    q.right = 0;
    q.allocator = allocator;
    return run(&q, solver, ctx, options, out, mor);
}
