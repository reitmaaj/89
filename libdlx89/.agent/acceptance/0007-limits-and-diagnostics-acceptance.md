# Acceptance: limits, diagnostics, and API contract

## Must exhibit

- A zeroed `dlx89_limits` imposes no limit.
- `dlx89_limits_default` yields finite caps and ordinary programs parse.
- Each configured limit: at the limit accepts, one past rejects with
  DLX89_ELIMIT.
- Error spans identify the offending variable, byte, or identifier.

## Must reject

- Every over-limit construct with DLX89_ELIMIT (never DLX89_ESYNTAX).
- `dlx89_parse_ex(NULL, ...)`: DLX89_EINVAL.
- NULL data with nonzero size: DLX89_EINVAL.
- A NULL writer or NULL sink callback: DLX89_EINVAL.

## Contract

- On any failure `*out` is NULL and the error status equals the return.
- `dlx89_program_clause_count(NULL)` is 0; `dlx89_program_clause_at` returns
  NULL out of range; `dlx89_program_destroy(NULL)` is a no-op.
- `dlx89_status_name` and `dlx89_status_message` are total over unknown values.
