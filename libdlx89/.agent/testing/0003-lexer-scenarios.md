# BDD scenarios: lexer (Tier 3)

The lexer turns validated UTF-8 into tokens: IDENT, INTEGER, STRING, `(`,
`)`, `,`, `.`, `:-`, and EOF. It skips exactly SP, TAB, LF, and CR. It has no
comment handling.

## SCENARIO L1: punctuation and longest match

GIVEN `( ) , .` separated by whitespace
WHEN tokenized
THEN the kinds are LPAREN, RPAREN, COMMA, DOT.

GIVEN `:-`
WHEN tokenized
THEN it is one COLON_DASH token, not `:` then `-`.

GIVEN `:`, `::`, `-`, `->`, `<-`
WHEN tokenized
THEN each is DLX89_ETOKEN.

## SCENARIO L2: whitespace

GIVEN SP, TAB, LF, CR, and CRLF between tokens
WHEN tokenized
THEN they are skipped and no token is produced for them.

GIVEN U+00A0, U+2003, U+2009, U+2028, or U+2029 outside a string
WHEN tokenized
THEN the result is DLX89_ETOKEN.

## SCENARIO L3: identifiers

GIVEN `foo`, `foo1`, `café`, `π`, `祖先`
WHEN tokenized
THEN each is an IDENT whose text is the exact original bytes.

GIVEN a non-NFC identifier
WHEN tokenized
THEN the result is DLX89_ENFC.

## SCENARIO L4: integers

GIVEN `0`, `1`, `42`, `-1`, `-987`
WHEN tokenized
THEN each is an INTEGER with canonical digits and the correct sign.

GIVEN `-0`, `+1`, `00`, `01`, `1_000`, `0x10`, `1.0`, `1e3`, `42x`, `12π`
WHEN tokenized
THEN each is DLX89_EINTEGER, and the malformed run is consumed so the next
token does not begin inside it.

## SCENARIO L5: strings

GIVEN `""`, `"a"`, `"é"`, `"東京"`, `"😀"`
WHEN tokenized
THEN each is a STRING whose decoded bytes equal the UTF-8 of its scalar
sequence.

GIVEN `"\""`, `"\\"`, `"\n"`, `"\r"`, `"\t"`, `"\u{61}"`, `"\u{10ffff}"`
WHEN tokenized
THEN the escapes decode to the intended scalars.

GIVEN an unterminated string, a trailing backslash, an unknown escape, `\u{}`,
`\u{0000000}`, `\u{110000}`, `\u{d800}`, a raw control character, or a raw LF
WHEN tokenized
THEN the result is DLX89_ESTRING.

## SCENARIO L6: comment markers are not lexed

GIVEN `#`, `//`, `/*`, `%`, `--` outside a string
WHEN tokenized
THEN the result is DLX89_ETOKEN (or EINTEGER for `--1`).

GIVEN `"#"`, `"//"`, `"/* */"`
WHEN tokenized
THEN each is a STRING.
