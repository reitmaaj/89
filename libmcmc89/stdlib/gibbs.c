#include <mcmc89/stdlib/gibbs.h>
#include "mcmc89.h"
#include <float.h>
#include <math.h>
#include <mcmc89/stdlib/rng.h>

static double relative_weight(double lp, double best)
{
    if (best > 0.0 && lp < -DBL_MAX + best)
        return 0.0;
    return exp(lp - best);
}

mcmc89_status mcmc89_gibbs_step(const void *config, void *instance,
    mcmc89_state *state, mcmc89_rng *rng, mcmc89_report *report)
{
    const mcmc89_gibbs_config *c = config;
    const void *current;
    void *candidate;
    mcmc89_status s;
    if (!c || !c->draw || !report)
        return MCMC89_INVALID;
    current = mcmc89_state_view(state);
    s = mcmc89_state_begin(state, &candidate);
    if (s != MCMC89_OK)
        return s;
    report->attempted = 1;
    s = c->draw(c->config, instance, current, candidate, rng);
    if (s != MCMC89_OK)
    {
        mcmc89_state_abort(state);
        return s == MCMC89_ZERO ? MCMC89_INVALID : s;
    }
    s = mcmc89_state_commit(state);
    if (s == MCMC89_OK)
    {
        report->accepted = 1;
        report->completed = 1;
        report->acceptance = 1.0;
        report->flags = MCMC89_REPORT_ACCEPTANCE;
    }
    return s;
}

mcmc89_status mcmc89_categorical_step(const void *config, void *instance,
    mcmc89_state *state, mcmc89_rng *rng, mcmc89_report *report)
{
    const mcmc89_categorical_config *c = config;
    const void *current;
    void *candidate;
    size_t i, selected = 0;
    double lp = 0.0, best = 0.0, sum = 0.0, w, u;
    int found = 0;
    mcmc89_status s;
    (void)instance;
    if (!c || !c->choice || !c->count || !report)
        return MCMC89_INVALID;
    current = mcmc89_state_view(state);
    report->attempted = 1;
    for (i = 0; i < c->count; ++i)
    {
        s = mcmc89_state_begin(state, &candidate);
        if (s != MCMC89_OK)
            return s;
        s = c->choice(c->config, current, candidate, i);
        if (s == MCMC89_OK)
            s = mcmc89_logp(&c->target, candidate, &lp);
        mcmc89_state_abort(state);
        if (s == MCMC89_ZERO)
            continue;
        if (s != MCMC89_OK)
            return s;
        if (!found)
        {
            best = lp;
            sum = 1.0;
            selected = i;
            found = 1;
            continue;
        }
        /* Streaming categorical selection in a moving log scale. */
        if (lp > best)
        {
            sum *= relative_weight(best, lp);
            best = lp;
        }
        w = relative_weight(lp, best);
        sum += w;
        if (!mcmc89_finite(sum))
            return MCMC89_NUMERIC;
        s = mcmc89_uniform(rng, &u);
        if (s != MCMC89_OK)
            return s;
        if (u < w / sum)
            selected = i;
    }
    if (!found)
        return MCMC89_INVALID;
    s = mcmc89_state_begin(state, &candidate);
    if (s != MCMC89_OK)
        return s;
    s = c->choice(c->config, current, candidate, selected);
    if (s != MCMC89_OK)
    {
        mcmc89_state_abort(state);
        return s == MCMC89_ZERO ? MCMC89_ERROR : s;
    }
    s = mcmc89_state_commit(state);
    if (s == MCMC89_OK)
    {
        report->accepted = 1;
        report->completed = 1;
        report->flags = MCMC89_REPORT_ACCEPTANCE;
        report->acceptance = 1.0;
    }
    return s;
}
