#include <mcmc89/stdlib/adapt.h>
#include "mcmc89.h"
#include <limits.h>
#include <math.h>

static int valid_config(const mcmc89_dual_config *c)
{
    return c && mcmc89_finite(c->target) && c->target > 0.0 &&
        c->target < 1.0 && mcmc89_finite(c->gamma) && c->gamma > 0.0 &&
        mcmc89_finite(c->t0) && c->t0 >= 0.0 &&
        mcmc89_finite(c->kappa) && c->kappa > 0.5 && c->kappa <= 1.0;
}

mcmc89_status mcmc89_dual_init(mcmc89_dual *a,
    const mcmc89_dual_config *c, double initial)
{
    if (!a || !valid_config(c) || !mcmc89_finite(initial) || initial <= 0.0)
        return MCMC89_INVALID;
    a->config = *c;
    a->count = 0;
    a->hbar = 0.0;
    a->log_step = log(initial);
    a->log_average = a->log_step;
    a->mu = log(10.0) + a->log_step;
    return MCMC89_OK;
}

mcmc89_status mcmc89_dual_update(mcmc89_dual *a, double acceptance,
    double *step_size)
{
    mcmc89_dual next;
    double t, eta, weight, step;
    if (!a || !step_size || !valid_config(&a->config) ||
        !mcmc89_finite(acceptance) || acceptance < 0.0 || acceptance > 1.0)
        return MCMC89_INVALID;
    if (a->count == ULONG_MAX)
        return MCMC89_LIMIT;
    next = *a;
    ++next.count;
    t = (double)next.count;
    eta = 1.0 / (t + next.config.t0);
    next.hbar = (1.0 - eta) * next.hbar +
        eta * (next.config.target - acceptance);
    next.log_step = next.mu - sqrt(t) * next.hbar / next.config.gamma;
    weight = pow(t, -next.config.kappa);
    next.log_average = weight * next.log_step +
        (1.0 - weight) * next.log_average;
    step = exp(next.log_step);
    if (!mcmc89_finite(next.log_average) || !mcmc89_finite(step) ||
        step <= 0.0)
        return MCMC89_NUMERIC;
    *a = next;
    *step_size = step;
    return MCMC89_OK;
}

mcmc89_status mcmc89_dual_finish(const mcmc89_dual *a, double *step_size)
{
    if (!a || !step_size || !valid_config(&a->config))
        return MCMC89_INVALID;
    *step_size = exp(a->log_average);
    return mcmc89_finite(*step_size) && *step_size > 0.0 ?
        MCMC89_OK : MCMC89_NUMERIC;
}
