# V2 computational extensions

Status: initial implementation, pending build and verification gates.

## Architecture

The category core and its public ABI remain unchanged. New capabilities
and structures are category-bound, optional, and use the same allocator,
status and ownership conventions as v1. Backend-specific context access
checks the backend's private callback identity before casting the context.
No application semantics or global mutable registry is introduced.

- FinSet implements the skeleton of finite sets, with cardinalities and
  total index maps. Object tokens are interned in one backend instance.
  Morphism equality is extensional. Global enumeration is unsupported.
- Constructive pullbacks are a separate capability, not a change to the
  existing exhaustive finder. FinSet sorts the right-hand fibre index,
  constructs matching pairs and returns a diagram, cone and limit factor.
- Strict monoidal structures reuse a tensor functor on the existing product
  category. Symmetry is a separate wrapper. Laws are explicit contracts;
  witness checkers do not constitute exhaustive proof. The Cartesian FinSet
  tensor uses row-major indexing and the singleton unit.
- The span backend explicitly quotients witness identity by isomorphism.
  Sparse entries record positive natural-number multiplicities and
  composition performs a sparse join followed by aggregation. Finite
  machine arithmetic bounds the representable results.
- Adjunctions retain ordinary functors and natural transformations.
  The caller promises that the unit/counit have the stated functor endpoints;
  constructor checks ambient categories and local checks test triangles.
- A representable Boolean doctrine uses ordinary arrows X -> truth.
  Primitive operations are top, complement, meet and existential image.
  Join, bottom, universal image and implication are derived; substitution is
  ordinary composition. The reference FinSet implementation uses
  characteristic arrays rather than a new predicate representation.
- Fixed-point iteration takes a seed and an endomorphism of its hom-set.
  Monotonicity and bottom/top are caller contracts. CAT89_NOT_FOUND
  indicates budget exhaustion only.
- Generator enumeration describes a designated elementary family, not an
  intrinsic property of all categories. Iterators retain their capability
  and validate yielded source domains.

## Explicit non-goals

No general quotient/presentation solver, arbitrary symbolic matching,
general monoidal coherence engine, bicategories, proof search, global
state enumeration, Datalog, PMR, game-specific APIs or Python bindings.
No claim of a complete hyperdoctrine for arbitrary categories.

## Before merge

Run just headers, just test, just sanitize, just format, just lint,
just arch, just api-convention, just error-convention and just green.
Extend allocator-failure and callback-failure coverage to every new
constructor and iterator. Add exhaustive small-domain law checks for
predicate Boolean algebra, Beck–Chevalley and Frobenius, and test
nontrivial adjunctions, empty pullbacks, nonidentity mediators, malformed
provider outputs, arithmetic overflow and fixed-point budget boundaries.
The initial tests and local law witnesses do not replace these gates.
