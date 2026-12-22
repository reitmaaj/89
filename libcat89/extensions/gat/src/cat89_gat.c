#include "cat89.h"
#include <cat89/extension.h>
#include <cat89/gat.h>
#include <stddef.h>

/* Substitution closures avoid allocating temporary substituted trees.
 * A variable under an environment refers to one argument in its
 * caller environment. Variables with no environment remain free levels.
 */
struct env
{
    size_t count;
    const cat89_gat_term *const *args;
    const struct env *outer;
};

struct scope
{
    const cat89_gat_signature *signature;
    size_t declarations;
    const cat89_gat_type *types;
    size_t variables;
};

static int term_shape(const cat89_gat_term *t)
{
    if (t == NULL)
    {
        return 0;
    }
    if (t->kind == CAT89_GAT_VARIABLE)
    {
        return t->arity == 0;
    }
    return t->kind == CAT89_GAT_APPLICATION &&
           (t->arity == 0 || t->args != NULL);
}

static cat89_status resolve(const cat89_gat_term **t, const struct env **e,
                            size_t *depth)
{
    while (*e != NULL && *t != NULL && (*t)->kind == CAT89_GAT_VARIABLE)
    {
        if (*depth == 0)
        {
            return CAT89_NOT_SUPPORTED;
        }
        --*depth;
        if ((*t)->index >= (*e)->count)
        {
            return CAT89_DOMAIN;
        }
        *t = (*e)->args[(*t)->index];
        *e = (*e)->outer;
    }
    return term_shape(*t) ? CAT89_OK : CAT89_INVALID;
}

static cat89_status terms_equal(const cat89_gat_term *a, const struct env *ae,
                                const cat89_gat_term *b, const struct env *be,
                                size_t depth)
{
    size_t i;
    cat89_status st;

    if (depth == 0)
    {
        return CAT89_NOT_SUPPORTED;
    }
    st = resolve(&a, &ae, &depth);
    if (st == CAT89_OK)
    {
        st = resolve(&b, &be, &depth);
    }
    if (st != CAT89_OK)
    {
        return st;
    }
    if (a->kind != b->kind || a->index != b->index || a->arity != b->arity)
    {
        return CAT89_DOMAIN;
    }
    for (i = 0; i < a->arity; ++i)
    {
        if (depth == 0)
        {
            return CAT89_NOT_SUPPORTED;
        }
        st = terms_equal(a->args[i], ae, b->args[i], be, depth - 1);
        if (st != CAT89_OK)
        {
            return st;
        }
    }
    return CAT89_OK;
}

static cat89_status types_equal(const cat89_gat_type *a, const struct env *ae,
                                const cat89_gat_type *b, const struct env *be,
                                size_t depth)
{
    size_t i;
    cat89_status st;

    if (a == NULL || b == NULL || (a->arity != 0 && a->args == NULL) ||
        (b->arity != 0 && b->args == NULL))
    {
        return CAT89_INVALID;
    }
    if (a->sort != b->sort || a->arity != b->arity)
    {
        return CAT89_DOMAIN;
    }
    for (i = 0; i < a->arity; ++i)
    {
        st = terms_equal(a->args[i], ae, b->args[i], be, depth);
        if (st != CAT89_OK)
        {
            return st;
        }
    }
    return CAT89_OK;
}

static cat89_status check_term(const struct scope *s,
                               const cat89_gat_term *term,
                               const cat89_gat_type *expected,
                               const struct env *expected_env, size_t depth);

static cat89_status check_arguments(const struct scope *s,
                                    const cat89_gat_context *parameters,
                                    const cat89_gat_term *const *args,
                                    size_t count, size_t depth)
{
    struct env e;
    size_t i;
    cat89_status st;

    if (count != parameters->count)
    {
        return CAT89_DOMAIN;
    }
    if (count != 0 && (args == NULL || parameters->types == NULL))
    {
        return CAT89_INVALID;
    }
    e.args = args;
    e.outer = NULL;
    for (i = 0; i < count; ++i)
    {
        e.count = i;
        st = check_term(s, args[i], &parameters->types[i], &e, depth);
        if (st != CAT89_OK)
        {
            return st;
        }
    }
    return CAT89_OK;
}

