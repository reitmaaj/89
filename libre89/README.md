# libre89

Formal regular-language recognition and lexical analysis, with runtime
compilation in the style of RE2 and standalone C89 emission in the style
of re2c. The default build depends only on the C standard library.
Optional frontend integration uses the sibling libunicode89 archive.

## Build

    make
    make test
    make clean && make test CC=clang CXX=clang++ CSTD=c89 CXXSTD=c++98
    make clean && make test CC=gcc CXX=g++ CSTD=c23 CXXSTD=c++2c

Use CSTD=c2x on compilers that do not yet recognize the spelling c23.
The target produces build/libre89.a and build/re89c.

## Semantics

Patterns denote languages over Unicode scalar values. Input and pattern
source use UTF-8; offsets and lengths count bytes. NUL is an ordinary
symbol. Invalid UTF-8 cannot participate in an accepted word (prefix
recognition can still return a valid prefix before malformed input).
No implicit normalization, case folding, collation, or grapheme
segmentation occurs; for example, `\u00e9` and `e\u0301` denote distinct
words. A wildcard matches exactly one scalar, not one grapheme cluster.
Character ranges use numerical scalar-value order, and complemented
classes exclude non-scalar values. The
implementation requires eight-bit bytes and an ASCII-compatible C
execution character set.

Supported notation:

| Syntax | Meaning |
| --- | --- |
| literal | singleton |
| empty expression, () | epsilon |
| [] | empty language |
| concatenation | language product |
| a\|b | union |
| a* | Kleene star |
| a+ | positive closure |
| a? | optional |
| a{3} | exactly three repetitions |
| a{2,5} | two through five repetitions, inclusive |
| a{2,} | two or more repetitions |
| a{,5} | zero through five repetitions |
| (a) | grouping |
| [abc], [a-z] | symbol sets |
| [^a-z] | scalar-set complement |
| . | any one Unicode scalar, including newline and NUL |
| backslash followed by n, r, t, 0 | escaped controls |
| backslash followed by xHH, uHHHH, UHHHHHHHH | hexadecimal scalar |

Escape metacharacters to match them literally. Repetition applies to
the preceding atom (literal, class, wildcard or parenthesized expression)
and binds more tightly than concatenation, which binds more tightly than
alternation. Counts are nonnegative decimal integers representable in
`size_t`; leading zeroes are allowed, spaces and signs are not. Zero
repetitions denote epsilon even for the empty language. `{,n}` is short
for `{0,n}`; `{,}`, `{}`, reversed bounds, missing braces, overflow and
stacked quantifiers are errors. Bounds do not alter the compilation
resource limits: expressions that exceed those limits fail to compile.
No captures, assertions, anchors, recursive rules, backreferences,
prioritized alternatives, or semantic actions.

Compile multiple patterns simultaneously. Each result contains one
byte (0 or 1) per pattern, in source order. No implicit priority.
Full recognition accepts only at the end of the supplied word.
Prefix recognition returns the longest accepted prefix, including
epsilon if present. The complete-input lexer excludes zero-length
tokens and returns all matching rule IDs at the longest nonempty prefix.
Whitespace and errors remain caller policy.

## Runtime API

    #include "re89.h"

    re89_pattern rules[] = {{"if", 2}, {"[a-z]+", 6}};
    re89_program *p;
    re89_context *c;
    unsigned char flags[2];
    size_t consumed;

    p = re89_compile(rules, 2, NULL, NULL);
    if (!p) return 1;
    c = re89_context_new(p, RE89_ADAPTIVE, 0);
    if (!c) { re89_program_free(p); return 1; }
    re89_prefix(c, (const unsigned char *)"if(", 3, &consumed, flags);
    /* consumed == 2; flags == {1,1} */
    re89_context_free(c);
    re89_program_free(p);

Program objects are immutable and may be shared across threads.
Contexts and lexers are caller-owned, not shared concurrently.
The program must outlive its contexts and lexers.
Input buffers must contain the advertised length, and output buffers
must hold one byte per rule. Input and result buffers must not overlap.
All execution allocations occur at context/lexer creation.

RE89_NFA uses Thompson simulation. RE89_ADAPTIVE lazily caches DFA
states and transitions, then simulates uncached NFA configurations
when its cache fills. On saturation it resets the cache at most twice per recognition,
then falls back to NFA simulation until reset. Subset lookup uses
open addressing with exact subset equality.
RE89_DFA constructs the complete reachable DFA, then minimizes it
with acceptance-set-preserving Moore refinement. It returns NULL if
its pre-minimization state budget is insufficient. A zero budget
selects the program's default cap (1024 DFA states); the default NFA
state cap is 8192 and the default group depth cap is 128.
These caps count states, not bytes.

Use re89_reset, re89_step, re89_accept and re89_dead for incremental
recognition. A dead context cannot reach any acceptance on further
input. No runtime JIT or external compiler is involved.

## Ahead-of-time compiler

