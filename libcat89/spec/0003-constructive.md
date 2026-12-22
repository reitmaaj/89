# Constructive finite-diagram limits and colimits

A construct provider accepts a diagram and explicit exhaustive finite shape
enumeration. The result uses the existing cone/limit or cocone/colimit
interface. Missing operations are unsupported, not nonexistent.

The FinSet implementation collects the mapped objects and arrows. For a
limit it enumerates mixed-radix product codes, retaining exactly those
satisfying every arrow equation. Projections decode coordinates. A candidate
cone determines one tuple code per element of its apex; failure to locate a
compatible tuple rejects a malformed cone. A compatible tuple determines
one unique element.

For a colimit it forms the disjoint union of all object carriers, identifies
each x with D(f)(x) using union-find, and numbers the resulting equivalence
classes. A candidate cocone must assign one consistent value to every class.
Empty diagrams produce a singleton limit and an empty colimit.

No ambient enumeration, implicit category quotient, or external solver is
required. Complexity of the general limit is exponential in diagram width;
the existing indexed pullback remains the specialized fast path.
A complete lawful stable diagram and exhaustive finite shape enumeration
are explicit caller contracts. Integer overflow and allocation failure
propagate as operational failure, not nonexistence.
