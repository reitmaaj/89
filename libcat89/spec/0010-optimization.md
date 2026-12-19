# Numerical optimization, first increment

The category core, finite-domain constraint IR, native CSP solver and Z3
provider remain unchanged. No translation or fallback routing connects
these independent problem families.

The standard optimization extension owns sparse LP/MILP models with
explicit bounds, variable domains and linear objective including offset.
A model has immutable borrowed row views, checked allocation, and
independent primal validation. The typed callback receives a private
buffer. An invalid claimed primal yields CALLBACK rather than committing
a false witness. Provider optimality and infeasibility are numerical
claims, not exact certificates. Tolerance applies in original units.

The standard openopt extension glues models through equalities of
designated boundary variables, retaining both copies as an extended
formulation of the pushout identification. Objectives sum, with matching
senses required. Zero ports is disjoint sum. Boundary-aware open models add owned input/output maps, identity, serial
composition and tensor. Equality is denotational; no structural equality
capability is claimed.

The optional solver_highs extension translates sparse row-major LP/MILP
models through the HiGHS C API, with per-call solver contexts. No HiGHS
header or library is required by standard builds. It rejects unsupported
coefficient ranges rather than permitting silent solver truncation.
The adapter deliberately uses a conservative INT_MAX dimension limit.
The provider reports numerical outcomes and independently checked primal
witnesses; exact certificates, full termination details, persistent basis reuse, standalone explicit matrix multiplication and incremental sessions remain future increments.

Build and test:
- just test
- HIGHS_CFLAGS="-isystem /path/to/highs" HIGHS_LIBS="-L/path/to/lib -lhighs" just test-highs
- WITH_HIGHS=1 HIGHS_CFLAGS=... HIGHS_LIBS=... sh scripts/verify-extension.sh

See https://ergo-code.github.io/HiGHS/stable/interfaces/c_api/.

## Structured network models

networkopt lowers directed minimum-cost flow into one variable per arc
and one sparse conservation row per node. Incidence assembly runs in
O(nodes + arcs) time and space. Parallel arcs and self-loops are supported.
Injective assignment lowers to a bipartite flow with unit-capacity sink
arcs; allowed choices retain their original variable indices. Neither
builder depends on a solver, on constraints, or on Z3.

## Convex quadratic objectives

The model supports diagonal Hessian coefficients with a sign invariant:
nonnegative for minimization, nonpositive for maximization. Evaluation
and model gluing retain the quadratic terms. General convex quadratic
forms can be expressed using a factorization Q = B^T B: introduce a
continuous auxiliary y = Bx by linear equality rows and penalize y^2.
This avoids accepting an unchecked indefinite Hessian. HiGHS receives
the diagonal Hessian in sparse triangular format; MIQP is explicitly
unsupported. LP and MILP remain unchanged.

## Polyhedral relations and affine maps

polyrel constructs zero-objective continuous feasibility models with
ordered boundaries. Composition is existential conjunction via openopt;
projection leaves intermediate variables hidden. Sparse affine graphs
represent y = Ax + b; linear graphs use zero offsets. Membership fixes
boundary coordinates and produces a solver-independent feasibility model.
No quantifier elimination or exact numerical relation equality is claimed.

## Optimal rewrite admission

rewriting exposes nonconstructive admissibility and parallel independence
checks for monic DPO candidates on a shared ACSet host. Two matches conflict
when either deletes an element used by the other. rewrite_opt lowers
all such pairwise conflicts to binary inequalities x_i + x_j <= 1,
with weighted objective and optional extra resource rows. This selects parallel-independent candidates. The batch API executes the
selected matches in order, transporting residual matches via the surviving
context inclusions; the original host remains immutable. Intermediate
objects retain the existing ACSet category lifetime. The initial checker
recomputes footprints for pairs; indexed conflict construction remains
a future optimization.

## HiGHS diagnostics and warm starts

The original solver callback remains unchanged. The optional typed
cat89_solver_highs_solve interface accepts a complete feasible primal
start, independently validates it, and submits it to a new HiGHS context.
It returns available LP/QP reduced costs and row duals, MIP bounds and
gap, and a time-limit indicator. Dual arrays are published only after
primal validation. No exact certificates or persistent session/basis
reuse are claimed. MIP results do not carry LP duals.

## Category backends

The polyrel extension exposes three category backends through an explicit
kind: linear maps, affine maps and polyhedral relations. Objects are
finite-dimensional real spaces, morphisms are sparse extended graphs.
Composition and direct sum retain equations instead of rounding matrix
products. The linear backend rejects translations; only the relation
backend admits arbitrary polyhedral feasibility models. The category
laws hold denotationally; no tolerance-based equality capability is
introduced. Graph membership still uses numerical optimization.

## Parametric models and persistent HiGHS sessions

The model permits checked updates to cost, objective offset, and row and
variable bounds. The optional persistent HiGHS session implements the
ordinary optimization callback. It checks structure on each call and
updates only changed parameters in the retained solver context, allowing
HiGHS to reuse its basis. Matrix, integrality, Hessian, and objective sense
changes require explicit reset. Provider errors discard the context;
structural mismatch does not publish an invalid result. Primal validation
remains independent. No session is shared implicitly between threads.

## Indexed conflict enumeration

Admissibility is established once per candidate per enumeration. Sparse
match-use footprints are sorted by (sort, host element), with deletions
first. An inverted index visits only groups containing a deletion; a
per-candidate stamp deduplicates conflicts across shared elements.
Auxiliary index storage is O(F + N), for F matched elements and N
candidates; sorting costs O(F log F), and scanning costs O(F + sum D_e U_e)
where D_e counts deletions and U_e counts uses of element e. The existing
DPO admissibility checker still scans the host per candidate; its cost
is not included in the index bound. No dense N-by-N conflict matrix.
The optimization builder and batch admission use the same enumeration;
the original pair checker remains an independent regression oracle.

## Factorized convex quadratic construction

cat89_opt_add_square atomically appends an auxiliary variable and
equality implementing a weighted square of an affine form. Minimization
adds the square; maximization subtracts it. This supports general
factorized convex/concave quadratic objectives including off-diagonal
couplings, without estimating positive semidefiniteness numerically.
The auxiliary formulation remains sparse in the supplied factors.
Allocation failure leaves the variable and row counts unchanged.

## Explicit lexicographic linear optimization

lexopt solves a caller-supplied ordered list of sparse linear objectives.
Each successful stage adds a linear lock at the attained optimum plus
an explicitly supplied absolute degradation margin. Stages may mix
minimization and maximization. The original model is not modified;
partial/unknown results do not publish a purported complete lexicographic
solution. Nonzero relative MIP gaps and quadratic models are rejected.
This is numerical scalarization, not Pareto sorting or a preference
strategy. Those remain outside the optimization solver layer.

The admission microbenchmark (just bench-rewrite-conflicts or
BENCH_REWRITE=1 sh scripts/verify-extension.sh) compares indexed and
pairwise oracles on sparse synthetic matches, checking conflict count
and checksum before reporting CPU time. It does not measure solver
or rewrite application time.
