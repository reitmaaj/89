#ifndef MCMC89_STDLIB_ADAPT_H
#define MCMC89_STDLIB_ADAPT_H
#include <mcmc89.h>

typedef struct
{
    double target;
    double gamma;
    double t0;
    double kappa;
} mcmc89_dual_config;

typedef struct
{
    mcmc89_dual_config config;
    unsigned long count;
    double mu;
    double hbar;
    double log_step;
    double log_average;
} mcmc89_dual;

/* Warmup only. Call finish and freeze the resulting configuration. */
mcmc89_status mcmc89_dual_init(mcmc89_dual *, const mcmc89_dual_config *,
    double initial_step);
mcmc89_status mcmc89_dual_update(mcmc89_dual *, double acceptance,
    double *step_size);
mcmc89_status mcmc89_dual_finish(const mcmc89_dual *, double *step_size);
#endif
