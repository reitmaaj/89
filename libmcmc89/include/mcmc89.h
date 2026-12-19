#ifndef MCMC89_H
#define MCMC89_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    MCMC89_OK = 0,
    MCMC89_ZERO,
    MCMC89_INVALID,
    MCMC89_NOMEM,
    MCMC89_NUMERIC,
    MCMC89_LIMIT,
    MCMC89_ERROR
} mcmc89_status;

typedef struct
{
    mcmc89_status (*bits)(void *context, unsigned long *word);
    void *context;
} mcmc89_rng;

mcmc89_status mcmc89_bits(mcmc89_rng *rng, unsigned long *word);
int mcmc89_finite(double value);

typedef struct
{
    const void *(*view)(const void *context);
    mcmc89_status (*begin)(void *context, void **candidate);
    void (*commit)(void *context);
    void (*abort)(void *context);
} mcmc89_state_ops;

typedef struct
{
    const mcmc89_state_ops *ops;
    void *context;
    int active;
} mcmc89_state;

mcmc89_status mcmc89_state_init(mcmc89_state *state,
    const mcmc89_state_ops *ops, void *context);
const void *mcmc89_state_view(const mcmc89_state *state);
mcmc89_status mcmc89_state_begin(mcmc89_state *state, void **candidate);
mcmc89_status mcmc89_state_commit(mcmc89_state *state);
void mcmc89_state_abort(mcmc89_state *state);

typedef mcmc89_status (*mcmc89_logp_fn)(const void *state,
    const void *context, double *value);
typedef mcmc89_status (*mcmc89_delta_fn)(const void *current,
    const void *candidate, const void *context, double *delta);

typedef struct
{
    mcmc89_logp_fn logp;
    mcmc89_delta_fn delta;
    const void *context;
} mcmc89_target;

mcmc89_status mcmc89_logp(const mcmc89_target *target,
    const void *state, double *value);
mcmc89_status mcmc89_delta(const mcmc89_target *target,
    const void *current, const void *candidate, double *delta);

#define MCMC89_REPORT_ACCEPTANCE 1U
#define MCMC89_REPORT_ENERGY 2U
#define MCMC89_REPORT_DIVERGENT 4U

typedef struct
{
    unsigned long attempted;
    unsigned long accepted;
    unsigned long completed;
    unsigned int flags;
    double acceptance;
    double energy_error;
} mcmc89_report;

typedef mcmc89_status (*mcmc89_step_fn)(const void *config,
    void *instance, mcmc89_state *state, mcmc89_rng *rng,
    mcmc89_report *report);

typedef struct
{
    mcmc89_step_fn step;
    const void *config;
} mcmc89_kernel;

typedef struct
{
    mcmc89_kernel kernel;
    void *instance;
} mcmc89_binding;

void mcmc89_report_clear(mcmc89_report *report);
void mcmc89_report_add(mcmc89_report *total,
    const mcmc89_report *part);
mcmc89_status mcmc89_step(const mcmc89_binding *binding,
    mcmc89_state *state, mcmc89_rng *rng, mcmc89_report *report);

#ifdef __cplusplus
}
#endif
#endif
