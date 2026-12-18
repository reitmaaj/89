# BDD scenarios: conformance corpus and generated suites (Tiers 9, 13, 14, 21)

## SCENARIO C1: portable corpus

GIVEN the checked-in conformance corpus
WHEN `test/conformance/run.sh` runs against an implementation's check tool
THEN every `valid/*.dl` parses as OK, every `invalid/*.dl` fails with the
status named in its `.expect`, and every `canonical/*.dl` writes exactly its
`.out` bytes.

The corpus depends only on the DLX specification and covers documents,
Unicode identifiers, integers, strings, facts, rules, safety, arity, UTF-8
rejections, and comment rejection.

## SCENARIO E1: bounded enumeration

GIVEN every generated small program over two predicates, terms from
variables and constants, arity 0-2, and one- and two-atom bodies
WHEN each is parsed
THEN accepted programs write and reparse to the same canonical bytes, and
rejected programs fail with a documented rejection status.

## SCENARIO M1: one mutation per seed

GIVEN a valid program with exactly one deliberate defect (deleted punctuation,
leading zero, `-0`, bare variable in a fact, unsafe head variable, decomposed
identifier, comment marker, invalid UTF-8, truncated string)
WHEN parsed
THEN the expected status is returned.

## SCENARIO U1: comment regression

GIVEN `#`, `//`, `/*`, `%`, `;`, or `--` outside a string
WHEN parsed
THEN DLX89_ETOKEN, while the same text inside a string is accepted.
