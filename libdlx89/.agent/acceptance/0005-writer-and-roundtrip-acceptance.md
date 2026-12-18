# Acceptance: writer and round-trip

## Must exhibit

- Canonical bytes for `ready().`, `p(x) :- q(x).`, and
  `p(x, "a", -42) :- q(x), r("beta").`
- `p("\u{78}").` and `p("x").` render to the same bytes.
- Clause, body, and term order are preserved.
- Strings escape `"`, `\`, LF, CR, TAB, and other control scalars; all other
  scalars are emitted as raw UTF-8.
- For every valid program, `write` is idempotent under reparse.
- `dlx89_write_clause` renders one clause (fact or rule) with the same bytes as
  `dlx89_write` on a one-clause program, including the trailing LF.

## Must reject

- `dlx89_write(NULL, sink, error)` and a NULL sink or NULL write callback:
  DLX89_EINVAL.
- `dlx89_write_clause(NULL, sink, error)` and a NULL sink or NULL write
  callback: DLX89_EINVAL.
- a sink callback returning nonzero: DLX89_EIO, and the failure propagates
  immediately.