/* Return a borrowed inferred type and an environment describing any
 * required substitution into that type. The caller owns the env slot.
 */
static cat89_status infer(const struct scope *s, const cat89_gat_term *term,
                          size_t depth, const cat89_gat_type **type,
                          struct env *storage, const struct env **environment)
{
    const cat89_gat_decl *d;
    cat89_status st;

    if (depth == 0)
    {
        return CAT89_NOT_SUPPORTED;
    }
    if (!term_shape(term))
    {
        return CAT89_INVALID;
    }
    *environment = NULL;
    if (term->kind == CAT89_GAT_VARIABLE)
    {
        if (term->index >= s->variables)
        {
            return CAT89_DOMAIN;
        }
        *type = &s->types[term->index];
        return CAT89_OK;
    }
    if (term->index >= s->declarations)
    {
        return CAT89_DOMAIN;
    }
    d = &s->signature->declarations[term->index];
    if (d->kind != CAT89_GAT_OPERATION)
    {
        return CAT89_DOMAIN;
    }
    st = check_arguments(s, &d->parameters, term->args, term->arity, depth - 1);
    if (st != CAT89_OK)
    {
        return st;
    }
    storage->args = term->args;
    storage->count = term->arity;
    storage->outer = NULL;
    *type = &d->result;
    *environment = storage;
    return CAT89_OK;
}

static cat89_status check_term(const struct scope *s,
                               const cat89_gat_term *term,
                               const cat89_gat_type *expected,
                               const struct env *expected_env, size_t depth)
{
    const cat89_gat_type *actual;
    struct env e;
    const struct env *actual_env;
    cat89_status st;

    st = infer(s, term, depth, &actual, &e, &actual_env);
    if (st != CAT89_OK)
    {
        return st;
    }
    return types_equal(actual, actual_env, expected, expected_env, depth);
}

static cat89_status check_type(const struct scope *s,
                               const cat89_gat_type *type, size_t depth)
{
    const cat89_gat_decl *d;

    if (type == NULL)
    {
        return CAT89_INVALID;
    }
    if (depth == 0)
    {
        return CAT89_NOT_SUPPORTED;
    }
    if (type->sort >= s->declarations)
    {
        return CAT89_DOMAIN;
    }
    d = &s->signature->declarations[type->sort];
    if (d->kind != CAT89_GAT_SORT)
    {
        return CAT89_DOMAIN;
    }
    return check_arguments(s, &d->parameters, type->args, type->arity,
                           depth - 1);
}

static cat89_status
check_context(struct scope *s, const cat89_gat_context *context, size_t depth)
{
    size_t i;
    cat89_status st;

    if (context == NULL || (context->count != 0 && context->types == NULL))
    {
        return CAT89_INVALID;
    }
    s->types = context->types;
    for (i = 0; i < context->count; ++i)
    {
        s->variables = i;
        st = check_type(s, &context->types[i], depth);
        if (st != CAT89_OK)
        {
            return st;
        }
    }
    s->variables = context->count;
    return CAT89_OK;
}

static cat89_status check_equation(struct scope *s,
                                   const cat89_gat_equation *equation,
                                   size_t depth)
{
    const cat89_gat_type *type;
    struct env e;
    const struct env *environment;
    cat89_status st;

    st = check_context(s, &equation->context, depth);
    if (st == CAT89_OK)
    {
        st = infer(s, equation->left, depth, &type, &e, &environment);
    }
    if (st == CAT89_OK)
    {
        st = check_term(s, equation->right, type, environment, depth);
    }
    return st;
}

