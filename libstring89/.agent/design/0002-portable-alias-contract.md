# 0002 — portable source contract for mutators

## Decision

Mutating `string89_buf` operations take a source `string89_view` that must
not refer into the destination buffer's own storage. Self-aliasing mutation
is not part of the public contract.

## Context

`string89_priv_overlaps()` classified `src` membership in `[base, base+len)`
through relational pointer comparisons (`<`, `>=`) between potentially
unrelated objects. ISO C89 provides no portable ordering for arbitrary
object pointers, so the helper was nonportable wherever a source could be
external storage. Two designs were considered:

- **Design A (adopted)**: remove self-aliasing from the contract, delete the
  overlap helper and the alias-offset machinery, and copy external sources
  with `memcpy`. Internal movement stays overlap-safe through `memmove`.
- **Design B (rejected)**: carry provenance inside `string89_view`
  (owning-buffer identity plus offset). Rejected: it grows the borrowed
  view, complicates external views, and adds machinery solely to retain a
  convenience behavior.

## Consequences

- `string89_view` stays `{const unsigned char *data; size_t len;}`.
- No production code orders or subtracts pointers that may belong to
  unrelated objects; `scripts/string89-portability-audit.sh` trips on
  reintroduction.
- Callers needing self-append copy to a temporary owning string first.
- Failure atomicity is unchanged: every mutator reserves before moving, so
  ENOMEM leaves the destination bit-for-bit unchanged.
