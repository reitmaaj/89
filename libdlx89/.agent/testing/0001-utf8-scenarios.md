# BDD scenarios: UTF-8 and source positions (Tier 1)

The UTF-8 layer is the first stage. It must accept exactly well-formed UTF-8
encoding Unicode scalar values, and it must track source positions in bytes,
lines, and scalar columns.

## SCENARIO U1: every scalar width decodes

GIVEN the document contains only the scalar U+0041
WHEN the UTF-8 cursor decodes it
THEN it consumes one byte and yields U+0041.

GIVEN scalars U+007F, U+0080, U+07FF, U+0800, U+D7FF, U+E000, U+FFFF, U+10000,
U+10FFFF
WHEN each is decoded
THEN each yields the same scalar and consumes 1, 2, 3, or 4 bytes as the
encoding demands.

## SCENARIO U2: malformed sequences are rejected

GIVEN an isolated continuation byte
WHEN the input is validated
THEN validation fails with DLX89_EUTF8 and reports the offending byte offset.

GIVEN an overlong two-, three-, or four-byte sequence, an encoded surrogate, a
value above U+10FFFF, a five- or six-byte form, or a truncated sequence
WHEN the input is validated
THEN validation fails with DLX89_EUTF8 at the first byte of the malformed
sequence.

## SCENARIO U3: malformed bytes never become U+FFFD

GIVEN malformed UTF-8 anywhere in the document
WHEN it is validated
THEN no replacement character is produced and the document is rejected.

## SCENARIO U4: positions count scalars, not bytes

GIVEN the two-byte scalar U+03C0 followed by U+0041
WHEN the cursor advances past both
THEN the column is 2, not 3.

## SCENARIO U5: line handling

GIVEN LF as a line break
WHEN the cursor advances past it
THEN line increases by one and column resets to 0.

GIVEN CRLF as one line break
WHEN the cursor advances past it
THEN line increases by exactly one.

GIVEN a lone CR
WHEN the cursor advances past it
THEN line increases by one.

## SCENARIO U6: valid concatenation

GIVEN any sequence of encoded scalars
WHEN it is validated and decoded in order
THEN the decoded scalar sequence equals the input sequence.