A specification contains named rules; # introduces a comment outside
a pattern. Slash delimiters inside patterns must be escaped.

    KEYWORD = /if/;
    IDENT = /[a-zA-Z_][a-zA-Z_0-9]*/;
    SPACE = /[ \t\r\n]+/;

    build/re89c --name tokens --header build/tokens.h examples/json.re89 -o build/tokens.c
    build/re89c --backend=table --name tokens --header build/tokens.h examples/json.re89 -o build/tokens.c

The generated files expose tokens_match and tokens_prefix and named
rule-ID macros. Both backends produce standalone C89 using the C
standard library only. The direct backend uses native goto transitions
and switch dispatch within states; the table backend uses a byte-class
map and narrow integer transition arrays. Neither emits semantic code.

re89_emit_c exposes the same emitters to runtime library clients.
The declarative specification reader currently belongs to the CLI;
runtime clients submit an array of patterns.

## Lexer

Include re89_lexer.h. re89_lexer_new borrows a complete input buffer and
compiles an eager DFA. re89_lexer_next returns 1 for a token, 0 for EOF,
or -1 for no nonempty match. It reports byte offset, length, and all
accepting rule IDs. It never silently skips input. It memoizes hopeless
(position, state) pairs following the maximal-munch algorithm of
Thomas Reps (1998), giving linear time in input length for a fixed DFA,
with O(input length * DFA states) memo storage. This is not a streaming
lexer; unrestricted token languages can require unbounded lookahead.

## Implementation and verification

The shared compiler parses a normalized six-constructor regex AST,
lowering counted repetitions into concatenation, union, epsilon and
closure. Powers use shared AST subexpressions constructed by repeated
squaring; automaton lowering still expands independent occurrences under
the state budget. No new runtime or generated-code instructions result.
The compiler lowers the AST with an explicit work stack into UTF-8
byte-range Thompson fragments. Determinization partitions bytes
into equivalent transition classes, and minimization preserves all
acceptance labels. Subset construction can require exponentially many
states. The adaptive runtime avoids unbounded DFA construction.

Tests compare NFA, adaptive execution under two cache budgets, eager
minimized DFA and both generated C backends. They also check an
independent ASCII oracle, UTF-8 boundary cases, invalid patterns,
compilation limits, maximal-munch adversarial input and C++ linkage.

An independent Brzozowski-derivative test enumerates small expression
trees and binary words, checking full and prefix recognition across
NFA, two lazy-cache budgets and eager DFA. Private invariants check
reachability, minimality by table filling, cache resets, fallback and
the entire Unicode code point range.

    make test-private
    make test-derivatives

The modules in src/ separate regex parsing/compilation, runtime,
emission and tokenization. Remaining limitations include a state
rather than byte budget, Moore rather than Hopcroft minimization,
a CLI-only named specification frontend, and no generated incremental
ABI. Generated match/prefix code remains dependency-free.

## Optional libunicode89 integration

    make -C ../libunicode89
    make clean
    make test WITH_UNICODE89=1 UNICODE89_DIR=../libunicode89

This selects libunicode89 for scalar validation, pattern decoding and
scalar encoding during compilation. Execution remains byte-oriented.
The default build uses a self-contained implementation with the same
scalar semantics. The generated source has no Unicode-library
dependency.

## Parser composition

    make -C ../libell189
    make -C ../libvppg89
    make -C ../libfloyd89
    make integration-test

The optional examples in examples/integration exercise real sibling
library APIs:

* libell189: reinterpret an eager productive DFA as a scannerless
  one-network grammar, without tokenization. The abstract alphabet
  consists of byte equivalence classes. The initial state is cloned
  as a dedicated network entry where necessary. This demonstrates
  composition for a single nonempty regular language, not a general
  transformation of scalar-oriented multi-network grammars.
* libvppg89: maximal-munch lexing into call, return and internal tokens
  for a nested-word grammar. Whitespace removal is application policy.
* libfloyd89: maximal-munch lexing of multi-digit numbers and operators
  for arithmetic precedence parsing.

The optional re89_dfa.h interface returns a borrowed immutable view
of a minimized eager DFA. Only eager contexts supply stable state IDs.
The sibling libraries themselves acquire no mandatory dependencies.

## Benchmarks

    make benchmark
    make benchmark-re2c     # requires re2c
    make benchmark-re2      # requires RE2 development package and pkg-config
    make benchmark ROUNDS=1000000

All benchmark engines recognize the same ASCII language over the same
mixed accepted/rejected corpus. The runtime modes and generated code
share a C harness; RE2 uses its native C++ API. Output includes CPU
time, input MB/s and selected compile costs. The reported throughput
counts complete supplied input, including rejected suffixes that an
engine need not read. This is a smoke benchmark, not a comprehensive
performance claim.

CI configuration and all test targets are supplied, but successful
execution must be verified before treating the implementation as green.

## References

* Ken Thompson, Programming Techniques: Regular Expression Search
  Algorithm, CACM 11(6), 1968.
* Thomas Reps, Maximal-Munch Tokenization in Linear Time, TOPLAS
  20(2), 1998.
* https://re2c.org/
* https://github.com/google/re2
