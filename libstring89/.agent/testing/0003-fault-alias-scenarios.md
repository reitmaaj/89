# 0003 — fault, alias, and model scenarios

## Allocation failure

SCENARIO exhaustive injected allocation failure
  GIVEN a deterministic fault allocator that fails the Nth allocation
  WHEN each allocating API is called with N = 1, 2, 3, ... until the call
    succeeds with no injected failure
  THEN every failing call returns `STRING89_ENOMEM`, leaves logical content,
    `len`, and `cap` unchanged, owns the original allocation exactly once,
    and leaks nothing

SCENARIO take performs no allocation
  GIVEN a buffer with content
  WHEN `string89_take` is called with the fault allocator armed to fail
  THEN the call succeeds and the allocator call counters do not change

## Source/destination separation

SCENARIO external source mutation
  GIVEN a destination buffer allocated through allocator A and a source
    view whose backing block was allocated independently through allocator B
  WHEN set, append, insert, and replace are each applied with spare capacity
    and once forcing reallocation
  THEN the operation succeeds, the destination matches the reference model
    and remains valid UTF-8, the source bytes are unchanged, both allocators
    report no leaked blocks, and neither reports a bad free

SCENARIO self-aliasing is outside the contract
  GIVEN the mutable-string section of the public header
  WHEN a source view derived from the destination buffer's own storage is
    passed to set, append, insert, or replace
  THEN the contract does not promise any defined result, and no test
    exercises the case

SCENARIO internal movement remains overlap-safe
  GIVEN a buffer
  WHEN erase and replace move the tail of the destination within the same
    block
  THEN the result matches the reference model without reading or writing
    outside the block

## Checked arithmetic

SCENARIO overflow paths
  GIVEN crafted lengths and offsets near `SIZE_MAX`
  WHEN length addition, offset plus length, capacity growth multiplication,
    and allocation size computation overflow
  THEN the result is `STRING89_ERANGE`, no allocator call occurs, and no state
    changes

## Reference model

SCENARIO valid operation sequences
  GIVEN a reference model of a growable byte string and a deterministic seed
  WHEN random `set`, `append`, `append_cp`, `insert`, `insert_cp`, `erase`,
    `replace`, `clear`, `reserve`, and `take` operations are applied to both
    the model and a real buffer
  THEN after every operation the bytes and length match, the buffer validates
    under `libunicode89`, and `len <= cap`

SCENARIO invalid operation sequences
  GIVEN random operations that choose continuation-byte offsets, oversized
    lengths, `SIZE_MAX`-derived ranges, invalid scalars, and forced allocation
    failures
  WHEN the operation is applied
  THEN the expected error class is returned and the buffer is bit-for-bit
    unchanged

SCENARIO metamorphic identities
  GIVEN generated strings and boundaries
  WHEN the identities `append(a, empty) == a`, `insert(a, i, empty) == a`,
    `erase(a, i, 0) == a`, `replace(a, i, 0, x) == insert(a, i, x)`,
    `replace(a, i, n, empty) == erase(a, i, n)`,
    `set(a, copy(a)) == a`, `sub(a, 0, len(a)) == a`, `find(a, a, 0) == 0`,
    and `find(a, empty, i) == i` are exercised
  THEN each identity holds

## Non-behavior

SCENARIO no normalization or case folding
  GIVEN U+00E9 vs U+0065 U+0301, A vs a, and ss vs U+00DF
  WHEN equality, ordering, search, copy, append, set, and take are exercised
  THEN no pair is silently transformed or made equal

SCENARIO grapheme boundaries are not imposed
  GIVEN e + COMBINING ACUTE, emoji + variation selector, a regional-indicator
    pair, and a ZWJ emoji sequence
  WHEN editing at a scalar boundary inside the cluster is requested
  THEN the operation succeeds, proving scalar safety without grapheme policy

## Embedded NUL

SCENARIO NUL corpus
  GIVEN `"\0"`, `"a\0b"`, `"\0a"`, `"a\0"`, `"\0\0"`, and `"€\0𐍈"`
  WHEN every public API is exercised
  THEN no operation truncates, drops, or reorders bytes, and no NUL-string
    assumption is observable
