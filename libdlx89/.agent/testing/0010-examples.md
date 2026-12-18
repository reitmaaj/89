# BDD scenarios: graded examples

## SCENARIO E1: a graded showcase

GIVEN 50 DLX documents ordered from one nullary fact to a large multi-feature
program
WHEN `just examples` runs
THEN every example parses, its canonical spelling matches the checked-in
`.canon` file, and writing the canonical form again is idempotent.

## SCENARIO E2: features are represented

GIVEN the example set
WHEN scanned by tier
THEN tiers 1-2 show atomic facts and first rules, tiers 3-4 transitive and
mutual recursion, tier 5 predicate/variable/arity identity, tier 6 Unicode and
string escapes, tier 7 arbitrary-precision integers, tier 8 scale and wide
bodies, tiers 9-10 realistic and combined programs.

## SCENARIO E3: no comments

GIVEN every example
WHEN parsed
THEN it contains no comment syntax (DLX 1 forbids comments); all prose lives
in `examples/README`.
