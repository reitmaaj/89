#include "mcmc89.h"
#include "mcmc89/stdlib/metropolis.h"
#include "mcmc89/stdlib/rng.h"
#include "mcmc89/stdlib/state.h"
#include "mcmc89/stdlib/statistics.h"
#include "mcmc89/stdlib/vector.h"
#include <mcmc89/stdlib.h>
#include <stdio.h>
#include <stdlib.h>

static mcmc89_status target(const void *x, const void *context, double *lp)
{
    const double *q = x;
    (void)context;
    *lp = -0.5*q[0]*q[0];
    return MCMC89_OK;
}

int main(void)
{
    static const unsigned long seed[4] = {1, 2, 3, 4};
    static const mcmc89_gaussian_config proposal = {1, 1.0, NULL};
    static const mcmc89_mh_config config =
    {
        {target, NULL, NULL}, {mcmc89_gaussian_propose, &proposal}
    };
    static const mcmc89_binding kernel = {{mcmc89_mh_step, &config}, NULL};
    mcmc89_xoshiro128 prng;
    mcmc89_rng rng;
    mcmc89_buffer *buffer = NULL;
    mcmc89_state state;
    mcmc89_report report;
    mcmc89_moments moments;
    double initial = 0.0, variance;
    unsigned long i, accepted = 0;
    int result = EXIT_FAILURE;
    if (mcmc89_xoshiro_seed(&prng, seed) != MCMC89_OK ||
        mcmc89_xoshiro_bind(&prng, &rng) != MCMC89_OK ||
        mcmc89_buffer_new(sizeof(initial), &initial, &buffer) != MCMC89_OK ||
        mcmc89_buffer_bind(buffer, &state) != MCMC89_OK)
        goto done;
    mcmc89_moments_init(&moments);
    for (i = 0; i < 21000; ++i)
    {
        if (mcmc89_step(&kernel, &state, &rng, &report) != MCMC89_OK)
            goto done;
        if (i < 1000)
            continue;
        accepted += report.accepted;
        if (mcmc89_moments_push(&moments,
            *(const double *)mcmc89_state_view(&state)) != MCMC89_OK)
            goto done;
    }
    if (mcmc89_moments_variance(&moments, &variance) != MCMC89_OK)
        goto done;
    printf("mean %.5f, variance %.5f, acceptance %.3f\n",
        moments.mean, variance, (double)accepted/20000.0);
    result = EXIT_SUCCESS;
done:
    mcmc89_buffer_free(buffer);
    return result;
}
