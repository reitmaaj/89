#ifndef MCMC89_STDLIB_STATISTICS_H
#define MCMC89_STDLIB_STATISTICS_H
#include <mcmc89.h>

typedef struct
{
    unsigned long count;
    double mean;
    double m2;
} mcmc89_moments;

void mcmc89_moments_init(mcmc89_moments *);
mcmc89_status mcmc89_moments_push(mcmc89_moments *, double);
mcmc89_status mcmc89_moments_variance(const mcmc89_moments *, double *);

/* Row-major SPD matrix, lower-triangular factor output, no aliasing. */
mcmc89_status mcmc89_cholesky(size_t, const double *, double *);
#endif
