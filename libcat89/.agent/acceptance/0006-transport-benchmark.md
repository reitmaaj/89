# Transport benchmark acceptance

- just bench-check: compare both solvers over 12 small epochs (including
  partition and reopening), fail on any discrepancy.
- just bench small 5: verify, then measure five independent runs per
  implementation, emitting CSV and medians.
- No changes to the production API or ABI; strict C89 source.
- All categorical inference uses public capabilities, and the direct
  reference does not use any categorical operation.
- Allocation accounting covers library payload bytes only; whole-process
  peak RSS is measured externally.
