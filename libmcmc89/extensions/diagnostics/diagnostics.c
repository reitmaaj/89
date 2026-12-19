#include <mcmc89/extensions/diagnostics.h>
#include "mcmc89.h"
#include <float.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

static int shape(size_t m, size_t n)
{
    return m >= 2 && n >= 2 && n <= (size_t)-1 / sizeof(double) / m;
}

static mcmc89_status moments(const double *x, size_t n,
    double *mean, double *variance)
{
    size_t i;
    double delta, m2 = 0.0;
    *mean = 0.0;
    for (i = 0; i < n; ++i)
    {
        if (!mcmc89_finite(x[i]))
            return MCMC89_NUMERIC;
        delta = x[i] - *mean;
        *mean += delta / (double)(i + 1);
        m2 += delta * (x[i] - *mean);
    }
    *variance = m2 / (double)(n - 1);
    return mcmc89_finite(*mean) && mcmc89_finite(*variance) &&
        *variance >= 0.0 ? MCMC89_OK : MCMC89_NUMERIC;
}

static mcmc89_status variance_parts(const double *x, size_t m, size_t n,
    double *within, double *pooled)
{
    size_t i;
    double mean, var, delta, between = 0.0, grand = 0.0;
    mcmc89_status s;
    *within = 0.0;
    for (i = 0; i < m; ++i)
    {
        s = moments(x + i*n, n, &mean, &var);
        if (s != MCMC89_OK)
            return s;
        *within += var / (double)m;
        delta = mean - grand;
        grand += delta / (double)(i + 1);
        between += delta * (mean - grand);
    }
    *pooled = ((double)(n - 1) / (double)n) * *within +
        between / (double)(m - 1);
    if (!mcmc89_finite(*within) || !mcmc89_finite(*pooled))
        return MCMC89_NUMERIC;
    return *pooled > 0.0 ? MCMC89_OK : MCMC89_ZERO;
}

mcmc89_status mcmc89_rhat(const double *x, size_t m, size_t n,
    double *value)
{
    double w, v;
    mcmc89_status s;
    if (!x || !value || !shape(m, n))
        return MCMC89_INVALID;
    s = variance_parts(x, m, n, &w, &v);
    if (s != MCMC89_OK)
        return s;
    if (w == 0.0)
        return MCMC89_ZERO;
    *value = sqrt(v / w);
    return mcmc89_finite(*value) ? MCMC89_OK : MCMC89_NUMERIC;
}

static void fft(double *re, double *im, size_t n, int inverse)
{
    size_t i, j, bit, len, k, half, base;
    double theta, wr, wi, cr, ci, t, u, v;
    const double pi = 3.1415926535897932384626433832795;
    j = 0;
    for (i = 1; i < n; ++i)
    {
        bit = n >> 1;
        while (j & bit)
        {
            j ^= bit;
            bit >>= 1;
        }
        j ^= bit;
        if (i < j)
        {
            t = re[i]; re[i] = re[j]; re[j] = t;
            t = im[i]; im[i] = im[j]; im[j] = t;
        }
    }
    for (len = 2; len <= n; len <<= 1)
    {
        half = len >> 1;
        theta = (inverse ? 2.0 : -2.0) * pi / (double)len;
        cr = cos(theta);
        ci = sin(theta);
        for (base = 0; base < n; base += len)
        {
            wr = 1.0;
            wi = 0.0;
            for (k = 0; k < half; ++k)
            {
                i = base + k;
                j = i + half;
                u = re[j] * wr - im[j] * wi;
                v = re[j] * wi + im[j] * wr;
                re[j] = re[i] - u; im[j] = im[i] - v;
                re[i] += u; im[i] += v;
                t = wr * cr - wi * ci;
                wi = wi * cr + wr * ci;
                wr = t;
            }
        }
        if (len == n)
            break;
    }
    if (inverse)
        for (i = 0; i < n; ++i)
        {
            re[i] /= (double)n;
            im[i] /= (double)n;
        }
}

static size_t padded(size_t n)
{
    size_t p = 1, limit = (size_t)-1 / sizeof(double) / 2;
    if (n > limit / 2)
        return 0;
    while (p < 2*n)
    {
        if (p > limit / 2)
            return 0;
        p *= 2;
    }
    return p;
}

