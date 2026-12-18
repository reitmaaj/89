# Graph acceptance gates

- `just test` retains the portable test matrix and includes test_graph.
- `just test-graph` compiles a C89 client and links the Boost backend.
- `WITH_BOOST=1 sh scripts/verify-extension.sh` exercises both profiles.
- Exhaustive oracle comparisons cover all 512 three-vertex directed graphs.
- A* must reopen a state under an admissible inconsistent heuristic.
- Implicit search must terminate with LIMIT or CANCELLED under bounds.
- No exported public header requires a Boost or C++ type.

These are gates to run, not a claim that CI has already passed.
