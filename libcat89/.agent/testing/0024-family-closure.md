# Implicit family closure

Given a finite family F and span X <- E -> X, compare family-indexed
closure on F x X with the explicitly materialized product span. Each
fibre has independent seeds and shares one enabled-edge predicate.
Updates with no changes, additions, deletions and per-fibre seed changes
must agree with independent single-fibre closures. Empty families and
empty vertex/edge sets are valid. Invalid domains and foreign family
handles must fail before changing semantic state. Size multiplication
must be checked. The transport workload and expected checksums remain
unchanged. No F x E allocation occurs in the family implementation.