static mcmc89_status acov(const double *x, size_t n, size_t p,
    double *re, double *im)
{
    size_t i;
    double mean, variance;
    mcmc89_status s;
    if (n < 2 || p < n)
        return MCMC89_INVALID;
    s = moments(x, n, &mean, &variance);
    if (s != MCMC89_OK)
        return s;
    for (i = 0; i < p; ++i)
    {
        re[i] = i < n ? x[i] - mean : 0.0;
        im[i] = 0.0;
    }
    fft(re, im, p, 0);
    for (i = 0; i < p; ++i)
    {
        re[i] = re[i]*re[i] + im[i]*im[i];
        im[i] = 0.0;
        if (!mcmc89_finite(re[i]))
            return MCMC89_NUMERIC;
    }
    fft(re, im, p, 1);
    for (i = 0; i < n; ++i)
    {
        re[i] /= (double)n;
        if (!mcmc89_finite(re[i]))
            return MCMC89_NUMERIC;
    }
    return MCMC89_OK;
}

mcmc89_status mcmc89_autocovariance(const double *x, size_t n,
    double *out)
{
    size_t p;
    double *work;
    mcmc89_status s;
    if (!x || !out || n < 2 || !(p = padded(n)))
        return MCMC89_INVALID;
    work = malloc(2*p*sizeof(double));
    if (!work)
        return MCMC89_NOMEM;
    s = acov(x, n, p, work, work + p);
    if (s == MCMC89_OK)
        memcpy(out, work, n*sizeof(double));
    free(work);
    return s;
}

mcmc89_status mcmc89_ess(const double *x, size_t m, size_t n,
    double *value)
{
    size_t i, j, p;
    double w, v, pair, previous, tau, sum = 0.0, total, min_tau;
    double *work, *rho;
    mcmc89_status s;
    if (!x || !value || !shape(m, n) || !(p = padded(n)))
        return MCMC89_INVALID;
    s = variance_parts(x, m, n, &w, &v);
    if (s != MCMC89_OK)
        return s;
    rho = calloc(n, sizeof(double));
    work = malloc(2*p*sizeof(double));
    if (!rho || !work)
    {
        free(rho);
        free(work);
        return MCMC89_NOMEM;
    }
    for (i = 0; i < m; ++i)
    {
        s = acov(x + i*n, n, p, work, work + p);
        if (s != MCMC89_OK)
            goto done;
        for (j = 0; j < n; ++j)
            rho[j] += work[j] / (double)m;
    }
    rho[0] = 1.0;
    for (j = 1; j < n; ++j)
    {
        rho[j] = 1.0 - (w - rho[j]) / v;
        if (!mcmc89_finite(rho[j]))
        {
            s = MCMC89_NUMERIC;
            goto done;
        }
    }
    previous = DBL_MAX;
    for (j = 0; j + 1 < n; j += 2)
    {
        pair = rho[j] + rho[j+1];
        if (pair <= 0.0)
            break;
        if (pair > previous)
            pair = previous;
        sum += pair;
        previous = pair;
    }
    total = (double)m * (double)n;
    tau = -1.0 + 2.0 * sum;
    min_tau = 1.0 / (log(total) / log(10.0));
    if (tau < min_tau)
        tau = min_tau;
    *value = total / tau;
    s = mcmc89_finite(*value) && *value > 0.0 ? MCMC89_OK : MCMC89_NUMERIC;
done:
    free(rho);
    free(work);
    return s;
}

typedef struct
{
    double value;
    size_t index;
} ranked;

static int compare(const void *a, const void *b)
{
    const ranked *x = a, *y = b;
    return (x->value > y->value) - (x->value < y->value);
}

/* Acklam rational approximation to the standard-normal quantile. */
static double normal_quantile(double p)
{
    static const double a[] = {-3.969683028665376e+01, 2.209460984245205e+02,
        -2.759285104469687e+02, 1.383577518672690e+02, -3.066479806614716e+01,
        2.506628277459239e+00};
    static const double b[] = {-5.447609879822406e+01, 1.615858368580409e+02,
        -1.556989798598866e+02, 6.680131188771972e+01, -1.328068155288572e+01};
    static const double c[] = {-7.784894002430293e-03, -3.223964580411365e-01,
        -2.400758277161838e+00, -2.549732539343734e+00, 4.374664141464968e+00,
        2.938163982698783e+00};
    static const double d[] = {7.784695709041462e-03, 3.224671290700398e-01,
        2.445134137142996e+00, 3.754408661907416e+00};
    double q, r, value;
    if (p < 0.02425 || p > 0.97575)
    {
        q = sqrt(-2.0 * log(p < 0.5 ? p : 1.0 - p));
        value = (((((c[0]*q+c[1])*q+c[2])*q+c[3])*q+c[4])*q+c[5]) /
            ((((d[0]*q+d[1])*q+d[2])*q+d[3])*q+1.0);
        return p < 0.5 ? value : -value;
    }
    q = p - 0.5;
    r = q*q;
    return (((((a[0]*r+a[1])*r+a[2])*r+a[3])*r+a[4])*r+a[5])*q /
        (((((b[0]*r+b[1])*r+b[2])*r+b[3])*r+b[4])*r+1.0);
}

