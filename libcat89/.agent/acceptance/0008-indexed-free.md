# Indexed free category acceptance

- Legacy constructor and graph ABI unchanged.
- Equality-compatible hashing never identifies unequal graph vertices.
- Rehash and collision regression tests pass strict C89/C23 gates.
- Failed growth does not discard canonical objects.
- Well-distributed hash avoids linear callback scans.
