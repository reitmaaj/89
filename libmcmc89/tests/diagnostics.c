#include <mcmc89/extensions/diagnostics.h>
#include "mcmc89.h"
#include <math.h>
#include <mcmc89/stdlib/rng.h>
#include <stdio.h>
#include <stdlib.h>

#define CHECK(e) do { if (!(e)) { fprintf(stderr, "%s:%d: %s\n", \
    __FILE__, __LINE__, #e); exit(1); } } while (0)
#define OK(e) CHECK((e) == MCMC89_OK)
#define NEAR(a,b,t) CHECK(fabs((a)-(b)) < (t))

int main(void)
{
    static const unsigned long seed[4] = {1,2,3,4};
    double x[4] = {1,2,3,4}, acov[4], draws[4*512], r, ess;
    mcmc89_diagnostics d;
    mcmc89_xoshiro128 prng;
    mcmc89_rng rng;
    size_t i, j;
    OK(mcmc89_autocovariance(x, 4, acov));
    NEAR(acov[0], 1.25, 1e-12);
    NEAR(acov[1], 0.3125, 1e-12);
    NEAR(acov[2], -0.375, 1e-12);
    NEAR(acov[3], -0.5625, 1e-12);
    OK(mcmc89_xoshiro_seed(&prng, seed));
    OK(mcmc89_xoshiro_bind(&prng, &rng));
    for (i = 0; i < 4; ++i)
    {
        for (j = 0; j < 512; ++j)
            OK(mcmc89_normal(&rng, &draws[i*512+j]));
        OK(mcmc89_xoshiro_jump(&prng));
    }
    OK(mcmc89_rhat(draws, 4, 512, &r));
    CHECK(r > 0.95 && r < 1.05);
    OK(mcmc89_ess(draws, 4, 512, &ess)); CHECK(ess > 800.0);
    OK(mcmc89_rank_diagnostics(draws, 4, 512, &d));
    CHECK(d.flags == (MCMC89_DIAG_RHAT|MCMC89_DIAG_BULK|MCMC89_DIAG_TAIL));
    CHECK(d.rhat > 0.95 && d.rhat < 1.05);
    CHECK(d.bulk_ess > 700.0 && d.tail_ess > 500.0);
    for (i = 0; i < 512; ++i)
        draws[i] += 5.0;
    OK(mcmc89_rank_diagnostics(draws, 4, 512, &d));
    CHECK((d.flags & MCMC89_DIAG_RHAT) && d.rhat > 1.1);
    CHECK((d.flags & MCMC89_DIAG_BULK) && d.bulk_ess < 100.0);
    for (i = 0; i < 4*512; ++i)
        draws[i] = 1.0;
    CHECK(mcmc89_rhat(draws, 4, 512, &r) == MCMC89_ZERO);
    CHECK(mcmc89_ess(draws, 4, 512, &ess) == MCMC89_ZERO);
    OK(mcmc89_rank_diagnostics(draws, 4, 512, &d));
    CHECK(d.flags == 0);
    CHECK(mcmc89_rank_diagnostics(draws, 1, 512, &d) == MCMC89_INVALID);
    puts("diagnostics: OK (FFT reference, independent and separated chains, degeneracy)");
    return 0;
}
