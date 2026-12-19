#include <mcmc89/stdlib/slice.h>
#include "mcmc89.h"
#include <float.h>
#include <math.h>
#include <mcmc89/stdlib/rng.h>

mcmc89_status mcmc89_coordinate_direction(const void *config,
    size_t n, mcmc89_rng *rng, double *direction)
{
    size_t i;
    unsigned long selected;
    mcmc89_status s;
    (void)config;
    if (!n || n > 0xffffffffUL || !direction)
        return MCMC89_INVALID;
    s = mcmc89_bounded(rng, (unsigned long)n, &selected);
    if (s != MCMC89_OK)
        return s;
    for (i = 0; i < n; ++i)
        direction[i] = i == selected ? 1.0 : 0.0;
    return MCMC89_OK;
}

mcmc89_status mcmc89_random_direction(const void *config,
    size_t n, mcmc89_rng *rng, double *direction)
{
    size_t i;
    double norm = 0.0;
    mcmc89_status s;
    (void)config;
    if (!n || !direction)
        return MCMC89_INVALID;
    for (i = 0; i < n; ++i)
    {
        s = mcmc89_normal(rng, &direction[i]);
        if (s != MCMC89_OK)
            return s;
        norm += direction[i] * direction[i];
    }
    if (!mcmc89_finite(norm) || norm <= 0.0)
        return MCMC89_NUMERIC;
    norm = sqrt(norm);
    for (i = 0; i < n; ++i)
        direction[i] /= norm;
    return MCMC89_OK;
}

static mcmc89_status probe(const mcmc89_slice_config *c,
    const double *x, double *y, const double *direction, double offset,
    double base, double height, int *inside)
{
    size_t i;
    double lp, delta = 0.0;
    mcmc89_status s;
    if (!mcmc89_finite(offset))
        return MCMC89_NUMERIC;
    for (i = 0; i < c->dimension; ++i)
    {
        y[i] = x[i] + offset * direction[i];
        if (!mcmc89_finite(y[i]))
            return MCMC89_NUMERIC;
    }
    if (c->target.delta)
        s = mcmc89_delta(&c->target, x, y, &delta);
    else
    {
        s = mcmc89_logp(&c->target, y, &lp);
        if (s == MCMC89_OK)
        {
            if (lp >= base)
                delta = 0.0;
            else if (base > 0.0 && lp < -DBL_MAX + base)
                delta = -DBL_MAX;
            else
                delta = lp - base;
        }
    }
    if (s == MCMC89_ZERO)
    {
        *inside = 0;
        return MCMC89_OK;
    }
    if (s != MCMC89_OK)
        return s;
    *inside = delta > height;
    return MCMC89_OK;
}

mcmc89_status mcmc89_slice_step(const void *config, void *instance,
    mcmc89_state *state, mcmc89_rng *rng, mcmc89_report *report)
{
    const mcmc89_slice_config *c = config;
    mcmc89_slice_workspace *w = instance;
    const double *x;
    double *y;
    void *candidate;
    double base = 0.0, height, u, left, right, t;
    unsigned long j, k, i;
    size_t d;
    int inside, nonzero = 0;
    mcmc89_status s;
    if (!c || !w || !w->direction || !c->direction.draw ||
        !c->dimension || w->dimension != c->dimension ||
        !mcmc89_finite(c->width) || c->width <= 0.0 ||
        !c->stepping_out || c->stepping_out > 0xffffffffUL ||
        !c->shrink_limit || !report)
        return MCMC89_INVALID;
    x = mcmc89_state_view(state);
    if (!c->target.delta)
    {
        s = mcmc89_logp(&c->target, x, &base);
        if (s != MCMC89_OK)
            return s == MCMC89_ZERO ? MCMC89_INVALID : s;
    }
    s = c->direction.draw(c->direction.config, c->dimension, rng,
        w->direction);
    if (s != MCMC89_OK)
        return s;
    for (d = 0; d < c->dimension; ++d)
    {
        if (!mcmc89_finite(w->direction[d]))
            return MCMC89_NUMERIC;
        nonzero |= w->direction[d] != 0.0;
    }
    if (!nonzero)
        return MCMC89_INVALID;
    s = mcmc89_uniform(rng, &u);
    if (s != MCMC89_OK)
        return s;
    height = log(u);
    s = mcmc89_uniform(rng, &u);
    if (s != MCMC89_OK)
        return s;
    left = -c->width * u;
    right = left + c->width;
    s = mcmc89_bounded(rng, c->stepping_out, &j);
    if (s != MCMC89_OK)
        return s;
    k = c->stepping_out - 1UL - j;
    s = mcmc89_state_begin(state, &candidate);
    if (s != MCMC89_OK)
        return s;
    y = candidate;
    report->attempted = 1;
    while (j > 0)
    {
        s = probe(c, x, y, w->direction, left, base, height, &inside);
        if (s != MCMC89_OK)
            goto fail;
        if (!inside)
            break;
        t = left - c->width;
        if (!mcmc89_finite(t) || t == left)
        {
            s = MCMC89_NUMERIC;
            goto fail;
        }
        left = t;
        --j;
    }
    while (k > 0)
    {
        s = probe(c, x, y, w->direction, right, base, height, &inside);
        if (s != MCMC89_OK)
            goto fail;
        if (!inside)
            break;
        t = right + c->width;
        if (!mcmc89_finite(t) || t == right)
        {
            s = MCMC89_NUMERIC;
            goto fail;
        }
        right = t;
        --k;
    }
    for (i = 0; i < c->shrink_limit; ++i)
    {
        s = mcmc89_uniform(rng, &u);
        if (s != MCMC89_OK)
            goto fail;
        t = (1.0 - u) * left + u * right;
        s = probe(c, x, y, w->direction, t, base, height, &inside);
        if (s != MCMC89_OK)
            goto fail;
        if (inside)
        {
            s = mcmc89_state_commit(state);
            if (s == MCMC89_OK)
            {
                report->accepted = 1;
                report->completed = 1;
            }
            return s;
        }
        if (t < 0.0 && t > left)
            left = t;
        else if (t > 0.0 && t < right)
            right = t;
        else
        {
            s = MCMC89_NUMERIC;
            goto fail;
        }
    }
    s = MCMC89_LIMIT;
fail:
    mcmc89_state_abort(state);
    return s;
}
