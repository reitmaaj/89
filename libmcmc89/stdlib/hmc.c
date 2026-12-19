#include <mcmc89/stdlib/hmc.h>
#include "mcmc89/stdlib/metropolis.h"
#include "mcmc89/stdlib/vector.h"
#include <float.h>
#include <math.h>
#include <mcmc89/stdlib/rng.h>

mcmc89_status mcmc89_leapfrog(const void *config,
    const mcmc89_gradient_target *target, const mcmc89_metric *metric,
    double eps, double *q, double *p, double *g, double *scratch,
    double *logp)
{
    size_t i, n;
    mcmc89_status s;
    (void)config;
    if (!target || !target->dimension || !metric || !metric->velocity ||
        !q || !p || !g || !scratch || !logp ||
        !mcmc89_finite(eps) || eps == 0.0)
        return MCMC89_INVALID;
    n = target->dimension;
    for (i = 0; i < n; ++i)
    {
        p[i] += (0.5 * eps) * g[i];
        if (!mcmc89_finite(p[i]))
            return MCMC89_NUMERIC;
    }
    s = metric->velocity(metric->config, n, p, scratch);
    if (s != MCMC89_OK)
        return s;
    for (i = 0; i < n; ++i)
    {
        q[i] += eps * scratch[i];
        if (!mcmc89_finite(q[i]))
            return MCMC89_NUMERIC;
    }
    s = mcmc89_gradient(target, q, logp, g);
    if (s != MCMC89_OK)
        return s;
    for (i = 0; i < n; ++i)
    {
        p[i] += (0.5 * eps) * g[i];
        if (!mcmc89_finite(p[i]))
            return MCMC89_NUMERIC;
    }
    return MCMC89_OK;
}

mcmc89_status mcmc89_fixed_trajectory(const void *config,
    mcmc89_rng *rng, unsigned long *steps)
{
    const unsigned long *n = config;
    (void)rng;
    if (!n || !*n || !steps)
        return MCMC89_INVALID;
    *steps = *n;
    return MCMC89_OK;
}

mcmc89_status mcmc89_random_trajectory(const void *config,
    mcmc89_rng *rng, unsigned long *steps)
{
    const mcmc89_random_length *c = config;
    unsigned long u;
    mcmc89_status s;
    if (!c || !steps || !c->minimum || c->maximum < c->minimum ||
        c->maximum - c->minimum >= 0xffffffffUL)
        return MCMC89_INVALID;
    s = mcmc89_bounded(rng, c->maximum - c->minimum + 1UL, &u);
    if (s == MCMC89_OK)
        *steps = c->minimum + u;
    return s;
}

mcmc89_status mcmc89_hmc_step(const void *config, void *instance,
    mcmc89_state *state, mcmc89_rng *rng, mcmc89_report *report)
{
    const mcmc89_hmc_config *c = config;
    mcmc89_hmc_workspace *w = instance;
    void *candidate;
    double *q;
    double initial, final, k0, k1, probability;
    long double error;
    unsigned long steps, i;
    int accepted;
    mcmc89_status s;
    if (!c || !w || !report || !w->momentum || !w->gradient ||
        !w->scratch || w->momentum == w->gradient ||
        w->momentum == w->scratch || w->gradient == w->scratch ||
        !w->dimension || w->dimension != c->target.dimension ||
        !c->metric.momentum || !c->metric.velocity ||
        !c->integrator.step || !c->trajectory.draw || !c->max_steps ||
        !mcmc89_finite(c->step_size) || c->step_size <= 0.0 ||
        !mcmc89_finite(c->divergence_threshold) ||
        c->divergence_threshold <= 0.0)
        return MCMC89_INVALID;
    s = c->trajectory.draw(c->trajectory.config, rng, &steps);
    if (s != MCMC89_OK)
        return s;
    if (!steps || steps > c->max_steps)
        return MCMC89_LIMIT;
    s = mcmc89_state_begin(state, &candidate);
    if (s != MCMC89_OK)
        return s;
    q = candidate;
    report->attempted = 1;
    s = mcmc89_gradient(&c->target, q, &initial, w->gradient);
    if (s != MCMC89_OK)
    {
        if (s == MCMC89_ZERO)
            s = MCMC89_INVALID;
        goto fail;
    }
    s = c->metric.momentum(c->metric.config, w->dimension, rng, w->momentum);
    if (s != MCMC89_OK)
        goto fail;
    s = mcmc89_kinetic(&c->metric, w->dimension, w->momentum,
        w->scratch, &k0);
    if (s != MCMC89_OK)
        goto fail;
    final = initial;
    for (i = 0; i < steps; ++i)
    {
        s = c->integrator.step(c->integrator.config, &c->target,
            &c->metric, c->step_size, q, w->momentum, w->gradient,
            w->scratch, &final);
        if (s == MCMC89_ZERO)
        {
            mcmc89_state_abort(state);
            report->completed = 1;
            report->flags = MCMC89_REPORT_ACCEPTANCE |
                MCMC89_REPORT_DIVERGENT;
            report->acceptance = 0.0;
            return MCMC89_OK;
        }
        if (s != MCMC89_OK)
            goto fail;
    }
    s = mcmc89_kinetic(&c->metric, w->dimension, w->momentum,
        w->scratch, &k1);
    if (s != MCMC89_OK)
        goto fail;
    error = ((long double)initial - final) + ((long double)k1 - k0);
    if (!(error >= -DBL_MAX && error <= DBL_MAX))
    {
        s = MCMC89_NUMERIC;
        goto fail;
    }
    report->energy_error = (double)error;
    report->flags = MCMC89_REPORT_ENERGY;
    if (fabs((double)error) > c->divergence_threshold)
        report->flags |= MCMC89_REPORT_DIVERGENT;
    s = mcmc89_accept(-(double)error, 0.0, rng, &accepted, &probability);
    if (s != MCMC89_OK)
        goto fail;
    if (accepted)
        s = mcmc89_state_commit(state);
    else
        mcmc89_state_abort(state);
    if (s != MCMC89_OK)
        return s;
    report->completed = 1;
    report->accepted = (unsigned long)accepted;
    report->flags |= MCMC89_REPORT_ACCEPTANCE;
    report->acceptance = probability;
    return MCMC89_OK;
fail:
    mcmc89_state_abort(state);
    return s;
}
