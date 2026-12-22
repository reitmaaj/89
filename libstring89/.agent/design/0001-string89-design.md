# 0001 — libstring89 design

## Types

```c
typedef struct string89_view { const unsigned char *data; size_t len; } string89_view;
typedef struct string89      { unsigned char *data;       size_t len; } string89;
typedef struct string89_buf  { unsigned char *data;       size_t len; size_t cap; } string89_buf;
```

`string89_view` is borrowed. `string89` and `string89_buf` own their `data` block,
allocated through the caller-supplied allocator; `string89_buf` additionally
tracks allocated capacity. No value stores its allocator.

Empty representation: `data == NULL, len == 0` (and `cap == 0` for a buffer);
constructing an empty value performs no allocation.

## Allocator

```c
typedef void *(*string89_malloc_fn)(void *ctx, size_t size);
typedef void *(*string89_realloc_fn)(void *ctx, void *ptr, size_t size);
typedef void (*string89_free_fn)(void *ctx, void *ptr);
typedef struct string89_alloc { void *ctx; string89_malloc_fn malloc_fn; string89_realloc_fn realloc_fn; string89_free_fn free_fn; } string89_alloc;
```

A NULL `string89_alloc *` selects the C library `malloc`/`realloc`/`free`. The
allocator is passed per call and never stored. The allocator used for
destruction MUST match the allocator used for allocation. Realloc failure
leaves the original block owned by the value; the value is unchanged.

## Status codes

`string89_status` is an enum with `STRING89_OK == 0` and negative errors:

| Code | Meaning |
|---|---|
| `STRING89_EINVAL` | invalid argument (NULL data with nonzero length, non-scalar code point, `take` into a non-empty destination) |
| `STRING89_ENOMEM` | allocator returned NULL |
| `STRING89_EUTF8` | input is not well-formed UTF-8 |
| `STRING89_ERANGE` | byte range is out of bounds, or size arithmetic would overflow |
| `STRING89_EBOUND` | an offset or range end does not lie on a scalar boundary |

`STRING89_NPOS` is `(size_t)-1`, the "not found" offset.

## Module map

| File | Responsibility |
|---|---|
| `src/alloc.c` | allocator resolution, checked add/mul, growth policy |
| `src/view.c` | validation, boundaries, subviews, equality, ordering, search |
| `src/string.c` | owning finalization, copy, free |
| `src/buf.c` | builder lifecycle, reserve, set, append, insert, erase, replace, code-point insertion, take |

`src/string89_priv.h` declares the checked helpers shared by the modules
and by white-box tests.

## Invariants

1. `string89_view`, `string89`, and `string89_buf` contain well-formed scalar UTF-8.
2. `len` always counts bytes.
3. Embedded zero bytes carry no special meaning.
4. No terminator guarantee exists.
5. A successful mutation preserves UTF-8 validity.
6. A failed mutation leaves the destination bit-for-bit unchanged.
7. Editing can occur only at Unicode scalar boundaries.
8. No operation implicitly normalizes text.
9. Equality compares exact UTF-8 bytes.
10. `libstring89` contains no Unicode tables and no duplicate decoder.
11. All Unicode semantics come from `libunicode89`.
12. Owning strings use the allocator supplied by their owner.
13. `string89_take()` transfers ownership without copying or allocating.
14. A borrowed view remains valid only while the backing storage remains
    unchanged and alive.

## Validation boundary

`string89_view_init(out, data, len)`:

- `data == NULL && len == 0` -> empty view, `STRING89_OK`;
- `data == NULL && len != 0` -> `STRING89_EINVAL`, `*out` unchanged;
- `unicode89_utf8_valid(data, len) == 0` -> `STRING89_EUTF8`, `*out` unchanged;
- otherwise `STRING89_OK` with `{data, len}`.

A view fabricated directly by a caller is the caller's responsibility; the
library assumes every `string89_view` it receives is validated.

## Offsets and boundaries

`string89_view_is_boundary` returns 1 for offset 0 and offset `len`, and for
`0 < offset < len` delegates to `unicode89_utf8_prev` (which reports whether the
offset lies on a scalar boundary). Out-of-range offsets return 0 and read no
memory.

Range checks precede boundary checks. For a mutator, an out-of-bounds byte
range is `STRING89_ERANGE`; a range that is in bounds but not on scalar
boundaries is `STRING89_EBOUND`. A zero-length range at a boundary is legal; a
zero-length range inside a scalar is `STRING89_EBOUND`.

## Mutation guarantees

Every fallible mutator validates arguments and computes the required size
before any destructive movement, and performs allocation before mutation.
Failure leaves the destination bit-for-bit semantically unchanged for
`ENOMEM`, `EUTF8`, `ERANGE`, `EBOUND`, and `EINVAL`.

## Aliasing

A source view passed to a mutating `string89_buf` operation must not refer
into the destination buffer's own storage; the public header states this
precondition and violating it gives undefined behavior. The library performs
no overlap classification and no pointer ordering: with the source
guaranteed external, `memcpy` is correct for every source copy.

Internal movement within the destination buffer (the tail shift in `insert`,
`erase`, and `replace`) uses `memmove` and remains overlap-safe.

Callers that need self-appending copy the buffer into a temporary `string89`
first, making the cost of aliasing explicit instead of hidden in provenance
machinery inside `string89_view`.

## Growth

`string89_buf_reserve(s, alloc, capacity)` ensures `cap >= capacity`; it never
shrinks and never changes bytes or `len`. Growth starts at a small constant
and doubles until the request fits, with overflow checks; a request that
cannot be represented returns `STRING89_ERANGE` without calling the allocator.
The exact growth sequence is private.

## Lifecycle contracts

- `string89_init` / `string89_buf_init`: `{NULL, 0}` / `{NULL, 0, 0}`.
- `string89_buf_clear`: `len = 0`, allocation retained.
- `string89_buf_free` / `string89_free`: release the block and reset to the empty
  representation; repeated calls are safe.
- `string89_take(out, src)`: `out` must be an initialized empty string; transfers
  `src`'s block and length to `out`, then resets `src` to `{NULL, 0, 0}`.
  Performs no allocation, no copy, and no allocator call.

## Non-behavior

No normalization, case folding, collation, grapheme segmentation, locale
dependence, or NUL-terminated-string assumption. `scripts/string89-audit.sh`
enforces the absence of a Unicode codec and of `strlen`-family APIs in `src/`.
