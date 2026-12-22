# Acceptance: differential, fault, fuzz, stress

## Must exhibit

- The Python reference and libdlx89 agree on accept/reject and canonical
  output over the generated corpus.
- Every allocation point can fail without a leak or a crash; each failure is
  DLX89_ENOMEM with `*out == NULL`.
- Random byte input never crashes the reader; accepted inputs round-trip.
- 20,000 facts and a 4,000-atom rule parse with the expected shape.

## Must reject

- Generated invalid programs are rejected with the reference's status class.
- No allocation-failure path returns success or a status other than
  DLX89_ENOMEM.
