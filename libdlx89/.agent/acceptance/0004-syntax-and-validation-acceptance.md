# Acceptance: syntax and structural validation

## Must exhibit

- Empty and whitespace-only documents are valid.
- Facts and rules are accepted with clause order preserved.
- `dlx89_program_clause_count` and `dlx89_program_clause_at` expose stable,
  read-only views; out-of-range indices return NULL.
- Ground facts expose their constant terms; rule heads and body atoms expose
  predicate bytes, arity, and terms.

## Must reject

- malformed punctuation, missing periods, empty rule bodies, and non-identifier
  predicates: DLX89_ESYNTAX;
- any fact argument that is a variable: DLX89_EFACT, with the offending term
  index;
- any head variable absent from the body: DLX89_EUNSAFE.

On every rejection `*out` is NULL and the error status matches the return
value. Whitespace, clause order, body order, and term order are preserved
exactly.
