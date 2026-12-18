#ifndef MCMC89_STDLIB_METROPOLIS_H
#define MCMC89_STDLIB_METROPOLIS_H
#include <mcmc89.h>

typedef mcmc89_status (*mcmc89_propose_fn)(const void *config,
    void *instance, const void *current, void *candidate,
    mcmc89_rng *rng, double *log_reverse_over_forward);

typedef struct
{
    mcmc89_propose_fn propose;
    const void *config;
} mcmc89_proposal;

typedef struct
{
    mcmc89_target target;
    mcmc89_proposal proposal;
} mcmc89_mh_config;

/* ZERO from a proposal denotes a zero reverse probability (reject). */
mcmc89_status mcmc89_accept(double delta, double correction,
    mcmc89_rng *rng, int *accepted, double *probability);
mcmc89_status mcmc89_mh_step(const void *config, void *instance,
    mcmc89_state *state, mcmc89_rng *rng, mcmc89_report *report);
#endif
