# Extensions

Extensions implement core or stdlib family-specific contracts through public
headers. An extension may depend on the core directly or on standard
strategies, but the reverse dependency is prohibited. Build separate archives;
no runtime loader or registration mechanism.

## Diagnostics

Inputs are row-major matrices of independent chains with equally many draws.
Use only post-warmup samples, including repetitions after rejected moves.
Raw R-hat uses between- and within-chain variances. ESS uses FFT autocovariance
with lag products divided by chain length, multi-chain variance adjustment,
and Geyer's initial positive/monotone sequence of paired autocorrelations.
The integrated autocorrelation time has a lower bound 1/log10(total draws),
allowing super-efficient antithetic chains without unbounded estimates.
The FFT is zero padded to avoid circular convolution. Memory O(n) per chain
for FFT workspace and aggregate autocovariances; time O(m n log n).

Rank diagnostics split each chain into equal first/last halves (drop its
middle draw if odd), pool average ranks for ties, normalize with the Blom
plotting position and a rational inverse-normal approximation, and evaluate
both ordinary and median-folded rank R-hat. Bulk ESS uses rank-normalized
draws; tail ESS uses indicator chains at the empirical 5% and 95% order
statistics (floor-index quantile convention). Undefined results are indicated
by ZERO for raw routines and missing validity flags for aggregate diagnostics.
Do not interpret an undefined R-hat as convergence. A finite statistic
does not prove convergence.

This initial implementation has unit and statistical tests; exact
cross-package agreement, finite-sample quantile conventions and pathological
cases require further differential tests before production use.

## Planned families

- Dynamic HMC / NUTS: reuse metric and integration primitives, but implement
  its own reversible trajectory construction and proposal selection.
- Parallel tempering and ensemble MCMC: model the full joint ensemble as
  the mathematical state, not hidden mutable kernel configuration.
- Factor graphs: implement an exact difference evaluator with transactional
  local dependency caches.
- External RNGs, model evaluators, structured metrics and diagnostics:
  implement their corresponding public contracts without modifying core.
