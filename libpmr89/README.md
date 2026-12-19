# libpmr89

Minimal parameterized multiset rewriting in strict ISO C89. The core requires
only the C standard library; optional text support uses sibling libraries.

A state is a finite multiset of ground relational atoms. A rule is a pair of
multisets of atoms, potentially containing variables. The library enumerates
admissible substitutions and applies chosen instances. It does not choose
instances or run a simulation loop. Text interpretation belongs to the optional
text extension.

For state `S`, rule `L -> R`, and substitution `t`:

```
S -> S - L(t) + R(t)    iff    L(t) <= S
```

A batch uses the same law with summed left and right sides. Every consumption
must be available before the batch; production never enables another member of
the same batch.

## Build

```
just build
just test
just examples
./build/adventure
```

The archive is `build/libpmr89.a`, with one public header `include/pmr89.h`.
Without `just`:

```
cc -std=c89 -pedantic-errors -Wall -Wextra -Werror -Iinclude \
   -c src/pmr89.c -o pmr89.o
ar rcs libpmr89.a pmr89.o
```

## Example

The rule `hungry(P), owns(P, apple) -> satisfied(P)` becomes ordinary static C
data. Predicate and constant IDs belong to the application. Nonnegative terms
are constants, and negative terms encode zero-based variable indices (`-1`
means variable 0).

```c
#include <pmr89.h>

enum { HUNGRY, OWNS, SATISFIED };
enum { PLAYER, APPLE };

static const pmr89_term p[] = { -1 };
static const pmr89_term pa[] = { -1, APPLE };
static const pmr89_atom lhs[] = {
    { HUNGRY, 1, p }, { OWNS, 2, pa }
};
static const pmr89_atom rhs[] = { { SATISFIED, 1, p } };
static const pmr89_rule eat = { 1, lhs, 2, rhs, 1 };
```

An application calls `pmr89_match` for each rule. A callback receives the rule
and its binding. The application can present the binding as a player action,
copy it for later selection, or apply it directly into a new state. See
[`examples/adventure.c`](examples/adventure.c) for a complete interactive loop.

## Essentials API

| Function | Contract |
| --- | --- |
| `pmr89_state_new` | Copy and coalesce ground facts |
| `pmr89_state_free` | Destroy an owned state |
| `pmr89_state_facts` | Borrow a read-only view of ground facts |
| `pmr89_match` | Visit enabled substitutions of one rule |
| `pmr89_apply` | Apply one or more simultaneous instances into a new state |

States are immutable through the API. Rules and substitutions are caller-owned
plain data. The core has no rule registry, actor abstraction, scheduler, parser,
negation, inferred-fact layer, or symbol table. Read-only preconditions are
represented by including the same atom on both sides of a rule; such atoms
still demand resources when checking a simultaneous batch.

See [the specification](spec/pmr89-spec.md) for semantics, ownership, error
handling and complexity. The baseline uses linear fact scans and recursive
backtracking; it does not claim indexed-join or tensor-accelerated performance.

## Optional text extension

`<pmr89/text.h>` provides a parser and canonical printer. The lexical model
follows DLQ v1: UTF-8 XID identifiers normalized to NFC, exact quoted strings
with JSON escapes, arbitrary-precision decimal integers, and identifiers in
term position as variables. The text layer interns names into the unchanged
numeric PMR core. For example:

```prolog
at("player", "hall").
at("apple", "hall").
portable("apple").

at(P, L), at(I, L), portable(I)
    -> at(P, L), owns(P, I), portable(I).
```

A document contains an initial multiset and a sequence of rules. Parsing does
not execute any rules. Repeated facts retain multiplicity. Empty rule sides
and nullary predicates are supported. Parse documents into a shared symbol
namespace to combine their rules and states. The text printer also accepts
core-created states and rules using that namespace's IDs.

