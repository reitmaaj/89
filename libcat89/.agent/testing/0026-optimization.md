# Optimization acceptance scenarios

- A sparse model owns its variable and row data; invalid bounds, nonfinite
  coefficients, unordered/duplicate indices and foreign columns are rejected.
- Validate row bounds, column bounds, integer domains and objective value
  independently of the provider. Reject invalid claimed incumbents atomically.
- Compose two models through equality of designated ports; retain internal
  variables and sum objectives. Reject incompatible senses and invalid ports.
- Compare HiGHS binary optima with exhaustive enumeration on small families.
- Distinguish infeasible, unbounded, optimal and unknown outcomes.
- The ordinary build and tests must not require HiGHS or Z3.
