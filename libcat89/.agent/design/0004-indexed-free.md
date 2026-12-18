# Indexed free-category vertices

Add a separate constructor taking a stable equality-compatible hash
callback. Preserve the existing graph ops struct and original linear
constructor. Maintain a chained bucket index on canonical vertices,
doubling capacity through checked allocator arithmetic. Full hash and
provider equality resolve collisions; rehashing calls neither provider
callback. A failed allocation leaves previously interned handles valid.
Foreign category handles must fail through typed backend context lookup.
Expected amortized constant-time interning for well-distributed hashes;
linear worst-case collisions. This does not optimize general object or
live morphism provenance scans, or change path representation.
