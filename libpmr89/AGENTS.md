# libpmr89

Strict ISO C89; the core uses the standard library only. Single public essentials header
`include/pmr89.h`. The specification in `spec/pmr89-spec.md` is normative.

- Four spaces, Allman braces, strict warnings as errors.
- Use `just` for build, test, examples, and sanitize.
- Changes follow scenario -> failing test -> implementation -> verification.
- Keep the core limited to ground multisets, rule matching and atomic rewrites.
  Symbol names and parsing belong in the optional text extension; player
  policies and scheduling belong outside the library.
- Text support is specified in `spec/pmr89-text-spec.md`, exposed through
  `include/pmr89/text.h`, and built separately as `libpmr89_text.a`.
  Use libunicode89 for Unicode operations and libstring89 for owned text.
  Run `just text-test text-fault text-examples` with sibling dependencies.
- Keep main green; do not commit or push without explicit permission.
- `examples/pmri.c` is the optional interactive CLI; use librepl89 for editing
  and history, never for language semantics. `just pmri-test` exercises the
  batch interface. Do not introduce editor dependencies into either archive.
