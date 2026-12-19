#ifndef MCMC89_STDLIB_RNG_H
#define MCMC89_STDLIB_RNG_H
#include <mcmc89.h>

typedef struct
{
    unsigned long word[4];
} mcmc89_xoshiro128;

mcmc89_status mcmc89_xoshiro_seed(mcmc89_xoshiro128 *state,
    const unsigned long seed[4]);
mcmc89_status mcmc89_xoshiro_bind(mcmc89_xoshiro128 *state,
    mcmc89_rng *rng);
mcmc89_status mcmc89_xoshiro_jump(mcmc89_xoshiro128 *state);
mcmc89_status mcmc89_uniform(mcmc89_rng *rng, double *value);
mcmc89_status mcmc89_bounded(mcmc89_rng *rng, unsigned long bound,
    unsigned long *value);
mcmc89_status mcmc89_normal(mcmc89_rng *rng, double *value);
#endif
