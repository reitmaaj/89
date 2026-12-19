# Acceptance: UTF-8 and positions

## Must exhibit

- U+0000, U+0001, U+007F, U+0080, U+07FF, U+0800, U+D7FF, U+E000, U+FFFF,
  U+10000, U+10FFFF each validate and decode with the correct byte count.
- `dlx89_utf8_scan` returns DLX89_OK for every well-formed concatenation.
- The cursor's column counts scalars; byte counts bytes.
- LF, CRLF, and lone CR each advance the line exactly once.

## Must reject

- isolated continuation bytes;
- missing or invalid continuation bytes;
- overlong 2-, 3-, and 4-byte sequences;
- UTF-8-encoded surrogates U+D800..U+DFFF;
- scalars above U+10FFFF;
- obsolete five- and six-byte forms;
- truncation after any prefix of a multibyte sequence.

Every rejection returns DLX89_EUTF8 and sets the bad byte to the first byte of
the malformed sequence. Truncation points at the lead byte of the incomplete
sequence. No malformed input is ever replaced with U+FFFD.

## Interface contract

- `dlx89_utf8_scan(NULL, 0, &bad)` is DLX89_OK.
- `dlx89_utf8_scan(NULL, n>0, &bad)` is DLX89_EINVAL (no bytes to read).
- The cursor `next`/`peek` return 1 for a scalar, 0 at end of input, and -1 for
  malformed bytes.
