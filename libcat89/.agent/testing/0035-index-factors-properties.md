# Indexed conflict and factor properties

- Compare sparse conflict enumeration with the old pair checker across overlapping
  matches; reject duplicate conflict callbacks, reject mismatched hosts and
  verify early termination. Both batch and optimization use the same index.
- Sweep allocation failures for row construction, factor construction, gluing and
  network lowering; check unchanged model counts and zero leaked allocations.
- Exhaustively evaluate signed weighted squares on a small Cartesian grid.
- Check every callback outcome and rejected witnesses independently.
- Verify coupled quadratic optimum and all sixteen small assignment graphs with
  HiGHS, including infeasible cases.
- Run the portable Clang job with ASan, UBSan and leak checking.
