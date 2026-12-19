# BDD scenarios: differential, fault, fuzz, stress (Tiers 12, 15-19)

## SCENARIO D1: independent reference

GIVEN generated valid and invalid programs
WHEN libdlx89 and the independent Python reference parser both read them
THEN both accept or reject the same inputs and agree on the canonical spelling
of every accepted program.

## SCENARIO F1: allocation failure

GIVEN a program whose successful parse takes N allocations
WHEN allocation k (1 <= k <= N) is made to fail
THEN the parse returns DLX89_ENOMEM, leaves *out NULL, and leaks nothing.

## SCENARIO Z1: arbitrary bytes

GIVEN arbitrary byte input, including malformed UTF-8
WHEN parsed
THEN the library never crashes; any accepted program writes and reparses.

## SCENARIO Z2: mutated valid seeds

GIVEN a valid program with a few random bytes changed
WHEN parsed
THEN it is rejected or accepted, and an accepted result round-trips.

## SCENARIO X1: large workloads

GIVEN tens of thousands of facts or a rule with thousands of body atoms
WHEN parsed
THEN the program has exactly the expected clause and body counts.
