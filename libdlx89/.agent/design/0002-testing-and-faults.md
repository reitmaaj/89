# Design: testing and allocation failures

## Tiers in this repository

```text
unit            UTF-8, identifiers, lexer, parser, validator, writer
conformance     portable valid/invalid/canonical corpus (test/conformance)
generated       bounded enumeration and one-mutation-per-seed
differential    libdlx89 vs. an independent Python reference parser
fault           one allocation failure injected per allocation point
stress          many facts and a wide rule
fuzz            random bytes and mutated valid seeds
green           C89 ∩ C23, GCC + Clang, clang-tidy semantics, Allman format
sanitize        the fast suite under ASan + UBSan
coverage        100% line and branch coverage over src/
valgrind        the fast suite under memcheck
baseline        strict C89 -Werror over every source and header
```

Job split: `just correctness` (green/lint/tests/audits), `just robustness`
(sanitize/fault/fuzz), `just deep` (differential/stress/generated/coverage/
coverage-selftest/valgrind).

## Allocation seam

Every allocation in the library flows through `dlx89_priv_malloc`,
`dlx89_priv_realloc`, and `dlx89_priv_free`. The production seam is
`src/dlx89_priv_mem.c`. The fault build compiles every source except that file
and links `test/fixtures/fault_mem.c`, which counts calls and fails one
selected call. `just fault` then fails each allocation point in turn.

Because the seam is the single entry point, the fault build injects failures
even though the library stores a caller allocator and calls its callbacks.

## Program ownership

A program is an arena of chunks: clauses, atom arrays, term arrays, identifier
and string bytes, and integer digits all live in chunks linked from the
program. `dlx89_program_destroy` walks the chunk list once. Parser builders
grow by copying into a larger arena chunk, so a partial parse is released by
the same walk and needs no per-builder cleanup.

## Independent oracle

`test/differential/diff.py` is a standalone DLX reader and canonical writer.
It shares no code with the C library. A generated corpus of valid and invalid
programs is fed to both; the suite requires identical accept/reject results
and identical canonical bytes.
