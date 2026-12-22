#include <mcmc89/stdlib/metropolis.h>
#include "mcmc89.h"
#include <float.h>
#include <math.h>
#include <mcmc89/stdlib/rng.h>

mcmc89_status mcmc89_accept(double delta, double correction,
    mcmc89_rng *rng, int *accepted, double *probability)
{
    double ratio, u;
    mcmc89_status s;
    if (!accepted || !probability || !rng ||
        !mcmc89_finite(delta) || !mcmc89_finite(correction))
        return MCMC89_INVALID;
    if (delta >= -correction)
    {
        *accepted = 1;
        *probability = 1.0;
        return MCMC89_OK;
    }
    if (correction < 0.0 && delta < -DBL_MAX - correction)
    {
        *accepted = 0;
        *probability = 0.0;
        return MCMC89_OK;
    }
    ratio = delta + correction;
    s = mcmc89_uniform(rng, &u);
    if (s != MCMC89_OK)
        return s;
    *accepted = log(u) < ratio;
    *probability = exp(ratio);
    return MCMC89_OK;
}

mcmc89_status mcmc89_mh_step(const void *config, void *instance,
    mcmc89_state *state, mcmc89_rng *rng, mcmc89_report *report)
{
    const mcmc89_mh_config *c = config;
    const void *current;
    void *candidate;
    double correction, delta = 0.0, probability;
    int accepted;
    mcmc89_status s;
    if (!c || !c->proposal.propose || !report)
        return MCMC89_INVALID;
    current = mcmc89_state_view(state);
    s = mcmc89_state_begin(state, &candidate);
    if (s != MCMC89_OK)
        return s;
    report->attempted = 1;
    s = c->proposal.propose(c->proposal.config, instance, current,
        candidate, rng, &correction);
    if (s == MCMC89_OK)
    {
        if (!mcmc89_finite(correction))
            s = MCMC89_NUMERIC;
        else
            s = mcmc89_delta(&c->target, current, candidate, &delta);
    }
    accepted = 0;
    probability = 0.0;
    if (s == MCMC89_ZERO)
        s = MCMC89_OK;
    else if (s == MCMC89_OK)
        s = mcmc89_accept(delta, correction, rng, &accepted, &probability);
    if (s == MCMC89_OK && accepted)
        s = mcmc89_state_commit(state);
    else
        mcmc89_state_abort(state);
    if (s != MCMC89_OK)
        return s;
    report->completed = 1;
    report->accepted = (unsigned long)accepted;
    report->flags = MCMC89_REPORT_ACCEPTANCE;
    report->acceptance = probability;
    return MCMC89_OK;
}
