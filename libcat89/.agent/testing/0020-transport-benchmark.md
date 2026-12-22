# Transport macrobenchmark

Given a fixed connected hex-grid topology, exclusive agent positions and
persistent destination assignments, when edges close or reopen and agents
move over successive epochs, then the categorical solver must agree with
an independent adjacency-list BFS solver on every destination distance,
every admissible movement, every visible occupied neighbor, every committed
position, and the number of completed assignments.

Given a partition, unreachable destinations must remain unreachable and
produce no movement. Reopening connections must restore reachability.
Given competing moves, the same deterministic arbitration must apply to
both solvers. Given the same size, seed and epoch count, separate processes
must report identical semantic checksums.

Measure complete initialization and execution, not isolated operations.
Verification runs separately from performance measurement. No speed
threshold is a correctness condition.
