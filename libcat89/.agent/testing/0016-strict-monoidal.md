# V2.3–4 strict monoidal and symmetry

- Reuse the product-category and functor interfaces for a tensor.
- Reject tensors whose source is not the square of the ambient category.
- Check strict unit and associativity on object and morphism witnesses.
- A finite-ordinal Cartesian product uses row-major indexing, including
  empty products, and the singleton unit.
- Symmetry exchanges coordinates and is involutive. Naturality and the
  hexagon remain explicit provider contracts pending additional checkers.
