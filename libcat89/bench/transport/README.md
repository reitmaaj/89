# Dynamic transport macrobenchmark

A complete stateful application workload, not a suite of microbenchmarks.
The categorical solver uses the public libcat89 FinSet, Boolean doctrine,
constructive pullback, composition and least-fixed-point APIs. The
independent reference uses reverse adjacency-list BFS and direct occupancy
checks. Both use a shared deterministic workload and simultaneous resolver.
There is no Petrell, Python or external C library dependency.

## Workload

A bounded axial hex grid with six possible directed neighbors per vertex.
Agent positions are unique, destinations distinct, and assignments persist
until arrival. Destination locations alternate between sides of the board.
A fixed 32-bit hash controls initial assignments and local closures.
The first three epochs have all links open. A vertical partition closes
all crossing links for epochs 4–6 (zero-based) of every 12-epoch block.
Other local closures change every three epochs. Edges reopen. This supplies
quiet intervals, sparse changes and disconnection/reconnection.

Each epoch: prepare restrictions and assignments; infer every distance and
all admissible movements; infer adjacent occupied contacts; select the
first admissible edge for each agent and resolve competing destinations
in ascending agent ID; commit all accepted moves simultaneously; hash
the complete semantic result. Previously occupied targets cannot be entered,
even if vacated in the same epoch. No fallback after losing arbitration.
An edge-indexed movement value identifies the source agent plus one, or
zero if absent. A contact value identifies the target agent plus one, or
zero if absent. These encodings suffice because source occupancy is unique.

Reachability uses a predicate on D x V. With s',t': D x E -> D x V and
o lifted from E, the step is R union exists_s'(o intersect t'^* R).
Seed with destination cells and record first discovery rank, which is the
shortest unweighted distance. The finite equality-based fixed point has
at most V passes including the final equality check. The agent/edge
pullback matches position and source, then reindexes open and occupied
predicates. Distance comparisons complete the application-level projection.
No dense A x E table or V x V closure is used.

The reference has O(D(V+E)+A+E) epoch work. The categorical baseline has
O(k D(V+E)) logical work for k fixed-point passes, plus pullback construction
and native provenance/dispatch costs. It is intentionally not an optimal
graph algorithm; the goal is to quantify abstraction and implementation
overhead on equivalent results.

| Preset | Vertices | Agents | Destinations |
| --- | ---: | ---: | ---: |
| small | 64 | 16 | 4 |
| medium | 256 | 64 | 8 |
| large | 1024 | 256 | 16 |
| stress | 4096 | 1024 | 32 |

The measured edge count appears in each result. Larger presets can be
expensive on the current reference categorical backend; no timing claim
or timeout threshold is built into the correctness contract.

## Run

    just bench-check
    just bench small
    just bench medium 5 100 7

Arguments: preset, repetitions (default 5), epochs (100), seed (7).
Build with CC=gcc or CC=clang; separate optimized -O2 archive, strict C89.
GNU time is required by the shell measurement driver. C-only executable:

    just bench-build
    build/bench/transport verify small 12 7
    build/bench/transport categorical small 100 7
    build/bench/transport reference small 100 7

The verification run compares every distance (including unreachable),
every admissible movement and observed contact, committed position,
assignment and completion count after each epoch. It is not timed as a
performance result. A mismatch fails immediately with epoch and index.
Timed runs execute one solver per fresh process and must match the verified
semantic checksum. No clock-dependent workload or RNG is used.

The C executable emits CSV without a header: mode,size,seed,epochs,vertices,
edges,agents,destinations,init_cpu_s,epochs_cpu_s,native_peak_bytes,
native_allocations,fixedpoint_passes,completed,checksum. The driver adds
wall_s and peak_rss_kib (GNU time), a header, and medians on stderr.
Wall/RSS include startup, initialization, all epochs and teardown.
CPU timings use ISO C clock(). The native counters include only live
requested library payload bytes (not allocator metadata, benchmark arrays
or process overhead) and successful alloc/realloc calls. A counting
allocator is used consistently for the categorical solver. Native live
bytes must return to zero at teardown. Reference native counters are zero
because it does not allocate through libcat89. Peak RSS includes both
application and library allocations. CPU time includes the common commit
and checksum work for both implementations. Report compiler, flags,
machine and OS with results. Set LC_ALL=C when collecting CSV.

To assess future optimizations, keep the workload, seeds, oracle and
measurement protocol unchanged. Compare medians of the complete epoch
phase, not individual library calls.

## Deterministic acceptance vectors

The following vectors were derived independently from the workload's
fixed-width arithmetic, synchronous Boolean closure and reverse BFS.
These are expected semantic results, not measured native timings.

| Preset | Epochs | Seed | Completed | Closure passes | Checksum |
| --- | ---: | ---: | ---: | ---: | --- |
| small | 12 | 7 | 12 | 144 | `54b6a8aa` |
| small | 100 | 7 | 18 | 1205 | `c609fcc9` |
| medium | 12 | 7 | 16 | 300 | `88fe0845` |

The 12-epoch small vector has 0 unreachable
destination/location pairs initially, 128 during
the partition, and 0 after reopening.
The smoke target checks the semantic checksum as well as native/reference
agreement, to catch accidental shared workload drift.

## Indexed categorical mode

The performance branch retains the original categorical fixed-point
algorithm as "categorical" and adds "indexed". The latter solves the same
typed relation closure using cat89_finset_reachability. It caches the
immutable incidence index, reuses unchanged closure results, propagates
distance decreases after edge additions, and recomputes after deletions
or changed seeds. Both modes use the same local pullback, observations and
commit resolver. There are no changes to workload seeds or checksums.

    build/bench/transport verify-indexed small 12 7
    build/bench/transport indexed stress 100 7

The runner verifies both algorithms against BFS and measures all three.
The fixedpoint_passes column is zero for indexed/reference because those
solvers do not execute the synchronous equality-based iterator; it does
not measure their graph traversal effort. The original implementation
remains available at commit feba247 for pre-optimization comparison.

## Shared-topology family mode

"family" evaluates the implicit product span F x X <- F x E -> F x X
using the original span and one shared open-edge predicate. Its seed
predicate and output use row-major F x X order. No product edge object,
lifted edge predicate or replicated incidence index is needed. The
ordinary "indexed" mode retains its explicit product construction for
comparison. Both use the same local inference and arbitration.

    just bench-check
    just bench-family large 5 100 7
    just bench-family stress 3 100 7

The fast target verifies indexed and family modes independently against
BFS and measures those two plus reference, omitting the synchronous
solver. The complete bench target still measures all four modes. CSV
columns, seeds and expected semantic checksums are unchanged. The new
family mode has zero synchronous fixed-point passes.

Persistent topology and scratch storage scale as O(E+V); seed and
distance tables scale as O(F*V). Edge changes are classified once for
the whole family. A changed seed invalidates only its fibre. A deletion
still invalidates all fibres; additions propagate distance decreases.
No measured improvement is claimed until native runs complete.
