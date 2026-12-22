# Acyclic coloured wiring operad

An operad provider exposes an operation profile, colour equality, identity
and single-slot insertion. The generic wrapper checks the input colour
and the substituted profile. Laws are explicit contracts.

The concrete wiring model has ordered typed external input/output ports and
ordered anonymous boxes. Each box consumes named earlier source slots and
appends new output slots. This permits fan-out, unused outputs, and nullary
boxes while excluding feedback. An identity operation contains one box
connected directly to the external boundary. Insertion replaces a box
with another diagram of the same interface, remapping internal and
external source slots and preserving the order of the remaining boxes.
The input profile is the list of box interfaces; the output colour is the
external interface. Tests cover identities, nested insertion and typing.

This first fragment is nonsymmetric and retains the box order, rather than
quotienting all graph isomorphisms. It does not yet support feedback,
undirected hypergraph wiring, arbitrary operad algebras or Petri models.
