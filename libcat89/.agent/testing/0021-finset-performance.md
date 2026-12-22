# FinSet representations

For functions into [2], use packed bits internally without changing the
ordinary total-function interpretation. Identity may have no materialized
mapping. Composition, equality, apply, copy, predicates, quantification
and pullback must agree with the extensional reference at empty, singleton,
word-aligned and unaligned sizes. Reject live foreign handles without
dereferencing them. Release invalidates cached provenance. Bulk copy
requires exact length and never borrows storage.
