# Migration verification and CI

The import commit preserves all ten public source trees unchanged. The
subsequent CI commit changes only monorepo infrastructure. Repository-level
workflows are required because GitHub Actions does not discover nested
workflow directories. Each library wrapper uses path filters for itself,
its public dependencies and shared CI files. The reusable workflow runs:

- GCC 14 and Clang 19, strict C89 (long long exception) and C23, with real
  native unit/integration suites. C++98 and C++23 header inclusion, repeated
  inclusion in different orders, and real C library linkage/execution use
  both compiler families and C implementation language modes.
- ASan and UBSan in each compiler/C-standard configuration, with leak
  detection. GCC LTO and -fanalyzer in each C language mode.
- clang-tidy (all enabled checks, errors), Cppcheck (all, inconclusive findings
  fail), and CodeChecker Clang Static Analyzer CTU, from actual compiler
  invocations, including compiled tests and examples. No blanket exclusions.
- Static archive namespace and declared-symbol inventory, whole-archive
  link resolution and linked-dependency reports in the LTO jobs.
- MSVC C11 and C++ latest portability compilation, archive linkage and smoke
  execution; MSVC does not offer a strict C89/C23 equivalent.
- Repository-native convention, Valgrind, 32-bit and coverage checks where
  the imported build provides them. The Green C requirement is suspended.
- Existing libcat89 optional Z3, HiGHS, Boost and OpenSpiel jobs, adapted to
  the new layout.

The compiler driver replaces the hardcoded C language mode of native recipes
without editing the imported code. It applies sanitizer and analyzer flags to
compilation and linkage. The commands log records invocations and reconstructs
compile-only entries for multi-source link commands. The initial public-symbol
inventories were extracted from public headers and require human review;
private static-archive symbols may need individually documented exceptions.
ABI comparisons require a designated stable release baseline and do not yet
run. The dependency report is not yet a reviewed external-symbol allowlist.
Full cross-unit analysis of mutually exclusive configurations, optional
adapter static-analysis coverage, callback-specific C++ clients, analyzer
version/standard capability auditing, public symbol inventory review and
branch protection remain outstanding. Do not interpret these as passing gates.

Phase one deliberately omits pmri (depends on non-public librepl89); PMR core,
text, fault and adventure tests use the imported public siblings.

Known initial GCC 14/C89 results: string89, dlq89, dlx89, pmr89 and mcmc89
passed native tests and the added C++ checks. cat89 and datalog89 failed
C++ linkage; json89 references missing tracked json89/value.h;
unicode89's normalization conformance test failed strict C89 compilation
(e.g. strtok_r). dldb89 requires SQLite development headers, unavailable
in the local test environment. These are findings to repair, not reasons
to weaken the gates. Additional CI findings are expected.

## Phase two: standalone repairs

The migration branch retains the same ten public library directories and
dependency topology. No private source, dependency fetching, or new package
management enters this phase.

- Cat89 and Datalog89 headers now provide C linkage for C++ clients. Real
  allocator/store callbacks and a Cat89 extension client are exercised in
  C++98 and C++23, against the C archive.
- JSON89 restores the absent `json89/value.h` owned-value interface from the
  implementation and documentation, with tests for allocation and C++
  linkage. The original missing header cannot establish historical enum
  numeric values; the recovered declaration uses the documented type order
  null, boolean, number, string, array, object (0 through 5).
- Unicode89 replaces the non-C89 conformance tokenizer, rejects incomplete
  or invalid rows and bounds field and code-point parsing. The local
  conformance run checks 20,034 normalization and 766 grapheme rows.
- String89's existing C++ layout test now compiles in C++98 as well as C++23.
- Datalog89 checks nonempty-plan component invariants and regression-tests an
  empty program, cached plan and subsequent rebuild. Empty fixture scans
  return without writing to a null index array. Tests stop before reading
  invalid plan introspection outputs. Cat89 optimization tests likewise
  check failed result retrieval before reading output objects.

Local GCC 14 strict C89 and C23 native suites and C++98/C++23 smoke
checks completed for the nine libraries not requiring unavailable SQLite
development headers. The final Datalog89 C89 test and GCC fanalyzer runs
also pass 30,000 differential cases and the new empty-plan regression.
Local sanitizer execution encounters a LeakSanitizer/ptrace environment
restriction; leak checking remains enabled in hosted CI. Hosted Clang,
MSVC, analyzer, adapter and sanitizer results still need confirmation.
These repairs do not constitute a complete CI acceptance, and the draft
migration is not ready to merge until applicable gates pass.
