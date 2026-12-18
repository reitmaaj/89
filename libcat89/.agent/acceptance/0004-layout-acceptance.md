# Acceptance criteria: hierarchical header layout

Additions to `.agent/acceptance/0001-acceptance.md`. They trace to
`.agent/testing/0013-layout-scenarios.md`.

## Must exhibit (exhibit)

- `include/cat89.h` plus the 21 named extension headers under
  `include/cat89/` MUST be the only public headers.
- Each named header MUST include `<cat89.h>` and compile standalone in
  strict C89; only declared family dependencies may be included.
- `include/cat89.h` and every `include/cat89/*.h` MUST be tracked by git.
- `just green`, `just test`, `just api-convention`, `just error-convention`,
  `just arch` and `just lint` MUST pass.

## Must reject / fail safely (reject)

- `include/cat89_ext.h` or any exported `cat89_ext_*` symbol MUST NOT
  remain.
- A named extension header MUST NOT include an unrelated sibling.
- The flat-header ignore rule MUST NOT hide the public headers from
  version control.
