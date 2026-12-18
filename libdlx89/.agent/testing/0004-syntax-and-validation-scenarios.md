# BDD scenarios: syntax and structural validation (Tiers 4-9)

## SCENARIO S1: documents and clauses

GIVEN an empty document, blank lines, or a sequence of facts and rules
WHEN parsed
THEN the document is accepted and clause order is preserved.

GIVEN `p(x)` with no final period, `p(x) :-`, `p(x) :- .`, `p(x) :- q(x)`,
`p(x) :- , q(x).`, `p(x) :- q(x),.`, `"p"(x).`, or `42(x).`
WHEN parsed
THEN DLX89_ESYNTAX is returned.

## SCENARIO S2: fact groundness

GIVEN `ready().`, `person("alice").`, `number(-42).`
WHEN parsed
THEN DLX89_OK.

GIVEN `person(x).`, `pair("alice", y).`, or `p(x, "x").`
WHEN parsed
THEN DLX89_EFACT is returned at the offending term.

## SCENARIO S3: rule head safety

GIVEN `p(x) :- q(x).`, `p(x) :- q(x, y).`, `p() :- q().`,
`p("fixed") :- q(y).`
WHEN parsed
THEN DLX89_OK.

GIVEN `p(x) :- q().`, `p(x) :- q(y).`, or `p(x, y) :- q(x).`
WHEN parsed
THEN DLX89_EUNSAFE is returned.

## SCENARIO S4: no-sigil identity

GIVEN `p(p) :- q(p).`
WHEN parsed
THEN `p/1` is the head predicate, the head argument is variable `p`, and the
body predicate is `q/1` with the same variable `p`.

## SCENARIO S5: predicate identity is name plus arity

GIVEN `p().`, `p("x").`, `p("x", "y").`, and `r(x) :- p(), p(x), p(x, x).`
WHEN parsed
THEN the heads are `p/0`, `p/1`, `p/2`, and `r/1`, and the body atoms have
arities 0, 1, and 2.

## SCENARIO S6: integer values

GIVEN `n(-42).`
WHEN parsed
THEN the head has an INTEGER term with negative set and digits `42`.
