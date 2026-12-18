#include <mcmc89/stdlib/vector.h>
#include <mcmc89/stdlib/rng.h>
#include <float.h>
#include <math.h>

mcmc89_status mcmc89_gradient(const mcmc89_gradient_target *target,
    const double *position, double *logp, double *gradient)
{
    size_t i;
    mcmc89_status s;
    if (!target || !target->dimension || !target->evaluate ||
        !position || !logp || !gradient)
        return MCMC89_INVALID;
    for (i = 0; i < target->dimension; ++i)
        if (!mcmc89_finite(position[i]))
            return MCMC89_NUMERIC;
    s = target->evaluate(position, target->dimension, target->context,
        logp, gradient);
    if (s != MCMC89_OK)
        return s;
    if (!mcmc89_finite(*logp))
        return MCMC89_NUMERIC;
    for (i = 0; i < target->dimension; ++i)
        if (!mcmc89_finite(gradient[i]))
            return MCMC89_NUMERIC;
    return MCMC89_OK;
}

mcmc89_status mcmc89_gaussian_propose(const void *config, void *instance,
    const void *current, void *candidate, mcmc89_rng *rng, double *ratio)
{
    const mcmc89_gaussian_config *c = config;
    const double *x = current;
    double *y = candidate;
    double z, scale;
    size_t i;
    mcmc89_status s;
    (void)instance;
    if (!c || !c->dimension || !x || !y || !ratio ||
        !mcmc89_finite(c->scale) || c->scale <= 0.0)
        return MCMC89_INVALID;
    for (i = 0; i < c->dimension; ++i)
    {
        scale = c->coordinate_scale ? c->coordinate_scale[i] : 1.0;
        if (!mcmc89_finite(scale) || scale <= 0.0)
            return MCMC89_INVALID;
        scale *= c->scale;
        if (!mcmc89_finite(scale) || scale == 0.0)
            return MCMC89_NUMERIC;
        s = mcmc89_normal(rng, &z);
        if (s != MCMC89_OK)
            return s;
        y[i] = x[i] + scale * z;
        if (!mcmc89_finite(y[i]))
            return MCMC89_NUMERIC;
    }
    *ratio = 0.0;
    return MCMC89_OK;
}

mcmc89_status mcmc89_mala_propose(const void *config, void *instance,
    const void *current, void *candidate, mcmc89_rng *rng, double *ratio)
{
    const mcmc89_mala_config *c = config;
    mcmc89_mala_workspace *w = instance;
    const double *x = current;
    double *y = candidate;
    double eps, drift, lp, z;
    long double forward, reverse, sum = 0.0L;
    size_t i;
    mcmc89_status s;
    if (!c || !w || !x || !y || !ratio || !w->current_gradient ||
        !w->candidate_gradient || w->current_gradient == w->candidate_gradient ||
        w->dimension != c->target.dimension ||
        !mcmc89_finite(c->step_size) || c->step_size <= 0.0)
        return MCMC89_INVALID;
    eps = c->step_size;
    drift = 0.5 * eps;
    s = mcmc89_gradient(&c->target, x, &lp, w->current_gradient);
    if (s != MCMC89_OK)
        return s == MCMC89_ZERO ? MCMC89_INVALID : s;
    for (i = 0; i < w->dimension; ++i)
    {
        s = mcmc89_normal(rng, &z);
        if (s != MCMC89_OK)
            return s;
        y[i] = x[i] + eps * (z + drift * w->current_gradient[i]);
        if (!mcmc89_finite(y[i]))
            return MCMC89_NUMERIC;
    }
    s = mcmc89_gradient(&c->target, y, &lp, w->candidate_gradient);
    if (s != MCMC89_OK)
        return s;
    for (i = 0; i < w->dimension; ++i)
    {
        forward = ((long double)y[i] - x[i]) / eps -
            (long double)drift * w->current_gradient[i];
        reverse = ((long double)x[i] - y[i]) / eps -
            (long double)drift * w->candidate_gradient[i];
        sum += 0.5L * (forward * forward - reverse * reverse);
    }
    if (!(sum >= -DBL_MAX && sum <= DBL_MAX))
        return MCMC89_NUMERIC;
    *ratio = (double)sum;
    return MCMC89_OK;
}
