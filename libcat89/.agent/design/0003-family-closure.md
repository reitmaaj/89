# Fibrewise evaluation of a product span

The indexed closure capability accepts a finite family object F in
addition to the original span. Since id_F x s and id_F x t never cross
fibres, the same reverse incidence index serves every fibre. Store
enabled edges, their delta and one work queue once; store seeds and
distances per fibre. Scan the shared edge mask once to classify changes.
Recompute a fibre after its seed changes or any shared edge is deleted.
Propagate additions via the common list of newly enabled edges otherwise.
An unchanged fibre needs no propagation, though reading seeds/mask and
copying outputs still takes linear work. This is a structure-aware
specialization, not a general lazy tensor-product representation.
