# Acceptance: coverage, valgrind, and job split

## Must exhibit

- `just coverage` reports clean 100% line and branch coverage of `src/`.
- `just coverage-selftest` proves the gate rejects missing, unexecuted-line,
  and unexecuted-branch reports.
- `just valgrind` runs the fast suite with no errors (or skips cleanly).
- `just fuzz-libfuzzer` runs a bounded campaign when the runtime exists, and
  skips cleanly otherwise.
- `just release` runs check, sanitizers, baseline, coverage, coverage
  self-test, and valgrind.

## Must reject

- Any unexecuted source line or branch, a missing per-source report, or a
  coverage report that only claims coverage.
