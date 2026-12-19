#include <mcmc89/stdlib/statistics.h>
#include "mcmc89.h"
#include <limits.h>
#include <math.h>

void mcmc89_moments_init(mcmc89_moments *m)
{
    if (m)
    {
        m->count = 0;
        m->mean = 0.0;
        m->m2 = 0.0;
    }
}

mcmc89_status mcmc89_moments_push(mcmc89_moments *m, double x)
{
    mcmc89_moments next;
    double delta;
    if (!m || !mcmc89_finite(x))
        return MCMC89_INVALID;
    if (m->count == ULONG_MAX)
        return MCMC89_LIMIT;
    next = *m;
    ++next.count;
    delta = x - next.mean;
    next.mean += delta / (double)next.count;
    next.m2 += delta * (x - next.mean);
    if (!mcmc89_finite(next.mean) || !mcmc89_finite(next.m2) || next.m2 < 0.0)
        return MCMC89_NUMERIC;
    *m = next;
    return MCMC89_OK;
}

mcmc89_status mcmc89_moments_variance(const mcmc89_moments *m, double *v)
{
    if (!m || !v || m->count < 2)
        return MCMC89_INVALID;
    *v = m->m2 / (double)(m->count - 1UL);
    return mcmc89_finite(*v) && *v >= 0.0 ? MCMC89_OK : MCMC89_NUMERIC;
}

mcmc89_status mcmc89_cholesky(size_t n, const double *a, double *l)
{
    size_t i, j, k;
    double sum;
    if (!n || !a || !l || a == l || n > (size_t)-1 / sizeof(double) / n)
        return MCMC89_INVALID;
    for (i = 0; i < n; ++i)
        for (j = 0; j < n; ++j)
        {
            if (!mcmc89_finite(a[i*n+j]) || a[i*n+j] != a[j*n+i])
                return MCMC89_INVALID;
            l[i*n+j] = 0.0;
        }
    for (i = 0; i < n; ++i)
        for (j = 0; j <= i; ++j)
        {
            sum = a[i*n+j];
            for (k = 0; k < j; ++k)
                sum -= l[i*n+k] * l[j*n+k];
            if (i == j)
            {
                if (!mcmc89_finite(sum) || sum <= 0.0)
                    return MCMC89_NUMERIC;
                l[i*n+j] = sqrt(sum);
            }
            else
                l[i*n+j] = sum / l[j*n+j];
            if (!mcmc89_finite(l[i*n+j]))
                return MCMC89_NUMERIC;
        }
    return MCMC89_OK;
}
