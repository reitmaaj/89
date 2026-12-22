#include <float.h>
#include <limits.h>
#include <mcmc89.h>
#include <stddef.h>

int mcmc89_finite(double value)
{
    return value >= -DBL_MAX && value <= DBL_MAX;
}

mcmc89_status mcmc89_bits(mcmc89_rng *rng, unsigned long *word)
{
    mcmc89_status s;
    if (!rng || !rng->bits || !word)
        return MCMC89_INVALID;
    s = rng->bits(rng->context, word);
    if (s != MCMC89_OK)
        return s == MCMC89_ZERO ? MCMC89_ERROR : s;
    return *word <= 0xffffffffUL ? MCMC89_OK : MCMC89_NUMERIC;
}

mcmc89_status mcmc89_state_init(mcmc89_state *state,
    const mcmc89_state_ops *ops, void *context)
{
    if (!state || !ops || !ops->view || !ops->begin ||
        !ops->commit || !ops->abort || !ops->view(context))
        return MCMC89_INVALID;
    state->ops = ops;
    state->context = context;
    state->active = 0;
    return MCMC89_OK;
}

const void *mcmc89_state_view(const mcmc89_state *state)
{
    if (!state || !state->ops)
        return NULL;
    return state->ops->view(state->context);
}

mcmc89_status mcmc89_state_begin(mcmc89_state *state, void **candidate)
{
    mcmc89_status s;
    if (!state || !state->ops || state->active || !candidate)
        return MCMC89_INVALID;
    *candidate = NULL;
    s = state->ops->begin(state->context, candidate);
    if (s != MCMC89_OK)
        return s == MCMC89_ZERO ? MCMC89_ERROR : s;
    if (!*candidate)
    {
        state->ops->abort(state->context);
        return MCMC89_ERROR;
    }
    state->active = 1;
    return MCMC89_OK;
}

mcmc89_status mcmc89_state_commit(mcmc89_state *state)
{
    if (!state || !state->ops || !state->active)
        return MCMC89_INVALID;
    state->ops->commit(state->context);
    state->active = 0;
    return MCMC89_OK;
}

void mcmc89_state_abort(mcmc89_state *state)
{
    if (state && state->ops && state->active)
    {
        state->ops->abort(state->context);
        state->active = 0;
    }
}

mcmc89_status mcmc89_logp(const mcmc89_target *target,
    const void *state, double *value)
{
    mcmc89_status s;
    if (!target || !target->logp || !state || !value)
        return MCMC89_INVALID;
    s = target->logp(state, target->context, value);
    if (s == MCMC89_OK && !mcmc89_finite(*value))
        return MCMC89_NUMERIC;
    return s;
}

mcmc89_status mcmc89_delta(const mcmc89_target *target,
    const void *current, const void *candidate, double *delta)
{
    mcmc89_status s;
    double a, b;
    if (!target || !current || !candidate || !delta)
        return MCMC89_INVALID;
    if (target->delta)
    {
        s = target->delta(current, candidate, target->context, delta);
        if (s == MCMC89_OK && !mcmc89_finite(*delta))
            return MCMC89_NUMERIC;
        return s;
    }
    s = mcmc89_logp(target, current, &a);
    if (s != MCMC89_OK)
        return s == MCMC89_ZERO ? MCMC89_INVALID : s;
    s = mcmc89_logp(target, candidate, &b);
    if (s != MCMC89_OK)
        return s;
    if ((a < 0.0 && b > DBL_MAX + a) ||
        (a > 0.0 && b < -DBL_MAX + a))
        return MCMC89_NUMERIC;
    *delta = b - a;
    return MCMC89_OK;
}

void mcmc89_report_clear(mcmc89_report *report)
{
    if (report)
    {
        report->attempted = 0;
        report->accepted = 0;
        report->completed = 0;
        report->flags = 0;
        report->acceptance = 0.0;
        report->energy_error = 0.0;
    }
}

static unsigned long add_count(unsigned long a, unsigned long b)
{
    return a > ULONG_MAX - b ? ULONG_MAX : a + b;
}

void mcmc89_report_add(mcmc89_report *total, const mcmc89_report *part)
{
    if (!total || !part)
        return;
    total->attempted = add_count(total->attempted, part->attempted);
    total->accepted = add_count(total->accepted, part->accepted);
    total->completed = add_count(total->completed, part->completed);
    total->flags |= part->flags & MCMC89_REPORT_DIVERGENT;
    /* Scalar reports refer to a single leaf, not an aggregate. */
    total->flags &= ~(MCMC89_REPORT_ACCEPTANCE | MCMC89_REPORT_ENERGY);
    total->acceptance = 0.0;
    total->energy_error = 0.0;
}

mcmc89_status mcmc89_step(const mcmc89_binding *binding,
    mcmc89_state *state, mcmc89_rng *rng, mcmc89_report *report)
{
    mcmc89_report scratch;
    mcmc89_status s;
    if (!report)
        report = &scratch;
    mcmc89_report_clear(report);
    if (!binding || !binding->kernel.step || !state || !state->ops ||
        state->active || !rng || !rng->bits)
        return MCMC89_INVALID;
    s = binding->kernel.step(binding->kernel.config, binding->instance,
        state, rng, report);
    if (state->active)
    {
        mcmc89_state_abort(state);
        if (s == MCMC89_OK)
            s = MCMC89_ERROR;
    }
    return s == MCMC89_ZERO ? MCMC89_ERROR : s;
}
