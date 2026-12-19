#ifndef MCMC89_STDLIB_COMPOSE_H
#define MCMC89_STDLIB_COMPOSE_H
#include <mcmc89.h>

typedef struct
{
    const mcmc89_kernel *children;
    size_t count;
} mcmc89_sequence_config;

typedef struct
{
    const mcmc89_kernel *children;
    const double *weights;
    size_t count;
} mcmc89_mixture_config;

/* NULL instance means all children are stateless. */
typedef struct
{
    void *const *instances;
    size_t count;
} mcmc89_composite_workspace;

typedef struct
{
    mcmc89_kernel child;
    size_t count;
} mcmc89_repeat_config;

typedef struct
{
    mcmc89_kernel child;
    size_t offset;
    size_t object_size;
    size_t block_size;
} mcmc89_block_config;

mcmc89_status mcmc89_identity_step(const void *, void *,
    mcmc89_state *, mcmc89_rng *, mcmc89_report *);
mcmc89_status mcmc89_sequence_step(const void *, void *,
    mcmc89_state *, mcmc89_rng *, mcmc89_report *);
mcmc89_status mcmc89_mixture_step(const void *, void *,
    mcmc89_state *, mcmc89_rng *, mcmc89_report *);
mcmc89_status mcmc89_repeat_step(const void *, void *,
    mcmc89_state *, mcmc89_rng *, mcmc89_report *);
mcmc89_status mcmc89_block_step(const void *, void *,
    mcmc89_state *, mcmc89_rng *, mcmc89_report *);
#endif
