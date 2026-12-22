# Finite C-sets and finite attributes

A schema is a finite category presentation. An instance assigns a finite
carrier to each object and a total function to each generator, satisfying
all equations. Objects in the instance category are immutable and distinct,
even if isomorphic. A natural transformation is one component function per
sort, satisfying naturality for every generator. Composition is pointwise.

A fixed attribute sort has a designated finite carrier; every natural
transformation acts identically on it. This supports finite enumerated
attribute values, not arbitrary Julia/C values or attributed variables.

The matching adapter lowers the component functions to finite-domain
variables, naturality to binary allowed-tuple tables and optional
injectivity to pairwise disequalities. Fixed sorts give unary singleton
constraints. The encoding is exact for these finite models. Reconstruction
uses the checked morphism constructor. The native solver is an exhaustive
reference, Z3 an optional alternative. No solver enters the ACSet category
backend itself.

This increment does not yet implement schema migration, pointwise
categorical constructions with fixed carriers, sparse indexes, or DPO
rewriting. The current immutable objects survive until category destruction.
