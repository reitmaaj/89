#include "cat89.h"
#include <cat89/constraint.h>
#include <cat89/extension.h>
#include <string.h>

struct cat89_constraint_problem
{
    cat89_allocator allocator;
    cat89_extension_vec domains;
    cat89_extension_vec relations;
};

cat89_status cat89_constraint_new(const cat89_allocator *allocator,
                                  cat89_constraint_problem **out)
{
    cat89_constraint_problem *p;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    if (allocator == NULL)
    {
        allocator = cat89_allocator_default();
    }
    if (allocator->alloc == NULL || allocator->free == NULL)
    {
        return CAT89_INVALID;
    }
    p = cat89_extension_alloc(allocator, sizeof(*p));
    if (p == NULL)
    {
        return CAT89_NOMEM;
    }
    p->allocator = *allocator;
    cat89_extension_vec_init(&p->domains, sizeof(size_t));
    cat89_extension_vec_init(&p->relations, sizeof(cat89_constraint_relation));
    *out = p;
    return CAT89_OK;
}

void cat89_constraint_release(cat89_constraint_problem *p)
{
    size_t i;
    const cat89_constraint_relation *r;
    cat89_allocator allocator;

    if (p == NULL)
    {
        return;
    }
    allocator = p->allocator;
    for (i = 0; i < p->relations.len; ++i)
    {
        r = cat89_extension_vec_at(&p->relations, i);
        cat89_extension_free(&allocator, (void *)r->variables);
        cat89_extension_free(&allocator, (void *)r->values);
    }
    cat89_extension_vec_free(&p->relations, &allocator);
    cat89_extension_vec_free(&p->domains, &allocator);
    cat89_extension_free(&allocator, p);
}

cat89_status cat89_constraint_variable(cat89_constraint_problem *p,
                                       size_t domain, size_t *out)
{
    cat89_status st;
    size_t index;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = 0;
    if (p == NULL)
    {
        return CAT89_INVALID;
    }
    index = p->domains.len;
    st = cat89_extension_vec_push(&p->domains, &p->allocator, &domain);
    if (st == CAT89_OK)
    {
        *out = index;
    }
    return st;
}

size_t cat89_constraint_variable_count(const cat89_constraint_problem *p)
{
    return p == NULL ? 0 : p->domains.len;
}

size_t cat89_constraint_relation_count(const cat89_constraint_problem *p)
{
    return p == NULL ? 0 : p->relations.len;
}

cat89_status cat89_constraint_domain(const cat89_constraint_problem *p,
                                     size_t variable, size_t *out)
{
    const size_t *value;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = 0;
    if (p == NULL)
    {
        return CAT89_INVALID;
    }
    value = cat89_extension_vec_at(&p->domains, variable);
    if (value == NULL)
    {
        return CAT89_INVALID;
    }
    *out = *value;
    return CAT89_OK;
}

cat89_status cat89_constraint_relation_at(const cat89_constraint_problem *p,
                                          size_t index,
                                          cat89_constraint_relation *out)
{
    const cat89_constraint_relation *r;
    static const cat89_constraint_relation empty = {0};

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = empty;
    if (p == NULL)
    {
        return CAT89_INVALID;
    }
    r = cat89_extension_vec_at(&p->relations, index);
    if (r == NULL)
    {
        return CAT89_INVALID;
    }
    *out = *r;
    return CAT89_OK;
}

static cat89_status copy_array(const cat89_allocator *a, const size_t *src,
                               size_t count, const size_t **out)
{
    size_t bytes;
    size_t i;
    size_t *copy;
    cat89_status st;

    *out = NULL;
    if (count == 0)
    {
        return CAT89_OK;
    }
    if (src == NULL)
    {
        return CAT89_INVALID;
    }
    st = cat89_extension_size_mul(count, sizeof(size_t), &bytes);
    if (st != CAT89_OK)
    {
        return st;
    }
    copy = cat89_extension_alloc(a, bytes);
    if (copy == NULL)
    {
        return CAT89_NOMEM;
    }
    for (i = 0; i < count; ++i)
    {
        copy[i] = src[i];
    }
    *out = copy;
    return CAT89_OK;
}

static cat89_status check_relation(const cat89_constraint_problem *p,
                                   size_t arity, const size_t *vars,
                                   size_t cells, const size_t *values)
{
    size_t i;
    const size_t *domain;

    if ((arity != 0 && vars == NULL) || (cells != 0 && values == NULL))
    {
        return CAT89_INVALID;
    }
    for (i = 0; i < arity; ++i)
    {
        if (vars[i] >= p->domains.len)
        {
            return CAT89_INVALID;
        }
    }
    for (i = 0; i < cells; ++i)
    {
        domain = cat89_extension_vec_at(&p->domains, vars[i % arity]);
        if (values[i] >= *domain)
        {
            return CAT89_DOMAIN;
        }
    }
    return CAT89_OK;
}

