#include "mcmc89.h"
#include <float.h>
#include <math.h>
#include <mcmc89/stdlib/hmc.h>
#include <mcmc89/stdlib/rng.h>
#include <stddef.h>

mcmc89_status mcmc89_unit_momentum(const void *config, size_t n,
    mcmc89_rng *rng, double *p)
{
    size_t i;
    mcmc89_status s;
    (void)config;
    if (!n || !p)
        return MCMC89_INVALID;
    for (i = 0; i < n; ++i)
    {
        s = mcmc89_normal(rng, &p[i]);
        if (s != MCMC89_OK)
            return s;
    }
    return MCMC89_OK;
}

mcmc89_status mcmc89_unit_velocity(const void *config, size_t n,
    const double *p, double *v)
{
    size_t i;
    (void)config;
    if (!n || !p || !v)
        return MCMC89_INVALID;
    for (i = 0; i < n; ++i)
    {
        if (!mcmc89_finite(p[i]))
            return MCMC89_NUMERIC;
        v[i] = p[i];
    }
    return MCMC89_OK;
}

static int diagonal_valid(const mcmc89_diagonal_metric *c, size_t n)
{
    size_t i;
    if (!c || !c->mass || !n || c->dimension != n)
        return 0;
    for (i = 0; i < n; ++i)
        if (!mcmc89_finite(c->mass[i]) || c->mass[i] <= 0.0)
            return 0;
    return 1;
}

mcmc89_status mcmc89_diagonal_momentum(const void *config, size_t n,
    mcmc89_rng *rng, double *p)
{
    const mcmc89_diagonal_metric *c = config;
    size_t i;
    mcmc89_status s;
    if (!diagonal_valid(c, n) || !p)
        return MCMC89_INVALID;
    s = mcmc89_unit_momentum(NULL, n, rng, p);
    if (s != MCMC89_OK)
        return s;
    for (i = 0; i < n; ++i)
    {
        p[i] *= sqrt(c->mass[i]);
        if (!mcmc89_finite(p[i]))
            return MCMC89_NUMERIC;
    }
    return MCMC89_OK;
}

mcmc89_status mcmc89_diagonal_velocity(const void *config, size_t n,
    const double *p, double *v)
{
    const mcmc89_diagonal_metric *c = config;
    size_t i;
    if (!diagonal_valid(c, n) || !p || !v)
        return MCMC89_INVALID;
    for (i = 0; i < n; ++i)
    {
        v[i] = p[i] / c->mass[i];
        if (!mcmc89_finite(v[i]))
            return MCMC89_NUMERIC;
    }
    return MCMC89_OK;
}

static int dense_valid(const mcmc89_dense_metric *c, size_t n)
{
    size_t i;
    if (!c || !c->lower || !n || c->dimension != n ||
        n > (size_t)-1 / sizeof(double) / n)
        return 0;
    for (i = 0; i < n; ++i)
        if (!mcmc89_finite(c->lower[i * n + i]) ||
            c->lower[i * n + i] <= 0.0)
            return 0;
    return 1;
}

mcmc89_status mcmc89_dense_momentum(const void *config, size_t n,
    mcmc89_rng *rng, double *p)
{
    const mcmc89_dense_metric *c = config;
    size_t i, j;
    double sum;
    mcmc89_status s;
    if (!dense_valid(c, n) || !p)
        return MCMC89_INVALID;
    s = mcmc89_unit_momentum(NULL, n, rng, p);
    if (s != MCMC89_OK)
        return s;
    for (i = n; i-- > 0;)
    {
        sum = 0.0;
        for (j = 0; j <= i; ++j)
            sum += c->lower[i * n + j] * p[j];
        if (!mcmc89_finite(sum))
            return MCMC89_NUMERIC;
        p[i] = sum;
    }
    return MCMC89_OK;
}

mcmc89_status mcmc89_dense_velocity(const void *config, size_t n,
    const double *p, double *v)
{
    const mcmc89_dense_metric *c = config;
    size_t i, j;
    double sum;
    if (!dense_valid(c, n) || !p || !v || p == v)
        return MCMC89_INVALID;
    for (i = 0; i < n; ++i)
    {
        sum = p[i];
        for (j = 0; j < i; ++j)
            sum -= c->lower[i * n + j] * v[j];
        v[i] = sum / c->lower[i * n + i];
        if (!mcmc89_finite(v[i]))
            return MCMC89_NUMERIC;
    }
    for (i = n; i-- > 0;)
    {
        sum = v[i];
        for (j = i + 1; j < n; ++j)
            sum -= c->lower[j * n + i] * v[j];
        v[i] = sum / c->lower[i * n + i];
        if (!mcmc89_finite(v[i]))
            return MCMC89_NUMERIC;
    }
    return MCMC89_OK;
}

mcmc89_status mcmc89_kinetic(const mcmc89_metric *metric, size_t n,
    const double *p, double *scratch, double *energy)
{
    long double sum = 0.0L;
    size_t i;
    mcmc89_status s;
    if (!metric || !metric->velocity || !n || !p || !scratch ||
        p == scratch || !energy)
        return MCMC89_INVALID;
    s = metric->velocity(metric->config, n, p, scratch);
    if (s != MCMC89_OK)
        return s;
    for (i = 0; i < n; ++i)
        sum += 0.5L * p[i] * scratch[i];
    if (!(sum >= 0.0L && sum <= DBL_MAX))
        return MCMC89_NUMERIC;
    *energy = (double)sum;
    return MCMC89_OK;
}
