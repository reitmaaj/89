#include <mcmc89/stdlib.h>
#include <mcmc89/extensions/diagnostics.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define CHAINS 4
#define DRAWS 100000

static mcmc89_status logp(const void *x, const void *context, double *value)
{
    double q = *(const double *)x;
    (void)context;
    *value = -0.5*q*q;
    return MCMC89_OK;
}

int main(void)
{
    static const unsigned long seed[4] = {1,2,3,4};
    static const mcmc89_gaussian_config p = {1, 1.0, NULL};
    static const mcmc89_mh_config c = {{logp, NULL, NULL}, {mcmc89_gaussian_propose, &p}};
    static const mcmc89_binding binding = {{mcmc89_mh_step, &c}, NULL};
    mcmc89_xoshiro128 prng, stream;
    mcmc89_rng rng;
    mcmc89_buffer *buffer = NULL;
    mcmc89_state state;
    double *draws, initial = 0.0, seconds, ess;
    size_t i, j;
    clock_t start, finish;
    int result = EXIT_FAILURE;
    draws = malloc((size_t)CHAINS*DRAWS*sizeof(double));
    if (!draws)
        return result;
    if (mcmc89_xoshiro_seed(&prng, seed) != MCMC89_OK)
        goto done;
    start = clock();
    for (i = 0; i < CHAINS; ++i)
    {
        stream = prng;
        if (mcmc89_xoshiro_bind(&stream, &rng) != MCMC89_OK ||
            mcmc89_buffer_new(sizeof(initial), &initial, &buffer) != MCMC89_OK ||
            mcmc89_buffer_bind(buffer, &state) != MCMC89_OK)
            goto done;
        for (j = 0; j < DRAWS; ++j)
        {
            if (mcmc89_step(&binding, &state, &rng, NULL) != MCMC89_OK)
                goto done;
            draws[i*DRAWS+j] = *(const double *)mcmc89_state_view(&state);
        }
        mcmc89_buffer_free(buffer);
        buffer = NULL;
        if (mcmc89_xoshiro_jump(&prng) != MCMC89_OK)
            goto done;
    }
    finish = clock();
    seconds = (double)(finish-start)/CLOCKS_PER_SEC;
    if (mcmc89_ess(draws, CHAINS, DRAWS, &ess) != MCMC89_OK || seconds <= 0.0)
        goto done;
    printf("%lu draws, %.3f CPU s, %.0f transitions/s, ESS %.0f, %.0f ESS/s\n",
        (unsigned long)CHAINS*DRAWS, seconds,
        (double)CHAINS*DRAWS/seconds, ess, ess/seconds);
    result = EXIT_SUCCESS;
done:
    mcmc89_buffer_free(buffer);
    free(draws);
    return result;
}