cat89_status cat89_gat_validate(const cat89_gat_signature *signature,
                                size_t depth)
{
    struct scope s;
    const cat89_gat_decl *d;
    size_t i;
    cat89_status st;

    if (signature == NULL ||
        (signature->count != 0 && signature->declarations == NULL) ||
        (signature->equations != 0 && signature->relations == NULL))
    {
        return CAT89_INVALID;
    }
    s.signature = signature;
    for (i = 0; i < signature->count; ++i)
    {
        s.declarations = i;
        d = &signature->declarations[i];
        if (d->kind != CAT89_GAT_SORT && d->kind != CAT89_GAT_OPERATION)
        {
            return CAT89_INVALID;
        }
        st = check_context(&s, &d->parameters, depth);
        if (st == CAT89_OK && d->kind == CAT89_GAT_OPERATION)
        {
            st = check_type(&s, &d->result, depth);
        }
        if (st != CAT89_OK)
        {
            return st;
        }
    }
    s.declarations = signature->count;
    for (i = 0; i < signature->equations; ++i)
    {
        st = check_equation(&s, &signature->relations[i], depth);
        if (st != CAT89_OK)
        {
            return st;
        }
    }
    return CAT89_OK;
}

cat89_status cat89_gat_check(const cat89_gat_signature *signature,
                             const cat89_gat_context *context,
                             const cat89_gat_term *term,
                             const cat89_gat_type *expected, size_t depth)
{
    struct scope s;
    cat89_status st;

    st = cat89_gat_validate(signature, depth);
    if (st != CAT89_OK)
    {
        return st;
    }
    s.signature = signature;
    s.declarations = signature->count;
    st = check_context(&s, context, depth);
    if (st == CAT89_OK)
    {
        st = check_type(&s, expected, depth);
    }
    if (st == CAT89_OK)
    {
        st = check_term(&s, term, expected, NULL, depth);
    }
    return st;
}

struct evaluation
{
    const void *const *valuation;
    cat89_gat_apply apply;
    void *ctx;
    const cat89_allocator *allocator;
};

static cat89_status evaluate(struct evaluation *e, const cat89_gat_term *t,
                             size_t depth, const void **out)
{
    const void **args = NULL;
    size_t bytes;
    size_t i;
    cat89_status st = CAT89_OK;

    *out = NULL;
    if (depth == 0)
    {
        return CAT89_NOT_SUPPORTED;
    }
    if (t->kind == CAT89_GAT_VARIABLE)
    {
        *out = e->valuation[t->index];
        return CAT89_OK;
    }
    if (t->arity != 0)
    {
        st = cat89_extension_size_mul(t->arity, sizeof(*args), &bytes);
        if (st != CAT89_OK)
        {
            return st;
        }
        args = cat89_extension_alloc(e->allocator, bytes);
        if (args == NULL)
        {
            return CAT89_NOMEM;
        }
    }
    for (i = 0; i < t->arity && st == CAT89_OK; ++i)
    {
        st = evaluate(e, t->args[i], depth - 1, &args[i]);
    }
    if (st == CAT89_OK)
    {
        st = e->apply(e->ctx, t->index, args, t->arity, out);
    }
    cat89_extension_free(e->allocator, args);
    if (st != CAT89_OK)
    {
        *out = NULL;
    }
    return st;
}

cat89_status
cat89_gat_evaluate(const cat89_gat_signature *signature,
                   const cat89_gat_context *context, const cat89_gat_term *term,
                   const cat89_gat_type *expected, const void *const *valuation,
                   size_t count, cat89_gat_apply apply, void *ctx, size_t depth,
                   const cat89_allocator *allocator, const void **out)
{
    struct evaluation e;
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    if (context == NULL || context->count != count || apply == NULL ||
        (count != 0 && valuation == NULL))
    {
        return CAT89_INVALID;
    }
    st = cat89_gat_check(signature, context, term, expected, depth);
    if (st != CAT89_OK)
    {
        return st;
    }
    e.valuation = valuation;
    e.apply = apply;
    e.ctx = ctx;
    e.allocator = allocator;
    return evaluate(&e, term, depth, out);
}
