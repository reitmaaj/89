#ifndef MCMC89_STDLIB_GIBBS_H
#define MCMC89_STDLIB_GIBBS_H
#include <mcmc89.h>

typedef mcmc89_status (*mcmc89_conditional_fn)(const void *config,
    void *instance, const void *current, void *candidate,
    mcmc89_rng *rng);

typedef struct
{
    mcmc89_conditional_fn draw;
    const void *config;
} mcmc89_gibbs_config;

mcmc89_status mcmc89_gibbs_step(const void *config, void *instance,
    mcmc89_state *state, mcmc89_rng *rng, mcmc89_report *report);

typedef mcmc89_status (*mcmc89_choice_fn)(const void *config,
    const void *current, void *candidate, size_t index);

typedef struct
{
    mcmc89_target target;
    mcmc89_choice_fn choice;
    const void *config;
    size_t count;
} mcmc89_categorical_config;

/* Enumerate a finite conditional support with unique candidate states. */
mcmc89_status mcmc89_categorical_step(const void *config, void *instance,
    mcmc89_state *state, mcmc89_rng *rng, mcmc89_report *report);
#endif
