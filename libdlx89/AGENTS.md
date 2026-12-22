# libdlx89 — DLX 1 interchange format for strict C89

A green-compliant, strict-C89 library for reading, validating, and canonically
writing **DLX 1**, a textual interchange format for finite positive Datalog.
It owns syntax, lexical representation, structural validity, and canonical
serialization. It performs no evaluation.

## Hard constraints

- **ISO C89 only**, clean under the green baseline for GCC and Clang in both
  C89 and C23 modes, plus the green clang-tidy semantic checks and the
  canonical Allman format (`.clang-format`). Verified via the sibling `green`
  driver (`just green` / `just check`).
- **No evaluation policy**: no negation, functions, arithmetic, aggregates,
  queries, directives, declarations, anonymous variables, or comments.
- **Unicode**: strict UTF-8, `XID_Start`/`XID_Continue` identifiers, and
  reject-non-NFC spelling, all delegated to sibling `libunicode89` (pinned
  Unicode 17.0.0). No locale APIs.
- **Opaque program, borrowed views.** `dlx89_program` is opaque; clauses,
  atoms, and terms are inspected through read-only views whose byte ranges are
  borrowed and valid until `dlx89_program_destroy`.
- **Failure model** (`CONVENTIONS.md` §14, portable status profile): success is
  zero, every failure is negative with a stable explicit value. A NULL
  `dlx89_error *` discards the diagnostic; the library allocates nothing to
  report one. On failure `*out` is NULL.
- Four-space indentation; functional style; worker/controller structure.

## Pipeline

```text
bytes -> UTF-8 layer -> lexer -> parser -> validator -> program -> writer
```

Parsing and structural validation stay separate: `dlx89_parse` performs both,
but the stages are independent modules so diagnostics and tests can target
each.

## Public contract

- `include/dlx89.h` — essentials: status, allocator seam, program model,
  `dlx89_parse`, `dlx89_program_destroy`, `dlx89_write`.
- `include/dlx89/lexer.h` — named extension exposing the token stream.
- `src/dlx89_priv.h` — cross-TU private declarations; never installed.

## `.agent` directory

Keep concept, stories, design, testing (BDD scenarios), and acceptance
documents under `.agent/{concept,stories,design,testing,acceptance}` with
`NNNN-` names. The project must build and run without `.agent`.

## Test-driven development

Every behavior change follows: scenario in `.agent/testing/*.md` -> failing
test -> minimum code -> refactor. Acceptance tests under `.agent/acceptance/*.md`
cover must-exhibit and must-reject behavior. Coverage order: one end-to-end
smoke test first, then unit tests for every pure function and non-trivial
branch, then conformance, differential, generated, fault, stress, and fuzz.

## `just` and `make`

Use `just` for all actions: `just build`, `just headers`, `just smoke`,
`just unit`, `just fault`, `just differential`, `just stress`, `just fuzz`,
`just test`, `just sanitize`, `just coverage`, `just coverage-selftest`,
`just valgrind`, `just fuzz-libfuzzer`, `just examples`, `just green`, `just check`,
`just correctness`, `just robustness`, `just deep`, `just release`,
`just baseline`, `just lint`, `just format`, `just api-convention`,
`just error-convention`, `just doctor`, `just clean`. `make` delegates.

## Git

Keep `main` green. Use short-lived working branches. Do not push without
permission.
