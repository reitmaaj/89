# PMR89 text v1

This optional extension defines UTF-8 notation for the essentials model in
`pmr89-spec.md`. It introduces neither new rewrite semantics nor execution
policy. The core header, core archive and core tests remain independently
usable without text dependencies.

## Grammar

```
document  = { statement } ;
statement = atom "." | multiset "->" multiset "." ;
multiset  = [ atom { "," atom } ] ;
atom      = identifier "(" [ term { "," term } ] ")" ;
term      = identifier | string | integer ;
integer   = [ "+" | "-" ] digit { digit } ;
digit     = "0" | "1" | "2" | "3" | "4" | "5" | "6" | "7" | "8" | "9" ;
```

Whitespace outside tokens consists of U+0020, U+0009, U+000A and U+000D.
Whitespace may separate tokens but not occur within an identifier, integer,
escape or the arrow. There are no comments, BOM, rule labels or keywords.
Source must be valid UTF-8 in its entirety, including after a syntax error.

Identifiers follow UAX #31 XID_Start/XID_Continue as implemented by the linked
libunicode89 version. Identifiers compare by their NFC-normalized UTF-8 bytes,
case sensitively. The first scalar must satisfy XID_Start (no independent
underscore exception). A predicate name is an identifier. An identifier in
term position denotes a variable; there is no capitalization convention.

String literals use double quotes and JSON escapes `\"`, `\\`, `\/`, `\b`,
`\f`, `\n`, `\r`, `\t`, `\uXXXX`. Hex digits are case insensitive. A high
UTF-16 surrogate escape must be followed immediately by a low surrogate
escape; isolated surrogates, unknown escapes and unescaped U+0000..U+001F are
rejected. Strings denote exact scalar sequences, including embedded U+0000;
there is no normalization or NUL-termination requirement.

Integers denote arbitrary-precision signed decimal values. Their canonical
spelling drops leading `+`, leading zeros, and any sign on zero. Integer
values and strings occupy disjoint constant kinds: `42` and `"42"` differ.
No conversion to a machine integer or arithmetic operation applies.

## Interpretation

A standalone atom must contain no variables. All such atoms contribute one
occurrence to the document's initial multiset. The document may interleave
facts and rules; parsing preserves rule order but not interleaving. Repeated
identical facts accumulate counts; repeated rule-side atoms remain repeated
occurrences. A comma-separated left side without an arrow is invalid.

A rule has zero or more atoms on each side. Each variable is local to one
rule, numbered in first textual occurrence on the left. Every right-side
variable must occur on the left, so creation rules cannot create fresh
entities. `-> .` is a valid no-op rule. `p() -> .` consumes one nullary fact;
`-> p().` produces one. Rules do not fire on parsing. Core matching and apply
remain the only transition mechanisms.

Each caller-owned symbol namespace interns predicates by (NFC name, arity)
and constants by (kind, canonical spelling). IDs begin at zero in each table,
are allocated on first occurrence and never renumber on successful parses.
Predicates use unsigned long IDs; constants use nonnegative long IDs; variables
use negative long IDs (`-1` for the first variable). Interning fails if the
ID is not representable. Values from different namespaces must not be mixed
unless the caller has established their ID correspondence. Separate documents
can be matched or combined directly if parsed into the same namespace.
There is no global symbol table.

## Ownership and errors

`pmr89_text_symbols_new` and `pmr89_text_parse` leave the output pointer
unchanged on non-OK. A successful parse returns a separately owned document
containing the initial state and rules. Accessors return immutable borrowed
views; they require valid, nonnull arguments. The source bytes may be released
immediately after the parse. Free the document with `pmr89_text_document_free`;
free the namespace separately. Destroy functions accept NULL. Document state
and rules remain usable with the numerical core after namespace destruction,
but their textual names can no longer be recovered through that namespace.
Core-created successor states can outlive the parsed document.

Parsing into a namespace appends interned symbols only upon overall success:
any failure rolls back every newly added predicate and constant, including
those from earlier successful statements in the failed input. Private capacity
may grow; observable IDs and prior names do not change. Concurrent operations
on the same namespace require external synchronization if any parse or
namespace destruction occurs. Independently owned namespaces can be used
concurrently. Printing does not mutate the namespace.

`PMR89_EUTF8` rejects malformed UTF-8, `PMR89_ESYNTAX` rejects lexical or
grammatical errors, `PMR89_ERULE` rejects nonground facts and unbound variables,
`PMR89_ENOMEM` reports allocation failure, `PMR89_EOVERFLOW` reports
unrepresentable sizes or IDs, `PMR89_EINTERNAL` reports a violated dependency
contract. `PMR89_EINVAL` rejects representable invalid arguments. Existing core
status values do not change. The optional diagnostic receives the status,
zero-based half-open byte range, one-based line and byte column, and static
ASCII code and message. A point diagnostic may have equal offsets; UTF-8
errors identify the first invalid sequence's starting byte. LF advances the
line; CR and tabs each occupy one byte column. Success reports the EOF position
and code `ok`. No operation gives `errno` public meaning.

## Canonical printer

The printer returns an owned, length-delimited UTF-8 `string89`. The output
must initially equal the empty initialized representation `{NULL, 0}`. On any
failure it remains unchanged. Release successful output via
`string89_free(&out, NULL)`.

Every fact prints as a single atom followed by `.\n`, repeated once per
multiplicity. Distinct facts are sorted by unsigned-byte lexicographic order of
their rendered atom lines, independent of symbol IDs and input order. Integer
spellings are canonical; identifiers use their NFC spelling; strings escape
quotes, backslash and C0 controls (short JSON escapes where available, lowercase
`\u00xx` otherwise). Other scalars print directly as UTF-8. Rule sides preserve
stored order, separate atoms and terms with `, `, and print a space on each
nonempty left side before `->` and one space after `->`. Variables are renamed
`V0`, `V1`, ... by first occurrence on the left, independently of numeric
variable IDs. Every rule ends in `.\n`. A document prints facts first, a blank
line if both facts and rules exist, then rules in document order. An empty
state or document prints an empty string. No terminating NUL is promised.

The caller must use the namespace corresponding to the numeric IDs. An
unrecognized predicate/constant, or an atom whose arity disagrees with that
predicate ID, returns `PMR89_EINVAL`. The printer rejects invalid variable
references or missing left-side variables with `PMR89_ERULE`. It cannot detect
when an unrelated namespace happens to contain valid but different names for
the same numeric IDs.

For any successfully parsed document `D`, parsing its printed form in a fresh
namespace yields an equivalent PMR document modulo symbol renumbering, variable
alpha-renaming and fact order. Printing that result yields identical bytes.
This is not a source-preserving formatter: original whitespace, integer
spelling, variable names and fact/rule interleaving are not retained.

## Implementation bounds and dependencies

Lexical decoding and NFC normalization use libunicode89. String ownership,
comparison and incremental construction use libstring89. No duplicate Unicode
codec or identifier tables are included. Symbol lookup uses a simple linear
scan initially. Parsing uses iteration over a fixed-depth grammar (no recursive
term trees) and checked dynamically sized vectors. There are no hard-coded
arity or document-length limits; limits derive from the representation,
dependency normalization workspace, and available memory. Printing materializes
output and costs space proportional to printed byte length including repeated
facts; a checked size preflight rejects overflow before expansion. Canonical
fact sorting requires storage proportional to distinct rendered facts. A
streaming printer and multiplicity syntax remain out of scope.
