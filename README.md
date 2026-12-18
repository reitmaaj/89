# Eightynine (89)

C89-first libraries, organized as ordinary directories within one Git repository.

## Public-source migration

The first import comprises the ten public repositories listed in
[imports.tsv](imports.tsv). Each directory was imported as a complete Git
tree, preserving tracked files, Git modes, licences and data. The manifest
records the source commit and tree SHA. No private repository, submodule or
nested Git repository was imported. Legacy repositories remain independent.

## Build and verification

Run the native `just test` (or `make check` for libmcmc89) within each
library directory. Sibling library dependencies resolve to adjacent
directories. CI runs independently for each library and for changes to its
dependencies. [CONVENTIONS.md](CONVENTIONS.md) defines the required gates;
[docs/ci.md](docs/ci.md) describes the implementation and remaining limits.

The import is an exact snapshot, not an assertion that the imported code
already satisfies the current development conventions. Do not merge a
candidate with missing, failing or unexpectedly skipped mandatory gates.
