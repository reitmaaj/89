# Portable build migration

Baseline: migration/import-libraries at 2c13186701d650ec9c40ab3b4e0de9cef533ef3e.
The required CI run 50358860269 failed; no merge is authorized by this increment.
The existing gates remain mandatory. In particular IWYU findings, MSVC warnings
and interrupted vulnerability database updates are not waived.

## Stage 1: policy and pilot

- libmcmc89: replace GNU-specific Make syntax with explicit POSIX rules and
  remove its redundant justfile. Preserve build, core, stdlib, extensions,
  test, examples, bench, check, green and clean. Add sanitize.
- Shared CI build and analysis scripts: convert to POSIX sh syntax while
  retaining native Bash compatibility and existing failure propagation.
  mktemp is an explicit existing build-host utility exception.
- Required CI: dual ShellCheck on the migrated scripts and a GNU Make/pdpmake
  by dash/native Bash pilot matrix. The smoke test checks build, tests,
  examples, incremental header invalidation and clean. GNU Make also runs a
  parallel build; the shared build harness executes under both shells.
- Existing dependency metadata in scripts/ci/config.py remains authoritative
  for CI; validate unknown edges and cycles and test topological order.
  This does not yet resolve installed or external dependencies.
- The pdpmake revision is pinned; it implements POSIX.1-2024 with extensions
  disabled by .POSIX. The authored Makefile uses the older 2017 subset.
  Execution is evidence, not a proof of 2017 syntax conformance.

## Remaining inventory

| Library | Existing build entry points | Migration |
| --- | --- | --- |
| libcat89 | Justfile, Makefile | Pending |
| libdatalog89 | Justfile, Makefile | Pending |
| libdldb89 | Justfile, Makefile | Pending |
| libdlq89 | Justfile, Makefile | Pending |
| libdlx89 | Justfile, Makefile | Pending |
| libjson89 | Justfile | Pending |
| libmcmc89 | Makefile | Pilot |
| libpmr89 | Justfile | Pending |
| libre89 | Makefile | GNU constructs pending |
| librepl89 | Justfile, Makefile | Pending |
| libstring89 | Justfile | Pending |
| libunicode89 | Justfile, Makefile | Pending |

Migrate dependency leaves first, then consumers. Inventory every native
recipe, optional component, script (including extensionless scripts), and
documentation/CI reference before removal. Preserve existing behavior and
verify parallel and incremental builds. Use a separate build directory when
changing flags. Do not fetch dependencies during normal builds.

Legacy scripts and Makefiles remain temporarily exempt from the new portable
build gate until migrated; existing C and security gates still apply. The
pilot does not establish full repository portability. Expand the gate's
explicit scope with each migration. Make linting remains deferred.

Subsequent stages: installed/sibling dependency resolution, standard install
and uninstall targets, standalone dist archives, versioned releases,
complete dependency-aware builds, then advanced quality engineering.
