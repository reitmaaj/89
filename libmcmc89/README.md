# libmcmc89

Minimal, embeddable Markov chain Monte Carlo in strict ISO C89. A Markov
transition kernel is the primary abstraction. The library does not own the
model, prescribe a sampling loop, select an inference algorithm, or retain
traces. The host supplies these policies.

## Layers

| Layer | Archive | Public headers |
| --- | --- | --- |
| Core | libmcmc89.a | include/mcmc89.h |
| Standard library | libmcmc89-stdlib.a | include/mcmc89/stdlib.h and stdlib/ |
| Diagnostics extension | libmcmc89-diagnostics.a | include/mcmc89/extensions/diagnostics.h |

The core has no concrete sampler, RNG, or allocation policy. The stdlib and
extensions use the same public interfaces as application-defined strategies.
No runtime dependencies beyond the C standard library and libm; the core
alone does not require libm. No global mutable state.

## Build

    make build
    make test
    make examples
    make check
    make sanitize
    make bench

The Makefile targets POSIX.1-2017 and GNU Make. Override compiler and build
settings on the command line, for example `make CC=clang STD=c23 check`.
Use a separate BUILD directory when changing compiler flags or language mode.
The legacy `make green` matrix remains available; it is not a Green C gate.

Green targets compile and run tests/examples with GCC and Clang in strict
C89 and C2x modes, plus address/undefined-behaviour sanitizers. Set C23=c2x only on older compilers lacking the finalized flag. All numerical code assumes
non-trapping binary floating-point, at least 53 significand bits in double,
and normal finite-value checks (do not use -ffast-math).

Static link order:

    cc -std=c89 -pedantic-errors -Iinclude app.c \
        build/libmcmc89-stdlib.a build/libmcmc89.a -lm -o app

Add build/libmcmc89-diagnostics.a before stdlib when needed.

## Example

A model callback supplies an unnormalized log density or mass:

```c
#include <mcmc89/stdlib.h>

static mcmc89_status logp(const void *state, const void *context,
    double *value)
{
    double x = *(const double *)state;
    (void)context;
    *value = -0.5 * x * x;
    return MCMC89_OK;
}

static const mcmc89_gaussian_config proposal = {1, 1.0, NULL};
static const mcmc89_mh_config config =
{
    {logp, NULL, NULL}, {mcmc89_gaussian_propose, &proposal}
};
static const mcmc89_binding kernel = {{mcmc89_mh_step, &config}, NULL};
```

See [examples/gaussian.c](examples/gaussian.c) for allocation, seeding,
stepping, error handling and online moments. See [examples/ising.c](examples/ising.c)
for a custom sparse state transaction and local energy difference: a flip
changes a single spin in constant time without copying the lattice or
recomputing the full target.

## Implemented primitives

- Core: transactional state backend, full and difference target evaluation,
  random-bit source, kernel descriptor and per-chain binding, transition report.
- Stdlib state and RNG: contiguous double-buffered value state, xoshiro128**
  with explicit seed and jump, open uniform, bounded integers, normal draws.
- MH: one acceptance mechanism with user-defined proposals, Gaussian random
  walk, MALA, and local log-density difference support.
- Gibbs: exact conditional adapter and finite categorical enumeration.
- Composition: sequence, fixed mixture, repeat, identity, contiguous block lift.
- Slice: bounded randomized stepping-out and shrinkage, coordinate and
  random-direction strategies.
- HMC: static endpoint Metropolis, unit/diagonal/dense constant Euclidean
  metrics, leapfrog and fixed/random trajectory-length strategies.
- Numerics: scalar affine/positive/interval transformations with Jacobian
  derivatives, Welford moments, Cholesky factorization, dual-averaging step-size
  adaptation.
- Optional diagnostics: FFT autocovariance, classical multi-chain R-hat/ESS,
  split rank-normalized and folded R-hat, bulk and tail ESS. Undefined statistics
  carry explicit status or validity flags.

All built-in transition routines allocate no heap memory during stepping.
The standard buffer allocates at construction, and numerical workspaces
are supplied by the caller. Offline diagnostics allocate scratch arrays.

## Contracts and limitations

See [spec/core.md](spec/core.md), [spec/stdlib.md](spec/stdlib.md) and
[spec/extensions.md](spec/extensions.md) before implementing a strategy.

An accepted transition may equal the preceding state; rejected transitions
must still count as samples. Core checks API contracts, not statistical
invariance of arbitrary custom algorithms. Composition assumes shared target
and compatible full state spaces. Each successful leaf commit is permanent;
a later composite error may leave partial progress. RNG and caller side effects
are not rolled back.

This is an initial implementation, not a replacement for Stan or NIMBLE.
NUTS, tempering, ensemble methods, automated metric-window adaptation,
automatic differentiation and factor-graph compilation are not implemented.
Full-density MH evaluates both states unless the host supplies a difference
callback. The diagnostics follow published estimators but have not yet been
differentially validated against Stan or ArviZ. No performance or convergence
guarantee is implied by the API.

## References

- Tierney (1994), Markov Chains for Exploring Posterior Distributions,
  Annals of Statistics 22(4), 1701–1762.
- Neal (2003), Slice Sampling, Annals of Statistics 31(3), 705–767.
- Neal (2011), MCMC Using Hamiltonian Dynamics, Handbook of MCMC.
- Hoffman and Gelman (2014), The No-U-Turn Sampler, JMLR 15, 1593–1623
  (dual averaging; NUTS itself is not implemented).
- Vehtari et al. (2021), Rank-normalization, folding, and localization:
  an improved R-hat for assessing convergence of MCMC, Bayesian Analysis.
- BlackJAX and NIMBLE: composable inference and model-local evaluation.
- Blackman and Vigna, xoshiro family of pseudorandom generators.
