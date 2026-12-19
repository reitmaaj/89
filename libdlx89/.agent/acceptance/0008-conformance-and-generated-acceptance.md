# Acceptance: conformance corpus and generated suites

## Must exhibit

- The corpus has hundreds of cases across valid, invalid, and canonical
  categories and passes end to end.
- Bounded enumeration round-trips every accepted program.
- Each deliberate mutation yields its expected status category.

## Must reject

- Any corpus valid fixture that does not parse, or invalid fixture whose
  status differs from its `.expect`.
- Any canonical fixture whose serialization differs byte-for-byte.
- Comment markers outside strings.
