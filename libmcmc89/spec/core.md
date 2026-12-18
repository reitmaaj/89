# Core contracts

## Scope and dependencies

The core exports only mcmc89.h and the libmcmc89 archive. It may depend on
ISO C89, but never on stdlib or extensions. The stdlib and third-party kernels
have identical access to this API. A kernel is a stochastic map from its
mathematical state space to itself. For a stationary target pi, it must
preserve pi; the core does not establish this property. Irreducibility and
ergodicity are separate. A non-invariant transition may be deliberately used
during warmup, never represented as a valid production sampler.

## Status

OK signifies success, including an ordinary rejected transition. ZERO denotes
zero mass/density for a target candidate or a specifically documented
mathematical absence; it is not a generic failure or a step success.
INVALID denotes a contract or configuration violation, NOMEM allocation
failure, NUMERIC unrepresentable or nonfinite computation, LIMIT a resource
or iteration limit, ERROR other callback/contract failure.
Output parameters are only valid on documented success. Caller callbacks
must initialize every required output before returning OK.

## State transactions

mcmc89_state is a non-owning, non-copyable handle, initialized once against
a backend ops table and live context. The caller manages the lifetime and
exclusive mutable ownership of the backend. view returns a borrowed pointer
to the committed state. begin returns a mutable candidate initially
representing the committed state; at most one transaction may be active.
Current and candidate may be descriptors or overlays rather than raw copies.
While a transaction is open, both views must represent distinct logical
values; changes to the candidate cannot mutate the committed view.
begin failure leaves no open backend transaction. commit and abort cannot
fail, allocate, or retain pointers to caller temporary storage.
commit publishes the candidate; abort discards it. After either operation,
a previously borrowed view may be invalid. Do not copy the handle or use
multiple handles to the same mutable backend concurrently.

The standard buffer copies object representations; its state type must
have value semantics and suitable alignment. Typed numeric kernels additionally
require an actual contiguous double array of the configured length. A custom
backend may represent changes sparsely (see Ising example).

## Target

A log-density callback returns finite log unnormalized probability relative
to the model's declared reference measure, ZERO outside support, or an error.
A delta callback returns the exact log target ratio of candidate to current,
or ZERO for zero candidate support. A valid current state is a precondition
for a delta-only evaluator; callers ensure it. A full evaluator checks the
current state when used to compute a ratio. When both capabilities exist,
the delta must agree with the difference of the full evaluations. No
normalization constant is required. Target callbacks are deterministic for
a fixed logical state and immutable configuration. A mutable implementation
cache may not change mathematical results and must respect transaction
rollback and other kernels modifying the state. The core retains no cache.

## RNG

The bit callback supplies an unbiased 32-bit word in an unsigned long and
returns OK or an error. On machines with wider unsigned long, high bits
must be zero. Random stream state belongs to the caller. Distinct parallel
chains require independent or properly separated streams. RNG consumption
is not rolled back. Core has no seeding or entropy policy.

## Kernel and binding

A kernel descriptor consists of a callback and borrowed configuration.
A binding couples it with a caller-owned per-chain instance (workspace and
any private state). Configuration is logically immutable for the duration
of a production run; different chains can share it if callbacks are
reentrant. Per-chain instances must not alias concurrently. Callbacks
may not retain transient view or workspace pointers beyond their contracts.
Auxiliary variables affecting the Markov law must form part of the mathematical
state; caches and disposable work arrays are not additional sampled variables.

mcmc89_step validates the handle, clears the report, invokes the callback,
and aborts any transaction that the callback leaves open. A success with
an open transaction becomes ERROR. The dispatcher cannot undo previously
committed work. A leaf should commit only after successful computation.
Callbacks may directly use the state API to implement compound kernels.

## Reports

attempted, accepted and completed count leaf attempts, commits and completed
transitions respectively. Rejected proposals complete normally without a
commit. Acceptance of an identical state still counts as a commit.
A flag guards scalar acceptance probability and energy error fields.
DIVERGENT marks a numerical trajectory warning, not a universal proof
of invalid sampling. Aggregation saturates unsigned counters and preserves
divergence, but discards leaf scalar diagnostics. Mixtures and block lifts
return their selected child's report directly. Composition may return
an error with nonzero completed count. Caller code decides whether and
how to continue after an error.

## Numerical policy

No hidden clipping of probability ratios, automatic retry after errors,
global mutable state, implicit random seeding, scheduling or allocation
policy. The core does not promise to catch violations of C object bounds
or lifetime contracts. Numerical code assumes a normal non-trapping
floating-point environment; use no unsafe math optimization.
