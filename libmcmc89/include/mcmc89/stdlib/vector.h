#ifndef MCMC89_STDLIB_VECTOR_H
#define MCMC89_STDLIB_VECTOR_H
#include <mcmc89/stdlib/metropolis.h>

typedef mcmc89_status (*mcmc89_gradient_fn)(const double *position,
    size_t dimension, const void *context, double *logp, double *gradient);

typedef struct
{
    size_t dimension;
    mcmc89_gradient_fn evaluate;
    const void *context;
} mcmc89_gradient_target;

mcmc89_status mcmc89_gradient(const mcmc89_gradient_target *target,
    const double *position, double *logp, double *gradient);

typedef struct
{
    size_t dimension;
    double scale;
    const double *coordinate_scale;
} mcmc89_gaussian_config;

mcmc89_status mcmc89_gaussian_propose(const void *, void *,
    const void *, void *, mcmc89_rng *, double *);

typedef struct
{
    mcmc89_gradient_target target;
    double step_size;
} mcmc89_mala_config;

typedef struct
{
    double *current_gradient;
    double *candidate_gradient;
    size_t dimension;
} mcmc89_mala_workspace;

mcmc89_status mcmc89_mala_propose(const void *, void *,
    const void *, void *, mcmc89_rng *, double *);
#endif
