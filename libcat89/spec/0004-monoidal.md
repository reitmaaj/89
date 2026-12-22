# General monoidal categories

The original constructor remains a strict specialization. A general
constructor supplies associator and unitors as owned isomorphism witnesses,
with endpoint validation against the tensor functor. Inverse equations,
naturality and coherence remain explicit provider contracts. Local triangle
and pentagon checks work for both constructors with optional equality.
The strict-only checker and existing strict symmetric constructor reject
general structures rather than silently applying strict equations.
A fully general braiding and its two hexagons are a subsequent milestone.
