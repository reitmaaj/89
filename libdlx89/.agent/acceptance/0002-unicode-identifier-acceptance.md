# Acceptance: Unicode identifiers

## Must exhibit

- `dlx89_unicode_xid_start` is true for representative letters of Latin,
  Greek, Cyrillic, Devanagari, CJK, and Hangul.
- `dlx89_unicode_xid_continue` is true for those letters, ASCII digits, and
  combining marks such as U+0301.
- `dlx89_unicode_check_nfc` returns DLX89_OK for `abc`, composed `café`
  (U+00E9), `Ελλάδα`, and `祖先`.

## Must reject

- `dlx89_unicode_xid_start` for ASCII digits, `_`, `-`, space, emoji
  U+1F600, and combining acute U+0301.
- `dlx89_unicode_check_nfc` with DLX89_ENFC for `e` + U+0301, `A` + U+030A,
  and non-canonical combining-mark order.

The NFC check never rewrites its input; a rejected identifier keeps its exact
original bytes. `NULL` bytes with zero length is DLX89_OK; `NULL` with nonzero
length is DLX89_EINVAL. Allocation failure is DLX89_ENOMEM.
