# Text extension validation

This change was prepared against libpmr89 `0ae96d4028830759e2d234e0ddd6e4981788a6c8`.
The original `src/pmr89.c` and core test suite are unchanged. The essentials
header only gains explicitly numbered statuses for text operations.

## Executed locally

- GCC and Clang: strict C89, pedantic errors, warnings as errors, and the
  existing project's conversion/prototype/format diagnostics.
- Original core tests, both with and without ASan/UBSan.
- Text tests, isolated C89 and C++23 public-header/link checks, and interactive
  text adventure, against a local API-compatible verification adapter.
- Text tests and GNU/ELF allocation-failure injection, including ASan/UBSan.
- Canonical round trips, shared namespace semantics, exact string identity,
  NFC identifier identity, surrogate escapes, arbitrary-precision integers,
  multiplicity overflow, error diagnostics, and one-byte input mutations.

The local adapter implements the retrieved subset of the sibling API contracts,
using ICU 76.1 for Unicode operations and a small length-delimited string
implementation. It is not part of this source tree, build, or production
implementation. These checks do **not** substitute for running against the
real libunicode89 and libstring89 implementations, nor establish conformance
to the pinned Unicode 17.0.0 data.

## Remaining integration checks

The execution environment lacked network access for cloning the sibling
repositories and lacked `just`. The actual sibling sources and Justfile recipes
could not be executed here. The optional GitHub Actions job builds and tests
against pinned sibling revisions when the `LIBSTRING89_READ_TOKEN` read-only
credential is configured. Without that credential, the text job reports a skip.
The actual production extension includes and links the sibling libraries;
there is no adapter or replacement Unicode implementation in the repository.
