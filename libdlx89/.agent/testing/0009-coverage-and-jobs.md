# BDD scenarios: coverage, valgrind, and job split (Tier 0/release)

## SCENARIO CV1: complete coverage

GIVEN the whole fast suite, the conformance corpus, and the public-allocator
fault test
WHEN run against gcov-instrumented sources
THEN every source line is executed and every branch arm is taken; the gate
fails on any unexecuted line or branch.

## SCENARIO CV2: the gate is not vacuous

GIVEN a synthetic report with a missing file, an unexecuted line, or an
unexecuted branch
WHEN the coverage check runs
THEN it fails; a complete report passes.

## SCENARIO V1: memcheck

GIVEN the fast suite
WHEN run under valgrind memcheck
THEN there are no invalid accesses and no leaks.

## SCENARIO J1: job split

GIVEN `just correctness`, `just robustness`, and `just deep`
WHEN each runs
THEN correctness is green/lint/tests/audits, robustness is
sanitize/fault/fuzz, and deep is differential/stress/generated/coverage/
coverage-selftest/valgrind.
