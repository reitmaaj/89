# BDD scenarios: implementation limits and diagnostics (Tiers 17, 20, 24)

## SCENARIO L1: zero means no limit

GIVEN a zeroed dlx89_limits
WHEN a valid program is parsed with those limits
THEN DLX89_OK is returned regardless of size.

## SCENARIO L2: each limit is enforced

GIVEN a limit set just below the size of some construct
WHEN the program is parsed
THEN DLX89_ELIMIT is returned, not DLX89_ESYNTAX.

For each of: input bytes, identifier bytes, string bytes, integer digits,
arity, clauses, body atoms, and total terms:

GIVEN the construct is exactly at the limit
WHEN parsed
THEN DLX89_OK.

GIVEN the construct is one past the limit
WHEN parsed
THEN DLX89_ELIMIT.

## SCENARIO L3: defaults are finite and generous

GIVEN dlx89_limits_default
WHEN a small ordinary program is parsed with dlx89_parse_ex
THEN DLX89_OK.

## SCENARIO D1: diagnostics carry a source span

GIVEN a non-ground fact `person(x).`
WHEN parse fails
THEN the error span points at the variable `x`, not the whole clause.

GIVEN `p(x) :- q(y).`
WHEN parse fails
THEN the error span points at the head variable `x`.

GIVEN malformed UTF-8
WHEN parse fails
THEN the error span points at the offending byte.

GIVEN a non-NFC identifier
WHEN parse fails
THEN the error status is DLX89_ENFC and the span covers the identifier.

## SCENARIO A1: API contract

GIVEN NULL output, NULL data with nonzero size, or a NULL sink
WHEN the operation runs
THEN DLX89_EINVAL is returned and no output is written.

GIVEN zero-length input
WHEN parsed
THEN DLX89_OK and an empty program.

GIVEN an out-of-range clause index or a NULL program
WHEN a view is requested
THEN NULL is returned; destroying NULL is a no-op.

GIVEN an unknown integer status
WHEN dlx89_status_name/message is called
THEN a defined fallback is returned.
