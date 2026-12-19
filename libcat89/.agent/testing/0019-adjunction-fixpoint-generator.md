# V2.6, V2.8–9 adjunction, fixed point and generator capability

- Identity functors with identity transformations form an adjunction;
  both triangle checks succeed on any object witness.
- Iterate a monotone predicate transformer from bottom to stabilization,
  or report budget exhaustion without a partial result.
- Reject steps that change the hom-set; propagate provider failures.
- A designated generator iterator yields only arrows from the requested
  source and survives release of the original capability reference.
- Generator enumeration remains independent of global morphism enumeration.
