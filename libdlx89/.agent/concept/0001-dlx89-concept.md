# libdlx89 concept

`libdlx89` reads, validates, and canonically writes **DLX 1**, a textual
interchange format for finite positive Datalog programs.

## What DLX is

A DLX document is a sequence of clauses:

```prolog
parent("alice", "bob").
ancestor(x, y) :- parent(x, y).
ancestor(x, z) :- parent(x, y), ancestor(y, z).
```

- Predicate names and variable names share one lexical class.
- Position, not spelling, decides meaning: an identifier before `(` is a
  predicate; an identifier in term position is a variable.
- Constants use literal syntax: strings and integers.
- Every head variable must appear in the rule body.

## What libdlx89 is

A small, embeddable C89 library with four independent stages:

```text
bytes -> UTF-8 -> lexer -> parser -> validator -> program -> canonical writer
```

It owns exactly the interchange contract: accepted syntax, lexical
representation, structural validity, and one canonical serialization. It does
not evaluate Datalog, resolve names, assign predicate identifiers, or own
application policy.

## Core invariants

1. Predicate-position identifiers denote predicates.
2. Term-position identifiers denote variables.
3. Constants always use literal syntax.
4. Every head variable occurs in the rule body.

These make a symbol table, sigil, or capitalization convention unnecessary.

## Deliberate exclusions

Comments, negation, anonymous variables, symbol constants, quoted relation
names, floating point, booleans, null, lists, records, compound terms,
declarations, types, queries, directives, includes, modules, namespaces,
macros, operators, arithmetic, comparisons, aggregates, evaluation, and
source-preserving pretty printing.

## Why a separate library

DLX is an interchange boundary. Keeping it free of evaluation and of any host
language's surface syntax lets tags of unrelated tools agree byte-for-byte on
the same document and on the same canonical form.