static cat89_status append(cat89_constraint_problem *p,
                           cat89_constraint_kind kind, size_t arity,
                           const size_t *vars, size_t rows,
                           const size_t *values)
{
    cat89_constraint_relation r;
    size_t cells;
    size_t bytes;
    cat89_status st;

    if (p == NULL)
    {
        return CAT89_INVALID;
    }
    st = cat89_extension_size_mul(arity, rows, &cells);
    if (st == CAT89_OK)
    {
        st = cat89_extension_size_mul(arity, sizeof(size_t), &bytes);
    }
    if (st == CAT89_OK)
    {
        st = cat89_extension_size_mul(cells, sizeof(size_t), &bytes);
    }
    if (st != CAT89_OK)
    {
        return st;
    }
    st = check_relation(p, arity, vars, cells, values);
    if (st != CAT89_OK)
    {
        return st;
    }
    r.kind = kind;
    r.arity = arity;
    r.rows = rows;
    r.variables = NULL;
    r.values = NULL;
    st = copy_array(&p->allocator, vars, arity, &r.variables);
    if (st == CAT89_OK)
    {
        st = copy_array(&p->allocator, values, cells, &r.values);
    }
    if (st == CAT89_OK)
    {
        st = cat89_extension_vec_push(&p->relations, &p->allocator, &r);
    }
    if (st != CAT89_OK)
    {
        cat89_extension_free(&p->allocator, (void *)r.variables);
        cat89_extension_free(&p->allocator, (void *)r.values);
    }
    return st;
}

static cat89_status binary(cat89_constraint_problem *p,
                           cat89_constraint_kind kind, size_t a, size_t b)
{
    size_t vars[2];

    vars[0] = a;
    vars[1] = b;
    return append(p, kind, 2, vars, 0, NULL);
}

cat89_status cat89_constraint_equal(cat89_constraint_problem *p, size_t a,
                                    size_t b)
{
    return binary(p, CAT89_CONSTRAINT_EQUAL, a, b);
}

cat89_status cat89_constraint_unequal(cat89_constraint_problem *p, size_t a,
                                      size_t b)
{
    return binary(p, CAT89_CONSTRAINT_UNEQUAL, a, b);
}

cat89_status cat89_constraint_table(cat89_constraint_problem *p, size_t arity,
                                    const size_t *vars, size_t rows,
                                    const size_t *values)
{
    return append(p, CAT89_CONSTRAINT_TABLE, arity, vars, rows, values);
}

static int table_accepts(const cat89_constraint_relation *r, const size_t *a)
{
    size_t i;
    size_t j;

    if (r->arity == 0)
    {
        return r->rows != 0;
    }
    for (i = 0; i < r->rows; ++i)
    {
        for (j = 0; j < r->arity; ++j)
        {
            if (a[r->variables[j]] != r->values[i * r->arity + j])
            {
                break;
            }
        }
        if (j == r->arity)
        {
            return 1;
        }
    }
    return 0;
}

static int accepts(const cat89_constraint_relation *r, const size_t *a)
{
    if (r->kind == CAT89_CONSTRAINT_TABLE)
    {
        return table_accepts(r, a);
    }
    if (r->kind == CAT89_CONSTRAINT_EQUAL)
    {
        return a[r->variables[0]] == a[r->variables[1]];
    }
    return a[r->variables[0]] != a[r->variables[1]];
}

cat89_status cat89_constraint_validate(const cat89_constraint_problem *p,
                                       const size_t *a, size_t count, int *out)
{
    size_t i;
    const size_t *domain;
    const cat89_constraint_relation *r;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = 0;
    if (p == NULL || count != p->domains.len || (count != 0 && a == NULL))
    {
        return CAT89_INVALID;
    }
    for (i = 0; i < count; ++i)
    {
        domain = cat89_extension_vec_at(&p->domains, i);
        if (a[i] >= *domain)
        {
            return CAT89_OK;
        }
    }
    for (i = 0; i < p->relations.len; ++i)
    {
        r = cat89_extension_vec_at(&p->relations, i);
        if (!accepts(r, a))
        {
            return CAT89_OK;
        }
    }
    *out = 1;
    return CAT89_OK;
}

cat89_status cat89_constraint_solve(const cat89_constraint_problem *p,
                                    cat89_constraint_solver solver, void *ctx,
                                    const cat89_constraint_options *options,
                                    size_t *a, size_t count,
                                    cat89_constraint_result *out)
{
    static const cat89_constraint_options unlimited = {0, 0};
    cat89_constraint_result result = CAT89_CONSTRAINT_UNKNOWN;
    size_t *tmp = NULL;
    size_t bytes;
    cat89_status st;
    int valid;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = CAT89_CONSTRAINT_UNKNOWN;
    if (p == NULL || solver == NULL || count != p->domains.len ||
        (count != 0 && a == NULL))
    {
        return CAT89_INVALID;
    }
    if (options == NULL)
    {
        options = &unlimited;
    }
    st = cat89_extension_size_mul(count, sizeof(size_t), &bytes);
    if (st != CAT89_OK)
    {
        return st;
    }
    if (count != 0)
    {
        tmp = cat89_extension_alloc(&p->allocator, bytes);
        if (tmp == NULL)
        {
            return CAT89_NOMEM;
        }
        memset(tmp, 0, bytes);
    }
    st = solver(ctx, p, options, tmp, &result);
    if (st == CAT89_OK && result == CAT89_CONSTRAINT_SAT)
    {
        st = cat89_constraint_validate(p, tmp, count, &valid);
        if (st == CAT89_OK && !valid)
        {
            st = CAT89_CALLBACK;
        }
        if (st == CAT89_OK && count != 0)
        {
            memcpy(a, tmp, bytes);
        }
    }
    else if (st == CAT89_OK && result != CAT89_CONSTRAINT_UNSAT &&
             result != CAT89_CONSTRAINT_UNKNOWN)
    {
        st = CAT89_CALLBACK;
    }
    cat89_extension_free(&p->allocator, tmp);
    if (st == CAT89_OK)
    {
        *out = result;
    }
    return st;
}
