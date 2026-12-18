# Standard library contracts

All components implement public core interfaces. No private core header
or privileged dispatch. A configured sampler is a kernel descriptor; its
workspace is an instance supplied by the caller. The stdlib contains no
algorithm registry or mandatory run loop.

## Random draws

xoshiro128** accepts four explicitly supplied 32-bit seed words, not all
zero. Jump advances by 2^64 outputs. The generator's integer sequence is
architecture-independent for conforming unsigned-long arithmetic. Math-library
variation can change floating-point trajectories. Open uniform draws use
52 unbiased random bits and midpoints, avoiding both endpoints. Bounded
integers use rejection sampling, with a finite retry guard for faulty sources.
The normal sampler uses the polar method without persistent spare state.
This RNG is not cryptographic.

## Metropolis-Hastings

A proposal receives a committed view and writable candidate. On OK it
returns log q(current|candidate) - log q(candidate|current), finite. ZERO
denotes zero reverse proposal mass/density and leads to ordinary rejection.
Forward probability must be positive for sampled proposals. Target ZERO
also rejects. The acceptance function evaluates the sum of target difference
and proposal correction in log space. An error aborts the transaction.
The proposal and target must use compatible reference measures.

Gaussian random walks use positive scale(s), optional diagonal coordinate
scales, and symmetric noise. MALA uses a scalar positive step size, unit
diffusion, a supplied fused log-density/gradient callback, and the full
forward/reverse normal proposal correction. Its two gradient workspace
arrays must be disjoint and match the target dimension. The MH evaluator
and MALA gradient target must describe the same distribution.

## Gibbs and finite enumeration

The exact adapter trusts the caller to draw from the appropriate conditional
distribution. It commits the draw unconditionally. Finite categorical Gibbs
enumerates unique candidate states, evaluates their full conditional log
weights, and uses streaming rescaled weighted selection. The enumeration
must be deterministic and cover the support exactly once. ZERO skips a
candidate. The selected candidate is reconstructed before commit. No
model-specific conditional inference is built in.

## Composition

Sequence and repeat commit each child separately, reporting partial progress
if a later child fails. Fixed mixtures require finite nonnegative weights
with at least one positive element, independent of the model state.
All child kernels must preserve the same target on the same full state.
The identity leaves state untouched. Sequence and mixture configurations
contain only immutable kernel descriptors and weights; the optional
mcmc89_composite_workspace supplies a matching array of per-child instances.
Repeat and block pass their instance to the child unchanged.
The contiguous block adapter projects an aligned byte range of a larger
object; its child must preserve the conditional distribution of the projected
block with the complement fixed. The caller supplies the appropriate
conditional evaluator, which can inspect the committed parent state.
The block adapter does not infer a conditional target or verify representation
sizes. Kernels with incompatible auxiliary variables cannot be composed
without explicitly lifting those variables into a shared state.

## Slice

Draw a state-independent nonzero direction, a log slice height, and a
uniformly offset initial bracket of positive width. Allocate the finite
stepping-out budget randomly between the left and right sides (Neal 2003).
The stepping-out bound is part of the valid algorithm, not a failure.
Shrink around the current point until a candidate lies in the slice.
The shrink iteration guard returns LIMIT, not an ordinary rejection.
A nonzero direction need not have unit norm; built-in random directions
are normalized and coordinate directions are unit coordinate vectors.
A custom direction must not depend on the sampled state without a
corresponding mathematical correction. Full target or exact ratio
evaluations are supported. With the full target, current density is evaluated
once per transition. The vector candidate is built in O(d) for each probe.
The direction workspace must not alias model state.

## Hamiltonian family

This implementation uses a constant symmetric positive definite mass M:
p ~ N(0,M), velocity = M^-1 p, kinetic = p dot velocity / 2.
Metric momentum and velocity strategies must implement the same M.
Diagonal masses are positive; dense metrics supply a lower Cholesky
factor L with M = L L^T. No upper-triangular entries are used.
The supplied integrator must be reversible under momentum flip and
volume preserving for the given Hamiltonian. Leapfrog uses the fused
logp/gradient evaluator and signed step size. Three disjoint vector
workspaces store momentum, gradient and velocity. Configuration and
arrays are borrowed for the run.

Static HMC refreshes momentum, draws a positive trajectory length independent
of the state and momentum, integrates, and applies endpoint Metropolis
correction using the Hamiltonian difference. Intermediate ZERO support
rejects the trajectory. Numeric errors abort and propagate. Large energy
errors set DIVERGENT without altering the acceptance formula. The maximum
trajectory length is a guard; exceeding it returns LIMIT. The trajectory
interface deliberately does not pretend that NUTS can be implemented by
a state-dependent length draw: dynamic HMC requires a different valid
trajectory construction and selection algorithm.

## Transformations and adaptation

Scalar transform strategies provide value, log absolute Jacobian, derivative
and derivative of log Jacobian; the host composes the transformed density
and gradient. The caller is responsible for adding the Jacobian once.
Finite-precision endpoint collapse or overflow returns NUMERIC. Inverse
arguments outside the declared domain return INVALID.
Welford moments and Cholesky factorization are independent numerical tools.
Cholesky requires a symmetric SPD input and non-overlapping output; partial
output on failure must be discarded.

Dual averaging updates a proposed step size from a scalar acceptance
probability. The caller orchestrates warmup, may use moments to estimate
geometry, and freezes the final step size before production. No automatic
window schedule or convergence termination is implemented. No method
updates production configuration behind the caller's back.
