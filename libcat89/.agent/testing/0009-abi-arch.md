# libcat89 testing scenarios (BDD) - W7 ABI/architecture audit

## 0009-abi-arch.md

W7 is a verification/audit workstream. The architecture gate (`just arch`,
wired into `just lint`) enforces the normative ABI-surface rules from
`spec/0000-overview.md` so future changes cannot silently regress them.

- SCENARIO hierarchical public headers: GIVEN the checked-in public headers
  WHEN the architecture gate inspects `include/` THEN the public headers are
  `cat89.h` (core) and the named extensions under `include/cat89/`, and no
  flat `cat89_ext.h` remains.
- SCENARIO exported ABI surface: GIVEN the built static library WHEN the gate
  enumerates its defined global symbols THEN every symbol carries the `cat89_`
  prefix and is declared in a public header (or `cat89_priv.h`), and NO
  test/fixture symbol leaks into the shipped library.
- SCENARIO struct exposure review: GIVEN the public headers WHEN the gate lists
  the concrete `struct cat89_*` definitions THEN the exposed layouts are exactly
  the intentional public ops/allocator/result structs, and core/backends expose
  only opaque handles.
