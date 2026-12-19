#ifndef MCMC89_STDLIB_TRANSFORM_H
#define MCMC89_STDLIB_TRANSFORM_H
#include <mcmc89.h>

typedef struct
{
    double value;
    double log_jacobian;
    double derivative;
    double log_jacobian_derivative;
} mcmc89_transform_result;

typedef struct
{
    mcmc89_status (*forward)(const void *, double, mcmc89_transform_result *);
    mcmc89_status (*inverse)(const void *, double, double *);
    const void *config;
} mcmc89_transform;

typedef struct
{
    double shift;
    double scale;
} mcmc89_affine;

typedef struct
{
    double lower;
    double upper;
} mcmc89_interval;

mcmc89_status mcmc89_transform_forward(const mcmc89_transform *, double,
    mcmc89_transform_result *);
mcmc89_status mcmc89_transform_inverse(const mcmc89_transform *, double,
    double *);
mcmc89_status mcmc89_affine_forward(const void *, double,
    mcmc89_transform_result *);
mcmc89_status mcmc89_affine_inverse(const void *, double, double *);
mcmc89_status mcmc89_positive_forward(const void *, double,
    mcmc89_transform_result *);
mcmc89_status mcmc89_positive_inverse(const void *, double, double *);
mcmc89_status mcmc89_interval_forward(const void *, double,
    mcmc89_transform_result *);
mcmc89_status mcmc89_interval_inverse(const void *, double, double *);
#endif
