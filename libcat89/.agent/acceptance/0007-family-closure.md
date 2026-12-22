# Family closure acceptance

- The family constructor accepts owned finite family objects, valid
  parallel span legs and shared edge predicates; rejects foreign
  family objects and checked product overflow.
- Every output rank agrees with both a materialized product closure
  and independent synchronous distance relaxation.
- Empty product domains succeed without writing output.
- Existing transport checksums remain identical in family mode:
  54b6a8aa, c609fcc9, 277dddc2, 380b90e0, ac5192eb (respectively small
  12 and small/medium/large/stress 100 epochs, seed 7).
- The original category ABI remains unchanged; no Python updates.
