# BDD scenarios: canonical writer and round-trip (Tiers 10-11)

## SCENARIO W1: canonical spelling

GIVEN a parsed program
WHEN written
THEN `pred(` is immediate, terms are separated by `, `, a rule uses ` :- `,
body atoms are separated by `, `, and every clause ends with `.` and one LF.

Whitespace variants such as `p(  "x"  ).` and `p("\u{78}").` both write as
`p("x").`.

## SCENARIO W2: strings and integers

GIVEN a string containing `"`, `\`, LF, CR, TAB, or a control scalar
WHEN written
THEN those scalars are escaped as `\"`, `\\`, `\n`, `\r`, `\t`, or `\u{hh}`.

GIVEN an integer
WHEN written
THEN no `+`, no leading zero, and no sign on zero are produced.

## SCENARIO W3: order and Unicode

GIVEN clauses, body atoms, and terms in some order
WHEN written
THEN that order is preserved and identifiers are emitted as their original
NFC bytes.

## SCENARIO W4: sink failure

GIVEN a sink whose write callback reports failure
WHEN written
THEN DLX89_EIO is returned.

## SCENARIO W5: single-clause writer

GIVEN one clause view from a parsed program
WHEN `dlx89_write_clause` is called
THEN exactly that clause's canonical bytes are emitted, including the trailing
LF, byte-identical to the corresponding bytes from `dlx89_write` over a
one-clause program.

## SCENARIO R1: round-trip

GIVEN any valid program P
WHEN `text1 = write(parse(P))`, `P2 = parse(text1)`, `text2 = write(P2)`
THEN text1 == text2 and P2 has the same structure as P.
