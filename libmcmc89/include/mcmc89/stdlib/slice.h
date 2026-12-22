#ifndef MCMC89_STDLIB_SLICE_H
#define MCMC89_STDLIB_SLICE_H
#include <mcmc89.h>

typedef mcmc89_status (*mcmc89_direction_fn)(const void *config,
    size_t dimension, mcmc89_rng *rng, double *direction);

typedef struct
{
    mcmc89_direction_fn draw;
    const void *config;
} mcmc89_direction;

typedef struct
{
    mcmc89_target target;
    mcmc89_direction direction;
    size_t dimension;
    double width;
    unsigned long stepping_out;
    unsigned long shrink_limit;
} mcmc89_slice_config;

typedef struct
{
    double *direction;
    size_t dimension;
} mcmc89_slice_workspace;

mcmc89_status mcmc89_coordinate_direction(const void *, size_t,
    mcmc89_rng *, double *);
mcmc89_status mcmc89_random_direction(const void *, size_t,
    mcmc89_rng *, double *);
mcmc89_status mcmc89_slice_step(const void *, void *,
    mcmc89_state *, mcmc89_rng *, mcmc89_report *);
#endif
