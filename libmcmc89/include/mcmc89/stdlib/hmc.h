#ifndef MCMC89_STDLIB_HMC_H
#define MCMC89_STDLIB_HMC_H
#include <mcmc89/stdlib/vector.h>

/* Constant Euclidean mass M: p ~ N(0,M), velocity = M^-1 p. */
typedef struct
{
    mcmc89_status (*momentum)(const void *, size_t, mcmc89_rng *, double *);
    mcmc89_status (*velocity)(const void *, size_t, const double *, double *);
    const void *config;
} mcmc89_metric;

typedef struct
{
    const double *mass;
    size_t dimension;
} mcmc89_diagonal_metric;

typedef struct
{
    /* Row-major lower triangular Cholesky factor of M. */
    const double *lower;
    size_t dimension;
} mcmc89_dense_metric;

mcmc89_status mcmc89_unit_momentum(const void *, size_t,
    mcmc89_rng *, double *);
mcmc89_status mcmc89_unit_velocity(const void *, size_t,
    const double *, double *);
mcmc89_status mcmc89_diagonal_momentum(const void *, size_t,
    mcmc89_rng *, double *);
mcmc89_status mcmc89_diagonal_velocity(const void *, size_t,
    const double *, double *);
mcmc89_status mcmc89_dense_momentum(const void *, size_t,
    mcmc89_rng *, double *);
mcmc89_status mcmc89_dense_velocity(const void *, size_t,
    const double *, double *);
mcmc89_status mcmc89_kinetic(const mcmc89_metric *, size_t,
    const double *, double *, double *);

/* Reversible, volume-preserving integrator for the supplied metric. */
typedef mcmc89_status (*mcmc89_integrate_fn)(const void *,
    const mcmc89_gradient_target *, const mcmc89_metric *,
    double step_size, double *position, double *momentum,
    double *gradient, double *scratch, double *logp);

typedef struct
{
    mcmc89_integrate_fn step;
    const void *config;
} mcmc89_integrator;

mcmc89_status mcmc89_leapfrog(const void *,
    const mcmc89_gradient_target *, const mcmc89_metric *, double,
    double *, double *, double *, double *, double *);

typedef mcmc89_status (*mcmc89_length_fn)(const void *, mcmc89_rng *,
    unsigned long *);

typedef struct
{
    mcmc89_length_fn draw;
    const void *config;
} mcmc89_trajectory;

typedef struct
{
    unsigned long minimum;
    unsigned long maximum;
} mcmc89_random_length;

mcmc89_status mcmc89_fixed_trajectory(const void *, mcmc89_rng *,
    unsigned long *);
mcmc89_status mcmc89_random_trajectory(const void *, mcmc89_rng *,
    unsigned long *);

typedef struct
{
    mcmc89_gradient_target target;
    mcmc89_metric metric;
    mcmc89_integrator integrator;
    mcmc89_trajectory trajectory;
    double step_size;
    double divergence_threshold;
    unsigned long max_steps;
} mcmc89_hmc_config;

typedef struct
{
    double *momentum;
    double *gradient;
    double *scratch;
    size_t dimension;
} mcmc89_hmc_workspace;

mcmc89_status mcmc89_hmc_step(const void *, void *,
    mcmc89_state *, mcmc89_rng *, mcmc89_report *);
#endif
