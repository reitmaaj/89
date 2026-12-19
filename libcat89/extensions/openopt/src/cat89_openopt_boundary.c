#include "cat89.h"
#include "cat89/optimization.h"
#include <cat89/extension.h>
#include <cat89/openopt.h>
#include <stddef.h>

struct cat89_openopt
{
    cat89_allocator allocator;
    cat89_opt_problem *problem;
    size_t ni;
    size_t no;
    size_t *in;
    size_t *out;
};

static cat89_status ports_new(const cat89_allocator *a, size_t n, size_t **out)
{
    size_t bytes;
    cat89_status s;
    *out = NULL;
    if (!n)
    {
        return CAT89_OK;
    }
    s = cat89_extension_size_mul(n, sizeof(size_t), &bytes);
    if (s != CAT89_OK)
    {
        return s;
    }
    *out = cat89_extension_alloc(a, bytes);
    return *out ? CAT89_OK : CAT89_NOMEM;
}

static cat89_status ports_check(size_t n, const size_t *ports, size_t vars)
{
    size_t i;
    if (n && !ports)
    {
        return CAT89_INVALID;
    }
    for (i = 0; i < n; ++i)
    {
        if (ports[i] >= vars)
        {
            return CAT89_DOMAIN;
        }
    }
    return CAT89_OK;
}

void cat89_openopt_release(cat89_openopt *p)
{
    if (p)
    {
        cat89_opt_release(p->problem);
        cat89_extension_free(&p->allocator, p->in);
        cat89_extension_free(&p->allocator, p->out);
        cat89_extension_free(&p->allocator, p);
    }
}

static cat89_status shell_new(const cat89_allocator *a, size_t ni, size_t no,
                              cat89_openopt **out)
{
    cat89_openopt *p;
    cat89_status s;
    *out = NULL;
    if (!a)
    {
        a = cat89_allocator_default();
    }
    if (!a->alloc || !a->realloc || !a->free)
    {
        return CAT89_INVALID;
    }
    p = cat89_extension_alloc(a, sizeof(*p));
    if (!p)
    {
        return CAT89_NOMEM;
    }
    p->allocator = *a;
    p->problem = NULL;
    p->in = NULL;
    p->out = NULL;
    p->ni = ni;
    p->no = no;
    s = ports_new(a, ni, &p->in);
    if (s == CAT89_OK)
    {
        s = ports_new(a, no, &p->out);
    }
    if (s != CAT89_OK)
    {
        cat89_openopt_release(p);
        return s;
    }
    *out = p;
    return CAT89_OK;
}

static void copy_ports(size_t *dst, const size_t *src, size_t n, size_t shift)
{
    size_t i;
    for (i = 0; i < n; ++i)
    {
        dst[i] = src[i] + shift;
    }
}

static cat89_status clone_model(const cat89_opt_problem *model,
                                const cat89_allocator *a,
                                cat89_opt_problem **out)
{
    cat89_opt_problem *empty;
    cat89_opt_sense sense;
    double offset;
    cat89_status s = cat89_opt_objective(model, &sense, &offset);
    if (s != CAT89_OK)
    {
        return s;
    }
    s = cat89_opt_new(a, sense, 0.0, &empty);
    if (s == CAT89_OK)
    {
        s = cat89_openopt_glue(model, empty, 0, NULL, NULL, a, out);
        cat89_opt_release(empty);
    }
    return s;
}

cat89_status cat89_openopt_new(const cat89_opt_problem *model, size_t inputs,
                               const size_t *input, size_t outputs,
                               const size_t *output,
                               const cat89_allocator *allocator,
                               cat89_openopt **out)
{
    cat89_openopt *p;
    cat89_status s;
    size_t n;
    if (!out)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    if (!model)
    {
        return CAT89_INVALID;
    }
    n = cat89_opt_variable_count(model);
    s = ports_check(inputs, input, n);
    if (s == CAT89_OK)
    {
        s = ports_check(outputs, output, n);
    }
    if (s != CAT89_OK)
    {
        return s;
    }
    s = shell_new(allocator, inputs, outputs, &p);
    if (s != CAT89_OK)
    {
        return s;
    }
    s = clone_model(model, allocator, &p->problem);
    if (s != CAT89_OK)
    {
        cat89_openopt_release(p);
        return s;
    }
    copy_ports(p->in, input, inputs, 0);
    copy_ports(p->out, output, outputs, 0);
    *out = p;
    return CAT89_OK;
}

