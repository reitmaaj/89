#include <mcmc89/stdlib/compose.h>
#include "mcmc89.h"
#include <mcmc89/stdlib/rng.h>

static int valid_workspace(const mcmc89_composite_workspace *w, size_t n)
{
    return !w || (w->count == n && (!n || w->instances));
}

static mcmc89_status call_child(const mcmc89_kernel *kernel,
    void *instance, mcmc89_state *state, mcmc89_rng *rng,
    mcmc89_report *report)
{
    mcmc89_binding binding;
    binding.kernel = *kernel;
    binding.instance = instance;
    return mcmc89_step(&binding, state, rng, report);
}

mcmc89_status mcmc89_identity_step(const void *config, void *instance,
    mcmc89_state *state, mcmc89_rng *rng, mcmc89_report *report)
{
    (void)config;
    (void)instance;
    (void)state;
    (void)rng;
    if (!report)
        return MCMC89_INVALID;
    report->completed = 1;
    return MCMC89_OK;
}

mcmc89_status mcmc89_sequence_step(const void *config, void *instance,
    mcmc89_state *state, mcmc89_rng *rng, mcmc89_report *report)
{
    const mcmc89_sequence_config *c = config;
    mcmc89_report part;
    mcmc89_status s;
    size_t i;
    const mcmc89_composite_workspace *w = instance;
    if (!c || (c->count && !c->children) || !report ||
        !valid_workspace(w, c->count))
        return MCMC89_INVALID;
    for (i = 0; i < c->count; ++i)
        if (!c->children[i].step)
            return MCMC89_INVALID;
    for (i = 0; i < c->count; ++i)
    {
        s = call_child(&c->children[i], w ? w->instances[i] : NULL,
            state, rng, &part);
        mcmc89_report_add(report, &part);
        if (s != MCMC89_OK)
            return s;
    }
    return MCMC89_OK;
}

mcmc89_status mcmc89_repeat_step(const void *config, void *instance,
    mcmc89_state *state, mcmc89_rng *rng, mcmc89_report *report)
{
    const mcmc89_repeat_config *c = config;
    mcmc89_report part;
    mcmc89_status s;
    size_t i;
    if (!c || !c->child.step || !report)
        return MCMC89_INVALID;
    for (i = 0; i < c->count; ++i)
    {
        s = call_child(&c->child, instance, state, rng, &part);
        mcmc89_report_add(report, &part);
        if (s != MCMC89_OK)
            return s;
    }
    return MCMC89_OK;
}

mcmc89_status mcmc89_mixture_step(const void *config, void *instance,
    mcmc89_state *state, mcmc89_rng *rng, mcmc89_report *report)
{
    const mcmc89_mixture_config *c = config;
    double max = 0.0, sum = 0.0, u, running = 0.0;
    size_t i, last = 0;
    mcmc89_status s;
    const mcmc89_composite_workspace *w = instance;
    if (!c || !c->children || !c->weights || !c->count || !report ||
        !valid_workspace(w, c->count))
        return MCMC89_INVALID;
    for (i = 0; i < c->count; ++i)
    {
        if (!c->children[i].step ||
            !mcmc89_finite(c->weights[i]) || c->weights[i] < 0.0)
            return MCMC89_INVALID;
        if (c->weights[i] > max)
            max = c->weights[i];
    }
    if (max == 0.0)
        return MCMC89_INVALID;
    for (i = 0; i < c->count; ++i)
        sum += c->weights[i] / max;
    if (!mcmc89_finite(sum))
        return MCMC89_NUMERIC;
    s = mcmc89_uniform(rng, &u);
    if (s != MCMC89_OK)
        return s;
    for (i = 0; i < c->count; ++i)
    {
        if (c->weights[i] == 0.0)
            continue;
        last = i;
        running += c->weights[i] / max;
        if (u * sum < running)
            break;
    }
    return call_child(&c->children[last], w ? w->instances[last] : NULL,
        state, rng, report);
}

typedef struct
{
    mcmc89_state *parent;
    size_t offset;
} block_view;

static const void *block_current(const void *context)
{
    const block_view *b = context;
    const unsigned char *p = mcmc89_state_view(b->parent);
    return p ? p + b->offset : NULL;
}

static mcmc89_status block_begin(void *context, void **candidate)
{
    block_view *b = context;
    void *p;
    mcmc89_status s = mcmc89_state_begin(b->parent, &p);
    if (s == MCMC89_OK)
        *candidate = (unsigned char *)p + b->offset;
    return s;
}

static void block_commit(void *context)
{
    block_view *b = context;
    (void)mcmc89_state_commit(b->parent);
}

static void block_abort(void *context)
{
    block_view *b = context;
    mcmc89_state_abort(b->parent);
}

static const mcmc89_state_ops block_ops =
{
    block_current, block_begin, block_commit, block_abort
};

mcmc89_status mcmc89_block_step(const void *config, void *instance,
    mcmc89_state *state, mcmc89_rng *rng, mcmc89_report *report)
{
    const mcmc89_block_config *c = config;
    block_view b;
    mcmc89_state sub;
    mcmc89_status s;
    if (!c || !c->block_size || c->offset > c->object_size ||
        c->block_size > c->object_size - c->offset || !report)
        return MCMC89_INVALID;
    b.parent = state;
    b.offset = c->offset;
    s = mcmc89_state_init(&sub, &block_ops, &b);
    if (s != MCMC89_OK)
        return s;
    return call_child(&c->child, instance, &sub, rng, report);
}
