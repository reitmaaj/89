/* A sparse overlay transaction: O(1) state and energy work per spin flip. */
#include "mcmc89.h"
#include "mcmc89/stdlib/metropolis.h"
#include "mcmc89/stdlib/rng.h"
#include <mcmc89/stdlib.h>
#include <stdio.h>
#include <stdlib.h>

#define SIDE 32U
#define SITES (SIDE * SIDE)

typedef struct
{
    const signed char *spin;
    size_t changed;
    signed char replacement;
} lattice_view;

typedef struct
{
    signed char spin[SITES];
    lattice_view current, candidate;
} lattice;

static const void *view(const void *ctx)
{
    const lattice *s = ctx;
    return &s->current;
}

static mcmc89_status begin(void *ctx, void **out)
{
    lattice *s = ctx;
    s->candidate = s->current;
    *out = &s->candidate;
    return MCMC89_OK;
}

static void commit(void *ctx)
{
    lattice *s = ctx;
    if (s->candidate.changed < SITES)
        s->spin[s->candidate.changed] = s->candidate.replacement;
}

static void abort_tx(void *ctx) { (void)ctx; }

static const mcmc89_state_ops ops = {view, begin, commit, abort_tx};

static mcmc89_status flip(const void *cfg, void *work, const void *current,
    void *candidate, mcmc89_rng *rng, double *ratio)
{
    const lattice_view *x = current;
    lattice_view *y = candidate;
    unsigned long index;
    mcmc89_status s;
    (void)cfg; (void)work;
    s = mcmc89_bounded(rng, SITES, &index);
    if (s != MCMC89_OK)
        return s;
    y->changed = (size_t)index;
    y->replacement = (signed char)-x->spin[index];
    *ratio = 0.0;
    return MCMC89_OK;
}

static mcmc89_status energy_delta(const void *current, const void *candidate,
    const void *ctx, double *delta)
{
    const lattice_view *x = current, *y = candidate;
    const double *beta = ctx;
    size_t i = y->changed, row, col;
    int neighbors;
    if (i >= SITES)
        return MCMC89_INVALID;
    row = i / SIDE; col = i % SIDE;
    neighbors = x->spin[row*SIDE + (col+1)%SIDE] +
        x->spin[row*SIDE + (col+SIDE-1)%SIDE] +
        x->spin[((row+1)%SIDE)*SIDE + col] +
        x->spin[((row+SIDE-1)%SIDE)*SIDE + col];
    *delta = -2.0 * *beta * (double)x->spin[i] * (double)neighbors;
    return MCMC89_OK;
}

int main(void)
{
    static const unsigned long seed[4] = {1, 2, 3, 4};
    static const double beta = 0.3;
    static const mcmc89_mh_config cfg =
    {
        {NULL, energy_delta, &beta}, {flip, NULL}
    };
    static const mcmc89_binding kernel = {{mcmc89_mh_step, &cfg}, NULL};
    lattice model;
    mcmc89_state state;
    mcmc89_xoshiro128 prng;
    mcmc89_rng rng;
    mcmc89_report report;
    unsigned long i, accepted = 0;
    long magnetization = 0;
    for (i = 0; i < SITES; ++i)
        model.spin[i] = 1;
    model.current.spin = model.spin;
    model.current.changed = SITES;
    model.current.replacement = 0;
    if (mcmc89_state_init(&state, &ops, &model) != MCMC89_OK ||
        mcmc89_xoshiro_seed(&prng, seed) != MCMC89_OK ||
        mcmc89_xoshiro_bind(&prng, &rng) != MCMC89_OK)
        return EXIT_FAILURE;
    for (i = 0; i < 100000; ++i)
    {
        if (mcmc89_step(&kernel, &state, &rng, &report) != MCMC89_OK)
            return EXIT_FAILURE;
        accepted += report.accepted;
    }
    for (i = 0; i < SITES; ++i)
        magnetization += model.spin[i];
    printf("Ising %ux%u: magnetization %.4f, acceptance %.4f\n",
        SIDE, SIDE, (double)magnetization/SITES, (double)accepted/100000.0);
    return EXIT_SUCCESS;
}
