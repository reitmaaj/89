#ifndef MCMC89_EXTENSIONS_DIAGNOSTICS_H
#define MCMC89_EXTENSIONS_DIAGNOSTICS_H
#include <mcmc89.h>

/* Row-major matrix: chains independent, draws ordered within each chain. */
mcmc89_status mcmc89_rhat(const double *draws, size_t chains,
    size_t length, double *value);
mcmc89_status mcmc89_ess(const double *draws, size_t chains,
    size_t length, double *value);
mcmc89_status mcmc89_autocovariance(const double *draws, size_t length,
    double *out);

#define MCMC89_DIAG_RHAT 1U
#define MCMC89_DIAG_BULK 2U
#define MCMC89_DIAG_TAIL 4U

typedef struct
{
    unsigned int flags;
    double rhat;
    double bulk_ess;
    double tail_ess;
} mcmc89_diagnostics;

/* Split chains, pooled rank normalization, folded R-hat, tail indicators.
 * A missing flag denotes an undefined statistic (e.g. constant chains).
 */
mcmc89_status mcmc89_rank_diagnostics(const double *draws, size_t chains,
    size_t length, mcmc89_diagnostics *out);
#endif