static void rank_normalize(ranked *items, size_t n, double *z)
{
    size_t i = 0, j, k;
    double rank, p, value;
    qsort(items, n, sizeof(*items), compare);
    while (i < n)
    {
        j = i + 1;
        while (j < n && items[i].value == items[j].value)
            ++j;
        rank = 0.5*((double)i + 1.0 + (double)j);
        p = (rank - 0.375) / ((double)n + 0.25);
        value = normal_quantile(p);
        for (k = i; k < j; ++k)
            z[items[k].index] = value;
        i = j;
    }
}

mcmc89_status mcmc89_rank_diagnostics(const double *x, size_t m, size_t n,
    mcmc89_diagnostics *out)
{
    size_t half, total, i, j, k, low_index, high_index;
    double *raw, *z;
    ranked *items;
    double med, low, high, r1 = 0.0, r2 = 0.0, e1 = 0.0, e2 = 0.0;
    mcmc89_status s, t;
    if (!x || !out || m < 2 || n < 4 || !shape(m, n))
        return MCMC89_INVALID;
    half = n/2;
    total = 2*m*half;
    if (total > (size_t)-1 / sizeof(ranked) ||
        total > (size_t)-1 / sizeof(double) / 2)
        return MCMC89_LIMIT;
    raw = malloc(2*total*sizeof(double));
    items = malloc(total*sizeof(*items));
    if (!raw || !items)
    {
        free(raw);
        free(items);
        return MCMC89_NOMEM;
    }
    z = raw + total;
    out->flags = 0;
    out->rhat = out->bulk_ess = out->tail_ess = 0.0;
    k = 0;
    for (i = 0; i < m; ++i)
        for (j = 0; j < 2*half; ++j)
        {
            raw[k] = x[i*n + (j < half ? j : n - 2*half + j)];
            if (!mcmc89_finite(raw[k]))
            {
                s = MCMC89_NUMERIC;
                goto done;
            }
            items[k].value = raw[k];
            items[k].index = k;
            ++k;
        }
    rank_normalize(items, total, z);
    med = 0.5*items[(total-1)/2].value + 0.5*items[total/2].value;
    low_index = (size_t)(0.05*(double)(total - 1));
    high_index = (size_t)(0.95*(double)(total - 1));
    low = items[low_index].value;
    high = items[high_index].value;
    s = mcmc89_rhat(z, 2*m, half, &r1);
    if (s != MCMC89_OK && s != MCMC89_ZERO)
        goto done;
    t = mcmc89_ess(z, 2*m, half, &e1);
    if (t == MCMC89_OK)
    {
        out->bulk_ess = e1;
        out->flags |= MCMC89_DIAG_BULK;
    }
    else if (t != MCMC89_ZERO)
    {
        s = t;
        goto done;
    }
    for (i = 0; i < total; ++i)
    {
        items[i].value = fabs(raw[i] - med);
        items[i].index = i;
        if (!mcmc89_finite(items[i].value))
        {
            s = MCMC89_NUMERIC;
            goto done;
        }
    }
    rank_normalize(items, total, z);
    t = mcmc89_rhat(z, 2*m, half, &r2);
    if (t != MCMC89_OK && t != MCMC89_ZERO)
    {
        s = t;
        goto done;
    }
    if (s == MCMC89_OK && t == MCMC89_OK)
    {
        out->rhat = r1 > r2 ? r1 : r2;
        out->flags |= MCMC89_DIAG_RHAT;
    }
    for (i = 0; i < total; ++i)
        z[i] = raw[i] <= low ? 1.0 : 0.0;
    s = mcmc89_ess(z, 2*m, half, &e1);
    if (s != MCMC89_OK && s != MCMC89_ZERO)
        goto done;
    for (i = 0; i < total; ++i)
        z[i] = raw[i] <= high ? 1.0 : 0.0;
    t = mcmc89_ess(z, 2*m, half, &e2);
    if (t != MCMC89_OK && t != MCMC89_ZERO)
    {
        s = t;
        goto done;
    }
    if (s == MCMC89_OK && t == MCMC89_OK)
    {
        out->tail_ess = e1 < e2 ? e1 : e2;
        out->flags |= MCMC89_DIAG_TAIL;
    }
    s = MCMC89_OK;
done:
    free(items);
    free(raw);
    return s;
}
