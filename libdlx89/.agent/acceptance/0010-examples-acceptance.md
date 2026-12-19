# Acceptance: graded examples

## Must exhibit

- Exactly 50 `examples/NNNN-*.dl` files, each paired with `NNNN-*.canon`.
- Every example parses as DLX89_OK.
- `check write` output equals the `.canon` file byte for byte, and re-writing
  the canonical form reproduces it.
- `examples/README` documents each example and its tier.

## Must reject

- Any example that fails to parse, whose canonical bytes differ, or whose
  canonical form is not idempotent.
- Any comment marker in an example.
