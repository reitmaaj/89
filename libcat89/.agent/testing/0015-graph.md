# Graph capability scenarios

- Given a finite span or ACSet incidence graph, the adapter snapshots the
  same vertices, parallel edges, loops and costs.
- Given a filtered weighted graph, a returned path uses only admitted edges
  and replay checks edge identity, continuity, goal and cost.
- Given all small directed graphs, BFS and weighted Dijkstra agree with
  independent shortest-distance oracles; SCC agrees with mutual reachability.
- Given an admissible but inconsistent heuristic, A* reopens a state and
  returns an optimal path. A heuristic without an admissibility promise
  does not support an optimality claim.
- Given an implicit graph, successors generate only on expansion, canonical
  IDs are interned lazily and budget/cancellation outcomes are distinct from
  unreachability.
- Given parallel arcs, the selected edge ID survives predecessor recovery.
- Given several source vertices, search computes the minimum distance over
  all sources without publishing an artificial vertex.
- Given a DAG, a topological ordering places sources before targets; a cycle
  yields an explicit cyclic result, not a malformed ordering.
- Given provider failures or result allocation failures, no partial result
  is published and status propagates unchanged.
- Given the standard build, no C++ compilation or Boost installation occurs.

Hard byte accounting and interruption during internal structural BGL
algorithms are not V1 capabilities; unsupported hard byte limits fail.
