# Eightynine (`89`)

Monorepo for C89-first libraries, organized as one ordinary directory per library (`lib*89/`). No Git submodules or subtrees are required by the final layout.

## Migration status

**Migration in progress.** The individual source repositories remain authoritative until their complete trees have been imported and verified. Do not treat this repository as an exhaustive source distribution yet.

The legacy repositories are retained independently. Visibility changes require repository administration access and must follow verified migration, not precede it.

## CI policy

Every library runs its own build/test command from its directory with GCC and Clang, C89 and C23 (the explicit `long long` C89 exception), C++98 and the latest supported C++ mode for header and link compatibility, clang-tidy and applicable static analyzers, and ASan/UBSan. Windows MSVC compatibility receives a separate job. `CONVENTIONS.md` defines the release gate.
