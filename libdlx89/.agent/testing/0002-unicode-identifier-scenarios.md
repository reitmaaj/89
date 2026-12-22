# BDD scenarios: Unicode identifiers (Tier 2)

An identifier begins with an `XID_Start` scalar and continues with
`XID_Continue` scalars. Its bytes MUST already be in NFC; a non-NFC spelling is
rejected, never repaired. Comparison is exact scalar equality: no case folding,
no locale collation, no confusable folding.

## SCENARIO I1: XID_Start accepts letters from many scripts

GIVEN ASCII `a`, Greek `π`, Cyrillic `р`, Devanagari `क`, CJK `祖`, Hangul `각`
WHEN each is tested as an identifier-start scalar
THEN each is accepted.

## SCENARIO I2: non-start scalars are rejected

GIVEN ASCII digit `1`, underscore `_`, hyphen `-`, space, emoji U+1F600, or
combining acute U+0301 with no base
WHEN each is tested as an identifier-start scalar
THEN each is rejected.

## SCENARIO I3: XID_Continue admits digits, marks, and connector characters

GIVEN `a1`, `π2`, `祖2`, and `a` followed by combining acute U+0301
WHEN each scalar after the first is tested as continue
THEN digits, letters, and combining marks are accepted.

## SCENARIO I4: NFC identifiers pass

GIVEN `abc`, composed `café` (U+00E9), `Ελλάδα`, and `祖先`
WHEN each is checked for NFC
THEN each is accepted.

## SCENARIO I5: non-NFC identifiers are rejected

GIVEN `e` + U+0301 (decomposed é), `A` + U+030A (decomposed Å), or a
deliberately non-canonical combining-mark order
WHEN each identifier is checked
THEN each is rejected with DLX89_ENFC and the input bytes are unchanged.

## SCENARIO I6: recognized confusables stay distinct

GIVEN Latin `a` and Cyrillic `а`, Latin `o`, Greek `ο`, and Cyrillic `о`
WHEN their bytes are compared
THEN they are pairwise unequal; no folding occurs.

## SCENARIO I7: pinned Unicode version

GIVEN the pinned Unicode data version
WHEN the library is built
THEN it reports "17.0.0", and representative XID_Start, XID_Continue, and
NFC/non-NFC code points keep their pinned classification. A change in the
sibling libunicode89 tables must fail these tests rather than silently
redefine DLX.
