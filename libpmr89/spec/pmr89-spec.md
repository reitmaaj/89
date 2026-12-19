# PMR89 essentials specification

## Data model

An atom consists of a predicate ID and an ordered tuple of terms. Its identity
includes its arity. Predicate IDs are unsigned long values. Ground terms are
long values in [0, LONG_MAX]. Negative terms in rule patterns encode variables:
`-1` denotes variable 0, `-2` denotes variable 1, and so on. There are no function
symbols. Nullary predicates are valid. The core assigns no meaning to IDs.

A state is a finite multiset of ground atoms with positive size_t multiplicities.
The constructor coalesces equal atoms; zero-count inputs do not enter the state
(but their atoms must still be valid). Rule sides are arrays of atoms, each
occurrence contributing one unit. Every variable index in a rule must be below
`nvars`, and each variable 0 through `nvars-1` must occur in the left side. Empty
left and right sides are valid; an empty left side admits one empty substitution.

## Matching

For rule r = (L,R), a ground substitution t qualifies iff L(t) <= S componentwise.
Matching enumerates each such t once, regardless of the number of indistinguishable
tokens. Distinct substitutions remain distinct even if they yield equal successor
states. Repeated variables require equal terms. Repeated grounded premises demand
separate units. No state changes during matching. Exhaustion, including zero
matches, returns PMR89_OK. The visitation order is unspecified; it has no semantic
significance. A callback may return PMR89_END to stop or any other nonzero status
to propagate unchanged. Visits already delivered cannot be undone. Retrying starts
from the beginning. No callback is invoked for an invalid rule.

## Application

An instance consists of a rule and a complete nonnegative binding vector of
length `nvars`. Applying a batch I succeeds only if

```
C = sum(L_i(t_i) for i in I) <= S
P = sum(R_i(t_i) for i in I)
S' = S - C + P
```

All consumptions precede all productions. A shortage returns PMR89_CONFLICT,
including stale selections and incompatible batches. A zero-length batch returns
an independent copy. No implicit maximality, priority, probability, fairness,
termination, or confluence condition applies. Callers control admissible rule
selection by supplying their chosen rules and instances; there is no registry.

## Ownership and errors

State construction copies all retained atom terms. The caller owns each
successfully returned state and destroys it with pmr89_state_free (NULL is a
no-op). The state view and its nested term pointers remain valid only until the
state is destroyed and must not be modified. The view requires nonnull state and
count pointers. Rules and their nested arrays are borrowed for a call and must
remain valid and immutable throughout that call. A match callback borrows the
instance and binding for its duration only. To retain an instance, copy the
binding and preserve the caller-owned rule lifetime. A callback may call match or
apply against the same immutable state, but must not destroy it or invalidate the
active rule. No global mutable state exists. Concurrent read-only operations
require valid object lifetimes; callers synchronize destruction and their own
callback data.

Null pointers paired with nonzero lengths, negative ground terms, incomplete
variable declarations, and invalid binding values return PMR89_EINVAL where a
status API can check them. Nonnull pointers must refer to storage of the declared
length; violating this precondition invokes undefined behaviour. A binding pointer
may be NULL when nvars is zero. Allocation failure returns PMR89_ENOMEM. An
unrepresentable allocation size or multiplicity returns PMR89_EOVERFLOW. No public
contract uses errno. Constructors and apply leave *out unchanged on every non-OK
return and release partial allocations. Inputs remain unchanged on success and
failure. The output slot must not alias immutable input storage. Replacing an
existing owned pointer requires the caller to preserve and release the old state.

## Implementation bounds

No fixed arity, variable-count, or world-size limit beyond the representation and
available memory. State lookup scans distinct facts. Matching uses a depth-first
join with per-fact remaining counts, a binding vector, and a rollback trail.
Workspace is O(number of distinct facts + number of variables), plus a call stack
proportional to the number of left-side occurrences. Callers must bound rule size
for their stack budget. Enumeration can take exponential time in rule size.
Rule validation scans the left side for each declared variable. Application copies
the state and uses linear lookup for each atom; there is no index or structural
sharing. This implementation is intentionally a correctness baseline, not a
high-throughput engine.
