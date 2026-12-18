# Acceptance: lexer

## Must exhibit

- `(` `)` `,` `.` and `:-` tokenize to their kinds; `:-` is one token.
- SP, TAB, LF, CR, and CRLF are skipped; no whitespace token exists.
- IDENT text is the exact original UTF-8 bytes.
- INTEGER stores canonical ASCII digits (no leading zero) plus a sign; `0`
  is positive.
- STRING text is the decoded Unicode scalar sequence as UTF-8.
- `"\u{61}"` decodes to `a`; `"\u{10ffff}"` decodes to U+10FFFF.
- EOF is returned after the final token.

## Must reject

- `:` `::` `-` `->` `<-` `#` `//` `/*` `%`, and non-syntactic Unicode
  whitespace: DLX89_ETOKEN.
- non-NFC identifier: DLX89_ENFC.
- `-0` `+1` `00` `01` `1_000` `0x10` `1.0` `1e3` `42x` `12π`: DLX89_EINTEGER.
- unterminated string, trailing backslash, unknown escape, malformed `\u{...}`,
  raw control byte, raw LF/CR/TAB inside a string: DLX89_ESTRING.
- invalid UTF-8: DLX89_EUTF8, reported at the offending byte.

## Contract

- `dlx89_lex_next` returns DLX89_OK with kind EOF at end of input; after a
  lexical error it keeps returning the same failure.
- `dlx89_lex_text` returns NULL for punctuation and EOF.
- On failure the offending token span covers the malformed run.
