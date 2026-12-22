# 0001 — libstring89 acceptance

Release acceptance depends on every statement below holding. Each maps to
deterministic tests plus the recipes named in `Justfile`.

| ID | Statement | Evidence |
|---|---|---|
| A01 | Every public function has success and failure tests. | `test/unit/*`, `test/fault/*`; `scripts/api-coverage.sh` checks each header prototype name appears in `test/` |
| A02 | Every mutating failure proves destination unchanged. | `test/fault/test_fault_alloc.c`, `test/fault/test_overflow.c`, `test/model/test_model_invalid.c` |
| A03 | Every successful resulting string passes `libunicode89` validation. | `assert_valid_*` in `test/support` called after every operation |
| A04 | Every scalar boundary and non-boundary class gets exercised. | `test/unit/test_boundary.c`, `test/corpus/test_unicode_corpus.c` |
| A05 | All mutation primitives get external-source tests: the source backing block is allocated independently of the destination and is never classified through pointer ordering. | `test/unit/test_external.c`, `scripts/string89-portability-audit.sh` |
| A06 | External-source mutation is tested with and without destination reallocation. | `test/unit/test_external.c` (exact-capacity and spare-capacity variants) |
| A07 | Every allocating API gets exhaustive injected-allocation failure. | `test/fault/test_fault_alloc.c` |
| A08 | Every size arithmetic path gets overflow tests. | `test/fault/test_overflow.c`, `string89_priv_add`/`string89_priv_grow_cap` units |
| A09 | Embedded NUL passes through every relevant API. | `test/unit/test_nul.c` |
| A10 | No operation relies on NUL termination. | `scripts/string89-audit.sh`, `test/guard/test_guard_pages.c` |
| A11 | No implicit normalization or case folding occurs. | `test/unit/test_equal_compare.c`, `test/unit/test_nul.c`, audit |
| A12 | Grapheme boundaries impose no hidden restriction. | `test/unit/test_nul.c`, `test/unit/test_erase.c` |
| A13 | `take()` performs zero allocation and exact pointer transfer. | `test/unit/test_take.c` with fault-allocator counters |
| A14 | Random valid-operation sequences match a reference model. | `test/model/test_model.c` |
| A15 | Random invalid operations preserve state. | `test/model/test_model_invalid.c` |
| A16 | No production code orders or subtracts pointers that may belong to unrelated objects. | `scripts/string89-portability-audit.sh` (no `uintptr_t`, no overlap classification, no relational comparison on storage pointers) |
| A17 | Custom allocator validity is documented: a non-NULL allocator has three non-NULL callbacks forming one allocation domain. | `include/string89.h` allocator comment; `test/fault/test_fault_alloc.c` (domain-consistency lifecycle) |
| A18 | `string89_take` documents object disjointness, exact transfer, allocator-domain transfer, and the non-empty-destination failure. | `include/string89.h`; `test/unit/test_take.c` |
| A19 | `libjson89` preserves embedded-NUL values and keys. | `libjson89` storage suite (integration phase) |
| A20 | `libjson89` preserves canonically equivalent but byte-distinct keys. | `libjson89` storage suite |
| A21 | JSON surrogate handling never admits invalid Unicode scalars. | `libjson89` unicode suite |
| A22 | Parse/serialize round trips preserve exact Unicode strings. | `libjson89` round-trip suite |
| A23 | C89, C23, and C++23 builds execute the same behavioral suite. | `just matrix`, `just cpp-check` |
| A24 | The library builds warning-free and passes the whole fast suite on ILP32. | `just build32`, `just test32` |

## Unacceptable behavior (must reject)

- Accepting `NULL` data with a nonzero length.
- Accepting malformed UTF-8 through `string89_view_init`.
- Splitting a scalar through `sub`, `insert`, `erase`, `replace`, or `find`.
- Accepting a non-scalar code point through `append_cp`/`insert_cp`.
- Returning success after an allocation failure.
- Leaving a partially mutated destination after a failed mutation.
- Truncating at an embedded NUL or reading past the reported length.
- Normalizing, case folding, or collating text implicitly.
- Allowing `take` to copy, allocate, or overwrite a non-empty destination.
- Ordering or subtracting pointers that may refer to unrelated objects in
  production code.
- Promising defined behavior for a mutating `string89_buf` operation whose
  source view refers into the destination's own storage.