const cat89_opt_problem *cat89_openopt_problem(const cat89_openopt *p)
{
    return p ? p->problem : NULL;
}

size_t cat89_openopt_input_count(const cat89_openopt *p)
{
    return p ? p->ni : 0;
}

size_t cat89_openopt_output_count(const cat89_openopt *p)
{
    return p ? p->no : 0;
}

const size_t *cat89_openopt_inputs(const cat89_openopt *p)
{
    return p ? p->in : NULL;
}

const size_t *cat89_openopt_outputs(const cat89_openopt *p)
{
    return p ? p->out : NULL;
}

cat89_status cat89_openopt_identity(size_t n, cat89_opt_sense sense,
                                    const cat89_allocator *allocator,
                                    cat89_openopt **out)
{
    cat89_openopt *p;
    const cat89_opt_variable v = {{0, 0, 0.0, 0.0}, 0.0, 0};
    size_t i;
    size_t id;
    cat89_status s;
    if (!out)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    s = shell_new(allocator, n, n, &p);
    if (s != CAT89_OK)
    {
        return s;
    }
    s = cat89_opt_new(allocator, sense, 0.0, &p->problem);
    for (i = 0; i < n && s == CAT89_OK; ++i)
    {
        s = cat89_opt_add_variable(p->problem, &v, &id);
        p->in[i] = i;
        p->out[i] = i;
    }
    if (s != CAT89_OK)
    {
        cat89_openopt_release(p);
        return s;
    }
    *out = p;
    return CAT89_OK;
}

static cat89_status combine(const cat89_openopt *a, const cat89_openopt *b,
                            int tensor, const cat89_allocator *allocator,
                            cat89_openopt **out)
{
    cat89_openopt *p;
    size_t ni = a->ni;
    size_t no = b->no;
    size_t shift = cat89_opt_variable_count(a->problem);
    cat89_status s;
    if (tensor)
    {
        s = cat89_extension_size_add(ni, b->ni, &ni);
        if (s != CAT89_OK)
        {
            return s;
        }
        s = cat89_extension_size_add(a->no, no, &no);
        if (s != CAT89_OK)
        {
            return s;
        }
    }
    else if (a->no != b->ni)
    {
        return CAT89_DOMAIN;
    }
    s = shell_new(allocator, ni, no, &p);
    if (s != CAT89_OK)
    {
        return s;
    }
    s = cat89_openopt_glue(a->problem, b->problem, tensor ? 0 : a->no, a->out,
                           b->in, allocator, &p->problem);
    if (s != CAT89_OK)
    {
        cat89_openopt_release(p);
        return s;
    }
    copy_ports(p->in, a->in, a->ni, 0);
    if (tensor)
    {
        if (b->ni)
        {
            copy_ports(p->in + a->ni, b->in, b->ni, shift);
        }
        copy_ports(p->out, a->out, a->no, 0);
        if (b->no)
        {
            copy_ports(p->out + a->no, b->out, b->no, shift);
        }
    }
    else
    {
        copy_ports(p->out, b->out, b->no, shift);
    }
    *out = p;
    return CAT89_OK;
}

cat89_status cat89_openopt_compose(const cat89_openopt *g,
                                   const cat89_openopt *f,
                                   const cat89_allocator *allocator,
                                   cat89_openopt **out)
{
    if (!out)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    return f && g ? combine(f, g, 0, allocator, out) : CAT89_INVALID;
}

cat89_status cat89_openopt_tensor(const cat89_openopt *a,
                                  const cat89_openopt *b,
                                  const cat89_allocator *allocator,
                                  cat89_openopt **out)
{
    if (!out)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    return a && b ? combine(a, b, 1, allocator, out) : CAT89_INVALID;
}
