#include <mcmc89/stdlib/transform.h>
#include "mcmc89.h"
#include <math.h>

static int valid_result(const mcmc89_transform_result *r)
{
    return mcmc89_finite(r->value) && mcmc89_finite(r->log_jacobian) &&
        mcmc89_finite(r->derivative) && r->derivative != 0.0 &&
        mcmc89_finite(r->log_jacobian_derivative);
}

mcmc89_status mcmc89_transform_forward(const mcmc89_transform *t,
    double z, mcmc89_transform_result *r)
{
    mcmc89_status s;
    if (!t || !t->forward || !r || !mcmc89_finite(z))
        return MCMC89_INVALID;
    s = t->forward(t->config, z, r);
    if (s == MCMC89_OK && !valid_result(r))
        return MCMC89_NUMERIC;
    return s;
}

mcmc89_status mcmc89_transform_inverse(const mcmc89_transform *t,
    double x, double *z)
{
    mcmc89_status s;
    if (!t || !t->inverse || !z || !mcmc89_finite(x))
        return MCMC89_INVALID;
    s = t->inverse(t->config, x, z);
    if (s == MCMC89_OK && !mcmc89_finite(*z))
        return MCMC89_NUMERIC;
    return s;
}

static int affine_valid(const mcmc89_affine *c)
{
    return c && mcmc89_finite(c->shift) &&
        mcmc89_finite(c->scale) && c->scale != 0.0;
}

mcmc89_status mcmc89_affine_forward(const void *config, double z,
    mcmc89_transform_result *r)
{
    const mcmc89_affine *c = config;
    if (!affine_valid(c) || !r || !mcmc89_finite(z))
        return MCMC89_INVALID;
    r->value = c->shift + c->scale * z;
    r->derivative = c->scale;
    r->log_jacobian = log(fabs(c->scale));
    r->log_jacobian_derivative = 0.0;
    return valid_result(r) ? MCMC89_OK : MCMC89_NUMERIC;
}

mcmc89_status mcmc89_affine_inverse(const void *config, double x,
    double *z)
{
    const mcmc89_affine *c = config;
    if (!affine_valid(c) || !z || !mcmc89_finite(x))
        return MCMC89_INVALID;
    *z = (x - c->shift) / c->scale;
    return mcmc89_finite(*z) ? MCMC89_OK : MCMC89_NUMERIC;
}

mcmc89_status mcmc89_positive_forward(const void *config, double z,
    mcmc89_transform_result *r)
{
    (void)config;
    if (!r || !mcmc89_finite(z))
        return MCMC89_INVALID;
    r->value = exp(z);
    r->derivative = r->value;
    r->log_jacobian = z;
    r->log_jacobian_derivative = 1.0;
    return valid_result(r) ? MCMC89_OK : MCMC89_NUMERIC;
}

mcmc89_status mcmc89_positive_inverse(const void *config, double x,
    double *z)
{
    (void)config;
    if (!z || !mcmc89_finite(x) || x <= 0.0)
        return MCMC89_INVALID;
    *z = log(x);
    return MCMC89_OK;
}

static int interval_valid(const mcmc89_interval *c)
{
    return c && mcmc89_finite(c->lower) && mcmc89_finite(c->upper) &&
        c->upper > c->lower && mcmc89_finite(c->upper - c->lower);
}

mcmc89_status mcmc89_interval_forward(const void *config, double z,
    mcmc89_transform_result *r)
{
    const mcmc89_interval *c = config;
    double t, p, width;
    if (!interval_valid(c) || !r || !mcmc89_finite(z))
        return MCMC89_INVALID;
    width = c->upper - c->lower;
    t = exp(-fabs(z));
    p = t / (1.0 + t);
    r->value = z >= 0.0 ? c->upper - width * p : c->lower + width * p;
    r->derivative = width * p / (1.0 + t);
    r->log_jacobian = log(width) - fabs(z) - 2.0 * log(1.0 + t);
    r->log_jacobian_derivative = z >= 0.0 ? 2.0 * p - 1.0 : 1.0 - 2.0 * p;
    if (r->value <= c->lower || r->value >= c->upper)
        return MCMC89_NUMERIC;
    return valid_result(r) ? MCMC89_OK : MCMC89_NUMERIC;
}

mcmc89_status mcmc89_interval_inverse(const void *config, double x,
    double *z)
{
    const mcmc89_interval *c = config;
    if (!interval_valid(c) || !z || !mcmc89_finite(x) ||
        x <= c->lower || x >= c->upper)
        return MCMC89_INVALID;
    *z = log(x - c->lower) - log(c->upper - x);
    return mcmc89_finite(*z) ? MCMC89_OK : MCMC89_NUMERIC;
}
