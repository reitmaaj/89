# Eightynine (89)

C89-first libraries, organized as ordinary directories within one Git repository.

## Public-source migration

The migration comprises the eleven repositories listed in
[imports.tsv](imports.tsv). Nine were public; the additional libre89 and
librepl89 snapshots were explicitly approved for publication in this repository.
Their legacy repositories remain private. Each directory was imported as a
complete Git tree, preserving tracked files, Git modes, licences and data.
The manifest records the original source commit and tree SHA, before standalone
repairs. No submodules or nested Git repositories were imported.
The standalone libdldb89 repository remains outside this migration.

## Build and verification

The build migration targets portable Make and retires Just incrementally.
Run `make check` in libmcmc89, `make test` in libre89, and the existing native
recipes in libraries not yet migrated. See [the migration record](docs/build-migration.md). Sibling library dependencies resolve to adjacent
directories. CI runs independently for each library and for changes to its
dependencies. [CONVENTIONS.md](CONVENTIONS.md) defines the required gates;
[docs/ci.md](docs/ci.md) describes the implementation and remaining limits.

The import is an exact snapshot, not an assertion that the imported code
already satisfies the current development conventions. Do not merge a
candidate with missing, failing or unexpectedly skipped mandatory gates.
