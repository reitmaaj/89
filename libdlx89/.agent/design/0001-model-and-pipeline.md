# Design: model and pipeline

## Pipeline

```text
data[0..size)
  -> dlx89_utf8   strict scalar decode + line/column tracking
  -> dlx89_lex    tokens
  -> dlx89_parse  raw AST
  -> dlx89_validate  fact groundness, head safety, limits
  -> dlx89_program   owned, immutable program
  -> dlx89_write  canonical bytes to a sink
```

Stages are separate translation units so tests and diagnostics can target
each. `dlx89_parse` runs the whole reader pipeline and returns only a valid
program.

## Memory

One `dlx89_program` owns everything beneath it: clause array, atom arrays,
term arrays, identifier bytes, decoded string bytes, and integer digit
buffers. `dlx89_program_destroy` releases the whole tree. Allocation flows
through the `dlx89_priv_*` seam so a test build can inject failures at every
point. An optional caller allocator is threaded through as `dlx89_alloc`.

## Model

```text
dlx89_program
  clauses[]         source order preserved

dlx89_clause
  is_rule           0 fact, 1 rule
  head              atom
  body[]            0 for a fact, >= 1 for a rule

dlx89_atom
  predicate         borrowed UTF-8 bytes
  arity
  terms[]           borrowed

dlx89_term
  VARIABLE | STRING | INTEGER
  name              identifier or decoded string bytes
  integer           sign + canonical ASCII digits
```

All byte ranges are borrowed from the program. Predicate and variable identity
is exact Unicode scalar sequence; no folding or normalization is performed
after the NFC validity check.

## Integer representation

Arbitrary precision is represented as a sign plus canonical ASCII digits with
no leading zero, matching the canonical lexical form. No arithmetic is
implemented; consumers convert to their own numeric type.

## Canonical writer

Deterministic, order-preserving, no semantic canonicalization. See
`.agent/design/0002-status-and-limits.md` for failure behaviour and
`.agent/testing/0003-writer-and-roundtrip-scenarios.md` for the exact bytes.

## Unicode

`libunicode89` supplies strict UTF-8, `XID_Start`/`XID_Continue`, and
normalization, pinned to Unicode 17.0.0. `libdlx89` verifies NFC by
normalizing an identifier and comparing bytes; a mismatch is rejected, never
repaired.
