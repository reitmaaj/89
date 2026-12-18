# V2 extensibility

Base: v2-performance (7cec3c11d268711b583faa460b495b0ae62da90a).

## Invariants

Core means the minimal category interface, allocator, status, ownership and
orthogonal equality/enumeration capabilities. Foundation means
representation-independent categorical structures and typed capability
contracts. Extensions implement concrete models, algorithms and integrations.
Dependencies point from extensions to foundation/core, never the reverse.
Existing public headers remain at include/cat89/ for source compatibility.

The extension interface is explicit typed construction, not a mandatory
registry, dynamic loader, or symbolic interpreter. The new backend-token
constructor enables representation-specific APIs to obtain their own context
without inspecting private structs or foreign contexts. Tokens identify backend
implementations only. A matching token does not establish mathematical equality.

## First increment

- Core-only build and standalone test target.
- Static backend identification and checked borrowed context lookup.
- Fixed-point implementation moved to extensions/fixpoint, using public API.
- Standard build, test, sanitizer, benchmark and compilation database include
  the migrated extension. Existing public header and unit test are retained.
- Legacy concrete backends remain under src until their private dependencies
  are removed. A foundation-only profile and arbitrary extension selection
  are therefore intentionally not yet advertised.

## Subsequent milestones

1. Migrate remaining concrete backends without private core access. Expose
   necessary typed construction points, not unguarded context access.
   Separate shape/finder implementation from abstract universal witnesses.
2. Add dependency-checked build selection and a foundation-only profile.
3. Add general constructive limits/colimits, FinSet constructions, relations,
   cospans, and non-strict monoidal structures.
4. Typed categorical queries with SAT/UNSAT/UNKNOWN distinct from operational
   status. Explicit finite bounds, witness validation and completeness scope.
   Native solver and optional Z3 adapter share a solver-independent constraint
   interface; neither foundation nor ordinary extensions require Z3.
5. Presentations, GATs, ACSets, algebraic rewriting, operads/wiring and open
   systems. Add monads, presheaves and Kan extension witnesses.
6. Exhaustive, fault-injected, differential and performance tests; preserve
   strict ISO C89 and all existing ABI/architecture checks.

The extension interface must not introduce mandatory equality, enumeration,
finite models, symbolic terms, or external dependencies into the core.

## Shared backend support

Extension implementations can use checked size arithmetic, reference counts,
allocator wrappers and a small storage vector via cat89/extension.h. The
existing internal implementation supplies these operations; there is no
duplicate allocator or private-header dependency. Free and thin backends
now use explicit private backend tokens. Thin backend helper operations
reject foreign categories and foreign objects before interpreting payloads.

## Finite reference model and exhaustive search

The finite-table model, concrete finite diagram shapes and standard
universal-object discovery now reside in separate bundled extensions.
The existing finder and shape APIs remain unchanged. The dependency
chain is findlim -> shape -> finite, with findlim also using the generic
foundation's limit and colimit witness constructors. Generic terminal
and initial object search remains in the foundation. The finite backend
retains its test-only malformed-table hooks in an extension-local header.

## FinSet and computational backends

FinSet, its predicate/pullback/tensor providers, finite spans, and indexed
reachability now use public extension support. FinSet and spans have private
backend tokens. Packed predicate helpers remain local to the FinSet extension.
The generic predicate doctrine accepts an optional optimized join at
construction, avoiding the previous private mutation hook. All concrete
backends from the v2 base now reside in extensions; generic witness and
structure implementations remain in src.

## Static dependency selection

extensions/manifest records extension name, standard/optional classification
and direct dependencies. The resolver validates the entire graph and emits
the transitive closure in dependency order, rejecting invalid names, duplicate
entries, unknown dependencies and cycles. Core and foundation profiles do
not compile any extension translation units. Standard selects the bundled
standard extensions; selected builds only requested extensions and their
dependencies; full selects all. Each profile has a separate output archive.
A whole-object link test guards against accidental foundation-to-extension
dependencies. Public header locations remain compatible with v2.

## Solver extension: finite-domain first increment

Constraint problems are explicit finite-domain CSPs with equality, inequality
and allowed tuple relations. A relation with zero rows is false; a nonempty
zero-arity relation is true. Domains of size zero are unsatisfiable. Builders
copy caller data, check bounds and arithmetic, and publish changes only on
success. Solver providers receive a temporary assignment buffer; the common
wrapper validates SAT assignments before copying them out. UNSAT is a
provider completeness contract; UNKNOWN is not a negative result.

solver_native enumerates all finite assignments as an independent reference.
solver_z3 translates each finite variable to a bounded Z3 integer and each
table to a disjunction of row conjunctions. It uses independent contexts,
solver-local resource/timeout parameters and explicit resource cleanup.
The Z3 adapter depends on constraint only and is optional. This first IR
does not yet encode arbitrary categorical queries, quantified SMT formulas,
incremental solving, projected enumeration or proof certificates. These are
subsequent layers rather than requirements on the category core.

## First categorical lowering

finset_query implements exact finite-set left and right factorization. The
unknown function is a family of bounded variables indexed by its source.
For a right factor, each variable is restricted to the appropriate fibre of
the known function. For a left factor, each input of the known function
restricts the corresponding variable to its target value. These encodings
are sound and complete for finite total functions; reconstructed SAT
morphisms are checked by actual composition and pointwise equality.
The extension accepts any constraint solver and has no dependency on Z3.
This is the first concrete query adapter, not yet a general query language.
