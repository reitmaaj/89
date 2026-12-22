# Limit-search collection portability

## Representable private collection counts

Given limit-search collections with unsigned long counts and indices,
when a collection grows, the search accepts only representable counts.
A rejected append reports CAT89_NOMEM via the existing collection cleanup
path. Ordinary finite searches retain their numbering, results, ownership,
and single-pass enumeration behavior on each supported data model.