```c
#include <pmr89/text.h>
#include <stdio.h>

int main(void)
{
    static const unsigned char source[] = "p(1). p(X) -> q(X).";
    pmr89_text_symbols *symbols;
    pmr89_text_document *doc;
    string89 out;
    pmr89_status st;

    if (pmr89_text_symbols_new(&symbols) != PMR89_OK)
        return 1;
    st = pmr89_text_parse(symbols, source, sizeof(source) - 1, &doc, NULL);
    if (st != PMR89_OK)
    {
        pmr89_text_symbols_free(symbols);
        return 1;
    }
    string89_init(&out);
    st = pmr89_text_print_document(symbols, doc, &out);
    if (st == PMR89_OK && out.len != 0)
        fwrite(out.data, 1, out.len, stdout);
    string89_free(&out, NULL);
    pmr89_text_document_free(doc);
    pmr89_text_symbols_free(symbols);
    return st == PMR89_OK ? 0 : 1;
}
```

See the [text specification](spec/pmr89-text-spec.md) for the complete grammar,
ownership and canonical round-trip contract.

### Text build

The essentials archive `build/libpmr89.a` still requires only the C standard
library. The optional `build/libpmr89_text.a` links against the core archive,
libstring89 and libunicode89 (in that order). Clone or provide both sibling
repositories; the environment variables `STRING89` and `UNICODE89` override
the default paths `../libstring89` and `../libunicode89`:

```sh
just text-build
just text-test
just text-fault      # GNU/ELF malloc/realloc fault injection
just text-examples
./build/text_adventure examples/adventure.pmr
```

The text example enumerates all admissible transitions and prints the candidate
successor states; no game-specific logic enters the example's interpreter.
The native adventure example remains unchanged.

The GitHub Actions text job uses pinned sibling revisions. Since libstring89
is private, configure the optional repository secret `LIBSTRING89_READ_TOKEN`
with read-only Contents access to that dependency to enable real-dependency CI.
The workflow does not vend private code or expose credentials to fork pull
requests. If the secret is absent, text CI explicitly reports a skip; core CI
still runs. No secret is needed for local builds with the sibling repositories
already present.

## Interactive interpreter (`pmri`)

The optional example `pmri` uses sibling `librepl89` for multiline terminal
editing and submission history. Neither the core nor the text archive depends
on the editor. Build and run with the three sibling dependencies available:

```sh
just pmri
./build/pmri examples/adventure.pmr
just pmri-test
```

`UNICODE89`, `STRING89`, and `REPL89` may override the default sibling paths.
Start without a document for an empty session. Multiple startup documents and
`:load PATH` add facts and rules in one shared symbol namespace. A path is the
remainder of the command (internal spaces are allowed, no shell expansion).
Enter PMR source directly; each complete submission adds its facts and rules.
For example:

```text
pmr> coin("player"). coin("player").
pmr> coin(P), coin(P) -> ticket(P).
pmr> :options
1. coin("player"), coin("player") -> ticket("player").
pmr> :fire 1
pmr> :state
ticket("player").
```

`:rules` prints rules, `:state` prints the current multiset, and `:options`
lists enabled, fully instantiated rewrites. `:fire N [N ...]` applies chosen
instances from the last menu as one simultaneous batch; repeat a number to
request multiple copies. A conflicting batch leaves the state and menu intact.
Any successful mutation invalidates the menu. `:reset` discards the entire
world, rules, and symbol namespace; `:help` lists commands; `:quit` or EOF exits.
No automatic rule firing or scheduling is performed.

When either stdin or stdout is not a terminal, `pmri` reads one submission per
physical line, without prompts, for scripted use. Use `:load` for multiline
files. Batch mode continues after errors and exits nonzero if any command fails.
A failed parse leaves the existing state, rules and menu intact. If a valid
parse succeeds but merging its facts fails, unused interned names may remain;
no facts or rules from that submission are admitted. Options are materialized
only when requested, and their number can grow combinatorially.
