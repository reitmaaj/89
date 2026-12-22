# Monic double-pushout rewriting

Inputs are injective natural transformations L <- K -> R and L -> G.
For each sort remove the matched image of L minus the image of K from G.
Reject the match if a retained source element maps to a deleted target
under any schema generator. The resulting subfunctor D is the pushout
complement. Form H pointwise by taking the disjoint union D + R and
identifying the two images of K. Since both maps are injective, numbering
D first and then elements of R outside K implements that quotient exactly.
Schema equations descend from the lawful instances. Fixed attribute sorts
are preserved because all components on those carriers are identities.

The result includes the four arrows completing both pushout squares.
All arrows pass the checked natural-transformation constructor. A dangling
match returns NOT_FOUND; a nonmonic rule or match returns NOT_SUPPORTED.
Matching is separate: callers may use acset_query with any solver to
obtain an injective match. No external solver is a rewriting dependency.

This initial implementation does not support nonmonic DPO, SPO, SqPO,
application conditions, or concurrent rule composition. Its immutable
intermediate objects remain owned by the instance category until release.
