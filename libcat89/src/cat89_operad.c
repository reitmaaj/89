#include "cat89.h"
#include <cat89/operad.h>
#include <stddef.h>

static int complete(const cat89_operad_ops *ops)
{
    return ops != NULL && ops->same_color != NULL && ops->profile != NULL &&
           ops->identity != NULL && ops->insert != NULL && ops->release != NULL;
}

static cat89_status profile(const cat89_operad_ops *ops, void *ctx,
                            const cat89_operad_operation *op,
                            cat89_operad_profile *out)
{
    cat89_status st;

    if (op == NULL)
    {
        return CAT89_INVALID;
    }
    out->count = 0;
    out->inputs = NULL;
    out->output = NULL;
    st = ops->profile(ctx, op, out);
    if (st == CAT89_OK &&
        (out->output == NULL || (out->count != 0 && out->inputs == NULL)))
    {
        st = CAT89_CALLBACK;
    }
    return st;
}

void cat89_operad_release(const cat89_operad_ops *ops, void *ctx,
                          cat89_operad_operation *op)
{
    if (op != NULL && ops != NULL && ops->release != NULL)
    {
        ops->release(ctx, op);
    }
}

cat89_status cat89_operad_identity(const cat89_operad_ops *ops, void *ctx,
                                   const void *color,
                                   cat89_operad_operation **out)
{
    cat89_operad_operation *op = NULL;
    cat89_operad_profile p = {NULL, 0, NULL};
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    if (!complete(ops) || color == NULL)
    {
        return CAT89_INVALID;
    }
    st = ops->identity(ctx, color, &op);
    if (st == CAT89_OK)
    {
        st = profile(ops, ctx, op, &p);
    }
    if (st == CAT89_OK && (p.count != 1 || p.inputs[0] == NULL ||
                           !ops->same_color(ctx, color, p.output) ||
                           !ops->same_color(ctx, color, p.inputs[0])))
    {
        st = CAT89_CALLBACK;
    }
    if (st != CAT89_OK)
    {
        cat89_operad_release(ops, ctx, op);
        return st;
    }
    *out = op;
    return CAT89_OK;
}

static cat89_status check_insert(const cat89_operad_ops *ops, void *ctx,
                                 const cat89_operad_profile *outer,
                                 const cat89_operad_profile *inner, size_t slot,
                                 const cat89_operad_profile *result,
                                 size_t count)
{
    size_t i;
    const void *expected;

    if (count != result->count ||
        !ops->same_color(ctx, outer->output, result->output))
    {
        return CAT89_CALLBACK;
    }
    for (i = 0; i < count; ++i)
    {
        if (i < slot)
        {
            expected = outer->inputs[i];
        }
        else if (i - slot < inner->count)
        {
            expected = inner->inputs[i - slot];
        }
        else
        {
            expected = outer->inputs[i - inner->count + 1];
        }
        if (expected == NULL || result->inputs[i] == NULL ||
            !ops->same_color(ctx, expected, result->inputs[i]))
        {
            return CAT89_CALLBACK;
        }
    }
    return CAT89_OK;
}

cat89_status cat89_operad_insert(const cat89_operad_ops *ops, void *ctx,
                                 const cat89_operad_operation *outer,
                                 size_t slot,
                                 const cat89_operad_operation *inner,
                                 cat89_operad_operation **out)
{
    cat89_operad_profile a = {NULL, 0, NULL};
    cat89_operad_profile b = {NULL, 0, NULL};
    cat89_operad_profile p = {NULL, 0, NULL};
    cat89_operad_operation *op = NULL;
    size_t count;
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    if (!complete(ops))
    {
        return CAT89_INVALID;
    }
    st = profile(ops, ctx, outer, &a);
    if (st == CAT89_OK)
    {
        st = profile(ops, ctx, inner, &b);
    }
    if (st != CAT89_OK)
    {
        return st;
    }
    if (slot >= a.count || a.inputs[slot] == NULL ||
        !ops->same_color(ctx, a.inputs[slot], b.output))
    {
        return CAT89_DOMAIN;
    }
    if (b.count > (size_t)-1 - (a.count - 1))
    {
        return CAT89_NOMEM;
    }
    count = a.count - 1 + b.count;
    st = ops->insert(ctx, outer, slot, inner, &op);
    if (st == CAT89_OK)
    {
        st = profile(ops, ctx, op, &p);
    }
    if (st == CAT89_OK)
    {
        st = check_insert(ops, ctx, &a, &b, slot, &p, count);
    }
    if (st != CAT89_OK)
    {
        cat89_operad_release(ops, ctx, op);
        return st;
    }
    *out = op;
    return CAT89_OK;
}
